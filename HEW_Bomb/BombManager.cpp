#include "BombManager.h"
#include "GridManager.h"
#include "BombInventory.h"

#include <algorithm>
#include <utility>

// コンストラクタ
BombManager::BombManager()
    : m_hasSavedState(false)
    , m_stepDelay(0.15f)
    , m_delayTimer(0.0f)
    , m_isDetonating(false)
{
}

// デストラクタ
BombManager::~BombManager()
{
    // Bombのメモリを解放する
    // グリッドとの同期解除はClear(GridManager&)で行う
    m_bombs.clear();
}

//==================================================
//// 回転を指定せずに爆弾を設置する
//// 従来の呼び出し方との互換性を維持する
//
//bool BombManager::AddBomb(
//    const GridPosition& position,
//    GridManager& grid,
//    BombInventory& inventory)
//{
//    return AddBomb(
//        position,
//        DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f),
//        grid,
//        inventory
//    );
//}

//==================================================
// 回転を指定して爆弾を設置する

bool BombManager::AddBomb(
    const GridPosition& position,
    const DirectX::XMFLOAT3& rotation,
    GridManager& grid,
    BombInventory& inventory)
{
    // 使用可能な爆弾が選択されているか
    if (!inventory.HasSelectedBomb())
    {
        return false;
    }

    // 選択中の爆弾の種類を取得
    BombType type = inventory.GetSelectedType();

    // 同じ位置に爆弾がある場合は設置しない
    if (HasBombAt(position))
    {
        return false;
    }

    // Bombを生成
    std::unique_ptr<Bomb> bomb(
        new Bomb(type, position)
    );

    // 爆弾の回転を設定
    bomb->SetRotation(rotation);

    // 管理リストに登録
    m_bombs.push_back(std::move(bomb));

    // グリッドに設置
    if (!m_bombs.back()->PlaceOnGrid(grid))
    {
        m_bombs.pop_back();
        return false;
    }

    // 所持数を1つ消費
    if (!inventory.UseSelectedBomb())
    {
        // 消費に失敗した場合は設置を取り消す
        m_bombs.back()->RemoveFromGrid(grid);
        m_bombs.pop_back();

        return false;
    }

    return true;
}// 指定位置の爆弾を取得する
Bomb* BombManager::GetBombAt(
    const GridPosition& position)
{
    for (const std::unique_ptr<Bomb>& bomb : m_bombs)
    {
        if (bomb->GetPosition() == position)
        {
            return bomb.get();
        }
    }

    return nullptr;
}

// 指定位置の爆弾を取得する（const版）
const Bomb* BombManager::GetBombAt(
    const GridPosition& position) const
{
    for (const std::unique_ptr<Bomb>& bomb : m_bombs)
    {
        if (bomb->GetPosition() == position)
        {
            return bomb.get();
        }
    }

    return nullptr;
}

// 指定位置に爆弾があるか
bool BombManager::HasBombAt(
    const GridPosition& position) const
{
    return GetBombAt(position) != nullptr;
}

