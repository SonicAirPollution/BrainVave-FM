/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#define HYBRID_RESONANCE 1
static volatile uint8_t hy_screen,hy_overload;
void app_init(void);
void app_render(int32_t*,uint32_t,uint32_t);
void app_panic(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char*,const char*);
void tw_background(void);
void tw_force_home(void);
int tw_bus_active(void);
void tw_draw_only(void);

void tw_pitch_levels(uint8_t level[12]);

int tw_pitch_keys_allowed(void);

void tw_pull_reference(int *beat,int *center,int *amount);
static int32_t hy_pitch_fine(int32_t pitch16);
static uint32_t hy_lfo_inc(unsigned rate);

void tw_sync_input(void);
