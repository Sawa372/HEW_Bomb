#include "ShaderList.h"


VertexShader* ShaderList::m_pVS[VS_KIND_MAX];
PixelShader* ShaderList::m_pPS[PS_KIND_MAX];
DirectX::XMFLOAT4X4 ShaderList::m_wvp[4];

ShaderList::ShaderList()
{
}
ShaderList::~ShaderList()
{
}

void ShaderList::Init()
{
	MakeWorldVS();
	MakeAnimeVS();
	MakeUnlitPS();
	MakeLambertPS();
	MakeSpecularPS();
	MakeToonPS();
	MakeFogPS();
	MakeMultiLightPS();
	MakeShadowPS();
	MakeTransparentLambertPS();

	DirectX::XMFLOAT4X4 mat[250];
	for (int i = 0; i < 250; ++i)
	{
		DirectX::XMStoreFloat4x4(&mat[i], DirectX::XMMatrixIdentity());
	}
	SetWorld(mat[0]);
	SetView(mat[0]);
	SetProjection(mat[0]);
	SetBones(mat);

	Model::Material material = {
		DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f),
		DirectX::XMFLOAT4(0.3f, 0.3f, 0.3f, 1.0f),
		DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f),
		nullptr
	};
	SetMaterial(material);
	//SetLight(DirectX::XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f), DirectX::XMFLOAT3(1.0f, -1.0f, -1.0f));
	SetLight(DirectX::XMFLOAT4(0.85f, 0.95f, 1.00f, 1.0f), DirectX::XMFLOAT3(1.0f, -1.0f, -1.0f));
	SetCameraPos(DirectX::XMFLOAT3(0.0f, 1.0f, -2.0f));
	SetFog(DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f), 50.0f, 50.0f);

	//==========================================
	// 複数ライトの初期設定

	LightData lights[3] = {};

	// メインライト
	lights[0].color = DirectX::XMFLOAT4(
		0.85f, 0.95f, 1.0f, 1.0f
	);

	lights[0].direction = DirectX::XMFLOAT4(
		1.0f, -1.0f, -1.0f, 0.0f
	);

	lights[0].params.x = LIGHT_DIRECTIONAL;

	///////////////////////////////////////////
	// 補助ライト（スポットライト）
	lights[1].color = DirectX::XMFLOAT4(
		0.0f, 0.0f, 0.0f, 1.0f
	);

	// 光源の位置
	lights[1].position = DirectX::XMFLOAT4(
		0.0f, 4.0f, 0.0f, 1.0f
	);

	// 光が向かう方向（真下）
	lights[1].direction = DirectX::XMFLOAT4(
		0.0f, -1.0f, 0.0f, 0.0f
	);

	// スポットライトを指定
	lights[1].params.x = LIGHT_SPOT;

	// 光が届く最大距離
	lights[1].params.y = 10.0f;

	// 外側の照射角度（35度）
	lights[1].params.z = 0.819152f;

	// 内側の照射角度（25度）
	lights[1].params.w = 0.906308f;


	///////////////////////////////////////////
	// 補助ライト（点光源）
	lights[2].color = DirectX::XMFLOAT4(
		1.0f, 1.0f, 1.0, 1.0f
	);

	// 光源のワールド座標
	lights[2].position = DirectX::XMFLOAT4(
		-3.0f, 4.0f, 1.0f, 1.0f
	);

	// 光源の種類
	lights[2].params.x = LIGHT_POINT;

	// 光が届く最大距離
	lights[2].params.y = 12.0f;

	// 3つの光源を設定 ///// 増やすなら変えること
	SetLights(lights, 3);

}

void ShaderList::Uninit()
{
	for (int i = 0; i < VS_KIND_MAX; ++i)
	{
		if (m_pVS[i])
		{
			delete m_pVS[i];
			m_pVS[i] = nullptr;
		}
	}
	for (int i = 0; i < PS_KIND_MAX; ++i)
	{
		if (m_pPS[i])
		{
			delete m_pPS[i];
			m_pPS[i] = nullptr;
		}
	}
}

