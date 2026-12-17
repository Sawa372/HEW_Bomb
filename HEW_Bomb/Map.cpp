#include "Map.h"
#include "GridObject.h"
#include "GridObjectType.h"
#include "Bomb.h"
#include "OilCan.h"
#include "Floor.h"
#include "GameAudio.h"
#include <algorithm>

namespace
{
    // 時間差爆発の前に、まだ爆発していない爆弾の設置位置を記録する。
    // BombManagerからMapへ返されるpositionsは爆発範囲のマスなので、
    // 爆弾本体の位置はこの前後比較で特定する。
    std::vector<GridPosition> CaptureUnexplodedBombPositions(Map& map)
    {
        std::vector<GridPosition> positions;

        GridPosition minPosition;
        GridPosition maxPosition;

        GridManager& gridManager = map.GetGridManager();
        if (!gridManager.GetBounds(minPosition, maxPosition))
        {
            return positions;
        }

        for (int y = minPosition.GetY(); y <= maxPosition.GetY(); ++y)
        {
            for (int z = minPosition.GetZ(); z <= maxPosition.GetZ(); ++z)
            {
                for (int x = minPosition.GetX(); x <= maxPosition.GetX(); ++x)
                {
                    const GridPosition position(x, y, z);
                    Bomb* bomb = map.GetBombAt(position);

                    if (bomb != nullptr && !bomb->IsExploded())
                    {
                        positions.push_back(position);
                    }
                }
            }
        }

        return positions;
    }

    // BombManagerの処理後に消えた、または爆発済みになった爆弾の
    // 設置位置でエフェクトを再生する。
    void PlayNewlyExplodedBombEffects(
        Map& map,
        const std::vector<GridPosition>& previousBombPositions)
    {
        bool explodedAnyBomb = false;
        for (const GridPosition& position : previousBombPositions)
        {
            Bomb* bomb = map.GetBombAt(position);

            // BombManagerが爆発済み爆弾を削除する実装にも対応する。
            if (bomb == nullptr || bomb->IsExploded())
            {
                map.PlayExplosionEffect(position);
                explodedAnyBomb = true;
            }
        }
        if (explodedAnyBomb)
        {
            //　爆発の効果音
            PlayGameSe(SeId::BombExplode);
        }
    }
}

// コンストラクタ
// GridManagerを初期化する
Map::Map()
    : m_gridManager()
    , m_gridObjectManager()
    , m_bombManager()
    , m_mapBoundary()
    , n_FroorDistance(0)
    , m_pEffect(nullptr)
{
}

// デストラクタ
Map::~Map()
{
    Clear();
}


//==================================================
// マップの初期化

// マップを初期化し、ステージの配置を作成する
bool Map::Initialize()
{
    n_FroorDistance = 5;

    // マップの最小座標
    const GridPosition minPosition(-4, -1, -4);

    // マップの最大座標
    const GridPosition maxPosition(4, 8, 4);

    // 1マスあたりのワールド空間でのサイズを設定
    if (!m_gridManager.SetCellSize(1.0f, 1.0f, 1.0f))
    {
        Clear();
        return false;
    }

    // グリッド座標(0, 0, 0)に対応するワールド座標を設定
    m_gridManager.SetGridOrigin(
        DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f));

    // 指定した最小座標から最大座標までのグリッドを初期化
    if (!m_gridManager.Initialize(minPosition, maxPosition))
    {
        return false;
    }

    // ステージ内の壁やオブジェクトを配置
    if (!CreateStage())
    {
        Clear();
        return false;
    }

    return true;
}


//==================================================
// マップの解放

// グリッド内のセル情報を解放する
void Map::Clear()
{
    // 爆弾を回収して管理リストを解放
    m_bombManager.Clear(m_gridManager);

    // オブジェクトを解放
    m_gridObjectManager.Clear();

    // グリッドを解放
    m_gridManager.Clear();
}

//==================================================
// GridManagerの取得

// 管理しているGridManagerを取得する
// グリッドの情報を変更する場合に使用する
GridManager& Map::GetGridManager()
{
    return m_gridManager;
}

// 管理しているGridManagerを取得する（読み取り専用）
// グリッドの情報を参照する場合に使用する
const GridManager& Map::GetGridManager() const
{
    return m_gridManager;
}

//==================================================
// 境界壁管理クラスの取得

MapBoundary& Map::GetMapBoundary()
{
    return m_mapBoundary;
}

const MapBoundary& Map::GetMapBoundary() const
{
    return m_mapBoundary;
}


