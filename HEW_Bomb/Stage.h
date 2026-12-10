#pragma once
#ifndef __STAGE_H__
#define __STAGE_H__

#include "GridObject.h"

// ステージを表すクラス
class Stage: public GridObject
{
public:
    Stage(const GridPosition& position);
    ~Stage() override;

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

#endif // __STAGE_H__