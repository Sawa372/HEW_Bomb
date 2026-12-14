#pragma once
#ifndef __VIDEO_PLAYER_H__
#define __VIDEO_PLAYER_H__

#include "DirectX.h"

#include <Windows.h>
#include <chrono>
#include <vector>
#include <xaudio2.h>

// Media Foundationのインターフェースはcpp側で使用する。
struct IMFSourceReader;
struct IMFSample;

//==============================================================
// MP4動画再生クラス（映像のみの初期試作版）
//
// ・Media Foundationで動画を読み込む
// ・デコードしたRGB32フレームを、固定のDirectX 11テクスチャへ転送する
// ・専用シェーダーで2D描画する
// ・既存のSprite / SpriteDrawer / ShaderListは変更しない
//==============================================================
class VideoPlayer
{
public:
    VideoPlayer();
    ~VideoPlayer();

    // DirectX初期化後に呼び出す
    HRESULT Initialize();

    // 動画を読み込む
    HRESULT Load(const wchar_t* filePath);
    HRESULT Load(const char* filePath);

    // 再生・停止
    HRESULT Play();
    void Stop();

    // 毎フレーム呼び出す
    void Update();

    // 画面中央にアスペクト比を維持して描画
    void Draw();

    // 指定した矩形へ描画（座標は画面左上原点のピクセル単位）
    void Draw(float x, float y, float width, float height);

    // 終了処理
    void Uninitialize();

    bool IsLoaded() const;
    bool IsPlaying() const;
    bool IsFinished() const;
    UINT GetVideoWidth() const;
    UINT GetVideoHeight() const;
    HRESULT GetLastError() const;

private:
    HRESULT InitializeMediaFoundation();
    HRESULT InitializeRenderer();
    HRESULT CreateVideoTexture();
    HRESULT ReadNextSample();
    HRESULT UploadPendingSample();
    HRESULT CompileShader(
        const char* source,
        const char* target,
        ID3DBlob** blob
    );
    void ReleaseVideo();

    // 音声
    HRESULT InitializeAudio();
    HRESULT ConfigureAudioStream();
    void ReleaseAudioStream();
    void ReleaseAudioEngine();

    HRESULT ReadNextAudioSample();
    HRESULT QueueAudioSamples(UINT32 targetBuffers);

private:
    // Media Foundation
    IMFSourceReader* m_pReader;
    IMFSample* m_pPendingSample;

    bool m_comInitialized;
    bool m_mediaFoundationStarted;

    // XAudio2
    IXAudio2* m_pXAudio2;
    IXAudio2MasteringVoice* m_pMasteringVoice;
    IXAudio2SourceVoice* m_pAudioVoice;

    // 音声バッファ
    struct AudioBufferData
    {
        std::vector<BYTE> data;
    };

    // XAudio2の再生完了通知を受け取る
    class AudioVoiceCallback : public IXAudio2VoiceCallback
    {
    public:
        void STDMETHODCALLTYPE OnVoiceProcessingPassStart(UINT32) override {}
        void STDMETHODCALLTYPE OnVoiceProcessingPassEnd() override {}
        void STDMETHODCALLTYPE OnStreamEnd() override {}
        void STDMETHODCALLTYPE OnBufferStart(void*) override {}

        // 再生が終わったバッファのメモリを解放
        void STDMETHODCALLTYPE OnBufferEnd(void* context) override
        {
            delete static_cast<AudioBufferData*>(context);
        }

        void STDMETHODCALLTYPE OnLoopEnd(void*) override {}
        void STDMETHODCALLTYPE OnVoiceError(void*, HRESULT) override {}
    };

    AudioVoiceCallback m_audioCallback;
    bool m_audioEndOfStream;

    // 音声フォーマット
    WAVEFORMATEX m_audioFormat;
    bool m_audioStreamAvailable;

    // DirectX 11
    ID3D11Texture2D* m_pVideoTexture;
    ID3D11ShaderResourceView* m_pVideoSRV;
    ID3D11VertexShader* m_pVertexShader;
    ID3D11PixelShader* m_pPixelShader;
    ID3D11Buffer* m_pDrawConstantBuffer;
    ID3D11SamplerState* m_pSamplerState;
    ID3D11RasterizerState* m_pRasterizerState;

    // 動画情報
    UINT m_width;
    UINT m_height;
    LONG m_stride;
    std::vector<BYTE> m_frameBuffer;

    // 再生状態
    bool m_initialized;
    bool m_loaded;
    bool m_playing;
    bool m_finished;
    bool m_hasFrame;
    bool m_hasFirstTimestamp;

    LONGLONG m_firstTimestamp;
    LONGLONG m_pendingTimestamp;
    std::chrono::steady_clock::time_point m_playStartTime;

    HRESULT m_lastError;
};

#endif // __VIDEO_PLAYER_H__
