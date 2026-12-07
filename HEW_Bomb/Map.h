#pragma once
#ifndef __MAP_H__
#define __MAP_H__

#include "GridManager.h"
#include "GridObjectManager.h"
#include "BombManager.h"
#include "DetonationSpot.h"

#include <DirectXMath.h>

#include <vector>

#include "Effect.h"

//==================================================
// ステージのマップを管理するクラス
// グリッドの初期化やステージ内の壁・オブジェクトの配置を行う
// マップ作成用のヘッダのつもり
// 改善していく予定
//==================================================


class BombInventory;
class GridObject;

class Map
{
public:
    // コンストラクタ
    Map();

    // デストラクタ
    ~Map();

    // マップを初期化し、ステージの配置を作成する
    bool Initialize();

    // マップのグリッド情報を解放する
    void Clear();

    // 管理しているGridManagerを取得する
    // グリッドの情報を変更する場合に使用する
    GridManager& GetGridManager();

    // 管理しているGridManagerを取得する（読み取り専用）
    // グリッドの情報を参照する場合に使用する
    const GridManager& GetGridManager() const;

    // 指定位置のオブジェクトを取得（読み取り専用）
    const GridObject* GetObjectAt(
        const GridPosition& position
    ) const;

    // 指定位置のオブジェクトを指定角度に回転
    bool RotateObjectAt(
        const GridPosition& position,
        const DirectX::XMFLOAT3& rotation
    );

    // 爆発範囲内のオブジェクトに爆発を伝える
    void ProcessExplosion(
        const std::vector<GridPosition>& positions,
        std::vector<std::vector<GridPosition>>& outOilExplosionQueue
    );

    void SetEffect(Effect* pEffect);

    //==================================================
    // 爆弾の管理

   //// 爆弾を設置する
   // bool AddBomb(
   //     const GridPosition& position,
   //     BombInventory& inventory
   // );

    // 回転を指定して爆弾を設置する
    bool AddBomb(
        const GridPosition& position,
        const DirectX::XMFLOAT3& rotation,
        BombInventory& inventory
    );

    // 爆弾を回収する
    bool RemoveBombAt(
        const GridPosition& position,
        BombInventory& inventory
    );

    // 指定位置の爆弾を取得する
    Bomb* GetBombAt(const GridPosition& position);
    const Bomb* GetBombAt(const GridPosition& position) const;

    // 指定位置に爆弾があるか
    bool HasBombAt(const GridPosition& position) const;

    // 設置済み爆弾の数
    int GetBombCount() const;

    // 指定位置の爆弾を起爆する
    // 爆発したすべてのマスを outAffectedPositions に記録する
    bool DetonateBombAt(
        const GridPosition& position,
        std::vector<GridPosition>* outAffectedPositions = nullptr
    );


    // 起爆スポットを登録
    bool AddDetonationSpot(const GridPosition& position);

    // 登録されている起爆スポット一覧を取得
    const std::vector<DetonationSpot>& GetDetonationSpots() const;

    //==================================================
    // Undo処理

    // マップの状態を保存
    bool SaveUndoState();

    // 保存した状態に戻す
    bool RestoreUndoState();

    // 保存データを破棄
    void DiscardUndoState();

    // ====================
    // エフェクト用
    //
    // 爆弾が爆発した時のエフェクト
    void PlayExplosionEffect(const GridPosition position);
    // オブジェクトが破壊された時のエフェクト
    void PlayObjectEffect(const GridPosition position, GridObjectType type);
    // 毎フレーム呼び出し：連鎖爆発の待機タイマーを進め、時間になったら次の1個を起爆する
    void Update(float dt);

    // 起爆スポット上の爆弾から連鎖爆発を開始する（先頭の1個は即座に起爆、後続は stepDelay 秒間隔）
    bool StartDetonationFromSpots(float stepDelay = 0.15f);

    // 現在、連鎖爆発の進行中かどうかを取得する
    bool IsDetonating() const;

    // 直近の起爆フレームで発生した危険グリッド座標一覧を取得する（死亡判定に使用）
    const std::vector<GridPosition>& GetCurrentDangerousPositions() const;

private:
    // ステージ内の壁やオブジェクトの配置を作成する
    // Initialize()から呼び出される
    bool CreateStage();

    // 時間差連鎖爆発の爆発範囲を処理する
    // オイル缶の追加爆発・爆弾の連鎖登録も行う
    void ProcessTimedExplosion(
        const std::vector<GridPosition>& positions
    );

    // ステージにオブジェクトを登録
    bool RegisterStageObject(
        GridObjectType type,
        const GridPosition& position,
        const DirectX::XMFLOAT3& rotation =
        DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f)
    );


private:
    // ステージのグリッド情報を管理する
    GridManager m_gridManager;

    GridObjectManager m_gridObjectManager;

    // 設置済み爆弾を管理する
    BombManager m_bombManager;

    int n_FroorDistance;

    // 起爆スポット
    std::vector<DetonationSpot> m_detonationSpots;

    Effect* m_pEffect;

    // 今回のフレームで爆発が発生した危険グリッド座標
    std::vector<GridPosition> m_currentDangerousPositions;
};

#endif // __MAP_H__