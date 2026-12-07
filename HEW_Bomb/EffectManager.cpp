#include "EffectManager.h"
#include "DirectX.h"

EffectManager::EffectManager()
    : m_efkManager(nullptr)
    , m_efkRenderer(nullptr)
    , m_elapsedTime(0.0f)
{
}

EffectManager::~EffectManager()
{
    // リークや終了順ミスを防ぐため、破棄時に必ず後始末を行う
    Finalize();
}

bool EffectManager::Initialize(int maxSprites)
{
    // 再初期化された場合に備えて既存リソースをクリア
    Finalize();

    // エフェクト管理マネージャー生成
    m_efkManager = Effekseer::Manager::Create(maxSprites);
    if (m_efkManager == nullptr)
    {
        return false;
    }

    // DirectX11のデバイス・コンテキストからEffekseer用グラフィックスデバイスを生成
    Effekseer::Backend::GraphicsDeviceRef graphicsDevice =
        EffekseerRendererDX11::CreateGraphicsDevice(GetDevice(), GetContext());

    // 描画用レンダラー生成
    m_efkRenderer = EffekseerRendererDX11::Renderer::Create(graphicsDevice, maxSprites);
    if (m_efkRenderer == nullptr)
    {
        Finalize();
        return false;
    }

    // 各種エフェクト形状（スプライト・リボン・リング・トラック・モデル）の描画モジュールを登録
    m_efkManager->SetSpriteRenderer(m_efkRenderer->CreateSpriteRenderer());
    m_efkManager->SetRibbonRenderer(m_efkRenderer->CreateRibbonRenderer());
    m_efkManager->SetRingRenderer(m_efkRenderer->CreateRingRenderer());
    m_efkManager->SetTrackRenderer(m_efkRenderer->CreateTrackRenderer());
    m_efkManager->SetModelRenderer(m_efkRenderer->CreateModelRenderer());

    // テクスチャ・3Dモデル・マテリアル・カーブの読み込みローダーを登録
    m_efkManager->SetTextureLoader(m_efkRenderer->CreateTextureLoader());
    m_efkManager->SetModelLoader(m_efkRenderer->CreateModelLoader());
    m_efkManager->SetMaterialLoader(m_efkRenderer->CreateMaterialLoader());
    m_efkManager->SetCurveLoader(Effekseer::MakeRefPtr<Effekseer::CurveLoader>());

    // ゲーム側の座標系に合わせて左手座標系（DirectX標準）を指定
    m_efkManager->SetCoordinateSystem(Effekseer::CoordinateSystem::LH);

    m_elapsedTime = 0.0f;
    return true;
}

void EffectManager::Finalize()
{
    // 読み込んだエフェクト参照を解放
    m_effects.clear();

    if (m_efkManager != nullptr)
    {
        m_efkManager->StopAllEffects();
        m_efkManager.Reset();
    }

    if (m_efkRenderer != nullptr)
    {
        m_efkRenderer.Reset();
    }
}

bool EffectManager::Load(const std::string& key, const char16_t* filePath)
{
    if (m_efkManager == nullptr || filePath == nullptr)
    {
        return false;
    }

    // ファイルからエフェクトを読み込み
    Effekseer::EffectRef effect = Effekseer::Effect::Create(m_efkManager, filePath);
    if (effect == nullptr)
    {
        // パス違いやファイル破損などで読み込み失敗
        return false;
    }

    // キーと紐づけて保存（同名キーがある場合は上書き）
    m_effects[key] = effect;
    return true;
}

Effekseer::EffectRef EffectManager::GetEffect(const std::string& key) const
{
    auto it = m_effects.find(key);
    if (it == m_effects.end())
    {
        return nullptr;
    }
    return it->second;
}

Effekseer::Handle EffectManager::Play(const std::string& key, float x, float y, float z)
{
    if (m_efkManager == nullptr)
    {
        return -1;
    }

    Effekseer::EffectRef effect = GetEffect(key);
    if (effect == nullptr)
    {
        // Load() し忘れているか、キー名が一致していない可能性あり
        return -1;
    }

    // 指定座標で再生開始し、制御用ハンドルを返す
    return m_efkManager->Play(effect, x, y, z);
}

