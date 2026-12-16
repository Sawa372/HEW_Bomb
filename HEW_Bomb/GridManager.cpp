#include <cstdlib>
#include <cmath>
#include <climits>

#include "GridManager.h"

// コンストラクタ
// 各メンバ変数を初期値に設定する
GridManager::GridManager()
    : m_minPosition(0, 0, 0)
    , m_width(0)
    , m_height(0)
    , m_depth(0)
    , m_cellSize(1.0f, 1.0f, 1.0f)
    , m_gridOrigin(0.0f, 0.0f, 0.0f)
    , m_savedMinPosition(0, 0, 0)
    , m_savedWidth(0)
    , m_savedHeight(0)
    , m_savedDepth(0)
    , m_savedCellSize(1.0f, 1.0f, 1.0f)
    , m_savedGridOrigin(0.0f, 0.0f, 0.0f)
    , m_hasSavedState(false)
{
}

// デストラクタ
// グリッドのセル情報を解放する
GridManager::~GridManager()
{
    Clear();
}


//==================================================
// グリッドの範囲取得

// グリッドの最小座標と最大座標を取得する
// グリッドが初期化されていない場合はfalseを返す
bool GridManager::GetBounds(
    GridPosition& minPosition,
    GridPosition& maxPosition
) const
{
    // グリッドが初期化されていない場合は取得できない
    if (m_cells.empty())
    {
        return false;
    }

    // グリッドの最小座標を取得
    minPosition = m_minPosition;

    // 最小座標と各方向のマス数から最大座標を計算
    maxPosition.Set(
        m_minPosition.GetX() + m_width - 1,
        m_minPosition.GetY() + m_height - 1,
        m_minPosition.GetZ() + m_depth - 1
    );

    return true;
}


//==================================================
// グリッドの初期化

// 指定した幅・高さ・奥行きでグリッドを作成する
// 座標の開始位置は(0, 0, 0)となる
bool GridManager::Initialize(int width, int height, int depth)
{
    // 各方向のサイズが1未満の場合は作成できない
    if (width <= 0 || height <= 0 || depth <= 0)
    {
        return false;
    }

    // 最小座標を(0, 0, 0)として、範囲指定による初期化を行う
    return Initialize(
        GridPosition(0, 0, 0),
        GridPosition(width - 1, height - 1, depth - 1)
    );
}

// 指定した最小座標から最大座標までの範囲でグリッドを作成する
// マイナス座標を含む範囲にも対応する
bool GridManager::Initialize(
    const GridPosition& minPosition,
    const GridPosition& maxPosition
)
{
    // 範囲の確認

    // 最小座標が最大座標を超えている場合は作成できない
    if (minPosition.GetX() > maxPosition.GetX() ||
        minPosition.GetY() > maxPosition.GetY() ||
        minPosition.GetZ() > maxPosition.GetZ())
    {
        return false;
    }

    // グリッドのサイズ計算

    // 最大座標と最小座標から各方向のマス数を計算する
    // long longを使用して、計算途中のintのオーバーフローを防ぐ
    long long width =
        static_cast<long long>(maxPosition.GetX()) -
        minPosition.GetX() + 1;

    long long height =
        static_cast<long long>(maxPosition.GetY()) -
        minPosition.GetY() + 1;

    long long depth =
        static_cast<long long>(maxPosition.GetZ()) -
        minPosition.GetZ() + 1;

    // 各方向のマス数がintで扱える範囲か確認する
    if (width > INT_MAX || height > INT_MAX || depth > INT_MAX)
    {
        return false;
    }

    // グリッド全体のマス数がintで扱える範囲か確認する
    // 配列のインデックス計算で使用するため、上限を超える場合は作成しない
    if (width * height > INT_MAX ||
        width * height * depth > INT_MAX)
    {
        return false;
    }

    // グリッドの作成準備

    // 古いグリッドのセル情報を解放
    Clear();

    // 新しいグリッドの最小座標を保存
    m_minPosition = minPosition;

    // 各方向のマス数を保存
    m_width = static_cast<int>(width);
    m_height = static_cast<int>(height);
    m_depth = static_cast<int>(depth);

    // グリッド全体に必要なセル数を事前に確保する
    m_cells.reserve(
        static_cast<size_t>(m_width) *
        m_height *
        m_depth
    );

    // グリッドの作成

    // Y・Z・Xの順番でマスを作成する
    for (int y = 0; y < m_height; ++y)
    {
        for (int z = 0; z < m_depth; ++z)
        {
            for (int x = 0; x < m_width; ++x)
            {
                // 最小座標を基準に、実際のグリッド座標を設定する
                m_cells.emplace_back(
                    GridPosition(
                        minPosition.GetX() + x,
                        minPosition.GetY() + y,
                        minPosition.GetZ() + z
                    )
                );
            }
        }
    }

    return true;
}

// グリッドの解放

// グリッド内のセルと範囲情報をクリアする
// セルサイズとワールド原点の設定は保持する
void GridManager::Clear()
{
    // すべてのセル情報を削除する
    m_cells.clear();

    // 最小座標を初期値に戻す
    m_minPosition.Set(0, 0, 0);

    // グリッドのサイズを0に戻す
    m_width = 0;
    m_height = 0;
    m_depth = 0;

    DiscardUndoState();
}


