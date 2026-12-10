#ifndef __SCENE_TITLE_H__
#define __SCENE_TITLE_H__

#include "Scene.h"
class SceneTitle : public Scene
{
public:
	SceneTitle();
	~SceneTitle() override = default;

	void Update() override;
	void Draw() override;

private:
	bool m_prevEnterPressed = false;
};

#endif // __SCENE_TITLE_H__