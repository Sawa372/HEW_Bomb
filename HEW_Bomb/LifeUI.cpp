#include "LifeUI.h"
#include "DirectXMath.h"
#include "Sprite.h"

LifeUI::LifeUI()
	: m_pLifeTex(nullptr)
{
	// 枠部分のテクスチャを読み込み
	m_pLifeTex = new Texture();
	if (FAILED(m_pLifeTex->Create("Assets/Texture/Life.png")))
	{
		MessageBox(NULL, "Texture load filed.\nLifeUI.cpp", "Error", MB_OK);
	}
}

LifeUI::~LifeUI()
{
	if (m_pLifeTex)
	{
		delete m_pLifeTex;
		m_pLifeTex = nullptr;
	}
}

void LifeUI::Update()
{

}

void LifeUI::Draw()
{
	// フレーム(0)とゲージ(1)の表示設定
	DirectX::XMFLOAT2 pos = { 160.0f,-200.0f };
	DirectX::XMFLOAT2 size = { 200.0f, 200.0f };
	Texture* pTexture = m_pLifeTex;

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

	// スプライトの変更結果を元に戻す
	//Sprite::SetOffset({ 0.0f, 0.0f });

}