//==================================================
// グリッドのサイズ取得

// グリッドのX方向のマス数を取得する
int GridManager::GetWidth() const
{
    return m_width;
}

// グリッドのY方向のマス数を取得する
int GridManager::GetHeight() const
{
    return m_height;
}

// グリッドのZ方向のマス数を取得する
int GridManager::GetDepth() const
{
    return m_depth;
}


//==================================================
// グリッドの範囲判定

// 指定した座標がグリッドの範囲内にあるか確認する
bool GridManager::IsInside(const GridPosition& position) const
{
    // 座標をlong longに変換して、範囲計算時のオーバーフローを防ぐ
    long long x = position.GetX();
    long long y = position.GetY();
    long long z = position.GetZ();

    long long minX = m_minPosition.GetX();
    long long minY = m_minPosition.GetY();
    long long minZ = m_minPosition.GetZ();

    // 各座標が最小座標以上、最小座標+マス数未満なら範囲内
    return
        x >= minX && x < minX + m_width &&
        y >= minY && y < minY + m_height &&
        z >= minZ && z < minZ + m_depth;
}


//==================================================
// セルの取得

// 指定した座標のマスを取得する
// 範囲外の場合はnullptrを返す
GridCell* GridManager::GetCell(const GridPosition& position)
{
    // グリッドの範囲外なら取得できない
    if (!IsInside(position))
    {
        return nullptr;
    }

    // グリッド座標に対応する配列のセルを返す
    return &m_cells[GetIndex(position)];
}

// 指定した座標のマスを取得する（読み取り専用）
// 範囲外の場合はnullptrを返す
const GridCell* GridManager::GetCell(const GridPosition& position) const
{
    // グリッドの範囲外なら取得できない
    if (!IsInside(position))
    {
        return nullptr;
    }

    // グリッド座標に対応する配列のセルを返す
    return &m_cells[GetIndex(position)];
}

// グリッド内のすべてのマスを取得する（読み取り専用）
const std::vector<GridCell>& GridManager::GetCells() const
{
    return m_cells;
}


//==================================================
// マスの状態確認

// 指定したマスに壁があるか確認する
// 範囲外の場合は壁があるものとして扱う
bool GridManager::IsObstaclle(const GridPosition& position) const
{
    const GridCell* cell = GetCell(position);

    // 範囲外への移動や配置を防ぐため、範囲外は壁として扱う
    if (cell == nullptr)
    {
        return true;
    }

    return cell->IsObstaclle();
}

// 指定したマスにオブジェクトがあるか確認する
bool GridManager::HasObject(const GridPosition& position) const
{
    const GridCell* cell = GetCell(position);

    // 範囲外の場合はオブジェクトがないものとして扱う
    if (cell == nullptr)
    {
        return false;
    }

    return cell->HasObject();
}

// 指定したマスに爆弾があるか確認する
bool GridManager::HasBomb(const GridPosition& position) const
{
    const GridCell* cell = GetCell(position);

    // 範囲外の場合は爆弾がないものとして扱う
    if (cell == nullptr)
    {
        return false;
    }

    return cell->HasBomb();
}

// 指定したマスにプレイヤーがいるか確認する
bool GridManager::HasPlayer(const GridPosition& position) const
{
    const GridCell* cell = GetCell(position);

    // 範囲外の場合はプレイヤーがいないものとして扱う
    if (cell == nullptr)
    {
        return false;
    }

    return cell->HasPlayer();
}

// 床があるか
bool GridManager::HasFloor(const GridPosition& position) const
{
    const GridCell* cell = GetCell(position);

    if (cell == nullptr)
    {
        return false;
    }

    return cell->HasFloor();
}



//==================================================
// 移動判定

// 指定したマスが移動可能か確認する
bool GridManager::CanMove(const GridPosition& position) const
{
    const GridCell* cell = GetCell(position);

    // 範囲外のマスには移動できない
    if (cell == nullptr)
    {
        return false;
    }

    // 通行できる状態で、プレイヤーもいない場合のみ移動可能
    return cell->IsWalkable() && !cell->HasPlayer();
}


//==================================================
// 壁の配置・削除

// 指定したマスに壁を設置する
// 1×1の壁を設置する
bool GridManager::SetObstaclle(const GridPosition& position)
{
    return SetObstaclle(
        position,
        DirectX::XMINT3(1, 1, 1)
    );
}

// サイズを指定して壁を設置する
bool GridManager::SetObstaclle(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize)
{
    // サイズが不正なら失敗
    if (collisionSize.x <= 0 ||
        collisionSize.y <= 0 ||
        collisionSize.z <= 0)
    {
        return false;
    }

    // 従来の配置ルールに対応する最小オフセット
    GridPosition minOffset(
        -((collisionSize.x - 1) / 2),
        0,
        -((collisionSize.z - 1) / 2)
    );

    return SetObstaclle(position, collisionSize, minOffset);
}

