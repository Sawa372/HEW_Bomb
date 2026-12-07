#include "Player.h"

#include "Map.h"
#include "GridManager.h"
#include "GridCollision.h"
#include "BombInventory.h"
#include "BombType.h"
#include "Explosion.h"
#include "controller.h"

#include <Windows.h>
#include <SDL3/SDL.h>


//==================================================
// コンストラクタ

Player::Player()
    : m_playerDirection{false, false, true, false}
    , m_playerPos(0, 0, 0)
    , m_nLife(3)
    , m_startPos(0, 0, 0)
    , m_isKeyReleased(true)
    , m_bombPlacementPosition(0, 0, 0)
    , m_bombPlacementRotation(0.0f, 0.0f, 0.0f)
    , m_isPlaceRetrieveKeyReleased(true)
    , m_isPlaceRetrieveHolding(false)
    , m_placeRetrieveExecuted(false)
    , m_selectedBombIndex(0)
    , m_isBombNextKeyReleased(true)
    , m_isBombPreviousKeyReleased(true)
    , m_isRotateXKeyReleased(true)
    , m_isRotateYKeyReleased(true)
    , m_pCamera(nullptr)
    , m_pBomb(nullptr)
	, m_bombRotation()
{
    Controller::Initialize();
}

//==================================================
// デストラクタ

Player::~Player()
{
    Controller::Finalize();
}


//==================================================
// 初期化

void Player::Initialize(const GridPosition& startPos)
{
    m_playerPos = startPos;
    m_bombPlacementPosition = startPos;

    // 爆弾の回転を初期化
    m_bombRotation.Reset();

    // 初期回転角度を取得
    m_bombPlacementRotation =
        m_bombRotation.GetEulerAngles();

    m_playerPos = startPos;
    m_startPos = startPos;
    m_bombPlacementPosition = startPos;
}

//==================================================
// 更新

