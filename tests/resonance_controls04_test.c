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
 app_init();tap(B_ARP);OK(page==5);
 int before[6]={ctrl[RAIN_VOL],ctrl[RAIN_DENS],ctrl[RAIN_SIZE],ctrl[RAIN_VEL],ctrl[RAIN_BRIGHT],ctrl[RAIN_TILT]};
 enc[EN_K1]=5;enc[EN_K2]=5;enc[EN_K3]=5;enc[EN_K4]=5;enc[EN_PRESET]=5;enc[EN_ALGO]=5;app_input_only();
 for(int j=0;j<6;j++)OK(ctrl[RAIN_VOL+j]==before[j]+5);
 tap(B_LFO);OK(page==6);enc[EN_K1]=50;enc[EN_K2]=20;enc[EN_K3]=50;enc[EN_K4]=20;app_input_only();
 OK(ctrl[WIND_DEPTH]==50&&ctrl[WIND_RATE]==45&&ctrl[WIND_SHAPE]==150&&ctrl[WIND_DIR]==70);
 tap(B_ENV);OK(page==7);enc[EN_K1]=-10;enc[EN_K2]=10;enc[EN_K3]=-10;enc[EN_K4]=-10;app_input_only();
 OK(ctrl[RAIN_A]==120&&ctrl[RAIN_D]==60&&ctrl[RAIN_S]==70&&ctrl[RAIN_R]==120);
 tap(B_ENV);OK(page==5);tap(B_HOME);OK(page==0);tap(B_LFO);OK(page==1);
 enc[EN_PRESET]=1;app_input_only();OK(ctrl[NOISE_BANK]==1);
 tap(B_EDIT);OK(page==4);enc[EN_K1]=28;app_input_only();OK(lane_sel==28);
 puts("Rainmaker, Wind LFO, Rain ADSR, Ocean bank and lane navigation passed");return 0;
}