// 最小オフセットを指定して壁を設置
bool GridManager::SetObstaclle(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize,
    const GridPosition& minOffset)
{
    if (!CanOccupyRange(position, collisionSize, minOffset))
    {
        return false;
    }

    GridCell* cell = GetCell(position);

    if (cell == nullptr)
    {
        return false;
    }

    // 基準セルに壁情報を設定
    cell->SetObstaclle(true);

    // 指定された範囲を占有
    SetSolidOccupiedRange(
        position,
        collisionSize,
        minOffset,
        true
    );

    return true;
}
// 指定したマスの壁を削除する
// 1×1の壁を削除する
bool GridManager::RemoveObstaclle(const GridPosition& position)
{
    GridCell* cell = GetCell(position);

    if (cell == nullptr || !cell->IsObstaclle())
    {
        return false;
    }

    // 基準セルの壁情報を解除
    cell->SetObstaclle(false);

    // この壁が占有していた全マスを解除
    RemoveSolidOccupiedByOwner(position);

    return true;
}

//==================================================
// オブジェクトの配置・削除

// 指定したマスにDefaultオブジェクトを設置する
bool GridManager::SetObject(const GridPosition& position)
{
    // 種類を指定しない場合はDefaultにする
    return SetObject(position, GridObjectType::NetworkServer);
}

// 指定した種類のオブジェクトをマスに設置する
// サイズ指定なしのオブジェクト設置
bool GridManager::SetObject(
    const GridPosition& position,
    GridObjectType type)
{
    return SetObject(
        position,
        type,
        DirectX::XMINT3(1, 1, 1)
    );
}

// サイズを指定してオブジェクトを設置
bool GridManager::SetObject(
    const GridPosition& position,
    GridObjectType type,
    const DirectX::XMINT3& collisionSize)
{
    if (collisionSize.x <= 0 ||
        collisionSize.y <= 0 ||
        collisionSize.z <= 0)
    {
        return false;
    }

    GridPosition minOffset(
        -((collisionSize.x - 1) / 2),
        0,
        -((collisionSize.z - 1) / 2)
    );

    return SetObject(
        position,
        type,
        collisionSize,
        minOffset
    );
}

// 最小オフセットを指定してオブジェクトを設置
bool GridManager::SetObject(
    const GridPosition& position,
    GridObjectType type,
    const DirectX::XMINT3& collisionSize,
    const GridPosition& minOffset)
{
    if (type == GridObjectType::None)
    {
        return false;
    }

    if (!CanOccupyRange(position, collisionSize, minOffset))
    {
        return false;
    }

    GridCell* cell = GetCell(position);

    if (cell == nullptr)
    {
        return false;
    }

    // 基準セルにオブジェクトの種類を設定
    cell->SetObjectType(type);

    // 指定された範囲を占有
    SetSolidOccupiedRange(
        position,
        collisionSize,
        minOffset,
        true
    );

    return true;
}
bool GridManager::RemoveObject(const GridPosition& position)
{
    GridCell* cell = GetCell(position);

    if (cell == nullptr || !cell->HasObject())
    {
        return false;
    }

    // 基準セルのオブジェクト情報を解除
    cell->SetObject(false);

    // このオブジェクトが占有していた全マスを解除
    RemoveSolidOccupiedByOwner(position);

    return true;
}

// 占有範囲を更新
bool GridManager::UpdateSolidOccupiedRange(
    const GridPosition& position,
    const DirectX::XMINT3& newCollisionSize)
{
    if (newCollisionSize.x <= 0 ||
        newCollisionSize.y <= 0 ||
        newCollisionSize.z <= 0)
    {
        return false;
    }

    GridPosition minOffset(
        -((newCollisionSize.x - 1) / 2),
        0,
        -((newCollisionSize.z - 1) / 2)
    );

    return UpdateSolidOccupiedRange(
        position,
        newCollisionSize,
        minOffset
    );
}

// 回転後のサイズと最小オフセットで占有範囲を更新
bool GridManager::UpdateSolidOccupiedRange(
    const GridPosition& position,
    const DirectX::XMINT3& newCollisionSize,
    const GridPosition& newMinOffset)
{
    //==========================================
    // 1. 更新対象のオブジェクトを確認

    GridCell* ownerCell = GetCell(position);

    if (ownerCell == nullptr)
    {
        return false;
    }

    if (!ownerCell->IsObstaclle() && !ownerCell->HasObject())
    {
        return false;
    }

    if (!ownerCell->IsSolidOccupied() ||
        ownerCell->GetSolidOwnerPosition() != position)
    {
        return false;
    }

    //==========================================
    // 2. 新しい占有範囲を取得

    GridPosition rangeMin;
    GridPosition rangeMax;

    if (!GetRangeBounds(
        position,
        newCollisionSize,
        newMinOffset,
        rangeMin,
        rangeMax))
    {
        return false;
    }

    if (!IsRangeInside(
        position,
        newCollisionSize,
        newMinOffset))
    {
        return false;
    }

    //==========================================
    // 3. 新しい占有範囲に障害物がないか確認

    for (int z = rangeMin.GetZ(); z <= rangeMax.GetZ(); ++z)
    {
        for (int y = rangeMin.GetY(); y <= rangeMax.GetY(); ++y)
        {
            for (int x = rangeMin.GetX(); x <= rangeMax.GetX(); ++x)
            {
                GridPosition checkPosition(x, y, z);

                const GridCell* cell = GetCell(checkPosition);

                if (cell == nullptr)
                {
                    return false;
                }

                // 自分自身が占有しているセルか
                bool isOwnSolidCell =
                    cell->IsSolidOccupied() &&
                    cell->GetSolidOwnerPosition() == position;

                // 別のオブジェクトの基準セルか
                bool isOtherBaseCell =
                    (cell->IsObstaclle() || cell->HasObject()) &&
                    !isOwnSolidCell;

                if (isOtherBaseCell)
                {
                    return false;
                }

                // 爆弾やプレイヤーが存在する場合は失敗
                if (cell->HasBomb() ||
                    cell->HasPlayer() ||
                    cell->IsPlayerOccupied())
                {
                    return false;
                }

                // 別のオブジェクトが占有している場合は失敗
                if (cell->IsSolidOccupied() && !isOwnSolidCell)
                {
                    return false;
                }
            }
        }
    }

    //==========================================
    // 4. 古い占有範囲を解除

    RemoveSolidOccupiedByOwner(position);

    //==========================================
    // 5. 新しい占有範囲を登録

    SetSolidOccupiedRange(
        position,
        newCollisionSize,
        newMinOffset,
        true
    );

    return true;
}

