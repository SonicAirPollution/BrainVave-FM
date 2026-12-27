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
 app_init();OK(!lanes.enabled);
 LanePattern snapshot=lanes;
 enc[EN_PRESET]=1;app_input_only();OK(ctrl[BEAT]==2871);
 for(int j=0;j<64;j++)OK(lanes.value[1][j]==2871);
 for(int l=0;l<LANE_N;l++)if(l!=1)OK(!memcmp(lanes.value[l],snapshot.value[l],sizeof lanes.value[l]));
 OK(lanes.enabled==snapshot.enabled&&lanes.linear==snapshot.linear&&lane_dirty);
 // Every weather recipe seeds every affected lane, including the endpoints.
 for(int wx=1;wx<WX_N;wx++){
    weather_apply(wx);
    for(int j=0;j<25;j++){int l=lane_for_ctrl(weather_ctrl[j]);OK(l>=0);for(int i=0;i<64;i++)OK(lanes.value[l][i]==weather[wx].v[j]);}
    OK(ctrl[BEAT]==2871&&lanes.value[1][0]==2871);
 }
 puts("All celestial and weather parameter lanes seed flat defaults, unrelated lanes unchanged");
 // A custom lane's starting point changes while every other point survives.
 int l=lane_for_ctrl(BEAT);lanes.enabled|=1u<<l;lane_resize(l,32);lane_set_curve(l,CURVE_ROUND);
 lanes.value[l][7]=432;lanes.value[l][31]=990;lanes.value[l][63]=1500;lane_enable_point(l,7);lane_flip(l,0);
 snapshot=lanes;sky_apply(3);OK(lanes.value[l][0]==783&&lane_on(l,0));
 for(int i=1;i<64;i++)OK(lanes.value[l][i]==snapshot.value[l][i]&&lane_on(l,i)==!!(snapshot.steps[l][i>>4]&(1u<<(i&15))));
 OK(lanes.count[l]==32&&lanes.enabled==snapshot.enabled&&lane_curve(l)==CURVE_ROUND);
 ctrl[MODE]=5;ctrl[REPEAT]=1;tw_start(100,0);lane_apply(0,0);OK(ctrl[BEAT]==783);
 now=300;sky_apply(4);OK(ctrl[BEAT]==2871&&(lane_override&(1u<<l)));tw_background();OK(ctrl[BEAT]==2871);
 tw_stop(400);tw_start(500,0);tw_background();OK(lanes.value[l][0]==2871&&!(lane_override&(1u<<l)));tw_stop(600);
 puts("Custom points, masks and hidden values preserved; active playback manual override, next start seeded");
 // No data or Manual cannot seed a lane.
 snapshot=lanes;sky_apply(0);for(int i=1;i<SKY_N;i++)if(sky_catalog[i].kind==SKY_NODATA){sky_apply(i);break;}
 weather_apply(0);OK(!memcmp(&snapshot,&lanes,sizeof lanes));
 // During a recording a later preset is captured at current step, not first.
 app_init();ctrl[MODE]=5;lane_all=1;now=0;tw_start(now,2);int before=lanes.value[1][0];
 now=8000;sky_apply(4);tw_background();OK(lanes.value[1][0]==before&&lanes.value[1][8]==2871);tw_stop(now);
 OK(lane_save()==0);app_init();OK(lanes.value[1][0]==before&&lanes.value[1][8]==2871);
 puts("No-data/manual do not overwrite; mid-take recording and compact save/load preserved");
 return 0;
}