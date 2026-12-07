#include "Pillar.h"
#include "Effekseer/Effekseer.h"

Pillar::Pillar(const GridPosition& position)
    : GridObject(
        position,
        DirectX::XMINT3(
            COLLISION_WIDTH,
            COLLISION_HEIGHT,
            COLLISION_DEPTH
        )
    )
{
}

Pillar::~Pillar()
{
}

void Pillar::OnExplosion()
{
    //if (m_pEffect != nullptr)
    //{
    //    // Effect::Initialize() で登録したキー名 "Bomef.efkefc" を指定
    //    Effekseer::Handle handle = m_pEffect->Play("Bomef.efkefc", 0.0f, 0.0f, 0.0f);

    //    if (handle >= 0) // 無効ハンドルでないか確認
    //    {
    //        DirectX::XMFLOAT3 pos = { 0.0f, 0.0f, 4.0f }; // 必要に応じてPillar座標へ
    //        DirectX::XMFLOAT3 rot = { 0.0f, 0.0f, 0.0f };
    //        DirectX::XMFLOAT3 scale = { 0.5f, 0.5f, 0.5f };
    //        m_pEffect->SetTransform(handle, pos, rot, scale);
    //    }
    //}

    // 柱は爆発を受けると破壊される
    // 支えている床が落ちる処理は後で追加する
    Destroy();
}

GridObjectType Pillar::GetType() const
{
    return GridObjectType::Pillar;
}

std::unique_ptr<GridObject> Pillar::Clone() const
{
    return std::unique_ptr<GridObject>(
        new Pillar(*this)
    );
}