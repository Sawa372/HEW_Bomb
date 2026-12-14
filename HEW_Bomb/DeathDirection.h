#pragma once
#include "Texture.h"

class DeathDirection
{
public:
	DeathDirection();
	~DeathDirection();
	void Update(float deltaTime);
	void Draw();
	void Start(float duration = 2.0f);
	bool IsActive() const;


private:
	Texture* m_pDeathDirectionTex;
	float m_timer;
	bool m_isActive;
};