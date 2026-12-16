#include "GridObjectManager.h"

#include "GridObject.h"

#include "Obstaclle.h"
#include "NetworkServer.h"
#include "Generator.h"
#include "Computer.h"
#include "Pillar.h"
#include "OilCan.h"
#include "Floor.h"
#include "Oil.h"
#include "Stage.h"

#include <utility>
#include <algorithm>

GridObjectManager::GridObjectManager()
    : m_hasSavedState(false)
{
}

GridObjectManager::~GridObjectManager()
{
    Clear();
}

// オブジェクトを生成して登録
bool GridObjectManager::CreateObject(
    GridObjectType type,
    const GridPosition& position)
{
    // 床と通常オブジェクトを別々に管理する
    if (type == GridObjectType::Floor)
    {
        // 同じ位置に床が存在する場合は登録しない
        if (GetFloorAt(position) != nullptr)
        {
            return false;
        }
    }
    else
    {
        // 同じ位置に通常オブジェクトが存在する場合は登録しない
        if (GetObjectAt(position) != nullptr)
        {
            return false;
        }
    }

    std::unique_ptr<GridObject> object;

    // オブジェクトの種類に応じて生成する
    switch (type)
    {
    case GridObjectType::Obstaclle:
        object.reset(new Obstaclle(position));
        break;

    case GridObjectType::NetworkServer:
        object.reset(new NetworkServer(position));
        break;

    case GridObjectType::Generator:
        object.reset(new Generator(position));
        break;

    case GridObjectType::Computer:
        object.reset(new Computer(position));
        break;

    case GridObjectType::Pillar:
        object.reset(new Pillar(position));
        break;

    case GridObjectType::OilCan:
        object.reset(new OilCan(position));
        break;

    case GridObjectType::Oil:
        object.reset(new Oil(position));
        break;

    case GridObjectType::Floor:
        object.reset(new Floor(position));
        break;

    case GridObjectType::Stage:
        object.reset(new Stage(position));
        break;

    
    default:
        return false;
    }

    // 生成したオブジェクトを登録
    m_objects.push_back(std::move(object));

    return true;
}

// 指定した位置のオブジェクトを取得
GridObject* GridObjectManager::GetObjectAt(
    const GridPosition& position)
{
    for (const std::unique_ptr<GridObject>& object : m_objects)
    {
        // 床は対象外
        if (object->GetType() == GridObjectType::Floor)
        {
            continue;
        }

        // オブジェクトの中心座標とサイズを取得
        const GridPosition& center = object->GetPosition();
        const DirectX::XMINT3& size = object->GetCollisionSize();

        // 不正なサイズは無視
        if (size.x <= 0 || size.y <= 0 || size.z <= 0)
        {
            continue;
        }

        // X・Zは中心基準、Yは下端基準
        // 回転後の最小オフセットを取得
        const GridPosition& minOffset =
            object->GetCollisionMinOffset();

        // 最小座標を計算
        int minX = center.GetX() + minOffset.GetX();
        int minY = center.GetY() + minOffset.GetY();
        int minZ = center.GetZ() + minOffset.GetZ();

        // 最大座標を計算
        int maxX = minX + size.x - 1;
        int maxY = minY + size.y - 1;
        int maxZ = minZ + size.z - 1;

        // 指定座標が占有範囲内なら取得
        if (position.GetX() >= minX &&
            position.GetX() <= maxX &&
            position.GetY() >= minY &&
            position.GetY() <= maxY &&
            position.GetZ() >= minZ &&
            position.GetZ() <= maxZ)
        {
            return object.get();
        }
    }

    return nullptr;
}

// 指定した位置のオブジェクトを取得（読み取り専用）
const GridObject* GridObjectManager::GetObjectAt(
    const GridPosition& position) const
{
    for (const std::unique_ptr<GridObject>& object : m_objects)
    {
        // 床は対象外
        if (object->GetType() == GridObjectType::Floor)
        {
            continue;
        }

        const GridPosition& center = object->GetPosition();
        const DirectX::XMINT3& size = object->GetCollisionSize();

        if (size.x <= 0 || size.y <= 0 || size.z <= 0)
        {
            continue;
        }

        // 回転後の最小オフセットを取得
        const GridPosition& minOffset =
            object->GetCollisionMinOffset();

        // 最小座標を計算
        int minX = center.GetX() + minOffset.GetX();
        int minY = center.GetY() + minOffset.GetY();
        int minZ = center.GetZ() + minOffset.GetZ();

        // 最大座標を計算
        int maxX = minX + size.x - 1;
        int maxY = minY + size.y - 1;
        int maxZ = minZ + size.z - 1;

        if (position.GetX() >= minX &&
            position.GetX() <= maxX &&
            position.GetY() >= minY &&
            position.GetY() <= maxY &&
            position.GetZ() >= minZ &&
            position.GetZ() <= maxZ)
        {
            return object.get();
        }
    }

    return nullptr;
}

