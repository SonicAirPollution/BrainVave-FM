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
 app_init();OK(LANE_N==29);
 for(int l=0;l<LANE_N;l++){
  for(int n=1;n<=64;n++){
   lanes.count[l]=n;lanes.seconds=3600;ctrl[REPEAT]=1;
   for(int i=0;i<64;i++){lanes.value[l][i]=i%2?lane_max(l):lane_min(l);lanes.steps[l][i>>4]=0xffff;}
   for(int k=0;k<3;k++){
    lane_set_curve(l,k);
    for(uint32_t t=0;t<=3600000;t+=57313){int v=lane_at(l,t);OK(v>=lane_min(l)&&v<=lane_max(l));}
   }
  }
 }
 lane_defaults();lanes.enabled=LANE_ALL;lanes.value[0][0]=11000;lanes.value[1][0]=600;
 OK(lane_save()==0);app_init();
 OK(lanes.enabled==LANE_ALL&&lanes.value[0][0]==11000&&lanes.value[1][0]==600);
 lane_all=1;tw_start(0,2);OK(recording==2&&lane_arm==LANE_ALL);
 ctrl[BEAT]=1000;int step=lane_position(1,1000);lane_capture(1000);OK(lane_on(1,step)&&lanes.value[1][step]==1000);
 tw_stop(1200);OK(!running&&!recording);
 puts("29 lanes x 64 counts x 3 curves bounded; compact save/load and record-all pass");
 return 0;
}