// 指定したマスのオブジェクトを削除する
// 指定したオブジェクトが占有しているマスをすべて解除
void GridManager::RemoveSolidOccupiedByOwner(
    const GridPosition& ownerPosition)
{
    // グリッド内のすべてのセルを確認
    for (GridCell& cell : m_cells)
    {
        // 占有中で、占有元が一致するセルだけ解除
        if (cell.IsSolidOccupied() &&
            cell.GetSolidOwnerPosition() == ownerPosition)
        {
            cell.SetSolidOccupied(false, ownerPosition);
        }
    }
}

// オブジェクトが配置されているすべての座標を取得する
std::vector<GridPosition> GridManager::GetObjectPositions() const
{
    std::vector<GridPosition> positions;

    // グリッド内のすべてのセルを確認する
    for (const GridCell& cell : m_cells)
    {
        // オブジェクトがあるセルの座標をリストに追加する
        if (cell.HasObject())
        {
            positions.push_back(cell.GetPosition());
        }
    }

    return positions;
}

// 壁が配置されているすべての座標を取得する
std::vector<GridPosition> GridManager::GetObstacllePositions() const
{
    std::vector<GridPosition> positions;

    // グリッド内のすべてのセルを確認する
    for (const GridCell& cell : m_cells)
    {
        // 壁があるセルの座標をリストに追加する
        if (cell.IsObstaclle())
        {
            positions.push_back(cell.GetPosition());
        }
    }

    return positions;
}

// 床を設置
bool GridManager::SetFloor(const GridPosition& position)
{
    GridCell* cell = GetCell(position);

    if (cell == nullptr || cell->HasFloor())
    {
        return false;
    }

    cell->SetFloor(true);
    return true;
}

// 床を削除
bool GridManager::RemoveFloor(const GridPosition& position)
{
    GridCell* cell = GetCell(position);

    if (cell == nullptr || !cell->HasFloor())
    {
        return false;
    }

    cell->SetFloor(false);
    return true;
}


//==================================================
// 爆弾の配置・削除

// 指定したマスに爆弾を設置する
bool GridManager::SetBomb(const GridPosition& position)
{
    // 爆弾を設置できる状態か確認する
    if (!CanPlaceBomb(position))
    {
        return false;
    }

    GridCell* cell = GetCell(position);

    // セルの爆弾情報を有効にする
    cell->SetBomb(true);

    return true;
}

// 指定したマスの爆弾を削除する
bool GridManager::RemoveBomb(const GridPosition& position)
{
    GridCell* cell = GetCell(position);

    // セルが存在しない、または爆弾がない場合は削除できない
    if (cell == nullptr || !cell->HasBomb())
    {
        return false;
    }

    // セルの爆弾情報を無効にする
    cell->SetBomb(false);

    return true;
}


//==================================================
// プレイヤーの配置・削除

// サイズ指定なしでプレイヤーを配置
// 標準サイズは1×2×1
bool GridManager::SetPlayer(const GridPosition& position)
{
    return SetPlayer(
        position,
        DirectX::XMINT3(1, 2, 1)
    );
}

// サイズを指定してプレイヤーを配置
bool GridManager::SetPlayer(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize)
{
    // 指定サイズの範囲に配置できるか確認
    if (!CanPlacePlayer(position, collisionSize))
    {
        return false;
    }

    GridCell* cell = GetCell(position);

    if (cell == nullptr)
    {
        return false;
    }

    // 基準セルにプレイヤー情報を設定
    cell->SetPlayer(true);

    // サイズ分のグリッドを占有
    SetPlayerOccupiedRange(
        position,
        collisionSize,
        true
    );

    return true;
}

// サイズ指定なしでプレイヤーを削除
bool GridManager::RemovePlayer(const GridPosition& position)
{
    return RemovePlayer(
        position,
        DirectX::XMINT3(1, 2, 1)
    );
}

// サイズを指定してプレイヤーを削除
bool GridManager::RemovePlayer(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize)
{
    GridCell* cell = GetCell(position);

    if (cell == nullptr || !cell->HasPlayer())
    {
        return false;
    }

    // 基準セルのプレイヤー情報を解除
    cell->SetPlayer(false);

    // プレイヤーが占有していた全マスを解除
    SetPlayerOccupiedRange(
        position,
        collisionSize,
        false
    );

    return true;
}

