#include "VideoPlayer.h"
#include "Texture.h"

#include <Windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "xaudio2.lib")

namespace
{
    struct VideoDrawConstants
    {
        float rect[4];      // x, y, width, height
        float screen[2];    // screen width, height
        float padding[2];
    };

    const char* g_videoVS = R"HLSL(
cbuffer DrawParam : register(b0)
{
    float4 rect;
    float2 screen;
    float2 padding;
};

struct VS_OUT
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

VS_OUT main(uint vertexID : SV_VertexID)
{
    VS_OUT output;
    float2 corner;

    // Triangle strip: 左上、右上、左下、右下
    if (vertexID == 0)      corner = float2(0.0f, 0.0f);
    else if (vertexID == 1) corner = float2(1.0f, 0.0f);
    else if (vertexID == 2) corner = float2(0.0f, 1.0f);
    else                    corner = float2(1.0f, 1.0f);

    float2 pixel = rect.xy + corner * rect.zw;

    float2 ndc;
    ndc.x = (pixel.x / screen.x) * 2.0f - 1.0f;
    ndc.y = 1.0f - (pixel.y / screen.y) * 2.0f;

    output.position = float4(ndc, 0.0f, 1.0f);
    output.uv = corner;
    return output;
}
)HLSL";

    const char* g_videoPS = R"HLSL(
Texture2D videoTexture : register(t0);
SamplerState videoSampler : register(s0);

struct PS_IN
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

float4 main(PS_IN input) : SV_TARGET
{
    return videoTexture.Sample(videoSampler, input.uv);
}
)HLSL";
}

VideoPlayer::VideoPlayer()
    : m_pReader(nullptr)
    , m_pPendingSample(nullptr)
    , m_comInitialized(false)
    , m_mediaFoundationStarted(false)
    , m_pVideoTexture(nullptr)
    , m_pVideoSRV(nullptr)
    , m_pVertexShader(nullptr)
    , m_pPixelShader(nullptr)
    , m_pDrawConstantBuffer(nullptr)
    , m_pSamplerState(nullptr)
    , m_pRasterizerState(nullptr)
    , m_width(0)
    , m_height(0)
    , m_stride(0)
    , m_initialized(false)
    , m_loaded(false)
    , m_playing(false)
    , m_finished(false)
    , m_hasFrame(false)
    , m_hasFirstTimestamp(false)
    , m_firstTimestamp(0)
    , m_pendingTimestamp(0)
    , m_lastError(S_OK)
    , m_pXAudio2(nullptr)
    , m_pMasteringVoice(nullptr)
    , m_pAudioVoice(nullptr)
    , m_audioFormat{}
    , m_audioStreamAvailable(false)
    , m_audioEndOfStream(false)
{
}

VideoPlayer::~VideoPlayer()
{
    Uninitialize();
}

HRESULT VideoPlayer::Initialize()
{
    if (m_initialized)
    {
        return S_OK;
    }

    if (GetDevice() == nullptr || GetContext() == nullptr)
    {
        m_lastError = E_FAIL;
        return m_lastError;
    }

    HRESULT hr = InitializeMediaFoundation();
    if (FAILED(hr))
    {
        m_lastError = hr;
        Uninitialize();
        return hr;
    }

    hr = InitializeRenderer();
    if (FAILED(hr))
    {
        m_lastError = hr;
        Uninitialize();
        return hr;
    }

    hr = InitializeAudio();

    if (FAILED(hr))
    {
        m_lastError = hr;
        Uninitialize();
        return hr;
    }

    m_initialized = true;
    m_lastError = S_OK;
    return S_OK;
}

HRESULT VideoPlayer::InitializeMediaFoundation()
{
    // Source Readerを使用するスレッドのCOMを初期化する。
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    if (SUCCEEDED(hr))
    {
        m_comInitialized = true;
    }
    else if (hr != RPC_E_CHANGED_MODE)
    {
        return hr;
    }

    hr = MFStartup(MF_VERSION, MFSTARTUP_FULL);
    if (FAILED(hr))
    {
        return hr;
    }

    m_mediaFoundationStarted = true;
    return S_OK;
}

