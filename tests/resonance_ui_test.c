/* Host raster preview using the actual Felucca renderer and Twinwave port. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint16_t screen[240*240];

static void lcd_sync(void){}
static void lcd_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t *p){
 for(uint32_t j=0;j<h&&j+y<240;j++)for(uint32_t i=0;i<w&&i+x<240;i++)screen[(j+y)*240+i+x]=((p[j*w+i]<<8)|(p[j*w+i]>>8));
}
#include "../firmware/src/gfx.c"
void hy_cv_begin(uint32_t w,uint32_t h,uint16_t bg){cv_oy=0;cv_scroll=0;cv_begin(w,h,bg);}
void hy_cv_rect(int32_t x,int32_t y,int32_t w,int32_t h,uint16_t c){cv_rect(x,y,w,h,c);}
void hy_cv_blit(uint32_t x,uint32_t y){cv_blit(x,y);}
typedef struct {int id;} hy_font_t;
static const aafont_t* hy_font(const hy_font_t*f){return f->id==2?&AF_M:&AF_S;}
int32_t hy_cv_text(int32_t x,int32_t y,const hy_font_t*f,const char*s,uint16_t c){return cv_text(x,y,hy_font(f),s,c);}
int32_t hy_text_w(const hy_font_t*f,const char*s){return text_w(hy_font(f),s);}

static uint32_t now,buttons,keys;static int enc[7];
uint32_t plat_ms(void){return now;}uint32_t plat_buttons(void){return buttons;}uint32_t plat_keys(void){return keys;}
int32_t plat_enc(int r){int x=enc[r];enc[r]=0;return x;}
int plat_store_load(uint32_t o,void*d,uint32_t n){return -1;}
int plat_store_save(uint32_t o,const void*d,uint32_t n){return 0;}
void plat_lights(uint32_t b,uint32_t k,uint32_t db,uint32_t dk,int g){}
void plat_leds(uint32_t b,uint32_t k){}
void app_render(int32_t*,uint32_t,uint32_t);void app_init(void);void app_input_only(void);void tw_draw_only(void);
static void tap(int b){buttons=1u<<b;app_input_only();buttons=0;app_input_only();}
static void spin(int e,int n){enc[e]=n;app_input_only();}
static void shot(const char*name){now+=100;tw_draw_only();FILE *f=fopen(name,"wb");fprintf(f,"P6\n240 240\n255\n");for(int i=0;i<57600;i++){uint16_t p=screen[i];fputc(((p>>11)&31)*255/31,f);fputc(((p>>5)&63)*255/63,f);fputc((p&31)*255/31,f);}fclose(f);}
static void advance(int frames){
 int32_t pcm[256];
 while(frames>0){int n=frames>128?128:frames;app_render(pcm,n,4096);frames-=n;}
}
int main(void){
 app_init();tap(9);shot("ambient-pull-default.ppm");spin(1,65);shot("ambient-pull-max.ppm");spin(1,-100);shot("ambient-pull-off.ppm");puts("SEQ pull control rendered");return 0;
}