VertexShader* ShaderList::GetVS(VSKind vs)
{
	return m_pVS[vs];
}
PixelShader* ShaderList::GetPS(PSKind ps)
{
	return m_pPS[ps];
}

void ShaderList::SetWorld(const DirectX::XMFLOAT4X4& world)
{
	// ワールド行列を設定
	DirectX::XMMATRIX worldMatrix =
		DirectX::XMLoadFloat4x4(&world);

	worldMatrix = DirectX::XMMatrixTranspose(worldMatrix);

	DirectX::XMStoreFloat4x4(&m_wvp[0], worldMatrix);

	// 逆転置行列を計算
	DirectX::XMMATRIX inverseWorld =
		DirectX::XMMatrixInverse(
			nullptr,
			DirectX::XMLoadFloat4x4(&world)
		);

	inverseWorld = DirectX::XMMatrixTranspose(inverseWorld);

	DirectX::XMStoreFloat4x4(&m_wvp[1], inverseWorld);

	// 全頂点シェーダーへ設定
	for (int i = 0; i < VS_KIND_MAX; ++i)
	{
		m_pVS[i]->WriteBuffer(0, m_wvp);
	}
}

void ShaderList::SetView(const DirectX::XMFLOAT4X4& view)
{
	m_wvp[2] = view;
	for (int i = 0; i < VS_KIND_MAX; ++i)
	{
		m_pVS[i]->WriteBuffer(0, m_wvp);
	}
}
void ShaderList::SetProjection(const DirectX::XMFLOAT4X4& proj)
{
	m_wvp[3] = proj;
	for (int i = 0; i < VS_KIND_MAX; ++i)
	{
		m_pVS[i]->WriteBuffer(0, m_wvp);
	}
}
void ShaderList::SetBones(DirectX::XMFLOAT4X4* bones200)
{
	m_pVS[VS_ANIME]->WriteBuffer(1, bones200);
}
void ShaderList::SetMaterial(const Model::Material& material)
{
	DirectX::XMFLOAT4 param[3] = {
		material.diffuse,
		material.ambient,
		material.specular
	};
	param[1].w = material.pTexture ? 1.0f : 0.0f;
	for (int i = 0; i < PS_KIND_MAX; ++i)
	{
		m_pPS[i]->SetTexture(0, material.pTexture);
		m_pPS[i]->WriteBuffer(0, param);
	}
}
void ShaderList::SetLight(DirectX::XMFLOAT4 color, DirectX::XMFLOAT3 dir)
{
	DirectX::XMFLOAT4 param[2] = {
		color
	};
	DirectX::XMStoreFloat4(&param[1], DirectX::XMVector3Normalize(
		DirectX::XMVectorSet(dir.x, dir.y, dir.z, 0.0f)
	));
	for (int i = 0; i < PS_KIND_MAX; ++i)
	{
		// 複数ライト用シェーダーには書き込まない
		if (i == PS_MULTI_LIGHT)
		{
			continue;
		}

		m_pPS[i]->WriteBuffer(1, param);
	}
}