HRESULT VideoPlayer::InitializeAudio()
{
    // XAudio2エンジンを作成
    HRESULT hr = XAudio2Create(
        &m_pXAudio2,
        0,
        XAUDIO2_DEFAULT_PROCESSOR
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // マスターボイスを作成
    // 音声を最終的にスピーカーへ出力するためのもの
    hr = m_pXAudio2->CreateMasteringVoice(
        &m_pMasteringVoice
    );

    if (FAILED(hr))
    {
        SAFE_RELEASE(m_pXAudio2);
        return hr;
    }

    return S_OK;
}

HRESULT VideoPlayer::CompileShader(
    const char* source,
    const char* target,
    ID3DBlob** blob)
{
    if (source == nullptr || target == nullptr || blob == nullptr)
    {
        return E_INVALIDARG;
    }

    *blob = nullptr;
    ID3DBlob* errorBlob = nullptr;

    HRESULT hr = D3DCompile(
        source,
        std::strlen(source),
        nullptr,
        nullptr,
        nullptr,
        "main",
        target,
        D3DCOMPILE_ENABLE_STRICTNESS,
        0,
        blob,
        &errorBlob
    );

    if (FAILED(hr) && errorBlob != nullptr)
    {
        OutputDebugStringA(
            static_cast<const char*>(errorBlob->GetBufferPointer())
        );
    }

    SAFE_RELEASE(errorBlob);
    return hr;
}

HRESULT VideoPlayer::InitializeRenderer()
{
    ID3D11Device* device = GetDevice();
    if (device == nullptr)
    {
        return E_FAIL;
    }

    HRESULT hr = E_FAIL;
    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;

    hr = CompileShader(g_videoVS, "vs_5_0", &vsBlob);
    if (FAILED(hr))
    {
        SAFE_RELEASE(vsBlob);
        return hr;
    }

    hr = CompileShader(g_videoPS, "ps_5_0", &psBlob);
    if (FAILED(hr))
    {
        SAFE_RELEASE(vsBlob);
        SAFE_RELEASE(psBlob);
        return hr;
    }

    hr = device->CreateVertexShader(
        vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        nullptr,
        &m_pVertexShader
    );

    if (SUCCEEDED(hr))
    {
        hr = device->CreatePixelShader(
            psBlob->GetBufferPointer(),
            psBlob->GetBufferSize(),
            nullptr,
            &m_pPixelShader
        );
    }

    SAFE_RELEASE(vsBlob);
    SAFE_RELEASE(psBlob);

    if (FAILED(hr))
    {
        return hr;
    }

    // 定数バッファ
    D3D11_BUFFER_DESC bufferDesc = {};
    bufferDesc.ByteWidth = sizeof(VideoDrawConstants);
    bufferDesc.Usage = D3D11_USAGE_DEFAULT;
    bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    hr = device->CreateBuffer(
        &bufferDesc,
        nullptr,
        &m_pDrawConstantBuffer
    );
    if (FAILED(hr))
    {
        return hr;
    }

    // 動画用サンプラー
    D3D11_SAMPLER_DESC samplerDesc = {};
    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.MinLOD = 0.0f;
    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

    hr = device->CreateSamplerState(
        &samplerDesc,
        &m_pSamplerState
    );
    if (FAILED(hr))
    {
        return hr;
    }

    // 2D動画描画用。既存のラスタライザーステートは変更しない。
    D3D11_RASTERIZER_DESC rasterizerDesc = {};
    rasterizerDesc.FillMode = D3D11_FILL_SOLID;
    rasterizerDesc.CullMode = D3D11_CULL_NONE;
    rasterizerDesc.DepthClipEnable = TRUE;

    hr = device->CreateRasterizerState(
        &rasterizerDesc,
        &m_pRasterizerState
    );

    return hr;
}

HRESULT VideoPlayer::Load(const char* filePath)
{
    if (filePath == nullptr)
    {
        m_lastError = E_INVALIDARG;
        return m_lastError;
    }

    int charCount = MultiByteToWideChar(
        CP_ACP,
        0,
        filePath,
        -1,
        nullptr,
        0
    );

    if (charCount <= 0)
    {
        m_lastError = HRESULT_FROM_WIN32(GetLastError());
        return m_lastError;
    }

    std::vector<wchar_t> widePath(static_cast<size_t>(charCount));
    if (MultiByteToWideChar(
        CP_ACP,
        0,
        filePath,
        -1,
        widePath.data(),
        charCount
    ) == 0)
    {
        m_lastError = HRESULT_FROM_WIN32(GetLastError());
        return m_lastError;
    }

    return Load(widePath.data());
}

HRESULT VideoPlayer::Load(const wchar_t* filePath)
{
    if (!m_initialized)
    {
        m_lastError = E_FAIL;
        return m_lastError;
    }

    if (filePath == nullptr || filePath[0] == L'\0')
    {
        m_lastError = E_INVALIDARG;
        return m_lastError;
    }

    ReleaseVideo();

    // RGB32への色変換をSource Readerに任せる。
    // この属性による変換はソフトウェア処理なので、初回は低解像度の
    // テスト動画で動作を確認し、必要に応じてD3D11デコード経路へ拡張する。
    IMFAttributes* readerAttributes = nullptr;
    HRESULT hr = MFCreateAttributes(&readerAttributes, 1);
    if (FAILED(hr))
    {
        m_lastError = hr;
        return hr;
    }

    hr = readerAttributes->SetUINT32(
        MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING,
        TRUE
    );
    if (SUCCEEDED(hr))
    {
        hr = MFCreateSourceReaderFromURL(
            filePath,
            readerAttributes,
            &m_pReader
        );
    }
    SAFE_RELEASE(readerAttributes);

    if (FAILED(hr))
    {
        m_lastError = hr;
        return hr;
    }

    // 音声などは選択せず、今回は映像ストリームだけを扱う。
    hr = m_pReader->SetStreamSelection(
        MF_SOURCE_READER_ALL_STREAMS,
        FALSE
    );
    if (FAILED(hr))
    {
        ReleaseVideo();
        m_lastError = hr;
        return hr;
    }

    hr = m_pReader->SetStreamSelection(
        MF_SOURCE_READER_FIRST_VIDEO_STREAM,
        TRUE
    );
    if (FAILED(hr))
    {
        ReleaseVideo();
        m_lastError = hr;
        return hr;
    }

    // 音声ストリームを有効にする
    hr = m_pReader->SetStreamSelection(
        MF_SOURCE_READER_FIRST_AUDIO_STREAM,
        TRUE
    );

    // 音声がない動画も読み込めるようにする
    if (hr == MF_E_INVALIDSTREAMNUMBER)
    {
        m_audioStreamAvailable = false;
    }
    else if (FAILED(hr))
    {
        ReleaseVideo();
        m_lastError = hr;
        return hr;
    }
    else
    {
        m_audioStreamAvailable = true;

        // PCM形式に設定してXAudio2の再生準備をする
        hr = ConfigureAudioStream();

        if (FAILED(hr))
        {
            ReleaseVideo();
            m_lastError = hr;
            return hr;
        }
    }

    // Source ReaderからRGB32形式でフレームを受け取る。
    // 動画再生中に毎回テクスチャを作り直さず、固定テクスチャを更新する。
    IMFMediaType* mediaType = nullptr;
    hr = MFCreateMediaType(&mediaType);
    if (FAILED(hr))
    {
        ReleaseVideo();
        m_lastError = hr;
        return hr;
    }

    hr = mediaType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    if (SUCCEEDED(hr))
    {
        hr = mediaType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
    }
    if (SUCCEEDED(hr))
    {
        hr = mediaType->SetUINT32(
            MF_MT_INTERLACE_MODE,
            MFVideoInterlace_Progressive
        );
    }

    if (SUCCEEDED(hr))
    {
        hr = m_pReader->SetCurrentMediaType(
            MF_SOURCE_READER_FIRST_VIDEO_STREAM,
            nullptr,
            mediaType
        );
    }

    SAFE_RELEASE(mediaType);

    if (FAILED(hr))
    {
        ReleaseVideo();
        m_lastError = hr;
        return hr;
    }

    IMFMediaType* currentType = nullptr;
    hr = m_pReader->GetCurrentMediaType(
        MF_SOURCE_READER_FIRST_VIDEO_STREAM,
        &currentType
    );
    if (FAILED(hr))
    {
        ReleaseVideo();
        m_lastError = hr;
        return hr;
    }

    UINT32 width = 0;
    UINT32 height = 0;
    hr = MFGetAttributeSize(
        currentType,
        MF_MT_FRAME_SIZE,
        &width,
        &height
    );

    if (FAILED(hr) || width == 0 || height == 0)
    {
        SAFE_RELEASE(currentType);
        ReleaseVideo();
        m_lastError = FAILED(hr) ? hr : E_FAIL;
        return m_lastError;
    }

    m_width = width;
    m_height = height;

    // MF_MT_DEFAULT_STRIDEはUINT32で格納されるが、符号付き値として扱う。
    UINT32 strideValue = 0;
    hr = currentType->GetUINT32(
        MF_MT_DEFAULT_STRIDE,
        &strideValue
    );

    if (SUCCEEDED(hr))
    {
        m_stride = static_cast<LONG>(strideValue);
    }
    else
    {
        // RGB32は1画素4バイト。属性がない場合は標準ストライドを使う。
        if (m_width > static_cast<UINT>((std::numeric_limits<LONG>::max)() / 4))
        {
            SAFE_RELEASE(currentType);
            ReleaseVideo();
            m_lastError = E_INVALIDARG;
            return m_lastError;
        }
        m_stride = static_cast<LONG>(m_width * 4);
    }

    SAFE_RELEASE(currentType);

    if (m_stride == 0)
    {
        ReleaseVideo();
        m_lastError = E_FAIL;
        return m_lastError;
    }

    hr = CreateVideoTexture();
    if (FAILED(hr))
    {
        ReleaseVideo();
        m_lastError = hr;
        return hr;
    }

    const size_t rowBytes = static_cast<size_t>(m_width) * 4;
    if (m_height > 0 && rowBytes > (std::numeric_limits<size_t>::max)() / m_height)
    {
        ReleaseVideo();
        m_lastError = E_OUTOFMEMORY;
        return m_lastError;
    }

    try
    {
        m_frameBuffer.resize(rowBytes * m_height);
    }
    catch (...)
    {
        ReleaseVideo();
        m_lastError = E_OUTOFMEMORY;
        return m_lastError;
    }

    m_loaded = true;
    m_playing = false;
    m_finished = false;
    m_hasFrame = false;
    m_hasFirstTimestamp = false;
    m_firstTimestamp = 0;
    m_pendingTimestamp = 0;
    m_lastError = S_OK;

    return S_OK;
}

HRESULT VideoPlayer::CreateVideoTexture()
{
    ID3D11Device* device = GetDevice();
    if (device == nullptr || m_width == 0 || m_height == 0)
    {
        return E_FAIL;
    }

    SAFE_RELEASE(m_pVideoSRV);
    SAFE_RELEASE(m_pVideoTexture);

    D3D11_TEXTURE2D_DESC textureDesc = {};
    textureDesc.Width = m_width;
    textureDesc.Height = m_height;
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;
    textureDesc.Format = DXGI_FORMAT_B8G8R8X8_UNORM;
    textureDesc.SampleDesc.Count = 1;
    textureDesc.Usage = D3D11_USAGE_DEFAULT;
    textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    HRESULT hr = device->CreateTexture2D(
        &textureDesc,
        nullptr,
        &m_pVideoTexture
    );
    if (FAILED(hr))
    {
        return hr;
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = textureDesc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MostDetailedMip = 0;
    srvDesc.Texture2D.MipLevels = 1;

    hr = device->CreateShaderResourceView(
        m_pVideoTexture,
        &srvDesc,
        &m_pVideoSRV
    );

    if (FAILED(hr))
    {
        SAFE_RELEASE(m_pVideoTexture);
        return hr;
    }

    return S_OK;
}

HRESULT VideoPlayer::Play()
{
    if (m_playing)
    {
        return S_OK;
    }

    if (!m_loaded || m_pReader == nullptr)
    {
        m_lastError = E_FAIL;
        return m_lastError;
    }

    // 終了後にPlayされた場合は先頭へ戻す。
    if (m_finished)
    {
        PROPVARIANT position;
        PropVariantInit(&position);
        position.vt = VT_I8;
        position.hVal.QuadPart = 0;

        HRESULT seekHr = m_pReader->SetCurrentPosition(
            GUID_NULL,
            position
        );

        PropVariantClear(&position);

        if (FAILED(seekHr))
        {
            m_lastError = seekHr;
            return seekHr;
        }

        SAFE_RELEASE(m_pPendingSample);
        m_finished = false;
        m_hasFrame = false;
        m_hasFirstTimestamp = false;
        m_firstTimestamp = 0;
    }

    // 前回の音声バッファを停止・削除
    if (m_pAudioVoice != nullptr)
    {
        m_pAudioVoice->Stop(0);
        m_pAudioVoice->FlushSourceBuffers();
    }

    m_audioEndOfStream = false;

    // 音声を先読みする
    if (m_audioStreamAvailable && m_pAudioVoice != nullptr)
    {
        HRESULT hr = QueueAudioSamples(6);

        if (FAILED(hr))
        {
            m_lastError = hr;
            return hr;
        }

        XAUDIO2_VOICE_STATE state = {};
        m_pAudioVoice->GetState(&state, 0);

        // 音声データが用意できたら再生開始
        if (state.BuffersQueued > 0)
        {
            hr = m_pAudioVoice->Start(0);

            if (FAILED(hr))
            {
                m_lastError = hr;
                return hr;
            }
        }
    }

    // 音声と映像の再生開始時刻を合わせる
    m_playStartTime = std::chrono::steady_clock::now();

    m_playing = true;
    m_lastError = S_OK;

    return S_OK;
}

HRESULT VideoPlayer::ConfigureAudioStream()
{
    if (m_pReader == nullptr || m_pXAudio2 == nullptr)
    {
        return E_FAIL;
    }

    IMFMediaType* mediaType = nullptr;

    HRESULT hr = MFCreateMediaType(&mediaType);

    if (FAILED(hr))
    {
        return hr;
    }

    // 音声データを指定
    hr = mediaType->SetGUID(
        MF_MT_MAJOR_TYPE,
        MFMediaType_Audio
    );

    if (SUCCEEDED(hr))
    {
        // PCM形式に変換して取得する
        hr = mediaType->SetGUID(
            MF_MT_SUBTYPE,
            MFAudioFormat_PCM
        );
    }

    if (SUCCEEDED(hr))
    {
        hr = m_pReader->SetCurrentMediaType(
            MF_SOURCE_READER_FIRST_AUDIO_STREAM,
            nullptr,
            mediaType
        );
    }

    SAFE_RELEASE(mediaType);

    if (FAILED(hr))
    {
        return hr;
    }

    // 実際に設定された音声形式を取得する
    IMFMediaType* currentType = nullptr;

    hr = m_pReader->GetCurrentMediaType(
        MF_SOURCE_READER_FIRST_AUDIO_STREAM,
        &currentType
    );

    if (FAILED(hr))
    {
        return hr;
    }

    UINT32 channels = 0;
    UINT32 sampleRate = 0;
    UINT32 bitsPerSample = 0;

    hr = currentType->GetUINT32(
        MF_MT_AUDIO_NUM_CHANNELS,
        &channels
    );

    if (SUCCEEDED(hr))
    {
        hr = currentType->GetUINT32(
            MF_MT_AUDIO_SAMPLES_PER_SECOND,
            &sampleRate
        );
    }

    if (SUCCEEDED(hr))
    {
        hr = currentType->GetUINT32(
            MF_MT_AUDIO_BITS_PER_SAMPLE,
            &bitsPerSample
        );
    }

    SAFE_RELEASE(currentType);

    if (FAILED(hr))
    {
        return hr;
    }

    // 音声形式の値を検証
    if (channels == 0 ||
        sampleRate == 0 ||
        bitsPerSample == 0 ||
        bitsPerSample % 8 != 0)
    {
        return E_FAIL;
    }

    const UINT64 blockAlign =
        static_cast<UINT64>(channels) *
        (bitsPerSample / 8);

    const UINT64 averageBytes =
        static_cast<UINT64>(sampleRate) * blockAlign;

    if (blockAlign > (std::numeric_limits<WORD>::max)() ||
        averageBytes > (std::numeric_limits<DWORD>::max)())
    {
        return E_FAIL;
    }

    // XAudio2用の音声形式を作る
    m_audioFormat = {};

    m_audioFormat.wFormatTag = WAVE_FORMAT_PCM;
    m_audioFormat.nChannels = static_cast<WORD>(channels);
    m_audioFormat.nSamplesPerSec = sampleRate;
    m_audioFormat.wBitsPerSample =
        static_cast<WORD>(bitsPerSample);

    m_audioFormat.nBlockAlign =
        static_cast<WORD>(blockAlign);

    m_audioFormat.nAvgBytesPerSec =
        static_cast<DWORD>(averageBytes);

    m_audioFormat.cbSize = 0;

    // 音声を再生するためのSourceVoiceを作成
    hr = m_pXAudio2->CreateSourceVoice(
        &m_pAudioVoice,
        &m_audioFormat,
        0,
        XAUDIO2_DEFAULT_FREQ_RATIO,
        &m_audioCallback,
        nullptr,
        nullptr
    );

    if (FAILED(hr))
    {
        return hr;
    }

    m_audioStreamAvailable = true;

    return S_OK;
}

void VideoPlayer::Stop()
{
    m_playing = false;
    SAFE_RELEASE(m_pPendingSample);

    if (m_pAudioVoice != nullptr)
    {
        m_pAudioVoice->Stop(0);
        m_pAudioVoice->FlushSourceBuffers();
    }

    m_audioEndOfStream = false;

    if (m_pReader != nullptr && m_loaded)
    {
        PROPVARIANT position;
        PropVariantInit(&position);
        position.vt = VT_I8;
        position.hVal.QuadPart = 0;

        m_lastError = m_pReader->SetCurrentPosition(
            GUID_NULL,
            position
        );

        PropVariantClear(&position);
    }

    m_finished = false;
    m_hasFrame = false;
    m_hasFirstTimestamp = false;
    m_firstTimestamp = 0;
    m_pendingTimestamp = 0;
}

HRESULT VideoPlayer::ReadNextSample()
{
    if (m_pReader == nullptr)
    {
        return E_FAIL;
    }

    DWORD actualStreamIndex = 0;
    DWORD flags = 0;
    LONGLONG timestamp = 0;
    IMFSample* sample = nullptr;

    HRESULT hr = m_pReader->ReadSample(
        MF_SOURCE_READER_FIRST_VIDEO_STREAM,
        0,
        &actualStreamIndex,
        &flags,
        &timestamp,
        &sample
    );

    if (FAILED(hr))
    {
        SAFE_RELEASE(sample);
        return hr;
    }

    if ((flags & MF_SOURCE_READERF_ERROR) != 0)
    {
        SAFE_RELEASE(sample);
        return E_FAIL;
    }

    if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0)
    {
        SAFE_RELEASE(sample);
        m_finished = true;
        m_playing = false;
        return S_FALSE;
    }

    if (sample != nullptr)
    {
        m_pPendingSample = sample;
        m_pendingTimestamp = timestamp;

        if (!m_hasFirstTimestamp)
        {
            m_firstTimestamp = timestamp;
            m_hasFirstTimestamp = true;
        }
    }

    return S_OK;
}

HRESULT VideoPlayer::UploadPendingSample()
{
    if (m_pPendingSample == nullptr ||
        m_pVideoTexture == nullptr ||
        m_width == 0 ||
        m_height == 0)
    {
        return E_FAIL;
    }

    IMFMediaBuffer* mediaBuffer = nullptr;
    HRESULT hr = m_pPendingSample->ConvertToContiguousBuffer(&mediaBuffer);
    if (FAILED(hr))
    {
        return hr;
    }

    BYTE* sourceData = nullptr;
    DWORD maxLength = 0;
    DWORD currentLength = 0;

    hr = mediaBuffer->Lock(
        &sourceData,
        &maxLength,
        &currentLength
    );

    if (FAILED(hr))
    {
        SAFE_RELEASE(mediaBuffer);
        return hr;
    }

    const size_t rowBytes = static_cast<size_t>(m_width) * 4;
    const LONG absStrideLong = (m_stride < 0) ? -m_stride : m_stride;
    const size_t absStride = static_cast<size_t>(absStrideLong);

    if (absStride < rowBytes)
    {
        hr = E_FAIL;
    }
    else
    {
        const size_t requiredBytes =
            absStride * static_cast<size_t>(m_height - 1) + rowBytes;

        if (requiredBytes > currentLength || sourceData == nullptr)
        {
            hr = E_FAIL;
        }
        else
        {
            // 正のstrideはtop-down、負のstrideはbottom-up。
            // DirectXテクスチャへ上から順番にコピーする。
            const BYTE* firstRow = sourceData;
            if (m_stride < 0)
            {
                firstRow += absStride * static_cast<size_t>(m_height - 1);
            }

            for (UINT y = 0; y < m_height; ++y)
            {
                const BYTE* sourceRow = firstRow +
                    static_cast<std::ptrdiff_t>(y) * m_stride;

                BYTE* destinationRow =
                    m_frameBuffer.data() + rowBytes * y;

                std::memcpy(destinationRow, sourceRow, rowBytes);
            }
        }
    }

    HRESULT unlockHr = mediaBuffer->Unlock();
    SAFE_RELEASE(mediaBuffer);

    if (FAILED(hr))
    {
        return hr;
    }
    if (FAILED(unlockHr))
    {
        return unlockHr;
    }

    ID3D11DeviceContext* context = GetContext();
    if (context == nullptr)
    {
        return E_FAIL;
    }

    // Draw()終了時には元のSRVへ戻しているため、ここでは既存の描画状態を触らず更新する。
    context->UpdateSubresource(
        m_pVideoTexture,
        0,
        nullptr,
        m_frameBuffer.data(),
        static_cast<UINT>(rowBytes),
        0
    );

    m_hasFrame = true;
    return S_OK;
}

void VideoPlayer::Update()
{
    if (!m_playing || !m_loaded || m_pReader == nullptr)
    {
        return;
    }

    if (!m_playing || !m_loaded || m_pReader == nullptr)
    {
        return;
    }

    // 音声バッファを補充
    if (m_audioStreamAvailable &&
        m_pAudioVoice != nullptr &&
        !m_audioEndOfStream)
    {
        HRESULT audioHr = QueueAudioSamples(6);

        if (FAILED(audioHr))
        {
            m_lastError = audioHr;
            m_playing = false;

            m_pAudioVoice->Stop(0);
            return;
        }
    }

    // まだ次のサンプルを持っていなければ1つ読み込む。
    if (m_pPendingSample == nullptr)
    {
        HRESULT hr = ReadNextSample();
        if (FAILED(hr))
        {
            m_lastError = hr;
            m_playing = false;
            return;
        }

        if (hr == S_FALSE || m_pPendingSample == nullptr)
        {
            return;
        }
    }

    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
        now - m_playStartTime
    ).count() / 100;

    LONGLONG sampleTime = m_pendingTimestamp - m_firstTimestamp;
    if (sampleTime < 0)
    {
        sampleTime = 0;
    }

    // 動画のタイムスタンプに達するまで、読み込んだフレームを保持する。
    if (sampleTime > elapsed)
    {
        return;
    }

    HRESULT hr = UploadPendingSample();
    SAFE_RELEASE(m_pPendingSample);

    if (FAILED(hr))
    {
        m_lastError = hr;
        m_playing = false;
        return;
    }

    m_lastError = S_OK;
}

