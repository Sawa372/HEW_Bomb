#pragma once

#include <DirectXMath.h>
#include <vector>
#include "GridPosition.h"
#include "Camera.h"
#include "Bomb.h"
#include "BombRotation.h"



class Map;
class BombInventory;
class GridCollision;
class GridManager;

class Player
{
private:
    // プレイヤーの向き
    struct PLAYERDIRECTION
    {
        bool XPlus;  // X+を正面に見ている
        bool XMinus; // X-を正面に見ている
        bool ZPlus;  // Z+を正面に見ている
        bool ZMinus; // Z-を正面に見ている
    };
public:
    Player();
    ~Player();

    // プレイヤーの初期化
    void Initialize(const GridPosition& startPos, const GridManager& gridManager);

    // プレイヤーの更新
    // 移動、爆弾操作、爆弾選択をまとめて管理する
    void Update(
        Map& map,
        BombInventory& inventory,
        const GridCollision& gridCollision
    );

    // プレイヤーの現在位置を取得
    GridPosition PlayerGetPosition() const;

    // プレイヤーの向きを取得
    PLAYERDIRECTION PlayerGetDirection() const;

    // 爆弾の設置予定位置を取得
    // SceneGameの爆発範囲プレビューで使用する
    const GridPosition& GetBombPlacementPosition() const;

    // 爆弾の設置回転を取得
    // SceneGameの爆発範囲プレビューで使用する
    const DirectX::XMFLOAT3& GetBombPlacementRotation() const;

    // 爆弾の設置回転を設定
    // 将来的にはプレイヤーの向きから設定する
    void SetBombPlacementRotation(
        const DirectX::XMFLOAT3& rotation
    );

    void SetCamera(Camera* pCamera);

    // プレイヤー死亡判定
    // 危険範囲にプレイヤーがいるか確認
    bool CheckDeath(
        const std::vector<GridPosition>& dangerousPositions
    ) const;

    // 現在の残機を取得
    int GetLife() const;

    // プレイヤーの当たり判定サイズを取得
    DirectX::XMINT3 GetCollisionSize() const;

    // プレイヤーモデルの回転角度を取得
    DirectX::XMFLOAT3 GetModelRotation() const;

    // 選択中の爆弾取得
    int GetSelectedBpmbIndex() const;

    // プレイヤーの向きと爆弾の回転から、最終的な設置回転角度を計算する
    DirectX::XMFLOAT3 ComputeBombPlacementRotation() const;

    void StartSlide(const GridManager& gridManager, const GridPosition& fromGrid, const GridPosition& toGrid);

    void UpdateSlide(float dt);

    bool IsSliding() const;

    const DirectX::XMFLOAT3& GetVisualWorldPos() const;

    void SnapVisualToGrid(const GridManager& gridManager, const GridPosition& gridPos);

    DirectX::XMFLOAT3 GetVisualModelRotation() const;

    bool IsRotating() const;

private:

    //==================================================
    // プレイヤーの基本情報


    PLAYERDIRECTION m_playerDirection; // プレイヤーの向き

    GridPosition m_playerPos; // グリッド上のプレイヤー位置

    int m_nLife;    // プレイヤー残機

    // 移動キーの押しっぱなし防止
    bool m_isKeyReleased;

    GridPosition m_startPos;  // プレイヤーの初期位置


    //==================================================
    // 爆弾の設置情報

    // 爆弾を設置する予定のグリッド座標
    GridPosition m_bombPlacementPosition;

    // 爆弾の回転
    DirectX::XMFLOAT3 m_bombPlacementRotation;


    //==================================================
    // 爆弾操作用のキー入力状態　

    bool m_isPlaceRetrieveKeyReleased;  // 設置・回収：Space
    bool m_isPlaceRetrieveHolding;      // 起爆：E　を長押し中か
    bool m_placeRetrieveExecuted;       // 長押しが達成されたか

    // 爆弾選択
    int m_selectedBombIndex;

    bool m_isBombNextKeyReleased;       // 次の爆弾：1
    bool m_isBombPreviousKeyReleased;   // 前の爆弾：2

    // 爆弾回転
    bool m_isRotateXKeyReleased;        // X軸回転：3
    bool m_isRotateYKeyReleased;        // Y軸回転：4

    // 爆弾の回転管理
    BombRotation m_bombRotation;

    // カメラ情報
    Camera* m_pCamera;

    Bomb* m_pBomb;


    //==========================================
    // 当たり判定サイズ

    static constexpr int COLLISION_WIDTH = 1;  // X
    static constexpr int COLLISION_HEIGHT = 2; // Y
    static constexpr int COLLISION_DEPTH = 1;  // Z


    GridPosition m_savedPlayerPosBeforeDetonate;
    GridPosition m_savedPlacementPosBeforeDetonate;

    // 起爆後、連鎖爆発の結果を待っているか
    bool m_isDetonationResultPending;


    //==================================================
    // プレイヤースライド移動用

    bool m_isSliding;

    float m_slideElapsed;

    float m_slideDuration; // スライド時間（秒）

    DirectX::XMFLOAT3 m_slideStartPos;

    DirectX::XMFLOAT3 m_slideTargetPos;

    DirectX::XMFLOAT3 m_visualWorldPos;

    bool m_isFloorKeyReleased;

    //==================================================
   // プレイヤー回転用

    bool m_isRotating;

    float m_rotElapsed;

    float m_rotDuration; // 回転にかかる秒数

    float m_rotStartYaw;

    float m_rotTargetYaw;

    float m_visualYaw;

    void StartYawRotation(float targetYaw);

    float NormalizeAngleDeg(float angle);
};