/* SPDX-License-Identifier: GPL-3.0-only
 * Independent Twinwave instrument on Felucca's panel, and dry auxiliary audio bus.
 * No changes to the native project, preset or sample formats. */
uint32_t plat_ms(void){return fm1_ms;}
uint32_t plat_buttons(void){
    uint32_t b=0;
    for(unsigned i=0;i<NB;i++)if(fm1_in.buttons&(1u<<panel.btn[i]))b|=1u<<i;
    return b;
}
uint32_t plat_keys(void){return fm1_in.notes;}
int32_t plat_enc(int role){return panel_enc(role);}
int plat_store_load(uint32_t obj,void* dst,uint32_t max){
    if(!flash_ok||obj==1||obj>4)return -1;
    return st_load(OBJ_TW_TAKE+(obj?obj-1:0),dst,max);
}
int plat_store_save(uint32_t obj,const void* src,uint32_t len){
    if(!flash_ok||song.playing||song.rec||obj==1||obj>4)return -1;
    return st_save(OBJ_TW_TAKE+(obj?obj-1:0),src,len);
}
void hy_cv_begin(uint32_t w,uint32_t h,uint16_t bg){cv_oy=0;cv_scroll=0;cv_begin(w,h,bg);}
void hy_cv_rect(int32_t x,int32_t y,int32_t w,int32_t h,uint16_t c){cv_rect(x,y,w,h,c);}
void hy_cv_blit(uint32_t x,uint32_t y){cv_blit(x,y);}
typedef struct {int id;} hy_font_t;
static const aafont_t* hy_font(const hy_font_t*f){return f->id==2?&AF_M:&AF_S;}
int32_t hy_cv_text(int32_t x,int32_t y,const hy_font_t*f,const char*s,uint16_t c){return cv_text(x,y,hy_font(f),s,c);}
int32_t hy_text_w(const hy_font_t*f,const char*s){return text_w(hy_font(f),s);}
void plat_lights(uint32_t b,uint32_t keys,uint32_t db,uint32_t dk,int glow){
    uint8_t lit[FM1_NCOL]={0},dim[FM1_NCOL]={0};
    led_pos_init();
    for(unsigned i=0;i<NB;i++){
        led_put(lit,panel.btn[i],(b>>i)&1u);led_put(dim,panel.btn[i],(db>>i)&1u);
    }
    for(unsigned i=0;i<27;i++){
        led_put(lit,14+i,(keys>>i)&1u);led_put(dim,14+i,(dk>>i)&1u);
    }
    fm1_led_dim_level(glow==1);
    for(unsigned i=0;i<FM1_NCOL;i++){
        fm1_led_dim[i]=dim[i];fm1_led_breath[i]=fm1_led_mid[i]=0;fm1_led[i]=lit[i];
    }
}
void plat_leds(uint32_t b,uint32_t k){plat_lights(b,k,0,0,0);}
static uint8_t hy_wait,hy_recovery;
static void hy_boot_panel(int clean){
    /* Recovery/crash boot retains native Felucca, normal boot opens BrainVave.
     * Neither transport is started by opening the dashboard. */
    hy_screen=(uint8_t)!!clean;
    hy_wait=hy_recovery=0;
    if(hy_screen){
        uint32_t combo=(1u<<panel.btn[B_HOME])|(1u<<panel.btn[B_GLO]);
        hy_wait=(fm1_in.buttons&combo)==combo;
        tw_force_home();tw_sync_input();
        (void)fm1_input_edges(0);(void)fm1_input_note_edges();
        for(unsigned j=0;j<NE;j++)(void)panel_enc(j);
    }
}
static void hy_input(void){
    uint32_t combo=(1u<<panel.btn[B_HOME])|(1u<<panel.btn[B_GLO]);
    uint32_t held=fm1_in.buttons;
    if(hy_overload){hy_overload=0;app_panic();if(hy_screen)app_say("TWIN CPU MUTE",0);else ui_message("TWIN CPU MUTE");}
    /* Both OCT keys belong to native update mode, not the celestial
     * group selector. Consume until both are released, then redraw. */
    uint32_t oct=(1u<<panel.btn[B_OCTDN])|(1u<<panel.btn[B_OCTUP]);
    if(hy_screen&&((held&oct)==oct||hy_recovery||ui.uboot)){
        hy_recovery=1;
        (void)fm1_input_edges(0);(void)fm1_input_note_edges();
        for(unsigned j=0;j<NE;j++)(void)panel_enc(j);
        tw_background();
        if(!(held&oct)&&!ui.uboot){hy_recovery=0;tw_sync_input();}
        return;
    }
    if(!hy_wait&&(held&combo)==combo){
        hy_wait=1;hy_screen^=1u;
        ui.pg_down=0;ui.home_t0=ui.rec_t0=ui.save_t0=0;
        ui.layer=0;kb_lock=kb_mask=0;
        ui.force=1;scr_wake_now();
        tw_force_home();
        lcd_fill(0,0,240,240,T_BG);
    }
    if(hy_wait){
        (void)fm1_input_edges(0);(void)fm1_input_note_edges();
        for(unsigned j=0;j<NE;j++)(void)panel_enc(j);
        tw_background();
        if(!(held&combo))hy_wait=0;
        return;
    }
    if(hy_screen){
        (void)fm1_input_edges(0);(void)fm1_input_note_edges();
        app_input_only();
    }else{
        tw_background();ui_input();
    }
}
/* Overlay only ordinary melodic keys; existing layer, step, menu,
 * drum, slice maps and pressed/playing LEDs keep their native meaning. */
