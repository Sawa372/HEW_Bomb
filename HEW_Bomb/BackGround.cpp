#include "BackGround.h"
#include <DirectXMath.h>
#include "Defines.h"
#include "Sprite.h"

BackGround::BackGround()
	:m_pBgtex(nullptr)
{
	m_pBgtex = new Texture;
	if (FAILED(m_pBgtex->Create("Assets/BG/Background01.PNG")))
	{
		MessageBox(NULL, "Background01.PNG", "Error", MB_OK);
	}
		
}

BackGround::~BackGround()
{
	if (m_pBgtex)
	{
		delete m_pBgtex;
		m_pBgtex = nullptr;
	}
}

void BackGround::Update()
{

}
void BackGround::Draw()
{
	DirectX::XMFLOAT2 pos = { SCREEN_WIDTH * 0.5f , SCREEN_HEIGHT * 0.5f };
	DirectX::XMFLOAT2 size = { SCREEN_WIDTH, SCREEN_HEIGHT};
	Texture* pTexture = m_pBgtex;

	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(pos.x, pos.y, 0.0f);
	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 0.0f);

	DirectX::XMFLOAT4X4 fWorld;
	DirectX::XMStoreFloat4x4(&fWorld, DirectX::XMMatrixTranspose(S * T));
	Sprite::SetWorld(fWorld);
	Sprite::SetSize(size);	// スプライトのサイズを設定
	Sprite::SetTexture(pTexture);	// スプライトにテクスチャを設定
	Sprite::Draw();
}
