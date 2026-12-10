#pragma once
#include "Texture.h"

class LifeUI
{
public:
	LifeUI();
	~LifeUI();

	void Update();
	void Update(int life);
	void Draw();

private:
	Texture* m_pLife3Tex;
	Texture* m_pLife2Tex;
	Texture* m_pLife1Tex;
	Texture* m_pLife0Tex;
	int m_life;
};