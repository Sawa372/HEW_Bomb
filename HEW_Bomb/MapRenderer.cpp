#include "MapRenderer.h"
#include "GridManager.h"
#include "Model.h"
#include "GridCell.h"
#include "GridObjectType.h"
#include "Map.h"
#include "Bomb.h"
#include "Geometory.h"

#include <cmath>
#include <ShaderList.h>
#include <Windows.h>
#include <algorithm>

// コンストラクタ
MapRenderer::MapRenderer()
    : m_pWallModel(nullptr)
    , m_pNetworkServerModel(nullptr)
    , m_pGeneratorModel(nullptr)
    , m_pComputerModel(nullptr)
    , m_pPillarModel(nullptr)
    , m_pOilCanModel(nullptr)
    , m_pOilModel(nullptr)
    , m_pFloorModel(nullptr)
    , m_pPlayerModel(nullptr)
    , m_pstageModel(nullptr)
    , m_pCubeBombModel(nullptr)
    , m_pWideCubeBombModel(nullptr)
    , m_pCylinderBombModel(nullptr)
    , m_pVShapeBombModel(nullptr)
    , m_pCircleBombModel(nullptr)
    , m_pCrossBombModel(nullptr)
    , m_pInvertedPyramidBombModel(nullptr)
{
}
// デストラクタ
// 管理しているモデルをすべて解放する
MapRenderer::~MapRenderer()
{
    Clear();
}


//==================================================
// 初期化

// 描画に使用する3Dモデルを読み込む
// 読み込みに失敗した場合は、読み込み済みのモデルを解放してfalseを返す
bool MapRenderer::Initialize()
{
    // 既存のモデルを解放して初期状態に戻す
    Clear();
    m_pWallModel = new Model();
    if (!m_pWallModel->Load("Assets/Model/Obstaclle/Obstacle_01.fbx", 0.5f, Model::ZFlip))
    {
        MessageBoxA(nullptr, "Wallモデルの読み込みに失敗しました。\ntree_forest.fbx", "Error", MB_OK);
        return false;
    }
    
    m_pNetworkServerModel = new Model();
    if (!m_pNetworkServerModel->Load("Assets/Model/NetworkServer.fbx",0.5f, Model::ZFlip))
    {
        MessageBoxA(nullptr, "NetworkServerモデルの読み込みに失敗しました。\nplantB_forest.fbx", "Error", MB_OK);
        return false;
    }

    m_pGeneratorModel = new Model();
    if (!m_pGeneratorModel->Load("Assets/Model/Generator.fbx",0.5f, Model::ZFlip))
    {
        MessageBoxA(nullptr, "Generatorモデルの読み込みに失敗しました。\nrocksA_desert.fbx", "Error", MB_OK);
        return false;
    }

    m_pComputerModel = new Model();
    if (!m_pComputerModel->Load("Assets/Model/Computer.fbx",0.5f, Model::ZFlip))
    {
        MessageBoxA(nullptr, "Computerモデルの読み込みに失敗しました。\nflag_teamBlue.fbx", "Error", MB_OK);
        return false;
    }

    m_pPillarModel = new Model();
    if (!m_pPillarModel->Load("Assets/Model/Pillar/pillar_01.fbx",0.5f, Model::ZFlip))
    {
        MessageBoxA(nullptr, "Pillarモデルの読み込みに失敗しました。\nflag_teamRed.fbx", "Error", MB_OK);
        return false;
    }

    m_pOilCanModel = new Model();
    if (!m_pOilCanModel->Load("Assets/Model/oilcan.fbx",0.5f, Model::ZFlip))
    {
        MessageBoxA(nullptr, "OilCanモデルの読み込みに失敗しました。\nflag_teamYellow.fbx", "Error", MB_OK);
        return false;
    }

    m_pOilModel = new Model();
    if (!m_pOilModel->Load("Assets/Model/Oil/oil_01.fbx", 0.5f, Model::ZFlip))
    {
        MessageBoxA(nullptr, "OilCanモデルの読み込みに失敗しました。\nflag_teamYellow.fbx", "Error", MB_OK);
        return false;
    }

    m_pFloorModel = new Model();
    if (!m_pFloorModel->Load("Assets/Model/floor.fbx",0.5f, Model::ZFlip))
    {
        MessageBoxA(nullptr, "Floorモデルの読み込みに失敗しました。\ntileMedium_forest.fbx", "Error", MB_OK);
        return false;
    }
    m_pstageModel = new Model();
    if (!m_pstageModel->Load("Assets/Model/Stage/stage_01.fbx",0.5f, Model::ZFlip))
    {
        MessageBoxA(nullptr, "Floorモデルの読み込みに失敗しました。\ntileMedium_forest.fbx", "Error", MB_OK);
        return false;
    }

    // プレイヤーモデル
    m_pPlayerModel = new Model();
    if (!m_pPlayerModel->Load("Assets/Model/character03.fbx", 0.5f, Model::ZFlip)) // パスは実際のファイル名に合わせる 高さ1ブロック"charactar.fbx" 高さ２ブロック"character112.fbx"
    {
        // エラー処理
        Clear();
        return false;
    }

    //==================================================
    // 爆弾モデルの読み込み

    /*Model* pModels[] = {
        m_pCubeBombModel,
        m_pCubeBombModel,
    };

    const char* fileName[] = {
        "",
        "",
        "",
    };*/


    if (!LoadBombModel(m_pCubeBombModel, "Assets/Model/BomCube.fbx") ||              
        !LoadBombModel(m_pWideCubeBombModel, "Assets/Model/BomWideCube.fbx") ||          
        !LoadBombModel(m_pCylinderBombModel, "Assets/Model/BomCylinder.fbx") ||          
        !LoadBombModel(m_pVShapeBombModel, "Assets/Model/BomVShape.fbx") ||            
        !LoadBombModel(m_pCircleBombModel, "Assets/Model/BomCircle.fbx") ||            
        !LoadBombModel(m_pCrossBombModel, "Assets/Model/BomCross.fbx") ||             
        !LoadBombModel(m_pInvertedPyramidBombModel, "Assets/Model/BomInvertedPyramid.fbx"))     
    {
        MessageBoxA(
            nullptr,
            "爆弾モデルの読み込みに失敗しました。",
            "Error",
            MB_OK
        );

        Clear();
        return false;
    }

    //==================================================
    // シャドウマップの初期化

    if (!m_shadowMap.Initialize(2048, 2048))
    {
        MessageBoxA(
            nullptr,
            "シャドウマップの初期化に失敗しました。",
            "Error",
            MB_OK
        );

        Clear();
        return false;
    }

    return true;
}


