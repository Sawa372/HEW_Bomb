#include "GridObject.h"

#include <cmath>

GridObject::GridObject(
    const GridPosition& position,
    const DirectX::XMINT3& collisionSize)
    : m_position(position)
    , m_isDestroyed(false)
    , m_originalCollisionSize(collisionSize)
    , m_collisionSize(collisionSize)
    , m_collisionMinOffset(
        collisionSize.x > 0 ? -((collisionSize.x - 1) / 2) : 0,
        0,
        collisionSize.z > 0 ? -((collisionSize.z - 1) / 2) : 0
    )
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


// 指定角度での当たり判定範囲を取得
bool GridObject::GetCollisionBoundsForRotation(
    const DirectX::XMFLOAT3& rotation,
    GridPosition& outMinOffset,
    GridPosition& outMaxOffset
) const
{
    const float epsilon = 0.001f;

    // サイズ確認
    if (m_originalCollisionSize.x <= 0 ||
        m_originalCollisionSize.y <= 0 ||
        m_originalCollisionSize.z <= 0)
    {
        return false;
    }

    // 回転角度が正常か確認
    if (!std::isfinite(rotation.x) ||
        !std::isfinite(rotation.y) ||
        !std::isfinite(rotation.z))
    {
        return false;
    }

    // X・Z軸の回転は対象外
    float pitch = std::fmod(rotation.x, 360.0f);
    float roll = std::fmod(rotation.z, 360.0f);

    if (std::fabs(pitch) > epsilon ||
        std::fabs(roll) > epsilon)
    {
        return false;
    }

    // Y軸の角度を0～360度にする
    float yaw = std::fmod(rotation.y, 360.0f);

    if (yaw < 0.0f)
    {
        yaw += 360.0f;
    }

    // 90度単位か確認
    float quarterTurns = std::round(yaw / 90.0f);

    if (std::fabs(yaw - quarterTurns * 90.0f) > epsilon)
    {
        return false;
    }

    int rotationCount =
        static_cast<int>(quarterTurns) % 4;

    //==========================================
    // 回転前の占有範囲を取得

    int minX = -((m_originalCollisionSize.x - 1) / 2);
    int maxX = minX + m_originalCollisionSize.x - 1;

    int minZ = -((m_originalCollisionSize.z - 1) / 2);
    int maxZ = minZ + m_originalCollisionSize.z - 1;

    int rotatedMinX = 0;
    int rotatedMaxX = 0;
    int rotatedMinZ = 0;
    int rotatedMaxZ = 0;

    //==========================================
    // 回転方向に応じて範囲を変換

    switch (rotationCount)
    {
    case 0:
        // 0度
        rotatedMinX = minX;
        rotatedMaxX = maxX;
        rotatedMinZ = minZ;
        rotatedMaxZ = maxZ;
        break;

    case 1:
        // 90度
        // X' = Z
        // Z' = -X
        rotatedMinX = minZ;
        rotatedMaxX = maxZ;
        rotatedMinZ = -maxX;
        rotatedMaxZ = -minX;
        break;

    case 2:
        // 180度
        rotatedMinX = -maxX;
        rotatedMaxX = -minX;
        rotatedMinZ = -maxZ;
        rotatedMaxZ = -minZ;
        break;

    case 3:
        // 270度
        // X' = -Z
        // Z' = X
        rotatedMinX = -maxZ;
        rotatedMaxX = -minZ;
        rotatedMinZ = minX;
        rotatedMaxZ = maxX;
        break;
    }

    //==========================================
    // 最小・最大オフセットを保存

    outMinOffset.Set(
        rotatedMinX,
        0,
        rotatedMinZ
    );

    outMaxOffset.Set(
        rotatedMaxX,
        m_originalCollisionSize.y - 1,
        rotatedMaxZ
    );

    return true;
}

// 指定した回転角度から当たり判定サイズを計算
bool GridObject::GetCollisionSizeForRotation(
    const DirectX::XMFLOAT3& rotation,
    DirectX::XMINT3& outSize
) const
{
    GridPosition minOffset;
    GridPosition maxOffset;

    if (!GetCollisionBoundsForRotation(
        rotation,
        minOffset,
        maxOffset))
    {
        return false;
    }

    outSize.x = maxOffset.GetX() - minOffset.GetX() + 1;
    outSize.y = maxOffset.GetY() - minOffset.GetY() + 1;
    outSize.z = maxOffset.GetZ() - minOffset.GetZ() + 1;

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
    GridPosition minOffset;
    GridPosition maxOffset;

    // 回転後の範囲を計算
    if (!GetCollisionBoundsForRotation(
        rotation,
        minOffset,
        maxOffset))
    {
        return;
    }

    // 回転後のサイズを計算
    m_collisionSize = DirectX::XMINT3(
        maxOffset.GetX() - minOffset.GetX() + 1,
        maxOffset.GetY() - minOffset.GetY() + 1,
        maxOffset.GetZ() - minOffset.GetZ() + 1
    );

    // 回転後の最小オフセットを保存
    m_collisionMinOffset = minOffset;

    // 回転角度を保存
    m_rotation = rotation;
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

// 回転後の当たり判定の最小オフセットを取得
const GridPosition& GridObject::GetCollisionMinOffset() const
{
    return m_collisionMinOffset;
}