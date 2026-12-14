#pragma once
#ifndef __FADE_MANAGER_H__
#define __FADE_MANAGER_H__

#include <DirectXMath.h>
#include "ScreenFade.h"
#include "Sprite.h"

class FadeManager
{
public:
    static FadeManager& Get()
    {
        static FadeManager instance;
        return instance;
    }

    void Initialize()
    {
        if (!m_initialized)
        {
            m_fade.Initialize();
            m_initialized = true;
        }
    }

    ScreenFade& Fade() { return m_fade; }
    const ScreenFade& Fade() const { return m_fade; }

    // タイトル -> ゲーム遷移の開始（ここが一箇所の入口）
    void StartTitleToGame(float closeSec = 0.45f, float openSec = 0.45f)
    {
        Initialize();
        m_openDuration = openSec;
        m_pendingGameScene = true;
        m_fade.StartClose(closeSec);
    }

    // 閉じきったか（シーン生成タイミング）
    bool ShouldSwitchToGame() const
    {
        return m_pendingGameScene && m_fade.IsClosed();
    }

    // ゲームシーン開始時に呼ぶ（中央から円を広げる）
    void OnGameSceneEntered()
    {
        Initialize();
        if (m_pendingGameScene)
        {
            m_pendingGameScene = false;
            m_fade.StartOpen(m_openDuration);
        }
    }

    void Update(float deltaTime)
    {
        m_fade.Update(deltaTime);
    }

    // 2D画面 (1280x720) 上にアイリスワイプを描画
    void Draw2D(float width = 1280.0f, float height = 720.0f)
    {
        if (!m_fade.IsActive())
        {
            return;
        }

        DirectX::XMFLOAT4X4 view, proj, centerWorld;
        DirectX::XMMATRIX mView = DirectX::XMMatrixLookAtLH(
            DirectX::XMVectorSet(0.0f, 0.0f, -5.0f, 0.0f),
            DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),
            DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f)
        );
        DirectX::XMMATRIX mProj = DirectX::XMMatrixOrthographicOffCenterLH(
            0.0f, width, height, 0.0f, 30.0f, 100.0f
        );
        mView = DirectX::XMMatrixTranspose(mView);
        mProj = DirectX::XMMatrixTranspose(mProj);
        DirectX::XMStoreFloat4x4(&view, mView);
        DirectX::XMStoreFloat4x4(&proj, mProj); 

        Sprite::SetView(view);
        Sprite::SetProjection(proj);

        // クアッド中心を画面中央 (width/2, height/2) に置く
        DirectX::XMMATRIX mWorld = DirectX::XMMatrixTranslation(width * 0.5f, height * 0.5f, 0.0f);
        mWorld = DirectX::XMMatrixTranspose(mWorld);
        DirectX::XMStoreFloat4x4(&centerWorld, mWorld);

        Sprite::SetWorld(centerWorld);
        m_fade.Draw(width, height);
    }

private:
    FadeManager()
        : m_initialized(false)
        , m_pendingGameScene(false)
        , m_openDuration(0.45f)
    {
    }

    ScreenFade m_fade;
    bool m_initialized;
    bool m_pendingGameScene;
    float m_openDuration;
};

#endif