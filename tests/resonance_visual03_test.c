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
 app_init();OK(LANE_N==29);
 for(int l=0;l<LANE_N;l++){
  for(int n=1;n<=64;n++){
   lane_resize(l,n);OK(lanes.count[l]==n);
   for(int k=0;k<64;k++)OK(lane_on(l,k)==(k==0||k==n-1));
  }
  for(int n=63;n>=1;n--){
   lane_resize(l,n);
   for(int k=0;k<64;k++)OK(lane_on(l,k)==(k==0||k==n-1));
  }
 }
 lane_defaults();lane_resize(0,32);lane_flip(0,8);lane_resize(0,64);OK(lane_on(0,8));
 lane_defaults();lanes.value[0][0]=10000;lanes.value[0][15]=20000;
 OK(lane_at(0,7500)==15000);
 ctrl[MODE]=5;lane_all=1;tw_start(0,2);ctrl[BEAT]=1000;lane_capture(8000);
 OK(lane_on(1,8)&&lanes.value[1][8]==1000);tw_stop(8000);
 puts("29 lanes x 64 counts, both directions, endpoint interpolation, custom pattern preservation and recording passed");
 app_init();ctrl[COLOR]=2;ctrl[NOISE]=100;ctrl[DEPTH]=100;ctrl[RATE]=150;ctrl[SHAPE]=100;
 ctrl[TW_A]=50;ctrl[TW_D]=20;ctrl[TW_S]=60;ctrl[TW_R]=50;
 tw_start(0,0);
 for(int i=0;i<200;i++)app_render(out,128,4096);
 TwVisual v=brain_visual();OK(v.c>199&&v.c<201&&v.b>7&&v.b<8);
 OK(v.pr-v.pl!=0&&v.env>0.6f&&v.noise>0.20f);
 int min=31,max=0;
 for(unsigned i=0;i<180;i++){
  app_render(out,128,4096);v=brain_visual();
  for(int k=0;k<11;k++){int h=brain_bar_height(&v,-1,k);OK(h>=0&&h<=31);if(k==0){if(h<min)min=h;if(h>max)max=h;}}
 }
 printf("bar range %d..%d  env %f noise %f phase %u shape %f depth %f gate %f gain %f\n",min,max,(double)v.env,(double)v.noise,v.ph,(double)v.shape,(double)v.depth,(double)v.gate,(double)v.l);OK(max>min);int previous_gap=-1;for(int hz=0;hz<=8000;hz++){int gap=brain_gap(hz);OK(gap>=previous_gap&&gap>=0&&gap<=12);previous_gap=gap;}OK(brain_gap(0)==0&&brain_gap(400)==3&&brain_gap(800)==6&&brain_gap(1300)==8&&brain_gap(3000)==10&&brain_gap(8000)==12);for(int i=0;i<=50;i++){int a=brain_wave_height(&v,-1,i),b=brain_wave_height(&v,1,i);OK(a>=0&&a<=31&&b>=0&&b<=31);int front=brain_surf_y(&v,-1,i,1,64),back=brain_surf_y(&v,1,i,0,64);OK(front>=30&&front<=83&&back>=30&&back<=83);}tw_stop(1000);
 for(int i=0;i<300;i++)app_render(out,128,4096);
 v=brain_visual();OK(brain_bar_height(&v,-1,0)==0&&brain_bar_height(&v,1,0)==0);
 puts("Live oscillator phase, actual LFO and ADSR telemetry, moving and silent waves and all 8001 beat-spacing values passed");
 return 0;
}