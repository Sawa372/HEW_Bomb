#include "ShadowMap.h"

//==================================================
// コンストラクタ

ShadowMap::ShadowMap()
    : m_pDepthStencil(nullptr)
    , m_width(0)
    , m_height(0)
    , m_initialized(false)
{
}

//==================================================
// デストラクタ

ShadowMap::~ShadowMap()
{
    Uninitialize();
}

//==================================================
// 初期化

bool ShadowMap::Initialize(UINT width, UINT height)
{
    // サイズ確認
    if (width == 0 || height == 0)
    {
        return false;
    }

    // すでに初期化済みなら成功扱い
    if (m_initialized)
    {
        return true;
    }

    // 深度テクスチャ作成
    DepthStencil* pDepthStencil = new DepthStencil();

    HRESULT hr = pDepthStencil->Create(
        width,
        height,
        false
    );

    if (FAILED(hr))
    {
        delete pDepthStencil;
        return false;
    }

    m_pDepthStencil = pDepthStencil;

    m_width = width;
    m_height = height;

    m_initialized = true;

    return true;
}

//==================================================
// 解放

void ShadowMap::Uninitialize()
{
    SAFE_DELETE(m_pDepthStencil);

    m_width = 0;
    m_height = 0;

    m_initialized = false;
}

//==================================================
// シャドウマップへの描画開始

void ShadowMap::Begin()
{
    if (!m_initialized)
    {
        return;
    }

    // 深度専用の描画先に切り替える
    SetDepthOnlyTarget(m_pDepthStencil);

    // 深度テストを有効にする
    SetDepthTest(DEPTH_ENABLE);

    // 深度情報を初期化
    m_pDepthStencil->ClearDepth();
}

//==================================================
// シャドウマップへの描画終了

void ShadowMap::End()
{
    if (!m_initialized)
    {
        return;
    }

    // 通常の描画先に戻す
    RenderTarget* pRTV = GetDefaultRTV();

    if (pRTV != nullptr)
    {
        SetRenderTargets(
            1,
            &pRTV,
            GetDefaultDSV()
        );
    }

    // 通常の深度テストを有効にする
    SetDepthTest(DEPTH_ENABLE);
}

//==================================================
// 深度テクスチャ取得

ID3D11ShaderResourceView* ShadowMap::GetDepthTexture() const
{
    if (!m_initialized)
    {
        return nullptr;
    }

    return m_pDepthStencil->GetResource();
}

//==================================================
// 初期化確認

bool ShadowMap::IsInitialized() const
{
    return m_initialized;
}