// 指定位置の爆弾を回収して削除する
bool BombManager::RemoveBombAt(
    const GridPosition& position,
    GridManager& grid,
    BombInventory& inventory)
{
    for (auto it = m_bombs.begin();
        it != m_bombs.end();
        ++it)
    {
        if ((*it)->GetPosition() == position)
        {
            // 爆発済みの爆弾は回収できない
            if ((*it)->IsExploded())
            {
                return false;
            }

            BombType type = (*it)->GetType();

            // グリッドから爆弾を回収
            if (!(*it)->RemoveFromGrid(grid))
            {
                return false;
            }

            // インベントリに所持数を戻す
            if (!inventory.AddCount(type))
            {
                // 所持数を戻せなかった場合は設置状態に戻す
                (*it)->PlaceOnGrid(grid);
                return false;
            }

            // 管理リストから削除
            m_bombs.erase(it);

            return true;
        }
    }

    return false;
}
// 爆発済みの爆弾を削除する
void BombManager::RemoveExplodedBombs(
    GridManager& grid)
{
    auto it = m_bombs.begin();

    while (it != m_bombs.end())
    {
        if ((*it)->IsExploded())
        {
            // 設置中ならグリッドから解除
            if ((*it)->IsPlaced())
            {
                if (!(*it)->RemoveFromGrid(grid))
                {
                    ++it;
                    continue;
                }
            }

            // 管理リストから削除
            it = m_bombs.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

// すべての爆弾を回収して削除する
void BombManager::Clear(GridManager& grid)
{
    for (const std::unique_ptr<Bomb>& bomb : m_bombs)
    {
        if (bomb->IsPlaced())
        {
            bomb->RemoveFromGrid(grid);
        }
    }

    m_bombs.clear();

    DiscardUndoState();
}

// 登録されている爆弾の数
int BombManager::GetBombCount() const
{
    return static_cast<int>(m_bombs.size());
}

//==================================================
// Undo用の状態を保存

bool BombManager::SaveUndoState()
{
    // 古い保存データを削除
    m_savedBombs.clear();

    // 現在の爆弾をすべてコピー
    for (const std::unique_ptr<Bomb>& bomb : m_bombs)
    {
        m_savedBombs.push_back(*bomb);
    }

    m_hasSavedState = true;

    return true;
}



// 保存した状態に戻す

bool BombManager::RestoreUndoState()
{
    if (!m_hasSavedState)
    {
        return false;
    }

    // 復元用の爆弾リストを作成
    std::vector<std::unique_ptr<Bomb>> restoredBombs;

    for (const Bomb& bomb : m_savedBombs)
    {
        restoredBombs.push_back(
            std::unique_ptr<Bomb>(new Bomb(bomb))
        );
    }

    // 現在の爆弾を保存時の状態に置き換える
    m_bombs = std::move(restoredBombs);

    //==============================================
    // 連鎖爆発の予約・タイマーをリセット

    ResetDetonationQueue();

    //==============================================

    // 保存データを破棄
    DiscardUndoState();

    return true;
}

//==================================================
// Undo用の保存データを破棄

void BombManager::DiscardUndoState()
{
    m_savedBombs.clear();
    m_hasSavedState = false;
}

bool BombManager::StartDetonation(
    GridManager& grid,
    float stepDelay,
    const std::vector<GridPosition>* pSpotPositions,
    std::vector<GridPosition>* outFirstExplodedPositions)
{
    if (outFirstExplodedPositions != nullptr)
    {
        outFirstExplodedPositions->clear();
    }

    if (m_isDetonating)
    {
        return false;
    }

    ResetDetonationQueue();
    m_stepDelay = (stepDelay >= 0.0f) ? stepDelay : 0.0f;

    // 起爆スポットが指定されている場合はスポット上の設置済み・未爆発爆弾を登録
    if (pSpotPositions != nullptr && !pSpotPositions->empty())
    {
        for (const GridPosition& pos : *pSpotPositions)
        {
            const Bomb* bomb = GetBombAt(pos);
            if (bomb != nullptr && bomb->IsPlaced() && !bomb->IsExploded())
            {
                EnqueuePositionIfUnique(pos);
            }
        }
    }
    else
    {
        // スポット指定がない場合は最初の設置済み・未爆発爆弾を起点にする
        for (const std::unique_ptr<Bomb>& bomb : m_bombs)
        {
            if (bomb->IsPlaced() && !bomb->IsExploded())
            {
                EnqueuePositionIfUnique(bomb->GetPosition());
                break;
            }
        }
    }

    if (m_detonationQueue.empty())
    {
        return false;
    }

    m_isDetonating = true;

    // 先頭の1個を即座に起爆する
    bool detonatedAny = false;
    while (!m_detonationQueue.empty())
    {
        GridPosition firstPos = m_detonationQueue.front();
        m_detonationQueue.pop_front();

        Bomb* firstBomb = GetBombAt(firstPos);
        if (firstBomb != nullptr && firstBomb->IsPlaced() && !firstBomb->IsExploded())
        {
            DetonateSingleBomb(firstBomb, grid, outFirstExplodedPositions);
            detonatedAny = true;
            break;
        }
    }

    if (!detonatedAny)
    {
        FinishDetonation(grid);
        return false;
    }

    // 待機キューに後続の爆弾が残っていればディレイタイマーを開始、なければ終了
    if (!m_detonationQueue.empty())
    {
        m_delayTimer = m_stepDelay;
    }
    else
    {
        FinishDetonation(grid);
    }

    return true;
}

//void BombManager::StartDetonation(const GridManager& grid, float stepDelay)
//{
//    if (m_isDetonating)
//    {
//        return;
//    }
//
//    ResetDetonationQueue();
//    m_stepDelay = stepDelay;
//
//    for (const std::unique_ptr<Bomb>& bomb : m_bombs)
//    {
//        if (bomb->IsPlaced() && !bomb->IsExploded())
//        {
//            m_detonationQueue.push_back(bomb->GetPosition());
//
//            break;
//        }
//    }
//
//    if (m_detonationQueue.empty())
//    {
//        return;
//    }
//
//    m_isDetonating = true;
//
//    // 
//    GridPosition firstPos = m_detonationQueue.front();
//    m_detonationQueue.pop_front();
//
//    Bomb* firstBomb = GetBombAt(firstPos);
//    if (firstBomb != nullptr)
//    {
//        DetonateSingleBomb(firstBomb, grid);
//    }
//
//    //
//    if (!m_detonationQueue.empty())
//    {
//        m_delayTimer = m_stepDelay;
//    }
//    else
//    {
//        m_isDetonating = false;
//    }
//}

void BombManager::Update(
    float dt,
    GridManager& grid,
    std::vector<GridPosition>* outExplodedPositions)
{
    if (outExplodedPositions != nullptr)
    {
        outExplodedPositions->clear();
    }

    if (!m_isDetonating)
    {
        return;
    }

    if (m_detonationQueue.empty())
    {
        FinishDetonation(grid);
        return;
    }

    // ディレイタイマーを減算
    m_delayTimer -= dt;
    if (m_delayTimer > 0.0f)
    {
        return;
    }

    // キューから有効な爆弾を1個だけ取り出して起爆する
    while (!m_detonationQueue.empty())
    {
        GridPosition nextPos = m_detonationQueue.front();
        m_detonationQueue.pop_front();

        Bomb* nextBomb = GetBombAt(nextPos);
        if (nextBomb != nullptr && nextBomb->IsPlaced() && !nextBomb->IsExploded())
        {
            DetonateSingleBomb(nextBomb, grid, outExplodedPositions);
            break;
        }
    }

    // まだ後続があればタイマー再設定、なければ爆発済み爆弾を削除して終了
    if (!m_detonationQueue.empty())
    {
        m_delayTimer = m_stepDelay;
    }
    else
    {
        FinishDetonation(grid);
    }
}

//==================================================
// 連鎖爆発中かどうか
bool BombManager::IsDetonating() const
{
    return m_isDetonating;
}


//==================================================
// 外部から取得した爆発範囲内の爆弾を連鎖キューに追加

void BombManager::EnqueueChainBombs(
    const std::vector<GridPosition>& positions)
{
    // 登録前のキュー状態を保存
    const bool wasQueueEmpty = m_detonationQueue.empty();

    bool addedBomb = false;

    for (const GridPosition& position : positions)
    {
        // 指定位置の爆弾を取得
        Bomb* bomb = GetBombAt(position);

        if (bomb == nullptr)
            continue;

        // 設置されていない爆弾は無視
        if (!bomb->IsPlaced())
            continue;

        // 既に爆発した爆弾は無視
        if (bomb->IsExploded())
            continue;

        // キューに追加する前の個数
        size_t previousSize = m_detonationQueue.size();

        // 重複しないように追加
        EnqueuePositionIfUnique(position);

        // 新しく追加されたか確認
        if (m_detonationQueue.size() > previousSize)
        {
            addedBomb = true;
        }
    }

    // 新しい爆弾がなければ終了
    if (!addedBomb)
        return;

    // キューが停止していた場合は時間差連鎖を再開
    if (!m_isDetonating || wasQueueEmpty)
    {
        m_delayTimer = m_stepDelay;
    }

    m_isDetonating = true;
}


//==================================================
// 連鎖爆発の待機キュー・タイマーをリセットする
void BombManager::ResetDetonationQueue()
{
    m_detonationQueue.clear();
    m_delayTimer = 0.0f;
    m_isDetonating = false;
}

//==================================================
// 指定爆弾を1個起爆し、範囲内の未爆発爆弾をキュー末尾へ追加する
void BombManager::DetonateSingleBomb(
    Bomb* targetBomb,
    const GridManager& grid,
    std::vector<GridPosition>* outExplodedPositions)
{
    if (targetBomb == nullptr)
    {
        return;
    }

    if (!targetBomb->TryExplode())
    {
        return;
    }

    std::vector<GridPosition> affectedPositions =
        targetBomb->GetAffectedPositions(grid);

    // 今回爆発した範囲を呼び出し元へ返す
    if (outExplodedPositions != nullptr)
    {
        for (const GridPosition& pos : affectedPositions)
        {
            auto it = std::find(
                outExplodedPositions->begin(),
                outExplodedPositions->end(),
                pos
            );
            if (it == outExplodedPositions->end())
            {
                outExplodedPositions->push_back(pos);
            }
        }
    }

    // 爆発範囲内の設置済み・未爆発爆弾をキュー末尾へ追加
    for (const GridPosition& pos : affectedPositions)
    {
        Bomb* otherBomb = GetBombAt(pos);
        if (otherBomb == nullptr || otherBomb == targetBomb)
        {
            continue;
        }
        if (!otherBomb->IsPlaced() || otherBomb->IsExploded())
        {
            continue;
        }

        EnqueuePositionIfUnique(pos);
    }

    //今爆発したこの爆弾自身をグリッド＆管理リストから即座に削除
    // （範囲内オブジェクトの破壊 ProcessExplosion と同じタイミングで消えるようにする）
    GridManager& mutableGrid = const_cast<GridManager&>(grid);
    if (targetBomb->IsPlaced())
    {
        targetBomb->RemoveFromGrid(mutableGrid);
    }

    for (auto it = m_bombs.begin(); it != m_bombs.end(); ++it)
    {
        if (it->get() == targetBomb)
        {
            m_bombs.erase(it);
            break;
        }
    }
}

//==================================================
// キューに重複なく座標を追加する
void BombManager::EnqueuePositionIfUnique(const GridPosition& pos)
{
    auto it = std::find(
        m_detonationQueue.begin(),
        m_detonationQueue.end(),
        pos
    );

    if (it == m_detonationQueue.end())
    {
        m_detonationQueue.push_back(pos);
    }
}

//==================================================
// 連鎖爆発の終了処理
void BombManager::FinishDetonation(GridManager& grid)
{
    // 万が一残っている爆発済み爆弾があれば念のため掃除
    RemoveExplodedBombs(grid);
    m_detonationQueue.clear();
    m_delayTimer = 0.0f;
    m_isDetonating = false;
}