// 管理しているオブジェクトの数を取得
int GridObjectManager::GetObjectCount() const
{
    return static_cast<int>(m_objects.size());
}

int GridObjectManager::GetObjectCountByType(GridObjectType type) const
{
    int count = 0;
    
    for (const std::unique_ptr<GridObject>& object : m_objects)
    {
        if (object == nullptr || object->IsDestroyed())
        {
            continue;
        }
        if (object->GetType() == type)
        {
            ++count;
        }
    }

    return count;
}

int GridObjectManager::GetGeneratorCount() const
{
    return GetObjectCountByType(GridObjectType::Generator);
}

int GridObjectManager::GetComputerCount() const
{
    return GetObjectCountByType(GridObjectType::Computer);
}

int GridObjectManager::GetNetworkServerCount() const
{
    return GetObjectCountByType(GridObjectType::NetworkServer);
}

int GridObjectManager::GetRemainingTargetCount() const
{
    return GetGeneratorCount()
        + GetComputerCount()
        + GetNetworkServerCount();
}

// 破壊されたオブジェクトを削除
void GridObjectManager::RemoveDestroyedObjects()
{
    m_objects.erase(
        std::remove_if(
            m_objects.begin(),
            m_objects.end(),
            [](const std::unique_ptr<GridObject>& object)
            {
                return object->IsDestroyed();
            }),
        m_objects.end()
    );
}


// 指定した位置の床オブジェクトを取得
GridObject* GridObjectManager::GetFloorAt(
    const GridPosition& position)
{
    for (const std::unique_ptr<GridObject>& object : m_objects)
    {
        if (object->GetPosition() == position &&
            object->GetType() == GridObjectType::Floor)
        {
            return object.get();
        }
    }

    return nullptr;
}

// 指定した位置の床オブジェクトを取得（読み取り専用）
const GridObject* GridObjectManager::GetFloorAt(
    const GridPosition& position) const
{
    for (const std::unique_ptr<GridObject>& object : m_objects)
    {
        if (object->GetPosition() == position &&
            object->GetType() == GridObjectType::Floor)
        {
            return object.get();
        }
    }

    return nullptr;
}

void GridObjectManager::ProcessExplosion(
    const std::vector<GridPosition>& positions)
{
    // 既に爆発処理を行ったオブジェクト
    std::vector<GridObject*> processedObjects;

    for (const GridPosition& position : positions)
    {
        //==========================================
        // 通常オブジェクト

        GridObject* object = GetObjectAt(position);

        if (object != nullptr)
        {
            // まだ処理していないオブジェクトだけ実行
            if (std::find(
                processedObjects.begin(),
                processedObjects.end(),
                object) == processedObjects.end())
            {
                processedObjects.push_back(object);
                object->OnExplosion();
            }
        }

        //==========================================
        // 床オブジェクト

        GridObject* floor = GetFloorAt(position);

        if (floor != nullptr)
        {
            // 床も重複して処理しない
            if (std::find(
                processedObjects.begin(),
                processedObjects.end(),
                floor) == processedObjects.end())
            {
                processedObjects.push_back(floor);
                floor->OnExplosion();
            }
        }
    }
}

// 全オブジェクトを解放
void GridObjectManager::Clear()
{
    m_objects.clear();
    DiscardUndoState();
}


//==================================================
// Undo用の状態を保存

bool GridObjectManager::SaveUndoState()
{
    // 古い保存データを削除
    m_savedObjects.clear();

    // 現在のオブジェクトを複製
    for (const std::unique_ptr<GridObject>& object : m_objects)
    {
        std::unique_ptr<GridObject> clone = object->Clone();

        if (clone == nullptr)
        {
            m_savedObjects.clear();
            m_hasSavedState = false;
            return false;
        }

        m_savedObjects.push_back(std::move(clone));
    }

    m_hasSavedState = true;

    return true;
}


//==================================================
// 保存した状態に戻す

bool GridObjectManager::RestoreUndoState()
{
    if (!m_hasSavedState)
    {
        return false;
    }

    // 現在のオブジェクトを保存時の状態に置き換える
    m_objects = std::move(m_savedObjects);

    m_savedObjects.clear();
    m_hasSavedState = false;

    return true;
}


//==================================================
// Undo用の保存データを破棄

void GridObjectManager::DiscardUndoState()
{
    m_savedObjects.clear();
    m_hasSavedState = false;
}