#pragma once

#include "Effekseer/Effekseer.h"
#include "Effekseer/EffekseerRendererDX11.h"
#include <DirectXMath.h>
#include <string>
#include <unordered_map>

//==================================================
// Effekseerのエフェクト読み込み・再生・座標更新・描画を
// 一括管理するクラス。
// 基本的にはシーン側（SceneGame等）で1インスタンス保持して使う。
//==================================================
class EffectManager
{
public:
    EffectManager();
    ~EffectManager();

    //----------------------------------------------
    // 初期化・終了処理
    //----------------------------------------------

    // EffekseerのManagerとRenderer（DX11）を初期化する。
    // シーン開始時など、エフェクトを使う前に必ず1回呼ぶ。
    // maxSprites: 同時に描画できるスプライト/パーティクルの上限数（目安: 8000）
    // 戻り値: 成功したら true、失敗したら false
    bool Initialize(int maxSprites = 8000);

    // 読み込んだエフェクトや再生中のエフェクトを破棄して終了する。
    // シーン終了時やデストラクタから呼ぶ。
    void Finalize();

    //----------------------------------------------
    // エフェクトファイルの読み込み・取得
    //----------------------------------------------

    // .efkefc ファイルを読み込み、文字列キー（例: "Explosion"）で登録する。
    // 毎フレーム呼ばず、初期化時にまとめて読み込むのがおすすめ。
    // key: 再生時や取得時に使う識別名
    // filePath: エフェクトファイルのパス（u"..." の UTF-16 文字列で指定）
    // 戻り値: 読み込み成功なら true
    bool Load(const std::string& key, const char16_t* filePath);

    // 登録済みのエフェクトデータを取得する（見つからない場合は nullptr）。
    Effekseer::EffectRef GetEffect(const std::string& key) const;

    //----------------------------------------------
    // 再生・停止・行列更新
    //----------------------------------------------

    // 指定したキーのエフェクトを座標 (x, y, z) で再生する。
    // 戻り値: 再生中エフェクトを識別するハンドル。
    //         再生後に動かしたり止めたりしたい場合は変数に保存しておく。
    //         再生失敗時は -1 を返す。
    Effekseer::Handle Play(const std::string& key, float x, float y, float z);

    // XMFLOAT3 で座標を指定して再生するオーバーロード。
    Effekseer::Handle Play(const std::string& key, const DirectX::XMFLOAT3& pos);

    // 指定したハンドル（再生中の個別エフェクト）を停止する。
    // すでに再生が終わっているハンドルを渡しても安全に無視される。
    void Stop(Effekseer::Handle handle);

    // 現在再生中のすべてのエフェクトを停止する。
    void StopAll();

    // 再生中エフェクトの「位置・回転・拡大率」をまとめて更新する。
    // 動くオブジェクト（プレイヤー、爆弾、弾など）にエフェクトを追従させたい時に毎フレーム呼ぶ。
    // handle: Play() で取得したハンドル
    // pos: ワールド座標
    // rotDeg: 回転角度（度数法: 0?360度など。内部でラジアンに変換する）
    // scale: 拡大率（デフォルトは等倍 1.0f）
    void SetTransform(
        Effekseer::Handle handle,
        const DirectX::XMFLOAT3& pos,
        const DirectX::XMFLOAT3& rotDeg,
        const DirectX::XMFLOAT3& scale = DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f)
    );

    //----------------------------------------------
    // 更新・描画
    //----------------------------------------------

    // エフェクトのアニメーションや移動などを進める。
    // シーンの Update() 内で毎フレーム呼ぶ。
    // deltaTime: 前フレームからの経過時間（秒）。固定60fps前提なら 1.0f / 60.0f。
    void Update(float deltaTime = 1.0f / 60.0f);

    // カメラ情報をもとにエフェクトを描画する。
    // 3Dマップやキャラクター描画の後、半透明オブジェクトの描画タイミングに合わせて呼ぶ。
    // camPos: カメラ位置
    // camLook: カメラの注視点
    // fovy, aspect, nearZ, farZ: 透視投影のパラメータ
    void Draw(
        const DirectX::XMFLOAT3& camPos,
        const DirectX::XMFLOAT3& camLook,
        float fovy,
        float aspect,
        float nearZ,
        float farZ
    );

    // 生の Effekseer::Manager を直接触りたい場合用のアクセサ
    // （細かいパラメータ変更などを独自に行いたい場合に使用）
    Effekseer::ManagerRef GetManager() const { return m_efkManager; }

private:
    Effekseer::ManagerRef m_efkManager;                                // エフェクト管理本体
    EffekseerRendererDX11::RendererRef m_efkRenderer;                 // DirectX11用レンダラー
    std::unordered_map<std::string, Effekseer::EffectRef> m_effects; // キー -> エフェクトの辞書
    float m_elapsedTime = 0.0f;                                        // 経過時間（シェーダー時間同期用）
};