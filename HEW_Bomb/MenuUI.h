#pragma once
#include "Texture.h"

class MenuUI
{
public:
	MenuUI();
	~MenuUI();
	void Update();
	void Draw();

private:
	Texture* m_pMenutex;
};
