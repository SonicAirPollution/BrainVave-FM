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
 app_init();
 int b=ctrl[BEAT];now=1000;enc[EN_K2]=1;app_input_only();OK(ctrl[BEAT]==b+1);
 now+=30;enc[EN_K2]=1;app_input_only();OK(ctrl[BEAT]==b+51);
 now+=60;enc[EN_K2]=1;app_input_only();OK(ctrl[BEAT]==b+61);
 now+=120;enc[EN_K2]=1;app_input_only();OK(ctrl[BEAT]==b+66);
 now+=250;enc[EN_K2]=1;app_input_only();OK(ctrl[BEAT]==b+67);
 now+=20;enc[EN_K2]=-1;app_input_only();OK(ctrl[BEAT]==b+66);
 tap(B_ARP);int density=ctrl[RAIN_DENS];now+=1;enc[EN_K2]=1;app_input_only();OK(ctrl[RAIN_DENS]==density+1);
 now+=30;enc[EN_K2]=1;app_input_only();OK(ctrl[RAIN_DENS]==density+11);
 tap(B_LFO);now+=1;int depth=ctrl[WIND_DEPTH];enc[EN_K1]=1;app_input_only();OK(ctrl[WIND_DEPTH]==depth+1);
 now+=30;enc[EN_K1]=1;app_input_only();OK(ctrl[WIND_DEPTH]==depth+11);
 tap(B_HOME);now+=1;enc[EN_K3]=1;app_input_only();OK(ctrl[COLOR]==1);now+=30;enc[EN_K3]=1;app_input_only();OK(ctrl[COLOR]==2);
 tap(B_EDIT);int v=lanes.value[0][0];now+=1;enc[EN_K3]=1;app_input_only();OK(lanes.value[0][0]==v+1);
 now+=30;enc[EN_K3]=1;app_input_only();OK(lanes.value[0][0]==v+501);
 now+=10;buttons=1u<<B_SEL;app_input_only();enc[EN_K3]=1;app_input_only();buttons=0;app_input_only();OK(lanes.value[0][0]==v+502);
 // Repeated fast SELECT still advances one page per physical detent.
 tap(B_HOME);enc[EN_SELECT]=1;app_input_only();OK(page==1);now+=15;enc[EN_SELECT]=1;app_input_only();OK(page==3);
 puts("Fine, 3 acceleration tiers, pause, reversal, page reset, continuous noise/rain/automation and discrete controls passed");
 return 0;
}
