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

// 境界壁1枚分の情報
struct MapBoundaryWall
{
    // ワールド座標
    DirectX::XMINT3 position;

    // 当たり判定のサイズ
    DirectX::XMINT3 collisionSize;

    // 回転角度（度数法）
    DirectX::XMINT3 rotation;

    // 使用するモデル
    BoundaryWallModel model;

    // 不透明度
    // 1.0 = 完全に不透明
    // 0.0 = 完全に透明
    float opacity;
};

//==================================================
// マップ境界の管理
//
// ・4枚の壁を管理
// ・位置、回転、大きさを保持
// ・プレイヤーとの衝突判定
// ・カメラによる遮蔽判定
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

    //==================================================
    // 透明化処理

    void UpdateTransparency(
        const DirectX::XMFLOAT3& cameraPosition,
        const DirectX::XMFLOAT3& playerPosition,
        const DirectX::XMINT3& playerSize,
        float deltaTime
    );

private:

    //==================================================
    // 当たり判定範囲の計算

    bool GetOccupiedRange(
        const DirectX::XMINT3& position,
        const DirectX::XMINT3& size,
        DirectX::XMINT3& minPosition,
        DirectX::XMINT3& maxPosition
    ) const;

    // 2つの範囲が重なっているか
    bool IsOverlapping(
        const DirectX::XMINT3& minA,
        const DirectX::XMINT3& maxA,
        const DirectX::XMINT3& minB,
        const DirectX::XMINT3& maxB
    ) const;

    //==================================================
    // カメラと壁の交差判定

    bool ClipSegmentAxis(
        float origin,
        float direction,
        float minValue,
        float maxValue,
        float& tEnter,
        float& tExit
    ) const;

    bool IntersectSegmentWithWall(
        const DirectX::XMFLOAT3& start,
        const DirectX::XMFLOAT3& end,
        const MapBoundaryWall& wall
    ) const;

    // プレイヤーが壁に遮られているか
    bool IsWallOccludingPlayer(
        const DirectX::XMFLOAT3& cameraPosition,
        const DirectX::XMFLOAT3& playerPosition,
        const DirectX::XMINT3& playerSize,
        const MapBoundaryWall& wall
    ) const;

private:

    // 4枚の境界壁
    std::vector<MapBoundaryWall> m_walls;
};

#endif // __MAP_BOUNDARY_H__