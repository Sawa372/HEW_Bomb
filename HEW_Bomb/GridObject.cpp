#include "GridObject.h"

GridObject::GridObject(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize)
    : m_position(position)
    , m_collisionSize(collisionSize)
    , m_isDestroyed(false)
{
}

GridObject::~GridObject()
{
}

const GridPosition& GridObject::GetPosition() const
{
    return m_position;
}

bool GridObject::IsDestroyed() const
{
    return m_isDestroyed;
}

void GridObject::Destroy()
{
    m_isDestroyed = true;
}

const DirectX::XMINT3& GridObject::GetCollisionSize() const
{
    return m_collisionSize;
}