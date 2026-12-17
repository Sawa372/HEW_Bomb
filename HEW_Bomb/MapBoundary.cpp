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
            DirectX::XMINT3(0, 0, -5),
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
            DirectX::XMINT3(0, 0, 5),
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
            DirectX::XMINT3(-5, 0, 0),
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
            DirectX::XMINT3(5, 0, 0),
            DirectX::XMINT3(1, 10, 9),
            DirectX::XMINT3(0, 180, 0),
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
// カメラ方向と壁の法線方向の一致度
//==================================================

float MapBoundary::GetWallAngleAlignment(
    const DirectX::XMFLOAT3& cameraPosition,
    const DirectX::XMFLOAT3& playerPosition,
    const MapBoundaryWall& wall
) const
{
    // プレイヤーからカメラへ向かう水平ベクトル
    const float dx =
        cameraPosition.x - playerPosition.x;

    const float dz =
        cameraPosition.z - playerPosition.z;

    // 水平方向の長さ
    const float length =
        std::sqrt(dx * dx + dz * dz);

    if (length < 0.0001f)
    {
        return 0.0f;
    }

    // 正規化
    // ズーム距離には影響されない
    const float directionX = dx / length;
    const float directionZ = dz / length;

    //==================================================
    // 壁の法線方向

    float normalX = 0.0f;
    float normalZ = 0.0f;

    const bool isXWall =
        wall.collisionSize.x <= wall.collisionSize.z;

    if (isXWall)
    {
        normalX =
            wall.position.x > playerPosition.x
            ? 1.0f
            : -1.0f;
    }
    else
    {
        normalZ =
            wall.position.z > playerPosition.z
            ? 1.0f
            : -1.0f;
    }

    //==================================================
    // カメラ方向と壁の方向の一致度

    const float alignment =
        directionX * normalX +
        directionZ * normalZ;

    return (std::max)(
        0.0f,
        (std::min)(1.0f, alignment)
        );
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
    // 現在の方式ではプレイヤーサイズを使用しない。
    // 既存の関数呼び出しとの互換性のため引数を保持する。
    (void)playerSize;

    //==================================================
    // 角度による透明化設定

    // この一致度から透明化開始
    const float fadeStartAlignment = 0.20f;

    // この一致度以上で完全透明
    const float fadeEndAlignment = 0.65f;

    // 透明度の変化速度
    const float fadeSpeed = 4.0f;

    const float fadeAmount =
        (std::max)(0.0f, deltaTime) * fadeSpeed;

    //==================================================
    // すべての壁を個別に判定

    for (MapBoundaryWall& wall : m_walls)
    {
        // カメラと壁の方向の一致度
        const float alignment =
            GetWallAngleAlignment(
                cameraPosition,
                playerPosition,
                wall
            );

        //==================================================
        // 目標透明度を計算

        float t =
            (alignment - fadeStartAlignment) /
            (fadeEndAlignment - fadeStartAlignment);

        // 0～1に制限
        t = (std::max)(
            0.0f,
            (std::min)(1.0f, t)
            );

        // 滑らかな変化
        t = t * t * (3.0f - 2.0f * t);

        // 方向が一致するほど透明にする
        const float targetOpacity = 1.0f - t;

        //==================================================
        // 現在の透明度を目標値へ近づける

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

        // 念のため0～1に制限
        wall.opacity =
            (std::max)(
                0.0f,
                (std::min)(1.0f, wall.opacity)
                );
    }
}