#include "LifeUI.h"
#include "DirectXMath.h"
#include "Sprite.h"
#include "Defines.h"

namespace
{
	// 演出前（通常時：1280x720 画面全体基準）
	constexpr float NORMAL_POS_X = 640.0f;
	constexpr float NORMAL_POS_Y = -360.0f;
	constexpr float NORMAL_WIDTH = 1280.0f;
	constexpr float NORMAL_HEIGHT = 720.0f;

	// 演出中（右下へずらす量と、少し大きくする倍率）
	constexpr float ANIM_SHIFT_X = 970.0f;   // 右へずらす量（逆ならマイナスにする）
	constexpr float ANIM_SHIFT_Y = -500.0f;   // 画面上で下へずらす量（逆ならプラスにする）
	constexpr float ANIM_SCALE = 2.0f;      // 少し大きくする倍率（1.15f～1.35f程度で調整）

	// 各フェーズの時間（秒）
	constexpr float MOVE_DURATION = 0.30f;
	constexpr float BLINK_DURATION = 1.00f;
	constexpr float BLINK_INTERVAL = 0.14f;
	constexpr float HOLD_DURATION = 0.60f;
	constexpr float RETURN_DURATION = 0.30f;
}

LifeUI::LifeUI()
	: m_pLife3Tex(nullptr)
	, m_pLife2Tex(nullptr)
	, m_pLife1Tex(nullptr)
	, m_pLife0Tex(nullptr)
	, m_pDecolationTex(nullptr)
	, m_life(3)
	, m_animState(AnimState::None)
	, m_stateTimer(0.0f)
	, m_stateDuration(1.0f)
	, m_animLifeBefore(3)
	, m_animLifeAfter(2)
	, m_displayLife(3)
	, m_blinkTimer(0.0f)
	, m_showBefore(true)
	, m_animOffset{ 0.0f, 0.0f }
	, m_animScale(1.0f)
{
	m_pLife3Tex = new Texture();
	if (FAILED(m_pLife3Tex->Create("Assets/Texture/HP3.png")))
	{
		MessageBox(NULL, "HP3.png", "Error", MB_OK);
	}

	m_pLife2Tex = new Texture();
	if (FAILED(m_pLife2Tex->Create("Assets/Texture/HP2.png")))
	{
		MessageBox(NULL, "HP2.png", "Error", MB_OK);
	}

	m_pLife1Tex = new Texture();
	if (FAILED(m_pLife1Tex->Create("Assets/Texture/HP1.png")))
	{
		MessageBox(NULL, "HP1.png", "Error", MB_OK);
	}

	m_pLife0Tex = new Texture();
	if (FAILED(m_pLife0Tex->Create("Assets/Texture/HP0.png")))
	{
		MessageBox(NULL, "HP0.png", "Error", MB_OK);
	}

	m_pDecolationTex = new Texture();
	if (FAILED(m_pDecolationTex->Create("Assets/Texture/decoration.png")))
	{
		MessageBox(NULL, "decoration.png", "Error", MB_OK);
	}
}

LifeUI::~LifeUI()
{
	if (m_pLife3Tex)
	{
		delete m_pLife3Tex;
		m_pLife3Tex = nullptr;
	}
	if (m_pLife2Tex)
	{
		delete m_pLife2Tex;
		m_pLife2Tex = nullptr;
	}
	if (m_pLife1Tex)
	{
		delete m_pLife1Tex;
		m_pLife1Tex = nullptr;
	}
	if (m_pLife0Tex)
	{
		delete m_pLife0Tex;
		m_pLife0Tex = nullptr;
	}
	if (m_pDecolationTex)
	{
		delete m_pDecolationTex;
		m_pDecolationTex = nullptr;
	}
}

void LifeUI::Update()
{
}

void LifeUI::Update(int life)
{
	if (life < 0) life = 0;
	if (life > 3) life = 3;
	m_life = life;

	if (m_animState == AnimState::None)
	{
		m_displayLife = m_life;
	}
}

void LifeUI::Update(float deltaTime, int life)
{
	if (life < 0) life = 0;
	if (life > 3) life = 3;

	// 残基が減ったら演出を開始（残基が0になってゲームオーバーになる場合は除外したいなら life > 0 を足す）
	if (life < m_life)
	{
		m_animLifeBefore = m_life;
		m_animLifeAfter = life;
		m_life = life;

		m_animState = AnimState::MoveToCenter;
		m_stateTimer = 0.0f;
		m_stateDuration = MOVE_DURATION;
		m_blinkTimer = 0.0f;
		m_showBefore = true;
		m_displayLife = m_animLifeBefore;
	}
	else
	{
		m_life = life;
	}

	if (m_animState != AnimState::None)
	{
		UpdateAnimation(deltaTime);
	}
	else
	{
		m_displayLife = m_life;
		m_animOffset = { 0.0f, 0.0f };
		m_animScale = 1.0f;
	}
}

