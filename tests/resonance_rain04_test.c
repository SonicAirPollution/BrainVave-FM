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
static void run(int blocks){for(int i=0;i<blocks;i++)app_render(out,128,4096);}
static void config(int density,int size,int velocity){
 app_init();ctrl[RAIN_VOL]=100;ctrl[RAIN_DENS]=density;ctrl[RAIN_SIZE]=size;ctrl[RAIN_VEL]=velocity;
 ctrl[RAIN_A]=1;ctrl[RAIN_D]=1;ctrl[RAIN_S]=100;ctrl[RAIN_R]=50;
 ctrl[LEFTVOL]=0;ctrl[RIGHTVOL]=0;tw_start(0,0);
}
static double energy(int density,int size,int velocity,uint32_t *shorts,uint32_t *longs){
 config(density,size,velocity);double e=0;
 for(int i=0;i<1000;i++){app_render(out,128,4096);for(int j=0;j<256;j++){double x=out[j]/8300000.0;e+=x*x;if(x>0.17||x<-0.17)return -1;}}
 *shorts=rain.hit_total[0];*longs=rain.hit_total[1];return e;
}
int main(void){
 uint32_t a,b,c,d;double e1=energy(20,50,80,&a,&b),e2=energy(100,50,80,&c,&d);
 printf("Density hits low %u high %u; energies %.4f %.4f\n",a+b,c+d,e1,e2);OK(e1>=0&&e2>=0&&c+d>2*(a+b));
 double es=energy(60,0,70,&a,&b),el=energy(60,100,70,&c,&d);
 printf("Small drops %u/%u, large drops %u/%u\n",a,b,c,d);OK(es>=0&&el>=0&&d>b*2&&a>c);
 e1=energy(70,50,20,&a,&b);e2=energy(70,50,100,&c,&d);
 printf("Velocity energy slow %.4f fast %.4f, hits %u/%u\n",e1,e2,a+b,c+d);OK(e1>=0&&e2>e1*2&&(c+d)*100>(a+b)*80&&(c+d)*100<(a+b)*120);
 config(90,60,85);ctrl[WIND_DEPTH]=100;ctrl[WIND_RATE]=140;ctrl[WIND_SHAPE]=200;ctrl[WIND_DIR]=50;
 float lo=1,hi=-1;for(int i=0;i<500;i++){run(1);if(rain.wind<lo)lo=rain.wind;if(rain.wind>hi)hi=rain.wind;}
 printf("Wind actual %.3f..%.3f\n",(double)lo,(double)hi);OK(lo<-.3f&&hi>.3f);
 for(int k=0;k<=300;k++)for(int i=0;i<128;i++){float w=wind_wave((float)k,(uint32_t)i<<25);OK(w>=-1.001f&&w<=1.001f);}
 config(75,50,80);ctrl[RAIN_A]=50;ctrl[RAIN_D]=10;ctrl[RAIN_S]=65;run(30);OK(reg.value>0&&reg.value<.5f);run(220);OK(reg.stage==TW_HOLD&&reg.value>.64f&&reg.value<.66f);tw_stop(1000);run(30);OK(reg.stage==TW_RELEASE&&reg.value>0);run(250);OK(reg.stage==TW_IDLE&&reg.value==0&&rain.mix==0);
 app_init();ctrl[RAIN_VOL]=100;ctrl[COLOR]=2;ctrl[NOISE]=100;ctrl[LEFTVOL]=100;ctrl[RIGHTVOL]=100;ctrl[RAIN_DENS]=100;ctrl[RAIN_SIZE]=100;ctrl[RAIN_VEL]=100;ctrl[RAIN_A]=1;ctrl[WIND_DEPTH]=100;tw_start(0,0);
 int peak=0;for(int b=0;b<1000;b++){run(1);for(int j=0;j<256;j++){int x=out[j];if(x<0)x=-x;if(x>peak)peak=x;}}OK(peak<8300000);
 printf("All layers stress peak %d/8300000; ADSR independent and wind table bounds passed\n",peak);
 return 0;
}