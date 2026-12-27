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
 app_init();OK(SKY_N==511&&SKY_CELESTIAL_N==475&&sky_idx==3&&ctrl[BEAT]==783);
 int count=0,unknown=0,modeled=0;
 for(int i=1;i<SKY_CELESTIAL_N;i++){
  const SkyPreset *s=&sky_catalog[i];
  if(s->kind==SKY_NODATA){unknown++;int old=ctrl[BEAT];OK(!sky_apply(i)&&ctrl[BEAT]==old);}
  else{count++;if(s->kind==SKY_MODEL)modeled++;OK(s->beat<=8000&&s->beat>0&&sky_apply(i)&&ctrl[BEAT]==s->beat);}
 }
 OK(count==59&&unknown==415&&modeled==7);
 for(int i=SKY_CELESTIAL_N;i<SKY_N;i++){OK(sky_catalog[i].beat>0&&sky_catalog[i].beat<=8000&&sky_playable(i));}
 sky_apply(492);sky_full=0;sky_scroll(1);OK(sky_idx==493&&ctrl[BEAT]==1300);
 sky_apply(510);OK(ctrl[BEAT]==8000);sky_scroll(1);OK(sky_idx==0);
 app_init();ctrl[CENTER]=6000;ctrl[BEAT]=8000;tw_start(0,0);
 for(int j=0;j<20;j++)app_render(out,128,4096);OK(dsp.c>59.9f&&dsp.b>79.9f);
 puts("36 EEG reference choices, all playable and capped at 80 Hz; maximum beat at minimum carrier tested");
 app_init();enc[EN_PRESET]=1;app_input_only();OK(ctrl[BEAT]==2871&&sky_idx==4);
 enc[EN_PRESET]=-1;app_input_only();OK(ctrl[BEAT]==783);
 // All versus playable filter and group jumps.
 sky_apply(5);tap(B_OCTUP);OK(sky_catalog[sky_idx].system==5&&ctrl[BEAT]==68);
 tap(B_SEL);OK(sky_full);tap(B_SEL);OK(!sky_full);
 // Every weather recipe is within its control ranges and leaves carrier/beat alone.
 int c=ctrl[CENTER],b=ctrl[BEAT];
 for(int i=1;i<WX_N;i++){
  for(int j=0;j<25;j++){int k=weather_ctrl[j];OK(weather[i].v[j]>=lower[k]&&weather[i].v[j]<=upper[k]);}
  weather_apply(i);OK(ctrl[CENTER]==c&&ctrl[BEAT]==b&&!strcmp(weather_label(),weather[i].name));
 }
 weather_idx=0;enc[EN_ALGO]=1;app_input_only();OK(weather_idx==1&&ctrl[COLOR]==0&&ctrl[BEAT]==b);
 // SELECT cycles every page both ways; direct controls remain valid.
 tap(B_HOME);unsigned mask=0;for(int i=0;i<8;i++){mask|=1u<<page;enc[EN_SELECT]=1;app_input_only();}
 OK(mask==255&&page==0);enc[EN_SELECT]=-1;app_input_only();OK(page==4);
 // SEL short toggles; hold plus K3 changes fine without toggling.
 int enabled=lanes.enabled&1;tap(B_SEL);OK((!!(lanes.enabled&1))!=!!enabled);
 int value=lanes.value[0][0];buttons=1u<<B_SEL;app_input_only();enc[EN_K3]=3;app_input_only();buttons=0;app_input_only();
 OK(lanes.value[0][0]==value+3&&lanes.enabled&1);
 // Recording keeps the editing page and captures celestial/ weather changes through lane controls.
 tap(B_GLO);tap(B_REC);OK(page==4&&recording==2);
 tap(B_HOME);enc[EN_PRESET]=1;enc[EN_ALGO]=1;app_input_only();
 OK(lanes.value[1][0]==ctrl[BEAT]&&lanes.value[2][0]==ctrl[COLOR]);tap(B_REC);
 puts("59 playable presets, 415 unavailable records, seven published models; 80 Hz ceiling, weather isolation, all eight pages and fine/record control passed");
 return 0;
}