//==================================================
// プレイヤーの占有範囲を設定

void GridManager::SetPlayerOccupiedRange(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize,
    bool occupied
)
{
    // 占有範囲を取得
    GridPosition rangeMin;
    GridPosition rangeMax;

    if (!GetRangeBounds(
        position,
        collisionSize,
        rangeMin,
        rangeMax))
    {
        return;
    }

    // 範囲内の全マスにプレイヤーの占有状態を設定
    for (int z = rangeMin.GetZ(); z <= rangeMax.GetZ(); z++)
    {
        for (int y = rangeMin.GetY(); y <= rangeMax.GetY(); y++)
        {
            for (int x = rangeMin.GetX(); x <= rangeMax.GetX(); x++)
            {
                GridPosition checkPosition(x, y, z);

                GridCell* cell = GetCell(checkPosition);

                if (cell)
                {
                    cell->SetPlayerOccupied(occupied);
                }
            }
        }
    }
}
//==================================================
// 内部処理

// グリッド座標を配列のインデックスに変換する
int GridManager::GetIndex(const GridPosition& position) const
{
    // 最小座標を基準とした配列内の相対座標を求める
    int x = position.GetX() - m_minPosition.GetX();
    int y = position.GetY() - m_minPosition.GetY();
    int z = position.GetZ() - m_minPosition.GetZ();

    // X方向を最も細かい単位として、1次元配列のインデックスを計算する
    // X方向に1マス進むと+1、Z方向はX方向のマス数分進む
    // Y方向はX方向とZ方向のマス数を掛けた分だけ進む
    return y * m_depth * m_width
        + z * m_width
        + x;
}

//==================================================
// 中心座標とサイズから占有範囲を計算
bool GridManager::GetRangeBounds(
    const GridPosition& center,
    const DirectX::XMINT3& collisionSize,
    GridPosition& minPosition,
    GridPosition& maxPosition
) const
{
    if (collisionSize.x <= 0 ||
        collisionSize.y <= 0 ||
        collisionSize.z <= 0)
    {
        return false;
    }

    GridPosition minOffset(
        -((collisionSize.x - 1) / 2),
        0,
        -((collisionSize.z - 1) / 2)
    );

    return GetRangeBounds(
        center,
        collisionSize,
        minOffset,
        minPosition,
        maxPosition
    );
}

// 最小オフセットを指定して占有範囲を計算
bool GridManager::GetRangeBounds(
    const GridPosition& center,
    const DirectX::XMINT3& collisionSize,
    const GridPosition& minOffset,
    GridPosition& minPosition,
    GridPosition& maxPosition
) const
{
    if (collisionSize.x <= 0 ||
        collisionSize.y <= 0 ||
        collisionSize.z <= 0)
    {
        return false;
    }

    // 基準座標と最小オフセットから最小座標を計算
    long long minX =
        static_cast<long long>(center.GetX()) + minOffset.GetX();

    long long minY =
        static_cast<long long>(center.GetY()) + minOffset.GetY();

    long long minZ =
        static_cast<long long>(center.GetZ()) + minOffset.GetZ();

    // 最小座標とサイズから最大座標を計算
    long long maxX = minX + collisionSize.x - 1;
    long long maxY = minY + collisionSize.y - 1;
    long long maxZ = minZ + collisionSize.z - 1;

    // intで扱える範囲か確認
    if (minX < INT_MIN || minX > INT_MAX ||
        minY < INT_MIN || minY > INT_MAX ||
        minZ < INT_MIN || minZ > INT_MAX ||
        maxX < INT_MIN || maxX > INT_MAX ||
        maxY < INT_MIN || maxY > INT_MAX ||
        maxZ < INT_MIN || maxZ > INT_MAX)
    {
        return false;
    }

    minPosition.Set(
        static_cast<int>(minX),
        static_cast<int>(minY),
        static_cast<int>(minZ)
    );

    maxPosition.Set(
        static_cast<int>(maxX),
        static_cast<int>(maxY),
        static_cast<int>(maxZ)
    );

    return true;
}

// 指定したサイズの範囲がグリッド内に収まっているか
bool GridManager::IsRangeInside(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize
) const
{
    // 占有範囲を取得
    GridPosition rangeMin;
    GridPosition rangeMax;

    if (!GetRangeBounds(
        position,
        collisionSize,
        rangeMin,
        rangeMax))
    {
        return false;
    }

    // グリッドの範囲を取得
    GridPosition gridMin;
    GridPosition gridMax;

    if (!GetBounds(gridMin, gridMax))
    {
        return false;
    }

    // 占有範囲がグリッド内に収まっているか確認
    return
        rangeMin.GetX() >= gridMin.GetX() &&
        rangeMin.GetY() >= gridMin.GetY() &&
        rangeMin.GetZ() >= gridMin.GetZ() &&

        rangeMax.GetX() <= gridMax.GetX() &&
        rangeMax.GetY() <= gridMax.GetY() &&
        rangeMax.GetZ() <= gridMax.GetZ();
}