void LifeUI::UpdateAnimation(float deltaTime)
{
	m_stateTimer += deltaTime;
	float t = Clamp01(m_stateTimer / m_stateDuration);

	if (m_animState == AnimState::MoveToCenter)
	{
		m_animOffset.x = Lerp(0.0f, ANIM_SHIFT_X, t);
		m_animOffset.y = Lerp(0.0f, ANIM_SHIFT_Y, t);
		m_animScale = Lerp(1.0f, ANIM_SCALE, t);
		m_displayLife = m_animLifeBefore;

		if (m_stateTimer >= m_stateDuration)
		{
			m_animOffset = { ANIM_SHIFT_X, ANIM_SHIFT_Y };
			m_animScale = ANIM_SCALE;
			m_animState = AnimState::Blink;
			m_stateTimer = 0.0f;
			m_stateDuration = BLINK_DURATION;
			m_blinkTimer = 0.0f;
			m_showBefore = true;
		}
	}
	else if (m_animState == AnimState::Blink)
	{
		m_animOffset = { ANIM_SHIFT_X, ANIM_SHIFT_Y };
		m_animScale = ANIM_SCALE;

		m_blinkTimer += deltaTime;
		if (m_blinkTimer >= BLINK_INTERVAL)
		{
			m_blinkTimer -= BLINK_INTERVAL;
			m_showBefore = !m_showBefore;
		}

		if (m_showBefore)
		{
			m_displayLife = m_animLifeBefore;
		}
		else
		{
			m_displayLife = m_animLifeAfter;
		}

		if (m_stateTimer >= m_stateDuration)
		{
			m_displayLife = m_animLifeAfter;
			m_animState = AnimState::Hold;
			m_stateTimer = 0.0f;
			m_stateDuration = HOLD_DURATION;
		}
	}
	else if (m_animState == AnimState::Hold)
	{
		m_animOffset = { ANIM_SHIFT_X, ANIM_SHIFT_Y };
		m_animScale = ANIM_SCALE;
		m_displayLife = m_animLifeAfter;

		if (m_stateTimer >= m_stateDuration)
		{
			m_animState = AnimState::ReturnToTopLeft;
			m_stateTimer = 0.0f;
			m_stateDuration = RETURN_DURATION;
		}
	}
	else if (m_animState == AnimState::ReturnToTopLeft)
	{
		m_animOffset.x = Lerp(ANIM_SHIFT_X, 0.0f, t);
		m_animOffset.y = Lerp(ANIM_SHIFT_Y, 0.0f, t);
		m_animScale = Lerp(ANIM_SCALE, 1.0f, t);
		m_displayLife = m_animLifeAfter;

		if (m_stateTimer >= m_stateDuration)
		{
			m_animOffset = { 0.0f, 0.0f };
			m_animScale = 1.0f;
			m_displayLife = m_life;
			m_animState = AnimState::None;
			m_stateTimer = 0.0f;
		}
	}
}

void LifeUI::Draw()
{
	DirectX::XMFLOAT2 pos = {
		NORMAL_POS_X + m_animOffset.x,
		NORMAL_POS_Y + m_animOffset.y
	};
	DirectX::XMFLOAT2 size = {
		NORMAL_WIDTH * m_animScale,
		NORMAL_HEIGHT * m_animScale
	};

	Texture* pTexture[] = { m_pLife3Tex, m_pLife2Tex, m_pLife1Tex, m_pLife0Tex };

	int texIndex = 3 - m_displayLife;
	if (texIndex < 0) texIndex = 0;
	if (texIndex > 3) texIndex = 3;

	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(pos.x, pos.y, 0.0f);
	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);
	DirectX::XMMATRIX world = T * S;

	world = DirectX::XMMatrixTranspose(world);
	DirectX::XMFLOAT4X4 fWorld;
	DirectX::XMStoreFloat4x4(&fWorld, world);

	Sprite::SetWorld(fWorld);
	Sprite::SetSize(size);
	Sprite::SetTexture(pTexture[texIndex]);
	Sprite::SetOffset({ 0.0f, 0.0f });
	Sprite::Draw();
}

void LifeUI::DrawDeco()
{
	DirectX::XMFLOAT2 pos = {
		300,
		-100
	};
	DirectX::XMFLOAT2 size = {
		300,
		100
	};

	Texture* pTexture = m_pDecolationTex;

	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(pos.x, pos.y, 0.0f);
	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);
	DirectX::XMMATRIX world = T * S;

	world = DirectX::XMMatrixTranspose(world);
	DirectX::XMFLOAT4X4 fWorld;
	DirectX::XMStoreFloat4x4(&fWorld, world);

	Sprite::SetWorld(fWorld);
	Sprite::SetSize(size);
	Sprite::SetTexture(pTexture);
	Sprite::SetOffset({ 0.0f, 0.0f });
	Sprite::Draw();
}

bool LifeUI::IsAnimating() const
{
	return m_animState != AnimState::None;
}

float LifeUI::Clamp01(float t) const
{
	if (t < 0.0f) return 0.0f;
	if (t > 1.0f) return 1.0f;
	return t;
}

float LifeUI::Lerp(float a, float b, float t) const
{
	return a + (b - a) * t;
}