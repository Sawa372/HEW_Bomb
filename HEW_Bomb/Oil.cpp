#include "Oil.h"

Oil::Oil(const GridPosition& position)
    : GridObject(position)
{
}

Oil::~Oil()
{
}

void Oil::OnExplosion()
{
    // コンピューターは爆発を受けると破壊される
    Destroy();
}

GridObjectType Oil::GetType() const
{
    return GridObjectType::Computer;
}

std::unique_ptr<GridObject> Oil::Clone() const
{
    return std::unique_ptr<GridObject>(
        new Oil(*this)
    );
}