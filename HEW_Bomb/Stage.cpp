#include "Stage.h"

Stage::Stage(const GridPosition& position)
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

Stage::~Stage()
{
}

void Stage::OnExplosion()
{
    // ”š”­‚Å‚Í‰ó‚ê‚È‚¢
}

GridObjectType Stage::GetType() const
{
    return GridObjectType::Stage;
}

std::unique_ptr<GridObject> Stage::Clone() const
{
    return std::unique_ptr<GridObject>(
        new Stage(*this)
    );
}