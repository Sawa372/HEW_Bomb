#pragma once

#include "Texture.h"

class GameOverDirection
{
public:
	GameOverDirection();
	~GameOverDirection();

	void Update(float deltaTime);
	void Draw();
	void Start(float duration = 2.0f);
	bool IsActive() const;

private:
	Texture* m_pBackGroundTex;
	Texture* m_pGameOverTex;
	Texture* m_pRestartTex;
	float m_timer;
	bool m_isActive;
};