// 爆弾モデルの読み込み
bool MapRenderer::LoadBombModel(
    Model*& pModel,
    const char* filePath)
{
    pModel = new Model();

    if (!pModel->Load(filePath, 0.5f))
    {
        delete pModel;
        pModel = nullptr;
        return false;
    }

    return true;
}

//==================================================
// 設置前の爆発範囲を設定する

void MapRenderer::SetExplosionPreview(
    BombType type,
    const GridPosition& position,
    const DirectX::XMFLOAT3& rotation)
{
    m_explosionRangeRenderer.SetPreview(
        type,
        position,
        rotation
    );
}

//==================================================
// 設置前の爆発範囲を非表示にする

void MapRenderer::ClearExplosionPreview()
{
    m_explosionRangeRenderer.ClearPreview();
}


//==================================================
// シャドウマップの作成
// 光源からマップを描画して深度情報を保存する

void MapRenderer::DrawShadowMap(
    const Map& map,
    const DirectX::XMFLOAT3& playerRotation)
{
    if (!m_shadowMap.IsInitialized())
    {
        return;
    }

    const GridManager& grid = map.GetGridManager();

    //==================================================
    // グリッド全体のワールド座標を取得

    GridPosition gridMin;
    GridPosition gridMax;

    if (!grid.GetBounds(gridMin, gridMax))
    {
        return;
    }

    DirectX::XMFLOAT3 worldMin;
    DirectX::XMFLOAT3 worldMax;

    if (!grid.GridToWorld(gridMin, worldMin) ||
        !grid.GridToWorld(gridMax, worldMax))
    {
        return;
    }

    const DirectX::XMFLOAT3& cellSize =
        grid.GetCellSize();

    // 最大座標はセルの開始位置なので、
    // セルサイズ分を加算してグリッド全体の端にする
    worldMax.x += cellSize.x;
    worldMax.y += cellSize.y;
    worldMax.z += cellSize.z;

    //==================================================
    // グリッドの中心位置

    DirectX::XMFLOAT3 center(
        (worldMin.x + worldMax.x) * 0.5f,
        (worldMin.y + worldMax.y) * 0.5f,
        (worldMin.z + worldMax.z) * 0.5f
    );

    //==================================================
    // グリッド全体を覆う範囲を計算

    float dx = worldMax.x - worldMin.x;
    float dy = worldMax.y - worldMin.y;
    float dz = worldMax.z - worldMin.z;

    float radius = 0.5f * std::sqrt(
        dx * dx + dy * dy + dz * dz
    );

    radius = (std::max)(radius, 1.0f);

    //==================================================
    // 光源の方向
    // ShaderList::Init() のメインライトと同じ方向

    DirectX::XMVECTOR lightDirection =
        DirectX::XMVector3Normalize(
            DirectX::XMVectorSet(
                1.0f,
                -1.0f,
                -1.0f,
                0.0f
            )
        );

    //==================================================
    // 光源の視点位置

    DirectX::XMVECTOR centerVec =
        DirectX::XMVectorSet(
            center.x,
            center.y,
            center.z,
            1.0f
        );

    float lightDistance = radius + 10.0f;

    DirectX::XMVECTOR eyeVec =
        DirectX::XMVectorSubtract(
            centerVec,
            DirectX::XMVectorScale(
                lightDirection,
                lightDistance
            )
        );

    // 上方向
    DirectX::XMVECTOR upVec =
        DirectX::XMVectorSet(
            0.0f, 1.0f, 0.0f, 0.0f
        );

    // 光源方向と上方向が近すぎる場合はZ方向を使用
    float upDot = std::fabs(
        DirectX::XMVectorGetX(
            DirectX::XMVector3Dot(
                lightDirection,
                upVec
            )
        )
    );

    if (upDot > 0.95f)
    {
        upVec = DirectX::XMVectorSet(
            0.0f, 0.0f, 1.0f, 0.0f
        );
    }

    //==================================================
    // 光源のビュー行列

    DirectX::XMMATRIX lightView =
        DirectX::XMMatrixLookAtLH(
            eyeVec,
            centerVec,
            upVec
        );

    //==================================================
    // 光源のプロジェクション行列
    // 平行光源なので正射影を使用する

    float shadowSize = radius * 2.2f;

    DirectX::XMMATRIX lightProjection =
        DirectX::XMMatrixOrthographicLH(
            shadowSize,
            shadowSize,
            0.1f,
            radius * 2.0f + 20.0f
        );

    //==================================================
    // 光源のビュー・プロジェクション行列

    DirectX::XMMATRIX lightViewProjection =
        lightView * lightProjection;

    // 逆行列を計算
    // ※転置する前に計算する
    DirectX::XMMATRIX inverseLightViewProjection =
        DirectX::XMMatrixInverse(
            nullptr,
            lightViewProjection
        );

    //==================================================
    // シェーダー用に転置

    lightViewProjection =
        DirectX::XMMatrixTranspose(lightViewProjection);

    inverseLightViewProjection =
        DirectX::XMMatrixTranspose(inverseLightViewProjection);

    //==================================================
    // XMFLOAT4X4に保存

    DirectX::XMFLOAT4X4 fLightViewProjection;
    DirectX::XMFLOAT4X4 fInverseLightViewProjection;

    DirectX::XMStoreFloat4x4(
        &fLightViewProjection,
        lightViewProjection
    );

    DirectX::XMStoreFloat4x4(
        &fInverseLightViewProjection,
        inverseLightViewProjection
    );

    // 階層情報を取得

    // 最初の階層の基準位置
    // GridPosition Y=-1 を一階の床の基準とする
    GridPosition floorBaseGrid(0, -1, 0);

    DirectX::XMFLOAT3 floorBaseWorld;

    if (!grid.GridToWorld(
        floorBaseGrid,
        floorBaseWorld))
    {
        return;
    }

    // 階層間のワールド距離
    float floorSpacing =
        static_cast<float>(map.GetFloorDistance()) *
        cellSize.y;

    //==================================================
    // マルチライトシェーダーに設定

    ShaderList::SetShadowMatrix(
        fLightViewProjection,
        fInverseLightViewProjection,
        floorBaseWorld.y,
        floorSpacing,
        cellSize.y
    );

    //==================================================
    // シェーダー用に転置

    lightView = DirectX::XMMatrixTranspose(lightView);
    lightProjection =
        DirectX::XMMatrixTranspose(lightProjection);

    DirectX::XMFLOAT4X4 fLightView;
    DirectX::XMFLOAT4X4 fLightProjection;

    DirectX::XMStoreFloat4x4(
        &fLightView,
        lightView
    );

    DirectX::XMStoreFloat4x4(
        &fLightProjection,
        lightProjection
    );


    // 前フレームのシャドウマップ参照を解除
    // 深度テクスチャを描画先として使用するため
    ShaderList::GetPS(
        ShaderList::PS_MULTI_LIGHT
    )->SetTextureResource(1, nullptr);


    //==================================================
    // シャドウマップへの描画開始

    m_shadowMap.Begin();

    ShaderList::SetView(fLightView);
    ShaderList::SetProjection(fLightProjection);

    //==================================================
    // マップ内のモデルを光源から描画

    const std::vector<GridCell>& cells =
        grid.GetCells();

    const DirectX::XMFLOAT3 noRotation(
        0.0f, 0.0f, 0.0f
    );

    for (const GridCell& cell : cells)
    {
        if (!cell.IsWall() &&
            !cell.HasObject() &&
            !cell.HasFloor() &&
            !cell.HasPlayer() &&
            !cell.HasBomb())
        {
            continue;
        }

        DirectX::XMFLOAT3 worldPosition;

        if (!grid.GridToWorld(
            cell.GetPosition(),
            worldPosition))
        {
            continue;
        }

        // 床は影を落とさない
        /*if (cell.HasFloor())
        {
            DrawModel(
                m_pFloorModel,
                worldPosition,
                noRotation,
                true
            );
        }*/

        // 壁
        if (cell.IsWall())
        {
            DrawModel(
                m_pWallModel,
                worldPosition,
                noRotation,
                true
            );
        }

        // オブジェクト
        if (cell.HasObject())
        {
            Model* pModel = nullptr;

            switch (cell.GetObjectType())
            {
            case GridObjectType::Wall:
                pModel = m_pWallModel;
                break;

            case GridObjectType::NetworkServer:
                pModel = m_pNetworkServerModel;
                break;

            case GridObjectType::Generator:
                pModel = m_pGeneratorModel;
                break;

            case GridObjectType::Computer:
                pModel = m_pComputerModel;
                break;

            case GridObjectType::Pillar:
                pModel = m_pPillarModel;
                break;

            case GridObjectType::OilCan:
                pModel = m_pOilCanModel;
                break;

            case GridObjectType::Oil:
                pModel = m_pOilModel;
                break;

            case GridObjectType::Floor:
                pModel = nullptr;   //m_pFloorModel;
                break;

            case GridObjectType::Stage:
                pModel = m_pstageModel;
                break;
            }

            const GridObject* object =
                map.GetObjectAt(cell.GetPosition());

            if (object != nullptr)
            {
                DrawModel(
                    pModel,
                    worldPosition,
                    object->GetRotation(),
                    true
                );
            }
            else
            {
                DrawModel(
                    pModel,
                    worldPosition,
                    noRotation,
                    true
                );
            }
        }

        // プレイヤー
        if (cell.HasPlayer())
        {
            DrawModel(
                m_pPlayerModel,
                worldPosition,
                playerRotation,
                true
            );
        }

        // 爆弾
        if (cell.HasBomb())
        {
            const Bomb* pBomb =
                map.GetBombAt(cell.GetPosition());

            if (pBomb != nullptr)
            {
                Model* pModel = nullptr;

                switch (pBomb->GetType())
                {
                case BombType::Cube:
                    pModel = m_pCubeBombModel;
                    break;

                case BombType::WideCube:
                    pModel = m_pWideCubeBombModel;
                    break;

                case BombType::Cylinder:
                    pModel = m_pCylinderBombModel;
                    break;

                case BombType::VShape:
                    pModel = m_pVShapeBombModel;
                    break;

                case BombType::Circle:
                    pModel = m_pCircleBombModel;
                    break;

                case BombType::Cross:
                    pModel = m_pCrossBombModel;
                    break;

                case BombType::InvertedPyramid:
                    pModel = m_pInvertedPyramidBombModel;
                    break;
                }

                DrawModel(
                    pModel,
                    worldPosition,
                    pBomb->GetRotation(),
                    true
                );
            }
        }
    }

    //==================================================
    // シャドウマップへの描画終了

    m_shadowMap.End();

    // 完成したシャドウマップを通常描画に渡す
    ShaderList::GetPS(
        ShaderList::PS_MULTI_LIGHT
    )->SetTextureResource(
        1,
        m_shadowMap.GetDepthTexture()
    );
}


