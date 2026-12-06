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

protected:
    // オブジェクトを破壊済みにする
    void Destroy();

private:
    // グリッド上の座標
    GridPosition m_position;

    // 破壊されたか
    bool m_isDestroyed;

    // 当たり判定サイズ（幅・高さ・奥行き）
    DirectX::XMINT3 m_collisionSize;
};

#endif // __GRID_OBJECT_H__