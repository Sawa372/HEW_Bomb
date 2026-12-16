#pragma once
#ifndef __SCENE_GAME_H__
#define __SCENE_GAME_H__

#include "Scene.h"
#include "Camera.h"
#include "Map.h"
#include "MapRenderer.h"
#include "Player.h"
#include "BombInventory.h"
#include "Effect.h"
#include "Pillar.h"
#include <Windows.h>
#include "HasBombUI.h"
#include "LifeUI.h"
#include "MenuUI.h"
#include <Windows.h>

#include "Effekseer/Effekseer.h"
#include "Effekseer/EffekseerRendererDX11.h"
#include "EffectManager.h"
#include <string>

#include "BackGround.h"
#include "DeathDirection.h"
#include "ScreenFade.h"
#include "GameOverDirection.h"
#include "GameClear.h"

class SceneGame : public Scene
{
private:
    Effekseer::ManagerRef m_efkMng;
    EffekseerRendererDX11::RendererRef m_efkRenderer;
    Effekseer::EffectRef m_effect;
    Effekseer::Handle m_laserHandle = -1;

public:
    SceneGame();
    ~SceneGame();

    void Update() final;
    void Draw() final;
    Effect* GetEffect();

private:

    //==================================================
    // カメラ
    Camera* m_pCamera;

    //==================================================
    // UI
    HasBombUI* m_pHasBombUI;
    LifeUI* m_pLifeUI;
    MenuUI* m_pMenuUI;

    // Direction
    DeathDirection* m_pDeathDirection;
    bool m_isDeathSequenceActive = false;
    int m_pendingLifeAfter = 0;
    std::string m_lastDeathReason;

    GameOverDirection* m_pGameOverDrc;
    GameClear* m_pGameClear;

    //==================================================
    // ゲーム管理

    Map m_map;
    MapRenderer m_mapRenderer;
    Player m_player;

    // 爆弾の所持数・選択状態
    // ステージごとの初期設定を行う
    BombInventory m_bombInventory;

    EffectManager m_effectManager;
    Effect* m_pEffect;   
    Pillar m_pillar;

    //==================================================
    // 爆発範囲プレビュー

    // Playerから設置予定位置・回転・選択中の爆弾を取得して更新
    void UpdateBombPreview();

    bool m_isGameOver;

    LARGE_INTEGER m_perfFreq{};
    LARGE_INTEGER m_prevTime{};
    bool m_hasPrevTime = false;

    bool m_requestedTitle;

    // 背景
    BackGround* m_pBg;

    //==================================================
    // プレイヤー縦移動用

    float m_cameraFollowDelayTimer; // 残り待機時間

    float m_pendingTargetY; // 待機後に反映する目標Y座標

    float m_lastPlayerWorldY; // 直前のプレイヤーY座標
    
    bool m_hasPendingCameraY; // 反映待ちがあるか

    ScreenFade* m_pSFade;

    //==================================================
    // 死亡ディレイ

    bool m_isDeathDelayActive = false;
    float m_deathDelayTimer = 0.0f;
    float m_deathDelayDuration = 2.0f; // 0.6秒(調整可能）
    int m_pendingLifeAfter = 0;
    std::string m_pendingDeathReason;
};

#endif