void ShaderList::SetLights(
	const LightData* lights,
	int count)
{
	// 定数バッファの構造
	struct LightBuffer
	{
		LightData lights[MAX_LIGHTS];
		DirectX::XMFLOAT4 lightCount;
		DirectX::XMFLOAT4 ambientColor;
	};

	LightBuffer param = {};

	// ライトの個数を制限
	if (count < 0)
	{
		count = 0;
	}

	if (count > MAX_LIGHTS)
	{
		count = MAX_LIGHTS;
	}

	if (lights == nullptr)
	{
		count = 0;
	}

	// 光源情報をコピー
	for (int i = 0; i < count; ++i)
	{
		param.lights[i] = lights[i];
	}

	// 使用するライト数
	param.lightCount.x = static_cast<float>(count);

	// 環境光
	param.ambientColor = DirectX::XMFLOAT4(
		0.15f, 0.15f, 0.15f, 1.0f
	);

	// 複数ライト用シェーダーに設定
	m_pPS[PS_MULTI_LIGHT]->WriteBuffer(
		1,
		&param
	);
}
void ShaderList::SetCameraPos(const DirectX::XMFLOAT3 pos)
{
	DirectX::XMFLOAT4 param[] = {
		{pos.x, pos.y, pos.z, 0.0f}
	};
	m_pPS[PS_SPECULAR]->WriteBuffer(2, param);
	m_pPS[PS_TOON]->WriteBuffer(2, param);
	m_pPS[PS_FOG]->WriteBuffer(2, param);
	m_pPS[PS_MULTI_LIGHT]->WriteBuffer(2, param);
}
void ShaderList::SetFog(DirectX::XMFLOAT4 color, float start, float range)
{
	DirectX::XMFLOAT4 param[] = {
		color,
		{start, range, 0.0f, 0.0f}
	};
	m_pPS[PS_FOG]->WriteBuffer(3, param);
}


// シャドウマップ用の行列と階層情報を設定
void ShaderList::SetShadowMatrix(
	const DirectX::XMFLOAT4X4& matrix,
	const DirectX::XMFLOAT4X4& inverseMatrix,
	float floorBaseY,
	float floorSpacing,
	float cellHeight)
{
	// HLSL側のShadow定数バッファと同じ構造
	struct ShadowBuffer
	{
		DirectX::XMFLOAT4X4 lightViewProjection;
		DirectX::XMFLOAT4X4 inverseLightViewProjection;
		DirectX::XMFLOAT4 floorInfo;
	};

	ShadowBuffer param = {};

	param.lightViewProjection = matrix;
	param.inverseLightViewProjection = inverseMatrix;

	// x：最初の階層の床の高さ
	// y：階層間の距離
	// z：1グリッドの高さ
	param.floorInfo = DirectX::XMFLOAT4(
		floorBaseY,
		floorSpacing,
		cellHeight,
		0.0f
	);

	m_pPS[PS_MULTI_LIGHT]->WriteBuffer(
		3,
		&param
	);
}