void VideoPlayer::Draw()
{
    if (!m_hasFrame || m_pVideoSRV == nullptr || m_width == 0 || m_height == 0)
    {
        return;
    }

    RenderTarget* target = GetDefaultRTV();
    if (target == nullptr || target->GetWidth() == 0 || target->GetHeight() == 0)
    {
        return;
    }

    const float screenWidth = static_cast<float>(target->GetWidth());
    const float screenHeight = static_cast<float>(target->GetHeight());

    // 動画の縦横比を維持し、画面中央に収める。
    const float scaleX = screenWidth / static_cast<float>(m_width);
    const float scaleY = screenHeight / static_cast<float>(m_height);
    const float scale = (std::min)(scaleX, scaleY);

    const float drawWidth = static_cast<float>(m_width) * scale;
    const float drawHeight = static_cast<float>(m_height) * scale;
    const float drawX = (screenWidth - drawWidth) * 0.5f;
    const float drawY = (screenHeight - drawHeight) * 0.5f;

    Draw(drawX, drawY, drawWidth, drawHeight);
}

void VideoPlayer::Draw(float x, float y, float width, float height)
{
    if (!m_hasFrame ||
        m_pVideoSRV == nullptr ||
        m_pVertexShader == nullptr ||
        m_pPixelShader == nullptr ||
        m_pDrawConstantBuffer == nullptr ||
        m_pSamplerState == nullptr ||
        m_pRasterizerState == nullptr)
    {
        return;
    }

    RenderTarget* target = GetDefaultRTV();
    if (target == nullptr || target->GetWidth() == 0 || target->GetHeight() == 0)
    {
        return;
    }

    ID3D11DeviceContext* context = GetContext();
    if (context == nullptr)
    {
        return;
    }

    VideoDrawConstants constants = {};
    constants.rect[0] = x;
    constants.rect[1] = y;
    constants.rect[2] = width;
    constants.rect[3] = height;
    constants.screen[0] = static_cast<float>(target->GetWidth());
    constants.screen[1] = static_cast<float>(target->GetHeight());

    context->UpdateSubresource(
        m_pDrawConstantBuffer,
        0,
        nullptr,
        &constants,
        0,
        0
    );

    // 描画前のDirectX状態を保存する。
    // 動画描画後に元へ戻し、既存のSpriteや3D描画へ影響を残さない。
    ID3D11RasterizerState* oldRasterizer = nullptr;
    ID3D11BlendState* oldBlendState = nullptr;
    ID3D11DepthStencilState* oldDepthState = nullptr;
    ID3D11InputLayout* oldInputLayout = nullptr;
    ID3D11VertexShader* oldVertexShader = nullptr;
    ID3D11PixelShader* oldPixelShader = nullptr;
    ID3D11Buffer* oldVSConstantBuffer = nullptr;
    ID3D11Buffer* oldPSConstantBuffer = nullptr;
    ID3D11ShaderResourceView* oldPSResource = nullptr;
    ID3D11SamplerState* oldPSSampler = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY oldTopology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    FLOAT oldBlendFactor[4] = {};
    UINT oldSampleMask = 0;
    UINT oldStencilRef = 0;

    context->RSGetState(&oldRasterizer);
    context->OMGetBlendState(&oldBlendState, oldBlendFactor, &oldSampleMask);
    context->OMGetDepthStencilState(&oldDepthState, &oldStencilRef);
    context->IAGetInputLayout(&oldInputLayout);
    context->IAGetPrimitiveTopology(&oldTopology);
    context->VSGetShader(&oldVertexShader, nullptr, nullptr);
    context->PSGetShader(&oldPixelShader, nullptr, nullptr);
    context->VSGetConstantBuffers(0, 1, &oldVSConstantBuffer);
    context->PSGetConstantBuffers(0, 1, &oldPSConstantBuffer);
    context->PSGetShaderResources(0, 1, &oldPSResource);
    context->PSGetSamplers(0, 1, &oldPSSampler);

    // 動画は不透明な2D画像として描画する。
    SetDepthTest(DEPTH_DISABLE);
    SetBlendMode(BLEND_NONE);

    context->RSSetState(m_pRasterizerState);
    context->IASetInputLayout(nullptr);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    context->VSSetShader(m_pVertexShader, nullptr, 0);
    context->VSSetConstantBuffers(0, 1, &m_pDrawConstantBuffer);

    context->PSSetShader(m_pPixelShader, nullptr, 0);
    context->PSSetConstantBuffers(0, 1, &m_pDrawConstantBuffer);
    context->PSSetShaderResources(0, 1, &m_pVideoSRV);
    context->PSSetSamplers(0, 1, &m_pSamplerState);

    // SV_VertexIDを使うため、頂点バッファは不要。
    context->Draw(4, 0);

    // 変更したDirectX状態をすべて元へ戻す。
    context->PSSetShaderResources(0, 1, &oldPSResource);
    context->PSSetSamplers(0, 1, &oldPSSampler);
    context->VSSetConstantBuffers(0, 1, &oldVSConstantBuffer);
    context->PSSetConstantBuffers(0, 1, &oldPSConstantBuffer);
    context->VSSetShader(oldVertexShader, nullptr, 0);
    context->PSSetShader(oldPixelShader, nullptr, 0);
    context->IASetInputLayout(oldInputLayout);
    context->IASetPrimitiveTopology(oldTopology);
    context->OMSetDepthStencilState(oldDepthState, oldStencilRef);
    context->OMSetBlendState(oldBlendState, oldBlendFactor, oldSampleMask);
    context->RSSetState(oldRasterizer);

    SAFE_RELEASE(oldRasterizer);
    SAFE_RELEASE(oldBlendState);
    SAFE_RELEASE(oldDepthState);
    SAFE_RELEASE(oldInputLayout);
    SAFE_RELEASE(oldVertexShader);
    SAFE_RELEASE(oldPixelShader);
    SAFE_RELEASE(oldVSConstantBuffer);
    SAFE_RELEASE(oldPSConstantBuffer);
    SAFE_RELEASE(oldPSResource);
    SAFE_RELEASE(oldPSSampler);
}

