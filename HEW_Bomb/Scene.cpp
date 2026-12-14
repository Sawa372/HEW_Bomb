#include "Scene.h"

Scene::Scene()
{
}
Scene::~Scene()
{
	delete m_pNextScene;
	m_pNextScene = nullptr;
}

void Scene::RootUpdate()
{
	Update();
}
void Scene::RootDraw()
{
	Draw();
}

Scene* Scene::GetNextScene()const
{
	return m_pNextScene;
}

void Scene::ClearNextScene()
{
	m_pNextScene = nullptr;
}

void Scene::RequestNextScene(Scene* pNextScene)
{
	if (m_pNextScene != nullptr && m_pNextScene != pNextScene)
	{
		delete m_pNextScene;
	}
	m_pNextScene = pNextScene;
}