void ShaderList::MakeWorldVS()
{
	const char* code = R"EOT(
struct VS_IN {
	float3 pos : POSITION;
	float3 normal : NORMAL0;
	float2 uv : TEXCOORD0;
	float4 color : COLOR0;
};
struct VS_OUT {
	float4 pos : SV_POSITION;
	float3 normal : NORMAL0;
	float2 uv : TEXCOORD0;
	float4 color : COLOR0;
	float4 wPos : POSITION0;
};
cbuffer WVP : register(b0) {
	float4x4 world;
	float4x4 invW;
	float4x4 view;
	float4x4 proj;
};
VS_OUT main(VS_IN vin) {
	VS_OUT vout;
	vout.pos = float4(vin.pos, 1.0f);
	vout.pos = mul(vout.pos, world);
	vout.wPos = vout.pos;
	vout.pos = mul(vout.pos, view);
	vout.pos = mul(vout.pos, proj);
	vout.normal = mul(vin.normal, (float3x3)invW);
	vout.uv = vin.uv;
	vout.color = vin.color;
	return vout;
})EOT";
	m_pVS[VS_WORLD] = new VertexShader();
	m_pVS[VS_WORLD]->Compile(code);
}
void ShaderList::MakeAnimeVS()
{
	const char* code = R"EOT(
struct VS_IN {
	float3 pos : POSITION;
	float3 normal : NORMAL0;
	float2 uv : TEXCOORD0;
	float4 color : COLOR0;
	float4 weight : WEIGHT0;
	uint4 index : INDEX0;
};
struct VS_OUT {
	float4 pos : SV_POSITION;
	float3 normal : NORMAL0;
	float2 uv : TEXCOORD0;
	float4 color : COLOR0;
	float4 wPos : POSITION0;
};
cbuffer WVP : register(b0) {
	float4x4 world;
	float4x4 invW;
	float4x4 view;
	float4x4 proj;
};
cbuffer Bone : register(b1) {
	float4x4 bone[200];
};
VS_OUT main(VS_IN vin) {
	VS_OUT vout;
	float4x4 anime;
	anime  = bone[vin.index.x] * vin.weight.x;
	anime += bone[vin.index.y] * vin.weight.y;
	anime += bone[vin.index.z] * vin.weight.z;
	anime += bone[vin.index.w] * vin.weight.w;
	vout.pos = float4(vin.pos, 1.0f);
	vout.pos = mul(vout.pos, anime);
	vout.pos = mul(vout.pos, world);
	vout.wPos = vout.pos;
	vout.pos = mul(vout.pos, view);
	vout.pos = mul(vout.pos, proj);
	vout.normal = vin.normal;
	vout.normal = mul(vout.normal, (float3x3)anime);
	vout.normal = mul(vout.normal, (float3x3)world);
	vout.uv = vin.uv;
	vout.color = vin.color;
	return vout;
})EOT";
	m_pVS[VS_ANIME] = new VertexShader();
	m_pVS[VS_ANIME]->Compile(code);
}
void ShaderList::MakeUnlitPS()
{
	const char* code = R"EOT(
struct PS_IN {
	float4 pos : SV_POSITION;
	float3 normal : NORMAL0;
	float2 uv : TEXCOORD0;
	float4 color : COLOR0;
};
cbuffer Material : register(b0)
{
	float4 objDiffuse;
	float4 objAmbient;
	float4 objSpecular;
};
Texture2D tex : register(t0);
SamplerState samp : register(s0);
float4 main(PS_IN pin) : SV_TARGET
{
	float4 color = float4(1.0f, 1.0f, 1.0f, 1.0f);
	if(objAmbient.a >= 1.0f)
		color = tex.Sample(samp, pin.uv);
	float3 diffuse = objDiffuse.rgb;
	color.rgb *= diffuse;
	return color;
})EOT";
	m_pPS[PS_UNLIT] = new PixelShader();
	m_pPS[PS_UNLIT]->Compile(code);
}
void ShaderList::MakeLambertPS()
{
	const char* code = R"EOT(
struct PS_IN {
	float4 pos : SV_POSITION;
	float3 normal : NORMAL0;
	float2 uv : TEXCOORD0;
	float4 color : COLOR0;
};
cbuffer Material : register(b0)
{
	float4 objDiffuse;
	float4 objAmbient;
	float4 objSpecular;
};
cbuffer Light : register(b1)
{
	float4 lightDiffuse;
	float4 lightDir;
};
Texture2D tex : register(t0);
SamplerState samp : register(s0);
float4 main(PS_IN pin) : SV_TARGET
{
	float4 color = float4(1.0f, 1.0f, 1.0f, 1.0f);
	if(objAmbient.a >= 1.0f)
		color = tex.Sample(samp, pin.uv);
	float3 N = normalize(pin.normal);
	float3 L = normalize(-lightDir.xyz);	
	float dotNL = saturate(dot(N, L));
	dotNL = clamp(dotNL, 0.3f, 1.0f) * 2.5; // 左 光の影響の最小値
	float3 diffuse = objDiffuse.rgb * lightDiffuse.rgb;
	float3 ambient = objAmbient.rgb * lightDiffuse.rgb;
	float3 specular = objSpecular.rgb * lightDiffuse.rgb;
	color.rgb *= saturate(lerp(diffuse * ambient, diffuse, dotNL));
	return color;
})EOT";
	m_pPS[PS_LAMBERT] = new PixelShader();
	m_pPS[PS_LAMBERT]->Compile(code);
}

