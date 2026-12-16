#include "Explosion.h"
#include "GridManager.h"
#include "GridCell.h"

#include <cmath>
#include <algorithm>
#include <cstdlib>

namespace
{
    // 爆発の基準位置から対象位置までの間に壁があるか確認
    bool IsBlockedByObstaclle(
        const GridManager& grid,
        const GridPosition& start,
        const GridPosition& end)
    {
        // 基準位置から対象位置までの距離
        int dx = end.GetX() - start.GetX();
        int dy = end.GetY() - start.GetY();
        int dz = end.GetZ() - start.GetZ();

        // 最も長い方向を基準に調査する
        int steps = (std::max)(
            std::abs(dx),
            (std::max)(std::abs(dy), std::abs(dz))
            );

        // 隣接マスなら途中に壁はない
        if (steps <= 1)
        {
            return false;
        }

        // 基準位置から対象位置まで調査
        for (int i = 1; i < steps; ++i)
        {
            float t = static_cast<float>(i) / steps;

            // 直線上のグリッド座標を計算
            GridPosition checkPosition(
                start.GetX() + static_cast<int>(std::round(dx * t)),
                start.GetY() + static_cast<int>(std::round(dy * t)),
                start.GetZ() + static_cast<int>(std::round(dz * t))
            );

            // 基準位置と対象位置は調査しない
            if (checkPosition == start ||
                checkPosition == end)
            {
                continue;
            }

            const GridCell* cell =
                grid.GetCell(checkPosition);

            // 途中に壁があれば爆風を遮る
            if (cell != nullptr && cell->IsObstaclle())
            {
                return true;
            }
        }

        return false;
    }
}

// コンストラクタ
Explosion::Explosion()
    : m_type(BombType::None)
    , m_anchor(0, 0, 0)
    , m_rotation(0.0f, 0.0f, 0.0f)
    , m_size(1, 1, 1)
{
}

// デストラクタ
Explosion::~Explosion()
{
}

// 爆発の種類と爆発範囲を設定する
void Explosion::SetType(BombType type)
{
    m_type = type;

    // X = 横、Z = 縦、Y = 高さ
    switch (m_type)
    {
    case BombType::Cube:
        // 立方体爆弾：3 × 3 × 3
        m_size = DirectX::XMINT3(3, 3, 3);
        break;

    case BombType::InvertedPyramid:
        // 四角錐：5 × 5 × 5
        m_size = DirectX::XMINT3(5, 6, 5);
        break;

    case BombType::Circle:
        // 円爆弾：3 × 3 × 1
        m_size = DirectX::XMINT3(3, 1, 3);
        break;

    case BombType::WideCube:
        // 長方形爆弾：5 × 1 × 1
        m_size = DirectX::XMINT3(5, 1, 1);
        break;

    case BombType::VShape:
        // V爆弾：横3 × 高さ3 × 奥行き1
        m_size = DirectX::XMINT3(3, 3, 1);
        break;

    case BombType::Cylinder:
        // 円柱爆弾：3 × 2 × 7
        m_size = DirectX::XMINT3(3, 7, 2);
        break;

    case BombType::Cross:
        // 十字爆弾：3 × 1 × 3
        m_size = DirectX::XMINT3(3, 3, 1);
        break;

    default:
        m_size = DirectX::XMINT3(1, 1, 1);
        break;
    }
}

BombType Explosion::GetType() const
{
    return m_type;
}

// 爆発の基準位置
void Explosion::SetAnchor(const GridPosition& anchor)
{
    m_anchor = anchor;
}

const GridPosition& Explosion::GetAnchor() const
{
    return m_anchor;
}

// 回転角度
void Explosion::SetRotation(
    const DirectX::XMFLOAT3& rotation)
{
    m_rotation = rotation;
}

const DirectX::XMFLOAT3& Explosion::GetRotation() const
{
    return m_rotation;
}

// 爆発範囲のマス数
bool Explosion::SetSize(int x, int y, int z)
{
    if (x <= 0 || y <= 0 || z <= 0)
    {
        return false;
    }

    m_size = DirectX::XMINT3(x, y, z);

    return true;
}

const DirectX::XMINT3& Explosion::GetSize() const
{
    return m_size;
}