// 最小オフセットを指定してグリッド内に収まるか確認
bool GridManager::IsRangeInside(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize,
    const GridPosition& minOffset
) const
{
    GridPosition rangeMin;
    GridPosition rangeMax;

    if (!GetRangeBounds(
        position,
        collisionSize,
        minOffset,
        rangeMin,
        rangeMax))
    {
        return false;
    }

    GridPosition gridMin;
    GridPosition gridMax;

    if (!GetBounds(gridMin, gridMax))
    {
        return false;
    }

    return
        rangeMin.GetX() >= gridMin.GetX() &&
        rangeMin.GetY() >= gridMin.GetY() &&
        rangeMin.GetZ() >= gridMin.GetZ() &&
        rangeMax.GetX() <= gridMax.GetX() &&
        rangeMax.GetY() <= gridMax.GetY() &&
        rangeMax.GetZ() <= gridMax.GetZ();
}


// 指定された範囲にオブジェクトを設置できるか
bool GridManager::CanOccupyRange(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize
) const
{
    if (collisionSize.x <= 0 ||
        collisionSize.y <= 0 ||
        collisionSize.z <= 0)
    {
        return false;
    }

    GridPosition minOffset(
        -((collisionSize.x - 1) / 2),
        0,
        -((collisionSize.z - 1) / 2)
    );

    return CanOccupyRange(
        position,
        collisionSize,
        minOffset
    );
}

// 最小オフセットを指定して配置可能か確認
bool GridManager::CanOccupyRange(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize,
    const GridPosition& minOffset
) const
{
    if (!IsRangeInside(position, collisionSize, minOffset))
    {
        return false;
    }

    GridPosition rangeMin;
    GridPosition rangeMax;

    if (!GetRangeBounds(
        position,
        collisionSize,
        minOffset,
        rangeMin,
        rangeMax))
    {
        return false;
    }

    for (int z = rangeMin.GetZ(); z <= rangeMax.GetZ(); ++z)
    {
        for (int y = rangeMin.GetY(); y <= rangeMax.GetY(); ++y)
        {
            for (int x = rangeMin.GetX(); x <= rangeMax.GetX(); ++x)
            {
                GridPosition checkPosition(x, y, z);

                const GridCell* cell = GetCell(checkPosition);

                if (cell == nullptr)
                {
                    return false;
                }

                if (cell->IsObstaclle() ||
                    cell->HasObject() ||
                    cell->HasBomb() ||
                    cell->HasPlayer() ||
                    cell->IsSolidOccupied() ||
                    cell->IsPlayerOccupied())
                {
                    return false;
                }
            }
        }
    }

    return true;
}

// 壁・オブジェクトの占有範囲を設定
void GridManager::SetSolidOccupiedRange(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize,
    bool occupied
)
{
    if (collisionSize.x <= 0 ||
        collisionSize.y <= 0 ||
        collisionSize.z <= 0)
    {
        return;
    }

    GridPosition minOffset(
        -((collisionSize.x - 1) / 2),
        0,
        -((collisionSize.z - 1) / 2)
    );

    SetSolidOccupiedRange(
        position,
        collisionSize,
        minOffset,
        occupied
    );
}

// 最小オフセットを指定して占有範囲を設定
void GridManager::SetSolidOccupiedRange(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize,
    const GridPosition& minOffset,
    bool occupied
)
{
    GridPosition rangeMin;
    GridPosition rangeMax;

    if (!GetRangeBounds(
        position,
        collisionSize,
        minOffset,
        rangeMin,
        rangeMax))
    {
        return;
    }

    for (int z = rangeMin.GetZ(); z <= rangeMax.GetZ(); ++z)
    {
        for (int y = rangeMin.GetY(); y <= rangeMax.GetY(); ++y)
        {
            for (int x = rangeMin.GetX(); x <= rangeMax.GetX(); ++x)
            {
                GridPosition checkPosition(x, y, z);

                GridCell* cell = GetCell(checkPosition);

                if (cell != nullptr)
                {
                    cell->SetSolidOccupied(occupied, position);
                }
            }
        }
    }
}

//==================================================
// プレイヤーの移動

// サイズ指定なしでプレイヤーを移動
bool GridManager::MovePlayer(
    const GridPosition& currentPosition,
    const GridPosition& nextPosition)
{
    return MovePlayer(
        currentPosition,
        nextPosition,
        DirectX::XMINT3(1, 2, 1)
    );
}

