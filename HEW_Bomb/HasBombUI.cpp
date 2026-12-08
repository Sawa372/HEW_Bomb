#include "HasBombUI.h"
#include "DirectXMath.h"
#include "Sprite.h"

HasBombUI::HasBombUI()
	: m_pBombInventoryTex(nullptr)
	, m_pHasBombTex(nullptr)
{
	// 枠部分のテクスチャを読み込み
	m_pBombInventoryTex = new Texture();
	if (FAILED(m_pBombInventoryTex->Create("Assets/Texture/StockBom.png")))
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
	if (m_pHasBombTex)
	{
		delete m_pHasBombTex;
		m_pHasBombTex = nullptr;
	}
}

void HasBombUI::Update()
{

}

void HasBombUI::Draw()
{
	// フレーム(0)とゲージ(1)の表示設定
	DirectX::XMFLOAT2 pos = { 160.0f, -610.0f };
	DirectX::XMFLOAT2 size = { 300.0f, 250.0f };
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

	// スプライトの変更結果を元に戻す
	//Sprite::SetOffset({ 0.0f, 0.0f });

}