#include "Effect.h"
#include <Windows.h>

Effect::Effect()
{
}

Effect::~Effect()
{
    Clear();
}

bool Effect::Initialize()
{
    Clear();

    if (!m_effectManager.Initialize())
    {
        MessageBoxA(nullptr,"EffectManagerの初期化に失敗しました","Error",MB_OK);
        return false;
    }

    // 必要なエフェクトをここで一括読み込み
    if (!m_effectManager.Load("Bomef.efkefc", u"Assets/Effect/Bomef.efkefc"))
    {
        MessageBoxA(nullptr,"Bomef.efkefc の読み込みに失敗しました","Error",MB_OK);
        Clear();
        return false;
    }

    // 必要なエフェクトをここで一括読み込み
    if (!m_effectManager.Load("Laser01.efkefc", u"Assets/Effect/Laser01.efkefc"))
    {
        MessageBoxA(nullptr, "Laser01.efkefc の読み込みに失敗しました", "Error", MB_OK);
        Clear();
        return false;
    }

    return true;
}

void Effect::Clear()
{
    m_effectManager.Finalize();
}

Effekseer::Handle Effect::Play(
    const std::string& effectKey,
    float x,
    float y,
    float z)
{
    return m_effectManager.Play(effectKey, x, y, z);
}

void Effect::SetTransform(
    Effekseer::Handle handle,
    const DirectX::XMFLOAT3& pos,
    const DirectX::XMFLOAT3& rot,
    const DirectX::XMFLOAT3& scale)
{
    m_effectManager.SetTransform(handle, pos, rot, scale);
}

void Effect::Update()
{
    m_effectManager.Update();
}

void Effect::Draw(
    const DirectX::XMFLOAT3& camPos,
    const DirectX::XMFLOAT3& camLook,
    float fovy,
    float aspect,
    float nearZ,
    float farZ)
{
    m_effectManager.Draw(
        camPos,
        camLook,
        fovy,
        aspect,
        nearZ,
        farZ
    );
}