// 爆発範囲内か判定する
bool Explosion::IsInsideShape(
    const DirectX::XMFLOAT3& localPosition) const
{
    // グリッドのマス単位に変換
    const int x = static_cast<int>(std::lround(localPosition.x));
    const int y = static_cast<int>(std::lround(localPosition.y));
    const int z = static_cast<int>(std::lround(localPosition.z));

    const float epsilon = 0.0001f;

    switch (m_type)
    {
        // 立方体爆弾
        // 3 × 3 × 3
        // 底面の中央から上方向へ広がる

    case BombType::Cube:
    {
        const int halfX = m_size.x / 2;
        const int halfZ = m_size.z / 2;

        return
            x >= -halfX && x <= halfX &&
            y >= 0 && y < m_size.y &&
            z >= -halfZ && z <= halfZ;
    }

    // 四角錐
    // 5 × 5 × 5
    // 下の頂点から上方向へ広がる

    case BombType::InvertedPyramid:
    {
        if (y < 0 || y >= m_size.y)
        {
            return false;
        }

        // 高さに応じて断面を広げる
        const float maxRadius =
            static_cast<float>((m_size.x - 1) / 2);

        const float progress =
            static_cast<float>(y) /
            static_cast<float>(m_size.y - 1);

        const float radius = maxRadius * progress;

        // 現在の高さの四角形に入っているか
        const bool insideX =
            std::fabs(static_cast<float>(x)) <=
            radius + 0.5f + epsilon;

        const bool insideZ =
            std::fabs(static_cast<float>(z)) <=
            radius + 0.5f + epsilon;

        return insideX && insideZ;
    }

    // 円爆弾
    // 3 × 3 × 1
    // 中央を基準とした円形の平面

    case BombType::Circle:
    {
        if (y != 0)
        {
            return false;
        }

        const float radius =
            static_cast<float>(m_size.x) * 0.5f;

        const float distanceSquared =
            static_cast<float>(x * x + z * z);

        return distanceSquared <=
            radius * radius + epsilon;
    }

    // 長方形爆弾
    // 5 × 1 × 1
    // 設置位置からX方向へ5マス

    case BombType::WideCube:
    {
        return
            x >= 0 && x < m_size.x &&
            y == 0 &&
            z == 0;
    }

    // V爆弾
    // 横3 × 高さ3 × 奥行き1
    // 設置位置から上方向に左右へ広がる

    case BombType::VShape:
    {
        // 奥行き方向は1マスだけ
        if (z != 0 ||
            y < 0 || y >= m_size.y)
        {
            return false;
        }

        // 最下段：中央の1マス
        if (y == 0)
        {
            return x == 0;
        }

        // それより上：左右の2マス
        return x == -1 || x == 1;
    }

    // 円柱爆弾
    // 3 × 2 × 7
    // 底面から上方向へ伸びる

    case BombType::Cylinder:
    {
        if (y < 0 || y >= m_size.y)
        {
            return false;
        }

        // 横3マス、縦2マスの楕円断面
        // 偶数サイズの縦方向は0～1で配置
        const float centerX = 0.0f;
        const float centerZ =
            static_cast<float>(m_size.z - 1) * 0.5f;

        const float radiusX =
            static_cast<float>(m_size.x) * 0.5f;

        const float radiusZ =
            static_cast<float>(m_size.z) * 0.5f;

        const float dx =
            (static_cast<float>(x) - centerX) / radiusX;

        const float dz =
            (static_cast<float>(z) - centerZ) / radiusZ;

        return dx * dx + dz * dz <= 1.0f + epsilon;
    }

    // 十字爆弾
    // 3 × 1 × 3
    // 底から上方向へ伸び、途中で左右に広がる

    case BombType::Cross:
    {
        if (z != 0 ||
            y < 0 || y >= m_size.y)
        {
            return false;
        }

        // 縦方向の中心部分
        const bool centerColumn = (x == 0);

        // 中央の段で左右に広がる
        const bool horizontalBar =
            y == 1 &&
            x >= -1 && x <= 1;

        return centerColumn || horizontalBar;
    }

    default:
        return false;
    }
}

// 爆発範囲内のグリッド座標を取得する
std::vector<GridPosition> Explosion::GetAffectedPositions(
    const GridManager& grid) const
{
    std::vector<GridPosition> positions;

    const std::vector<GridCell>& cells =
        grid.GetCells();

    // 度数法からラジアンに変換
    float pitch = DirectX::XMConvertToRadians(
        m_rotation.x);

    float yaw = DirectX::XMConvertToRadians(
        m_rotation.y);

    float roll = DirectX::XMConvertToRadians(
        m_rotation.z);

    // 回転行列
    DirectX::XMMATRIX rotationMatrix =
        DirectX::XMMatrixRotationRollPitchYaw(
            pitch, yaw, roll);

    // 逆回転行列
    DirectX::XMMATRIX inverseRotation =
        DirectX::XMMatrixTranspose(rotationMatrix);

    for (const GridCell& cell : cells)
    {
        const GridPosition& position =
            cell.GetPosition();

        // 基準位置からのグリッド座標の差
        float dx = static_cast<float>(
            position.GetX() - m_anchor.GetX());

        float dy = static_cast<float>(
            position.GetY() - m_anchor.GetY());

        float dz = static_cast<float>(
            position.GetZ() - m_anchor.GetZ());

        // ローカル座標に変換
        DirectX::XMVECTOR offset =
            DirectX::XMVectorSet(dx, dy, dz, 0.0f);

        DirectX::XMVECTOR local =
            DirectX::XMVector3TransformNormal(
                offset, inverseRotation);

        DirectX::XMFLOAT3 localPosition;

        DirectX::XMStoreFloat3(
            &localPosition, local);

        // 爆発範囲内か確認
        if (IsInsideShape(localPosition))
        {
            // 途中に壁がある場合は爆発範囲から除外
            if (IsBlockedByObstaclle(
                grid,
                m_anchor,
                position))
            {
                continue;
            }

            // 爆発範囲に登録
            positions.push_back(position);
        }
    }

    return positions;
}