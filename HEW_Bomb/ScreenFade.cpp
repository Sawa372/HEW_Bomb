#include "ScreenFade.h"
#include "Sprite.h"
#include <algorithm>
#include <cmath>

namespace
{
    // param0: xy = 中心(0.5, 0.5), z = 現在の円半径, w = 扇形の開き角(ラジアン 0..6.2831853)
    // param1: x = アスペクト比, y = 回転角度(spinAngle), z = エッジぼかし幅, w = 開く演出フラグ(1.0/0.0)
    struct IrisParamCB
    {
        DirectX::XMFLOAT4 param0;
        DirectX::XMFLOAT4 param1;
    };
}

ScreenFade::ScreenFade()
    : m_state(State::None)
    , m_radiusRatio(1.0f)
    , m_duration(0.45f)
    , m_spinAngle(0.0f)
{
}

void ScreenFade::Initialize()
{
    const char* irisPSCode = R"EOT(
struct PS_IN {
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
};
cbuffer IrisParam : register(b0) {
    float4 param0; // xy = center, z = radius, w = wedgeAngle
    float4 param1; // x = aspect, y = spinAngle, z = softness, w = isOpening
};

static const float PI = 3.14159265f;
static const float TWO_PI = 6.2831853f;

float4 main(PS_IN pin) : SV_TARGET {
    float2 center     = param0.xy;
    float  radius     = param0.z;
    float  wedgeAngle = param0.w;
    float  aspect     = param1.x;
    float  spinAngle  = param1.y;
    float  softness   = param1.z;
    float  isOpening  = param1.w;

    float2 diff = pin.uv - center;
    diff.x *= aspect;
    float dist = length(diff);

    // 円の外側は黒 (1.0)、内側は基本透明 (0.0)
    float circleMask = smoothstep(radius - softness, radius + softness, dist);

    if (isOpening > 0.5f)
    {
        // 中心からの角度を spinAngle で回転させ、0 .. TWO_PI に正規化
        float rawAngle = atan2(diff.y, diff.x) + spinAngle;
        float relAngle = fmod(rawAngle, TWO_PI);
        if (relAngle < 0.0f)
        {
            relAngle += TWO_PI;
        }

        // relAngle < wedgeAngle の扇形部分は開く（黒を消す＝0.0）、それ以外は黒 (1.0)
        float edgeSoft = max(softness * 4.0f, 0.02f);
        float wedgeClosed = smoothstep(wedgeAngle - edgeSoft, wedgeAngle + edgeSoft, relAngle);

        // 円の内側でも、まだ扇形が開ききっていない部分は黒で覆う
        float insideMask = (1.0f - circleMask) * wedgeClosed;
        float finalMask = saturate(circleMask + insideMask);
        return float4(0.0f, 0.0f, 0.0f, finalMask);
    }

    return float4(0.0f, 0.0f, 0.0f, circleMask);
}
)EOT";

    m_irisPS = std::make_shared<PixelShader>();
    m_irisPS->Compile(irisPSCode);
}

void ScreenFade::StartClose(float durationSec)
{
    if (!m_irisPS)
    {
        Initialize();
    }

    m_state = State::Closing;
    m_radiusRatio = 1.0f;
    m_spinAngle = 0.0f;
    m_duration = (durationSec > 0.0001f) ? durationSec : 0.0001f;
}

void ScreenFade::StartOpen(float durationSec)
{
    if (!m_irisPS)
    {
        Initialize();
    }

    m_state = State::Opening;
    m_radiusRatio = 0.0f;
    m_spinAngle = 0.0f;
    m_duration = (durationSec > 0.0001f) ? durationSec : 0.0001f;
}

void ScreenFade::Reset()
{
    m_state = State::None;
    m_radiusRatio = 1.0f;
    m_spinAngle = 0.0f;
}

void ScreenFade::Update(float deltaTime)
{
    if (deltaTime < 0.0f)
    {
        deltaTime = 0.0f;
    }

    if (m_state == State::Closing)
    {
        m_radiusRatio -= deltaTime / m_duration;
        if (m_radiusRatio <= 0.0f)
        {
            m_radiusRatio = 0.0f;
            m_state = State::Closed;
        }
    }
    else if (m_state == State::Opening)
    {
        m_radiusRatio += deltaTime / m_duration;
        // 扇形の切れ込みが回りながら開く速度
        m_spinAngle += deltaTime * 6.0f;

        if (m_radiusRatio >= 1.0f)
        {
            m_radiusRatio = 1.0f;
            m_state = State::None;
        }
    }
}

void ScreenFade::Draw(float screenWidth, float screenHeight) const
{
    if (m_state == State::None || !m_irisPS)
    {
        return;
    }

    const float aspect = (screenHeight > 0.0f) ? (screenWidth / screenHeight) : (16.0f / 9.0f);
    const float halfWNorm = 0.5f * aspect;
    const float halfHNorm = 0.5f;
    const float maxRadius = std::sqrt(halfWNorm * halfWNorm + halfHNorm * halfHNorm) + 0.15f;

    float easedRatio = m_radiusRatio;
    if (m_state == State::Closing)
    {
        easedRatio = m_radiusRatio * m_radiusRatio;
    }
    else if (m_state == State::Opening)
    {
        const float inv = 1.0f - m_radiusRatio;
        easedRatio = 1.0f - inv * inv;
    }

    const bool isOpening = (m_state == State::Opening);
    const float currentRadius = maxRadius * easedRatio;
    const float softness = (currentRadius > 0.001f) ? 0.006f : 0.0f;

    // 開く進行度（0..1）に合わせて扇形の開き角を 0 .. 2*PI + 余裕分 まで広げる
  // 開く進行度（0..1）に合わせて扇形の開き角を 0 .. 2*PI + 余裕分 まで広げる
    constexpr float kTwoPi = 6.2831853f;
    const float rawWedge = m_radiusRatio * 1.25f;
    const float wedgeProgress = (rawWedge < 1.0f) ? rawWedge : 1.0f;
    const float wedgeAngle = isOpening ? (kTwoPi * wedgeProgress + 0.25f) : kTwoPi;

    IrisParamCB cb = {};
    cb.param0 = DirectX::XMFLOAT4(0.5f, 0.5f, currentRadius, wedgeAngle);
    cb.param1 = DirectX::XMFLOAT4(aspect, m_spinAngle, softness, isOpening ? 1.0f : 0.0f);

    m_irisPS->WriteBuffer(0, &cb);

    Sprite::SetOffset(DirectX::XMFLOAT2(0.0f, 0.0f));
    Sprite::SetSize(DirectX::XMFLOAT2(screenWidth, screenHeight));
    Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 0.0f));
    Sprite::SetUVScale(DirectX::XMFLOAT2(1.0f, 1.0f));
    Sprite::SetColor(DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));
    Sprite::SetTexture(nullptr);
    Sprite::SetPixelShader(m_irisPS.get());

    Sprite::Draw();

    Sprite::SetPixelShader(nullptr);
}