#include "Floor.h"

Floor::Floor(const GridPosition& position)
    : GridObject(
        position,
        DirectX::XMINT3(
            COLLISION_WIDTH,
            COLLISION_HEIGHT,
            COLLISION_DEPTH
        )
    )
    , m_isFalling(false)
{
}

Floor::~Floor()
{
}

void Floor::OnExplosion()
{
    // 1階の床は破壊されない
    if (GetPosition().GetY() <= 0)
    {
        return;
    }

    // 既に落下中なら何もしない
    if (m_isFalling)
    {
        return;
    }

    // 落下開始
    m_isFalling = true;
}

GridObjectType Floor::GetType() const
{
    return GridObjectType::Floor;
}

std::unique_ptr<GridObject> Floor::Clone() const
{
    return std::unique_ptr<GridObject>(
        new Floor(*this)
    );
}

// 床が落下中か確認
bool Floor::IsFalling() const
{
    return m_isFalling;
}