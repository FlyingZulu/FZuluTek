#ifndef STATUS_SURFACE_H
#define STATUS_SURFACE_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
typedef struct { uint16_t *pixels; int w,h,stride; } zu_surface;
static inline uint16_t zu_rgb565(unsigned r,unsigned g,unsigned b){return (uint16_t)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));}
#endif
