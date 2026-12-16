#include "SceneTitle.h"
#include "SceneGame.h"
#include "FadeManager.h"
#include "Sprite.h"
#include <Windows.h>
#include <ShaderList.h>
#include "Geometory.h"
#include "Defines.h"
#include <DirectXMath.h>
#include "GameAudio.h"

SceneTitle::SceneTitle()
	: m_prevEnterPressed(false)
	, m_enterCooldown(0.25f)
{
	m_titleTex = std::make_shared<Texture>();
	m_titleTex->Create("Assets/Texture/Title.png");

	// タイトルBGM再生（ループ）
	PlayGameBgm(BgmId::SceneTitle);
}

void SceneTitle::Update()
{
	// 前シーン破棄後にタイトルBGMが止まっている場合に備えて再生
	PlayGameBgm(BgmId::SceneTitle);
	// デルタタイム計算（SceneGameと同様）
	static bool s_hasPrevTime = false;
	static LARGE_INTEGER s_prevTime{};
	static LARGE_INTEGER s_perfFreq{};

	float deltaTime = 0.0f;
	if (!s_hasPrevTime)
	{
		QueryPerformanceFrequency(&s_perfFreq);
		QueryPerformanceCounter(&s_prevTime);
		s_hasPrevTime = true;
	}
	else
	{
		LARGE_INTEGER nowTime{};
		QueryPerformanceCounter(&nowTime);
		deltaTime = static_cast<float>(nowTime.QuadPart - s_prevTime.QuadPart) /
			static_cast<float>(s_perfFreq.QuadPart);
		s_prevTime = nowTime;

		if (deltaTime > 0.1f)
		{
			deltaTime = 0.1f;
		}
		else if (deltaTime < 0.0f)
		{
			deltaTime = 0.0f;
		}
	}

	if (m_enterCooldown > 0.0f)
	{
		m_enterCooldown -= deltaTime;
		if (m_enterCooldown < 0.0f)
		{
			m_enterCooldown = 0.0f;
		}
	}

	bool isEnterPressed = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;
	bool isEnterTriggered = (m_enterCooldown <= 0.0f) && isEnterPressed && !m_prevEnterPressed;
	m_prevEnterPressed = isEnterPressed;

	// Enterトリガーで円形フェード（中央へ閉じる）を開始
	if (!FadeManager::Get().Fade().IsActive() && isEnterTriggered)
	{
		// Enterキーの効果音
		PlayGameSe(SeId::TitleEnter);
		FadeManager::Get().StartTitleToGame(0.90f, 3.5f);
	}

	FadeManager::Get().Update(deltaTime);

	// 閉じきったら SceneGame へ遷移
	if (FadeManager::Get().ShouldSwitchToGame())
	{
		StopGameBgm(); // タイトルBGMを停止
		RequestNextScene(new SceneGame());
		return;
	}

}

void SceneTitle::Draw()
{
	const float width = static_cast<float>(SCREEN_WIDTH);
	const float height = static_cast<float>(SCREEN_HEIGHT);

	// 2D描画用に深度テストを無効化
	SetDepthTest(DEPTH_DISABLE);

	// 2D用のビュー・プロジェクション行列を設定（左上(0,0)～右下(width,height)）
	DirectX::XMFLOAT4X4 view2D, proj2D, world2D;
	DirectX::XMMATRIX mView2D = DirectX::XMMatrixLookAtLH(
		DirectX::XMVectorSet(0.0f, 0.0f, -5.0f, 0.0f),
		DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),
		DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f)
	);
	DirectX::XMMATRIX mProj2D = DirectX::XMMatrixOrthographicOffCenterLH(
		0.0f, width, height, 0.0f, 30.0f, 100.0f
	);
	mView2D = DirectX::XMMatrixTranspose(mView2D);
	mProj2D = DirectX::XMMatrixTranspose(mProj2D);
	DirectX::XMStoreFloat4x4(&view2D, mView2D);
	DirectX::XMStoreFloat4x4(&proj2D, mProj2D);

	// スプライト中心を画面中央 (width/2, height/2) に配置
	DirectX::XMMATRIX mWorld2D = DirectX::XMMatrixTranslation(width * 0.5f, height * 0.5f, 0.0f);
	mWorld2D = DirectX::XMMatrixTranspose(mWorld2D);
	DirectX::XMStoreFloat4x4(&world2D, mWorld2D);

	Sprite::SetView(view2D);
	Sprite::SetProjection(proj2D);
	Sprite::SetWorld(world2D);
	Sprite::SetOffset(DirectX::XMFLOAT2(0.0f, 0.0f));
	Sprite::SetSize(DirectX::XMFLOAT2(width, height));
	Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 1.0f));
	Sprite::SetUVScale(DirectX::XMFLOAT2(1.0f, -1.0f));
	Sprite::SetColor(DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));

	Sprite::SetTexture(m_titleTex.get());
	Sprite::SetPixelShader(nullptr);
	Sprite::Draw();

	// テクスチャ状態をリセット
	Sprite::SetTexture(nullptr);

	// SceneTitle::Draw() の最後（全UI描画後）にフェードを描画
	SetDepthTest(DEPTH_DISABLE);
	FadeManager::Get().Draw2D(width, height);
}