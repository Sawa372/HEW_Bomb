#include "GameAudio.h"

namespace
{
    XAUDIO2_BUFFER* g_pBgmTitleBuffer = nullptr;
    XAUDIO2_BUFFER* g_pBgmGameBuffer = nullptr;
   // XAUDIO2_BUFFER* g_pBgmGameOverBuffer = nullptr;
   // XAUDIO2_BUFFER* g_pBgmGameClearBuffer = nullptr;

    XAUDIO2_BUFFER* g_pSeTitleEnterBuffer = nullptr;
    XAUDIO2_BUFFER* g_pSePlayerMoveBuffer = nullptr;
    XAUDIO2_BUFFER* g_pSeBombChangeBuffer = nullptr;
    XAUDIO2_BUFFER* g_pSeBombPlaceBuffer = nullptr;
    XAUDIO2_BUFFER* g_pSeBombRetrieveBuffer = nullptr;
    XAUDIO2_BUFFER* g_pSeBombDetonateBuffer = nullptr;
    XAUDIO2_BUFFER* g_pSeBombExplodeBuffer = nullptr;
    //XAUDIO2_BUFFER* g_pSeChainExplosionBuffer = nullptr;
    XAUDIO2_BUFFER* g_pSeObjectDestroyBuffer = nullptr;
    XAUDIO2_BUFFER* g_pSePlayerLifeLostBuffer = nullptr;
    XAUDIO2_BUFFER* g_pSeGameOverBuffer = nullptr;
    XAUDIO2_BUFFER* g_pSeGameClearBuffer = nullptr;

    IXAudio2SourceVoice* g_pCurrentBgmVoice = nullptr;
    BgmId g_currentBgmId = BgmId::None;

    XAUDIO2_BUFFER* GetBgmBuffer(BgmId id)
    {
        switch (id)
        {
        case BgmId::SceneTitle: return g_pBgmTitleBuffer;
        case BgmId::SceneGame: return g_pBgmGameBuffer;
        //case BgmId::GameOver:  return g_pBgmGameOverBuffer;
        //case BgmId::GameClear: return g_pBgmGameClearBuffer;
        default:               return nullptr;
        }
    }

    XAUDIO2_BUFFER* GetSeBuffer(SeId id)
    {
        switch (id)
        {
        case SeId::TitleEnter:     return g_pSeTitleEnterBuffer;
        case SeId::PlayerMove:     return g_pSePlayerMoveBuffer;
        case SeId::BombChange:      return g_pSeBombChangeBuffer;
        case SeId::BombPlace:      return g_pSeBombPlaceBuffer;
        case SeId::BombRetrieve:   return g_pSeBombRetrieveBuffer;
        case SeId::BombDetonate:    return g_pSeBombDetonateBuffer;
        case SeId::BombExplode:    return g_pSeBombExplodeBuffer;
        //case SeId::ChainExplosion: return g_pSeChainExplosionBuffer;
        case SeId::ObjectDestroy:  return g_pSeObjectDestroyBuffer;
        case SeId::PlayerLifeLost: return g_pSePlayerLifeLostBuffer;
        case SeId::GameOver      : return g_pSeGameOverBuffer;
        case SeId::GameClear     : return g_pSeGameClearBuffer;
        default:                   return nullptr;
        }
    }
}

void InitGameAudio()
{
    InitSound();

    g_pBgmTitleBuffer = LoadSound("Assets/Sound/TitleBGM.mp3", true);
    g_pBgmGameBuffer = LoadSound("Assets/Sound/GameBGM.mp3", true);
   // g_pBgmGameOverBuffer = LoadSound("Assets/Sound/bgm_gameover.mp3", true);
   // g_pBgmGameClearBuffer = LoadSound("Assets/Sound/bgm_gameclear.mp3", true);

    // SE (loop = false)
    g_pSeTitleEnterBuffer = LoadSound("Assets/Sound/Enter.wav", false);
    g_pSePlayerMoveBuffer = LoadSound("Assets/Sound/PlayerMove.wav", false);
    g_pSeBombChangeBuffer = LoadSound("Assets/Sound/BombChange.wav", false);
    g_pSeBombPlaceBuffer = LoadSound("Assets/Sound/BombPlace.wav", false);
    g_pSeBombRetrieveBuffer = LoadSound("Assets/Sound/BombRetrieve.wav", false);
    g_pSeBombDetonateBuffer = LoadSound("Assets/Sound/BombDetonate.wav", false);
    g_pSeBombExplodeBuffer = LoadSound("Assets/Sound/BombExplode.wav", false);
    //g_pSeChainExplosionBuffer = LoadSound("Assets/Sound/se_chain.wav", false);
    g_pSeObjectDestroyBuffer = LoadSound("Assets/Sound/ObjectDestroy.wav", false);
    g_pSePlayerLifeLostBuffer = LoadSound("Assets/Sound/PlayerLifeLost.wav", false);
    g_pSeGameOverBuffer = LoadSound("Assets/Sound/GameOver.wav", false);
    g_pSeGameClearBuffer = LoadSound("Assets/Sound/GameClear.wav", false);
}

void UninitGameAudio()
{
    StopGameBgm();
    UninitSound();
}

void PlayGameBgm(BgmId id)
{
    if (g_currentBgmId == id && g_pCurrentBgmVoice != nullptr)
    {
        return;
    }

    StopGameBgm();

    XAUDIO2_BUFFER* pBuffer = GetBgmBuffer(id);
    if (pBuffer != nullptr)
    {
        g_pCurrentBgmVoice = PlaySound(pBuffer);
        g_currentBgmId = id;
    }
}

void StopGameBgm()
{
    if (g_pCurrentBgmVoice != nullptr)
    {
        StopSound(g_pCurrentBgmVoice);
        g_pCurrentBgmVoice = nullptr;
    }
    g_currentBgmId = BgmId::None;
}

void PlayGameSe(SeId id)
{
    XAUDIO2_BUFFER* pBuffer = GetSeBuffer(id);
    if (pBuffer != nullptr)
    {
        PlaySound(pBuffer);
    }
}