static void hy_pitch_keys(int enable){
    uint8_t level[12];
    unsigned bank=fm1_pitch_bank^1u;
    memset(fm1_pitch_mask[bank],0,sizeof fm1_pitch_mask[bank]);
    if((enable==2 || (enable==1 && !fm1_led_anim_on() && !keys_own() && !ui.menu && !ui.confirm && !ui.uboot && !song.seq_mode && !song_keys_on()))){
        const track_t *t=TSEL;const engine_t *e=ENGINES[eng_idx(t->eng_req)];
        tw_pitch_levels(level);
        led_pos_init();
        for(unsigned k=0;k<27u;k++){
            if(enable==1 && e->keys && e->keys(t,k)>=0)continue;
            /* BrainVave has no native playable key mapping; use the actual printed chromatic key layout (F..G). */
            unsigned note=enable==2?53u+k:kb_map(t,k);
            if(note>127u)continue;
            unsigned g=level[note%12u];
            if(!g)continue;
            /* Rounded 1..16 brightness levels, phases spread across frames. */
            unsigned duty=1u+g*15u/255u;
            for(unsigned ph=0;ph<16u;ph++){
                unsigned rev=((ph&1u)<<3)|((ph&2u)<<1)|((ph&4u)>>1)|((ph&8u)>>3);
                if(rev<duty)led_put(fm1_pitch_mask[bank][ph],14u+k,1);
            }
        }
    }
    __asm__ volatile("" ::: "memory");
    fm1_pitch_bank=(uint8_t)bank;
}

#include "harmonic_pull.h"
typedef struct {int16_t fine[128];int32_t rate[128];} hy_pull_table_t;
static hy_pull_table_t hy_pull_tables[2] __attribute__((section(".pool")));
static hy_pull_table_t hy_pull_target __attribute__((section(".pool")));
static volatile uint8_t hy_pull_bank;
static int hy_pull_oldbeat=-1,hy_pull_oldcenter=-1,hy_pull_oldamount=-1;
static int hy_pull_pending;
static int32_t hy_pitch_fine(int32_t pitch16){
    return hy_pull_tables[hy_pull_bank].fine[(unsigned)(pitch16+8)>>4 > 127u?127u:(unsigned)(pitch16+8)>>4];
}
static uint32_t hy_lfo_inc(unsigned rate){
    return LFO_INC[rate&127]+(uint32_t)hy_pull_tables[hy_pull_bank].rate[rate&127];
}
static void hy_pull_refresh(void){
    int beat,center,amount;
    tw_pull_reference(&beat,&center,&amount);
    if(beat!=hy_pull_oldbeat||center!=hy_pull_oldcenter||amount!=hy_pull_oldamount){
        hy_pull_oldbeat=beat;hy_pull_oldcenter=center;hy_pull_oldamount=amount;
        uint32_t b=pull_mhz_inc(10u*beat),c=pull_mhz_inc(10u*center);
        uint32_t l=center?pull_mhz_inc(10*center-5*beat):0;
        uint32_t r=center?pull_mhz_inc(10*center+5*beat):0;
        for(unsigned i=0;i<128;i++){
            hy_pull_target.fine[i]=(int16_t)pull_pitch_refs(pitch_inc(i*16u),b,c,l,r,amount);
            hy_pull_target.rate[i]=pull_rate(LFO_INC[i],b*CTL,amount);
        }
        hy_pull_pending=1;
    }
    if(!hy_pull_pending)return;
    unsigned src=hy_pull_bank,dst=src^1u;
    int keep=0;
    for(unsigned i=0;i<128;i++){
        int32_t f=pull_slew(hy_pull_tables[src].fine[i],hy_pull_target.fine[i],3);
        int32_t r=pull_slew(hy_pull_tables[src].rate[i],hy_pull_target.rate[i],(int32_t)(LFO_INC[i]/64u)+1);
        hy_pull_tables[dst].fine[i]=(int16_t)f;
        hy_pull_tables[dst].rate[i]=r;
        keep|=(f!=hy_pull_target.fine[i]||r!=hy_pull_target.rate[i]);
    }
    __asm__ volatile("" ::: "memory");
    hy_pull_bank=(uint8_t)dst;hy_pull_pending=keep;
}

static void hy_draw(void){
    hy_pull_refresh();
    if(hy_screen){
        if(ui.uboot){hy_pitch_keys(0);scr_wake_now();draw_uboot();return;}
        if(!hy_wait)tw_draw_only();
        hy_pitch_keys(!hy_wait&&tw_pitch_keys_allowed()?2:0);
        return;
    }
    ui_leds();hy_pitch_keys(1);ui_draw();
}
