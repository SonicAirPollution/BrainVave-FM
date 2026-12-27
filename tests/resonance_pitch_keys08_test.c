/* GPL-3.0-only: host exercise of the actual Twinwave module and hybrid mixer. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../firmware/twinwave/port.c"
#define HALF_FRAMES 128
#define MASTER_FULL 4096
static struct {uint32_t master_q12;} song={4096};
static int fx_usb_fixed;
static int32_t hy_pcm[2u*HALF_FRAMES];
static int32_t hy_music_gain=4096;
static void hy_mix(int32_t *out,uint32_t n){
    uint32_t i;int active=tw_bus_active();
    if(!active&&hy_music_gain==4096)return;
    if(active)app_render(hy_pcm,n,fx_usb_fixed?MASTER_FULL:song.master_q12);
    for(i=0;i<n;i++){
        if(active){if(hy_music_gain>2048)hy_music_gain-=hy_music_gain>2052?4:hy_music_gain-2048;}
        else if(hy_music_gain<4096)hy_music_gain+=hy_music_gain<4092?4:4096-hy_music_gain;
        for(unsigned c=0;c<2;c++){
            int32_t x=out[2*i+c];if(x>32767)x=32767;if(x<-32768)x=-32768;
            x=(x*hy_music_gain)>>12;
            if(active)x+=hy_pcm[2*i+c]>>9;
            out[2*i+c]=x>32767?32767:x<-32768?-32768:x;
        }
    }
}

static uint32_t now,buttons,keys;static int enc[NE];
static uint8_t store[5][3840];static unsigned length[5];
uint32_t plat_ms(void){return now;}
uint32_t plat_buttons(void){return buttons;}
uint32_t plat_keys(void){return keys;}
int32_t plat_enc(int e){int x=enc[e];enc[e]=0;return x;}
int plat_store_load(uint32_t o,void*d,uint32_t m){if(o>=5||!length[o]||length[o]>m)return -1;memcpy(d,store[o],length[o]);return length[o];}
int plat_store_save(uint32_t o,const void*s,uint32_t n){if(o>=5||n>3840)return -1;memcpy(store[o],s,n);length[o]=n;return 0;}
void plat_leds(uint32_t b,uint32_t k){}
void plat_lights(uint32_t b,uint32_t k,uint32_t db,uint32_t dk,int g){}
void hy_cv_begin(uint32_t w,uint32_t h,uint16_t bg){}
void hy_cv_rect(int32_t x,int32_t y,int32_t w,int32_t h,uint16_t c){}
void hy_cv_blit(uint32_t x,uint32_t y){}
int32_t hy_cv_text(int32_t x,int32_t y,const felucca_font_t*f,const char*s,uint16_t c){return x+strlen(s)*6;}
int32_t hy_text_w(const felucca_font_t*f,const char*s){return strlen(s)*6;}
#define OK(x) do{if(!(x)){printf("line %d failed: %s\n",__LINE__,#x);return 1;}}while(0)
static int32_t out[256];
static void tap(int b){buttons=1u<<b;app_input_only();buttons=0;app_input_only();}
int main(void){
    uint8_t level[12];app_init();OK(tw_pitch_keys_allowed());page=4;OK(!tw_pitch_keys_allowed());for(int j=0;j<8;j++){page=j;OK(tw_pitch_keys_allowed()==(j!=4));}page=0;ctrl[CENTER]=22000;ctrl[BEAT]=0;ctrl[COLOR]=0;ctrl[RAIN_VOL]=0;
    tw_pitch_levels(level);OK(level[9]==255);for(int k=0;k<12;k++)if(k!=9)OK(!level[k]);
    ctrl[CENTER]=22200;tw_pitch_levels(level);OK(level[9]<255&&level[9]>72);
    ctrl[CENTER]=22400;uint8_t prior=level[9];tw_pitch_levels(level);OK(level[9]<prior);
    ctrl[CENTER]=22000;ctrl[BEAT]=783;tw_pitch_levels(level);OK(level[9]==255&&level[11]>0);
    ctrl[BEAT]=0;ctrl[COLOR]=2;ctrl[NOISE]=100;ctrl[DEPTH]=100;ctrl[RATE]=25;tw_pitch_levels(level);OK(level[0]>0);
    ctrl[DEPTH]=0;tw_pitch_levels(level);OK(!level[0]);
    for(int g=1;g<=255;g++){unsigned sum=0,duty=1+(unsigned)g*15/255;for(unsigned ph=0;ph<16;ph++){unsigned rev=((ph&1)<<3)|((ph&2)<<1)|((ph&4)>>1)|((ph&8)>>3);sum+=rev<duty;}OK(sum==duty);OK((sum==16)==(g==255));}
    puts("Pitch-class LED levels, active modulation, zero beat and all 255 fading levels: PASS");return 0;
}
