#pragma once
#include <array>
#include "Texture.h"

class DeathDirection
{
public:
	DeathDirection();
	~DeathDirection();

	void Update(float deltaTime);
	void Draw();

	// lifeBefore: 減る前の残基数（例: 3 → 2 なら 3）
	// lifeAfter:  減った後の残基数（例: 3 → 2 なら 2）
	// blinkDuration: 点滅する時間（秒）
	// holdDuration:  点滅後、減った状態で待機する時間（秒）
	void Start(int lifeBefore, int lifeAfter, float blinkDuration = 1.2f, float holdDuration = 0.8f);
	bool IsActive() const;

private:
	// 0: residue2_00.png, 1: residue2_01.png, 2: residue2_02.png, 3: residue2_03.png
	std::array<Texture*, 4> m_lifeTextures;

	float m_blinkTimer;
	float m_holdTimer;
	float m_blinkToggleTimer;
	bool m_showBefore;
	bool m_isActive;

	int m_lifeBefore;
	int m_lifeAfter;
};