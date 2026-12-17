#include "CameraDebug.h"
#include "controller.h"
#include <cstdlib> // rand()
#include <cmath>

CameraDebug::CameraDebug()
	:m_radXZ(DirectX::XMConvertToRadians(-45.0f))
	, m_radY(DirectX::XMConvertToRadians(15.0f))
	, m_radius(METER(8.0f))
	, m_minRadX(DirectX::XMConvertToRadians(-135.0f))
	, m_maxRadX(DirectX::XMConvertToRadians(45.0f))
	, m_minRadY(DirectX::XMConvertToRadians(10.0f))
	, m_maxRadY(DirectX::XMConvertToRadians(50.0f))
	, m_minRadius(METER(8.0f))
	, m_maxRadius(METER(12.0f))
	, m_shakeTimer(0.0f)
	, m_shakeDuration(0.0f)
	, m_shakeMagnitude(0.0f)
	, m_targetLookY(0.0f)
	, m_followSpeedY(6.0f)
{
	// 注視点：マップ中央
	m_look = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
	// カメラ位置：マップ中央から斜め上
	m_pos = DirectX::XMFLOAT3(0.0f, 28.0f, -28.0f);
	// カメラの上方向
	m_up = DirectX::XMFLOAT3(0.0f, 1.0f, 0.0f);
	// 初期画角
	m_fovy = DirectX::XMConvertToRadians(60.0f);
}

CameraDebug::~CameraDebug()
{
}

void CameraDebug::SetTargetY(float y)
{
	m_targetLookY = y;
}

void CameraDebug::CameraShake(float duration, float magnitude)
{
	if (duration <= 0.0f || magnitude <= 0.0f)
	{
		return;
	}

	m_shakeDuration = duration;
	m_shakeTimer = duration;
	m_shakeMagnitude = magnitude;
}

void CameraDebug::Update()
{
	// 既存互換用（60FPS想定）
	Update(1.0f / 60.0f);
}

void CameraDebug::Update(float deltaTime)
{
	if (deltaTime > 0.0f)
	{
		const float followSpeedY = 5.0f; // 小さいほど遅れて追従
		const float t = 1.0f - std::exp(-followSpeedY * deltaTime);
		m_look.y += (m_targetLookY - m_look.y) * t;
	}

	const float speed = METER(1.5f) / fFPS;

	if (IsKeyPress('D') || Controller::GetRightStickDirection() == StickRight) { m_radXZ += speed; }
	if (IsKeyPress('A') || Controller::GetRightStickDirection() == StickLeft) { m_radXZ -= speed; }
	if (IsKeyPress('W') || Controller::GetRightStickDirection() == StickUp) { m_radY += speed; }
	if (IsKeyPress('S') || Controller::GetRightStickDirection() == StickDown) { m_radY -= speed; }
	if ((IsKeyPress('A') && IsKeyPress('W')) || Controller::GetRightStickDirection() == StickUpLeft) { m_radXZ -= speed * 0.7; m_radY += speed * 0.7; }
	if ((IsKeyPress('W') && IsKeyPress('D')) || Controller::GetRightStickDirection() == StickUpRight) { m_radY += speed * 0.7; m_radXZ += speed * 0.7;}
	if ((IsKeyPress('D') && IsKeyPress('S')) || Controller::GetRightStickDirection() == StickDownRight) { m_radXZ += speed * 0.7; m_radY -= speed * 0.7;}
	if ((IsKeyPress('S') && IsKeyPress('A')) || Controller::GetRightStickDirection() == StickUpLeft) { m_radY -= speed * 0.7; m_radXZ -= speed * 0.7;}

	if (IsKeyPress('N'))
	{
		m_radius -= 0.1f;
	}
	if (IsKeyPress('M'))
	{
		m_radius += 0.1f;
	}

	//// 垂直方向の回転角度を制限
	//if (m_radY < m_minRadY) { m_radY = m_minRadY; }
	//else if (m_radY > m_maxRadY) { m_radY = m_maxRadY; }

	//// 水平方向の回転角度を制限
	//if (m_radXZ < m_minRadX) { m_radXZ = m_minRadX; }
	//else if (m_radXZ > m_maxRadX) { m_radXZ = m_maxRadX; }

	// カメラ距離を制限
	if (m_radius < m_minRadius) { m_radius = m_minRadius; }
	else if (m_radius > m_maxRadius) { m_radius = m_maxRadius; }

	// 基本のカメラ位置を計算
	m_pos.x = m_look.x + cos(m_radY) * sin(m_radXZ) * m_radius;
	m_pos.y = m_look.y + sin(m_radY) * m_radius;
	m_pos.z = m_look.z + cos(m_radY) * -cos(m_radXZ) * m_radius;

	// カメラシェイクの適用（残り時間に応じて減衰）
	if (m_shakeTimer > 0.0f && m_shakeDuration > 0.0f)
	{
		m_shakeTimer -= deltaTime;
		if (m_shakeTimer < 0.0f)
		{
			m_shakeTimer = 0.0f;
		}

		float ratio = m_shakeTimer / m_shakeDuration; // 1.0 -> 0.0
		float currentMag = m_shakeMagnitude * ratio;

		// -1.0f ～ +1.0f の乱数を生成
		float randX = (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)) * 2.0f - 1.0f;
		float randY = (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)) * 2.0f - 1.0f;
		float randZ = (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)) * 2.0f - 1.0f;

		m_pos.x += randX * currentMag;
		m_pos.y += randY * currentMag;
		m_pos.z += randZ * currentMag;
	}
}