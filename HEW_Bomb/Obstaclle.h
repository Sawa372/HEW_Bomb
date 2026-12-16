#pragma once
#ifndef __OBSTACLLE_H__
#define __OBSTACLLE_H__

#include "GridObject.h"

// 壁を表すクラス
class Obstaclle : public GridObject
{
public:
    Obstaclle(const GridPosition& position);
    ~Obstaclle() override;

    // 爆発を受けたときの処理
    void OnExplosion() override;

    // オブジェクトの種類を取得
    GridObjectType GetType() const override;

    // オブジェクトの状態をコピーする
    std::unique_ptr<GridObject> Clone() const override;

private:
    //==========================================
    // 当たり判定サイズ
    static constexpr int COLLISION_WIDTH = 1;  // X
    static constexpr int COLLISION_HEIGHT = 1; // Y
    static constexpr int COLLISION_DEPTH = 1;  // Z
};

#endif // __OBSTACLLE_H__