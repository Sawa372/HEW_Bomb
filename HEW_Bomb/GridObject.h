#pragma once
#ifndef __GRID_OBJECT_H__
#define __GRID_OBJECT_H__

#include "GridPosition.h"
#include "GridObjectType.h"
#include <memory>
#include <DirectXMath.h>

// グリッド上に配置されるオブジェクトの基底クラス
class GridObject
{
public:
    GridObject(
        const GridPosition& position,
        const DirectX::XMINT3& collisionSize =
        DirectX::XMINT3(1, 1, 1));
    virtual ~GridObject();

    // 爆発を受けたときの処理
    virtual void OnExplosion() = 0;

    // オブジェクトの座標を取得
    const GridPosition& GetPosition() const;

    // オブジェクトの種類を取得
    virtual GridObjectType GetType() const = 0;

    // 破壊されたか
    bool IsDestroyed() const;

    // オブジェクトの状態をコピーする
    virtual std::unique_ptr<GridObject> Clone() const = 0;

    // 当たり判定サイズを取得
    const DirectX::XMINT3& GetCollisionSize() const;

    // 回転後の当たり判定サイズを取得
    bool GetCollisionSizeForRotation(
        const DirectX::XMFLOAT3& rotation,
        DirectX::XMINT3& outSize
    ) const;

    // 回転後の当たり判定の最小オフセットを取得
    const GridPosition& GetCollisionMinOffset() const;

    // 指定角度での当たり判定範囲を取得
    bool GetCollisionBoundsForRotation(
        const DirectX::XMFLOAT3& rotation,
        GridPosition& outMinOffset,
        GridPosition& outMaxOffset
    ) const;

    // 回転角度を取得
    const DirectX::XMFLOAT3& GetRotation() const;

    // 回転角度を設定
    void SetRotation(const DirectX::XMFLOAT3& rotation);

    // 回転させる
    void Rotate(float x, float y, float z);

protected:
    // オブジェクトを破壊済みにする
    void Destroy();

private:
    // グリッド上の座標
    GridPosition m_position;

    // 破壊されたか
    bool m_isDestroyed;

    // 元の当たり判定サイズ（回転計算の基準）
    DirectX::XMINT3 m_originalCollisionSize;

    // 現在の当たり判定サイズ（回転後）
    DirectX::XMINT3 m_collisionSize;

    // 回転角度（度数法）
    DirectX::XMFLOAT3 m_rotation;

    // 現在の当たり判定範囲の最小オフセット
    GridPosition m_collisionMinOffset;
};

#endif // __GRID_OBJECT_H__