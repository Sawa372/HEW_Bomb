#include "DeathDirection.h"
#include <DirectXMath.h>
#include "Sprite.h"
#include "Defines.h"

DeathDirection::DeathDirection()
	:m_pDeathDirectionTex(nullptr)
	,m_timer(0.0f)
	,m_isActive(false)
{
	m_pDeathDirectionTex = new Texture();
	if (FAILED(m_pDeathDirectionTex->Create("Assets/Direction/zankiheru.png")))
	{
		MessageBox(NULL, "m_pDeathDirectionTex", "Error", MB_OK);
	}
}

DeathDirection::~DeathDirection()
{
	if (m_pDeathDirectionTex)
	{
		delete m_pDeathDirectionTex;
		m_pDeathDirectionTex = nullptr;
	}
}

void DeathDirection::Update(float deltaTime)
{
	if (!m_isActive) return;

	m_timer -= deltaTime;
	if (m_timer <= 0.0f)
	{
		m_timer = 0.0f;
		m_isActive = false;
	}
}
void DeathDirection::Draw()
{
	if (!m_isActive || m_timer <= 0.0f || !m_pDeathDirectionTex) return;
	
	// 画面に合わせた位置とサイズを設定
	DirectX::XMFLOAT2 pos = { SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f };
	DirectX::XMFLOAT2 size = { SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f };
	Texture* pTexture = m_pDeathDirectionTex;

	// スプライトのワールド行列を計算
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(pos.x, pos.y, 0.0f);
	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, 1.0f, 1.0f);

	DirectX::XMMATRIX world = T * S;

	// 変換行列をGPUに渡すための前処理
	world = DirectX::XMMatrixTranspose(world);
	DirectX::XMFLOAT4X4 fWorld;
	DirectX::XMStoreFloat4x4(&fWorld, world);

	// スプライトの表示
	Sprite::SetWorld(fWorld);		// スプライトにワールド行列を設定
	Sprite::SetSize(size);	// スプライトのサイズを設定
	Sprite::SetTexture(pTexture);	// スプライトにテクスチャを設定
	Sprite::SetOffset({ 0.0f,0.0f });	// スプライトローカル座標の原点を移動
	Sprite::Draw();
	
}

void DeathDirection::Start(float duration)
{
	m_timer = duration;
	m_isActive = true;
}

bool DeathDirection::IsActive() const
{
	return m_isActive;
}
