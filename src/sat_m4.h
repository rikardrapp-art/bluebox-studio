#include "granular_params.h"
#include "shoegaze_params.h"
#include "tape_params.h"
#include "insert_params.h"
#include "duck_params.h"
/* Desktop 1.5.2 native parameter registration; verified unused id 0x43.
 * Preserve the final stock definition/default before appending our own. */
static void ext_defs(void *table);      /* ext_insert_m4.h */
static void ext_defaults(void *set);
typedef void (*def_fn)(void *,unsigned,unsigned,const char *,int,int,const char *);
#define STOCK_DEF ((def_fn)0x08134c8du)
void sat_defs(void *table,unsigned id,unsigned type,const char *label,int min,int max,const char *key) {
    STOCK_DEF(table,id,type,label,min,max,key);
    STOCK_DEF(table,0x43,8,"Saturate:",0,1000,"mstdrive");
    static const char *const sat_modes[]={"Soft","Tape"};
    ((void (*)(void *,unsigned,const char *,const char *const *,unsigned,const char *))0x08134c39u)
        (table,MT_MODE,"Sat Mode:",sat_modes,2,"mstsatmode");
    STOCK_DEF(table,MT_TONE,8,"Tape Tone:",0,1000,"msttapetone");
    STOCK_DEF(table,MT_OUTPUT,7,"Sat Out:",-12000,6000,"mstsatout");
    STOCK_DEF(table,0x3a,8,"Drift:",0,1000,"dlyflutter");
    STOCK_DEF(table,0x3d,8,"To Rev:",0,1000,"dlysend");
    STOCK_DEF(table,0x4a,1,"Pitch:",-12,12,"dlypitch");
    STOCK_DEF(table,0x4b,4,"Pitch:",0,1,"dlypitchon");
    static const char *const modes[]={"Warp delay","Granular","Tape","Ducked","Reverse","Delay","Stasis","Flux","Spiral"};   /* G29: Blur is shown as Flux; G30: Spiral */
    ((void (*)(void *,unsigned,const char *,const char *const *,unsigned,const char *))0x08134c39u)
        (table,G_MODE,"Mode:",modes,FX1_MODES,"dlymode");
    STOCK_DEF(table,G_POS,8,"Position:",0,1000,"grnposition");
    STOCK_DEF(table,G_SIZE,1,"Size ms:",20,250,"grnsize");
    STOCK_DEF(table,G_DENSITY,1,"Density:",1,4,"grndensity");
    STOCK_DEF(table,G_JITTER,8,"Jitter:",0,1000,"grnjitter");
    STOCK_DEF(table,G_FREEZE,4,"Freeze:",0,1,"grnfreeze");
    STOCK_DEF(table,G_REVERSE,4,"Reverse:",0,1,"grnreverse");
    STOCK_DEF(table,T_DRIVE,8,"Drive:",0,1000,"tapedrive");
    STOCK_DEF(table,T_DUCK,8,"Duck:",0,1000,"dlyduck");
    STOCK_DEF(table,T_RELEASE,1,"Release ms:",20,2000,"duckrelease");
    STOCK_DEF(table,T_SEGMENT,1,"Segment ms:",40,600,"revsegment");
    STOCK_DEF(table,T_TONE,8,"Tone:",0,1000,"revtone");
    STOCK_DEF(table,T_HICUT,1,"Hi C:",500,16000,"tapehicut");
    STOCK_DEF(table,T_LOCUT,1,"Lo C:",20,2000,"tapelocut");
    STOCK_DEF(table,T_WILD,4,"Wild:",0,1,"tapewild");
    /* FX1 mode 6, Freeze (spectral freeze) */
    STOCK_DEF(table,F_FREEZE,4,"Freeze:",0,1,"frzon");
    STOCK_DEF(table,F_FADE,8,"Fade:",0,1000,"frzfade");
    STOCK_DEF(table,F_DRIFT,8,"Wandr:",0,1000,"frzdrift");   /* G28: WANDR (the delays' Drift is different) */
    STOCK_DEF(table,F_TONE,8,"Tone:",0,1000,"frztone");
    STOCK_DEF(table,F_LEVEL,8,"Level:",0,1000,"frzlevel");
    static const char *const frz_times[F_TIME_ITEMS]={"1/64","1/32","1/16","1/8","1/4","1/2","1 bar"};
    ((void (*)(void *,unsigned,const char *,const char *const *,unsigned,const char *))0x08134c39u)
        (table,F_TIME,"Time:",frz_times,F_TIME_ITEMS,"frztime");
    static const char *const frz_tmodes[2]={"SNAP","CHOP"};   /* G28: were STEP / GATE */
    ((void (*)(void *,unsigned,const char *,const char *const *,unsigned,const char *))0x08134c39u)
        (table,F_TMODE,"Mode:",frz_tmodes,2,"frzmode");
    /* FX1 mode 7, Blur */
    STOCK_DEF(table,B_BLUR,8,"Blur:",0,1000,"blurtime");
    STOCK_DEF(table,B_DRIFT,8,"Wandr:",0,1000,"blurdrift");
    STOCK_DEF(table,B_TONE,8,"Tone:",0,1000,"blurtone");
    STOCK_DEF(table,B_LEVEL,8,"Level:",0,1000,"blurlevel");
    /* FX1 mode 8, Spiral */
    STOCK_DEF(table,S_SHIFT,8,"Shift:",0,1000,"spishift");
    STOCK_DEF(table,S_SPREAD,4,"Sprd:",0,1,"spispread");
    STOCK_DEF(table,0x1ae,7,"Gate:",-96000,-12000,"ngthreshold");
    /* Ordinal 0 is a fresh track's CLIP before INSRT is switched on (was Off);
     * ordinal 2 was SIN, loaded as CLIP. 5..8 are filters, 9..14 the SPEC
     * group: frequency shifter (F1) and resonator bank (F4). */
    static const char *const insert_modes[]={"CLIP","CLIP","CLIP","FOLD","WRAP","LP","BP","HP","DJ","SHFT","SPRD","RING","HARM","CHRD","BELL","SAT"};
    ((void (*)(void *,unsigned,const char *,const char *const *,unsigned,const char *))0x08134c39u)
        (table,INS_MODE,"Insert:",insert_modes,16,"insmode");
    STOCK_DEF(table,INS_DRIVE,8,"Drive:",0,1000,"insdrive");
    STOCK_DEF(table,INS_TONE,8,"Tone:",0,1000,"instone");
    STOCK_DEF(table,INS_MIX,8,"Mix:",0,1000,"insmix");
    STOCK_DEF(table,INS_OUTPUT,7,"Output:",-18000,6000,"insoutput");
    static const char *const on_off[]={"Off","On"};
    ((void (*)(void *,unsigned,const char *,const char *const *,unsigned,const char *))0x08134c39u)
        (table,INS_ON,"Insert On:",on_off,2,"inson");
    static const char *const insert_chords[]={"MIN9","MAJ9","MIN7","MAJ7","SUS","5THS","4THS","DIM"};
    ((void (*)(void *,unsigned,const char *,const char *const *,unsigned,const char *))0x08134c39u)
        (table,INS_CHORD,"Chord:",insert_chords,INS_CHORD_COUNT,"inschord");
    /* Keep the original style ordinals; only the final row is experimental. */
    static const char *const styles[]={"Tight Ambience","Bright Room","Large Room","Wide Slap","Notchy Ambiance","Reso Room","Marble Hall","Chamber","Dark Hall","Small Hall","Gated","Arena","Long Bright Bloom","Gravitas","Clouds","Gazer"};
    ((void (*)(void *,unsigned,const char *,const char *const *,unsigned,const char *))0x08134c39u)
        (table,0x155,"Style:",styles,16,"r2style");
    STOCK_DEF(table,SG_SAT,8,"Saturate:",0,1000,"sgsat");
    STOCK_DEF(table,SG_SIZE,8,"Size:",0,1000,"sgsize");
    STOCK_DEF(table,SG_DIFF,8,"Diffusion:",0,1000,"sgdiff");
    STOCK_DEF(table,SG_MOD,8,"Mod Depth:",0,1000,"sgmod");
    STOCK_DEF(table,SG_RATE,1,"Rate mHz:",10,2000,"sgrate");
    STOCK_DEF(table,SG_HICUT,1,"Hi C:",500,16000,"sghicut");
    STOCK_DEF(table,SG_LOCUT,1,"Lo C:",20,2000,"sglocut");
    ext_defs(table);
}
typedef void (*add_fn)(void *,unsigned,int);
#define STOCK_ADD ((add_fn)0x0812028fu)
void sat_default(void *set,unsigned id,int value) {
    STOCK_ADD(set,id,value);
    STOCK_ADD(set,0x43,0);
    STOCK_ADD(set,MT_MODE,0);STOCK_ADD(set,MT_TONE,500);STOCK_ADD(set,MT_OUTPUT,0);
    ext_defaults(set);
}
void sg_defaults_ui(void *set,unsigned id,int value) {
    STOCK_ADD(set,id,value);
    static const struct {uint16_t id;int16_t value;} defaults[]={
        {SG_SAT,350},{SG_SIZE,600},{SG_DIFF,750},{SG_MOD,250},
        {SG_RATE,200},{SG_HICUT,5500},{SG_LOCUT,120},
        /* FX2 duck (duck_params.h): Off */
        {DUCK_ID(1,0),DUCK_SRC_OFF},{DUCK_ID(1,1),DUCK_THR_DEFAULT},{DUCK_ID(1,2),DUCK_DEPTH_DEFAULT},
        {DUCK_ID(1,3),DUCK_ATTACK_DEFAULT},{DUCK_ID(1,4),DUCK_HOLD_DEFAULT},{DUCK_ID(1,5),DUCK_RELEASE_DEFAULT}
    };
    for(unsigned i=0;i<sizeof(defaults)/sizeof(defaults[0]);i++)
        STOCK_ADD(set,defaults[i].id,defaults[i].value);
}