// 指定位置のオブジェクトを取得（読み取り専用）
const GridObject* Map::GetObjectAt(
    const GridPosition& position
) const
{
    return m_gridObjectManager.GetObjectAt(position);
}

//==================================================
// オブジェクトの回転

//==================================================
// オブジェクトの回転

bool Map::RotateObjectAt(
    const GridPosition& position,
    const DirectX::XMFLOAT3& rotation
)
{
    // 1. 回転対象を取得
    GridObject* object =
        m_gridObjectManager.GetObjectAt(position);

    if (object == nullptr)
    {
        return false;
    }

    const GridPosition& ownerPosition =
        object->GetPosition();

    //==========================================
    // 2. 回転後の占有範囲を計算

    GridPosition newMinOffset;
    GridPosition newMaxOffset;

    if (!object->GetCollisionBoundsForRotation(
        rotation,
        newMinOffset,
        newMaxOffset))
    {
        return false;
    }

    // オフセットから回転後のサイズを計算
    DirectX::XMINT3 newCollisionSize(
        newMaxOffset.GetX() - newMinOffset.GetX() + 1,
        newMaxOffset.GetY() - newMinOffset.GetY() + 1,
        newMaxOffset.GetZ() - newMinOffset.GetZ() + 1
    );

    //==========================================
    // 3. グリッドの占有範囲を更新

    if (!m_gridManager.UpdateSolidOccupiedRange(
        ownerPosition,
        newCollisionSize,
        newMinOffset))
    {
        return false;
    }

    //==========================================
    // 4. 回転角度を確定

    object->SetRotation(rotation);

    return true;
}


//==================================================
// ステージの作成

// ステージ内の壁やオブジェクトを配置する
// 配置に失敗した場合はfalseを返す
bool Map::CreateStage()
{
    // グリッドの範囲を取得
    GridPosition minPosition;
    GridPosition maxPosition;

    if (!m_gridManager.GetBounds(minPosition, maxPosition))
    {
        return false;
    }

    // マップ全体に床を設置
    for (int y = n_FroorDistance; y <= maxPosition.GetY(); y += n_FroorDistance)
    {
        for (int z = minPosition.GetZ(); z <= maxPosition.GetZ(); ++z)
        {
            for (int x = minPosition.GetX(); x <= maxPosition.GetX(); ++x)
            {
                if (!RegisterStageObject(
                    GridObjectType::Floor,
                    GridPosition(x, y, z)))
                {
                    return false;
                }
            }
        }
    }

    if (!RegisterStageObject(
        GridObjectType::Stage,
        GridPosition(0, -1, 0)))
    {
        return false;
    }

       // 起爆スポット
    if (!AddDetonationSpot(GridPosition(0, 0, 0)))
        return false;
    if (!AddDetonationSpot(GridPosition(1, 0, 0)))
        return false;
    if (!AddDetonationSpot(GridPosition(0, 0, -1)))
        return false;
    if (!AddDetonationSpot(GridPosition(1, 0, -1)))
        return false;


    //==================================================
    // オブジェクトの配置
    // これは3Dモデルの表示確認用の仮配置

    // Obstaclle
    if (!RegisterStageObject(
        GridObjectType::Obstaclle,
        GridPosition(2, 0, 3)))
    {
        return false;
    }
    if (!RegisterStageObject(
        GridObjectType::Obstaclle,
        GridPosition(2, 1, 3)))
    {
        return false;
    }

    // NetworkServer
    if (!RegisterStageObject(
        GridObjectType::NetworkServer,
        GridPosition(2, 0, 4)))
    {
        return false;
    }
    if (!RegisterStageObject(
        GridObjectType::NetworkServer,
        GridPosition(-3, 6, -3)))
    {
        return false;
    }

    // Generator
    if (!RegisterStageObject(
        GridObjectType::Generator,
        GridPosition(-3, 0, 3),
        DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f)))
    {
        return false;
    }


    // Computer
    if (!RegisterStageObject(
        GridObjectType::Computer,
        GridPosition(4, 0, -1),
        DirectX::XMFLOAT3(0.0f, 90.0f, 0.0f)))
    {
        return false;
    }
    if (!RegisterStageObject(
        GridObjectType::Computer,
        GridPosition(-4, 0, -4),
        DirectX::XMFLOAT3(0.0f, -90.0f, 0.0f)))
    {
        return false;
    }
    // 2階
    if (!RegisterStageObject(
        GridObjectType::Computer,
        GridPosition(-4, 6, 3),
        DirectX::XMFLOAT3(0.0f, -90.0f, 0.0f)))
    {
        return false;
    }
    if (!RegisterStageObject(
        GridObjectType::Computer,
        GridPosition(0, 6, 4),
        DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f)))
    {
        return false;
    }

    // Pillar
    if (!RegisterStageObject(
        GridObjectType::Pillar,
        GridPosition(4, 0, 4)))
    {
        return false;
    }

    // OilCan
    if (!RegisterStageObject(
        GridObjectType::OilCan,
        GridPosition(1, 0, -4)))
    {
        return false;
    }

    // Oil
    if (!RegisterStageObject(
        GridObjectType::Oil,
        GridPosition(1, 0, 4)))
    {
        return false;
    }
    if (!RegisterStageObject(
        GridObjectType::Oil,
        GridPosition(1, 0, 3)))
    {
        return false;
    }
    if (!RegisterStageObject(
        GridObjectType::Oil,
        GridPosition(-4, 0, 0)))
    {
        return false;
    }

    GridPosition playerStartPos(0, 0, 0);
    if (!m_gridManager.SetPlayer(playerStartPos))
    {
        // 配置に失敗した場合（壁やオブジェクトと被っているなど）
        return false;
    }
    return true;
}

