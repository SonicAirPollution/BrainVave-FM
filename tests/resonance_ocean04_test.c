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
 app_init();OK(ctrl[NOISE_BANK]==0);tap(B_LFO);enc[EN_PRESET]=1;app_input_only();OK(ctrl[NOISE_BANK]==1);
 for(int k=0;k<=300;k++)for(int i=0;i<128;i++){float v=ocean_wave((float)k,(uint32_t)i<<25);OK(v>=-1.001f&&v<=1.001f);}
 ctrl[COLOR]=2;ctrl[NOISE]=100;ctrl[DEPTH]=100;ctrl[SHAPE]=100;ctrl[RATE]=25;tw_start(0,0);
 float lo=1,hi=0;
 for(int i=0;i<1500;i++){app_render(out,128,4096);if(dsp.mod[0]<lo)lo=dsp.mod[0];if(dsp.mod[0]>hi)hi=dsp.mod[0];}
 printf("Ocean level modulation %.3f..%.3f\n",(double)lo,(double)hi);OK(lo<.1f&&hi>.9f&&dsp.bank_mix>.99f);
 enc[EN_PRESET]=-1;app_input_only();OK(ctrl[NOISE_BANK]==0);
 for(int i=0;i<100;i++)app_render(out,128,4096);OK(dsp.bank_mix==0);
 puts("All Ocean morph positions bounded; bank switching slews and Classic returns exactly");
 return 0;
}
