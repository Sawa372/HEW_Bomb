#pragma once

#include "Texture.h"

class BackGround
{
public:
	BackGround();
	~BackGround();
	void Update();
	void Draw();

private:
	Texture* m_pBgtex;

};