bool Map::RegisterStageObject(
    GridObjectType type,
    const GridPosition& position,
    const DirectX::XMFLOAT3& rotation)
{
    //==========================================
    // 1. オブジェクトを生成

    if (!m_gridObjectManager.CreateObject(type, position))
    {
        return false;
    }

    // 床は通常の配置処理
    if (type == GridObjectType::Floor)
    {
        return m_gridManager.SetFloor(position);
    }

    //==========================================
    // 2. オブジェクトを取得

    GridObject* object =
        m_gridObjectManager.GetObjectAt(position);

    if (object == nullptr)
    {
        return false;
    }

    //==========================================
    // 3. 回転後の範囲を計算

    GridPosition minOffset;
    GridPosition maxOffset;

    if (!object->GetCollisionBoundsForRotation(
        rotation,
        minOffset,
        maxOffset))
    {
        return false;
    }

    // 回転後のサイズ
    DirectX::XMINT3 collisionSize(
        maxOffset.GetX() - minOffset.GetX() + 1,
        maxOffset.GetY() - minOffset.GetY() + 1,
        maxOffset.GetZ() - minOffset.GetZ() + 1
    );

    //==========================================
    // 4. オブジェクトの回転を設定

    object->SetRotation(rotation);

    //==========================================
    // 5. 回転後のサイズとオフセットで配置

    if (type == GridObjectType::Obstaclle)
    {
        return m_gridManager.SetObstaclle(
            position,
            collisionSize,
            minOffset
        );
    }

    return m_gridManager.SetObject(
        position,
        type,
        collisionSize,
        minOffset
    );
}

// エフェクトをMapへ登録する
void Map::SetEffect(Effect* pEffect)
{
    m_pEffect = pEffect;
}

