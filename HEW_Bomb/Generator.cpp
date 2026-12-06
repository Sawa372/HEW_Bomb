#include "Generator.h"

Generator::Generator(const GridPosition& position)
    : GridObject(
        position,
        DirectX::XMINT3(
            COLLISION_WIDTH,
            COLLISION_HEIGHT,
            COLLISION_DEPTH
        )
    )
    , m_explosionCount(0)
{
}

Generator::~Generator()
{
}

void Generator::OnExplosion()
{
    // ”š”­‚ðŽó‚¯‚½‰ñ”‚ð‘‚â‚·
    ++m_explosionCount;

    // 2‰ñ”š”­‚ðŽó‚¯‚½‚ç”j‰ó
    if (m_explosionCount >= 2)
    {
        Destroy();
    }
}

GridObjectType Generator::GetType() const
{
    return GridObjectType::Generator;
}

std::unique_ptr<GridObject> Generator::Clone() const
{
    return std::unique_ptr<GridObject>(
        new Generator(*this)
    );
}