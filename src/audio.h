#ifndef audio_h
#define audio_h

#ifdef _WIN32
#include "simpleao.h"
HANDLE pt_handle;
DWORD pt_id;
ao_device* adev;
#else
#include <SDL2/SDL_thread.h>
extern SDL_Thread* audio_pt_handle;
#endif


#include "utilities.h"
#include <config.h>

#ifdef AS_USE_CFLOD
#include "../audio_systems/flodplayer/ByteArray.h"
#include "../audio_systems/flodplayer/CoreMixer.h"
#include "../audio_systems/flodplayer/CorePlayer.h"
bool audio_initialize(char* data, size_t dataSize);
void audio_play(void);
#endif

#ifdef AS_USE_FTPLAY
#ifdef _WIN32
DWORD WINAPI ft_audio_play(void *data);
#else
int ft_audio_play(void *data);
#endif
void ft_audio_start(void);
bool audio_initialize(uint8_t* data, size_t datasize, bool interpol, bool volumeramp);
void audio_play(void);
#endif

extern bool audio_pt_runthread;
#endif