#include "GameOverDirection.h"

GameOverDirection::GameOverDirection()
	: m_pGameOverTex(nullptr)
	, m_isActive(false)
{
	m_pGameOverTex = new Texture;
	if (FAILED(m_pGameOverTex->Create("Assets/Direction/GameOver.jpg")))
	{
		MessageBox(NULL, "GameOver.jpg", "Error", MB_OK);
	}
}

GameOverDirection::~GameOverDirection()
{
	if (m_pGameOverTex)
	{
		delete m_pGameOverTex;
		m_pGameOverTex = nullptr;
	}
}

void GameOverDirection::Update()
{ 
}
void GameOverDirection::Draw()
{
	if (!m_isActive) return;


}

void GameOverDirection::Start()
{
	m_isActive = true;
}

bool GameOverDirection::IsActiove()
{
	return m_isActive;
}
