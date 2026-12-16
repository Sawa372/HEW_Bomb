#pragma once
#include "Texture.h"
#include "BombInventory.h"

class HasBombUI
{
public:
	HasBombUI();
	~HasBombUI();

	void Update();
	void DrawFrame();
	void DrawStockBomb(int selectedIndex);
	void DrawCountBomb(const BombInventory& inventory);

private:
	// ÉtÉåÅ[ÉÄtex
	Texture* m_pBombInventoryTex;
	// É{ÉÄtex
	Texture* m_pBombCross;
	Texture* m_pBombCylinder;
	Texture* m_pBombWideCube;
	Texture* m_pBombVShape;
	Texture* m_pBombCube;
	Texture* m_pBombCircle;
	Texture* m_pBombInvertedPyramid;
	Texture* m_pOptionFrame;
	Texture* m_pCountBomb;

	// 
};