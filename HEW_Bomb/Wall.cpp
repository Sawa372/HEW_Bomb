#include "Wall.h"

Wall::Wall(const GridPosition& position)
    : GridObject(
        position,
        DirectX::XMINT3(
            COLLISION_WIDTH,
            COLLISION_HEIGHT,
            COLLISION_DEPTH
        )
    )
{
}

Wall::~Wall()
{
}

void Wall::OnExplosion()
{
    // •Ç‚Í”š”­‚Å‚Í‰ó‚ê‚È‚¢

}

GridObjectType Wall::GetType() const
{
    return GridObjectType::Wall;
}

std::unique_ptr<GridObject> Wall::Clone() const
{
    return std::unique_ptr<GridObject>(
        new Wall(*this)
    );
}