//==================================================
// マップの描画

// GridManagerからマップ情報を取得し、壁やオブジェクトを描画する
// view：カメラのビュー行列
// projection：カメラのプロジェクション行列
void MapRenderer::Draw(
    const Map& map,
    const DirectX::XMFLOAT4X4& view,
    const DirectX::XMFLOAT4X4& projection,
    const DirectX::XMFLOAT3& playerRotation)
{
    // GridManagerを取得
    const GridManager& grid = map.GetGridManager();

    // シャドウマップを作成

    DrawShadowMap(
        map,
        playerRotation
    );

    // 通常のカメラに戻す

    ShaderList::SetView(view);
    ShaderList::SetProjection(projection);


    // セル情報の取得

    // GridManagerからすべてのセルを取得する（読み取り専用）
    const std::vector<GridCell>& cells = grid.GetCells();

    // グリッド内のすべてのセルを順番に確認する
    for (const GridCell& cell : cells)
    {
        // 壁もオブジェクトもないセルは描画する必要がないためスキップする
        if (!cell.IsWall() && !cell.HasObject() && !cell.HasFloor() && !cell.HasPlayer() && !cell.HasBomb())
        {
            continue;
        }


        // ワールド座標への変換

        DirectX::XMFLOAT3 worldPosition;

        // セルのグリッド座標をワールド座標へ変換する
        if (!grid.GridToWorld(
            cell.GetPosition(),
            worldPosition))
        {
            // 座標変換に失敗した場合は、このセルを描画しない
            continue;
        }

        // 床を描画
        if (cell.HasFloor())
        {
            DirectX::XMFLOAT3 floorPosition = worldPosition;

            
            DrawModel(m_pFloorModel, floorPosition);
        }

        // 壁の描画

        // セルに壁がある場合は壁用モデルを描画する
        if (cell.IsWall())
        {
            DrawModel(m_pWallModel, worldPosition);
        }

        // オブジェクトの描画
        if (cell.HasObject())
        {
            Model* pModel = nullptr;

            switch (cell.GetObjectType())
            {
            case GridObjectType::Wall:
                pModel = m_pWallModel;
                break;

            case GridObjectType::NetworkServer:
                pModel = m_pNetworkServerModel;
                break;

            case GridObjectType::Generator:
                pModel = m_pGeneratorModel;
                break;

            case GridObjectType::Computer:
                pModel = m_pComputerModel;
                break;

            case GridObjectType::Pillar:
                pModel = m_pPillarModel;
                break;

            case GridObjectType::OilCan:
                pModel = m_pOilCanModel;
                break;

            case GridObjectType::Oil:
                pModel = m_pOilModel;
                break;

            case GridObjectType::Floor:
                pModel = m_pFloorModel;
                break;
            
            case GridObjectType::Stage:
                pModel = m_pstageModel;
                break;
            }

            // オブジェクト情報を取得
            const GridObject* object =
                map.GetObjectAt(cell.GetPosition());

            if (object != nullptr)
            {
                // オブジェクトの回転を取得して描画
                DrawModel(
                    pModel,
                    worldPosition,
                    object->GetRotation()
                );
            }
            else
            {
                DrawModel(pModel, worldPosition);
            }
        }

        // プレイヤーの描画
        if (cell.HasPlayer())
        {
            DirectX::XMFLOAT3 playerPos = worldPosition;

            DrawModel(
                m_pPlayerModel,
                playerPos,
                playerRotation
            );
        }

        //==================================================
        // 爆弾の描画

        if (cell.HasBomb())
        {
            // このマスに設置されている爆弾を取得
            const Bomb* pBomb =
                map.GetBombAt(cell.GetPosition());

            if (pBomb != nullptr)
            {
                Model* pModel = nullptr;

                // 爆弾の種類に応じてモデルを選択
                switch (pBomb->GetType())
                {
                case BombType::Cube:
                    pModel = m_pCubeBombModel;
                    break;

                case BombType::WideCube:
                    pModel = m_pWideCubeBombModel;
                    break;

                case BombType::Cylinder:
                    pModel = m_pCylinderBombModel;
                    break;

                case BombType::VShape:
                    pModel = m_pVShapeBombModel;
                    break;

                case BombType::Circle:
                    pModel = m_pCircleBombModel;
                    break;

                case BombType::Cross:
                    pModel = m_pCrossBombModel;
                    break;

                case BombType::InvertedPyramid:
                    pModel = m_pInvertedPyramidBombModel;
                    break;
                }

                // 爆弾の描画位置
                DirectX::XMFLOAT3 bombPosition = worldPosition;
                
                // 爆弾の回転を取得
                const DirectX::XMFLOAT3& rotation =
                    pBomb->GetRotation();

                // 回転を適用して描画
                DrawModel(
                    pModel,
                    bombPosition,
                    rotation
                );
            }
        }
      
    }
    //==================================================
    // 爆発範囲の描画
    // マップ全体の描画が終わってから一度だけ実行


    //==================================================
    // 当たり判定デバッグ表示

#ifdef _DEBUG

    // SHIFTキーが押されている間だけ表示
    if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
    {
        DrawCollisionBounds(
            map,
            view,
            projection
        );
    }

#endif

  // 爆発範囲の描画
    m_explosionRangeRenderer.Draw(
        map,
        view,
        projection
    );

    // 起爆スポットの描画
    DrawDetonationSpots(
        map,
        view,
        projection
    );
}