// 爆発範囲内のオブジェクトを処理する
void Map::ProcessExplosion(
    const std::vector<GridPosition>& positions,
    std::vector<std::vector<GridPosition>>& outOilExplosionQueue,
    std::vector<GridPosition>* outFallingFloorPositions)
{
    //==================================================
    // オイル缶の爆発範囲を先に取得

    // 同じオイル缶の爆発範囲を重複登録しないためのリスト
    std::vector<GridObject*> processedOilCans;

    for (const GridPosition& position : positions)
    {
        GridObject* object =
            m_gridObjectManager.GetObjectAt(position);

        if (object == nullptr || object->IsDestroyed())
        {
            continue;
        }

        // オイル缶か確認
        if (object->GetType() == GridObjectType::OilCan)
        {
            // 既に処理したオイル缶か確認
            if (std::find(
                processedOilCans.begin(),
                processedOilCans.end(),
                object) != processedOilCans.end())
            {
                continue;
            }

            processedOilCans.push_back(object);

            OilCan* pOilCan = static_cast<OilCan*>(object);

            // オイル缶の爆発範囲を登録
            outOilExplosionQueue.push_back(
                pOilCan->GetExplosionPositions(m_gridManager)
            );
        }
    }

    //==================================================
    // 各オブジェクトに爆発を伝える
    // エフェクトの有無に関係なく、破壊処理そのものは必ず行う。

    m_gridObjectManager.ProcessExplosion(positions);

    //==================================================
    // 3. 破壊されたオブジェクトの基準座標を取得

    std::vector<GridPosition> destroyedObstacllePositions;
    std::vector<GridPosition> destroyedObjectPositions;

    // 落下を開始した床の座標
    std::vector<GridPosition> fallingFloorSources;

    for (const GridPosition& position : positions)
    {
        //==============================================
        // 通常オブジェクトを確認

        GridObject* object =
            m_gridObjectManager.GetObjectAt(position);

        if (object != nullptr && object->IsDestroyed())
        {
            // GridPositionは複数マスオブジェクトの基準座標
            const GridPosition ownerPosition = object->GetPosition();
            const GridObjectType objectType = object->GetType();

            if (objectType == GridObjectType::Obstaclle)
            {
                // 壁の重複登録を防止
                if (std::find(
                    destroyedObstacllePositions.begin(),
                    destroyedObstacllePositions.end(),
                    ownerPosition) == destroyedObstacllePositions.end())
                {
                    destroyedObstacllePositions.push_back(ownerPosition);
                }
            }
            else
            {
                // 通常オブジェクトの重複登録を防止
                const bool isNewDestroyedObject =
                    std::find(
                        destroyedObjectPositions.begin(),
                        destroyedObjectPositions.end(),
                        ownerPosition) == destroyedObjectPositions.end();

                if (isNewDestroyedObject)
                {
                    destroyedObjectPositions.push_back(ownerPosition);

                    // エフェクトブランチにあった対象だけ再生する。
                    // 複数マスのオブジェクトでも基準座標で一度だけ再生する。
                    if (objectType == GridObjectType::Pillar ||
                        objectType == GridObjectType::Generator ||
                        objectType == GridObjectType::Computer ||
                        objectType == GridObjectType::NetworkServer ||
                        objectType == GridObjectType::OilCan)
                    {
                        PlayObjectEffect(ownerPosition, objectType);
                    }
                }
            }
        }

        //==============================================
        // 床を確認

        GridObject* floorObject =
            m_gridObjectManager.GetFloorAt(position);

        if (floorObject != nullptr)
        {
            Floor* floor = static_cast<Floor*>(floorObject);

            // 落下中の床を取得
            if (floor->IsFalling())
            {
                const GridPosition& floorPosition =
                    floor->GetPosition();

                // 重複登録を防止
                if (std::find(
                    fallingFloorSources.begin(),
                    fallingFloorSources.end(),
                    floorPosition) == fallingFloorSources.end())
                {
                    fallingFloorSources.push_back(floorPosition);
                }
            }
        }
    }

    //==================================================
    // 3.1. 落下する床の経路を取得

    if (outFallingFloorPositions != nullptr)
    {
        GridPosition gridMin;
        GridPosition gridMax;

        if (m_gridManager.GetBounds(gridMin, gridMax))
        {
            for (const GridPosition& floorPosition :
                fallingFloorSources)
            {
                int landingY = gridMin.GetY();

                //======================================
                // 下方向にある安定した床を探す

                for (int y = floorPosition.GetY() - 1;
                    y >= gridMin.GetY();
                    --y)
                {
                    GridPosition belowPosition(
                        floorPosition.GetX(),
                        y,
                        floorPosition.GetZ()
                    );

                    GridObject* lowerFloorObject =
                        m_gridObjectManager.GetFloorAt(belowPosition);

                    if (lowerFloorObject == nullptr)
                    {
                        continue;
                    }

                    Floor* lowerFloor =
                        static_cast<Floor*>(lowerFloorObject);

                    // 落下中ではない床を着地点にする
                    if (!lowerFloor->IsFalling() &&
                        m_gridManager.HasFloor(belowPosition))
                    {
                        landingY = y + 1;
                        break;
                    }
                }

                //======================================
                // 落下経路を登録

                for (int y = floorPosition.GetY();
                    y >= landingY;
                    --y)
                {
                    GridPosition fallingPosition(
                        floorPosition.GetX(),
                        y,
                        floorPosition.GetZ()
                    );

                    if (std::find(
                        outFallingFloorPositions->begin(),
                        outFallingFloorPositions->end(),
                        fallingPosition) ==
                        outFallingFloorPositions->end())
                    {
                        outFallingFloorPositions->push_back(
                            fallingPosition
                        );
                    }
                }
            }
        }
    }

    //==================================================
    // グリッドから占有情報を削除

    // 壁を削除
    for (const GridPosition& position : destroyedObstacllePositions)
    {
        m_gridManager.RemoveObstaclle(position);
    }

    // 通常オブジェクトを削除
    for (const GridPosition& position : destroyedObjectPositions)
    {
        m_gridManager.RemoveObject(position);
    }

    // 落下を開始した床を元の位置から取り除く
    for (const GridPosition& position : fallingFloorSources)
    {
        m_gridManager.RemoveFloor(position);
    }

    //==================================================
    // 破壊されたオブジェクトを管理リストから削除

    m_gridObjectManager.RemoveDestroyedObjects();
    if (!destroyedObstacllePositions.empty() ||
        !destroyedObjectPositions.empty() ||
        !fallingFloorSources.empty())
    {
        // 破壊オブジェクトの効果音
        PlayGameSe(SeId::ObjectDestroy);
    }
}


