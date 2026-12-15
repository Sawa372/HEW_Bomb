#pragma once

#include "Texture.h"

class GameClear
{
public:
	GameClear();
	~GameClear();
	void Update(float deltaTime);
	void Draw();
	void Start(int playerLife, float duration = 2.0f);
	bool IsActive() const;

private:
	Texture* m_pBackGroundTex;
	Texture* m_pClearTex;
	Texture* m_pNextTex;
	Texture* m_pRestartTex;
	Texture* m_pScore00Tex;
	Texture* m_pScore01Tex;
	Texture* m_pScore02Tex;
	Texture* m_pScore03Tex;

	int m_life;
	float m_timer;
	bool m_isActive;
};