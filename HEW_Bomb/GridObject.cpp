#include "GridObject.h"

#include <cmath>

GridObject::GridObject(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize)
    : m_position(position)
    , m_isDestroyed(false)
    , m_originalCollisionSize(collisionSize)
    , m_collisionSize(collisionSize)
    , m_rotation(0.0f, 0.0f, 0.0f)
{
}

GridObject::~GridObject()
{
}

const GridPosition& GridObject::GetPosition() const
{
    return m_position;
}

bool GridObject::IsDestroyed() const
{
    return m_isDestroyed;
}

void GridObject::Destroy()
{
    m_isDestroyed = true;
}

const DirectX::XMINT3& GridObject::GetCollisionSize() const
{
    return m_collisionSize;
}

// 指定した回転角度から当たり判定サイズを計算
bool GridObject::GetCollisionSizeForRotation(
    const DirectX::XMFLOAT3& rotation,
    DirectX::XMINT3& outSize
) const
{
    const float epsilon = 0.001f;

    // 変なサイズは使用できない
    if (m_originalCollisionSize.x <= 0 ||
        m_originalCollisionSize.y <= 0 ||
        m_originalCollisionSize.z <= 0)
    {
        return false;
    }

    // 有効な数値か確認
    if (!std::isfinite(rotation.x) ||
        !std::isfinite(rotation.y) ||
        !std::isfinite(rotation.z))
    {
        return false;
    }

    // X・Z軸の回転は今回は対象外
    // 360度単位の回転は0度として扱う
    float pitch = std::fmod(rotation.x, 360.0f);
    float roll = std::fmod(rotation.z, 360.0f);

    if (std::fabs(pitch) > epsilon ||
        std::fabs(roll) > epsilon)
    {
        return false;
    }

    // Y軸の角度を0～360度に正規化
    float yaw = std::fmod(rotation.y, 360.0f);

    if (yaw < 0.0f)
    {
        yaw += 360.0f;
    }

    // 90度単位の回転か確認
    float quarterTurns = std::round(yaw / 90.0f);

    if (std::fabs(yaw - quarterTurns * 90.0f) > epsilon)
    {
        return false;
    }

    int rotationCount =
        static_cast<int>(quarterTurns) % 4;

    // 元の当たり判定サイズをコピー
    outSize = m_originalCollisionSize;

    // 90度または270度ならXとZを入れ替える
    if (rotationCount % 2 != 0)
    {
        int temp = outSize.x;
        outSize.x = outSize.z;
        outSize.z = temp;
    }

    return true;
}

// 回転角度を取得
const DirectX::XMFLOAT3& GridObject::GetRotation() const
{
    return m_rotation;
}

// 回転角度を設定
void GridObject::SetRotation(
    const DirectX::XMFLOAT3& rotation)
{
    DirectX::XMINT3 newSize;

    // 指定角度での当たり判定サイズを計算
    if (!GetCollisionSizeForRotation(rotation, newSize))
    {
        return;
    }

    // 回転角度と当たり判定サイズを更新
    m_rotation = rotation;
    m_collisionSize = newSize;
}

// 回転させる
void GridObject::Rotate(float x, float y, float z)
{
    DirectX::XMFLOAT3 newRotation(
        m_rotation.x + x,
        m_rotation.y + y,
        m_rotation.z + z
    );

    SetRotation(newRotation);
}