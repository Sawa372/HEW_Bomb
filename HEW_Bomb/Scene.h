#ifndef __SCENE_H__
#define __SCENE_H__

class Scene
{
public:
	void RootUpdate();
	void RootDraw();

	Scene();
	virtual ~Scene();
	virtual void Update() = 0;
	virtual void Draw() = 0;

	Scene* GetNextScene()const;
	void ClearNextScene();

protected:
	void RequestNextScene(Scene* pNextScene);

private:
	Scene* m_pNextScene = nullptr;
};

#endif // __SCENE_H__