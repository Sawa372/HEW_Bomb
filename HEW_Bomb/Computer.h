#pragma once
#ifndef __COMPUTER_H__
#define __COMPUTER_H__

#include "GridObject.h"

class Computer : public GridObject
{
public:
    Computer(const GridPosition& position);
    ~Computer() override;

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
    static constexpr int COLLISION_HEIGHT = 2; // Y
    static constexpr int COLLISION_DEPTH = 1;  // Z

};

#endif