void VideoPlayer::ReleaseVideo()
{
    ReleaseAudioStream();
    m_playing = false;
    m_loaded = false;
    m_finished = false;
    m_hasFrame = false;
    m_hasFirstTimestamp = false;

    SAFE_RELEASE(m_pPendingSample);
    SAFE_RELEASE(m_pReader);
    SAFE_RELEASE(m_pVideoSRV);
    SAFE_RELEASE(m_pVideoTexture);

    m_frameBuffer.clear();
    m_width = 0;
    m_height = 0;
    m_stride = 0;
    m_firstTimestamp = 0;
    m_pendingTimestamp = 0;
}

void VideoPlayer::ReleaseAudioStream()
{
    if (m_pAudioVoice != nullptr)
    {
        m_pAudioVoice->Stop(0);
        m_pAudioVoice->FlushSourceBuffers();
        m_pAudioVoice->DestroyVoice();

        m_pAudioVoice = nullptr;
    }

    m_audioFormat = {};
    m_audioStreamAvailable = false;
}

void VideoPlayer::ReleaseAudioEngine()
{
    ReleaseAudioStream();

    if (m_pMasteringVoice != nullptr)
    {
        m_pMasteringVoice->DestroyVoice();
        m_pMasteringVoice = nullptr;
    }

    SAFE_RELEASE(m_pXAudio2);
}

