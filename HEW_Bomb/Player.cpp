#include "Player.h"

#include "Map.h"
#include "GridManager.h"
#include "GridCollision.h"
#include "BombInventory.h"
#include "BombType.h"
#include "Explosion.h"
#include "controller.h"
#include "GameAudio.h"
#include <Windows.h>
#include <SDL3/SDL.h>


//==================================================
// コンストラクタ

Player::Player()
    : m_playerDirection{ false, false, true, false }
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
    , m_isDetonationResultPending(false)
    , m_isSliding(false)
    , m_slideElapsed(0.0f)
    , m_slideDuration(0.3f)
    , m_slideStartPos{ 0.0f, 0.0f, 0.0f }
    , m_slideTargetPos{ 0.0f, 0.0f, 0.0f }
    , m_visualWorldPos{ 0.0f, 0.0f, 0.0f }
    , m_isFloorKeyReleased(true)
    , m_isRotating(false)
    , m_rotElapsed(0.0f)
    , m_rotDuration(0.15f)
    , m_rotStartYaw(0.0f)
    , m_rotTargetYaw(0.0f)
    , m_visualYaw(0.0f)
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

void Player::Initialize(const GridPosition& startPos, const GridManager& gridManager)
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

    // 起爆結果の待機状態を初期化
    m_isDetonationResultPending = false;

    // スライド状態をリセットし、初期表示位置をセル中心（ワールド座標）に合わせる
    m_isSliding = false;
    m_slideElapsed = 0.0f;

    DirectX::XMFLOAT3 startWorld{ 0.0f, 0.0f, 0.0f };
    if (gridManager.GridToWorld(startPos, startWorld))
    {
        m_visualWorldPos = startWorld;
    }
    else
    {
        m_visualWorldPos = { 0.0f, 0.0f, 0.0f };
    }

    m_slideStartPos = m_visualWorldPos;
    m_slideTargetPos = m_visualWorldPos;

    m_visualYaw = GetModelRotation().y;
    m_rotStartYaw = m_visualYaw;
    m_rotTargetYaw = m_visualYaw;
    m_isRotating = false;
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

    // SDLイベント取得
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


    // 移動する方向に向いていないと、その場で回転だけする
    // カメラのXZ位置から「カメラが向いている（または見下ろす）基準軸」を判定
    // 注視点が原点(0,0,0)想定の場合: カメラ位置(camX, camZ)から見た水平角度
    float camX = m_pCamera->GetPos().x;
    float camZ = m_pCamera->GetPos().z;

    // 画面上の「上（奥）」に対応するワールドXZ方向ベクトルを求める
    // カメラが (0, y, -10) にあるとき、画面上は Z+ 方向
    // カメラが (camX, y, camZ) にあるとき、カメラ→原点方向は (-camX, -camZ)
    float forwardX = -camX;
    float forwardZ = -camZ;
    float len = std::sqrt(forwardX * forwardX + forwardZ * forwardZ);

    if (len > 1e-4f)
    {
        forwardX /= len;
        forwardZ /= len;
    }
    else
    {
        // カメラが真上/原点付近にある場合のフォールバック（Z+基準）
        forwardX = 0.0f;
        forwardZ = 1.0f;
    }

    // 画面上の「右」方向（左手座標系・Y軸上向き想定: forward x up = right）
    // (fx, 0, fz) と (0, 1, 0) の外積 -> (fz, 0, -fx)
    float rightX = forwardZ;
    float rightZ = -forwardX;

    // 入力を「画面上の前後・左右」に変換
    int moveForwardInput = 0; // +1: 上(I/StickUp), -1: 下(K/StickDown)
    int moveRightInput = 0; // +1: 右(L/StickRight), -1: 左(J/StickLeft)

    if (GetAsyncKeyState('I') & 0x8000 || Controller::GetLeftStickDirection() == StickUp)
    {
        moveForwardInput = 1;
        isKeyPressed = true;
    }
    else if (GetAsyncKeyState('K') & 0x8000 || Controller::GetLeftStickDirection() == StickDown)
    {
        moveForwardInput = -1;
        isKeyPressed = true;
    }

    if (GetAsyncKeyState('L') & 0x8000 || Controller::GetLeftStickDirection() == StickRight)
    {
        moveRightInput = 1;
        isKeyPressed = true;
    }
    else if (GetAsyncKeyState('J') & 0x8000 || Controller::GetLeftStickDirection() == StickLeft)
    {
        moveRightInput = -1;
        isKeyPressed = true;
    }

    if (isKeyPressed)
    {
        // 希望するワールドXZ方向の合成ベクトル
        float wishX = forwardX * static_cast<float>(moveForwardInput) + rightX * static_cast<float>(moveRightInput);
        float wishZ = forwardZ * static_cast<float>(moveForwardInput) + rightZ * static_cast<float>(moveRightInput);

        // 最も近いグリッド4方向（X+, X-, Z+, Z-）へ量子化
        int stepX = 0;
        int stepZ = 0;
        if (std::fabs(wishX) >= std::fabs(wishZ))
        {
            stepX = (wishX >= 0.0f) ? 1 : -1;
        }
        else
        {
            stepZ = (wishZ >= 0.0f) ? 1 : -1;
        }

        // 現在の向きと一致していれば移動、違えばその場で向きだけ変更
        bool isSameDir =
            (stepX == 1 && m_playerDirection.XPlus) ||
            (stepX == -1 && m_playerDirection.XMinus) ||
            (stepZ == 1 && m_playerDirection.ZPlus) ||
            (stepZ == -1 && m_playerDirection.ZMinus);

        // スライド中は新規移動を行わない（向き変更も止める場合は !m_isSliding で全体を囲う）
        if (!m_isSliding && isKeyPressed && !m_isRotating)
        {
            // ... stepX / stepZ 決定と isSameDir 判定 ...

            if (isSameDir)
            {
                nextPos = m_playerPos + GridPosition(stepX, 0, stepZ);
            }
            else
            {
                m_playerDirection.XPlus = (stepX == 1);
                m_playerDirection.XMinus = (stepX == -1);
                m_playerDirection.ZPlus = (stepZ == 1);
                m_playerDirection.ZMinus = (stepZ == -1);
                StartYawRotation(GetModelRotation().y);
            }
        }

        // 実際の移動確定時（m_isSliding が false のときのみ実行）
        if (!m_isSliding && isKeyPressed && m_isKeyReleased)
        {
            if (nextPos != m_playerPos && gridCollision.CanMove(nextPos))
            {
                const GridPosition prevPos = m_playerPos;
                if (gridManager.MovePlayer(m_playerPos, nextPos))
                {
                    m_playerPos = nextPos;
                    StartSlide(gridManager, prevPos, m_playerPos);
                }
            }
            m_isKeyReleased = false;
        }
    }
    else if (!isKeyPressed)
    {
        m_isKeyReleased = true;
    }

    //==================================================
