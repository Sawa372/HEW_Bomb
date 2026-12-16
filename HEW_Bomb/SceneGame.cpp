#include "SceneGame.h"
#include "SceneTitle.h"
#include "FadeManager.h"
#include "Geometory.h"
#include "CameraDebug.h"
#include "GridCollision.h"
#include "GridPosition.h"
#include "BombType.h"
#include "HasBombUI.h"
#include "Sprite.h"
#include "Input.h"
#include "Explosion.h"
#include "GameAudio.h"


#include <ShaderList.h>
#include <string>
// #include <Windows.h>


//==================================================
// コンストラクタ

SceneGame::SceneGame()
    : m_pCamera(nullptr)
    , m_pillar(GridPosition(0, 0, 0))
    , m_pHasBombUI(nullptr)
    , m_pLifeUI(nullptr)
    , m_pMenuUI(nullptr)
    , m_isGameOver(false)
    , m_requestedTitle(false)
    , m_pBg(nullptr)
{

    //==================================================
    // カメラの生成

    m_pCamera = new CameraDebug;

    //==================================================
    // UIの生成

    m_pHasBombUI = new HasBombUI;
    m_pLifeUI = new LifeUI;
    m_pMenuUI = new MenuUI;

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
    FadeManager::Get().OnGameSceneEntered();

    m_pBg = new BackGround;

    // GameBGM再生(ループ）
    PlayGameBgm(BgmId::SceneGame);
}


//==================================================
// デストラクタ