//==================================================
// 起爆スポットのワイヤー描画

void MapRenderer::DrawDetonationSpots(
    const Map& map,
    const DirectX::XMFLOAT4X4& view,
    const DirectX::XMFLOAT4X4& projection)
{
    const GridManager& grid = map.GetGridManager();

    // 起爆スポット一覧を取得
    const auto& spots = map.GetDetonationSpots();

    // カメラ設定
    Geometory::SetView(view);
    Geometory::SetProjection(projection);

    // ワイヤーの色（緑色）
    const DirectX::XMFLOAT4 color(
        0.0f, 1.0f, 0.2f, 1.0f
    );

    // 1マスの半分のサイズ
    const float halfSize = 0.5f;

    // 立方体の12本の辺
    static const int edges[12][2] =
    {
        { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 },
        { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },
        { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 }
    };

    bool hasLines = false;

    // 登録されている起爆スポットを確認
    for (const auto& spot : spots)
    {
        DirectX::XMFLOAT3 center;

        // グリッド座標からワールド座標に変換
        if (!grid.GridToWorld(spot.GetPosition(), center))
        {
            continue;
        }

        // 立方体の8頂点
        DirectX::XMFLOAT3 corners[8] =
        {
            { center.x - halfSize, center.y - halfSize, center.z - halfSize },
            { center.x + halfSize, center.y - halfSize, center.z - halfSize },
            { center.x + halfSize, center.y + halfSize, center.z - halfSize },
            { center.x - halfSize, center.y + halfSize, center.z - halfSize },

            { center.x - halfSize, center.y - halfSize, center.z + halfSize },
            { center.x + halfSize, center.y - halfSize, center.z + halfSize },
            { center.x + halfSize, center.y + halfSize, center.z + halfSize },
            { center.x - halfSize, center.y + halfSize, center.z + halfSize }
        };

        // 12本の辺を描画
        for (int i = 0; i < 12; ++i)
        {
            int a = edges[i][0];
            int b = edges[i][1];

            Geometory::AddLine(
                corners[a],
                corners[b],
                color
            );

            hasLines = true;
        }
    }

    // 線が存在する場合だけ描画
    if (hasLines)
    {
        Geometory::DrawLines();
    }
}


