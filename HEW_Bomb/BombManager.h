#pragma once
#ifndef __BOMB_MANAGER_H__
#define __BOMB_MANAGER_H__

#include <vector>
#include <DirectXMath.h>
#include <memory>

#include "Bomb.h"

#include <deque>
#include "GridPosition.h"

class GridManager;
class BombInventory;

class BombManager
{
public:
    BombManager();
    ~BombManager();

    //// 選択中の爆弾を設置して登録する
    //bool AddBomb(
    //    const GridPosition& position,
    //    GridManager& grid,
    //    BombInventory& inventory
    //);

    // 回転を指定して爆弾を設置する
    bool AddBomb(
        const GridPosition& position,
        const DirectX::XMFLOAT3& rotation,
        GridManager& grid,
        BombInventory& inventory
    );

    // 指定位置の爆弾を取得する
    Bomb* GetBombAt(const GridPosition& position);
    const Bomb* GetBombAt(const GridPosition& position) const;

    // 指定位置に爆弾があるか
    bool HasBombAt(const GridPosition& position) const;

    // 指定位置の爆弾を回収して削除する
    bool RemoveBombAt(
        const GridPosition& position,
        GridManager& grid,
        BombInventory& inventory
    );

    // 爆発済みの爆弾を削除する
    void RemoveExplodedBombs(GridManager& grid);

    // すべての爆弾を回収して削除する
    void Clear(GridManager& grid);

    // 登録されている爆弾の数
    int GetBombCount() const;


    // Undo用の状態を保存
    bool SaveUndoState();

    // 保存した状態に戻す
    bool RestoreUndoState();

    // 保存した状態を破棄
    void DiscardUndoState();

    // 連鎖爆発を開始する
    bool StartDetonation(
        GridManager& grid,
        float stepDelay = 0.15f,
        const std::vector<GridPosition>* pSpotPositions = nullptr,
        std::vector<GridPosition>* outFirstExplodedPositions = nullptr
    );

    // 毎フレーム更新：ディレイ経過後に次の1個を起爆し、今回の爆発範囲を返す
    void Update(
        float dt,
        GridManager& grid,
        std::vector<GridPosition>* outExplodedPositions = nullptr
    );

    // 連鎖爆発中かどうか
    bool IsDetonating() const;

    // 指定された爆発範囲内の爆弾を連鎖キューに追加
    void EnqueueChainBombs(
        const std::vector<GridPosition>& positions
    );

    // 連鎖爆発の待機キュー・タイマー・進行状態をリセットする
    void ResetDetonationQueue();

private:

    // 指定爆弾を1個起爆し、範囲内の未爆発爆弾をキュー末尾へ追加する
    void DetonateSingleBomb(
        Bomb* targetBomb,
        const GridManager& grid,
        std::vector<GridPosition>* outExplodedPositions
    );

    // キューに重複なく座標を追加する
    void EnqueuePositionIfUnique(const GridPosition& pos);

    // キューが空になった際の終了処理（爆発済み爆弾の削除とフラグ解除）
    void FinishDetonation(GridManager& grid);

    std::vector<std::unique_ptr<Bomb>> m_bombs;

    // Undo用の爆弾保存データ
    std::vector<Bomb> m_savedBombs;

    // 保存データが存在するか
    bool m_hasSavedState;

    // 連鎖起爆待ちの座標キュー
    std::deque<GridPosition> m_detonationQueue;

    // 1個起爆してから次の1個を起爆するまでの間隔（秒）
    float m_stepDelay;

    // 次の起爆までの残り待機時間（秒）
    float m_delayTimer;

    // 連鎖爆発進行中フラグ
    bool m_isDetonating;
};

#endif
