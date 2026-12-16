#ifndef __SCENE_TITLE_H__
#define __SCENE_TITLE_H__

#include "Scene.h"
#include <memory>
#include "Texture.h"
class SceneTitle : public Scene
{
public:
	SceneTitle();
	~SceneTitle() override = default;

	void Update() override;
	void Draw() override;

private:
	bool m_prevEnterPressed = false;
	float m_blinkTimer = 0.0f;
	std::shared_ptr<Texture> m_titleTex;
	std::shared_ptr<Texture> m_startButtonTex;
	};

	float m_enterCooldown;
};

#endif // __SCENE_TITLE_H__