Effekseer::Handle EffectManager::Play(const std::string& key, const DirectX::XMFLOAT3& pos)
{
    return Play(key, pos.x, pos.y, pos.z);
}

void EffectManager::Stop(Effekseer::Handle handle)
{
    if (m_efkManager != nullptr && handle >= 0)
    {
        m_efkManager->StopEffect(handle);
    }
}

void EffectManager::StopAll()
{
    if (m_efkManager != nullptr)
    {
        m_efkManager->StopAllEffects();
    }
}

void EffectManager::SetTransform(
    Effekseer::Handle handle,
    const DirectX::XMFLOAT3& pos,
    const DirectX::XMFLOAT3& rotDeg,
    const DirectX::XMFLOAT3& scale)
{
    // すでに再生終了しているハンドルに操作しないよう生存確認を行う
    if (m_efkManager == nullptr || !m_efkManager->Exists(handle))
    {
        return;
    }

    Effekseer::Vector3D ePos(pos.x, pos.y, pos.z);
    Effekseer::Vector3D eScale(scale.x, scale.y, scale.z);

    // 度数法（deg）をラジアンに変換して回転行列を作成
    Effekseer::Matrix43 rotation;
    rotation.RotationZXY(
        DirectX::XMConvertToRadians(rotDeg.z),
        DirectX::XMConvertToRadians(rotDeg.x),
        DirectX::XMConvertToRadians(rotDeg.y)
    );

    // 拡縮（Scale）・回転（Rotation）・平行移動（Translation）を合成
    Effekseer::Matrix43 matrix;
    matrix.SetSRT(eScale, rotation, ePos);

    // 再生中エフェクトへ反映
    m_efkManager->SetMatrix(handle, matrix);
}

void EffectManager::Update(float deltaTime)
{
    if (m_efkManager == nullptr)
    {
        return;
    }

    // エフェクト全体のシミュレーションを進める
    Effekseer::Manager::UpdateParameter updateParameter;
    m_efkManager->Update(updateParameter);

    // 経過時間を加算
    m_elapsedTime += deltaTime;
}

void EffectManager::Draw(
    const DirectX::XMFLOAT3& camPos,
    const DirectX::XMFLOAT3& camLook,
    float fovy,
    float aspect,
    float nearZ,
    float farZ)
{
    if (m_efkManager == nullptr || m_efkRenderer == nullptr)
    {
        return;
    }

    Effekseer::Vector3D viewerPosition(camPos.x, camPos.y, camPos.z);
    Effekseer::Vector3D lookPosition(camLook.x, camLook.y, camLook.z);

    // 左手座標系の透視投影行列・ビュー行列を作成
    Effekseer::Matrix44 projectionMatrix;
    projectionMatrix.PerspectiveFovLH(fovy, aspect, nearZ, farZ);

    Effekseer::Matrix44 cameraMatrix;
    cameraMatrix.LookAtLH(viewerPosition, lookPosition, Effekseer::Vector3D(0.0f, 1.0f, 0.0f));

    // カメラ位置をレイヤーに通知（ビルボードや距離判定などに利用される）
    Effekseer::Manager::LayerParameter layerParameter;
    layerParameter.ViewerPosition = viewerPosition;
    m_efkManager->SetLayerParameter(0, layerParameter);

    // レンダラーへ時間・投影行列・カメラ行列をセット
    m_efkRenderer->SetTime(m_elapsedTime);
    m_efkRenderer->SetProjectionMatrix(projectionMatrix);
    m_efkRenderer->SetCameraMatrix(cameraMatrix);

    // 描画開始 → エフェクト描画 → 描画終了
    m_efkRenderer->BeginRendering();

    Effekseer::Manager::DrawParameter drawParameter;
    drawParameter.ZNear = 0.0f;
    drawParameter.ZFar = 1.0f;
    drawParameter.ViewProjectionMatrix = m_efkRenderer->GetCameraProjectionMatrix();
    m_efkManager->Draw(drawParameter);

    m_efkRenderer->EndRendering();
}