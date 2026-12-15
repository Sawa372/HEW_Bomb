#pragma once
#include "Camera.h"
#include "Input.h"
#include "Defines.h"

// デバッグ用のカメラ
class CameraDebug : public Camera
{
private:
	float m_radXZ;      // カメラの横移動
	float m_radY;       // カメラの縦移動
	float m_radius;     // カメラと注視点の距離
	float m_minRadX;	// 横回転の下限
	float m_maxRadX;	// 横回転の上限
	float m_minRadY;    // 縦回転の下限
	float m_maxRadY;    // 縦回転の上限
	float m_minRadius;  // カメラの最大ズームイン
	float m_maxRadius;  // カメラの最大ズームアウト

	// カメラシェイク用パラメータ
	float m_shakeTimer;     // 残り揺れ時間（秒）
	float m_shakeDuration;  // 揺れの総時間（秒）
	float m_shakeMagnitude; // 揺れの最大振幅

	// 縦移動用
	float m_targetLookY;
	float m_followSpeedY;

public:
	// コンストラクタ
	CameraDebug();

	// デストラクタ
	~CameraDebug();

	// 更新処理（deltaTime対応版を追加）
	void Update() final;
	void Update(float deltaTime);

	void SetTargetY(float y);

	// 揺れ開始（秒数, 強さ）
	void CameraShake(float duration = 0.25f, float magnitude = 0.35f);
};