#include "OilCan.h"
#include "GridManager.h"

OilCan::OilCan(const GridPosition& position)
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

OilCan::~OilCan()
{
}

void OilCan::OnExplosion()
{
    // オイル缶は爆発を受けると破壊される
    // 特殊な爆発処理は後で追加する
    Destroy();
}

GridObjectType OilCan::GetType() const
{
    return GridObjectType::OilCan;
}

std::unique_ptr<GridObject> OilCan::Clone() const
{
    return std::unique_ptr<GridObject>(
        new OilCan(*this)
    );
}

std::vector<GridPosition> OilCan::GetExplosionPositions(
    const GridManager& grid
) const
{
    std::vector<GridPosition> positions;

    const GridPosition& center = GetPosition();

    // オイル缶を中心に3×3×3の範囲を取得
    for (int x = -1; x <= 1; x++)
    {
        for (int y = -1; y <= 1; y++)
        {
            for (int z = -1; z <= 1; z++)
            {
                GridPosition position(
                    center.GetX() + x,
                    center.GetY() + y,
                    center.GetZ() + z
                );

                // マップの範囲内だけ追加
                if (grid.IsInside(position))
                {
                    positions.push_back(position);
                }
            }
        }
    }

    return positions;
}