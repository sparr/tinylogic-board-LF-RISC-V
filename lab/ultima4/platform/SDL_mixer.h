/* SDL_mixer for xu4 0.9 on the guide's CPU: no sound. Loading fails, so set musicVol and soundVol
   to 0 (../xu4rc) and nothing is loaded. */
#pragma once
#include "SDL.h"
typedef struct Mix_Chunk Mix_Chunk;
typedef struct Mix_Music Mix_Music;
#define AUDIO_S16LSB 0x8010
static inline int Mix_OpenAudio(int f, Uint16 fmt, int ch, int buf) { (void)f; (void)fmt; (void)ch; (void)buf; return 0; }
static inline void Mix_CloseAudio(void) {}
static inline int Mix_AllocateChannels(int n) { return n; }
static inline char *Mix_GetError(void) { return "no sound"; }
static inline Mix_Chunk *Mix_LoadWAV(const char *f) { (void)f; return 0; }
static inline int Mix_PlayChannel(int ch, Mix_Chunk *c, int loops) { (void)ch; (void)c; (void)loops; return -1; }
static inline Mix_Music *Mix_LoadMUS(const char *f) { (void)f; return 0; }
static inline void Mix_FreeMusic(Mix_Music *m) { (void)m; }
static inline int Mix_PlayMusic(Mix_Music *m, int loops) { (void)m; (void)loops; return -1; }
static inline int Mix_PlayingMusic(void) { return 0; }
static inline int Mix_HaltMusic(void) { return 0; }
static inline int Mix_FadeOutMusic(int ms) { (void)ms; return 0; }
static inline int Mix_FadeInMusic(Mix_Music *m, int loops, int ms) { (void)m; (void)loops; (void)ms; return -1; }
static inline int Mix_VolumeMusic(int v) { (void)v; return 0; }
