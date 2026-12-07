#include "SceneGame.h"

#include "Geometory.h"
#include "CameraDebug.h"
#include "GridCollision.h"
#include "GridPosition.h"
#include "BombType.h"
#include "Input.h"
#include "Explosion.h"

#include <ShaderList.h>
// #include <Windows.h>


//==================================================
// コンストラクタ

SceneGame::SceneGame()
    : m_pCamera(nullptr)
    , m_pillar(GridPosition(0, 0, 0))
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

    // エフェクトの生成・初期化
    m_pEffect = new Effect;
    m_pEffect->Initialize();
    m_map.SetEffect(m_pEffect);

    /*if (!m_effectManager.Initialize())
    {
        MessageBoxA(nullptr, "EffectManagerの初期化に失敗しました", "Error", MB_OK);
    }
    m_effectManager.Load("Bomef.efkefc", u"Assets/Effect/Bomef.efkefc");*/
}


//==================================================
// デストラクタ

SceneGame::~SceneGame()
{
    delete m_pCamera;
    m_pCamera = nullptr;

    delete m_pEffect;
    m_pEffect = nullptr;
}


//==================================================
// 更新処理
void SceneGame::Update()
{
    //// エフェクトの再生
    //if (IsKeyPress(VK_RETURN))
    //{
    //    Effekseer::Handle m_BombHandle = m_pEffect->Play("Bomef.efkefc", 0.0f, 0.0f, 0.0f);
    //    DirectX::XMFLOAT3 pos = { 0.0, 0.0f, 4.0f }; // 動かしたい座標
    //    DirectX::XMFLOAT3 rot = { 0.0f, 0.0f, 0.0f }; // 回転角度（度）
    //    DirectX::XMFLOAT3 scale = { 0.5f, 0.5f, 0.5f }; // 大きさ
    //    m_pEffect->SetTransform(m_BombHandle, pos, rot, scale);
    //}
    m_pEffect->Update();

    //if (IsKeyTrigger(VK_RETURN))
    //{
    //   Effekseer::Handle m_laserHandle = m_effectManager.Play("Bomef.efkefc", 0.0f, 0.0f, 0.0f);

    //   DirectX::XMFLOAT3 pos = { 0.0, 0.0f, 4.0f }; // 動かしたい座標
    //   DirectX::XMFLOAT3 rot = { 0.0f, 0.0f, 0.0f }; // 回転角度（度）
    //   DirectX::XMFLOAT3 scale = { 0.2f, 0.2f, 0.2f }; // 大きさ

    //   m_effectManager.SetTransform(m_laserHandle, pos, rot, scale);
    //}
    //m_effectManager.Update();

    //==================================================
    // デルタタイム（経過秒数）の計算

    float deltaTime = 0.0f;

    if (!m_hasPrevTime)
    {
        // 初回フレームは基準時刻を記録し、deltaTime は 0.0f とする
        QueryPerformanceFrequency(&m_perfFreq);
        QueryPerformanceCounter(&m_prevTime);
        m_hasPrevTime = true;
    }
    else
    {
        // 現在時刻を取得して経過秒数を算出
        LARGE_INTEGER nowTime{};
        QueryPerformanceCounter(&nowTime);

        deltaTime = static_cast<float>(nowTime.QuadPart - m_prevTime.QuadPart) /
            static_cast<float>(m_perfFreq.QuadPart);

        m_prevTime = nowTime;

        // ブレークポイント停止やウィンドウ移動時の大きな飛びを防止
        if (deltaTime > 0.1f)
        {
            deltaTime = 0.1f;
        }
        else if (deltaTime < 0.0f)
        {
            deltaTime = 0.0f;
        }
    }


    //==================================================
    // マップ（連鎖爆発のディレイタイマー）の更新
    // プレイヤーの死亡判定より先に呼ぶ

    m_map.Update(deltaTime);

    //==================================================
    // デルタタイム（経過秒数）の計算

    float deltaTime = 0.0f;

    if (!m_hasPrevTime)
    {
        // 初回フレームは基準時刻を記録し、deltaTime は 0.0f とする
        QueryPerformanceFrequency(&m_perfFreq);
        QueryPerformanceCounter(&m_prevTime);
        m_hasPrevTime = true;
    }
    else
    {
        // 現在時刻を取得して経過秒数を算出
        LARGE_INTEGER nowTime{};
        QueryPerformanceCounter(&nowTime);

        deltaTime = static_cast<float>(nowTime.QuadPart - m_prevTime.QuadPart) /
            static_cast<float>(m_perfFreq.QuadPart);

        m_prevTime = nowTime;

        // ブレークポイント停止やウィンドウ移動時の大きな飛びを防止
        if (deltaTime > 0.1f)
        {
            deltaTime = 0.1f;
        }
        else if (deltaTime < 0.0f)
        {
            deltaTime = 0.0f;
        }
    }


    //==================================================
    // マップ（連鎖爆発のディレイタイマー）の更新
    // プレイヤーの死亡判定より先に呼ぶ

    m_map.Update(deltaTime);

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
        m_pCamera->GetProjectionMatrix(),
        m_player.GetModelRotation()
    );

    // エフェクト描画
    m_pEffect->Draw(
        m_pCamera->GetPos(), 
        m_pCamera->GetLook(), 
        m_pCamera->m_fovy, 
        m_pCamera->m_aspect, 
        m_pCamera->m_near, 
        m_pCamera->m_far);

    //// エフェクトの描画
    //m_effectManager.Draw(
    //    m_pCamera->GetPos(),
    //    m_pCamera->GetLook(),
    //    m_pCamera->m_fovy,
    //    m_pCamera->m_aspect,
    //    m_pCamera->m_near,
    //    m_pCamera->m_far
    //);
}

Effect* SceneGame::GetEffect()
{
    return m_pEffect;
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