void dly_defaults(void *set) {
    static const struct {uint16_t id;int16_t value;} defaults[]={
        {0x33,400},{0x39,400},{0xe,120},{0xcb,1000},{0x4a,0},{0x3a,0},{0x3d,0},
        {0xca,1},{0x35,1},{0x36,1},{0x4b,0},{0x37,0},{0x34,6},
        {G_MODE,5},{G_POS,250},{G_SIZE,80},{G_DENSITY,4},{G_JITTER,0},{G_FREEZE,0},{G_REVERSE,0},
        {T_DRIVE,350},{T_DUCK,700},{T_RELEASE,300},{T_SEGMENT,400},{T_TONE,650},{T_HICUT,6000},{T_WILD,0},{T_LOCUT,20},
        {F_FREEZE,0},{F_FADE,300},{F_DRIFT,150},{F_TONE,750},{F_LEVEL,500},{F_TIME,3},{F_TMODE,0},   /* G26: Time 1/8 */
       
        {B_BLUR,500},{B_DRIFT,0},{B_TONE,750},{B_LEVEL,475},   /* G34: Flux Level -5% */
        {S_SHIFT,832},{S_SPREAD,0},   /* G33: Spiral, about +77 Hz a repeat (was 700, +5 Hz) */
        /* FX1 duck (duck_params.h): Off */
        {DUCK_ID(0,0),DUCK_SRC_OFF},{DUCK_ID(0,1),DUCK_THR_DEFAULT},{DUCK_ID(0,2),DUCK_DEPTH_DEFAULT},
        {DUCK_ID(0,3),DUCK_ATTACK_DEFAULT},{DUCK_ID(0,4),DUCK_HOLD_DEFAULT},{DUCK_ID(0,5),DUCK_RELEASE_DEFAULT}
    };
    for(unsigned i=0;i<sizeof(defaults)/sizeof(defaults[0]);i++)
        STOCK_ADD(set,defaults[i].id,defaults[i].value);
}
