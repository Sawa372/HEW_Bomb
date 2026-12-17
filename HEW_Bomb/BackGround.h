#pragma once

#include <DirectXMath.h>
#include "Texture.h"
#include "MeshBuffer.h"
#include "Shader.h"
#include "Camera.h"

class BackGround
{
public:
	BackGround();
	~BackGround();
	void Update();
	void Draw();
	void Draw(
		const DirectX::XMFLOAT4X4& view,
		const DirectX::XMFLOAT4X4& proj,
		const DirectX::XMFLOAT3& comPos
	);
private:
	void CreateSphereMesh(int slices = 32, int stacks = 16);
	void CreateShader();

private:
	Texture* m_pBgtex;
	MeshBuffer* m_pSphere;
	VertexShader* m_pVS;
	PixelShader* m_pPS;

	Camera* m_pCamera;
};
