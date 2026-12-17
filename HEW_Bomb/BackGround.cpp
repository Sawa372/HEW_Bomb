#include "BackGround.h"
#include <DirectXMath.h>
#include "Defines.h"
#include "Sprite.h"
#include "CameraDebug.h"

namespace
{
	struct SkyVertex
	{
		DirectX::XMFLOAT3 pos;
		DirectX::XMFLOAT2 uv;
	};
}

BackGround::BackGround()
	: m_pBgtex(nullptr)
	, m_pSphere(nullptr)
	, m_pVS(nullptr)
	, m_pPS(nullptr)
	, m_pCamera(nullptr)
{
	m_pBgtex = new Texture;
	if (FAILED(m_pBgtex->Create("Assets/BG/background03.png")))
	{
		MessageBox(NULL, "Background01.PNG", "Error", MB_OK);
	}

	m_pCamera = new CameraDebug;
		
	CreateSphereMesh(128, 64);
	CreateShader();
}

BackGround::~BackGround()
{
	if (m_pCamera)
	{
		delete m_pCamera;
		m_pCamera = nullptr;
	}

	if (m_pPS)
	{
		delete m_pPS;
		m_pPS = nullptr;
	}

	if (m_pVS)
	{
		delete m_pVS;
		m_pVS = nullptr;
	}

	if (m_pSphere)
	{
		delete m_pSphere;
		m_pSphere = nullptr;
	}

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

void BackGround::Draw(
	const DirectX::XMFLOAT4X4& view,
	const DirectX::XMFLOAT4X4& proj,
	const DirectX::XMFLOAT3& comPos)
{
	if (!m_pSphere || !m_pVS || !m_pPS || !m_pBgtex)
	{
		return;
	}

	// カメラの far (100.0f) より小さい半径に設定
	const float skyRadius = 80.0f;
	const float offsetY = skyRadius;
	DirectX::XMFLOAT3 camPos = m_pCamera->GetPos();

	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(skyRadius, skyRadius, skyRadius);
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(camPos.x, camPos.y - skyRadius * 0.5f, camPos.z + skyRadius * 0.5f);

	DirectX::XMFLOAT4X4 wvp[3];
	DirectX::XMStoreFloat4x4(&wvp[0], DirectX::XMMatrixTranspose(S * T));
	wvp[1] = view;
	wvp[2] = proj;

	// 内側描画用に前面カリングへ切り替え（既存ステートを退避・復元）
	ID3D11Device* pDevice = GetDevice();
	ID3D11DeviceContext* pContext = GetContext();

	ID3D11RasterizerState* pPrevRS = nullptr;
	pContext->RSGetState(&pPrevRS);

	D3D11_RASTERIZER_DESC rsDesc = {};
	rsDesc.FillMode = D3D11_FILL_SOLID;
	rsDesc.CullMode = D3D11_CULL_FRONT;
	rsDesc.FrontCounterClockwise = FALSE;
	rsDesc.DepthClipEnable = TRUE;

	ID3D11RasterizerState* pSkyRS = nullptr;
	if (SUCCEEDED(pDevice->CreateRasterizerState(&rsDesc, &pSkyRS)))
	{
		pContext->RSSetState(pSkyRS);
	}

	m_pVS->WriteBuffer(0, wvp);
	m_pPS->SetTexture(0, m_pBgtex);
	m_pVS->Bind();
	m_pPS->Bind();
	m_pSphere->Draw();

	// ラスタライザステートを元に戻す
	pContext->RSSetState(pPrevRS);
	SAFE_RELEASE(pSkyRS);
	SAFE_RELEASE(pPrevRS);
}

void BackGround::CreateSphereMesh(int slices, int stacks)
{
	std::vector<SkyVertex> vertices;
	std::vector<unsigned long> indices;

	for (int y = 0; y <= stacks; ++y)
	{
		float v = static_cast<float>(y) / static_cast<float>(stacks);
		float phi = v * DirectX::XM_PI;

		for (int x = 0; x <= slices; ++x)
		{
			float u = static_cast<float>(x) / static_cast<float>(slices);
			float theta = u * DirectX::XM_2PI;

			SkyVertex vtx;
			vtx.pos.x = sinf(phi) * cosf(theta);
			vtx.pos.y = cosf(phi);
			vtx.pos.z = sinf(phi) * sinf(theta);
			vtx.uv = { u, v };
			vertices.push_back(vtx);
		}
	}

	int stride = slices + 1;
	for (int y = 0; y < stacks; ++y)
	{
		for (int x = 0; x < slices; ++x)
		{
			unsigned long i0 = y * stride + x;
			unsigned long i1 = i0 + 1;
			unsigned long i2 = (y + 1) * stride + x;
			unsigned long i3 = i2 + 1;

			indices.push_back(i0);
			indices.push_back(i1);
			indices.push_back(i2);

			indices.push_back(i1);
			indices.push_back(i3);
			indices.push_back(i2);
		}
	}

	MeshBuffer::Description desc = {};
	desc.pVtx = vertices.data();
	desc.vtxSize = sizeof(SkyVertex);
	desc.vtxCount = static_cast<UINT>(vertices.size());
	desc.pIdx = indices.data();
	desc.idxSize = sizeof(unsigned long);
	desc.idxCount = static_cast<UINT>(indices.size());
	desc.topology = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
	desc.isWrite = false;

	m_pSphere = new MeshBuffer();
	m_pSphere->Create(desc);
}

void BackGround::CreateShader()
{
	const char* VSCode = R"EOT(
struct VS_IN {
	float3 pos : POSITION0;
	float2 uv  : TEXCOORD0;
};
struct VS_OUT {
	float4 pos : SV_POSITION;
	float2 uv  : TEXCOORD0;
};
cbuffer Matrix : register(b0) {
	float4x4 world;
	float4x4 view;
	float4x4 proj;
};
VS_OUT main(VS_IN vin) {
	VS_OUT vout;
	vout.pos = float4(vin.pos, 1.0f);
	vout.pos = mul(vout.pos, world);
	vout.pos = mul(vout.pos, view);
	vout.pos = mul(vout.pos, proj);
	vout.uv = vin.uv;
	return vout;
}
)EOT";

	const char* PSCode = R"EOT(
Texture2D SkyTex : register(t0);
SamplerState SkySampler : register(s0);

struct PS_IN {
	float4 pos : SV_POSITION;
	float2 uv  : TEXCOORD0;
};
float4 main(PS_IN pin) : SV_TARGET0 {
	return SkyTex.Sample(SkySampler, pin.uv);
}
)EOT";

	m_pVS = new VertexShader();
	m_pVS->Compile(VSCode);

	m_pPS = new PixelShader();
	m_pPS->Compile(PSCode);
}
