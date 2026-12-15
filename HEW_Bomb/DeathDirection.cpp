#include "DeathDirection.h"
#include <DirectXMath.h>
#include "Sprite.h"
#include "Defines.h"

namespace
{
	constexpr float BLINK_INTERVAL = 0.15f; // 点滅切り替え間隔（秒）
}

DeathDirection::DeathDirection()
	: m_lifeTextures{ nullptr, nullptr, nullptr, nullptr }
	, m_blinkTimer(0.0f)
	, m_holdTimer(0.0f)
	, m_blinkToggleTimer(0.0f)
	, m_showBefore(true)
	, m_isActive(false)
	, m_lifeBefore(3)
	, m_lifeAfter(2)
{
	m_lifeTextures[0] = new Texture();
	if (FAILED(m_lifeTextures[0]->Create("Assets/Direction/residue2_00.png")))
	{
		MessageBox(NULL, "residue2_00.png", "Error", MB_OK);
	}

	m_lifeTextures[1] = new Texture();
	if (FAILED(m_lifeTextures[1]->Create("Assets/Direction/residue2_01.png")))
	{
		MessageBox(NULL, "residue2_01.png", "Error", MB_OK);
	}

	m_lifeTextures[2] = new Texture();
	if (FAILED(m_lifeTextures[2]->Create("Assets/Direction/residue2_02.png")))
	{
		MessageBox(NULL, "residue2_02.png", "Error", MB_OK);
	}

	m_lifeTextures[3] = new Texture();
	if (FAILED(m_lifeTextures[3]->Create("Assets/Direction/residue2_03.png")))
	{
		MessageBox(NULL, "residue2_03.png", "Error", MB_OK);
	}
}

DeathDirection::~DeathDirection()
{
	if (m_lifeTextures[0])
	{
		delete m_lifeTextures[0];
		m_lifeTextures[0] = nullptr;
	}
	if (m_lifeTextures[1])
	{
		delete m_lifeTextures[1];
		m_lifeTextures[1] = nullptr;
	}
	if (m_lifeTextures[2])
	{
		delete m_lifeTextures[2];
		m_lifeTextures[2] = nullptr;
	}
	if (m_lifeTextures[3])
	{
		delete m_lifeTextures[3];
		m_lifeTextures[3] = nullptr;
	}
}

void DeathDirection::Update(float deltaTime)
{
	if (!m_isActive) return;

	// 1. 点滅フェーズ
	if (m_blinkTimer > 0.0f)
	{
		m_blinkTimer -= deltaTime;
		m_blinkToggleTimer += deltaTime;

		if (m_blinkToggleTimer >= BLINK_INTERVAL)
		{
			m_blinkToggleTimer -= BLINK_INTERVAL;
			m_showBefore = !m_showBefore;
		}

		if (m_blinkTimer <= 0.0f)
		{
			m_blinkTimer = 0.0f;
			m_showBefore = false; // 点滅終了後は減った後の残基状態にする
		}
		return;
	}

	// 2. 減った状態で待機するフェーズ
	if (m_holdTimer > 0.0f)
	{
		m_holdTimer -= deltaTime;
		if (m_holdTimer <= 0.0f)
		{
			m_holdTimer = 0.0f;
			m_isActive = false; // 待機終了 → ゲーム画面へ戻る
		}
		return;
	}

	// 待機時間が0以下の場合はそのまま終了
	m_isActive = false;
}

void DeathDirection::Draw()
{
	if (!m_isActive) return;

	// 表示する残基番号を決める
	int drawIndex = m_lifeAfter;
	if (m_showBefore)
	{
		drawIndex = m_lifeBefore;
	}

	// 配列の範囲（0～3）からはみ出さないようにする
	if (drawIndex < 0) drawIndex = 0;
	if (drawIndex > 3) drawIndex = 3;

	Texture* pTexture = m_lifeTextures[drawIndex];
	if (!pTexture) return;

	DirectX::XMFLOAT2 pos = { SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f };
	DirectX::XMFLOAT2 size = { SCREEN_WIDTH, -SCREEN_HEIGHT };

	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(pos.x, pos.y, 0.0f);
	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, 1.0f, 1.0f);
	DirectX::XMMATRIX world = DirectX::XMMatrixTranspose(T * S);

	DirectX::XMFLOAT4X4 fWorld;
	DirectX::XMStoreFloat4x4(&fWorld, world);

	Sprite::SetWorld(fWorld);
	Sprite::SetSize(size);
	Sprite::SetTexture(pTexture);
	Sprite::SetOffset({ 0.0f, 0.0f });
	Sprite::Draw();
}

void DeathDirection::Start(int lifeBefore, int lifeAfter, float blinkDuration, float holdDuration)
{
	if (lifeBefore < 0) lifeBefore = 0;
	if (lifeBefore > 3) lifeBefore = 3;

	if (lifeAfter < 0) lifeAfter = 0;
	if (lifeAfter > 3) lifeAfter = 3;

	if (blinkDuration < 0.0f) blinkDuration = 0.0f;
	if (holdDuration < 0.0f) holdDuration = 0.0f;

	m_lifeBefore = lifeBefore;
	m_lifeAfter = lifeAfter;
	m_blinkTimer = blinkDuration;
	m_holdTimer = holdDuration;
	m_blinkToggleTimer = 0.0f;
	m_showBefore = true;
	m_isActive = true;
}

bool DeathDirection::IsActive() const
{
	return m_isActive;
}