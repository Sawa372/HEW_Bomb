#include "HasBombUI.h"
#include "DirectXMath.h"
#include "Sprite.h"
#include "Defines.h"

namespace
{
	constexpr int kBombTypeCount = 7;
	constexpr BombType kBombTypes[kBombTypeCount] = {
		BombType::Cross,
		BombType::Cylinder,
		BombType::WideCube,
		BombType::VShape,
		BombType::Cube,
		BombType::Circle,
		BombType::InvertedPyramid,
	};
}

HasBombUI::HasBombUI()
	: m_pBombInventoryTex(nullptr)
	, m_pBombCross(nullptr)
	, m_pBombCylinder(nullptr)
	, m_pBombWideCube(nullptr)
	, m_pBombVShape(nullptr)
	, m_pBombCube(nullptr)
	, m_pBombCircle(nullptr)
	, m_pBombInvertedPyramid(nullptr)
	, m_pOptionFrame(nullptr)
	, m_pCountBomb(nullptr)
{
	// インベントリ背景のテクスチャを読み込み
	m_pBombInventoryTex = new Texture();
	if (FAILED(m_pBombInventoryTex->Create("Assets/Texture/Bomframe.png")))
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
	m_pOptionFrame = new Texture();
	if (FAILED(m_pOptionFrame->Create("Assets/Texture/Optionframe.png")))
	{
		MessageBox(NULL, "Optionframe.png", "Error", MB_OK);
	}
	m_pCountBomb = new Texture();
	if (FAILED(m_pCountBomb->Create("Assets/Texture/residue.png")))
	{
		MessageBox(NULL, "Optionframe.png", "Error", MB_OK);
	}

}

HasBombUI::~HasBombUI()
{
	if (m_pCountBomb)
	{
		delete m_pCountBomb;
		m_pCountBomb = nullptr;
	}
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
	if (m_pOptionFrame)
	{
		delete m_pOptionFrame;
		m_pOptionFrame = nullptr;
	}

}

void HasBombUI::Update()
{

}

void HasBombUI::DrawFrame()
{
	DirectX::XMFLOAT2 pos = { SCREEN_WIDTH * 0.5f, -SCREEN_HEIGHT * 0.5f };
	DirectX::XMFLOAT2 size = { SCREEN_WIDTH, SCREEN_HEIGHT };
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

void HasBombUI::DrawStockBomb(int selectedIndex)
{
	const float posX = 80.0f;
	const float posY = -660.0f;
	const float stepX = 99.0f;

	const DirectX::XMFLOAT2 normalSize = { 75.0f, 75.0f };
	const DirectX::XMFLOAT2 selectedSize = { 95.0f, 95.0f };

	DirectX::XMFLOAT2 pos = { posX, posY };
	DirectX::XMFLOAT2 size = { 80.0f, 80.0f };
	Texture* pBombTexture[] = { m_pBombCross, m_pBombCylinder, m_pBombWideCube, m_pBombVShape, m_pBombCube, m_pBombCircle, m_pBombInvertedPyramid};

	const int bombCount = 7;

	for (int i = 0; i < bombCount; ++i)
	{
		// スプライトのワールド行列を計算
		DirectX::XMFLOAT2 currentPos = { posX + stepX * i, posY };
		DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(currentPos.x, currentPos.y, 0.0f);
		DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);

		DirectX::XMMATRIX world = T * S;

		// 変換行列をGPUに渡すための前処理
		world = DirectX::XMMatrixTranspose(world);
		DirectX::XMFLOAT4X4 fWorld;
		DirectX::XMStoreFloat4x4(&fWorld, world);

		DirectX::XMFLOAT2 tempSize;
		if (i == selectedIndex)
		{
			tempSize = selectedSize;
		}
		else
		{
			tempSize = normalSize;
		}
		const DirectX::XMFLOAT2 currentSize = tempSize;

		// スプライトの表示
		Sprite::SetWorld(fWorld);		// スプライトにワールド行列を設定
		Sprite::SetSize(currentSize);	// スプライトのサイズを設定
		Sprite::SetTexture(pBombTexture[i]);	// スプライトにテクスチャを設定
		Sprite::SetOffset({ 0.0f,0.0f });	// スプライトローカル座標の原点を移動
		Sprite::Draw();
	}

	if (m_pOptionFrame && selectedIndex >= 0 && selectedIndex < bombCount)
	{
		DirectX::XMFLOAT2 framePos = { SCREEN_WIDTH * 0.5f + stepX * selectedIndex, - SCREEN_HEIGHT * 0.5f };
		DirectX::XMFLOAT2 frameSize = { SCREEN_WIDTH, SCREEN_HEIGHT };

		DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(framePos.x, framePos.y, 0.0f);
		DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);
		DirectX::XMMATRIX world = DirectX::XMMatrixTranspose(T * S);

		DirectX::XMFLOAT4X4 fWorld;
		DirectX::XMStoreFloat4x4(&fWorld, world);

		Sprite::SetWorld(fWorld);
		Sprite::SetSize(frameSize);
		Sprite::SetTexture(m_pOptionFrame);
		Sprite::SetOffset({ 0.0f, 0.0f });
		Sprite::Draw();
	}
}

void HasBombUI::DrawCountBomb(const BombInventory& inventory)
{
	if (!m_pCountBomb)
	{
		return;
	}

	// スプレッドシートの分割数
	const int splitX = 5;
	const int splitY = 1;

	// 1コマあたりのuvサイズ
	const DirectX::XMFLOAT2 uvSize = {
		1.0f / static_cast<float>(splitX),
		1.0f / static_cast<float>(splitY)
	};

	const float posX = 98.0f;
	const float posY = -693.0f;
	const float stepX = 99.0f;
	const DirectX::XMFLOAT2 countSize = { 55.0f, 40.0f };

	for (int i = 0; i < kBombTypeCount; ++i)
	{
		// インベントリから i 番目の爆弾の所持数を取得
		const int count = inventory.GetCount(kBombTypes[i]);

		if (count <= 0)
		{
			continue;
		}

		int animNo = count - 1;
		if (animNo < 0) animNo = 0;
		if (animNo >= splitX) animNo = splitX - 1;

		DirectX::XMFLOAT2 uvPos = {
			uvSize.x * static_cast<float>(animNo % splitX),
			uvSize.y * static_cast<float>(animNo / splitX)
		};

		const DirectX::XMFLOAT2 uvScale = {
		1.0f / static_cast<float>(splitX), // 0.2f
		1.0f / static_cast<float>(splitY)  // 1.0f
		};

		DirectX::XMFLOAT2 currentPos = { posX + stepX * static_cast<float>(i), posY };
		DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(currentPos.x, currentPos.y, 0.0f);
		DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);
		DirectX::XMMATRIX world = DirectX::XMMatrixTranspose(T * S);

		DirectX::XMFLOAT4X4 fWorld;
		DirectX::XMStoreFloat4x4(&fWorld, world);

		Sprite::SetWorld(fWorld);
		Sprite::SetSize(countSize);
		Sprite::SetTexture(m_pCountBomb);
		Sprite::SetOffset({ 0.0f, 0.0f });
		Sprite::SetUVPos(uvPos);
		Sprite::SetUVScale(uvScale);
		Sprite::Draw();
	}

	// 他のスプライト描画へUV切り出しが残らないようリセット
	Sprite::SetUVPos({ 0.0f, 0.0f });
	Sprite::SetUVScale({ 1.0f, 1.0f });
}
