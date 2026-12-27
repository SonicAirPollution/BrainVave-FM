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
#define HYBRID_RESONANCE 1
static int32_t hy_pitch_fine(int32_t);
static uint32_t hy_lfo_inc(unsigned);
static uint8_t hy_screen;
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


static int ref=700,ctr=0,amount;
static void tw_pull_reference(int *b,int *c,int *a){*b=ref;*c=ctr;*a=amount;}
#include "../firmware/src/harmonic_pull.h"
typedef struct {int16_t fine[128];int32_t rate[128];} hy_pull_table_t;
static hy_pull_table_t hy_pull_tables[2] __attribute__((section(".pool")));
static hy_pull_table_t hy_pull_target __attribute__((section(".pool")));
static volatile uint8_t hy_pull_bank;
static int hy_pull_oldbeat=-1,hy_pull_oldcenter=-1,hy_pull_oldamount=-1;
static int hy_pull_pending;
static int32_t hy_pitch_fine(int32_t pitch16){
    return hy_pull_tables[hy_pull_bank].fine[(unsigned)(pitch16+8)>>4 > 127u?127u:(unsigned)(pitch16+8)>>4];
}
static uint32_t hy_lfo_inc(unsigned rate){
    return LFO_INC[rate&127]+(uint32_t)hy_pull_tables[hy_pull_bank].rate[rate&127];
}
static void hy_pull_refresh(void){
    int beat,center,amount;
    tw_pull_reference(&beat,&center,&amount);
    if(beat!=hy_pull_oldbeat||center!=hy_pull_oldcenter||amount!=hy_pull_oldamount){
        hy_pull_oldbeat=beat;hy_pull_oldcenter=center;hy_pull_oldamount=amount;
        uint32_t b=pull_mhz_inc(10u*beat),c=pull_mhz_inc(10u*center);
        uint32_t l=center?pull_mhz_inc(10*center-5*beat):0;
        uint32_t r=center?pull_mhz_inc(10*center+5*beat):0;
        for(unsigned i=0;i<128;i++){
            hy_pull_target.fine[i]=(int16_t)pull_pitch_refs(pitch_inc(i*16u),b,c,l,r,amount);
            hy_pull_target.rate[i]=pull_rate(LFO_INC[i],b*CTL,amount);
        }
        hy_pull_pending=1;
    }
    if(!hy_pull_pending)return;
    unsigned src=hy_pull_bank,dst=src^1u;
    int keep=0;
    for(unsigned i=0;i<128;i++){
        int32_t f=pull_slew(hy_pull_tables[src].fine[i],hy_pull_target.fine[i],3);
        int32_t r=pull_slew(hy_pull_tables[src].rate[i],hy_pull_target.rate[i],(int32_t)(LFO_INC[i]/64u)+1);
        hy_pull_tables[dst].fine[i]=(int16_t)f;
        hy_pull_tables[dst].rate[i]=r;
        keep|=(f!=hy_pull_target.fine[i]||r!=hy_pull_target.rate[i]);
    }
    /* single-threaded host */
    hy_pull_bank=(uint8_t)dst;hy_pull_pending=keep;
}

int main(int argc,char **argv){
 amount=atoi(argv[1]);if(argc>2)ctr=atoi(argv[2]);host_tracks_init();host_preset(&trk[0],0,7);trk[0].p[P_ATK]=0;trk[0].p[P_DEC]=0;trk[0].p[P_SUS]=127;trk[0].p[P_LEVEL]=85;trk[0].p[P_DLY]=trk[0].p[P_REV]=trk[0].p[P_CHOR]=0;
 for(int j=0;j<100;j++)hy_pull_refresh();
 printf("pull %d pitch adj %d LFO inc %u (base %u)\n",amount,hy_pitch_fine(57*16),hy_lfo_inc(60),LFO_INC[60]);
 trk_note_on(&trk[0],57,90);int32_t o[CTL*2];int count=0,last=0;unsigned n=FS*5u/CTL,begin=FS*2u/CTL;
 for(unsigned b=0;b<n;b++){mix_block(o,CTL);for(unsigned j=0;j<CTL;j++){int v=o[j*2];if(b>=begin&&v>=0&&last<0)count++;last=v;}}
 printf("positive zero crossings %d over %.4f seconds: %.3f Hz\n",count,(n-begin)*(double)CTL/FS,count/((n-begin)*(double)CTL/FS));
 ref=ctr=0;for(int j=0;j<100;j++)hy_pull_refresh();if(hy_pitch_fine(57*16)||hy_lfo_inc(60)!=LFO_INC[60])return 3;return 0;
}
