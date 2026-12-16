#include "GameClear.h"
#include <DirectXMath.h>
#include "Sprite.h"
#include "Defines.h"

namespace
{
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

GameClear::GameClear()
	: m_pBackGroundTex(nullptr)
	, m_pClearTex(nullptr)
	, m_pNextTex(nullptr)
	, m_pRestartTex(nullptr)
	, m_pScore00Tex(nullptr)
	, m_pScore01Tex(nullptr)
	, m_pScore02Tex(nullptr)
	, m_pScore03Tex(nullptr)
	, m_life(0)
	, m_timer(0.0f)
	, m_isActive(false)
{
	m_pBackGroundTex = new Texture();
	if (FAILED(m_pBackGroundTex->Create("Assets/Direction/Clear/BackGround.png")))
	{
		MessageBox(NULL, "BackGround_2.png", "Error", MB_OK);
	}

	m_pClearTex = new Texture();
	if (FAILED(m_pClearTex->Create("Assets/Direction/Clear/StageClear.png")))
	{
		MessageBox(NULL, "StageClear.png", "Error", MB_OK);
	}

	m_pNextTex = new Texture();
	if (FAILED(m_pNextTex->Create("Assets/Direction/Clear/Next.png")))
	{
		MessageBox(NULL, "Next.png", "Error", MB_OK);
	}

	m_pRestartTex = new Texture();
	if (FAILED(m_pRestartTex->Create("Assets/Direction/Clear/ReStart.png")))
	{
		MessageBox(NULL, "ReStart.png", "Error", MB_OK);
	}

	m_pScore00Tex = new Texture();
	if (FAILED(m_pScore00Tex->Create("Assets/Direction/Clear/score00.png")))
	{
		MessageBox(NULL, "score00.png", "Error", MB_OK);
	}

	m_pScore01Tex = new Texture();
	if (FAILED(m_pScore01Tex->Create("Assets/Direction/Clear/score01.png")))
	{
		MessageBox(NULL, "score01.png", "Error", MB_OK);
	}

	m_pScore02Tex = new Texture();
	if (FAILED(m_pScore02Tex->Create("Assets/Direction/Clear/score02.png")))
	{
		MessageBox(NULL, "score02.png", "Error", MB_OK);
	}

	m_pScore03Tex = new Texture();
	if (FAILED(m_pScore03Tex->Create("Assets/Direction/Clear/score03.png")))
	{
		MessageBox(NULL, "score03.png", "Error", MB_OK);
	}
}

GameClear::~GameClear()
{
	delete m_pScore03Tex;
	m_pScore03Tex = nullptr;

	delete m_pScore02Tex;
	m_pScore02Tex = nullptr;

	delete m_pScore01Tex;
	m_pScore01Tex = nullptr;

	delete m_pScore00Tex;
	m_pScore00Tex = nullptr;

	delete m_pRestartTex;
	m_pRestartTex = nullptr;

	delete m_pNextTex;
	m_pNextTex = nullptr;

	delete m_pClearTex;
	m_pClearTex = nullptr;

	delete m_pBackGroundTex;
	m_pBackGroundTex = nullptr;
}

void GameClear::Update(float deltaTime)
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

void GameClear::Draw()
{
	if (!m_isActive) return;

	const DirectX::XMFLOAT2 fullPos = { SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f };
	const DirectX::XMFLOAT2 fullSize = { SCREEN_WIDTH, -SCREEN_HEIGHT };

	DrawSpriteAt(m_pBackGroundTex, fullPos, fullSize);

	DrawSpriteAt(m_pClearTex, fullPos, fullSize);

	Texture* pScoreTex = m_pScore00Tex;
	if (m_life >= 3)
	{
		pScoreTex = m_pScore03Tex;
	}
	else if (m_life == 2)
	{
		pScoreTex = m_pScore02Tex;
	}
	else if (m_life == 1)
	{
		pScoreTex = m_pScore01Tex;
	}
	DrawSpriteAt(pScoreTex, fullPos, fullSize);

	DrawSpriteAt(m_pRestartTex, fullPos, fullSize);
	DrawSpriteAt(m_pNextTex, fullPos, fullSize);
}

void GameClear::Start(int playerLife, float duration)
{
	if (playerLife < 0) playerLife = 0;
	if (playerLife > 3) playerLife = 3;
	if (duration < 0.0f) duration = 0.0f;

	m_life = playerLife;
	m_timer = duration;
	m_isActive = true;
}

bool GameClear::IsActive() const
{
	return m_isActive;
}