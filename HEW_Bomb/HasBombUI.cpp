#include "HasBombUI.h"
#include "DirectXMath.h"
#include "Sprite.h"

HasBombUI::HasBombUI()
	: m_pBombInventoryTex(nullptr)
	, m_pBombCross(nullptr)
	, m_pBombCylinder(nullptr)
	, m_pBombWideCube(nullptr)
	, m_pBombVShape(nullptr)
	, m_pBombCube(nullptr)
	, m_pBombCircle(nullptr)
	, m_pBombInvertedPyramid(nullptr)
{
	// インベントリ背景のテクスチャを読み込み
	m_pBombInventoryTex = new Texture();
	if (FAILED(m_pBombInventoryTex->Create("Assets/Texture/StockBom.png")))
	{
		MessageBox(NULL, "Texture load filed.\nHasBombUI.cpp", "Error", MB_OK);
	}

	m_pBombCross = new Texture();
	if (FAILED(m_pBombCross->Create("Assets/Texture/BomCross.png")))
	{
		MessageBox(NULL, "Texture load filed.\nHasBombUI.cpp", "Error", MB_OK);
	}

	m_pBombCylinder = new Texture();
	if (FAILED(m_pBombCylinder->Create("Assets/Texture/Bomcylinder.png")))
	{
		MessageBox(NULL, "Texture load filed.\nHasBombUI.cpp", "Error", MB_OK);
	}

	m_pBombWideCube = new Texture();
	if (FAILED(m_pBombWideCube->Create("Assets/Texture/BomWideCube.png")))
	{
		MessageBox(NULL, "Texture load filed.\nHasBombUI.cpp", "Error", MB_OK);
	}

	m_pBombVShape = new Texture();
	if (FAILED(m_pBombVShape->Create("Assets/Texture/BomVShape.png")))
	{
		MessageBox(NULL, "Texture load filed.\nHasBombUI.cpp", "Error", MB_OK);
	}

	m_pBombCube = new Texture();
	if (FAILED(m_pBombCube->Create("Assets/Texture/BomCube.png")))
	{
		MessageBox(NULL, "Texture load filed.\nHasBombUI.cpp", "Error", MB_OK);
	}

	m_pBombCircle = new Texture();
	if (FAILED(m_pBombCircle->Create("Assets/Texture/BomCircle.png")))
	{
		MessageBox(NULL, "Texture load filed.\nHasBombUI.cpp", "Error", MB_OK);
	}

	m_pBombInvertedPyramid = new Texture();
	if (FAILED(m_pBombInvertedPyramid->Create("Assets/Texture/BomInvertedPyramid.png")))
	{
		MessageBox(NULL, "Texture load filed.\nHasBombUI.cpp", "Error", MB_OK);
	}

}

HasBombUI::~HasBombUI()
{
	if (m_pBombInventoryTex)
	{
		delete m_pBombInventoryTex;
		m_pBombInventoryTex = nullptr;
	}
	if (m_pBombCross)
	{
		delete m_pBombCross;
		m_pBombCross = nullptr;
	}
	if (m_pBombCylinder)
	{
		delete m_pBombCylinder;
		m_pBombCylinder = nullptr;
	}
	if (m_pBombWideCube)
	{
		delete m_pBombWideCube;
		m_pBombWideCube = nullptr;
	}
	if (m_pBombVShape)
	{
		delete m_pBombVShape;
		m_pBombVShape = nullptr;
	}
	if (m_pBombCube)
	{
		delete m_pBombCube;
		m_pBombCube = nullptr;
	}
	if (m_pBombCircle)
	{
		delete m_pBombCircle;
		m_pBombCircle = nullptr;
	}
	if (m_pBombInvertedPyramid)
	{
		delete m_pBombInvertedPyramid;
		m_pBombInvertedPyramid = nullptr;
	}

}

void HasBombUI::Update()
{

}

void HasBombUI::DrawStock()
{
	// フレーム(0)とゲージ(1)の表示設定
	DirectX::XMFLOAT2 pos = { 250.0f, -610.0f };
	DirectX::XMFLOAT2 size = { 400.0f, 350.0f };
	Texture* pTexture = m_pBombInventoryTex;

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
	Sprite::SetOffset({0.0f,0.0f});	// スプライトローカル座標の原点を移動
	Sprite::Draw();
}

void HasBombUI::DrawStockBomb()
{
	DirectX::XMFLOAT2 pos = { 90.0f, -615.0f };
	DirectX::XMFLOAT2 size = { 75.0f, 75.0f };
	Texture* pBombTexture[] = { m_pBombCross, m_pBombCylinder, m_pBombWideCube, m_pBombVShape, m_pBombCube, m_pBombCircle, m_pBombInvertedPyramid};

	for (int i = 0; i < 7; ++i)
	{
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
		Sprite::SetTexture(pBombTexture[i]);	// スプライトにテクスチャを設定
		Sprite::SetOffset({ 0.0f,0.0f });	// スプライトローカル座標の原点を移動
		Sprite::Draw();

		pos.x += 80.0f;
	}
}
