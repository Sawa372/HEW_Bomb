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

public:
	// コンストラクタ
	CameraDebug();

	// デストラクタ
	~CameraDebug();

	// 更新処理
	void Update() final;

	void SetTargetY(float y);
};