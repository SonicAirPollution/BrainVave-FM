/* SPDX-License-Identifier: GPL-3.0-only
 * 32-bit-only harmonic reference maths for the native pi32 toolchain.
 * Pick the nearest harmonic of the active beat, center or L/R carrier
 * (carrier references may fold down by octaves for low notes).
 * No changed note IDs or stored parameters. */
#pragma once
#include <stdint.h>
static uint32_t pull_abs(int32_t x){return x<0?(uint32_t)(-x):(uint32_t)x;}
static int32_t pull_delta(uint32_t inc,uint32_t ref,int fold){
    if(!ref)return 0x7fffffff;
    if(fold)while(ref>inc&&ref>1u)ref=(ref+1u)>>1;
    uint32_t n=inc/ref;
    if(inc%ref>=ref-ref/2u)n++;
    if(!n)n=1;
    return (int32_t)(n*ref-inc);
}
/* exact Q12 fraction using 12 iterations of restoring binary division.
 * The doubling is overflow-safe (r<inc); cap at ~25 cents. */
static int32_t pull_q12(uint32_t inc,int32_t d,int amount){
    if(!inc||!amount||d==0x7fffffff)return 0;
    uint32_t r=pull_abs(d),q=0;
    if(r>=inc)q=59;
    else{
        for(unsigned j=0;j<12;j++){
            q<<=1;
            if(r>=inc-r){r-=inc-r;q|=1u;}else r<<=1;
        }
        if(q>59)q=59;
    }
    int32_t x=(int32_t)q*amount/100;
    return d<0?-x:x;
}
static int32_t pull_pitch(uint32_t inc,uint32_t beatinc,int amount){
    if(!beatinc)return 0;
    return pull_q12(inc,pull_delta(inc,beatinc,0),amount);
}
static int32_t pull_pitch_refs(uint32_t inc,uint32_t bi,uint32_t ci,uint32_t li,uint32_t ri,int amount){
    uint32_t refs[4]={bi,ci,li,ri};
    int32_t best=0x7fffffff;
    if(!inc||!amount)return 0;
    /* carrier-first ties retain the center rather than selecting a different
     * harmonic of a low beat. No reference at STOP => no correction. */
    for(unsigned i=1;i<=4;i++){
        unsigned k=i&3u;if(!refs[k])continue;
        int32_t d=pull_delta(inc,refs[k],k!=0);
        if(pull_abs(d)<pull_abs(best))best=d;
    }
    return pull_q12(inc,best,amount);
}
static int32_t pull_rate(uint32_t inc,uint32_t beatinc,int amount){
    if(!beatinc||!inc||!amount)return 0;
    uint32_t r=beatinc;
    while(r>inc&&r>1u)r>>=1;
    while(r<inc/2u&&r<=0x3fffffffu)r<<=1;
    uint32_t up=r<=0x7fffffffu?r*2u:r;
    if(up>=inc&&up-inc<inc-r)r=up;
    int32_t d=(int32_t)(r-inc),cap=(int32_t)(inc/4u);
    if(d>cap)d=cap;if(d< -cap)d=-cap;
    /* avoids 64-bit divide and intermediate signed overflow */
    return (d/100)*amount+(d%100)*amount/100;
}
static int32_t pull_slew(int32_t now,int32_t goal,int32_t step){
    int32_t d=goal-now;
    if(d>step)d=step;if(d< -step)d=-step;
    return now+d;
}
/* 2^32 / (44100*1000) ~= 97 + 1604/4096. All 20..640 Hz inputs
 * fit 32 bit and conversion error < 0.0004 Hz at the upper limit. */
static uint32_t pull_mhz_inc(uint32_t mhz){return mhz*97u+(mhz*1604u+2048u)/4096u;}
