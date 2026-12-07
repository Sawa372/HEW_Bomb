#pragma once
#ifndef __OIL_CAN_H__
#define __OIL_CAN_H__

#include "GridObject.h"

#include <vector>

class GridManager;

class OilCan : public GridObject
{
public:
    OilCan(const GridPosition& position);
    ~OilCan() override;

    // 爆発を受けたときの処理
    void OnExplosion() override;

    // オブジェクトの種類を取得
    GridObjectType GetType() const override;

    // オブジェクトの状態をコピーする
    std::unique_ptr<GridObject> Clone() const override;

    // オイル缶が爆発したときの範囲を取得
    std::vector<GridPosition> GetExplosionPositions(
        const GridManager& grid
    ) const;

private:
    //==========================================
   // 当たり判定サイズ
   // 幅・高さ・奥行き
    static constexpr int COLLISION_WIDTH = 1;  // X
    static constexpr int COLLISION_HEIGHT = 2; // Y
    static constexpr int COLLISION_DEPTH = 1;  // Z
   
};

#endif