#ifdef _DEBUG

//==================================================
// 当たり判定のワイヤーフレーム描画

void MapRenderer::DrawCollisionBounds(
    const Map& map,
    const DirectX::XMFLOAT4X4& view,
    const DirectX::XMFLOAT4X4& projection)
{
    const GridManager& grid = map.GetGridManager();

    // 1マスあたりのワールドサイズ
    const DirectX::XMFLOAT3& cellSize =
        grid.GetCellSize();

    // 全セルを取得
    const std::vector<GridCell>& cells =
        grid.GetCells();

    // カメラ設定
    Geometory::SetView(view);
    Geometory::SetProjection(projection);

    // ワイヤーの色（オレンジ）
    const DirectX::XMFLOAT4 color(
        1.0f, 0.45f, 0.0f, 1.0f
    );

    // 直方体の12本の辺
    static const int edges[12][2] =
    {
        { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 },
        { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },
        { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 }
    };

    bool hasLines = false;

    //==================================================
    // オブジェクトを確認

    for (const GridCell& cell : cells)
    {
        // 壁でもオブジェクトでもない場合はスキップ
        if (!cell.IsWall() && !cell.HasObject())
        {
            continue;
        }

        // オブジェクトを取得
        const GridObject* object =
            map.GetObjectAt(cell.GetPosition());

        if (object == nullptr)
        {
            continue;
        }

        // 基準セル以外では描画しない
        // 複数マスのオブジェクトを二重描画しないため
        if (!(object->GetPosition() == cell.GetPosition()))
        {
            continue;
        }

        //==================================================
        // 1. 当たり判定サイズを取得

        const DirectX::XMINT3& size =
            object->GetCollisionSize();

        if (size.x <= 0 ||
            size.y <= 0 ||
            size.z <= 0)
        {
            continue;
        }

        //==================================================
        //  グリッド上の占有範囲を計算
        //==================================================
        // 実際に占有しているセルから範囲を取得

        GridPosition collisionMin;
        GridPosition collisionMax;

        bool foundOccupiedCell = false;

        // グリッド内の占有セルを確認
        for (const GridCell& occupiedCell : cells)
        {
            if (!occupiedCell.IsSolidOccupied())
            {
                continue;
            }

            // このオブジェクトが占有しているセルだけ取得
            if (occupiedCell.GetSolidOwnerPosition() !=
                object->GetPosition())
            {
                continue;
            }

            const GridPosition& p = occupiedCell.GetPosition();

            if (!foundOccupiedCell)
            {
                collisionMin = p;
                collisionMax = p;
                foundOccupiedCell = true;
            }
            else
            {
                collisionMin.Set(
                    (std::min)(collisionMin.GetX(), p.GetX()),
                    (std::min)(collisionMin.GetY(), p.GetY()),
                    (std::min)(collisionMin.GetZ(), p.GetZ())
                );

                collisionMax.Set(
                    (std::max)(collisionMax.GetX(), p.GetX()),
                    (std::max)(collisionMax.GetY(), p.GetY()),
                    (std::max)(collisionMax.GetZ(), p.GetZ())
                );
            }
        }

        if (!foundOccupiedCell)
        {
            continue;
        }
        //==================================================
        // 3. ワールド座標に変換

        DirectX::XMFLOAT3 minWorld;
        DirectX::XMFLOAT3 maxWorld;

        if (!grid.GridToWorld(collisionMin, minWorld) ||
            !grid.GridToWorld(collisionMax, maxWorld))
        {
            continue;
        }

        // X・Z方向はセル中心基準
        float halfX = cellSize.x * 0.5f;
        float halfZ = cellSize.z * 0.5f;

        // Y方向は底面基準
        float bottomY = minWorld.y;
        float topY = maxWorld.y + cellSize.y;

        //==================================================
        // 直方体の8頂点を作成

        DirectX::XMFLOAT3 corners[8] =
        {
            { minWorld.x - halfX, bottomY, minWorld.z - halfZ },
            { maxWorld.x + halfX, bottomY, minWorld.z - halfZ },
            { maxWorld.x + halfX, topY,    minWorld.z - halfZ },
            { minWorld.x - halfX, topY,    minWorld.z - halfZ },

            { minWorld.x - halfX, bottomY, maxWorld.z + halfZ },
            { maxWorld.x + halfX, bottomY, maxWorld.z + halfZ },
            { maxWorld.x + halfX, topY,    maxWorld.z + halfZ },
            { minWorld.x - halfX, topY,    maxWorld.z + halfZ }
        };

        //==================================================
        // 5. 12本の辺を描画

        for (int i = 0; i < 12; ++i)
        {
            int a = edges[i][0];
            int b = edges[i][1];

            Geometory::AddLine(
                corners[a],
                corners[b],
                color
            );

            hasLines = true;
        }
    }

    //==================================================
    // 6. 線をまとめて描画

    if (hasLines)
    {
        Geometory::DrawLines();
    }
}