//==================================================
// 時間差連鎖爆発の処理
// 通常爆発・オイル缶爆発・爆弾の追加連鎖をまとめて処理する

void Map::ProcessTimedExplosion(
    const std::vector<GridPosition>& positions)
{
    // オイル缶の追加爆発範囲
    std::vector<std::vector<GridPosition>> oilExplosionQueue;

    // プレイヤーの死亡判定に使用する全爆発範囲
    std::vector<GridPosition> allDangerousPositions;

    // 落下する床の経路
    std::vector<GridPosition> fallingFloorPositions;

    //==============================================
    // 爆発範囲を重複なしで登録する処理

    auto AddUniquePositions =
        [](std::vector<GridPosition>& destination,
            const std::vector<GridPosition>& source)
        {
            for (const GridPosition& position : source)
            {
                auto it = std::find(
                    destination.begin(),
                    destination.end(),
                    position
                );

                if (it == destination.end())
                {
                    destination.push_back(position);
                }
            }
        };

    //==============================================
    // 1. 通常爆弾の爆発範囲を登録

    AddUniquePositions(
        allDangerousPositions,
        positions
    );

    // 通常オブジェクトを破壊し、オイル缶を検出
    ProcessExplosion(
        positions,
        oilExplosionQueue,
        &fallingFloorPositions
    );

    //==============================================
    // 2. オイル缶の追加爆発を順番に処理

    size_t oilIndex = 0;

    while (oilIndex < oilExplosionQueue.size())
    {
        // 今回処理するオイル缶の爆発範囲
        // vectorの再確保による参照無効化を防ぐためコピーする
        std::vector<GridPosition> oilPositions =
            oilExplosionQueue[oilIndex];

        ++oilIndex;

        //==========================================
        // 3. 死亡判定用の爆発範囲に追加

        AddUniquePositions(
            allDangerousPositions,
            oilPositions
        );

        //==========================================
        // 4. オイル缶の爆発範囲にある爆弾を連鎖登録

        m_bombManager.EnqueueChainBombs(
            oilPositions
        );

        //==========================================
        // 5. オイル缶の爆発範囲内のオブジェクトを処理

        // ここで別のオイル缶が見つかれば、
        // oilExplosionQueueに追加される
        ProcessExplosion(
            oilPositions,
            oilExplosionQueue,
            &fallingFloorPositions
        );
    }

    //==============================================
    // 6. 落下する床の経路を死亡判定に追加

    AddUniquePositions(
        allDangerousPositions,
        fallingFloorPositions
    );

    // 床の落下経路だけを別に保存
    m_currentFallingFloorPositions =
        fallingFloorPositions;

    // 今回発生したすべての危険座標を保存
    m_currentDangerousPositions =
        allDangerousPositions;
}

//==================================================
// 爆弾の管理

//==================================================
// 回転を指定せずに爆弾を設置する

//bool Map::AddBomb(
//    const GridPosition& position,
//    BombInventory& inventory)
//{
//    return AddBomb(
//        position,
//        DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f),
//        inventory
//    );
//}

//==================================================
// 回転を指定して爆弾を設置する

bool Map::AddBomb(
    const GridPosition& position,
    const DirectX::XMFLOAT3& rotation,
    BombInventory& inventory)
{
    return m_bombManager.AddBomb(
        position,
        rotation,
        m_gridManager,
        inventory
    );
}

// 爆弾を回収する
bool Map::RemoveBombAt(
    const GridPosition& position,
    BombInventory& inventory)
{
    return m_bombManager.RemoveBombAt(
        position,
        m_gridManager,
        inventory
    );
}

// 指定位置の爆弾を取得する
Bomb* Map::GetBombAt(
    const GridPosition& position)
{
    return m_bombManager.GetBombAt(position);
}

const Bomb* Map::GetBombAt(
    const GridPosition& position) const
{
    return m_bombManager.GetBombAt(position);
}

