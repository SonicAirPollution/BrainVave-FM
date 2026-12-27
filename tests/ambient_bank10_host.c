/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Host-side render of the FELUCCA DSP (engines, voices, FX, sequencer) to a WAV,
 * for debugging sound without hardware. Same sources as the firmware.
 *   tests/run_tests.sh builds it into build/host/;
 *   build/host/hostsim ENGINE PRESET MONO OUT.wav [CHORUS]
 * env: SECS=n renders n s (the 2 s note pattern repeats), CHORD[=k] holds k keys
 * (default 4, up to 8), DRUMS=1 adds GM drum hits (part 4: DRUM), BENCH=1 prints the render time,
 * DIST=d, LEVEL=l, SENDS=c,d,r, SWEEP=1, NOTE=k, OCT=o, PSET=id:v,..., VSWEEP=1, PSWEEP=id:a:b,
 * PRESET=1 (the whole preset: sends, voice mode), STEPS=n,n,... (a pattern, 0 = rest; see below).
 * TRACKS=DIR: the 4-track test (tracks_demo below): a bass / pad / lead / drums (DRUM) pattern
 * with live recording into DIR (mix + solos), checks, and the cost against one track. */
#include <stdio.h>


#include <time.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define __attribute__(x)
#define _Static_assert(x,y)
#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#include "felucca_tables.h"
#include "../firmware/bsp/chip/libc.c"
#undef memset
#undef memcpy
#undef memcmp
static struct { volatile uint32_t notes, buttons; } fm1_in;
#include "../firmware/src/core.h"
#include "../firmware/src/engines.c"
#include "../firmware/src/params.c"
#include "../firmware/src/mod.c"
#include "../firmware/src/voice.c"
#include "../firmware/src/slicer.c"
#include "../firmware/src/fx.c"
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#define MQ 64u
static uint32_t midi_in_q[MQ],midi_in_ms[MQ];
static uint8_t midi_in_source[MQ],midi_in_overflow;
static uint32_t mi_r,mi_w;
static void midi_out_event(uint32_t p){(void)p;}
static int midi_out_try(uint32_t p){return 1;}
static uint32_t midi_out_room(void){return 32;}
static uint32_t midi_out_link(void){return 0;}
static unsigned __builtin_ctz(unsigned x){unsigned n=0;if(!x)return 32;while(!(x&1u)){n++;x>>=1;}return n;}
/* no hardware MIDI in this audio-only test */                /* TRS MIDI IN: its parser (um_byte) feeds midi_in_q */
#include "../firmware/src/song_chain.c"
#include "../firmware/src/seq.c"
#define inst (trk[0])                   /* the single-part renders below: part 1 */

static void wav_hdr(FILE *f, uint32_t frames)
{
    uint32_t v;
    fwrite("RIFF", 1, 4, f); v = 36 + frames * 4; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    uint16_t a = 1, ch = 2, ba = 4, bits = 16; uint32_t sr = FS, br = FS * 4;
    fwrite(&a, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f);
    fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); v = frames * 4; fwrite(&v, 4, 1, f);
}

static void wav_put(FILE *f, int32_t l, int32_t r)
{
    int16_t s[2] = {(int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l),
                    (int16_t)(r > 32767 ? 32767 : r < -32768 ? -32768 : r)};
    fwrite(s, 2, 2, f);
}

/* ---------------------------------------------------------------- TRACKS --- */
static void host_tracks_init(void)                /* as felucca_init: defaults, empty patterns */
{
    uint32_t i, k;
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    song.g[G_RTYPE] = 0;                          /* ROOM, the power-on reverb until 1.2: the renders (goldens) as
                                                   * before, ROOM bit for bit; HALL, the default since: reverb_test.c */
    for (k = 0; k < NTRK; k++) {
        for (i = 0; i < P_E0; i++)
            trk[k].p[i] = TP[i].def;
        for (i = 0; i < NSTEP; i++)
            trk[k].step[i].time = ST_REST;
    }
    song.master_q12 = 4096;
}

/* the factory preset as ui.c apply_preset_to sets it (sound, sends; not the steps, not the track's own:
 * the mix, ARP, SCL, the pattern parameters, the SLICER);
 * the engine as the UI asks for it (eng_req: the audio side switches; host_preset: at once) */