void ShaderList::MakeSpecularPS()
{
	const char* code = R"EOT(
struct PS_IN {
    float4 pos : SV_POSITION;
    float3 normal : NORMAL0;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
    float4 wPos : POSITION0;
};

cbuffer Material : register(b0)
{
    float4 objDiffuse;
    float4 objAmbient;
    float4 objSpecular;
};

cbuffer Light : register(b1)
{
    float4 lightDiffuse;
    float4 lightDir;
};

cbuffer Camera : register(b2)
{
    float4 cameraPos;
};

Texture2D tex : register(t0);
SamplerState samp : register(s0);

float4 main(PS_IN pin) : SV_TARGET
{
    float4 color = float4(1.0f, 1.0f, 1.0f, 1.0f);

    if (objAmbient.a >= 1.0f)
        color = tex.Sample(samp, pin.uv);

    // 法線
    float3 N = normalize(pin.normal);

    // 光源方向
    float3 L = normalize(-lightDir.xyz);

    // カメラ方向
    float3 V = normalize(cameraPos.xyz - pin.wPos.xyz);

    // 拡散反射
    float dotNL = saturate(dot(N, L));
	dotNL = clamp(dotNL, 0.3f, 1.0f) * 2.5; // 左 光の影響の最小値

    float3 diffuse = objDiffuse.rgb * lightDiffuse.rgb;
    float3 ambient = objAmbient.rgb * lightDiffuse.rgb;

    color.rgb *= saturate(
        lerp(diffuse * ambient, diffuse, dotNL)
    );

    //==========================================
    // 鏡面反射
    //==========================================

    if (objSpecular.a > 0.0f)
    {
        // 光の反射方向を計算
        float3 R = reflect(-L, N);

        // カメラ方向と反射方向の一致度
        float dotRV = saturate(dot(R, V));

        // 光沢の強さ
        float specularPower = max(1.0f, objSpecular.a);

        float specularAmount = pow(
            dotRV,
            specularPower
        );

        // 鏡面反射を加算
        float3 specular =
            objSpecular.rgb *
            lightDiffuse.rgb *
            specularAmount;

        color.rgb += specular;
    }

    return color;
})EOT";

	m_pPS[PS_SPECULAR] = new PixelShader();
	m_pPS[PS_SPECULAR]->Compile(code);

}void ShaderList::MakeToonPS()
{
	const char* code = R"EOT(
struct PS_IN {
	float4 pos : SV_POSITION;
	float3 normal : NORMAL0;
	float2 uv : TEXCOORD0;
	float4 color : COLOR0;
	float4 wPos : POSITION0;
};
cbuffer Material : register(b0)
{
	float4 objDiffuse;
	float4 objAmbient;
	float4 objSpecular;
};
cbuffer Light : register(b1)
{
	float4 lightDiffuse;
	float4 lightDir;
};
cbuffer Camera : register(b2)
{
	float4 cameraPos;
};
Texture2D tex : register(t0);
SamplerState samp : register(s0);
float4 main(PS_IN pin) : SV_TARGET
{
	float4 color = float4(1.0f, 1.0f, 1.0f, 1.0f);
	if(objAmbient.a >= 1.0f)
		color = tex.Sample(samp, pin.uv);
	float3 N = normalize(pin.normal);
	float3 L = normalize(-lightDir.xyz);
	float3 V = normalize(cameraPos.xyz - pin.wPos.xyz);
	float dotNL = saturate((dot(N, L) + 0.1f) / 1.1f);
	float3 diffuse = objDiffuse.rgb * lightDiffuse.rgb;
	float3 ambient = objAmbient.rgb * lightDiffuse.rgb;
	float3 specular = objSpecular.rgb * lightDiffuse.rgb;
	float toonNL = saturate(dotNL * 70.0f); // 陰の境目を柔らかく
	color.rgb *= saturate(lerp(diffuse * ambient, diffuse, toonNL));
	if(objSpecular.a >= 1.0f) {
		float3 R = reflect(-V, N);
		float dotRL = saturate(dot(R, L));
		float toonSpec = pow(dotRL, max(1.0f, objSpecular.a));
		toonSpec = saturate((toonSpec - 0.8f) / 0.2f);
		color.rgb += specular * saturate(toonSpec * 70.0f);
	}
	// エセアウトライン
	float edge = 1.0f - saturate(dot(V, N));
	edge = step(0.8f, edge);
	color.rgb *= 1.0f - edge;

	return color;
})EOT";
	m_pPS[PS_TOON] = new PixelShader();
	m_pPS[PS_TOON]->Compile(code);
}
void ShaderList::MakeFogPS()
{
	const char* code = R"EOT(
struct PS_IN {
	float4 pos : SV_POSITION;
	float3 normal : NORMAL0;
	float2 uv : TEXCOORD0;
	float4 color : COLOR0;
	float4 wPos : POSITION0;
};
cbuffer Material : register(b0)
{
	float4 objDiffuse;
	float4 objAmbient;
	float4 objSpecular;
};
cbuffer Light : register(b1)
{
	float4 lightDiffuse;
	float4 lightDir;
};
cbuffer Camera : register(b2)
{
	float4 cameraPos;
};
cbuffer Param : register(b3)
{
	float4 fogColor;
	float fogStart;
	float fogRange;
	float2 dummy;
};
Texture2D tex : register(t0);
SamplerState samp : register(s0);
float4 main(PS_IN pin) : SV_TARGET
{
	float4 color = float4(1.0f, 1.0f, 1.0f, 1.0f);
	if(objAmbient.a >= 1.0f)
		color = tex.Sample(samp, pin.uv);
	float3 N = normalize(pin.normal);
	float3 L = normalize(-lightDir.xyz);
	float dotNL = saturate((dot(N, L) + 0.5f) / 1.5f);
	float3 diffuse = objDiffuse.rgb * lightDiffuse.rgb;
	float3 ambient = objAmbient.rgb * lightDiffuse.rgb;
	color.rgb *= saturate(diffuse * dotNL + ambient);
	float vLen = length(pin.wPos.xyz - cameraPos.xyz);
	color.rgb = lerp(color.rgb, fogColor.rgb, saturate((vLen - fogStart) / fogRange));
	return color;
})EOT";
	m_pPS[PS_FOG] = new PixelShader();
	m_pPS[PS_FOG]->Compile(code);
}

