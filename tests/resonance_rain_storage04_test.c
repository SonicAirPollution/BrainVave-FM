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
 app_init();OK(LANE_N==29&&sizeof(LaneCompact)<=3840);
 lane_defaults();
 for(int l=0;l<LANE_N;l++){
  lanes.count[l]=64;lane_endpoints(l,64);lanes.value[l][63]=(uint16_t)lane_max(l);
  lanes.enabled|=1u<<l;
 }
 OK(lane_save()==0&&length[OBJ_LANES]==sizeof(LaneCompact));
 app_init();OK(lanes.enabled==LANE_ALL);
 for(int l=0;l<LANE_N;l++){OK(lanes.count[l]==64&&lanes.value[l][63]==lane_max(l));}
 LaneLegacy old;memset(&old,0,sizeof old);old.magic=LANE_LEGACY_MAGIC;old.seconds=35;old.enabled=3;old.linear=3;
 for(int l=0;l<14;l++){
  old.count[l]=16;old.steps[l][0]=0x8001;for(int j=0;j<64;j++)old.value[l][j]=(uint16_t)lane_value(l);
 }
 old.value[0][15]=30000;OK(plat_store_save(OBJ_LANES,&old,sizeof old)==0);
 app_init();OK(lanes.enabled==3&&lanes.seconds==35&&lanes.value[0][15]==30000);
 for(int l=14;l<LANE_N;l++){OK(lanes.count[l]==16&&lane_on(l,0)&&lane_on(l,15)&&!lane_on(l,1));}
 printf("29-lane compact storage: %u bytes; migration preserved 14 original lanes and defaulted rain lanes\n",(unsigned)sizeof(LaneCompact));
 return 0;
}
