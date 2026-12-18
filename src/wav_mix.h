/* Bounce (POINTER_CLIPS.md): pieces of files on up to 12 tracks mixed into
 * one 24-bit file, a block at a time from the main loop. clip_m4.c fills in
 * the first part and calls mix_step until it is 0 (done) or -1; wav_m4.c
 * does the files. */
#ifndef BLUEBOX_WAV_MIX_H
#define BLUEBOX_WAV_MIX_H
#include "clip_params.h"
#define MIX_FRAMES 2048u
#define MIX_FIL    1024u
struct mix_track {float left,right;               /* gain */
    uint16_t first,count;                         /* its pieces, in order */
    uint16_t at,open;                             /* the piece reached, the name whose file is open + 1 (0: none) */
    int32_t lap;                                  /* ticks into that piece */
    uint32_t data,size,block;                     /* the open file: its sound, bytes, bytes a frame */
    uint16_t bits,chans,real,pad;};
struct wav_mix {
    struct clip_piece piece[CLIP_BOARD];
    struct mix_track track[CLIP_TRACKS];
    const char (*names)[CLIP_NAME];
    int32_t total,bpm;                            /* length in ticks, tempo */
    uint32_t stereo;                              /* 1: two channels, 0: as many as the files have */
    /* kept by mix_step */
    uint32_t state,pass,rate,chans,frames,pos;
    float peak,scale;
    int32_t level;                                /* what the file was turned down to fit, in 0.001 dB */
    uint32_t err;                                 /* why it failed: MIX_ERR_* */
    uint8_t out[MIX_FIL],in[CLIP_TRACKS][MIX_FIL];
    char name[CLIP_NAME];                         /* the new file, as the take calls it */
    char path[256];                               /* a file's place on the card (card_path) */
    float mix[MIX_FRAMES*2u];
    uint32_t raw[MIX_FRAMES*2u+256u];             /* what is read, from a sector start */
    uint8_t pcm[MIX_FRAMES*6u];
    uint32_t reverse;                             /* 1: File -> Reverse: piece[0]'s file backwards, as it is (rev_step) */
};
enum {MIX_ERR_NONE,MIX_ERR_OPEN,MIX_ERR_WAV,MIX_ERR_FORMAT,MIX_ERR_READ,MIX_ERR_LONG,MIX_ERR_WRITE};
const char *mix_why(const struct wav_mix *m);       /* what a failed bounce says */
int mix_step(struct wav_mix *m);                  /* 1: more to do, 0: the file is there, -1: failed (also Reverse) */
void mix_stop(struct wav_mix *m);                 /* closes what is open */
float mix_gain(int32_t level);                    /* 0.001 dB */
int32_t wav_ticks(const char *name,int32_t bpm,uint8_t *work);   /* File -> Add: the file's length */
#endif
