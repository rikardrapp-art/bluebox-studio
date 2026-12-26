#ifndef BLUEBOX_LFO_M4_H
#define BLUEBOX_LFO_M4_H
#include "lfo_params.h"
#include "auto_params.h"
/* The LFO page (A on MAIN; LFO.md): settings and drawing in lfo_m4.c, its
 * buttons and knobs in edit_page_m4.c, whose view it uses. */
#define LFO_RATES 15u
#define LFO_HZ 1001u
struct lfo_set {uint8_t on,sync,retrig,shape,track,pad;uint16_t id,depth,phase,rate,hz;};   /* rate: with the song, hz: free */
struct lfo_m4 {
    struct lfo_box box;                /* first: its address is what the audio core gets */
    struct lfo_set set[LFO_COUNT];
    uint32_t sel,learn,learn_at,old;   /* learn: waits for a knob; old: look for step 120's LFO in the project */
    uint32_t painted,face,wait[LFO_COUNT];   /* wait: ms, on its way off (tell) */
    int32_t seen[AUTO_TRACKS][AUTO_CHOICES];
    struct lfo_set copy,was;           /* step 135: COPY's; what CLEAR took, */
    uint32_t copied,was_of;            /* from LFO was_of-1 (0: none) */
};
enum {LO_TURN,LO_HOME,LO_PICK,LO_ON,LO_CLEAR,LO_SYNC,LO_RETRIG,LO_COPY,LO_PASTE};   /* PICK: a box touched, the chosen or a free one: LEARN */
enum {LL_ON=1,LL_SYNC=4,LL_RETRIG=8};   /* lfo_lit: bits as the buttons ON, CLEAR, SYNC, RETRIG */
int lfo_op(unsigned op,unsigned k,int d,int fast);      /* what came of it: AV_* */
int lfo_drag(unsigned k,int d,int32_t *rest);
unsigned lfo_lit(void);
unsigned lfo_due(void);                                 /* bit 0: draw again, bit 1: the buttons too */
void lfo_paint(void *surface,const struct tl_geo *g,const struct auto_field *f);
/* for auto_m4.c */
void lfo_boot(struct auto_box *b);
int lfo_main(struct auto_m4 *a,int busy);               /* 1: a knob was learnt */
void lfo_reset(void);
void lfo_save(void *session,void *doc);
void lfo_load(void *session);
char *lfo_text(char *d);                                /* "LFO 1: TRACK 3 PAN" */
/* from auto_m4.c */
struct auto_m4 *auto_here(void);
unsigned auto_choice(unsigned i);                       /* what can be learnt: 0 the Level ..; 0 after the last */
void auto_name(char *d,unsigned id);
int auto_plays(const struct auto_m4 *a,unsigned c,unsigned id);   /* its value is the automation's now */
void *auto_element(void *node);
void auto_set_int(void *e,const char *name,int v);
int auto_get_int(void *e,const char *name);
#endif