// サイズを指定してプレイヤーを移動
bool GridManager::MovePlayer(
    const GridPosition& currentPosition,
    const GridPosition& nextPosition,
    const DirectX::XMINT3& collisionSize
)
{
    //==================================================
    // 1. 1マス分の移動か確認

    //// 現在地から移動先までのX・Y・Z方向の距離を計算する
    //int dx = std::abs(nextPosition.GetX() - currentPosition.GetX());
    //int dy = std::abs(nextPosition.GetY() - currentPosition.GetY());
    //int dz = std::abs(nextPosition.GetZ() - currentPosition.GetZ());

    //// 隣接する1マス以外への移動は禁止
    //// 斜め移動や複数マス移動もここで防ぐ
    //if (dx + dy + dz != 1)
    //{
    //    return false;
    //}

    //==================================================
    // 2. 移動元のプレイヤーを確認

    GridCell* currentCell = GetCell(currentPosition);

    if (!currentCell || !currentCell->HasPlayer())
    {
        return false;
    }

    //==================================================
    // 3. 移動前・移動後の範囲を確認

    if (!IsRangeInside(currentPosition, collisionSize) ||
        !IsRangeInside(nextPosition, collisionSize))
    {
        return false;
    }

    GridPosition currentMin;
    GridPosition currentMax;

    GridPosition nextMin;
    GridPosition nextMax;

    if (!GetRangeBounds(
        currentPosition,
        collisionSize,
        currentMin,
        currentMax))
    {
        return false;
    }

    if (!GetRangeBounds(
        nextPosition,
        collisionSize,
        nextMin,
        nextMax))
    {
        return false;
    }

    //==================================================
    // 4. 移動先の全マスを確認

    for (int z = nextMin.GetZ(); z <= nextMax.GetZ(); z++)
    {
        for (int y = nextMin.GetY(); y <= nextMax.GetY(); y++)
        {
            for (int x = nextMin.GetX(); x <= nextMax.GetX(); x++)
            {
                GridPosition checkPosition(x, y, z);

                const GridCell* cell = GetCell(checkPosition);

                if (!cell)
                {
                    return false;
                }

                // 壁・オブジェクト・爆弾などがある場合
                if (!cell->IsWalkable())
                {
                    return false;
                }

                // 移動前の自分の占有範囲に含まれるか
                bool isCurrentPlayerRange =
                    x >= currentMin.GetX() &&
                    x <= currentMax.GetX() &&
                    y >= currentMin.GetY() &&
                    y <= currentMax.GetY() &&
                    z >= currentMin.GetZ() &&
                    z <= currentMax.GetZ();

                // 自分自身以外のプレイヤーと重なる場合は移動不可
                if (!isCurrentPlayerRange &&
                    (cell->IsPlayerOccupied() || cell->HasPlayer()))
                {
                    return false;
                }
            }
        }
    }

    //==================================================
    // 5. 移動を実行

    // 移動前のプレイヤー情報を解除
    currentCell->SetPlayer(false);

    // 移動前の占有範囲を解除
    SetPlayerOccupiedRange(
        currentPosition,
        collisionSize,
        false
    );

    // 移動先のプレイヤー情報を設定
    GridCell* nextCell = GetCell(nextPosition);

    if (!nextCell)
    {
        return false;
    }

    nextCell->SetPlayer(true);

    // 移動先の占有範囲を設定
    SetPlayerOccupiedRange(
        nextPosition,
        collisionSize,
        true
    );

    return true;
}

//==================================================
// 配置可能判定

// 指定したマスに爆弾を設置できるか確認する
bool GridManager::CanPlaceBomb(const GridPosition& position) const
{
    const GridCell* cell = GetCell(position);

    // 範囲外のマスには設置できない
    if (cell == nullptr)
    {
        return false;
    }

    // 壁・オブジェクト・占有範囲・爆弾がある場所には設置できない
    // プレイヤーがいる場所には設置できる
    return !cell->IsObstaclle()
        && !cell->HasObject()
        && !cell->IsSolidOccupied()
        && !cell->HasBomb();
}

// サイズを考慮した壁の配置判定
bool GridManager::CanPlaceObstaclle(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize) const
{
    return CanOccupyRange(position, collisionSize);
}

// 指定したマスに壁を設置できるか確認する
bool GridManager::CanPlaceObstaclle(const GridPosition& position) const
{
    const GridCell* cell = GetCell(position);

    // 範囲外のマスには設置できない
    if (cell == nullptr)
    {
        return false;
    }

    // すでに壁・オブジェクト・爆弾・プレイヤーがある場所には設置できない
    return !cell->IsObstaclle()
        && !cell->HasObject()
        && !cell->HasBomb()
        && !cell->HasPlayer();
}

// 指定したマスにオブジェクトを設置できるか確認する
// 1マスのオブジェクトの配置判定
bool GridManager::CanPlaceObject(
    const GridPosition& position) const
{
    return CanPlaceObject(
        position,
        DirectX::XMINT3(1, 1, 1)
    );
}

// サイズを考慮したオブジェクトの配置判定
bool GridManager::CanPlaceObject(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize) const
{
    return CanOccupyRange(position, collisionSize);
}


// 指定したマスにプレイヤーを配置できるか確認する
// サイズ指定なしのプレイヤー配置判定
bool GridManager::CanPlacePlayer(
    const GridPosition& position) const
{
    return CanPlacePlayer(
        position,
        DirectX::XMINT3(1, 2, 1)
    );
}

// サイズを考慮したプレイヤー配置判定
// プレイヤーを指定した範囲に配置できるか
bool GridManager::CanPlacePlayer(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize
) const
{
    // グリッド内に収まっているか確認
    if (!IsRangeInside(position, collisionSize))
    {
        return false;
    }

    // 占有範囲を取得
    GridPosition rangeMin;
    GridPosition rangeMax;

    if (!GetRangeBounds(
        position,
        collisionSize,
        rangeMin,
        rangeMax))
    {
        return false;
    }

    // 範囲内の全マスを確認
    for (int z = rangeMin.GetZ(); z <= rangeMax.GetZ(); z++)
    {
        for (int y = rangeMin.GetY(); y <= rangeMax.GetY(); y++)
        {
            for (int x = rangeMin.GetX(); x <= rangeMax.GetX(); x++)
            {
                GridPosition checkPosition(x, y, z);

                const GridCell* cell = GetCell(checkPosition);

                if (!cell)
                {
                    return false;
                }

                // 障害物がある場合は配置不可
                if (!cell->IsWalkable() ||
                    cell->HasPlayer() ||
                    cell->IsPlayerOccupied())
                {
                    return false;
                }
            }
        }
    }

    return true;
}