static void host_preset_values(track_t *t, uint32_t e, uint32_t pi, const preset_t *p)
{
    static const uint8_t FX_DEF[4] = {0, 24, 28, 36};
    uint32_t i;
    t->eng_req = (uint8_t)e;
    t->preset = (uint8_t)pi;
    for (i = 0; i < 8u; i++)
        t->p[P_E0 + i] = p->e[i];
    t->p[P_ATK] = p->env[0];
    t->p[P_DEC] = p->env[1];
    t->p[P_SUS] = p->env[2];
    t->p[P_REL] = p->env[3];
    t->p[P_ED_FLT] = p->fenv;
    t->p[P_VOICE] = p->mono ? V_LEGATO : V_POLY;
    for (i = 0; i < 4u; i++)
        t->p[P_DIST + i] = (int16_t)(p->fx[i] ? p->fx[i] - 1 : FX_DEF[i]);
    fm6_track_loaded(t);                          /* FM6: the preset's patch (ui.c apply_preset_to) */
}
static void host_preset_req(track_t *t, uint32_t e, uint32_t pi)
{
    uint32_t n = ENGINES[e]->npresets;
#if !FELUCCA_FM4
    if (e == ENGI_DIGITAL) {                      /* DIGITAL preset pi (retired): converted, as ui.c fm4_load_preset */
        uint8_t v[FP_SIZE + 1u];
        uint32_t tr = (uint32_t)(t - trk) % NTRK;
        fm4_preset_values(t->p, pi);
        t->preset = (uint8_t)fm4_convert(t->p, v);
        t->eng_req = ENGI_FM6;
        fm6_set_patch(tr, v);
        fm6_slot[tr] = (uint8_t)t->p[P_E7];
        return;
    }
#endif
    if (!n) {
        t->eng_req = (uint8_t)e;
        t->preset = 0;
        for (uint32_t i = 0; i < 8u; i++)
            t->p[P_E0 + i] = ENGINES[e]->edit[i].def;
        return;
    }
    pi %= n;
    host_preset_values(t, e, pi, &ENGINES[e]->presets[pi]);
}
static void host_preset(track_t *t, uint32_t e, uint32_t pi)
{
    host_preset_req(t, e, pi);
    t->engine = t->eng_req;                       /* (DIGITAL without FELUCCA_FM4: FM6) */
    eng_mem_claim(t);                             /* (voice.c engine_block would at the next block) */
}


int main(int argc,char **argv){
 if(argc<3){fprintf(stderr,"engine preset\n");return 2;}
 unsigned e=atoi(argv[1]),pi=atoi(argv[2]);if(!eng_ok(e)||pi>=ENGINES[e]->npresets)return 2;
 const engine_t *eng=ENGINES[e];const preset_t *pr=&eng->presets[pi];
 for(unsigned k=0;k<8;k++){const param_desc_t *d=&eng->edit[k];if(pr->e[k]<d->min||pr->e[k]>d->max){printf("RANGE %s %s %u %d [%d,%d]\n",eng->name,pr->name,k,pr->e[k],d->min,d->max);return 3;}}
 host_tracks_init();host_preset(&trk[0],e,pi);song.g[G_RTYPE]=GP[G_RTYPE].def;trk[0].p[P_LEVEL]=85;
 int note=e==ENGI_DRUM?36:60;trk_note_on(&trk[0],note,85);
 int peak=0,clipped=0;uint64_t held=0,tail=0;int32_t o[CTL*2];
 unsigned n=(unsigned)(FS*4/CTL);
 for(unsigned b=0;b<n;b++){
   if(b==n/2)trk_note_off(&trk[0],note);
   mix_block(o,CTL);
   for(unsigned j=0;j<CTL*2;j++){int a=o[j]<0?-o[j]:o[j];if(a>peak)peak=a;if(a>=32767)clipped++;if(b<n/2)held+=a;else tail+=a;}
 }
 printf("%s,%u,%s,peak=%d,held=%llu,tail=%llu,clip=%d\n",eng->name,pi,pr->name,peak,(unsigned long long)held,(unsigned long long)tail,clipped);
 return peak>5&&clipped==0?0:4;
}
