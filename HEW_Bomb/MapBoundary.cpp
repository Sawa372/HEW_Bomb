#include "MapBoundary.h"

#include <algorithm>
#include <cmath>

//==================================================
// コンストラクタ
//==================================================

MapBoundary::MapBoundary()
{
    //==================================================
    // Zマイナス側

    m_walls.push_back(
        {
            DirectX::XMINT3(0, -1, -5),
            DirectX::XMINT3(9, 10, 1),
            DirectX::XMINT3(0, 0, 0),
            BoundaryWallModel::Wall01,
            1.0f
        }
    );

    //==================================================
    // Zプラス側

    m_walls.push_back(
        {
            DirectX::XMINT3(0, -1, 5),
            DirectX::XMINT3(9, 10, 1),
            DirectX::XMINT3(0, 180, 0),
            BoundaryWallModel::Wall01,
            1.0f
        }
    );

    //==================================================
    // Xマイナス側

    m_walls.push_back(
        {
            DirectX::XMINT3(-5, -1, 0),
            DirectX::XMINT3(1, 10, 9),
            DirectX::XMINT3(0, 0, 0),
            BoundaryWallModel::Wall02,
            1.0f
        }
    );

    //==================================================
    // Xプラス側

    m_walls.push_back(
        {
            DirectX::XMINT3(5, -1, 0),
            DirectX::XMINT3(1, 10, 9),
            DirectX::XMINT3(0, 1800, 0),
            BoundaryWallModel::Wall02,
            1.0f
        }
    );
}


//==================================================
// 境界壁一覧を取得
//==================================================

const std::vector<MapBoundaryWall>&
MapBoundary::GetWalls() const
{
    return m_walls;
}


//==================================================
// 当たり判定範囲の計算
//==================================================

bool MapBoundary::GetOccupiedRange(
    const DirectX::XMINT3& position,
    const DirectX::XMINT3& size,
    DirectX::XMINT3& minPosition,
    DirectX::XMINT3& maxPosition
) const
{
    if (size.x <= 0 ||
        size.y <= 0 ||
        size.z <= 0)
    {
        return false;
    }

    minPosition.x =
        position.x - (size.x - 1) / 2;

    minPosition.y =
        position.y;

    minPosition.z =
        position.z - (size.z - 1) / 2;

    maxPosition.x =
        minPosition.x + size.x - 1;

    maxPosition.y =
        minPosition.y + size.y - 1;

    maxPosition.z =
        minPosition.z + size.z - 1;

    return true;
}


//==================================================
// 2つの範囲が重なっているか
//==================================================

bool MapBoundary::IsOverlapping(
    const DirectX::XMINT3& minA,
    const DirectX::XMINT3& maxA,
    const DirectX::XMINT3& minB,
    const DirectX::XMINT3& maxB
) const
{
    return
        minA.x <= maxB.x && maxA.x >= minB.x &&
        minA.y <= maxB.y && maxA.y >= minB.y &&
        minA.z <= maxB.z && maxA.z >= minB.z;
}


//==================================================
// プレイヤーの移動判定
//==================================================

bool MapBoundary::CanMove(
    const DirectX::XMINT3& playerPosition,
    const DirectX::XMINT3& playerSize
) const
{
    DirectX::XMINT3 playerMin;
    DirectX::XMINT3 playerMax;

    if (!GetOccupiedRange(
        playerPosition,
        playerSize,
        playerMin,
        playerMax))
    {
        return false;
    }

    for (const MapBoundaryWall& wall : m_walls)
    {
        DirectX::XMINT3 wallMin;
        DirectX::XMINT3 wallMax;

        if (!GetOccupiedRange(
            wall.position,
            wall.collisionSize,
            wallMin,
            wallMax))
        {
            return false;
        }

        if (IsOverlapping(
            playerMin,
            playerMax,
            wallMin,
            wallMax))
        {
            return false;
        }
    }

    return true;
}


//==================================================
// 線分と壁の交差判定
//==================================================

bool MapBoundary::ClipSegmentAxis(
    float origin,
    float direction,
    float minValue,
    float maxValue,
    float& tEnter,
    float& tExit
) const
{
    const float epsilon = 0.000001f;

    if (std::fabs(direction) < epsilon)
    {
        return origin >= minValue &&
            origin <= maxValue;
    }

    float t1 = (minValue - origin) / direction;
    float t2 = (maxValue - origin) / direction;

    if (t1 > t2)
    {
        std::swap(t1, t2);
    }

    tEnter = (std::max)(tEnter, t1);
    tExit = (std::min)(tExit, t2);

    return tEnter <= tExit;
}


//==================================================
// 線分が壁の範囲と交差するか
//==================================================