void VideoPlayer::Uninitialize()
{
    ReleaseVideo();
    ReleaseAudioEngine();

    SAFE_RELEASE(m_pVertexShader);
    SAFE_RELEASE(m_pPixelShader);
    SAFE_RELEASE(m_pDrawConstantBuffer);
    SAFE_RELEASE(m_pSamplerState);
    SAFE_RELEASE(m_pRasterizerState);

    m_initialized = false;

    if (m_mediaFoundationStarted)
    {
        MFShutdown();
        m_mediaFoundationStarted = false;
    }

    if (m_comInitialized)
    {
        CoUninitialize();
        m_comInitialized = false;
    }
}

HRESULT VideoPlayer::ReadNextAudioSample()
{
    if (m_pReader == nullptr || m_pAudioVoice == nullptr)
    {
        return E_FAIL;
    }

    DWORD actualStreamIndex = 0;
    DWORD flags = 0;
    LONGLONG timestamp = 0;

    IMFSample* sample = nullptr;

    HRESULT hr = m_pReader->ReadSample(
        MF_SOURCE_READER_FIRST_AUDIO_STREAM,
        0,
        &actualStreamIndex,
        &flags,
        &timestamp,
        &sample
    );

    if (FAILED(hr))
    {
        SAFE_RELEASE(sample);
        return hr;
    }

    if ((flags & MF_SOURCE_READERF_ERROR) != 0)
    {
        SAFE_RELEASE(sample);
        return E_FAIL;
    }

    const bool endOfStream =
        (flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0;

    // サンプルが存在しない場合
    if (sample == nullptr)
    {
        if (endOfStream)
        {
            m_audioEndOfStream = true;
            return S_FALSE;
        }

        // ストリームの時間通知など
        return S_OK;
    }

    // Sampleから音声バッファを取得
    IMFMediaBuffer* mediaBuffer = nullptr;

    hr = sample->ConvertToContiguousBuffer(&mediaBuffer);
    SAFE_RELEASE(sample);

    if (FAILED(hr))
    {
        return hr;
    }

    BYTE* sourceData = nullptr;
    DWORD maxLength = 0;
    DWORD currentLength = 0;

    hr = mediaBuffer->Lock(
        &sourceData,
        &maxLength,
        &currentLength
    );

    if (FAILED(hr))
    {
        SAFE_RELEASE(mediaBuffer);
        return hr;
    }

    if (sourceData == nullptr ||
        currentLength == 0 ||
        currentLength > maxLength)
    {
        mediaBuffer->Unlock();
        SAFE_RELEASE(mediaBuffer);

        if (endOfStream)
        {
            m_audioEndOfStream = true;
            return S_FALSE;
        }

        return S_OK;
    }

    // XAudio2へ渡すバッファを作る
    AudioBufferData* audioData =
        new (std::nothrow) AudioBufferData();

    if (audioData == nullptr)
    {
        mediaBuffer->Unlock();
        SAFE_RELEASE(mediaBuffer);
        return E_OUTOFMEMORY;
    }

    try
    {
        audioData->data.assign(
            sourceData,
            sourceData + currentLength
        );
    }
    catch (...)
    {
        delete audioData;

        mediaBuffer->Unlock();
        SAFE_RELEASE(mediaBuffer);

        return E_OUTOFMEMORY;
    }

    HRESULT unlockHr = mediaBuffer->Unlock();
    SAFE_RELEASE(mediaBuffer);

    if (FAILED(unlockHr))
    {
        delete audioData;
        return unlockHr;
    }

    // PCMデータのサイズを確認
    if (m_audioFormat.nBlockAlign == 0 ||
        currentLength % m_audioFormat.nBlockAlign != 0)
    {
        delete audioData;
        return E_FAIL;
    }

    // XAudio2用バッファを作成
    XAUDIO2_BUFFER audioBuffer = {};

    audioBuffer.AudioBytes = currentLength;
    audioBuffer.pAudioData = audioData->data.data();
    audioBuffer.pContext = audioData;

    if (endOfStream)
    {
        audioBuffer.Flags = XAUDIO2_END_OF_STREAM;
        m_audioEndOfStream = true;
    }

    // XAudio2へ音声データを送る
    hr = m_pAudioVoice->SubmitSourceBuffer(
        &audioBuffer,
        nullptr
    );

    if (FAILED(hr))
    {
        delete audioData;
        return hr;
    }

    return S_OK;
}

HRESULT VideoPlayer::QueueAudioSamples(UINT32 targetBuffers)
{
    if (!m_audioStreamAvailable ||
        m_pAudioVoice == nullptr)
    {
        return S_OK;
    }

    XAUDIO2_VOICE_STATE state = {};

    m_pAudioVoice->GetState(&state, 0);

    UINT attempts = 0;

    // 音声バッファが不足していたら追加する
    while (state.BuffersQueued < targetBuffers &&
        !m_audioEndOfStream &&
        attempts < 16)
    {
        HRESULT hr = ReadNextAudioSample();

        ++attempts;

        if (hr == S_FALSE)
        {
            break;
        }

        if (FAILED(hr))
        {
            return hr;
        }

        m_pAudioVoice->GetState(&state, 0);
    }

    return S_OK;
}

bool VideoPlayer::IsLoaded() const
{
    return m_loaded;
}

bool VideoPlayer::IsPlaying() const
{
    return m_playing;
}

bool VideoPlayer::IsFinished() const
{
    return m_finished;
}

UINT VideoPlayer::GetVideoWidth() const
{
    return m_width;
}

UINT VideoPlayer::GetVideoHeight() const
{
    return m_height;
}

HRESULT VideoPlayer::GetLastError() const
{
    return m_lastError;
}
