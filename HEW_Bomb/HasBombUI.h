#pragma once
#include "Texture.h"

class HasBombUI
{
public:
	HasBombUI();
	~HasBombUI();

	void Update();
	void DrawStock();
	void DrawStockBomb(int selectedIndex);

private:
	Texture* m_pBombInventoryTex;

	Texture* m_pBombCross;
	Texture* m_pBombCylinder;
	Texture* m_pBombWideCube;
	Texture* m_pBombVShape;
	Texture* m_pBombCube;
	Texture* m_pBombCircle;
	Texture* m_pBombInvertedPyramid;
	Texture* m_pOptionFrame;
};