// 指定位置に爆弾があるか
bool Map::HasBombAt(
    const GridPosition& position) const
{
    return m_bombManager.HasBombAt(position);
}

// 設置済み爆弾の数
int Map::GetBombCount() const
{
    return m_bombManager.GetBombCount();
}

//==================================================
// 爆弾の起爆・連鎖爆発
bool Map::DetonateBombAt(
    const GridPosition& position,
    std::vector<GridPosition>* outAffectedPositions)
{
    // 爆発範囲の記録を初期化
    if (outAffectedPositions != nullptr)
    {
        outAffectedPositions->clear();
    }


    // 最初に起爆する爆弾を取得
    Bomb* pFirstBomb = m_bombManager.GetBombAt(position);

    // 爆弾が存在しない場合
    if (pFirstBomb == nullptr)
    {
        return false;
    }

    // 設置されていない爆弾は起爆できない
    if (!pFirstBomb->IsPlaced())
    {
        return false;
    }

    // すでに爆発している場合
    if (pFirstBomb->IsExploded())
    {
        return false;
    }

    //==================================================
    // 連鎖爆発の待機リスト

    std::vector<GridPosition> explosionQueue;

    // 最初の爆弾を登録
    explosionQueue.push_back(position);

    // 次に処理する位置
    size_t currentIndex = 0;

    // オイル缶の追加爆発範囲を保存する
    std::vector<std::vector<GridPosition>> oilExplosionQueue;

    // 破壊された床の落下経路を保存
    std::vector<GridPosition> fallingFloorPositions;

    //==================================================
    // 連鎖爆発の処理

    while (currentIndex < explosionQueue.size())
    {
        // 次の爆弾の位置を取得
        GridPosition currentPosition =
            explosionQueue[currentIndex];

        ++currentIndex;

        // 爆弾を取得
        Bomb* pBomb =
            m_bombManager.GetBombAt(currentPosition);

        if (pBomb == nullptr)
        {
            continue;
        }

        // 設置されていない爆弾は無視
        if (!pBomb->IsPlaced())
        {
            continue;
        }

        // 二重起爆を防止
        if (!pBomb->TryExplode())
        {
            continue;
        }

        // 爆弾本体の位置で爆発エフェクトを再生
        PlayExplosionEffect(currentPosition);

        //==================================================
        // 爆発範囲を取得

        std::vector<GridPosition> affectedPositions =
            pBomb->GetAffectedPositions(m_gridManager);

        //==================================================
        // 爆発したマスを記録

        if (outAffectedPositions != nullptr)
        {
            for (const GridPosition& affectedPosition : affectedPositions)
            {
                // すでに記録されているマスか確認
                auto it = std::find(
                    outAffectedPositions->begin(),
                    outAffectedPositions->end(),
                    affectedPosition
                );

                // 未登録なら追加
                if (it == outAffectedPositions->end())
                {
                    outAffectedPositions->push_back(affectedPosition);
                }
            }
        }

        //==================================================
        // 爆発範囲内の爆弾を連鎖対象に登録

        for (const GridPosition& affectedPosition :
            affectedPositions)
        {
            // 爆弾を取得
            Bomb* pChainBomb =
                m_bombManager.GetBombAt(affectedPosition);

            // 爆弾がなければ無視
            if (pChainBomb == nullptr)
            {
                continue;
            }

            // 設置されていない爆弾は無視
            if (!pChainBomb->IsPlaced())
            {
                continue;
            }

            // すでに爆発している爆弾は無視
            if (pChainBomb->IsExploded())
            {
                continue;
            }

            // すでに待機リストに登録されているか確認
            auto it = std::find(
                explosionQueue.begin(),
                explosionQueue.end(),
                affectedPosition
            );

            // 未登録の場合だけ追加
            if (it == explosionQueue.end())
            {
                explosionQueue.push_back(affectedPosition);
            }
        }

        //==================================================
        // 爆発範囲内のオブジェクトを処理

        ProcessExplosion(
            affectedPositions,
            oilExplosionQueue,
            &fallingFloorPositions
        );

        //==================================================
        // オイル缶の爆発処理

        size_t oilIndex = 0;

        while (oilIndex < oilExplosionQueue.size())
        {
            // オイル缶の爆発範囲を取得
            std::vector<GridPosition> oilPositions =
                oilExplosionQueue[oilIndex];

            ++oilIndex;

            //==============================================
            // プレイヤーの死亡判定用に爆発範囲を記録

            if (outAffectedPositions != nullptr)
            {
                for (const GridPosition& oilPosition : oilPositions)
                {
                    auto it = std::find(
                        outAffectedPositions->begin(),
                        outAffectedPositions->end(),
                        oilPosition
                    );

                    if (it == outAffectedPositions->end())
                    {
                        outAffectedPositions->push_back(oilPosition);
                    }
                }
            }

            //==============================================
            // 爆発範囲内の爆弾を連鎖対象に登録

            for (const GridPosition& oilPosition : oilPositions)
            {
                Bomb* pChainBomb =
                    m_bombManager.GetBombAt(oilPosition);

                if (pChainBomb == nullptr)
                    continue;

                if (!pChainBomb->IsPlaced())
                    continue;

                if (pChainBomb->IsExploded())
                    continue;

                // すでに待機リストにあるか確認
                auto it = std::find(
                    explosionQueue.begin(),
                    explosionQueue.end(),
                    oilPosition
                );

                if (it == explosionQueue.end())
                {
                    explosionQueue.push_back(oilPosition);
                }
            }

            //==============================================
            // オイル缶の爆発範囲内のオブジェクトを処理

            ProcessExplosion(
                oilPositions,
                oilExplosionQueue,
                &fallingFloorPositions
            );
        }
    }

    //==================================================
    // すべての連鎖爆発が終わったら爆弾を削除

    m_bombManager.RemoveExplodedBombs(m_gridManager);

    // 落下した床の経路を死亡判定用の範囲に追加
    if (outAffectedPositions != nullptr)
    {
        for (const GridPosition& position : fallingFloorPositions)
        {
            if (std::find(
                outAffectedPositions->begin(),
                outAffectedPositions->end(),
                position) == outAffectedPositions->end())
            {
                outAffectedPositions->push_back(position);
            }
        }
    }

    return true;
}

