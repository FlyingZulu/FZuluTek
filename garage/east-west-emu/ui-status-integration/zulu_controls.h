/* Standalone host contract: no hardware mapping, no DSP, no allocation.
 * Binding of unconfirmed shortcuts and the Probi donor is intentionally external. */
#ifndef ZULU_CONTROLS_H
#define ZULU_CONTROLS_H
#include <stdint.h>
#include <stdbool.h>
#define ZULU_DECK_BANKS 4
#define ZULU_DECK_SLOTS 4
#define ZULU_PROBI_COUNT 8 /* Bribri reference: Beat, Turing, PCM, Grain, FX, 3 boards. Not a FM1 feature count. */
#define ZULU_UNASSIGNED UINT16_MAX
typedef enum { Z_OCT_DOWN, Z_OCT_UP, Z_NONE, Z_ZU, Z_LU, Z_UNRESOLVED_SHIFT } z_action;
typedef struct { uint16_t slot[ZULU_DECK_BANKS][ZULU_DECK_SLOTS]; uint8_t bank; } z_deck;
typedef struct { bool selected, bypass; } z_probi;
typedef void (*z_roll)(void *ctx, unsigned instance);
typedef void (*z_set)(void *ctx, uint16_t parameter, int delta);
static inline z_action z_octave(bool up, bool rec, bool black_in_menu) {
    if (rec && black_in_menu) return Z_UNRESOLVED_SHIFT; /* no invented precedence */
    if (black_in_menu) return Z_NONE; /* menu adapter owns local shift */
    if (rec) return up ? Z_LU : Z_ZU;
    return up ? Z_OCT_UP : Z_OCT_DOWN;
}
static inline void z_deck_init(z_deck *d) {
    d->bank=0;
    for (unsigned b=0;b<ZULU_DECK_BANKS;b++) for(unsigned k=0;k<ZULU_DECK_SLOTS;k++) d->slot[b][k]=ZULU_UNASSIGNED;
}
static inline bool z_deck_bank(z_deck *d,unsigned bank) {
    if(bank>=ZULU_DECK_BANKS) return false;
    d->bank=(uint8_t)bank; return true;
}
static inline bool z_deck_assign(z_deck *d,unsigned bank,unsigned slot,uint16_t parameter) {
    if(bank>=ZULU_DECK_BANKS || slot>=ZULU_DECK_SLOTS) return false;
    d->slot[bank][slot]=parameter; return true;
}
static inline bool z_deck_turn(const z_deck *d,unsigned slot,int delta,z_set set,void *ctx) {
    if (d->bank>=ZULU_DECK_BANKS || slot>=ZULU_DECK_SLOTS || !delta || !set) return false;
    uint16_t p=d->slot[d->bank][slot];
    if(p==ZULU_UNASSIGNED) return false;
    set(ctx,p,delta); return true;
}
/* Router only: actual parameter selection, probability and timing stay in the local donor. */
static inline bool z_probi_local(const z_probi *p,unsigned n,unsigned i,z_roll roll,void *ctx) {
    if(!p || i>=n || p[i].bypass || !roll) return false;
    roll(ctx,i); return true;
}
static inline unsigned z_probi_global(const z_probi *p,unsigned n,z_roll roll,void *ctx) {
    unsigned done=0;
    if(!p || !roll) return 0;
    for(unsigned i=0;i<n;i++) if(p[i].selected && z_probi_local(p,n,i,roll,ctx)) done++;
    return done;
}
#endif
