#include "SceneTitle.h"
#include "SceneGame.h"
#include <Windows.h>
#include <ShaderList.h>
#include "Geometory.h"
#include "Defines.h"

SceneTitle::SceneTitle()
	: m_prevEnterPressed(false)
{

}

void SceneTitle::Update()
{
	bool isEnterPressed = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;

	if (isEnterPressed && !m_prevEnterPressed)
	{
		RequestNextScene(new SceneGame());
	}
	m_prevEnterPressed = isEnterPressed;
}

void SceneTitle::Draw()
{
	SetDepthTest(DEPTH_ENABLE);

	DirectX::XMFLOAT4X4 view;
	DirectX::XMFLOAT4X4 proj;

	DirectX::XMStoreFloat4x4(&view, DirectX::XMMatrixTranspose(
		DirectX::XMMatrixLookAtLH(
			DirectX::XMVectorSet(0.0f, 3.5f, -5.0f, 0.0f),
			DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),
			DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f)
		)));

	DirectX::XMStoreFloat4x4(&proj, DirectX::XMMatrixTranspose(
		DirectX::XMMatrixPerspectiveFovLH(
			DirectX::XMConvertToRadians(60.0f),
			static_cast<float>(SCREEN_WIDTH) / static_cast<float>(SCREEN_HEIGHT),
			0.1f,
			1000.0f
		)));

	Geometory::SetView(view);
	Geometory::SetProjection(proj);
}