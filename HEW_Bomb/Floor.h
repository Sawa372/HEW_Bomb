#pragma once
#ifndef __FLOOR_H__
#define __FLOOR_H__

#include "GridObject.h"

class Floor : public GridObject
{
public:
    Floor(const GridPosition& position);
    ~Floor() override;

    // 爆発を受けたときの処理
    void OnExplosion() override;

    // 床が落下中か確認
    bool IsFalling() const;

    // オブジェクトの種類を取得
    GridObjectType GetType() const override;

    // オブジェクトの状態をコピーする
    std::unique_ptr<GridObject> Clone() const override;

private:
    // 落下状態
    bool m_isFalling;


    // 当たり判定サイズ

    static constexpr int COLLISION_WIDTH = 1;  // X
    static constexpr int COLLISION_HEIGHT = 1; // Y
    static constexpr int COLLISION_DEPTH = 1;  // Z
};

#endif