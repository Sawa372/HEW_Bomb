#pragma once
#ifndef __GRID_OBJECT_TYPE_H__
#define __GRID_OBJECT_TYPE_H__

//==================================================
// グリッドに配置するオブジェクトの種類
// 現在のモデルはすべて仮置き用
//==================================================
enum class GridObjectType
{
    None,       // オブジェクトなし

    NetworkServer,     // ネット
    Computer,          // コンピュータ
    Generator,         // 発電機？
                       //
    Pillar,            // 柱
    OilCan,            // オイル缶
    Oil,               // オイル
                       //
    Floor,             // 床
                       //
    Obstaclle,              // 壁

    Stage              // ステージ
};

#endif // __GRID_OBJECT_TYPE_H__