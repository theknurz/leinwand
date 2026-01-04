#include "audio.h"
#ifndef _WIN32
#include <SDL2/SDL_timer.h>
SDL_Thread* audio_pt_handle = NULL;
#endif

bool audio_pt_runthread = true;


#ifdef AS_USE_CFLOD
#include "../audio_systems/flodplayer/sdlwriter.h"

struct ByteArray playerData, waveOutData;
static unsigned char wave_buffer[COREMIXER_MAX_BUFFER * 2 * sizeof(float)];
struct SdlWriter audio_outWriter;

#endif

#ifdef AS_USE_FTPLAY
#include "../audio_systems/ft2play/pmplay.h"
#endif

int pt_audio_play(void *data);

// just include player for the format we need
#ifdef FLOD_AMIGA
struct Amiga        player_hardware;
#endif

#ifdef FLOD_SOUNDBLASTER
struct SoundBlaster *player_hardware;
#endif

#ifdef AS_USE_BP
include "audio_systems/."
struct  
#endif

#ifdef AS_USE_D1
include "audio_systems/."
struct  
#endif

#ifdef AS_USE_D2
include "audio_systems/."
struct  
#endif

#ifdef AS_USE_DW
include "audio_systems/."
struct  
#endif

#ifdef AS_USE_FC
include "audio_systems/."
struct  
#endif

#ifdef AS_USE_FE
include "audio_systems/."
struct  
#endif

#ifdef AS_USE_FT2
#include "../audio_systems/flodplayer/fasttracker/F2Player.h"
struct F2Player format_player;
#endif

#ifdef AS_USE_FX
include "audio_systems/."
struct  
#endif

#ifdef AS_USE_JH
#include "../audio_systems/flodplayer/hippel/JHPlayer.h"
struct JHPlayer     format_player;
#endif

#ifdef AS_USE_PT
#include "../audio_systems/flodplayer/trackers/PTPlayer.h"
struct PTPlayer format_player;
#endif

#ifdef AS_USE_RH
include "audio_systems/."
struct  
#endif

#ifdef AS_USE_SM1
include "audio_systems/."
struct  
#endif

#ifdef AS_USE_SM2
include "audio_systems/."
struct  
#endif

#ifdef AS_USE_ST
#include "audio_systems/flodplayer/trackers/STPlayer.h"
struct STPlayer format_player;
#endif

#ifdef AS_USE_CFLOD
bool audio_initialize(char* data, size_t dataSize) {
#ifdef FLOD_SOUNDBLASTER
    player_hardware = Soundblaster_new();
    struct CorePlayer *p = (struct CorePlayer*)&format_player;
    struct CoreMixer *m = (struct CoreMixer*)player_hardware;
#else
    struct CorePlayer *p = (struct CorePlayer*)&format_player;
    struct CoreMixer *m = (struct CoreMixer*)&player_hardware;
#endif

    // input:
    ByteArray_ctor(&playerData);
    ByteArray_open_mem(&playerData, data, dataSize);

    // "Hardware":
#ifdef FLOD_AMIGA
    Amiga_ctor(&player_hardware);
#endif
#ifdef FLOD_SOUNDBLASTER
    Soundblaster_ctor(player_hardware);    
#endif

    // Format/Player itself:
#ifdef AS_USE_JH
    JHPlayer_ctor(&format_player, &player_hardware);
#endif

#ifdef AS_USE_PT
    PTPlayer_ctor(&format_player, &player_hardware);
#endif

#ifdef AS_USE_FT2
    F2Player_ctor(&format_player, player_hardware);
#endif

    CorePlayer_load(p, &playerData);
#ifdef DEBUG
    // check if format is recognized
    if (!p->version)
        breakpoint();
#endif
    ByteArray_ctor(&waveOutData);
    waveOutData.endian = BAE_LITTLE;
    ByteArray_open_mem(&waveOutData, (char*)&wave_buffer[0], sizeof(wave_buffer));
    m->wave = &waveOutData;
    p->initialize(p);
    p->loopSong = 1;

#ifdef _WIN32
    ao_device* adev;
    ao_sample_format afmt;

	ao_info* ao_wmmi = ao_wmm_driver_info();
	adev = ao_create_driver();
	ao_wmm_device_init(adev);
	ao_wmm_open(adev, &afmt);
#else
    SdlWriter_init(&audio_outWriter, "foo.wav");
#endif
    return true;

}

#ifdef _WIN32
DWORD WINAPI pt_audio_play(void *data) {
#else
int pt_audio_play(void *data) {
#endif
#ifdef FLOD_AMIGA
    struct CoreMixer *m = (struct CoreMixer*)&player_hardware;
#else
    struct CoreMixer *m = (struct CoreMixer*)player_hardware;
#endif
    (void)data;

    while (audio_pt_runthread) {
        if (CoreMixer_get_complete(m)) {
            break;
        }
        m->accurate(m);
#ifdef _WIN32
		ao_wmm_play(adev, wave_buffer, sid_outWave.pos);	// simple a.f.
#else
        SdlWriter_write(&audio_outWriter, &wave_buffer[0], waveOutData.pos);
#endif
        waveOutData.pos = 0;
    }
    return 0;
}

void audio_play(void) {
#ifdef _WIN32
    pt_handle = CreateThread(NULL, 0, ft_audio_play, NULL, 0, &pt_id);
#else
    audio_pt_handle = SDL_CreateThread(pt_audio_play, "pt_audio_play", NULL);
#endif
}
#endif

#ifdef AS_USE_FTPLAY
bool audio_initialize(uint8_t* data, size_t datasize, bool interpol, bool volumeramp) {
    if (!initMusic(44100, 1024, interpol, volumeramp))
        return false;

    if (!loadMusicFromData((const uint8_t*)data, datasize))
        return false;
    return true;
}

#ifdef _WIN32
DWORD WINAPI ft_audio_play(void *data) {
#else
int ft_audio_play(void *data) {
#endif
    startMusic();
    (void)data;
    while (audio_pt_runthread) {
#ifdef _WIN32
        Sleep(100);
#else
        SDL_Delay(100);
#endif
    }
    stopMusic();
    freeMusic();
    return 0;
}

void audio_play(void) {
#ifdef _WIN32
    pt_handle = CreateThread(NULL, 0, ft_audio_play, NULL, 0, &pt_id);
#else
    audio_pt_handle = SDL_CreateThread(ft_audio_play, "ft_audio_play", NULL);
#endif
}
#endif