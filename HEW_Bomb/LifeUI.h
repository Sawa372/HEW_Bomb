#pragma once
#include <DirectXMath.h>
#include "Texture.h"

class LifeUI
{
public:
	enum class AnimState
	{
		None,
		MoveToCenter,
		Blink,
		Hold,
		ReturnToTopLeft
	};

public:
	LifeUI();
	~LifeUI();

	void Update();
	void Update(int life);
	void Update(float deltaTime, int life);
	void Draw();
	void DrawDeco();

	bool IsAnimating() const;

private:
	void UpdateAnimation(float deltaTime);
	float Clamp01(float t) const;
	float Lerp(float a, float b, float t) const;

private:
	Texture* m_pLife3Tex;
	Texture* m_pLife2Tex;
	Texture* m_pLife1Tex;
	Texture* m_pLife0Tex;
	Texture* m_pDecolationTex;

	int m_life;

	// 演出用パラメータ
	AnimState m_animState;
	float m_stateTimer;
	float m_stateDuration;

	int m_animLifeBefore;
	int m_animLifeAfter;
	int m_displayLife;

	float m_blinkTimer;
	bool m_showBefore;

	DirectX::XMFLOAT2 m_animOffset;
	float m_animScale;
};