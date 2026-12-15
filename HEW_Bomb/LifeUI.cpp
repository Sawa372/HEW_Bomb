#include "LifeUI.h"
#include "DirectXMath.h"
#include "Sprite.h"
#include "Defines.h"

LifeUI::LifeUI()
	: m_pLife3Tex(nullptr)
	, m_pLife2Tex(nullptr)
	, m_pLife1Tex(nullptr)
	, m_pLife0Tex(nullptr)
	, m_pDecolationTex(nullptr)
	, m_life(3)
{
	// 枠部分のテクスチャを読み込み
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
	m_pDecolationTex = new Texture;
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
	if (life < 0)
	{
		life = 0;
	}
	else if (life > 3)
	{
		life = 3;
	}
	m_life = life;
}

void LifeUI::Draw()
{
	// 画面に合わせた位置とサイズを設定
	DirectX::XMFLOAT2 pos = { SCREEN_WIDTH * 0.5f, - SCREEN_HEIGHT * 0.5f };
	DirectX::XMFLOAT2 size = { SCREEN_WIDTH, SCREEN_HEIGHT};
	Texture* pTexture[] = { m_pLife3Tex, m_pLife2Tex, m_pLife1Tex, m_pLife0Tex};

	int texIndex = 3 - m_life;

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
	Sprite::SetTexture(pTexture[texIndex]);	// スプライトにテクスチャを設定
	Sprite::SetOffset({ 0.0f,0.0f });	// スプライトローカル座標の原点を移動
	Sprite::Draw();

	// スプライトの変更結果を元に戻す
	//Sprite::SetOffset({ 0.0f, 0.0f });

}

void LifeUI::DrawDeco()
{
	// 画面に合わせた位置とサイズを設定
	DirectX::XMFLOAT2 pos = { 126.0f,-50.0f };
	DirectX::XMFLOAT2 size = { 250.0f, 100.0f };
	Texture* pTexture = m_pDecolationTex;

	int texIndex = 3 - m_life;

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
	Sprite::SetTexture(pTexture);	// スプライトにテクスチャを設定
	Sprite::SetOffset({ 0.0f,0.0f });	// スプライトローカル座標の原点を移動
	Sprite::Draw();
}
