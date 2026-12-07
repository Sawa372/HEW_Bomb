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
    Destroy();
}

GridObjectType Oil::GetType() const
{
    return GridObjectType::Oil;
}

std::unique_ptr<GridObject> Oil::Clone() const
{
    return std::unique_ptr<GridObject>(
        new Oil(*this)
    );
}