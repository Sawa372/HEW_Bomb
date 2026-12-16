#pragma once
#include "Texture.h"

class MenuUI
{
public:
	MenuUI();
	~MenuUI();
	void Update();
	void Draw();

	Texture* m_pMenutex;
	Texture* m_pFrametex;
	Texture* m_pStorytex;
	Texture* m_pHowToTex;
};
