#pragma once
#include "Texture.h"

class LifeUI
{
public:
	LifeUI();
	~LifeUI();

	void Update();
	void Draw();

private:
	Texture* m_pLifeTex;
};