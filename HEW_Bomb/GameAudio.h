#pragma once
#ifndef __GAME_AUDIO_H__
#define __GAME_AUDIO_H__

#include "Sound.h"

enum class BgmId
{
    None,
    SceneTitle,
    SceneGame,
   // GameOver,
   // GameClear
};

enum class SeId
{
    TitleEnter,
    PlayerMove,
    BombChange,
    BombPlace, 
    BombRetrieve,
    BombDetonate,
    BombExplode,
    //ChainExplosion,
    ObjectDestroy,
    PlayerLifeLost,
    GameOver,
    GameClear
};

void InitGameAudio();
void UninitGameAudio();

void PlayGameBgm(BgmId id);
void StopGameBgm();

void PlayGameSe(SeId id);

#endif