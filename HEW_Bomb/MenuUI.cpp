#include "MenuUI.h"
#include <DirectXMath.h>
#include "Sprite.h"
#include "Defines.h"

MenuUI::MenuUI()
	: m_pMenutex(nullptr)
	, m_pFrametex(nullptr)
	, m_pStorytex(nullptr)
	, m_pHowToTex(nullptr)
{
	m_pMenutex = new Texture();
	if (FAILED(m_pMenutex->Create("Assets/Texture/menu.png")))
	{
		MessageBox(NULL, "HP3.png", "Error", MB_OK);
	}
	m_pFrametex = new Texture();
	if (FAILED(m_pFrametex->Create("Assets/Texture/Frame.png")))
	{
		MessageBox(NULL, "HP3.png", "Error", MB_OK);
	}
	m_pStorytex = new Texture();
	if (FAILED(m_pStorytex->Create("Assets/Texture/Story.png")))
	{
		MessageBox(NULL, "HP3.png", "Error", MB_OK);
	}
	m_pHowToTex = new Texture();
	if (FAILED(m_pHowToTex->Create("Assets/Texture/Instructions.png")))
	{
		MessageBox(NULL, "HP3.png", "Error", MB_OK);
	}
}

MenuUI::~MenuUI()
{
	if (m_pHowToTex)
	{
		delete m_pHowToTex;
		m_pHowToTex = nullptr;
	}
	if (m_pStorytex)
	{
		delete m_pStorytex;
		m_pStorytex = nullptr;
	}
	if (m_pFrametex)
	{
		delete m_pFrametex;
		m_pFrametex = nullptr;
	}
	if (m_pMenutex)
	{
		delete m_pMenutex;
		m_pMenutex = nullptr;
	}
}

void MenuUI::Update()
{

}

void MenuUI::Draw()
{
	for (int i = 0; i < 4; ++i)
	{
		// 画面に合わせた位置とサイズを設定
		DirectX::XMFLOAT2 pos = { SCREEN_WIDTH * 0.5f, -SCREEN_HEIGHT * 0.5f };
		DirectX::XMFLOAT2 size = { SCREEN_WIDTH, SCREEN_HEIGHT };
		Texture* pTexture[] = { m_pMenutex, m_pFrametex, m_pStorytex, m_pHowToTex };

		// スプライトのワールド行列を計算
		DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(pos.x, pos.y, 0.0f);
		DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);

		DirectX::XMMATRIX world = T * S;

		// 変換行列をGPUに渡すための前処理
		world = DirectX::XMMatrixTranspose(world);
		DirectX::XMFLOAT4X4 fWorld;
		DirectX::XMStoreFloat4x4(&fWorld, world);

		// スプライトの表示
		Sprite::SetWorld(fWorld);		// スプライトにワールド行列を設定
		Sprite::SetSize(size);	// スプライトのサイズを設定
		Sprite::SetTexture(pTexture[i]);	// スプライトにテクスチャを設定
		Sprite::SetOffset({ 0.0f,0.0f });	// スプライトローカル座標の原点を移動
		Sprite::Draw();
	}
}