//==================================================
// ワールド座標との変換設定

// 1マスあたりのワールド空間でのサイズを設定する
bool GridManager::SetCellSize(float x, float y, float z)
{
    // 0以下のサイズは設定できない
    if (x <= 0.0f || y <= 0.0f || z <= 0.0f)
    {
        return false;
    }

    // 各方向の1マスのワールドサイズを保存する
    m_cellSize = DirectX::XMFLOAT3(x, y, z);

    return true;
}

// グリッドの原点となるワールド座標を設定する
void GridManager::SetGridOrigin(
    const DirectX::XMFLOAT3& origin)
{
    m_gridOrigin = origin;
}


//==================================================
// グリッド座標からワールド座標への変換

// グリッド座標をワールド座標に変換する
bool GridManager::GridToWorld(
    const GridPosition& position,
    DirectX::XMFLOAT3& worldPosition
) const
{
    // グリッドの範囲外なら変換しない
    if (!IsInside(position))
    {
        return false;
    }

    // グリッドの原点に、各座標と1マスのサイズを掛けた値を加算する
    worldPosition.x =
        m_gridOrigin.x + position.GetX() * m_cellSize.x;

    worldPosition.y =
        m_gridOrigin.y + position.GetY() * m_cellSize.y;

    worldPosition.z =
        m_gridOrigin.z + position.GetZ() * m_cellSize.z;

    return true;
}


//==================================================
// ワールド座標からグリッド座標への変換

// ワールド座標を最も近いグリッド座標に変換する
// 変換先がグリッドの範囲外の場合はfalseを返す
bool GridManager::WorldToGrid(
    const DirectX::XMFLOAT3& worldPosition,
    GridPosition& gridPosition
) const
{
    // グリッドが初期化されていない場合は変換できない
    if (m_cells.empty())
    {
        return false;
    }


    // ワールド座標からグリッド座標を計算

    // ワールド原点との差を1マスのサイズで割り、グリッド座標を求める
    // doubleを使用して計算精度を確保する
    double x =
        (static_cast<double>(worldPosition.x) - m_gridOrigin.x)
        / m_cellSize.x;

    double y =
        (static_cast<double>(worldPosition.y) - m_gridOrigin.y)
        / m_cellSize.y;

    double z =
        (static_cast<double>(worldPosition.z) - m_gridOrigin.z)
        / m_cellSize.z;


    // 計算結果の確認

    // NaNや無限大など、正常な数値でない場合は変換しない
    if (!std::isfinite(x) ||
        !std::isfinite(y) ||
        !std::isfinite(z))
    {
        return false;
    }

    // 最も近いグリッド座標に丸める
    x = std::round(x);
    y = std::round(y);
    z = std::round(z);

    // intで扱える範囲か確認する
    if (x < INT_MIN || x > INT_MAX ||
        y < INT_MIN || y > INT_MAX ||
        z < INT_MIN || z > INT_MAX)
    {
        return false;
    }


    // グリッド座標への変換

    // 計算結果を整数に変換してGridPositionを作成する
    GridPosition result(
        static_cast<int>(x),
        static_cast<int>(y),
        static_cast<int>(z)
    );

    // 変換した座標がグリッドの範囲内か確認する
    if (!IsInside(result))
    {
        return false;
    }

    // 範囲内であることを確認できたら、呼び出し元に結果を返す
    gridPosition = result;

    return true;
}


//==================================================
// Undo用の状態を保存

bool GridManager::SaveUndoState()
{
    // 現在のグリッド情報を保存
    m_savedMinPosition = m_minPosition;

    m_savedWidth = m_width;
    m_savedHeight = m_height;
    m_savedDepth = m_depth;

    // セル情報をコピー
    m_savedCells = m_cells;

    // グリッドの設定も保存
    m_savedCellSize = m_cellSize;
    m_savedGridOrigin = m_gridOrigin;

    m_hasSavedState = true;

    return true;
}


//==================================================
// 保存した状態に戻す

bool GridManager::RestoreUndoState()
{
    if (!m_hasSavedState)
    {
        return false;
    }

    // グリッドの基本情報を復元
    m_minPosition = m_savedMinPosition;

    m_width = m_savedWidth;
    m_height = m_savedHeight;
    m_depth = m_savedDepth;

    // セル情報を復元
    m_cells = m_savedCells;

    // グリッドの設定を復元
    m_cellSize = m_savedCellSize;
    m_gridOrigin = m_savedGridOrigin;

    // 保存データを破棄
    DiscardUndoState();

    return true;
}


//==================================================
// Undo用の保存データを破棄

void GridManager::DiscardUndoState()
{
    m_savedCells.clear();

    m_hasSavedState = false;
}



// 1マスあたりのワールド空間でのサイズを取得
const DirectX::XMFLOAT3& GridManager::GetCellSize() const
{
    return m_cellSize;
}