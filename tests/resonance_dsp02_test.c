/* GPL-3.0-only: host exercise of the BrainVave module. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../module/port.c"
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
void bv_cv_begin(uint32_t w,uint32_t h,uint16_t bg){}
void bv_cv_rect(int32_t x,int32_t y,int32_t w,int32_t h,uint16_t c){}
void bv_cv_blit(uint32_t x,uint32_t y){}
int32_t bv_cv_text(int32_t x,int32_t y,const brainvave_font_t*f,const char*s,uint16_t c){return x+strlen(s)*6;}
int32_t bv_text_w(const brainvave_font_t*f,const char*s){return strlen(s)*6;}
#define OK(x) do{if(!(x)){printf("line %d failed: %s\n",__LINE__,#x);return 1;}}while(0)
static int32_t out[256];
static void tap(int b){buttons=1u<<b;app_input_only();buttons=0;app_input_only();}
int main(void){
     unsigned int hash=2166136261u;
     for(int type=0;type<4;type++){
      for(int dest=0;dest<4;dest++){
       app_init();ctrl[COLOR]=type;ctrl[NOISE]=100;ctrl[DEPTH]=100;ctrl[DEST]=dest;ctrl[RATE]=190;ctrl[SHAPE]=150;
       ctrl[CENTER]=6000;ctrl[BEAT]=4000;ctrl[LEFTVOL]=100;ctrl[RIGHTVOL]=100;
       now+=100;tap(B_PLAY);
       for(int b=0;b<180;b++){
        if(b==70){ctrl[CENTER]=60000;ctrl[BEAT]=0;}
        if(b==150)tap(B_PLAY);
        app_render(out,128,4096);
        for(int j=0;j<256;j++){if(out[j]>4000000||out[j]<-4000000)return 5;hash=(hash^(unsigned int)out[j])*16777619u;}
       }
      }
     }
     printf("Stereo oscillator/noise DSP fingerprint: %08X\n",hash);
     return 0;
    }