// 起爆スポットを登録
bool Map::AddDetonationSpot(const GridPosition& position)
{
    // マップの範囲外なら登録しない
    if (!m_gridManager.IsInside(position))
        return false;

    // 同じ座標への重複登録を防止
    for (const DetonationSpot& spot : m_detonationSpots)
    {
        if (spot.GetPosition() == position)
            return false;
    }

    m_detonationSpots.emplace_back(position);

    return true;
}

// 起爆スポット一覧を取得
const std::vector<DetonationSpot>& Map::GetDetonationSpots() const
{
    return m_detonationSpots;
}


//==================================================
// Undo処理

// マップ全体の状態を保存
bool Map::SaveUndoState()
{
    // グリッドの状態を保存
    if (!m_gridManager.SaveUndoState())
    {
        return false;
    }

    // オブジェクトの状態を保存
    if (!m_gridObjectManager.SaveUndoState())
    {
        m_gridManager.DiscardUndoState();
        return false;
    }

    // 爆弾の状態を保存
    if (!m_bombManager.SaveUndoState())
    {
        m_gridManager.DiscardUndoState();
        m_gridObjectManager.DiscardUndoState();
        return false;
    }

    return true;
}


//==================================================
// 保存した状態に戻す

bool Map::RestoreUndoState()
{
    // グリッドの状態を復元
    if (!m_gridManager.RestoreUndoState())
    {
        return false;
    }

    // オブジェクトの状態を復元
    if (!m_gridObjectManager.RestoreUndoState())
    {
        return false;
    }

    // 爆弾の状態を復元
    if (!m_bombManager.RestoreUndoState())
    {
        return false;
    }

    return true;
}


//==================================================
// Undo用の保存データを破棄

void Map::DiscardUndoState()
{
    m_gridManager.DiscardUndoState();
    m_gridObjectManager.DiscardUndoState();
    m_bombManager.DiscardUndoState();
}


//==================================================
// 起爆スポットから連鎖爆発を開始する