SceneGame::~SceneGame()
{
    StopGameBgm();

    if (m_pBg)
    {
        delete m_pBg;
        m_pBg = nullptr;
    }

    delete m_pCamera;
    m_pCamera = nullptr;

    if (m_pMenuUI)
    {
        delete m_pMenuUI;
        m_pMenuUI = nullptr;
    }

    if (m_pLifeUI)
    {
        delete m_pLifeUI;
        m_pLifeUI = nullptr;
    }

    if (m_pHasBombUI)
    {
        delete m_pHasBombUI;
        m_pHasBombUI = nullptr;
    }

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

    // フェードタイマー更新
    FadeManager::Get().Update(deltaTime);

    //==================================================
    // 死亡ディレイ中の処理

    if (m_isDeathDelayActive)
    {
        m_deathDelayTimer += deltaTime;

        if (m_pLifeUI)
        {
            m_pLifeUI->Update(m_pendingLifeAfter);
        }

        if (m_deathDelayTimer >= m_deathDelayDuration)
        {
            m_isDeathDelayActive = false;
            m_deathDelayTimer = 0.0f;

            // 残機が0以下ならゲームオーバー
            if (m_pendingLifeAfter <= 0)
            {
                std::string message =
                    m_pendingDeathReason + "\nGAME OVER";

                MessageBoxA(
                    nullptr,
                    message.c_str(),
                    "Game Over",
                    MB_OK
                );

                m_isGameOver = true;

                if (!m_requestedTitle)
                {
                    m_requestedTitle = true;
                    RequestNextScene(new SceneTitle());
                }

                return;
            }
            else
            {
                // 残機が残っている場合
                std::string message =
                    m_pendingDeathReason + "\n残り残機：" + std::to_string(m_pendingLifeAfter);

                MessageBoxA(
                    nullptr,
                    message.c_str(),
                    "死亡",
                    MB_OK
                );
            }
        }
    }
    else
    {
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

        // 残基UIの更新
        if (m_pLifeUI)
        {
            m_pLifeUI->Update(m_player.GetLife());
        }

        int lifeAfter = m_player.GetLife();

        //==================================================
        // 死亡時のメッセージ表示

        if (lifeAfter < lifeBefore)
        {
            //==============================================
            // 死亡原因を確認

            // 床の落下経路にプレイヤーがいたか
            const bool diedByFallingFloor =
                m_player.CheckDeath(
                    m_map.GetCurrentFallingFloorPositions()
                );

            // 爆発または落下床による危険範囲にいたか
            const bool diedByExplosion =
                m_player.CheckDeath(
                    m_map.GetCurrentDangerousPositions()
                );

            //==============================================
            // 死亡理由を設定

            std::string deathReason;

            if (diedByFallingFloor)
            {
                deathReason = "落下してきた床に押しつぶされました！";
            }
            else if (diedByExplosion)
            {
                deathReason = "爆発に巻き込まれました！";
            }
            else
            {
                deathReason = "破壊対象をすべて破壊できませんでした！";
            }

            // 残機が0以下ならゲームオーバー
            if (lifeAfter <= 0)
            {
                // GameBGM を停止してから、最後の GameOver MessageBox 直前に SE を再生
                StopGameBgm();
                PlayGameSe(SeId::GameOver);
            }
            else
            {
                // 残基が減ったときの効果音
                PlayGameSe(SeId::PlayerLifeLost);
            }

            m_isDeathDelayActive = true;
            m_deathDelayTimer = 0.0f;
            m_pendingLifeAfter = lifeAfter;
            m_pendingDeathReason = deathReason;
        }
    }

    //==================================================
    // 破壊対象オブジェクトの残数チェック（全滅でクリア）

    if (!m_map.IsDetonating() && !m_requestedTitle)
    {
        if (m_map.GetRemainingTargetCount() <= 0)
        {
            // GameSceneのBGMを停止
            StopGameBgm();
            PlayGameSe(SeId::GameClear); // ゲームクリア効果音

            MessageBoxA(
                nullptr,
                "CLEAR",
                "Clear",
                MB_OK
            );

            m_requestedTitle = true;
            RequestNextScene(new SceneTitle());
            return;
        }
    }

    //==================================================
    // プレイヤーのワールド座標を取得

    DirectX::XMFLOAT3 playerWorldPos;
    CameraDebug* pCamera = static_cast<CameraDebug*>(m_pCamera);

    if (m_map.GetGridManager().GridToWorld(
        m_player.PlayerGetPosition(),
        playerWorldPos))
    {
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
    // 深度テスト無効化
    SetDepthTest(DEPTH_DISABLE);

    // 2D用のカメラ行列を計算
    DirectX::XMFLOAT4X4 view, proj;
    DirectX::XMMATRIX mView = DirectX::XMMatrixLookAtLH(
        DirectX::XMVectorSet(0.0f, 0.0f, -2.0f, 0.0f),
        DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),
        DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
    DirectX::XMMATRIX mProj = DirectX::XMMatrixOrthographicOffCenterLH(
        0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, 0.0f, 0.1f, 100.0f);
    // 転置
    mView = DirectX::XMMatrixTranspose(mView);
    mProj = DirectX::XMMatrixTranspose(mProj);
    // 読み取りデータに変換
    DirectX::XMStoreFloat4x4(&view, mView);
    DirectX::XMStoreFloat4x4(&proj, mProj);

    // スプライトにカメラ行列を設定
    Sprite::SetView(view);
    Sprite::SetProjection(proj);

    m_pBg->Draw();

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


    CameraDebug* pCamera = static_cast<CameraDebug*>(m_pCamera);
    if (pCamera != nullptr)
    {
        if (m_map.IsDetonating())
            pCamera->CameraShake(0.5f, 0.3f);
    }


    //// エフェクトの描画
    //m_effectManager.Draw(
    //    m_pCamera->GetPos(),
    //    m_pCamera->GetLook(),
    //    m_pCamera->m_fovy,
    //    m_pCamera->m_aspect,
    //    m_pCamera->m_near,
    //    m_pCamera->m_far
    //);

    // 深度バッファ無効化
    SetDepthTest(DEPTH_DISABLE);

    // 2D用のカメラ行列を計算
    mView = DirectX::XMMatrixLookAtLH
    (DirectX::XMVectorSet(0.0f, 0.0f, -5.0f, 0.0f),
        DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),
        DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
    mProj = DirectX::XMMatrixOrthographicOffCenterLH(0.0f, 1280.0f, 720.0f, 0.0f, 30, 100);
    // 転置
    mView = DirectX::XMMatrixTranspose(mView);
    mProj = DirectX::XMMatrixTranspose(mProj);
    // 読み取りデータに変換
    DirectX::XMStoreFloat4x4(&view, mView);
    DirectX::XMStoreFloat4x4(&proj, mProj);

    // スプライトにカメラ行列を設定
    Sprite::SetView(view);
    Sprite::SetProjection(proj);

    m_pHasBombUI->DrawStock();
    m_pHasBombUI->DrawStockBomb(m_player.GetSelectedBpmbIndex());
    m_pLifeUI->DrawDeco();
    m_pLifeUI->Draw();
    m_pMenuUI->Draw();

    // 円形フェード描画（2D UIの最前面）
    FadeManager::Get().Draw2D(1280.0f, 720.0f);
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