#endif


//==================================================
// モデルの描画

// 指定したモデルを指定したワールド座標に描画する
// pModel：描画するモデル
// worldPosition：モデルを配置するワールド座標
//==================================================
// モデルの描画（回転なし）

void MapRenderer::DrawModel(
    Model* pModel,
    const DirectX::XMFLOAT3& worldPosition)
{
    // 回転なしで描画
    DirectX::XMFLOAT3 rotation(0.0f, 0.0f, 0.0f);

    DrawModel(
        pModel,
        worldPosition,
        rotation
    );
}


//==================================================
// モデルの描画（回転あり）

void MapRenderer::DrawModel(
    Model* pModel,
    const DirectX::XMFLOAT3& worldPosition,
    const DirectX::XMFLOAT3& rotation,
    bool shadowPass)
{
    if (pModel == nullptr)
    {
        return;
    }

    //==================================================
    // 度数法からラジアンに変換

    float pitch = DirectX::XMConvertToRadians(rotation.x);
    float yaw = DirectX::XMConvertToRadians(rotation.y);
    float roll = DirectX::XMConvertToRadians(rotation.z);


    //==================================================
    // ワールド行列の作成

    // 回転行列
    DirectX::XMMATRIX rot =
        DirectX::XMMatrixRotationRollPitchYaw(
            pitch,
            yaw,
            roll
        );

    //==================================================
    // 回転の基準点をモデルの中心にする

    // モデルの中心位置
    // 高さ1.0のモデル想定
    DirectX::XMFLOAT3 pivot(
        0.0f,
        0.5f,
        0.0f
    );

    // 原点を中心位置に移動
    DirectX::XMMATRIX moveToOrigin =
        DirectX::XMMatrixTranslation(
            -pivot.x,
            -pivot.y,
            -pivot.z
        );

    // 中心位置に戻す
    DirectX::XMMATRIX moveBack =
        DirectX::XMMatrixTranslation(
            pivot.x,
            pivot.y,
            pivot.z
        );

    // ワールド座標への移動
    DirectX::XMMATRIX trans =
        DirectX::XMMatrixTranslation(
            worldPosition.x,
            worldPosition.y,
            worldPosition.z
        );

    // 中心を基準に回転
    DirectX::XMMATRIX world =
        moveToOrigin *
        rot *
        moveBack *
        trans;

    //==================================================
    // ワールド行列の設定

    DirectX::XMFLOAT4X4 fWorld;

    DirectX::XMStoreFloat4x4(
        &fWorld,
        world
    );

    ShaderList::SetWorld(fWorld);


    //==================================================
    // シェーダーの設定

    pModel->SetVertexShader(
        ShaderList::GetVS(ShaderList::VS_WORLD)
    );

    // シャドウパスか通常描画かを切り替える
    pModel->SetPixelShader(
        ShaderList::GetPS(
            shadowPass
            ? ShaderList::PS_SHADOW
            : ShaderList::PS_MULTI_LIGHT
        )
    );


    //==================================================
    // メッシュの描画

    for (int i = 0; i < pModel->GetMeshNum(); ++i)
    {
        // 通常描画ではマテリアルを設定
        // シャドウパスではマテリアルは不要
        if (!shadowPass)
        {
            const Model::Mesh* mesh = pModel->GetMesh(i);

            Model::Material material =
                *pModel->GetMaterial(mesh->materialID);

            ShaderList::SetMaterial(material);
        }

        pModel->Draw(i);
    }
}