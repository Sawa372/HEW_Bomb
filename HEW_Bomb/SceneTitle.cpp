#include "SceneTitle.h"
#include "SceneGame.h"
#include <Windows.h>
#include <ShaderList.h>
#include "Geometory.h"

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
}