bool Map::StartDetonationFromSpots(float stepDelay)
{
    m_currentDangerousPositions.clear();

    m_currentFallingFloorPositions.clear();

    // 起爆スポットの座標一覧を作成
    std::vector<GridPosition> spotPositions;

    spotPositions.reserve(m_detonationSpots.size());

    for (const DetonationSpot& spot : m_detonationSpots)
    {
        spotPositions.push_back(spot.GetPosition());
    }

    // 起爆前の爆弾位置を記録（時間差爆発エフェクト用）
    const std::vector<GridPosition> bombPositionsBefore =
        CaptureUnexplodedBombPositions(*this);

    // 最初の爆発範囲
    std::vector<GridPosition> firstExploded;

    // BombManagerで時間差連鎖を開始
    bool started = m_bombManager.StartDetonation(
        m_gridManager,
        stepDelay,
        &spotPositions,
        &firstExploded
    );

    if (started)
    {
        // 爆発した爆弾の設置位置でエフェクトを再生
        PlayNewlyExplodedBombEffects(*this, bombPositionsBefore);
    }

    // 最初の爆発が発生した場合
    if (started && !firstExploded.empty())
    {
        ProcessTimedExplosion(firstExploded);
    }

    return started;
}
//==================================================
// 毎フレーム更新（一定時間ごとに1個ずつ連鎖爆発させる）
void Map::Update(float dt)
{
    // 前フレームの危険座標をクリア
    m_currentDangerousPositions.clear();

    // 前フレームの床落下経路をクリア
    m_currentFallingFloorPositions.clear();

    // 更新前の爆弾位置を記録（今回爆発する爆弾の特定用）
    const std::vector<GridPosition> bombPositionsBefore =
        CaptureUnexplodedBombPositions(*this);

    // 今回爆発した範囲
    std::vector<GridPosition> explodedPositions;

    // BombManagerの時間差連鎖を更新
    m_bombManager.Update(
        dt,
        m_gridManager,
        &explodedPositions
    );

    // 実際に爆発した爆弾本体の位置でエフェクトを再生
    PlayNewlyExplodedBombEffects(*this, bombPositionsBefore);

    // 爆発が発生した場合
    if (!explodedPositions.empty())
    {
        ProcessTimedExplosion(explodedPositions);
    }
}

// 現在のフレームで発生した床の落下経路を取得
const std::vector<GridPosition>&
Map::GetCurrentFallingFloorPositions() const
{
    return m_currentFallingFloorPositions;
}

// 連鎖爆発中かどうかを返す
bool Map::IsDetonating() const
{
    return m_bombManager.IsDetonating();
}

// 現在のフレームで発生した危険座標リストを返す
const std::vector<GridPosition>& Map::GetCurrentDangerousPositions() const
{
    return m_currentDangerousPositions;
}

//==================================================
// エフェクト再生

void Map::PlayExplosionEffect(const GridPosition position)
{
    if (m_pEffect == nullptr)
    {
        return;
    }

    DirectX::XMFLOAT3 worldPos = { 0.0f, 0.0f, 0.0f };
    if (!m_gridManager.GridToWorld(position, worldPos))
    {
        return;
    }

    Effekseer::Handle handle =
        m_pEffect->Play("Bomef.efkefc", worldPos.x, worldPos.y, worldPos.z);

    if (handle >= 0)
    {
        const DirectX::XMFLOAT3 rotation = { 0.0f, 0.0f, 0.0f };
        const DirectX::XMFLOAT3 scale = { 1.0f, 1.0f, 1.0f };
        m_pEffect->SetTransform(handle, worldPos, rotation, scale);
    }
}

void Map::PlayObjectEffect(
    const GridPosition position,
    GridObjectType type)
{
    // Effectが設定されていなければ何もしない
    if (m_pEffect == nullptr)
    {
        return;
    }

    // 破壊対象のオブジェクトを確認
    GridObject* object =
        m_gridObjectManager.GetObjectAt(position);

    if (object == nullptr ||
        object->GetType() != type ||
        !object->IsDestroyed())
    {
        return;
    }

    DirectX::XMFLOAT3 worldPos = { 0.0f, 0.0f, 0.0f };
    if (!m_gridManager.GridToWorld(position, worldPos))
    {
        return;
    }

    Effekseer::Handle handle =
        m_pEffect->Play("Bomef.efkefc", worldPos.x, worldPos.y, worldPos.z);

    if (handle >= 0)
    {
        const DirectX::XMFLOAT3 rotation = { 0.0f, 0.0f, 0.0f };
        const DirectX::XMFLOAT3 scale = { 1.0f, 1.0f, 1.0f };
        m_pEffect->SetTransform(handle, worldPos, rotation, scale);
    }
}

int Map::GetGeneratorCount() const
{
    return m_gridObjectManager.GetGeneratorCount();
}

int Map::GetComputerCount() const
{
    return m_gridObjectManager.GetComputerCount();
}

int Map::GetNetworkServerCount() const
{
    return m_gridObjectManager.GetNetworkServerCount();
}

int Map::GetRemainingTargetCount() const
{
    return m_gridObjectManager.GetRemainingTargetCount();
}


// 階層間の床の間隔を取得
int Map::GetFloorDistance() const
{
    return n_FroorDistance;
}