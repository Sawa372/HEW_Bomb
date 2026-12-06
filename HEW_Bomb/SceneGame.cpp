#include "SceneGame.h"

#include "Geometory.h"
#include "CameraDebug.h"
#include "GridCollision.h"
#include "GridPosition.h"
#include "BombType.h"
#include "Input.h"
#include "Explosion.h"

#include <ShaderList.h>
#include <Windows.h>


//==================================================
// コンストラクタ

SceneGame::SceneGame()
    : m_pCamera(nullptr)
    , m_isGameOver(false)
{
    //==================================================
    // カメラの生成

    m_pCamera = new CameraDebug;


    //==================================================
    // マップの初期化

    if (!m_map.Initialize())
    {
        MessageBoxA(
            nullptr,
            "マップの初期化に失敗しました",
            "Error",
            MB_OK
        );
    }


    //==================================================
    // マップ描画クラスの初期化

    if (!m_mapRenderer.Initialize())
    {
        MessageBoxA(
            nullptr,
            "MapRendererの初期化に失敗しました",
            "Error",
            MB_OK
        );
    }


    //==================================================
    // 爆弾の所持数設定（現在はテスト用）

    // 全種類の爆弾を5個ずつ所持
    // 将来的にはステージデータから設定する

    for (int i = 0; i < GetBombTypeCount(); i++)
    {
        BombType type = GetBombTypeByIndex(i);

        m_bombInventory.SetCount(type, 5);
    }

    // 最初の爆弾を選択
    m_bombInventory.SelectBomb(
        GetBombTypeByIndex(0)
    );


    //==================================================
    // プレイヤーの初期化

    m_player.Initialize(GridPosition(0, 0, 0));

    // カメラのセット
    m_player.SetCamera(m_pCamera);

    // マップ側にプレイヤーの位置を登録
    m_map.GetGridManager().SetPlayer(
        m_player.PlayerGetPosition()
    );


    //==================================================
    // 爆発範囲プレビューの初期化

    UpdateBombPreview();

    // エフェクトの初期化・読み込み
    if (!m_effectManager.Initialize())
    {
        MessageBoxA(nullptr, "EffectManagerの初期化に失敗しました", "Error", MB_OK);
    }
    m_effectManager.Load("Bomef.efkefc", u"Assets/Effect/Bomef.efkefc");

    //// =================================================
    //// エフェクシア関連
    //m_efkMng = Effekseer::Manager::Create(8000);

    //// Create a  graphics device
    //// 描画デバイスの作成
    //::Effekseer::Backend::GraphicsDeviceRef graphicsDevice;
    //graphicsDevice = ::EffekseerRendererDX11::CreateGraphicsDevice(GetDevice(), GetContext());

    //// Create a renderer of effects
    //// エフェクトのレンダラーの作成
    //m_efkRenderer = ::EffekseerRendererDX11::Renderer::Create(graphicsDevice, 8000);
    //if (m_efkRenderer == nullptr)
    //{
    //    return;
    //}

    //// Sprcify rendering modules
    //// 描画モジュールの設定
    //m_efkMng->SetSpriteRenderer(m_efkRenderer->CreateSpriteRenderer());
    //m_efkMng->SetRibbonRenderer(m_efkRenderer->CreateRibbonRenderer());
    //m_efkMng->SetRingRenderer(m_efkRenderer->CreateRingRenderer());
    //m_efkMng->SetTrackRenderer(m_efkRenderer->CreateTrackRenderer());
    //m_efkMng->SetModelRenderer(m_efkRenderer->CreateModelRenderer());

    //// Specify a texture, model, curve and material loader
    //// It can be extended by yourself. It is loaded from a file on now.
    //// テクスチャ、モデル、カーブ、マテリアルローダーの設定する。
    //// ユーザーが独自で拡張できる。現在はファイルから読み込んでいる。
    //m_efkMng->SetTextureLoader(m_efkRenderer->CreateTextureLoader());
    //m_efkMng->SetModelLoader(m_efkRenderer->CreateModelLoader());
    //m_efkMng->SetMaterialLoader(m_efkRenderer->CreateMaterialLoader());
    //m_efkMng->SetCurveLoader(Effekseer::MakeRefPtr<Effekseer::CurveLoader>());

    //// Setup the coordinate system. This must be matched with your application.
    //// 座標系を設定する。アプリケーションと一致させる必要がある。
    //m_efkMng->SetCoordinateSystem(Effekseer::CoordinateSystem::LH);

    //// Load an effect
    //// エフェクトの読込
    //m_effect = Effekseer::Effect::Create(m_efkMng,u"Assets/Effect/TriggerLaser.efkefc");
}


//==================================================
// デストラクタ

SceneGame::~SceneGame()
{
    delete m_pCamera;
    m_pCamera = nullptr;
}


