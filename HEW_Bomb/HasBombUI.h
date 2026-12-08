#pragma once
#include "Texture.h"

class HasBombUI
{
public:
	HasBombUI();
	~HasBombUI();

	void Update();
	void Draw();

private:
	Texture* m_pBombInventoryTex;
	Texture* m_pHasBombTex;
};