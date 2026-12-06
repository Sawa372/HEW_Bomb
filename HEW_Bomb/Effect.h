#pragma once

#include "EffectManager.h"
#include <DirectXMath.h>
#include <string>

class Effect
{
public:
    Effect();
    ~Effect();

    // エフェクトシステムの初期化と一括読み込み
    bool Initialize();

    // 読み込み済みリソースの解放
    void Clear();

    // エフェクト再生（ハンドルを返す）
    Effekseer::Handle Play(
        const std::string& effectKey,
        float x = 0.0f,
        float y = 0.0f,
        float z = 0.0f);

    // 再生中エフェクトの位置・回転・拡縮を設定
    void SetTransform(
        Effekseer::Handle handle,
        const DirectX::XMFLOAT3& pos,
        const DirectX::XMFLOAT3& rot,
        const DirectX::XMFLOAT3& scale);

    void Update();
    void Draw(
        const DirectX::XMFLOAT3& camPos,
        const DirectX::XMFLOAT3& camLook,
        float fovy,
        float aspect,
        float nearZ,
        float farZ);

private:
    EffectManager m_effectManager;
};