bool MapBoundary::IntersectSegmentWithWall(
    const DirectX::XMFLOAT3& start,
    const DirectX::XMFLOAT3& end,
    const MapBoundaryWall& wall
) const
{
    const DirectX::XMINT3& size =
        wall.collisionSize;

    if (size.x <= 0 ||
        size.y <= 0 ||
        size.z <= 0)
    {
        return false;
    }

    //==================================================
    // 壁の範囲

    float halfX = size.x * 0.5f;
    float halfZ = size.z * 0.5f;

    float minX = wall.position.x - halfX;
    float maxX = wall.position.x + halfX;

    float minY = static_cast<float>(wall.position.y);
    float maxY = minY + size.y;

    float minZ = wall.position.z - halfZ;
    float maxZ = wall.position.z + halfZ;

    //==================================================
    // 線分の方向

    float dirX = end.x - start.x;
    float dirY = end.y - start.y;
    float dirZ = end.z - start.z;

    float tEnter = 0.0f;
    float tExit = 1.0f;

    if (!ClipSegmentAxis(
        start.x, dirX,
        minX, maxX,
        tEnter, tExit))
    {
        return false;
    }

    if (!ClipSegmentAxis(
        start.y, dirY,
        minY, maxY,
        tEnter, tExit))
    {
        return false;
    }

    if (!ClipSegmentAxis(
        start.z, dirZ,
        minZ, maxZ,
        tEnter, tExit))
    {
        return false;
    }

    return true;
}


//==================================================
// プレイヤーが壁に遮られているか
//==================================================

bool MapBoundary::IsWallOccludingPlayer(
    const DirectX::XMFLOAT3& cameraPosition,
    const DirectX::XMFLOAT3& playerPosition,
    const DirectX::XMINT3& playerSize,
    const MapBoundaryWall& wall
) const
{
    if (playerSize.x <= 0 ||
        playerSize.y <= 0 ||
        playerSize.z <= 0)
    {
        return false;
    }

    // プレイヤーの横方向の調査位置
    const float offsetX =
        (std::max)(0.0f, playerSize.x * 0.5f - 0.15f);

    const float offsetZ =
        (std::max)(0.0f, playerSize.z * 0.5f - 0.15f);

    // プレイヤーの高さ方向の調査位置
    const float bottomY =
        (std::min)(0.15f, playerSize.y * 0.25f);

    const float middleY =
        playerSize.y * 0.5f;

    const float topY =
        playerSize.y - bottomY;

    //==================================================
    // 調査する位置
    //
    // 足元・胴体・頭部・左右・前後
    //==================================================

    const DirectX::XMFLOAT3 sampleOffsets[7] =
    {
        { 0.0f,       bottomY,  0.0f },
        { 0.0f,       middleY,  0.0f },
        { 0.0f,       topY,     0.0f },

        { -offsetX,   middleY,  0.0f },
        { offsetX,    middleY,  0.0f },

        { 0.0f,       middleY, -offsetZ },
        { 0.0f,       middleY,  offsetZ }
    };

    const int sampleCount = 7;

    //==================================================
    // 各位置への視線を確認

    for (int i = 0; i < sampleCount; ++i)
    {
        DirectX::XMFLOAT3 targetPosition(
            playerPosition.x + sampleOffsets[i].x,
            playerPosition.y + sampleOffsets[i].y,
            playerPosition.z + sampleOffsets[i].z
        );

        if (IntersectSegmentWithWall(
            cameraPosition,
            targetPosition,
            wall))
        {
            return true;
        }
    }

    return false;
}


//==================================================
// 透明度の更新
//==================================================

void MapBoundary::UpdateTransparency(
    const DirectX::XMFLOAT3& cameraPosition,
    const DirectX::XMFLOAT3& playerPosition,
    const DirectX::XMINT3& playerSize,
    float deltaTime
)
{
    // 透明度の変化速度
    // 4.0なら約0.25秒で完全に透明・不透明になる
    const float fadeSpeed = 4.0f;

    const float fadeAmount =
        (std::max)(0.0f, deltaTime) * fadeSpeed;

    //==================================================
    // すべての壁を確認

    for (MapBoundaryWall& wall : m_walls)
    {
        // プレイヤーを隠しているか
        const bool isOccluded =
            IsWallOccludingPlayer(
                cameraPosition,
                playerPosition,
                playerSize,
                wall
            );

        // 遮蔽されている場合は透明
        // 遮蔽されていない場合は不透明
        const float targetOpacity =
            isOccluded ? 0.0f : 1.0f;

        //==================================================
        // 透明度を徐々に変更

        if (wall.opacity > targetOpacity)
        {
            wall.opacity =
                (std::max)(
                    targetOpacity,
                    wall.opacity - fadeAmount
                    );
        }
        else if (wall.opacity < targetOpacity)
        {
            wall.opacity =
                (std::min)(
                    targetOpacity,
                    wall.opacity + fadeAmount
                    );
        }
    }
}