// 階層移動（上：X　下：B）

    GridPosition floorNextPos = m_playerPos;
    bool isFloorKeyPressed = false;

    // 上の階層へ移動
    if (GetAsyncKeyState('7') & 0x8000 ||
        Controller::Press(XButton))
    {
        floorNextPos =
            m_playerPos + GridPosition(0, 6, 0);

        isFloorKeyPressed = true;
    }
    // 下の階層へ移動
    else if (GetAsyncKeyState('8') & 0x8000 ||
        Controller::Press(BButton))
    {
        floorNextPos =
            m_playerPos + GridPosition(0, -6, 0);

        isFloorKeyPressed = true;
    }


    //==================================================
    // 階層移動の実行

    if (isFloorKeyPressed)
    {
        if (m_isFloorKeyReleased)
        {
            if (floorNextPos != m_playerPos)
            {
                //==========================================
                // プレイヤーの当たり判定サイズ

                const DirectX::XMINT3 collisionSize =
                    GetCollisionSize();

                //==========================================
                // 境界壁との衝突判定

                const DirectX::XMINT3 boundaryPosition(
                    floorNextPos.GetX(),
                    floorNextPos.GetY(),
                    floorNextPos.GetZ()
                );

                const bool canMoveBoundary =
                    map.GetMapBoundary().CanMove(
                        boundaryPosition,
                        collisionSize
                    );

                //==========================================
                // グリッドとの衝突判定

                const bool canMoveGrid =
                    gridCollision.CanMove(floorNextPos);

                //==========================================
                // 移動実行

                if (canMoveBoundary && canMoveGrid)
                {
                    if (gridManager.MovePlayer(
                        m_playerPos,
                        floorNextPos,
                        collisionSize))
                    {
                        // プレイヤー位置を更新
                        m_playerPos = floorNextPos;

                        // 階層移動なのでスライドせず位置を合わせる
                        SnapVisualToGrid(
                            gridManager,
                            m_playerPos
                        );

                        // 移動効果音
                        PlayGameSe(SeId::PlayerMove);
                    }
                }
            }

            m_isFloorKeyReleased = false;
        }
    }
    else
    {
        m_isFloorKeyReleased = true;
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
                if (map.AddBomb(
                    m_bombPlacementPosition,
                    m_bombPlacementRotation,
                    inventory
                ))
                {
                    // 爆弾設置
                    PlayGameSe(SeId::BombPlace);
                }

                m_isPlaceRetrieveKeyReleased = false;
            }
            else if (map.HasBombAt(m_bombPlacementPosition))
            {
                map.RemoveBombAt(
                    m_bombPlacementPosition,
                    inventory
                );

                // 爆弾回収の効果音
                PlayGameSe(SeId::BombRetrieve);

                m_isPlaceRetrieveKeyReleased = false;
            }
        }
    }

    else
    {
        m_isPlaceRetrieveKeyReleased = true;
    }





    //==================================================
    // 爆弾の起爆（Eキー / L2 2秒長押し）

    // EキーまたはL2を押しているか
    const bool isDetonateHeld =
        (GetAsyncKeyState('E') & 0x8000) != 0 ||
        Controller::Hold(LeftTrigger) ||
        Controller::Press(LeftTrigger);

    // 現在時刻
    const Uint64 currentTime = SDL_GetTicks();

    // 長押し開始時間
    static Uint64 s_detonateHoldStartTime = 0;

    if (isDetonateHeld)
    {
        //==============================================
        // ボタンを押し始めた瞬間

        if (!m_isPlaceRetrieveHolding)
        {
            m_isPlaceRetrieveHolding = true;
            s_detonateHoldStartTime = currentTime;
            m_placeRetrieveExecuted = false;
        }

        //==============================================
        // 2秒経過したら起爆

        else if (!m_placeRetrieveExecuted &&
            (currentTime - s_detonateHoldStartTime) >= 2000)
        {
            // 連続実行を防止
            m_placeRetrieveExecuted = true;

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

            // 爆弾があり、まだ連鎖爆発中でない場合
            if (hasBomb && !map.IsDetonating())
            {
                //======================================
                // 起爆直前の状態を保存

                if (map.SaveUndoState())
                {
                    m_savedPlayerPosBeforeDetonate = m_playerPos;

                    m_savedPlacementPosBeforeDetonate =
                        m_bombPlacementPosition;

                    // 時間差連鎖爆発を開始
                    if (map.StartDetonationFromSpots(0.25f))
                    {
                        // 起爆成功：連鎖爆発の結果待ち
                        m_isDetonationResultPending = true;

                        // 起爆キーを押すときの効果音
                        PlayGameSe(SeId::BombDetonate);
                    }
                    else
                    {
                        // 開始失敗時は保存データを破棄
                        map.DiscardUndoState();

                        m_isDetonationResultPending = false;
                    }
                }
            }
        }
    }
    else
    {
        // ボタンを離したら次の長押しに備える
        m_isPlaceRetrieveHolding = false;
        m_placeRetrieveExecuted = false;
    }



    //==================================================
    // 爆発中の死亡判定（1個ずつ爆発するたびに判定）

    const std::vector<GridPosition>& dangerousPositions =
        map.GetCurrentDangerousPositions();

    if (!dangerousPositions.empty())
    {
        if (CheckDeath(dangerousPositions))
        {
            // 残機を1つ減らす
            m_nLife--;

            // 爆発による死亡なので、起爆失敗判定は行わない
            m_isDetonationResultPending = false;

            // 起爆直前のMapに戻す
            if (map.RestoreUndoState())
            {
                m_playerPos = m_savedPlayerPosBeforeDetonate;
                m_bombPlacementPosition =
                    m_savedPlacementPosBeforeDetonate;
            }
        }
        else if (!map.IsDetonating() &&
            !m_isDetonationResultPending)
        {
            // 結果待ちでない場合はUndoデータを破棄
            map.DiscardUndoState();
        }
    }

    //==================================================
    // 起爆結果の判定

    // 連鎖爆発がすべて終了したら判定
    if (m_isDetonationResultPending && !map.IsDetonating())
    {
        // 結果判定は一度だけ実行
        m_isDetonationResultPending = false;

        // 破壊対象が残っている場合
        if (map.GetRemainingTargetCount() > 0)
        {
            // 失敗！残機を1つ減らす
            m_nLife--;

            // 起爆直前の状態に戻す
            if (map.RestoreUndoState())
            {
                m_playerPos = m_savedPlayerPosBeforeDetonate;
                m_bombPlacementPosition =
                    m_savedPlacementPosBeforeDetonate;
            }
        }
        else
        {
            // 全対象を破壊できたのでUndoデータを破棄
            map.DiscardUndoState();
        }
    }

    //==================================================
    //  爆弾の種類切り替え（テスト用）(L1・R1)

    // 1キー：次の爆弾
    bool isNextBombPressed =
        (GetAsyncKeyState('2') & 0x8000 || Controller::Press(RightButton)) != 0;

    if (isNextBombPressed)
    {
        if (m_isBombNextKeyReleased)
        {
            const int prevIndex = m_selectedBombIndex;
            m_selectedBombIndex++;

            if (m_selectedBombIndex >= GetBombTypeCount())
            {
                m_selectedBombIndex = 0;
            }

            if (m_selectedBombIndex != prevIndex)
            {
                inventory.SelectBomb(
                    GetBombTypeByIndex(m_selectedBombIndex)
                );
                
                // 爆弾の種類切り替えの効果音
                PlayGameSe(SeId::BombChange);
            }

            m_isBombNextKeyReleased = false;
        }
    }
    else
    {
        m_isBombNextKeyReleased = true;
    }


    // 2キー：前の爆弾
    bool isPreviousBombPressed =
        (GetAsyncKeyState('1') & 0x8000 || Controller::Press(LeftButton)) != 0;

    if (isPreviousBombPressed)
    {
        if (m_isBombPreviousKeyReleased)
        {
            const int prevIndex = m_selectedBombIndex;
            m_selectedBombIndex--;

            if (m_selectedBombIndex < 0)
            {
                m_selectedBombIndex = GetBombTypeCount() - 1;
            }

            inventory.SelectBomb(
                GetBombTypeByIndex(m_selectedBombIndex)
            );

            if (m_selectedBombIndex != prevIndex)
            {
                PlayGameSe(SeId::BombChange);
            }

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

            // 爆弾の回転の時の効果音
           // PlayGameSe(SeId::BombChange);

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

    // 移動処理や回転処理のあとに更新
    m_bombPlacementRotation = ComputeBombPlacementRotation();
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
    const std::vector<GridPosition>& dangerousPositions
) const
{
    // プレイヤーの当たり判定サイズ
    const int playerHeight = 2;

    // 危険な座標を確認
    for (const GridPosition& position : dangerousPositions)
    {
        // X・Zが違う場合は無視
        if (position.GetX() != m_playerPos.GetX() ||
            position.GetZ() != m_playerPos.GetZ())
        {
            continue;
        }

        // プレイヤーの身体が占有しているY座標を確認
        for (int y = 0; y < playerHeight; ++y)
        {
            int playerY = m_playerPos.GetY() + y;

            if (position.GetY() == playerY)
            {
                return true;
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
        return DirectX::XMFLOAT3(0.0f, 180.0f, 0.0f);
    }

    // X+方向
    if (m_playerDirection.XPlus)
    {
        return DirectX::XMFLOAT3(0.0f, 270.0f, 0.0f);
    }

    // Z-方向
    if (m_playerDirection.ZMinus)
    {
        return DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    }

    // X-方向
    if (m_playerDirection.XMinus)
    {
        return DirectX::XMFLOAT3(0.0f, 90.0f, 0.0f);
    }

    // 初期方向
    return DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
}

int Player::GetSelectedBpmbIndex() const
{
    return m_selectedBombIndex;
}

// プレイヤーの向きと爆弾の回転から、最終的な設置回転角度を計算する
DirectX::XMFLOAT3 Player::ComputeBombPlacementRotation() const
{
    // プレイヤーモデルの回転（Y軸回転）
    DirectX::XMFLOAT3 playerRot = GetModelRotation();
    DirectX::XMMATRIX playerRotMat = DirectX::XMMatrixRotationY(
        DirectX::XMConvertToRadians(playerRot.y)
    );

    // 爆弾自身の回転行列
    DirectX::XMMATRIX bombRotMat = DirectX::XMLoadFloat4x4(&m_bombRotation.GetMatrix());

    // プレイヤーの回転を基準に爆弾の回転を適用
    // ※掛け順は「ワールド基準で回したいか」「ローカル基準で回したいか」で調整
    DirectX::XMMATRIX finalMat = bombRotMat * playerRotMat;

    // BombRotation::UpdateEulerAngles() と同様に90度刻みでオイラー角を求めるか、
    // 角度を加算する場合は以下のように扱う
    DirectX::XMFLOAT3 euler = m_bombRotation.GetEulerAngles();
    DirectX::XMFLOAT3 result;
    result.x = euler.x;
    result.y = fmod(euler.y + playerRot.y, 360.0f);
    if (result.y < 0.0f)
    {
        result.y += 360.0f;
    }
    result.z = euler.z;

    return result;
}

void Player::StartSlide(const GridManager& gridManager, const GridPosition& fromGrid, const GridPosition& toGrid)
{
    DirectX::XMFLOAT3 startWorld{};
    DirectX::XMFLOAT3 targetWorld{};

    if (!gridManager.GridToWorld(fromGrid, startWorld) ||
        !gridManager.GridToWorld(toGrid, targetWorld))
    {
        if (gridManager.GridToWorld(toGrid, targetWorld))
        {
            m_visualWorldPos = targetWorld;
        }
        m_isSliding = false;
        return;
    }

    m_slideStartPos = startWorld;
    m_slideTargetPos = targetWorld;
    m_slideElapsed = 0.0f;
    m_isSliding = true;
}

void Player::UpdateSlide(float dt)
{
    // スライド補間
    if (m_isSliding)
    {
        m_slideElapsed += dt;
        float slideT = (m_slideDuration > 0.0f) ? (m_slideElapsed / m_slideDuration) : 1.0f;
        if (slideT >= 1.0f)
        {
            slideT = 1.0f;
            m_isSliding = false;
        }

        m_visualWorldPos.x = m_slideStartPos.x + (m_slideTargetPos.x - m_slideStartPos.x) * slideT;
        m_visualWorldPos.y = m_slideStartPos.y + (m_slideTargetPos.y - m_slideStartPos.y) * slideT;
        m_visualWorldPos.z = m_slideStartPos.z + (m_slideTargetPos.z - m_slideStartPos.z) * slideT;
    }

    // 回転補間（スライド中・その場回転中の両方に対応）
    if (m_isRotating)
    {
        m_rotElapsed += dt;
        float rotT = (m_rotDuration > 0.0f) ? (m_rotElapsed / m_rotDuration) : 1.0f;
        if (rotT >= 1.0f)
        {
            rotT = 1.0f;
            m_isRotating = false;
        }

        const float yaw = m_rotStartYaw + (m_rotTargetYaw - m_rotStartYaw) * rotT;
        m_visualYaw = NormalizeAngleDeg(yaw);
    }
}

bool Player::IsSliding() const
{
    return m_isSliding;
}

const DirectX::XMFLOAT3& Player::GetVisualWorldPos() const
{
    return m_visualWorldPos;
}

void Player::SnapVisualToGrid(const GridManager& gridManager, const GridPosition& gridPos)
{
    DirectX::XMFLOAT3 worldPos{ 0.0f, 0.0f, 0.0f };
    if (gridManager.GridToWorld(gridPos, worldPos))
    {
        m_visualWorldPos = worldPos;
    }
    m_slideStartPos = m_visualWorldPos;
    m_slideTargetPos = m_visualWorldPos;
    m_slideElapsed = 0.0f;
    m_isSliding = false;
}


float Player::NormalizeAngleDeg(float angle)
{
    float a = std::fmod(angle, 360.0f);
    if (a < 0.0f)
    {
        a += 360.0f;
    }
    return a;
}

void Player::StartYawRotation(float targetYaw)
{
    const float start = NormalizeAngleDeg(m_visualYaw);
    const float target = NormalizeAngleDeg(targetYaw);

    float diff = target - start;
    if (diff > 180.0f)
    {
        diff -= 360.0f;
    }
    else if (diff < -180.0f)
    {
        diff += 360.0f;
    }

    if (std::fabs(diff) < 1e-4f)
    {
        m_visualYaw = target;
        m_isRotating = false;
        return;
    }

    m_rotStartYaw = start;
    m_rotTargetYaw = start + diff;
    m_rotElapsed = 0.0f;
    m_isRotating = true;
}

DirectX::XMFLOAT3 Player::GetVisualModelRotation() const
{
    return DirectX::XMFLOAT3(0.0f, m_visualYaw, 0.0f);
}

bool Player::IsRotating() const
{
    return m_isRotating;
}
