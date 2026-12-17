#pragma once
#include <stdint.h>
#include "plat.h"
#ifndef ZULU_WEST
#define ZULU_WEST 0
#endif
#if ZULU_WEST
#define APP_NAME "WEST UI REVIEW"
#else
#define APP_NAME "EAST UI REVIEW"
#endif
#define APP_SPLASH_RGB RGB(0,0,0)
#define APP_BLOCK 256u
enum {OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ};
#define APP_STORE_MAP {0xFC000u, 0xDC000u}
#define APP_HOST_EXPECT
void app_init(void);
void app_render(int32_t *lr,uint32_t n,uint32_t master);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a,const char *b);
int app_expect(const char *what,int *got);
