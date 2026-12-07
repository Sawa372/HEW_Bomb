#include "Map.h"
#include "GridObject.h"
#include "GridObjectType.h"
#include "Bomb.h"
#include "OilCan.h"

#include <algorithm>

// コンストラクタ
// GridManagerを初期化する
Map::Map()
    : m_gridManager()
    , m_gridObjectManager()
    , m_bombManager()
    , n_FroorDistance(0)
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
    n_FroorDistance = 6;

    // マップの最小座標
    const GridPosition minPosition(-4, -1, -4);

    // マップの最大座標
    const GridPosition maxPosition(4, 10, 4);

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

// 指定位置のオブジェクトを取得（読み取り専用）
const GridObject* Map::GetObjectAt(
    const GridPosition& position
) const
{
    return m_gridObjectManager.GetObjectAt(position);
}

//==================================================
// オブジェクトの回転

bool Map::RotateObjectAt(
    const GridPosition& position,
    const DirectX::XMFLOAT3& rotation
)
{
    //==========================================
    // 1. 回転対象のオブジェクトを取得

    GridObject* object =
        m_gridObjectManager.GetObjectAt(position);

    if (object == nullptr)
    {
        return false;
    }

    // オブジェクトの基準座標を取得
    const GridPosition& ownerPosition =
        object->GetPosition();

    //==========================================
    // 2. 回転後の当たり判定サイズを計算

    DirectX::XMINT3 newCollisionSize;

    if (!object->GetCollisionSizeForRotation(
        rotation,
        newCollisionSize))
    {
        return false;
    }

    //==========================================
    // 3. グリッドの占有範囲を更新

    // 回転後の範囲に配置できない場合は失敗
    if (!m_gridManager.UpdateSolidOccupiedRange(
        ownerPosition,
        newCollisionSize))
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
    /*for (int y = minPosition.GetY(); y <= maxPosition.GetY(); y += n_FroorDistance)
    {
        for (int z = minPosition.GetZ(); z <= maxPosition.GetZ(); ++z)
        {
            for (int x = minPosition.GetX(); x <= maxPosition.GetX(); ++x)
            {*/
                if (!RegisterStageObject(
                    GridObjectType::Floor,
                    GridPosition(0, -1, 0)))
                {
                    return false;
                }
 /*           }
        }
    }*/
    // 起爆スポット
    if (!AddDetonationSpot(GridPosition(0, 0, 0)))
        return false;


    //==================================================
    // オブジェクトの配置
    // これは3Dモデルの表示確認用の仮配置

    // Wall
    if (!RegisterStageObject(
        GridObjectType::Wall,
        GridPosition(1, 0, 1)))
    {
        return false;
    }

    // NetworkServer
    if (!RegisterStageObject(
        GridObjectType::NetworkServer,
        GridPosition(4, 0, -3)))
    {
        return false;
    }

    // Generator
    if (!RegisterStageObject(
        GridObjectType::Generator,
        GridPosition(3, 0, 2),
        DirectX::XMFLOAT3(0.0f, 90.0f, 0.0f)))
    {
        return false;
    }

    // Computer
    if (!RegisterStageObject(
        GridObjectType::Computer,
        GridPosition(3, 0, -1)))
    {
        return false;
    }

    // Pillar
    if (!RegisterStageObject(
        GridObjectType::Pillar,
        GridPosition(-4, 0, 1)))
    {
        return false;
    }

    // OilCan
    if (!RegisterStageObject(
        GridObjectType::OilCan,
        GridPosition(-2, 0, 1)))
    {
        return false;
    }

    // Oil
    if (!RegisterStageObject(
        GridObjectType::Oil,
        GridPosition(-3, 0, 1)))
    {
        return false;
    }
    if (!RegisterStageObject(
        GridObjectType::Oil,
        GridPosition(-1, 0, 2)))
    {
        return false;
    }
    if (!RegisterStageObject(
        GridObjectType::Oil,
        GridPosition(-1, 0, 3)))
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
    // 2. 生成したオブジェクトを取得

    GridObject* object =
        m_gridObjectManager.GetObjectAt(position);

    if (object == nullptr)
    {
        return false;
    }

    //==========================================
    // 3. 回転後のサイズを先に計算

    DirectX::XMINT3 rotatedCollisionSize;

    if (!object->GetCollisionSizeForRotation(
        rotation,
        rotatedCollisionSize))
    {
        return false;
    }

    //==========================================
    // 4. オブジェクトの回転を設定

    object->SetRotation(rotation);

    // 回転後の当たり判定サイズを取得
    const DirectX::XMINT3& collisionSize =
        object->GetCollisionSize();

    //==========================================
    // 5. 回転後のサイズでグリッドに登録

    bool isPlaced = false;

    if (type == GridObjectType::Wall)
    {
        isPlaced = m_gridManager.SetWall(
            position,
            collisionSize
        );
    }
    else
    {
        isPlaced = m_gridManager.SetObject(
            position,
            type,
            collisionSize
        );
    }

    return isPlaced;
}
// 爆発範囲内のオブジェクトを処理する
void Map::ProcessExplosion(
    const std::vector<GridPosition>& positions,
    std::vector<std::vector<GridPosition>>& outOilExplosionQueue)
{
    //==================================================
    // 1. オイル缶の爆発範囲を先に取得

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
    // 2. 各オブジェクトに爆発を伝える

    m_gridObjectManager.ProcessExplosion(positions);

    //==================================================
    // 3. 破壊されたオブジェクトの中心座標を取得

    std::vector<GridPosition> destroyedWallPositions;
    std::vector<GridPosition> destroyedObjectPositions;
    std::vector<GridPosition> destroyedFloorPositions;

    for (const GridPosition& position : positions)
    {
        //==============================================
        // 通常オブジェクトを確認

        GridObject* object =
            m_gridObjectManager.GetObjectAt(position);

        if (object != nullptr && object->IsDestroyed())
        {
            // オブジェクトの中心座標を取得
            GridPosition ownerPosition = object->GetPosition();

            if (object->GetType() == GridObjectType::Wall)
            {
                // 壁の重複登録を防止
                if (std::find(
                    destroyedWallPositions.begin(),
                    destroyedWallPositions.end(),
                    ownerPosition) == destroyedWallPositions.end())
                {
                    destroyedWallPositions.push_back(ownerPosition);
                }
            }
            else
            {
                // 通常オブジェクトの重複登録を防止
                if (std::find(
                    destroyedObjectPositions.begin(),
                    destroyedObjectPositions.end(),
                    ownerPosition) == destroyedObjectPositions.end())
                {
                    destroyedObjectPositions.push_back(ownerPosition);
                }
            }
        }

        //==============================================
        // 床を確認

        GridObject* floor =
            m_gridObjectManager.GetFloorAt(position);

        if (floor != nullptr && floor->IsDestroyed())
        {
            if (std::find(
                destroyedFloorPositions.begin(),
                destroyedFloorPositions.end(),
                position) == destroyedFloorPositions.end())
            {
                destroyedFloorPositions.push_back(position);
            }
        }
    }

    //==================================================
    // 4. グリッドから占有情報を削除

    // 壁を削除
    for (const GridPosition& position : destroyedWallPositions)
    {
        m_gridManager.RemoveWall(position);
    }

    // 通常オブジェクトを削除
    for (const GridPosition& position : destroyedObjectPositions)
    {
        m_gridManager.RemoveObject(position);
    }

    // 床を削除
    for (const GridPosition& position : destroyedFloorPositions)
    {
        m_gridManager.RemoveFloor(position);
    }

    //==================================================
    // 5. 破壊されたオブジェクトを管理リストから削除

    m_gridObjectManager.RemoveDestroyedObjects();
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

        ProcessExplosion(affectedPositions, oilExplosionQueue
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
                oilExplosionQueue
            );
        }
    }

    //==================================================
    // すべての連鎖爆発が終わったら爆弾を削除

    m_bombManager.RemoveExplodedBombs(m_gridManager);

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
// 起爆スポットから連鎖爆発を開始する（Eキー押下時に呼び出し）
bool Map::StartDetonationFromSpots(float stepDelay)
{
    m_currentDangerousPositions.clear();

    // 起爆スポットの座標一覧を作成してBombManagerへ渡す
    std::vector<GridPosition> spotPositions;
    spotPositions.reserve(m_detonationSpots.size());
    for (const DetonationSpot& spot : m_detonationSpots)
    {
        spotPositions.push_back(spot.GetPosition());
    }

    // 先頭1個目を即座に起爆し、その爆発範囲を受け取る
    std::vector<GridPosition> firstExploded;
    bool started = m_bombManager.StartDetonation(
        m_gridManager,
        stepDelay,
        &spotPositions,
        &firstExploded
    );

    if (started && !firstExploded.empty())
    {
        // 1個目の爆発範囲にあるオブジェクトを破壊し、プレイヤー死亡判定用に記録
        ProcessExplosion(firstExploded);
        m_currentDangerousPositions = firstExploded;
    }

    return started;
}

//==================================================
// 毎フレーム更新（一定時間ごとに1個ずつ連鎖爆発させる）
void Map::Update(float dt)
{
    // 前フレームの危険座標をクリア（今フレームで爆発したマスのみ記録する）
    m_currentDangerousPositions.clear();

    // BombManagerのディレイタイマーを進め、爆発が発生したマスを取得
    std::vector<GridPosition> explodedPositions;
    m_bombManager.Update(dt, m_gridManager, &explodedPositions);

    if (!explodedPositions.empty())
    {
        // 今回の爆弾の爆発範囲にあるオブジェクトを破壊し、危険座標として保持
        ProcessExplosion(explodedPositions);
        m_currentDangerousPositions = explodedPositions;
    }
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