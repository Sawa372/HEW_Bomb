#include "SceneTitle.h"
#include "SceneGame.h"
#include "FadeManager.h"
#include <Windows.h>
#include <ShaderList.h>
#include "Geometory.h"
#include "Defines.h"

SceneTitle::SceneTitle()
	: m_prevEnterPressed(false)
{

}

void SceneTitle::Update()
{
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

	bool isEnterPressed = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;
	bool isEnterTriggered = isEnterPressed && !m_prevEnterPressed;
	m_prevEnterPressed = isEnterPressed;

	// Enterトリガーで円形フェード（中央へ閉じる）を開始
	if (!FadeManager::Get().Fade().IsActive() && isEnterTriggered)
	{
		FadeManager::Get().StartTitleToGame(0.90f, 3.5f);
	}

	FadeManager::Get().Update(deltaTime);

	// 閉じきったら SceneGame へ遷移
	if (FadeManager::Get().ShouldSwitchToGame())
	{
		RequestNextScene(new SceneGame());
		return;
	}

}

void SceneTitle::Draw()
{
	SetDepthTest(DEPTH_ENABLE);

	DirectX::XMFLOAT4X4 view;
	DirectX::XMFLOAT4X4 proj;

	DirectX::XMStoreFloat4x4(&view, DirectX::XMMatrixTranspose(
		DirectX::XMMatrixLookAtLH(
			DirectX::XMVectorSet(0.0f, 3.5f, -5.0f, 0.0f),
			DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),
			DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f)
		)));

	DirectX::XMStoreFloat4x4(&proj, DirectX::XMMatrixTranspose(
		DirectX::XMMatrixPerspectiveFovLH(
			DirectX::XMConvertToRadians(60.0f),
			static_cast<float>(SCREEN_WIDTH) / static_cast<float>(SCREEN_HEIGHT),
			0.1f,
			1000.0f
		)));

	Geometory::SetView(view);
	Geometory::SetProjection(proj);

	// SceneTitle::Draw() の最後（全UI描画後）
	SetDepthTest(DEPTH_DISABLE);
	FadeManager::Get().Draw2D(
		static_cast<float>(SCREEN_WIDTH),
		static_cast<float>(SCREEN_HEIGHT)
	);
}