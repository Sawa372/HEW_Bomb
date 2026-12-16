#include "SceneTitle.h"
#include "SceneGame.h"
#include "FadeManager.h"
#include "Sprite.h"
#include <Windows.h>
#include <ShaderList.h>
#include "Geometory.h"
#include "Defines.h"
#include <DirectXMath.h>
#include <cmath>
#include "GameAudio.h"

SceneTitle::SceneTitle()
	: m_prevEnterPressed(false)
	, m_blinkTimer(0.0f)
	, m_enterCooldown(0.25f)
{
	m_titleTex = std::make_shared<Texture>();
	m_titleTex->Create("Assets/Texture/Title.png");

	m_startButtonTex = std::make_shared<Texture>();
	m_startButtonTex->Create("Assets/Texture/StartButton.png");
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

	// フェード中は少し速く点滅させる
	const float blinkSpeed = FadeManager::Get().Fade().IsActive() ? 24.0f : 5.0f;
	m_blinkTimer += deltaTime * blinkSpeed;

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
	DirectX::XMFLOAT4X4 view2D, proj2D;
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

	Sprite::SetView(view2D);
	Sprite::SetProjection(proj2D);
	Sprite::SetPixelShader(nullptr);

	// 1. タイトル背景描画
	{
		DirectX::XMFLOAT4X4 worldBg;
		DirectX::XMMATRIX mWorldBg = DirectX::XMMatrixTranslation(width * 0.5f, height * 0.5f, 0.0f);
		mWorldBg = DirectX::XMMatrixTranspose(mWorldBg);
		DirectX::XMStoreFloat4x4(&worldBg, mWorldBg);

		Sprite::SetWorld(worldBg);
		Sprite::SetOffset(DirectX::XMFLOAT2(0.0f, 0.0f));
		Sprite::SetSize(DirectX::XMFLOAT2(width, height));
		Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 1.0f));
		Sprite::SetUVScale(DirectX::XMFLOAT2(1.0f, -1.0f));
		Sprite::SetColor(DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));
		Sprite::SetTexture(m_titleTex.get());
		Sprite::Draw();
	}

	// 2. スタートボタン点滅描画（画面下部中央付近に配置）
	if (m_startButtonTex)
	{
		// sin を -1..1 から 0..1 に変換し、完全に消えすぎないよう 0.25..1.0 の範囲にする
		const float wave = 0.5f + 0.5f * std::sin(m_blinkTimer);
		const float alpha = 0.25f + 0.75f * wave;

		const float btnW = 640.0f;
		const float btnH = 300.0f;
		const float btnX = width * 0.5f;
		const float btnY = height * 0.90f;

		DirectX::XMFLOAT4X4 worldBtn;
		DirectX::XMMATRIX mWorldBtn = DirectX::XMMatrixTranslation(btnX, btnY, 0.0f);
		mWorldBtn = DirectX::XMMatrixTranspose(mWorldBtn);
		DirectX::XMStoreFloat4x4(&worldBtn, mWorldBtn);

		Sprite::SetWorld(worldBtn);
		Sprite::SetOffset(DirectX::XMFLOAT2(0.0f, 0.0f));
		Sprite::SetSize(DirectX::XMFLOAT2(btnW, btnH));
		Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 1.0f));
		Sprite::SetUVScale(DirectX::XMFLOAT2(1.0f, -1.0f));
		Sprite::SetColor(DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, alpha));
		Sprite::SetTexture(m_startButtonTex.get());
		Sprite::Draw();
	}

	// テクスチャ状態をリセット
	Sprite::SetTexture(nullptr);

	// 3. フェードは最前面に描画
	SetDepthTest(DEPTH_DISABLE);
	FadeManager::Get().Draw2D(width, height);
}