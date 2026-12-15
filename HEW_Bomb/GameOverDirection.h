#pragma once

#include "Texture.h"

class GameOverDirection
{
public:
	GameOverDirection();
	~GameOverDirection();
	void Update();
	void Draw();
	void Start();
	bool IsActiove();

private:
	Texture* m_pGameOverTex;
	bool m_isActive;
};
