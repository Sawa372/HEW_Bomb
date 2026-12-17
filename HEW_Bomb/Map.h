#pragma once
#ifndef __MAP_H__
#define __MAP_H__

#include "GridPosition.h"
#include "GridManager.h"
#include "GridObjectManager.h"
#include "BombManager.h"
#include "DetonationSpot.h"
#include "GridObjectType.h"
#include "Effect.h"
#include "MapBoundary.h"

#include <DirectXMath.h>
#include <vector>

class Bomb;
class BombInventory;
class GridObject;

//==================================================
// ステージのマップを管理するクラス
// グリッドの初期化、ステージ内の壁・オブジェクト、爆弾などを管理する
//==================================================
class Map
{
public:
    Map();
    ~Map();

    // マップの初期化・解放
    bool Initialize();
    void Clear();

    // GridManagerの取得
    GridManager& GetGridManager();
    const GridManager& GetGridManager() const;

    // 境界壁管理クラスの取得
    MapBoundary& GetMapBoundary();
    const MapBoundary& GetMapBoundary() const;

    // 指定位置のオブジェクトを取得（読み取り専用）
    const GridObject* GetObjectAt(const GridPosition& position) const;

    // 指定位置のオブジェクトを回転
    bool RotateObjectAt(
        const GridPosition& position,
        const DirectX::XMFLOAT3& rotation
    );

    // 爆発範囲内のオブジェクトを処理する
    // 破壊された床の落下経路も記録する
    void ProcessExplosion(
        const std::vector<GridPosition>& positions,
        std::vector<std::vector<GridPosition>>& outOilExplosionQueue,
        std::vector<GridPosition>* outFallingFloorPositions = nullptr
    );

    // エフェクト管理
    void SetEffect(Effect* pEffect);
    void PlayExplosionEffect(const GridPosition position);
    void PlayObjectEffect(const GridPosition position, GridObjectType type);

    //==================================================
    // 爆弾の管理

    bool AddBomb(
        const GridPosition& position,
        const DirectX::XMFLOAT3& rotation,
        BombInventory& inventory
    );

    bool RemoveBombAt(
        const GridPosition& position,
        BombInventory& inventory
    );

    Bomb* GetBombAt(const GridPosition& position);
    const Bomb* GetBombAt(const GridPosition& position) const;
    bool HasBombAt(const GridPosition& position) const;
    int GetBombCount() const;

    // 指定位置の爆弾を起爆
    bool DetonateBombAt(
        const GridPosition& position,
        std::vector<GridPosition>* outAffectedPositions = nullptr
    );

    //==================================================
    // 起爆スポット

    bool AddDetonationSpot(const GridPosition& position);
    const std::vector<DetonationSpot>& GetDetonationSpots() const;

    // 起爆スポット上の爆弾から時間差連鎖爆発を開始
    bool StartDetonationFromSpots(float stepDelay = 0.15f);

    // 毎フレーム更新
    void Update(float dt);

    // 連鎖爆発中かどうか
    bool IsDetonating() const;

    // 直近の起爆フレームで発生した危険座標（死亡判定用）
    const std::vector<GridPosition>& GetCurrentDangerousPositions() const;

    // 現在のフレームで発生した床の落下経路を取得
    const std::vector<GridPosition>& GetCurrentFallingFloorPositions() const;
    //==================================================
    // Undo処理

    bool SaveUndoState();
    bool RestoreUndoState();
    void DiscardUndoState();

    // 破壊対象オブジェクトの個数取得
    int GetGeneratorCount() const;
    int GetComputerCount() const;
    int GetNetworkServerCount() const;
    int GetRemainingTargetCount() const;

    // 階層間の床の間隔を取得
    int GetFloorDistance() const;

private:
    // ステージ作成
    bool CreateStage();

    // 時間差連鎖爆発の範囲を処理
    void ProcessTimedExplosion(
        const std::vector<GridPosition>& positions
    );

    // ステージオブジェクトを生成・配置
    bool RegisterStageObject(
        GridObjectType type,
        const GridPosition& position,
        const DirectX::XMFLOAT3& rotation =
        DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f)
    );

private:
    GridManager m_gridManager;
    GridObjectManager m_gridObjectManager;
    BombManager m_bombManager;

    int n_FroorDistance;

    // 境界壁
    MapBoundary m_mapBoundary;

    // 起爆スポット
    std::vector<DetonationSpot> m_detonationSpots;

    // 今回のフレームで発生した危険グリッド座標
    std::vector<GridPosition> m_currentDangerousPositions;

    // 今回のフレームで発生した床の落下経路
    std::vector<GridPosition> m_currentFallingFloorPositions;

    Effect* m_pEffect;
};

#endif // __MAP_H__
