#include "Obstaclle.h"

Obstaclle::Obstaclle(const GridPosition& position)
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

Obstaclle::~Obstaclle()
{
}

void Obstaclle::OnExplosion()
{
    // •Ç‚Í”š”­‚Å‚Í‰ó‚ê‚È‚¢

}

GridObjectType Obstaclle::GetType() const
{
    return GridObjectType::Obstaclle;
}

std::unique_ptr<GridObject> Obstaclle::Clone() const
{
    return std::unique_ptr<GridObject>(
        new Obstaclle(*this)
    );
}