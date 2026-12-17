#pragma once
#ifndef __MAP_BOUNDARY_H__
#define __MAP_BOUNDARY_H__

#include <DirectXMath.h>
#include <vector>

// 境界壁が使用するモデル
enum class BoundaryWallModel
{
    Wall01,
    Wall02
};

//==================================================
// 境界壁1枚分の情報
//==================================================

struct MapBoundaryWall
{
    // ワールド座標（整数）
    DirectX::XMINT3 position;

    // 当たり判定サイズ
    // X・Z：中心基準
    // Y：底面基準
    DirectX::XMINT3 collisionSize;

    // 回転角度（度数法）
    DirectX::XMINT3 rotation;

    // 使用するモデル
    BoundaryWallModel model;

    // 不透明度
    // 1.0：不透明
    // 0.0：完全透明
    float opacity;
};

//==================================================
// マップ境界の管理クラス
//
// ・4枚の壁の管理
// ・壁の当たり判定
// ・カメラの旋回方向による透明化判定
// ・透明度の更新
//==================================================

class MapBoundary
{
public:

    MapBoundary();

    // 境界壁一覧を取得
    const std::vector<MapBoundaryWall>& GetWalls() const;

    // プレイヤーの移動判定
    bool CanMove(
        const DirectX::XMINT3& playerPosition,
        const DirectX::XMINT3& playerSize
    ) const;

    // カメラの方向に応じて壁の透明度を更新
    void UpdateTransparency(
        const DirectX::XMFLOAT3& cameraPosition,
        const DirectX::XMFLOAT3& playerPosition,
        const DirectX::XMINT3& playerSize,
        float deltaTime
    );

private:

    //==================================================
    // 当たり判定

    bool GetOccupiedRange(
        const DirectX::XMINT3& position,
        const DirectX::XMINT3& size,
        DirectX::XMINT3& minPosition,
        DirectX::XMINT3& maxPosition
    ) const;

    bool IsOverlapping(
        const DirectX::XMINT3& minA,
        const DirectX::XMINT3& maxA,
        const DirectX::XMINT3& minB,
        const DirectX::XMINT3& maxB
    ) const;

    //==================================================
    // カメラの旋回角度判定

    // カメラ方向と壁の法線方向の一致度を取得
    float GetWallAngleAlignment(
        const DirectX::XMFLOAT3& cameraPosition,
        const DirectX::XMFLOAT3& playerPosition,
        const MapBoundaryWall& wall
    ) const;

private:

    // 管理する境界壁
    std::vector<MapBoundaryWall> m_walls;
};

#endif // __MAP_BOUNDARY_H__