void ShaderList::MakeMultiLightPS()
{
	{
		const char* code = R"EOT(

struct PS_IN
{
    float4 pos : SV_POSITION;
    float3 normal : NORMAL0;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
    float4 wPos : POSITION0;
};

//==========================================
// マテリアル
//==========================================

cbuffer Material : register(b0)
{
    float4 objDiffuse;
    float4 objAmbient;
    float4 objSpecular;
};

//==========================================
// 複数ライト
//==========================================

struct LightData
{
    float4 color;
    float4 position;
    float4 direction;
    float4 params;
};

cbuffer Lights : register(b1)
{
    LightData lights[6];

    float4 lightCount;
    float4 ambientColor;
};

//==========================================
// カメラ
//==========================================

cbuffer Camera : register(b2)
{
    float4 cameraPos;
};

Texture2D tex : register(t0);
Texture2D<float> shadowMap : register(t1);
SamplerState samp : register(s0);

//==========================================
// シャドウマップ用行列
//==========================================

cbuffer Shadow : register(b3)
{
    float4x4 lightViewProjection;
    float4x4 inverseLightViewProjection;

    float4 floorInfo;
};

//==========================================
// シャドウ判定
//==========================================

float CalculateShadow(float3 worldPos)
{
    // ワールド座標を光源のクリップ座標へ変換
    float4 lightPos = mul(
        float4(worldPos, 1.0f),
        lightViewProjection
    );

    if (lightPos.w <= 0.0f)
    {
        return 1.0f;
    }

    // 透視除算
    float3 lightNDC = lightPos.xyz / lightPos.w;

    // NDCからテクスチャUVへ変換
    float2 shadowUV;

    shadowUV.x = lightNDC.x * 0.5f + 0.5f;
    shadowUV.y = -lightNDC.y * 0.5f + 0.5f;

    // シャドウマップの範囲外なら影なし
    if (shadowUV.x < 0.0f ||
        shadowUV.x > 1.0f ||
        shadowUV.y < 0.0f ||
        shadowUV.y > 1.0f ||
        lightNDC.z < 0.0f ||
        lightNDC.z > 1.0f)
    {
        return 1.0f;
    }

    // シャドウマップのサイズを取得
    uint shadowWidth;
    uint shadowHeight;

    shadowMap.GetDimensions(
        shadowWidth,
        shadowHeight
    );

    // UVからテクスチャのピクセル座標を取得
    int2 shadowPixel = int2(
        shadowUV * float2(shadowWidth, shadowHeight)
    );

    // 範囲内に収める
    shadowPixel = clamp(
        shadowPixel,
        int2(0, 0),
        int2(
            (int)shadowWidth - 1,
            (int)shadowHeight - 1
        )
    );

    // 保存されている深度を取得
    float closestDepth = shadowMap.Load(
        int3(shadowPixel, 0)
    );

    // シャドウアクネ対策用バイアス
    float bias = 0.0015f;

    // 現在の深度と保存済みの深度を比較
    if (lightNDC.z - bias <= closestDepth)
    {
        return 1.0f;
    }

    //======================================
    // 影を作っている物体の位置を復元
    //======================================

    // サンプリングしたピクセルの中心UV
    float2 sampledUV =
        (float2(shadowPixel) + 0.5f) /
        float2(shadowWidth, shadowHeight);

    // UVと深度から光源のNDC座標を復元
    float3 blockerNDC;

    blockerNDC.x = sampledUV.x * 2.0f - 1.0f;
    blockerNDC.y = 1.0f - sampledUV.y * 2.0f;
    blockerNDC.z = closestDepth;

    // 光源の逆行列でワールド座標へ戻す
    float4 blockerWorld = mul(
        float4(blockerNDC, 1.0f),
        inverseLightViewProjection
    );

    if (abs(blockerWorld.w) < 0.000001f)
    {
        return 0.2f;
    }

    blockerWorld.xyz /= blockerWorld.w;

    //======================================
    // 階層を比較
    //======================================

    float floorBaseY = floorInfo.x;
    float floorSpacing = floorInfo.y;
    float cellHeight = floorInfo.z;

    if (floorSpacing <= 0.0001f)
    {
        return 0.2f;
    }

    // 影を作った物体の階層
    // モデル表面の高さから半セル分戻して、
    // 物体が存在するグリッド側の階層を判定する
    float casterFloor = floor(
        (blockerWorld.y - floorBaseY - cellHeight * 0.5f)
        / floorSpacing
    );

    // 影を受け取る側の階層
    float receiverFloor = floor(
        (worldPos.y - floorBaseY + 0.0001f)
        / floorSpacing
    );

    // 階層が異なる場合は影を表示しない
    if (abs(casterFloor - receiverFloor) > 0.5f)
    {
        return 1.0f;
    }

    // 同じ階層なら影を表示
    return 0.2f;
}

//==========================================
// Pixel Shader
//==========================================

float4 main(PS_IN pin) : SV_TARGET
{
    float4 color = float4(1, 1, 1, 1);

    if (objAmbient.a >= 1.0f)
    {
        color = tex.Sample(samp, pin.uv);
    }

    float3 N = normalize(pin.normal);

    float3 V = normalize(
        cameraPos.xyz - pin.wPos.xyz
    );

    float3 diffuseLight = float3(0, 0, 0);
    float3 specularLight = float3(0, 0, 0);

    //======================================
    // ライト計算
    //======================================

    [loop]
    for (int i = 0; i < (int)lightCount.x; ++i)
    {
        LightData light = lights[i];

        float3 L = float3(0, 0, 0);
        float attenuation = 1.0f;

        // 平行光源
        if (light.params.x == 0.0f)
        {
            L = normalize(-light.direction.xyz);
        }
        // 点光源・スポットライト
        else
        {
            float3 toLight =
                light.position.xyz - pin.wPos.xyz;

            float distanceToLight = length(toLight);

            float range = max(light.params.y, 0.001f);

            if (distanceToLight >= range)
            {
                continue;
            }

            L = toLight / max(distanceToLight, 0.0001f);

            attenuation =
                saturate(1.0f - distanceToLight / range);

            attenuation *= attenuation;

            // スポットライト
            if (light.params.x == 2.0f)
            {
                float3 fromLight = -L;

                float spotCos = dot(
                    normalize(light.direction.xyz),
                    fromLight
                );

                float spotAttenuation = smoothstep(
                    light.params.z,
                    light.params.w,
                    spotCos
                );

                attenuation *= spotAttenuation;
            }
        }

        // 拡散反射
        float dotNL = saturate(dot(N, L));
		dotNL = clamp(dotNL, 0.3f, 1.0f) * 2.5; // 左 光の影響の最小値

		// メインの平行光源だけ影を適用
		float shadowFactor = 1.0f;

		if (i == 0 && light.params.x == 0.0f)
		{
		   shadowFactor = CalculateShadow(pin.wPos.xyz);
		}

        diffuseLight +=
			light.color.rgb *
			dotNL *
			attenuation *
			shadowFactor;

        // 鏡面反射
        if (objSpecular.a > 0.0f && dotNL > 0.0f)
        {
            float3 R = reflect(-L, N);

            float dotRV = saturate(dot(R, V));

            float specularPower = max(
                1.0f,
                objSpecular.a
            );

            float specularAmount = pow(
                dotRV,
                specularPower
            );

            specularLight +=
				light.color.rgb *
				specularAmount *
				attenuation *
				shadowFactor;
		 }
    }

    //======================================
    // 最終的な色
    //======================================

    float3 ambient =
        objAmbient.rgb * ambientColor.rgb;

    float3 diffuse =
        objDiffuse.rgb * diffuseLight;

    float3 specular =
        objSpecular.rgb * specularLight;

    color.rgb *= ambient + diffuse;

    color.rgb += specular;

    return color;
}

)EOT";

		m_pPS[PS_MULTI_LIGHT] = new PixelShader();
		m_pPS[PS_MULTI_LIGHT]->Compile(code);
	}
}