void Player::Update(
    Map& map,
    BombInventory& inventory,
    const GridCollision& gridCollision)
{
    Controller::Update();

    SDL_Event event;

    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_EVENT_QUIT)
        {
            break;
        }

        Controller::ProcessEvent(event);
    }

    // SDL?C?x???g???擾
    SDL_PumpEvents();

    GridManager& gridManager = map.GetGridManager();

    //==================================================
    //  プレイヤーの移動
    // カメラの正面ではなく、プレイヤーモデルの正面に爆弾を設置
    // プレイヤーの正面を取る必要あり
    // プレイヤーの移動した方向が正面になる
    // カメラを回しただけでは、正面は変わらない
    //

    GridPosition nextPos = m_playerPos;
    bool isKeyPressed = false;


    if (m_pCamera->GetPos().z <= 0.0f && abs(m_pCamera->GetPos().x) <= 2.5f) // Z+が正面
    {
        if (GetAsyncKeyState('I') & 0x8000 || Controller::GetLeftStickDirection() == StickUp) // Z+方向に移動
        {
            nextPos = m_playerPos + GridPosition(0, 0, 1);
            m_playerDirection.ZPlus = true;   // Z+方向が正面
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('K') & 0x8000 || Controller::GetLeftStickDirection() == StickDown) // Z-方向に移動
        {
            nextPos = m_playerPos + GridPosition(0, 0, -1);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = true;  // Z-方向が正面
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('J') & 0x8000 || Controller::GetLeftStickDirection() == StickLeft) // X-方向に移動
        {
            nextPos = m_playerPos + GridPosition(-1, 0, 0);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = true;  // X-方向が正面
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('L') & 0x8000 || Controller::GetLeftStickDirection() == StickRight) // X+方向に移動
        {
            nextPos = m_playerPos + GridPosition(1, 0, 0);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = true;   // X+方向が正面
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
    }
    else if (m_pCamera->GetPos().z >= 0.0f && abs(m_pCamera->GetPos().x) <= 2.5f) // Z-が正面
    {
        if (GetAsyncKeyState('I') & 0x8000 || Controller::GetLeftStickDirection() == StickUp) // Z-方向に移動
        {
            nextPos = m_playerPos + GridPosition(0, 0, -1);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = true;  // Z-方向が正面
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('K') & 0x8000 || Controller::GetLeftStickDirection() == StickDown) // Z+方向に移動
        {
            nextPos = m_playerPos + GridPosition(0, 0, 1);
            m_playerDirection.ZPlus = true;   // Z+方向が正面
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('J') & 0x8000 || Controller::GetLeftStickDirection() == StickLeft) // X+方向に移動
        {
            nextPos = m_playerPos + GridPosition(1, 0, 0);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = true;   // X+方向が正面
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('L') & 0x8000 || Controller::GetLeftStickDirection() == StickRight) // X-方向に移動
        {
            nextPos = m_playerPos + GridPosition(-1, 0, 0);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = true;  // X-方向が正面
            isKeyPressed = true;
        }
    }
    else if (abs(m_pCamera->GetPos().z) <= 2.5f && m_pCamera->GetPos().x <= 0.0f) // X+が正面
    {
        if (GetAsyncKeyState('I') & 0x8000 || Controller::GetLeftStickDirection() == StickUp) // X+方向に移動
        {
            nextPos = m_playerPos + GridPosition(1, 0, 0);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = true;   // X+方向が正面
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('K') & 0x8000 || Controller::GetLeftStickDirection() == StickDown) // X-方向に移動
        {
            nextPos = m_playerPos + GridPosition(-1, 0, 0);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = true;  // X-方向が正面
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('J') & 0x8000 || Controller::GetLeftStickDirection() == StickLeft) // Z+方向に移動
        {
            nextPos = m_playerPos + GridPosition(0, 0, 1);
            m_playerDirection.ZPlus = true;   // Z+方向が正面
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('L') & 0x8000 || Controller::GetLeftStickDirection() == StickRight) // Z-方向に移動
        {
            nextPos = m_playerPos + GridPosition(0, 0, -1);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = true;  // Z-方向が正面
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
    }
    else if (abs(m_pCamera->GetPos().z) <= 2.5f && m_pCamera->GetPos().x >= 0.0f) // X-が正面
    {
        if (GetAsyncKeyState('I') & 0x8000 || Controller::GetLeftStickDirection() == StickUp) // X-方向に移動
        {
            nextPos = m_playerPos + GridPosition(-1, 0, 0);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = true;  // X-方向が正面
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('K') & 0x8000 || Controller::GetLeftStickDirection() == StickDown) // X+方向に移動
        {
            nextPos = m_playerPos + GridPosition(1, 0, 0);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = true;   // X+方向が正面
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('J') & 0x8000 || Controller::GetLeftStickDirection() == StickLeft) // Z-方向に移動
        {
            nextPos = m_playerPos + GridPosition(0, 0, -1);
            m_playerDirection.ZPlus = false;  // Z+方向
            m_playerDirection.ZMinus = true;  // Z-方向が正面
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
        else if (GetAsyncKeyState('L') & 0x8000 || Controller::GetLeftStickDirection() == StickRight) // Z+方向に移動
        {
            nextPos = m_playerPos + GridPosition(0, 0, 1);
            m_playerDirection.ZPlus = true;   // Z+方向が正面
            m_playerDirection.ZMinus = false; // Z-方向
            m_playerDirection.XPlus = false;  // X+方向
            m_playerDirection.XMinus = false; // X-方向
            isKeyPressed = true;
        }
    }

    // 階層移動（上：X　下：B）
    if (GetAsyncKeyState('7') & 0x8000 || Controller::Press(XButton))
    {
        nextPos = m_playerPos + GridPosition(0, 6, 0);
        isKeyPressed = true;
    }
    else if (GetAsyncKeyState('8') & 0x8000 || Controller::Press(BButton))
    {
        nextPos = m_playerPos + GridPosition(0, -6, 0);
        isKeyPressed = true;
    }
    

    if (isKeyPressed)
    {
        if (m_isKeyReleased)
        {
            if (nextPos != m_playerPos)
            {
                if (gridCollision.CanMove(nextPos))
                {
                    if (gridManager.MovePlayer(m_playerPos, nextPos))
                    {
                        m_playerPos = nextPos;
                    }
                }
            }

            m_isKeyReleased = false;
        }
    }
    else
    {
        m_isKeyReleased = true;
    }


    //==================================================
    //  爆弾の設置予定位置

    // 【現在のテスト処理】
    // 現在はプレイヤーと同じ座標を設置予定位置にしている。
    //
    // 【正式実装時】
    // プレイヤーの向いている方向を取得し、
    // プレイヤーの前方1マスを設置予定位置にする。
    //
    // プレイヤーの向きに合わせて回転も設定する。


    // プレイヤーの向いている方向を取得し、
    // プレイヤーの前方1マスを設置予定位置にする。
    if (m_playerDirection.ZPlus)
    {
        m_bombPlacementPosition = m_playerPos + GridPosition(0, 0, 1);
    }
    else if (m_playerDirection.ZMinus)
    {
        m_bombPlacementPosition = m_playerPos + GridPosition(0, 0, -1);
    }
    else if (m_playerDirection.XPlus)
    {
        m_bombPlacementPosition = m_playerPos + GridPosition(1, 0, 0);
    }
    else if (m_playerDirection.XMinus)
    {
        m_bombPlacementPosition = m_playerPos + GridPosition(-1, 0, 0);
    }


    //==================================================
    //  爆弾の設置・回収（Spaceキー）(R2)

    bool isPlaceRetrieveKeyPressed =
        (GetAsyncKeyState(VK_SPACE) & 0x8000 || Controller::Press(RightTrigger)) != 0;

    if (isPlaceRetrieveKeyPressed)
    {
        if (m_isPlaceRetrieveKeyReleased)
        {
            if (!map.HasBombAt(m_bombPlacementPosition))
            {
                map.AddBomb(
                    m_bombPlacementPosition,
                    m_bombPlacementRotation,
                    inventory
                );

                m_isPlaceRetrieveKeyReleased = false;
            }
            else if (map.HasBombAt(m_bombPlacementPosition))
            {
                map.RemoveBombAt(
                    m_bombPlacementPosition,
                    inventory
                );

                m_isPlaceRetrieveKeyReleased = false;
            }
        }
    }

    else
    {
        m_isPlaceRetrieveKeyReleased = true;
    }




    //==================================================
    //  爆弾の起爆（Eキー）
    //bool isDetonateKeyPressed =
    //    (GetAsyncKeyState('E') & 0x8000) != 0;

    //if (isDetonateKeyPressed)
    //{
    //    if (m_isDetonateKeyReleased)
    //    {
    //        // 起爆直前のプレイヤー位置を保存
    //        GridPosition playerPositionBefore =
    //            m_playerPos;

    //        GridPosition placementPositionBefore =
    //            m_bombPlacementPosition;

    //        // 起爆スポットに爆弾があるか確認
    //        bool hasBomb = false;

    //        for (const auto& spot : map.GetDetonationSpots())
    //        {
    //            if (map.HasBombAt(spot.GetPosition()))
    //            {
    //                hasBomb = true;
    //                break;
    //            }
    //        }

    //        if (hasBomb)
    //        {
    //            //==================================================
    //            // 起爆直前の状態を保存

    //            if (map.SaveUndoState())
    //            {
    //                std::vector<GridPosition> dangerousPositions;

    //                //==================================================
    //                // 爆発・連鎖爆発

    //                for (const auto& spot : map.GetDetonationSpots())
    //                {
    //                    const GridPosition& position =
    //                        spot.GetPosition();

    //                    if (!map.HasBombAt(position))
    //                    {
    //                        continue;
    //                    }

    //                    std::vector<GridPosition> bombAffectedPositions;

    //                    if (map.DetonateBombAt(
    //                        position,
    //                        &bombAffectedPositions))
    //                    {
    //                        dangerousPositions.insert(
    //                            dangerousPositions.end(),
    //                            bombAffectedPositions.begin(),
    //                            bombAffectedPositions.end()
    //                        );
    //                    }
    //                }

    //                //==================================================
    //                // 死亡判定

    //                if (CheckDeath(dangerousPositions))
    //                {
    //                    // 残機を1つ減らす
    //                    m_nLife--;

    //                    // 起爆直前のMapに戻す
    //                    if (map.RestoreUndoState())
    //                    {
    //                        // プレイヤー自身の座標も戻す
    //                        m_playerPos = playerPositionBefore;

    //                        m_bombPlacementPosition =
    //                            placementPositionBefore;
    //                    }
    //                }
    //                else
    //                {
    //                    // 生存した場合は保存データを破棄
    //                    map.DiscardUndoState();
    //                }
    //            }
    //        }

    //        m_isDetonateKeyReleased = false;
    //    }
    //}
    //else
    //{
    //    m_isDetonateKeyReleased = true;
    //}

    bool isDetonateKeyPressed =
        (GetAsyncKeyState('E') & 0x8000) != 0;
    //  爆弾の起爆（Eキー）(L2)2秒長押し

    const Uint64 currentTime = SDL_GetTicks();          // システム時刻取得
    static Uint64 s_placeRetrieveHoldStartTime = {};    // ボタンを押し始めた時間

    // 押し続けたとき
    const bool isL2Held = 
        (GetAsyncKeyState('E') & 0x8000 || Controller::Hold(LeftTrigger) || Controller::Press(LeftTrigger)) != 0;

    

    if (isL2Held)
    {
        if (!m_isPlaceRetrieveHolding)
        {
            m_isPlaceRetrieveHolding = true;
            s_placeRetrieveHoldStartTime = currentTime;
            m_placeRetrieveExecuted = false;
        }
        else if (!m_placeRetrieveExecuted &&
            (currentTime - s_placeRetrieveHoldStartTime) >= 2000)
        {
            // 起爆スポットに爆弾があるか確認
            bool hasBomb = false;
            for (const auto& spot : map.GetDetonationSpots())
            {
                if (map.HasBombAt(spot.GetPosition()))
                {
                    hasBomb = true;
                    break;
                }
            }

            if (hasBomb && map.SaveUndoState())
            {
                // 起爆直前のプレイヤー位置を保存
                m_savedPlayerPosBeforeDetonate = m_playerPos;
                m_savedPlacementPosBeforeDetonate = m_bombPlacementPosition;

                // 最初の1個目を起爆し、連鎖爆発を開始(調整可能）
                map.StartDetonationFromSpots(0.25f);  //(調整可能）
            }

            m_isDetonateKeyReleased = false;
        }
    }
    else
    {
        m_isDetonateKeyReleased = true;
    }

    //==================================================
    //  爆発中の死亡判定（1個ずつ爆発するたびに判定）

    const std::vector<GridPosition>& dangerousPositions =
        map.GetCurrentDangerousPositions();

    if (!dangerousPositions.empty())
    {
        if (CheckDeath(dangerousPositions))
        {
            // 残機を1つ減らす
            m_nLife--;

            // 起爆直前のMapに戻す（連鎖爆発も自動リセットされる）
            if (map.RestoreUndoState())
            {
                m_playerPos = m_savedPlayerPosBeforeDetonate;
                m_bombPlacementPosition = m_savedPlacementPosBeforeDetonate;
            }
        }
        else if (!map.IsDetonating())
        {
            // すべての連鎖爆発が終わり、生存していたらUndoデータを破棄
            map.DiscardUndoState();
        }
    }

    //==================================================
    //  爆弾の種類切り替え（テスト用）(L1・R1)

    // 1キー：次の爆弾
    bool isNextBombPressed =
        (GetAsyncKeyState('1') & 0x8000 || Controller::Press(RightButton)) != 0;

    if (isNextBombPressed)
    {
        if (m_isBombNextKeyReleased)
        {
            m_selectedBombIndex++;

            if (m_selectedBombIndex >= GetBombTypeCount())
            {
                m_selectedBombIndex = 0;
            }

            inventory.SelectBomb(
                GetBombTypeByIndex(m_selectedBombIndex)
            );

            m_isBombNextKeyReleased = false;
        }
    }
    else
    {
        m_isBombNextKeyReleased = true;
    }


    // 2キー：前の爆弾
    bool isPreviousBombPressed =
        (GetAsyncKeyState('2') & 0x8000 || Controller::Press(LeftButton)) != 0;

    if (isPreviousBombPressed)
    {
        if (m_isBombPreviousKeyReleased)
        {
            m_selectedBombIndex--;

            if (m_selectedBombIndex < 0)
            {
                m_selectedBombIndex = GetBombTypeCount() - 1;
            }

            inventory.SelectBomb(
                GetBombTypeByIndex(m_selectedBombIndex)
            );

            m_isBombPreviousKeyReleased = false;
        }
    }
    else
    {
        m_isBombPreviousKeyReleased = true;
    }

    //==================================================
    // 爆弾の回転(十字キー上下左右)

    // 3キー：ワールドX軸を90度回転
    bool isRotateXKeyPressed =
        (GetAsyncKeyState('3') & 0x8000 || Controller::Press(DPadLeft)) != 0;

    if (isRotateXKeyPressed)
    {
        if (m_isRotateXKeyReleased)
        {
            m_bombRotation.RotateWorldX90();

            m_bombPlacementRotation =
                m_bombRotation.GetEulerAngles();

            m_isRotateXKeyReleased = false;
        }
    }
    else
    {
        m_isRotateXKeyReleased = true;
    }

    // 4キー：ワールドY軸を90度回転
    bool isRotateYKeyPressed =
        (GetAsyncKeyState('4') & 0x8000 || Controller::Press(DPadRight)) != 0;

    if (isRotateYKeyPressed)
    {
        if (m_isRotateYKeyReleased)
        {
            m_bombRotation.RotateWorldY90();

            m_bombPlacementRotation =
                m_bombRotation.GetEulerAngles();

            m_isRotateYKeyReleased = false;
        }
    }
    else
    {
        m_isRotateYKeyReleased = true;
    }
}


//==================================================
// プレイヤーの現在位置を取得

GridPosition Player::PlayerGetPosition() const
{
    return m_playerPos;
}



//==================================================
// プレイヤーの向きを取得
Player::PLAYERDIRECTION Player::PlayerGetDirection() const
{
    return m_playerDirection;
}





//==================================================
// 爆弾の設置予定位置を取得

const GridPosition& Player::GetBombPlacementPosition() const
{
    return m_bombPlacementPosition;
}


//==================================================
// 爆弾の設置回転を取得

const DirectX::XMFLOAT3& Player::GetBombPlacementRotation() const
{
    return m_bombPlacementRotation;
}


//==================================================
// 爆弾の設置回転を設定

void Player::SetBombPlacementRotation(
    const DirectX::XMFLOAT3& rotation)
{
    m_bombPlacementRotation = rotation;
}

// カメラ情報を取得
void Player::SetCamera(Camera* pCamera)
{
    m_pCamera = pCamera;
}



//==================================================
// プレイヤーの死亡判定

bool Player::CheckDeath(
    const std::vector<GridPosition>& dangerousPositions) const
{
    // プレイヤーの当たり判定サイズを取得
    DirectX::XMINT3 collisionSize = GetCollisionSize();

    // プレイヤーが占有しているすべてのマスを確認
    for (int y = 0; y < collisionSize.y; ++y)
    {
        for (int z = 0; z < collisionSize.z; ++z)
        {
            for (int x = 0; x < collisionSize.x; ++x)
            {
                // プレイヤーが占有しているマスの座標
                GridPosition playerCell(
                    m_playerPos.GetX() + x,
                    m_playerPos.GetY() + y,
                    m_playerPos.GetZ() + z
                );

                // 爆発範囲と重なっているか確認
                for (const GridPosition& position : dangerousPositions)
                {
                    if (position == playerCell)
                    {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

//==================================================
// 残機を取得

int Player::GetLife() const
{
    return m_nLife;
}

//==========================================
// 当たり判定サイズ取得
DirectX::XMINT3 Player::GetCollisionSize() const
{
    return DirectX::XMINT3(
        COLLISION_WIDTH,
        COLLISION_HEIGHT,
        COLLISION_DEPTH
    );
}



//==================================================
// プレイヤーモデルの回転角度を取得

DirectX::XMFLOAT3 Player::GetModelRotation() const
{
    // Z+方向
    if (m_playerDirection.ZPlus)
    {
        return DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    }

    // X+方向
    if (m_playerDirection.XPlus)
    {
        return DirectX::XMFLOAT3(0.0f, 90.0f, 0.0f);
    }

    // Z-方向
    if (m_playerDirection.ZMinus)
    {
        return DirectX::XMFLOAT3(0.0f, 180.0f, 0.0f);
    }

    // X-方向
    if (m_playerDirection.XMinus)
    {
        return DirectX::XMFLOAT3(0.0f, 270.0f, 0.0f);
    }

    // 初期方向
    return DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
}