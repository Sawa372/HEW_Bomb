#pragma once
#ifndef __SHADOW_MAP_H__
#define __SHADOW_MAP_H__

#include "Texture.h"

//==================================================
// シャドウマップ管理クラス
// 深度情報を保存するテクスチャを管理する
//==================================================

class ShadowMap
{
public:
    ShadowMap();
    ~ShadowMap();

    // 初期化
    bool Initialize(UINT width, UINT height);

    // 解放
    void Uninitialize();

    // シャドウマップへの描画開始
    void Begin();

    // シャドウマップへの描画終了
    void End();

    // 深度テクスチャ取得
    ID3D11ShaderResourceView* GetDepthTexture() const;

    // 初期化確認
    bool IsInitialized() const;

private:
    DepthStencil* m_pDepthStencil;

    UINT m_width;
    UINT m_height;

    bool m_initialized;
};

#endif