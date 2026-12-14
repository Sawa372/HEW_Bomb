#pragma once
#ifndef __SCREEN_FADE_H__
#define __SCREEN_FADE_H__

#include <memory>
#include <DirectXMath.h>
#include "Shader.h"

class ScreenFade
{
public:
    enum class State
    {
        None,       // フェードなし（全開）
        Closing,    // 円が中央へ縮んで黒く閉じる
        Closed,     // 閉じきり（シーン切り替え待ち）
        Opening     // 円が中央から広がって開く
    };

public:
    ScreenFade();
    ~ScreenFade() = default;

    void Initialize();

    // radiusRatio: 1.0f = 画面全体を覆う最大半径 / 0.0f = 中心まで閉じきり
    void StartClose(float durationSec = 0.45f);
    void StartOpen(float durationSec = 0.45f);
    void Reset();

    void Update(float deltaTime);
    void Draw(float screenWidth = 1280.0f, float screenHeight = 720.0f) const;

    State GetState() const { return m_state; }
    bool IsClosing() const { return m_state == State::Closing; }
    bool IsClosed() const { return m_state == State::Closed; }
    bool IsOpening() const { return m_state == State::Opening; }
    bool IsActive() const { return m_state != State::None; }

private:
    State m_state;
    float m_radiusRatio; // 1.0 = 全開, 0.0 = 完全閉鎖
    float m_duration;
    float m_spinAngle;
    std::shared_ptr<PixelShader> m_irisPS;
};

#endif