#include "GridCell.h"

// コンストラクタ
GridCell::GridCell()
    : m_position()
    , m_isObstaclle(false)
    , m_objectType(GridObjectType::None)
    , m_hasBomb(false)
    , m_hasPlayer(false)
    , m_hasFloor(false)
    , m_isSolidOccupied(false)
    , m_isPlayerOccupied(false)
    , m_solidOwnerPosition(0, 0, 0)
{
}

// デストラクタ
GridCell::~GridCell()
{
}


// 指定されたグリッド座標を持つセルを作成する
GridCell::GridCell(const GridPosition& position)
    : m_position(position)
    , m_isObstaclle(false)
    , m_objectType(GridObjectType::None)
    , m_hasBomb(false)
    , m_hasPlayer(false)
    , m_hasFloor(false)
    , m_isSolidOccupied(false)
    , m_isPlayerOccupied(false)
    , m_solidOwnerPosition(0, 0, 0)
{
}


//=========================================================
// 情報取得

// マスのグリッド座標を取得する
const GridPosition& GridCell::GetPosition() const
{
    return m_position;
}

// マスに壁が設置されているか確認する
bool GridCell::IsObstaclle() const
{
    return m_isObstaclle;
}

// マスにオブジェクトが設置されているか確認する
bool GridCell::HasObject() const
{
    // オブジェクトの種類がNone以外なら、オブジェクトがあると判定する
    return m_objectType != GridObjectType::None;
}

// マスに爆弾が設置されているか確認する
bool GridCell::HasBomb() const
{
    return m_hasBomb;
}

// マスにプレイヤーがいるか確認する
bool GridCell::HasPlayer() const
{
    return m_hasPlayer;
}


//==================================================
// 状態設定

// マスの壁の有無を設定する
void GridCell::SetObstaclle(bool obstaclle)
{
    m_isObstaclle = obstaclle;
}

// マスのオブジェクトの有無を設定する
// trueの場合はDefault、falseの場合はNoneに設定する
void GridCell::SetObject(bool object)
{
    if (object)
    {
        m_objectType = GridObjectType::NetworkServer;
    }
    else
    {
        m_objectType = GridObjectType::None;
    }
}

// マスの爆弾の有無を設定する
void GridCell::SetBomb(bool bomb)
{
    m_hasBomb = bomb;
}

// マスのプレイヤーの有無を設定する
void GridCell::SetPlayer(bool player)
{
    m_hasPlayer = player;
}


//==================================================
// 移動判定

// マスが移動可能か確認する
// 壁・オブジェクト・爆弾がある場合は移動不可とする
bool GridCell::IsWalkable() const
{
    // 壁がある場合は移動不可
    if (m_isObstaclle)
    {
        return false;
    }

    // オブジェクトがある場合は移動不可
    if (HasObject())
    {
        return false;
    }

    // 爆弾がある場合は移動不可
    if (m_hasBomb)
    {
        return false;
    }

    // 当たり判定によって占有されている場合は移動不可
    if (m_isSolidOccupied)
    {
        return false;
    }

    // どの障害物もない場合は移動可能
    return true;
}


//==================================================
// オブジェクト情報

// 設置されているオブジェクトの種類を取得する
// オブジェクトがない場合はGridObjectType::Noneを返す
GridObjectType GridCell::GetObjectType() const
{
    return m_objectType;
}

// マスに設置するオブジェクトの種類を設定する
void GridCell::SetObjectType(GridObjectType type)
{
    m_objectType = type;
}

// 床があるか
bool GridCell::HasFloor() const
{
    return m_hasFloor;
}

// 床の設定
void GridCell::SetFloor(bool floor)
{
    m_hasFloor = floor;
}


// 当たり判定用の占有状態を取得
bool GridCell::IsSolidOccupied() const
{
    return m_isSolidOccupied;
}

// 占有状態を設定し、占有元も記録する
void GridCell::SetSolidOccupied(
    bool occupied,
    const GridPosition& ownerPosition)
{
    m_isSolidOccupied = occupied;

    if (occupied)
    {
        // 占有元の座標を保存
        m_solidOwnerPosition = ownerPosition;
    }
    else
    {
        // 占有解除時は初期値に戻す
        m_solidOwnerPosition.Set(0, 0, 0);
    }
}

// 占有元の座標を取得
const GridPosition& GridCell::GetSolidOwnerPosition() const
{
    return m_solidOwnerPosition;
}

// プレイヤーの占有状態を取得
bool GridCell::IsPlayerOccupied() const
{
    return m_isPlayerOccupied;
}

// プレイヤーの占有状態を設定
void GridCell::SetPlayerOccupied(bool occupied)
{
    m_isPlayerOccupied = occupied;
}