//==================================================
// 更新処理
void SceneGame::Update()
{
    // エフェクトの再生
    if (IsKeyTrigger(VK_RETURN))
    {
       Effekseer::Handle m_laserHandle = m_effectManager.Play("Bomef.efkefc", 0.0f, 0.0f, 0.0f);

       DirectX::XMFLOAT3 pos = { 0.0, 0.0f, 4.0f }; // 動かしたい座標
       DirectX::XMFLOAT3 rot = { 0.0f, 0.0f, 0.0f }; // 回転角度（度）
       DirectX::XMFLOAT3 scale = { 0.2f, 0.2f, 0.2f }; // 大きさ

       m_effectManager.SetTransform(m_laserHandle, pos, rot, scale);
    }
    m_effectManager.Update();


    //if (IsKeyTrigger(VK_RETURN))
    //{
    //    // Play an effect
    //    // エフェクトの再生
    //    m_efkMng->Play(m_effect, 0, 0, 0);
    //}

    //==================================================
    // プレイヤーの更新

    GridCollision gridCollision(m_map.GetGridManager());

    int lifeBefore = m_player.GetLife();

    m_player.Update(
        m_map,
        m_bombInventory,
        gridCollision
    );

    int lifeAfter = m_player.GetLife();

    if (lifeAfter < lifeBefore)
    {
        if (lifeAfter <= 0)
        {
            MessageBoxA(
                nullptr,
                "GAME OVER",
                "Game Over",
                MB_OK
            );

            m_isGameOver = true;
        }
        else
        {
            std::string message = "残り残基：" + std::to_string(lifeAfter);

            MessageBoxA(
                nullptr,
                message.c_str(),
                "死亡",
                MB_OK
            );
        }
    }


    //==================================================
    // プレイヤーのワールド座標を取得

    DirectX::XMFLOAT3 playerWorldPos;

    if (m_map.GetGridManager().GridToWorld(
        m_player.PlayerGetPosition(),
        playerWorldPos))
    {
        CameraDebug* pCamera =
            static_cast<CameraDebug*>(m_pCamera);

        pCamera->SetTargetY(playerWorldPos.y);
    }


    //==================================================
    // カメラの更新

    m_pCamera->Update();


    //==================================================
    // 爆発範囲プレビューの更新

    UpdateBombPreview();
}


//==================================================
// 描画処理

void SceneGame::Draw()
{
    // 深度テストの有効化
    SetDepthTest(DEPTH_ENABLE);


    //==================================================
    // カメラの設定

    Geometory::SetView(
        m_pCamera->GetViewMatrix()
    );

    Geometory::SetProjection(
        m_pCamera->GetProjectionMatrix()
    );


    //==================================================
    // マップの描画

    m_mapRenderer.Draw(
        m_map,
        m_pCamera->GetViewMatrix(),
        m_pCamera->GetProjectionMatrix()
    );

    // エフェクトの描画
    m_effectManager.Draw(
        m_pCamera->GetPos(),
        m_pCamera->GetLook(),
        m_pCamera->m_fovy,
        m_pCamera->m_aspect,
        m_pCamera->m_near,
        m_pCamera->m_far
    );

    //// =================================================
    //// エフェクトの描画
    //// Specify a position of view
    //// 視点位置を確定
    //DirectX::XMFLOAT3 camPos = m_pCamera->GetPos();
    //DirectX::XMFLOAT3 camLook = m_pCamera->GetLook();
    //::Effekseer::Vector3D viewerPosition = ::Effekseer::Vector3D(camPos.x, camPos.y, camPos.z);
    //::Effekseer::Vector3D lookPosition = ::Effekseer::Vector3D(camLook.x, camLook.y, camLook.z);


    //// Specify a projection matrix
    //// 投影行列を設定
    //::Effekseer::Matrix44 projectionMatrix;
    //projectionMatrix.PerspectiveFovLH(m_pCamera->m_fovy, m_pCamera->m_aspect, m_pCamera->m_near, m_pCamera->m_far);

    //// Specify a camera matrix
    //// カメラ行列を設定
    //::Effekseer::Matrix44 cameraMatrix;
    //cameraMatrix.LookAtLH(viewerPosition, lookPosition, ::Effekseer::Vector3D(0.0f, 1.0f, 0.0f));

    //// Set layer parameters
    //// レイヤーパラメータの設定
    //Effekseer::Manager::LayerParameter layerParameter;
    //layerParameter.ViewerPosition = viewerPosition;
    //m_efkMng->SetLayerParameter(0, layerParameter);

    //// Update the manager
    //// マネージャーの更新
    //Effekseer::Manager::UpdateParameter updateParameter;
    //m_efkMng->Update(updateParameter);

    //// Update a time
    //// 時間を更新する
    //static int time = 0;
    //m_efkRenderer->SetTime(time / 60.0f);
    //time++;

    //// Specify a projection matrix
    //// 投影行列を設定
    //m_efkRenderer->SetProjectionMatrix(projectionMatrix);

    //// Specify a camera matrix
    //// カメラ行列を設定
    //m_efkRenderer->SetCameraMatrix(cameraMatrix);

    //// Begin to rendering effects
    //// エフェクトの描画開始処理を行う。
    //m_efkRenderer->BeginRendering();

    //// Render effects
    //// エフェクトの描画を行う。
    //Effekseer::Manager::DrawParameter drawParameter;
    //drawParameter.ZNear = 0.0f;
    //drawParameter.ZFar = 1.0f;
    //drawParameter.ViewProjectionMatrix = m_efkRenderer->GetCameraProjectionMatrix();
    //m_efkMng->Draw(drawParameter);

    //// Finish to rendering effects
    //// エフェクトの描画終了処理を行う。
    //m_efkRenderer->EndRendering();
}


//==================================================
// 爆発範囲プレビューの更新

void SceneGame::UpdateBombPreview()
{
    m_mapRenderer.SetExplosionPreview(
        m_bombInventory.GetSelectedType(),
        m_player.GetBombPlacementPosition(),/////////////////////////////これもPlayer.cppを書き換えたら動くはず！
        m_player.GetBombPlacementRotation()
    );
}