//==================================================
// 深度専用ピクセルシェーダー

void ShaderList::MakeShadowPS()
{
	const char* code = R"EOT(

struct PS_IN
{
    float4 pos : SV_POSITION;
};

// 色を出力しない
// 深度バッファへの書き込みだけを行う
void main(PS_IN pin)
{
}

)EOT";

	m_pPS[PS_SHADOW] = new PixelShader();
	m_pPS[PS_SHADOW]->Compile(code);
}

// 透明壁専用Lambertシェーダー
void ShaderList::MakeTransparentLambertPS()
{
	const char* code = R"EOT(
struct PS_IN {
    float4 pos : SV_POSITION;
    float3 normal : NORMAL0;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
};

cbuffer Material : register(b0)
{
    float4 objDiffuse;
    float4 objAmbient;
    float4 objSpecular;
};

cbuffer Light : register(b1)
{
    float4 lightDiffuse;
    float4 lightDir;
};

Texture2D tex : register(t0);
SamplerState samp : register(s0);

float4 main(PS_IN pin) : SV_TARGET
{
    float4 color = float4(1.0f, 1.0f, 1.0f, 1.0f);

    if (objAmbient.a >= 1.0f)
        color = tex.Sample(samp, pin.uv);

    float3 N = normalize(pin.normal);
    float3 L = normalize(-lightDir);

    float dotNL = saturate(dot(N, L));
    dotNL = clamp(dotNL, 0.3f, 1.0f) * 2.5f;

    float3 diffuse = objDiffuse.rgb * lightDiffuse.rgb;
    float3 ambient = objAmbient.rgb * lightDiffuse.rgb;

    color.rgb *= saturate(
        lerp(diffuse * ambient, diffuse, dotNL)
    );

    // マテリアルのアルファ値を透明度として使用
    color.a *= objDiffuse.a;

    return color;
})EOT";

	m_pPS[PS_TRANSPARENT_LAMBERT] = new PixelShader();
	m_pPS[PS_TRANSPARENT_LAMBERT]->Compile(code);
}