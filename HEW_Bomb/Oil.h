#pragma once
#ifndef __Oil_H__
#define __Oil_H__

#include "GridObject.h"

class Oil : public GridObject
{
public:
    Oil(const GridPosition& position);
    ~Oil() override;

    // 爆発を受けたときの処理
    void OnExplosion() override;

    // オブジェクトの種類を取得
    GridObjectType GetType() const override;

    // オブジェクトの状態をコピーする
    std::unique_ptr<GridObject> Clone() const override;
};

#endif