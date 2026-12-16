#include "GameOverDirection.h"
#include <DirectXMath.h>
#include "Sprite.h"
#include "Defines.h"
#include "Input.h"

namespace
{
	void DrawFullScreenSprite(Texture* pTex)
	{
		if (!pTex) return;

		DirectX::XMFLOAT2 pos = { SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f };
		DirectX::XMFLOAT2 size = { SCREEN_WIDTH, -SCREEN_HEIGHT };

		DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(pos.x, pos.y, 0.0f);
		DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, 1.0f, 1.0f);
		DirectX::XMMATRIX world = DirectX::XMMatrixTranspose(T * S);

		DirectX::XMFLOAT4X4 fWorld;
		DirectX::XMStoreFloat4x4(&fWorld, world);

		Sprite::SetWorld(fWorld);
		Sprite::SetSize(size);
		Sprite::SetTexture(pTex);
		Sprite::SetOffset({ 0.0f, 0.0f });
		Sprite::Draw();
	}

	void DrawSpriteAt(Texture* pTex, DirectX::XMFLOAT2 pos, DirectX::XMFLOAT2 size)
	{
		if (!pTex) return;

		DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(pos.x, pos.y, 0.0f);
		DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, 1.0f, 1.0f);
		DirectX::XMMATRIX world = DirectX::XMMatrixTranspose(T * S);

		DirectX::XMFLOAT4X4 fWorld;
		DirectX::XMStoreFloat4x4(&fWorld, world);

		Sprite::SetWorld(fWorld);
		Sprite::SetSize(size);
		Sprite::SetTexture(pTex);
		Sprite::SetOffset({ 0.0f, 0.0f });
		Sprite::Draw();
	}
}

GameOverDirection::GameOverDirection()
	: m_pBackGroundTex(nullptr)
	, m_pGameOverTex(nullptr)
	, m_pRestartTex(nullptr)
	, m_timer(0.0f)
	, m_isActive(false)
{
	m_pBackGroundTex = new Texture();
	if (FAILED(m_pBackGroundTex->Create("Assets/Direction/GameOver/BackGround.png")))
	{
		MessageBox(NULL, "BackGround.png", "Error", MB_OK);
	}

	m_pGameOverTex = new Texture();
	if (FAILED(m_pGameOverTex->Create("Assets/Direction/GameOver/GameOver.png")))
	{
		MessageBox(NULL, "GameOver.png", "Error", MB_OK);
	}

	m_pRestartTex = new Texture();
	if (FAILED(m_pRestartTex->Create("Assets/Direction/GameOver/Restart.png")))
	{
		MessageBox(NULL, "Restart.png", "Error", MB_OK);
	}
}

GameOverDirection::~GameOverDirection()
{
	if (m_pRestartTex)
	{
		delete m_pRestartTex;
		m_pRestartTex = nullptr;
	}
	if (m_pGameOverTex)
	{
		delete m_pGameOverTex;
		m_pGameOverTex = nullptr;
	}
	if (m_pBackGroundTex)
	{
		delete m_pBackGroundTex;
		m_pBackGroundTex = nullptr;
	}
}

void GameOverDirection::Update(float deltaTime)
{
	if (!m_isActive) return;

	if (m_timer > 0.0f)
	{
		m_timer -= deltaTime;
		if (m_timer < 0.0f)
		{
			m_timer = 0.0f;
		}
	}
}

void GameOverDirection::Draw()
{
	if (!m_isActive) return;

	// 1. 背景（最背面）
	DrawFullScreenSprite(m_pBackGroundTex);

	// 2. GameOver ロゴ・枠（中央付近）
	DrawSpriteAt(
		m_pGameOverTex,
		{ SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f },
		{ SCREEN_WIDTH, -SCREEN_HEIGHT}
	);

	// 3. ReStart 表示（下部付近・最前面）
	DrawSpriteAt(
		m_pRestartTex,
		{ SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.6 },
		{ 700.0, -250.0f }
	);
}

void GameOverDirection::Start(float duration)
{
	if (duration < 0.0f) duration = 0.0f;
	m_timer = duration;	
	m_isActive = true;
}

bool GameOverDirection::IsActive() const
{
	return m_isActive;
}