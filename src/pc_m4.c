/* Scenes experiment (bluebox-scenes), built on the PC-map experiment.
 * - Scenes: up to 16 snapshots of the mixer + FX state per project, saved and
 *   recalled from the PROJ File menu or by MIDI Program Change (program 0 =
 *   scene 1). Recall replays changed values through the native knob path, so
 *   sound and screen follow without loading anything. Stored as <scenes> in
 *   the project XML. See ../SCENES.md.
 * - Banks: MIDI Bank Select (CC 0) loads the project with that number (value 0
 *   = Bank 1), numbers assigned with File > Bank # (PC-map machinery: FNV-1a
 *   hashes of the lower-cased project name in settings.tml tags 0x20b+n,
 *   attributes pcmap0..pcmap127; see ../../bluebox-pc-map/INVESTIGATION.md).
 * Built as its own payload, so Cobalt's M4 code layout is unchanged. */
#include "shared.h"
#include "duck_params.h"
#include "loop_m4.h"
/* cm4: Gate Learn, User Settings' last row (gate_learn.h) */
void gate_learn_def(void *table);
int gate_learn_value(void);
void gate_learn_press(unsigned tap);   /* transport loop (LOOP.md) */
#include "disarm_params.h" /* Auto Disarm (DISARM.md) */
#include "sd_m4.h"    /* card work on PcmThread (step 78) */
#include "midi_ctrl_names.h" /* MIDI Controls value names */
typedef int (*get_fn)(void *,unsigned);
#define fw_get ((get_fn)0x08120235u)
typedef void (*def_fn)(void *,unsigned,unsigned,const char *,int,int,const char *);
#define STOCK_DEF ((def_fn)0x08134c8du)
typedef void (*add_fn)(void *,unsigned,int);
#define STOCK_ADD ((add_fn)0x0812028fu)
void sat_defs(void *table,unsigned id,unsigned type,const char *label,int min,int max,const char *key);
static void sc_boot(void);
#define PC_TAG0 0x20bu
#define PC_SLOTS 128u
#define PC_EVT 0x1f0u /* A-menu items 0x1f0 Bank #, 0x1f1 Save Scene, 0x1f2 Scene */
#define PC_BANK_CC 0x28bu /* settings tag "bankcc": 0 = Bank Select MSB (CC 0), 1 = LSB (CC 32) */
#define PC_SCENE_ROW 0x28cu /* scene page rows; values live in the scene bank */
#define PC_SAVE_ROW 0x28du
#define PC_BANKNUM_ROW 0x28eu
#define PC_CH 0x28fu /* settings "PC Ch" (key scenech): 0 All, 1 None, 2..17 = MIDI channel 1..16;
                         filters both Bank Select and Program Change */
#define PC_BANK_CH 0x290u /* s3/s3.1 "Bank Ch", unused since s3.2. S21: Tools "Dim No Input" (key dimnoinput,
                         read by cue_m4.c): 0 On (stock Cobalt look), 1 Off; old bankch values are ignored */
#define PC_MIDI_ROW 0x291u /* Tools row "MIDI Settings": a tap, or B with the row selected, opens the MIDI page */
#define PC_DIN_OUT 0x292u /* m3 MIDI page "DIN Out" (key dinout): 0 Default, 1 USB Thru, 2 All Thru */
#define PC_CC_SYNC 0x293u /* m8 MIDI page "Map CC Sync" (key ccsync, was m3 dinsync): 0 Off, 1 USB, 2 USB+MIDI Out, 3 MIDI Out */
#define PC_CC_ECHO 0x1ddu /* step 72 MIDI page "CC Echo" (key ccecho): 0 Off (default), 1 On: a changed mapped value is sent at once (mo_live) */
#define PC_CLK_SRC 0x294u /* m6 MIDI page "Clock Src" (key clksrc): 0 MIDI In first, 1 USB first */
/* MIDI Controls (MIDI_CONTROLS.md), on the MIDI page: Ctrl Ch (enum as PC Ch)
 * and eleven controls (0 Off, 1..128 CC 0..127, 129..256 Note 0..127). */
#include "auto_params.h"
/* auto4 (auto_m4.c), --defsym */
int auto_main(int busy);
int auto_is_on(void);
char *auto_text(char *d,unsigned what);
void auto_wipe(void);
void auto_clear(void);
void *auto_boot(void);
void auto_save(void *session,void *doc);
void auto_load(void *session);
#define MC_CH 0x295u
#define MC_FIRST 0x296u
#define MC_COUNT 38u   /* step 74: 11 + 25, step 79: Select 1-12, step 121: Auto; their ids: mc_id() */
#define MC_SEL 37u     /* Select 1-12: the value is track 1's button; step 83: tracks 2..12 have their own in MC_SEL_REST */
#define MC_SEL_ID 0x2a2u   /* past stock's ids: 0x176 looks free, but stock reads and sets 0x175 for it */
#define PC2 __attribute__((section(".cave2"),noinline))   /* pcm4's second area (pcm4.ld) */
#define DUCK_EXP_IN __attribute__((section(".cave2")))
#include "duck.h"     /* duck_exp2, for the Threshold in % */
#define MC_OLD 11u     /* the first 11 at MC_FIRST.., the rest at free ids 0x18d..0x19a, 0x1c1..0x1cb */
/* Step 73: the controls have their own page (cell PC_CELL_MCTRL), opened from
 * the MIDI page's "MIDI Controls" row, in groups under heading rows (ids that
 * are never stored), learnt with its Learn button. */
#define PC_MCTRL_ROW 0x1dcu
#define PC_CELL_MCTRL 0x1fu
#define MC_HEAD_TRANSPORT 0x1d7u
#define MC_HEAD_TRACK 0x1d8u
#define MC_HEAD_MOVE 0x1d9u
#define MC_HEAD_EDIT 0x1cdu    /* step 74 */
#define MC_HEAD_SCENES 0x1ceu
#define MC_HEAD_PAGES 0x1cfu
#define MC_IS_HEAD(id) (((id)>=MC_HEAD_TRANSPORT && (id)<=MC_HEAD_MOVE) || ((id)>=MC_HEAD_EDIT && (id)<=MC_HEAD_PAGES))
static unsigned mc_id(unsigned k) {return k==MC_SEL ? MC_SEL_ID : k==MC_SEL-1u ? AUTO_CTRL : k<MC_OLD ? MC_FIRST+k : k<MC_OLD+14u ? 0x18du+(k-MC_OLD) : 0x1c1u+(k-MC_OLD-14u);}
static int mc_index(unsigned id) {for(unsigned k=0;k<MC_COUNT;k++)if(mc_id(k)==id)return (int)k;return -1;}
#define PC_USB_CLK 0x2a1u /* MIDI page "USB Clock" (key usbclk): 0 Off (stock), 1 Port 1, 2 Port 2 (USB cable 0 / 1) */
/* Step 83: the buttons of tracks 2..12 for Select 1-12, learnt one after the
 * other: three to a setting, 9 bits each (as the rows' values), not shown. */
#define MC_SEL_REST 0x2a3u
#define MC_SEL_RESTS 4u
#define PC_CC_BTN 0x2a7u /* step 119 MIDI page "CC Buttons" (key ccbuttons): 0 Value (default, as stock), 1 Toggle: a mapped CC on a Mute, Solo or Arm flips it at each press (cb_main) */
#define PC_LAST_TAG 0x2a7u
#define PC_USER_ROW 0x1e9u /* S25 Tools row "User Settings" (key usermenu): a tap, or B with the row
                            selected, opens the User Settings page (Dim No Input, Track Knob 8) */
#define PC_CELL_USER 0x1cu /* S25: User Settings page cell, like PC_CELL_MIDI */
#define PC_HIDE_TEMPLATE 0x1eau /* S27 User Settings "Hide DEFAULT" (key hidedefault): 0 Off, 1 On */
/* S28: the template is a project named DEFAULT (the on-device keyboard has
 * no underscore); any case, and _DEFAULT (made on a computer) also counts. */
#define PC_TPL_WAIT 0x54504c57u /* tpl_wait while a New waits for the template */
#define PC_TRACK_KNOB8 0x1e8u /* S24 Tools "Track Knob 8" (key trkknob8): 0 Gate, 1 OUT3 (OUT2 Mode Mono only);
                                read by gate_m4.h. A stock definition id free in stock and in Cobalt. */
#define PC_CELL_SCENES 0x17u /* edit page (B page) cells of our own */
#define PC_CELL_DUCK1 0x1du /* FX1 / FX2 Duck pages: A on FX1 / FX2 (duck_params.h) */
#define PC_CELL_DUCK2 0x1eu
#define PC_IS_DUCK_CELL(c) ((c)==PC_CELL_DUCK1 || (c)==PC_CELL_DUCK2)
#define PC_CELL_MIDI 0x1bu
#define PC_PAGE_MAIN 8u
#define PC_PAGE_PROJ 0x18u
#define PC_PAGE_PROJSET 0x19u /* B on PROJ: edit page for cell 0x16 */
#define PC_MSG 0x1000u /* IRQ messages: 0x1000 | channel<<8 | value */
#define PC_SETTLE_MS 300u /* Bank Selects closer together than this: only the last one loads */
#define PC_RESTART_MS 300u /* after a load completes, before restarting playback */
#define PC_CLOCK_MS 500u /* MIDI realtime seen this recently = external clock */
/* pending: Program Change from the IRQ (PC_MSG). want: Bank Select waiting to
 * load (PC_MSG), since: UI ms clock of its arrival. page: 0x100|page to return
 * to after a bank load. kb/kb_hash/kp_mode: unused since s3; S9b reuses them
 * for the Bank Select diagnostic (kb: code|bank<<8, kb_hash: tenths of a
 * second, kp_mode: load start ms + 1, 0 while no load runs). */
struct pc_state {uint32_t magic,pending,kb,kb_hash,want,since,page,kp_mode;};
#define PC_STATE ((volatile struct pc_state *)0x38800fe0u)
#define PC_MAGIC 0x50434d31u
_Static_assert(0xfe0+sizeof(struct pc_state)<=0x1000,"PC state inside backup SRAM");
/* clock_ms: UI ms clock of the last MIDI realtime byte (IRQ). phase: bank load
 * sequence (PC_PHASE_*, plus PC_RESTART when Play follows); posted: phase
 * start; quiet: last time a load was still running. pos/moved: engine
 * position sample, last time it moved. bank / bank_lsb: Bank Select MSB (CC 0)
 * / LSB (CC 32) from the IRQ (0x100|value). The 32-byte line 0xfa0..0xfbf is M4-only (the M7 caches
 * backup SRAM; Cobalt's M7 saturation state owns the 0xf80 line). */
struct pc_transport {uint32_t clock_ms,phase,posted,quiet,pos,moved,bank,bank_lsb;};
#define PC_TRANSPORT ((volatile struct pc_transport *)0x38800fa0u)
_Static_assert(sizeof(struct pc_transport)==32,"PC transport fills exactly the 0xfa0 cache line");
_Static_assert(__builtin_offsetof(struct pc_transport,bank)==0x18 && __builtin_offsetof(struct pc_transport,bank_lsb)==0x1c,"CC stub writes 0x38800fb8 / 0x38800fbc");
#define PC_PHASE_POSTED 2u /* Load event posted, load not seen running yet */
#define PC_PHASE_LOADING 3u /* load seen running */
#define PC_RESTART 0x10u
#define PC_SESSION ((uint8_t *)0x300173d0u)
#define PC_SETTINGS (PC_SESSION+0x737c)
#define PC_LIST ((void *)0x300172fcu)
#define PC_LIST_NAME ((int (*)(void *,unsigned,char *))0x0810204fu)
#define PC_TAG_SET ((void (*)(void *,unsigned,int))0x08120265u)
#define PC_SAVE_FILE ((void (*)(void *,const char *,void *))0x0811e921u)
#define PC_POST ((void (*)(void *,void *))0x0813a415u)
#define PC_KB_SET ((void (*)(void *,const char *))0x081405adu)
#define PC_KB_GET ((int (*)(void *,char *))0x08140a5du)
#define PC_MENU_ADD ((void (*)(void *,const char *,unsigned,unsigned))0x0813dd91u)
#define PC_KP_SET ((void (*)(void *,const char *))0x0813ca95u)
#define PC_KP_GET ((int (*)(void *,char *))0x0813cb79u)
#define PC_UI_NOW (*(volatile uint32_t *)0x3001eb3cu) /* native UI millisecond clock */
#define PC_PAGE (PC_SESSION[0x739a]) /* current page (0x08122508 bookkeeping) */
/* 0x73d6 record requested, 0x73d7 recording (start 0x08123694; both cleared on stop and by LoadBank) */
#define PC_RECORDING (PC_SESSION[0x73d6]!=0 || PC_SESSION[0x73d7]!=0)
#define PC_ENGINE (*(volatile uint32_t *)0x3000a894u)
#define PC_APP (*(volatile uint32_t *)0x3000d9fcu)
struct pc_event {uint16_t id,pad0;uint32_t vtable;uint16_t sub,pad1;uint32_t a,b,c;};

static volatile struct pc_state *pc_state(void) {
    backup_enable();PWR_CR1|=1u<<8;
    volatile struct pc_state *s=PC_STATE;
    if(s->magic!=PC_MAGIC){
        s->pending=0;s->kb=0;s->kb_hash=0;s->want=0;s->since=0;s->page=0;s->kp_mode=0;
        volatile struct pc_transport *t=PC_TRANSPORT;
        t->clock_ms=0;t->phase=0;t->posted=0;t->quiet=0;t->pos=0;t->moved=0;t->bank=0;t->bank_lsb=0;
        s->magic=PC_MAGIC;
    }
    return s;
}
static uint32_t pc_hash(const char *s) {
    uint32_t h=2166136261u;
    for(;*s;s++){unsigned c=(uint8_t)*s;if(c>='A'&&c<='Z')c+=32u;h=(h^c)*16777619u;}
    return h?h:1u;
}
static int pc_slot_of(uint32_t h) {
    for(unsigned i=0;i<PC_SLOTS;i++)if((uint32_t)fw_get(PC_SETTINGS,PC_TAG0+i)==h)return (int)i;
    return -1;
}
static void pc_save(void) {PC_SAVE_FILE((void *)0x30016fd0u,(const char *)0x08146914u,PC_SETTINGS);}
static int pc_loading(void) {
    const char *name=*(const char *const *)0x3001734cu; /* LoadBank's pending-load name */
    return name && *name;
}
static int pc_ram(uint32_t a,uint32_t n) {
    return (a>=0x24000000u && n<=0x80000u && a<=0x24080000u-n) ||
           (a>=0x30000000u && n<=0x48000u && a<=0x30048000u-n) ||
           (a>=0xc0000000u && n<=0x4000000u && a<=0xc4000000u-n);
}
static int pc_forget(uint32_t h) {
    int changed=0;
    for(unsigned i=0;i<PC_SLOTS;i++)
        if((uint32_t)fw_get(PC_SETTINGS,PC_TAG0+i)==h){PC_TAG_SET(PC_SETTINGS,PC_TAG0+i,0);changed=1;}
    return changed;
}

/* Name table entries so settings.tml keeps the slots (unnamed tags are dropped). */
static const char *const pc_keys[PC_SLOTS]={
    "pcmap0", "pcmap1", "pcmap2", "pcmap3", "pcmap4", "pcmap5", "pcmap6", "pcmap7",
    "pcmap8", "pcmap9", "pcmap10", "pcmap11", "pcmap12", "pcmap13", "pcmap14", "pcmap15",
    "pcmap16", "pcmap17", "pcmap18", "pcmap19", "pcmap20", "pcmap21", "pcmap22", "pcmap23",
    "pcmap24", "pcmap25", "pcmap26", "pcmap27", "pcmap28", "pcmap29", "pcmap30", "pcmap31",
    "pcmap32", "pcmap33", "pcmap34", "pcmap35", "pcmap36", "pcmap37", "pcmap38", "pcmap39",
    "pcmap40", "pcmap41", "pcmap42", "pcmap43", "pcmap44", "pcmap45", "pcmap46", "pcmap47",
    "pcmap48", "pcmap49", "pcmap50", "pcmap51", "pcmap52", "pcmap53", "pcmap54", "pcmap55",
    "pcmap56", "pcmap57", "pcmap58", "pcmap59", "pcmap60", "pcmap61", "pcmap62", "pcmap63",
    "pcmap64", "pcmap65", "pcmap66", "pcmap67", "pcmap68", "pcmap69", "pcmap70", "pcmap71",
    "pcmap72", "pcmap73", "pcmap74", "pcmap75", "pcmap76", "pcmap77", "pcmap78", "pcmap79",
    "pcmap80", "pcmap81", "pcmap82", "pcmap83", "pcmap84", "pcmap85", "pcmap86", "pcmap87",
    "pcmap88", "pcmap89", "pcmap90", "pcmap91", "pcmap92", "pcmap93", "pcmap94", "pcmap95",
    "pcmap96", "pcmap97", "pcmap98", "pcmap99", "pcmap100", "pcmap101", "pcmap102", "pcmap103",
    "pcmap104", "pcmap105", "pcmap106", "pcmap107", "pcmap108", "pcmap109", "pcmap110", "pcmap111",
    "pcmap112", "pcmap113", "pcmap114", "pcmap115", "pcmap116", "pcmap117", "pcmap118", "pcmap119",
    "pcmap120", "pcmap121", "pcmap122", "pcmap123", "pcmap124", "pcmap125", "pcmap126", "pcmap127"
};
/* Chained after Cobalt's sat_defs on the same stock call (0x08135fec), so the
 * Cobalt M4 code keeps its hardware-tested layout. */
void pc_defs_hook(void *table,unsigned id,unsigned type,const char *label,int min,int max,const char *key) {
    sat_defs(table,id,type,label,min,max,key);
    for(unsigned i=0;i<PC_SLOTS;i++)STOCK_DEF(table,PC_TAG0+i,1,"PC slot:",-2147483647-1,2147483647,pc_keys[i]);
    typedef void (*enum_fn)(void *,unsigned,const char *,const char *const *,unsigned,const char *);
    enum_fn def_enum=(enum_fn)0x08134c39u;
    static const char *const bank_cc[]={"MSB CC0","LSB CC32"};
    static const char *const channels[18]={"All","None","1","2","3","4","5","6","7","8","9","10","11","12","13","14","15","16"};
    static const char *const midi_open[1]={""};
    static const char *const bank_num[PC_SLOTS+1]={
    "None", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15",
    "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31",
    "32", "33", "34", "35", "36", "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47",
    "48", "49", "50", "51", "52", "53", "54", "55", "56", "57", "58", "59", "60", "61", "62", "63",
    "64", "65", "66", "67", "68", "69", "70", "71", "72", "73", "74", "75", "76", "77", "78", "79",
    "80", "81", "82", "83", "84", "85", "86", "87", "88", "89", "90", "91", "92", "93", "94", "95",
    "96", "97", "98", "99", "100", "101", "102", "103", "104", "105", "106", "107", "108", "109", "110", "111",
    "112", "113", "114", "115", "116", "117", "118", "119", "120", "121", "122", "123", "124", "125", "126", "127",
    "128"
    };
    def_enum(table,PC_BANK_CC,"Bank CC:",bank_cc,2,"bankcc");
    STOCK_DEF(table,PC_SCENE_ROW,1,"Load Scene:",1,16,"scenesel");
    STOCK_DEF(table,PC_SAVE_ROW,1,"Save Scene:",1,16,"scenesave");
    def_enum(table,PC_BANKNUM_ROW,"Bank #:",bank_num,PC_SLOTS+1,"bankassign"); /* 0 shows "None" */
    def_enum(table,PC_CH,"PC Ch:",channels,18,"scenech");
    static const char *const dim_empty[2]={"On","Off"};
    def_enum(table,PC_BANK_CH,"Dim No Input:",dim_empty,2,"dimnoinput");
    def_enum(table,PC_MIDI_ROW,"MIDI Settings",midi_open,1,"midimenu"); /* one value: turning does nothing */
    static const char *const din_out[3]={"Default","USB Thru","All Thru"};
    static const char *const cc_sync[4]={"Off","USB","USB+MIDI Out","MIDI Out"};
    def_enum(table,PC_DIN_OUT,"MIDI Out:",din_out,3,"dinout");
    def_enum(table,PC_CC_SYNC,"Map CC Sync:",cc_sync,4,"ccsync");
    static const char *const cc_echo[2]={"Off","On"};
    def_enum(table,PC_CC_ECHO,"CC Echo:",cc_echo,2,"ccecho");
    static const char *const cc_btn[2]={"Value","Toggle"};
    def_enum(table,PC_CC_BTN,"CC Buttons:",cc_btn,2,"ccbuttons");
    static const char *const clk_src[2]={"MIDI In","USB"};
    def_enum(table,PC_CLK_SRC,"Clock Src:",clk_src,2,"clksrc");
    static const char *const usb_clk[3]={"Off","Port 1","Port 2"};
    def_enum(table,PC_USB_CLK,"USB Clock:",usb_clk,3,"usbclk");
    static const char *const mc_label[MC_COUNT]={"Play:","Stop:","Rec:","Track -:","Track +:","Loop:","Marker -:","Marker +:","Set Marker:","Rewind:","Forward:",
        "Punch:","Undo:","Redo:","Split:","Copy:","Paste:","Mute Sel:","Solo Sel:","Arm Sel:","To Start:","To IN:","To OUT:","Set IN:","Set OUT:",
        "Zoom -:","Zoom +:","Scene -:","Scene +:","Save Scene:","MAIN:","TRACK:","FX:","EDIT:","Clip View:","Metronome:","Auto:","Select 1-12:"};
    static const char *const mc_key[MC_COUNT]={"mcplay","mcstop","mcrec","mctrkdn","mctrkup","mcloop","mcmrkdn","mcmrkup","mcmark","mcrew","mcff",
        "mcpunch","mcundo","mcredo","mcsplit","mccopy","mcpaste","mcmute","mcsolo","mcarm","mcstart","mctoin","mctoout","mcsetin","mcsetout",
        "mczoomdn","mczoomup","mcscndn","mcscnup","mcscnsave","mcpgmain","mcpgtrack","mcpgfx","mcpgedit","mcclip","mcmetro","mcauto","mcselect"};
    def_enum(table,MC_CH,"Ctrl Ch:",channels,18,"mcch");
    for(unsigned i=0;i<MC_COUNT;i++)def_enum(table,mc_id(i),mc_label[i],mc_names,MC_VALUES,mc_key[i]);
    static const char *const sel_key[MC_SEL_RESTS]={"mcselb","mcselc","mcseld","mcsele"};
    for(unsigned i=0;i<MC_SEL_RESTS;i++)STOCK_DEF(table,MC_SEL_REST+i,1,"Select:",0,0x7ffffff,sel_key[i]);
    def_enum(table,PC_MCTRL_ROW,"MIDI Controls",midi_open,1,"mctrlmenu");   /* step 73: one value, opens the page */
    def_enum(table,MC_HEAD_TRANSPORT,"-- TRANSPORT --",midi_open,1,"mchead1");   /* headings: never stored */
    def_enum(table,MC_HEAD_TRACK,"-- TRACK --",midi_open,1,"mchead2");
    def_enum(table,MC_HEAD_MOVE,"-- MOVE --",midi_open,1,"mchead3");
    def_enum(table,MC_HEAD_EDIT,"-- EDIT --",midi_open,1,"mchead4");
    def_enum(table,MC_HEAD_SCENES,"-- SCENES --",midi_open,1,"mchead5");
    def_enum(table,MC_HEAD_PAGES,"-- PAGES --",midi_open,1,"mchead6");
    static const char *const knob8[2]={"Gate","OUT3"};
    def_enum(table,PC_TRACK_KNOB8,"Track Knob 8:",knob8,2,"trkknob8");
    def_enum(table,PC_USER_ROW,"User Settings",midi_open,1,"usermenu"); /* one value, like MIDI Settings */
    static const char *const off_on[2]={"Off","On"};
    def_enum(table,PC_HIDE_TEMPLATE,"Hide DEFAULT:",off_on,2,"hidedefault");
    def_enum(table,DISARM_ID,"Auto Disarm:",off_on,2,"autodisarm");
    static const char *const hear[2]={"Auto","Armed"};
    def_enum(table,HEAR_ID,"Hear Inputs:",hear,2,"hearinputs");   /* step 137 (HEAR_INPUTS.md) */
    gate_learn_def(table);   /* step 140 (gate_learn.h) */
    /* FX1 / FX2 return ducking (duck_params.h): FX1 in the delay set, FX2 in
     * the reverb set, so both save with the project and reach their FX. */
    static const char *const duck_src[DUCK_SRC_COUNT]={"Off",
        "Track 1","Track 2","Track 3","Track 4","Track 5","Track 6","Track 7","Track 8","Track 9","Track 10","Track 11","Track 12",
        "Clock 1/16","Clock 1/8","Clock 1/4","Clock 1/2","Clock 1 bar",
        "MIDI Ch 1","MIDI Ch 2","MIDI Ch 3","MIDI Ch 4","MIDI Ch 5","MIDI Ch 6","MIDI Ch 7","MIDI Ch 8",
        "MIDI Ch 9","MIDI Ch 10","MIDI Ch 11","MIDI Ch 12","MIDI Ch 13","MIDI Ch 14","MIDI Ch 15","MIDI Ch 16"};
    static const char *const duck_keys[2][DUCK_IDS]={
        {"fx1ducksrc","fx1duckthr","fx1duckdepth","fx1duckatk","fx1duckhold","fx1duckrel"},
        {"fx2ducksrc","fx2duckthr","fx2duckdepth","fx2duckatk","fx2duckhold","fx2duckrel"}};
    for(unsigned fx=0;fx<2u;fx++) {
        def_enum(table,DUCK_ID(fx,0),fx ? "FX2 Duck Src:" : "FX1 Duck Src:",duck_src,DUCK_SRC_COUNT,duck_keys[fx][0]);   /* step 68: the page says which FX */
        STOCK_DEF(table,DUCK_ID(fx,1),7,"Thresh:",DUCK_THR_MIN,DUCK_THR_MAX,duck_keys[fx][1]);
        STOCK_DEF(table,DUCK_ID(fx,2),8,"Depth:",0,1000,duck_keys[fx][2]);
        STOCK_DEF(table,DUCK_ID(fx,3),15,"Attack:",DUCK_ATTACK_MIN,DUCK_ATTACK_MAX,duck_keys[fx][3]);   /* step 131: stock's units (duck_params.h) */
        STOCK_DEF(table,DUCK_ID(fx,4),14,"Hold:",DUCK_HOLD_MIN,DUCK_HOLD_MAX,duck_keys[fx][4]);
        STOCK_DEF(table,DUCK_ID(fx,5),14,"Release:",DUCK_RELEASE_MIN,DUCK_RELEASE_MAX,duck_keys[fx][5]);
    }
    STOCK_DEF(table,DUCK_SIDE,4,"Side:",0,1,"fxduckside");
    loop_defs(table);
    sc_boot(); /* runs once per boot, before the main loop */
    backup_enable();PWR_CR1|=1u<<8;DISARM_SAVE[0]=DISARM_SAVE[1]=0;   /* no take-list save owed from before (step 93) */
}
/* settings.tml defaults: the reader only fills tags present here. */
void pc_settings_defaults(void *set,unsigned id,int value) {
    STOCK_ADD(set,id,value);
    for(unsigned i=0;i<PC_SLOTS;i++)STOCK_ADD(set,PC_TAG0+i,0);
    STOCK_ADD(set,PC_BANK_CC,0);   /* MIDI page */
    STOCK_ADD(set,PC_CH,0);        /* All */
    STOCK_ADD(set,PC_BANK_CH,0);   /* Tools: Dim No Input On */
    STOCK_ADD(set,PC_MIDI_ROW,0);  /* Tools row; a tap opens the MIDI page */
    STOCK_ADD(set,PC_DIN_OUT,0);   /* MIDI page: Default */
    STOCK_ADD(set,PC_CC_SYNC,1);   /* MIDI page: USB */
    STOCK_ADD(set,PC_CC_ECHO,0);   /* MIDI page: Off */
    STOCK_ADD(set,PC_CLK_SRC,0);   /* MIDI page: MIDI In first */
    STOCK_ADD(set,PC_TRACK_KNOB8,0); /* User Settings: TRACK's eighth knob is Gate */
    STOCK_ADD(set,PC_USER_ROW,0);    /* Tools row; a tap opens the User Settings page */
    STOCK_ADD(set,PC_HIDE_TEMPLATE,0); /* User Settings: DEFAULT shown in PROJ */
    STOCK_ADD(set,DISARM_ID,0);      /* User Settings: Auto Disarm Off */
    STOCK_ADD(set,HEAR_ID,0);        /* User Settings: Hear Inputs Auto, as stock */
    STOCK_ADD(set,PC_MCTRL_ROW,0);   /* MIDI page row; a tap opens the MIDI Controls page */
    STOCK_ADD(set,MC_CH,0);          /* MIDI Controls page: Ctrl Ch All */
    for(unsigned i=0;i<MC_COUNT;i++)STOCK_ADD(set,mc_id(i),0); /* controls Off */
    for(unsigned i=0;i<MC_SEL_RESTS;i++)STOCK_ADD(set,MC_SEL_REST+i,0);   /* step 83 */
    STOCK_ADD(set,PC_USB_CLK,0);     /* MIDI page: no clock on USB-A, as stock */
    STOCK_ADD(set,PC_CC_BTN,0);      /* MIDI page: Value, as stock */
}

/* MIDI poll (TIM4 IRQ) at 0x0810341a: r0=status, r4=message (data1 at +1).
 * Program Change stores 0x1000|channel<<8|program for a scene recall (the
 * channel is filtered in the main loop); stock forwarding is unchanged. */
__attribute__((naked)) void pc_midi_isr(void) {
    __asm volatile(
    "cmp r0,#0xc0\n"
    "bne 1f\n"
    "ldrb r1,[r4,#1]\n"
    "and r1,r1,#0x7f\n"
    "ldrb r2,[r4]\n"
    "and r2,r2,#0x0f\n"
    "orr r1,r1,r2,lsl #8\n"
    "orr r1,r1,#0x1000\n"
    "movw r2,#0x0fe4\n"
    "movt r2,#0x3880\n"
    "str r1,[r2]\n"
    "b.w 0x08103386\n"
    "1: b.w 0x081033ba\n");
}

/* MIDI poll at 0x08103378 (cmp r0,#0xb0; beq 0x08103386): Bank Select MSB
 * (CC 0) and LSB (CC 32), any channel, store their values (the Tools "Bank CC"
 * setting picks one in the main loop); flags of the replayed cmp are kept for
 * the stock bhi at 0x0810337c. */
__attribute__((naked)) void pc_midi_cc(void) {
    __asm volatile(
    "cmp r0,#0xb0\n"
    "bne.w 0x0810337c\n"
    "ldrb r1,[r4,#1]\n"
    "movw r2,#0x0fb8\n"
    "cbz r1,2f\n"
    "cmp r1,#32\n"
    "bne 1f\n"
    "movw r2,#0x0fbc\n"
    "2: movt r2,#0x3880\n"
    "ldrb r1,[r4,#2]\n"
    "and r1,r1,#0x7f\n"
    "ldrb r3,[r4]\n"
    "and r3,r3,#0x0f\n"
    "orr r1,r1,r3,lsl #8\n"
    "orr r1,r1,#0x1000\n"
    "str r1,[r2]\n"
    "1: b.w 0x08103386\n");
}

/* MIDI poll realtime path (clock, Start/Continue/Stop) at 0x081033e0: replay
 * movs r3,#0; str.w r3,[sp,#0x11], stamp the UI ms clock, resume at 0x081033e6. */
__attribute__((naked)) void pc_midi_realtime(void) {
    __asm volatile(
    "movs r3,#0\n"
    "str.w r3,[sp,#0x11]\n"
    "movw r1,#0xeb3c\n"
    "movt r1,#0x3001\n"
    "ldr r1,[r1]\n"
    "movw r2,#0x0fa0\n"
    "movt r2,#0x3880\n"
    "str r1,[r2]\n"
    "b.w 0x081033e6\n");
}

/* Front-panel event ring (0x30000180): same producer pattern as the knob scan. */
static void pc_post_load(unsigned index) {
    uint8_t *base=(uint8_t *)0x30000180u;
    unsigned k=*(volatile uint32_t *)(base+0x1488)&0x3fu;
    uint8_t *e=base+k*24u;
    *(volatile uint16_t *)(e+0xe84)=0x18;
    *(volatile uint16_t *)(e+0xe8c)=0;
    *(volatile uint32_t *)(e+0xe90)=index;
    *(volatile uint32_t *)(e+0xe94)=0;
    *(volatile uint32_t *)(e+0xe98)=0;
    ((void (*)(void *))0x08100b19u)(base+0x1488);
}
/* Engine transport position (as read by 0x08121fc4): moving = playing. */
static int pc_playing(volatile struct pc_transport *t,uint32_t now) {
    uint32_t e=PC_ENGINE;
    if(!pc_ram(e,0x7900u))return 0;
    uint32_t pos=*(volatile uint32_t *)(e+0x78b0u)^*(volatile uint32_t *)(e+0x78b8u);
    if(pos!=t->pos){t->pos=pos;t->moved=now;}
    return now-t->moved<100u;
}
/* PLAY key (event 0xf7 at 0x08123c1a): engine command 0x79 (0x7b is STOP, 0x7a
 * REC held 1 / let go 0). Was 0x7a until step 78: nothing started. */
static void pc_play(void) {
    uint32_t e=PC_ENGINE;
    if(pc_ram(e,0x2000u))((void (*)(void *,unsigned,unsigned,unsigned,unsigned))0x081087e9u)((void *)e,0x79,0x18,0,0);
}
static void pc_sequence(volatile struct pc_transport *t,uint32_t now) {
    uint32_t phase=t->phase&0xfu;
    if(pc_loading()){t->phase=(t->phase&PC_RESTART)|PC_PHASE_LOADING;t->quiet=now;}
    else if(phase==PC_PHASE_LOADING && now-t->quiet>=PC_RESTART_MS){
        if(t->phase&PC_RESTART)pc_play();
        t->phase=0;
        return;
    }
    if(now-t->posted>15000u)t->phase=0;
}
/* S9c: stock project loads, seen where they happen. The main loop drains
 * PresetMgr results (GetResult 0x0811e3e4 clears the pending-load name on the
 * load-done result 3, and 0x0812670a applies the project) before the
 * 0x081269d8 hook runs pc_main. A load that finished between two passes had
 * cleared the name before pc_main could see it: the Bank Select sequence then
 * stayed in PC_PHASE_POSTED until its 15 s timeout, ignoring Bank Selects.
 * pc_load_request replaces the bl to the load request 0x0811e86c (sets the
 * name, posts PresetMgr command 0x22; every load: Bank Select, PROJ Load,
 * boot) and pc_load_result the bl to 0x0811e910 on result 3. */
static void pc_diag(unsigned code,unsigned bank,uint32_t ms);
#define D_DONE_CODE 9u
void pc_load_request(void *pm,const char *name);
static int pc_same(const char *a,const char *b) {while(*a && *a==*b){a++;b++;}return *a==*b;}
/* S28: DEFAULT, default, _DEFAULT ... */
static int pc_is_template(const char *n) {
    static const char t[]="DEFAULT";
    if(*n=='_')n++;
    unsigned i=0;
    for(;t[i];i++){char c=n[i];if(c>='a' && c<='z')c=(char)(c-32);if(c!=t[i])return 0;}
    return n[i]==0;
}
/* S27: load a project by name, as LoadBank (0x08125b10) does after it reads
 * the name from the PROJ list: stop the engine, clear, then the load
 * request. Returns 0 while another load is pending. */
static int pc_load_named(const char *name) {
    if(!((int (*)(void *))0x08105261u)((void *)0x3001734cu))return 0;
    uint32_t ipc=*(volatile uint32_t *)0x3000a894u;
    ((void (*)(uint32_t,unsigned,unsigned,unsigned,unsigned))0x081087e9u)(ipc,0x7bu,0x18u,0u,0u);
    ((void (*)(void *))0x08122cf9u)(PC_SESSION);
    ((void (*)(void *))0x08122c2du)(PC_SESSION);
    PC_SESSION[0x73b3]=0;
    ((void (*)(uint32_t,unsigned,unsigned,unsigned))0x08108785u)(ipc,0x19u,0xedu,0u);
    pc_load_request((void *)0x30016fd0u,name);
    return 1;
}
static void pc_template_cancel(const char *name);
void pc_load_request(void *pm,const char *name) {
    pc_template_cancel(name);
    ((void (*)(void *,const char *))0x0811e86du)(pm,name);
    volatile struct pc_state *s=pc_state();
    if(pc_loading() && !s->kp_mode)s->kp_mode=PC_UI_NOW+1u;
}
static void pc_template_done(void);
void pc_load_result(void *pm,void *tracks) {
    ((void (*)(void *,void *))0x0811e911u)(pm,tracks);
    pc_template_done();
    volatile struct pc_state *s=pc_state();
    volatile struct pc_transport *t=PC_TRANSPORT;
    uint32_t now=PC_UI_NOW;
    uint32_t start=s->kp_mode && s->kp_mode-1u<=now ? s->kp_mode-1u : (t->phase&0xfu) ? t->posted : now;
    s->kp_mode=0;
    pc_diag(D_DONE_CODE,0,now-start);
    if(t->phase&0xfu){t->phase=(t->phase&PC_RESTART)|PC_PHASE_LOADING;t->quiet=now;}
}
static void sc_main(int busy);
/* What each Bank Select did and how long every project load took (any load:
 * Bank Select, PROJ Load, boot), kept in pc_state (kb, kb_hash) for the
 * checks. S9b showed it on the band; that diagnostic is gone since 1.3 dev. */
enum {D_LOADING=1,D_REC,D_RUNNING,D_WAITING,D_SAME,D_NONE,D_DROPPED,D_MISSING,D_DONE};
_Static_assert(D_DONE==D_DONE_CODE,"pc_load_result reports D_DONE");
static void sc_request(unsigned program);
static void pc_quicksave(uint32_t now);
static void pc_autosave(int busy);
static void pc_band_refresh(uint32_t now);
static void pc_list_scroll(uint32_t now);
static void mo_main(uint32_t now);
#define MO_TO_USB 1u /* dump targets */
#define MO_TO_DIN 2u
static void mo_request(uint32_t now,uint32_t delay,unsigned to);
static char *mo_message(char *d,unsigned n);
static int pc_channel_ok(unsigned tag,uint32_t msg) {
    unsigned v=(unsigned)fw_get(PC_SETTINGS,tag);
    return v==0u || (v>=2u && ((msg>>8)&0xfu)==v-2u);
}
/* Hash of the project with Bank # value+1, 0 if unassigned or already loaded. */
static uint32_t pc_bank_target(unsigned value) {
    uint32_t h=(uint32_t)fw_get(PC_SETTINGS,PC_TAG0+(value&0x7fu));
    if(!h)return 0;
    char cur[256];cur[0]=0;
    ((void (*)(void *,char *))0x08122459u)(PC_SESSION,cur); /* current project name */
    return cur[0] && pc_hash(cur)==h ? 0 : h;
}
/* Main loop 0x081269d8: knob scan, then
 * - Bank Select (channel per Tools > MIDI): after PC_SETTLE_MS without another
 *   one, post a Load (event 0x18 = LoadBank(index), what the browser's Load
 *   button posts) for the project with that Bank #. Ignored while recording,
 *   while a load runs, and for the project already loaded. If the internal
 *   transport was playing, Play follows once the load is done (external clock:
 *   wait for the master's Start).
 * - Program Change (its channel): recall a scene; deferred until a bank load
 *   is done.
 * - Hold A on MAIN: quick save; a scene save then saves the project.
 * - Keeps the message band on screen (pc_band_refresh). */
enum {T_RECALL=1,T_EMPTY,T_SAVED,T_NOSLOTS,T_BANK,T_BANK_CLEAR,T_BANK_USED,T_MOUT,T_CLOCK,T_LEARN,T_LEARNT,T_SEL,T_SELS,T_AUTO,T_DEFAULT,T_DEFSCENE};
static void pc_toast(unsigned kind,unsigned n);
static void mc_main(uint32_t now);
void pc_main(void *inputs) {
    ((void (*)(void *))0x08100731u)(inputs);
    loop_sync();
    clip_tick();                   /* B page: what is heard (POINTER_CLIPS.md) */
    int said=auto_main(pc_loading());
    if(said)pc_toast(T_AUTO,(unsigned)said);
    disarm_tick();                 /* a punch take done: record off, play on (DISARM.md) */
    volatile struct pc_state *s=pc_state();
    volatile struct pc_transport *t=PC_TRANSPORT;
    uint32_t primask;
    __asm volatile("mrs %0,primask\ncpsid i":"=r"(primask)::"memory");
    uint32_t p=s->pending,msb=t->bank,lsb=t->bank_lsb;s->pending=0;t->bank=0;t->bank_lsb=0;
    __asm volatile("msr primask,%0"::"r"(primask):"memory");
    uint32_t now=PC_UI_NOW;
    int playing=pc_playing(t,now);
    if(t->phase)pc_sequence(t,now);
    int busy=PC_RECORDING || pc_loading() || t->phase;
    /* Backup SRAM keeps kp_mode over a reset, when the UI clock restarts. */
    if(s->kp_mode && s->kp_mode-1u>now)s->kp_mode=now+1u;
    if(pc_loading()){if(!s->kp_mode)s->kp_mode=now+1u;}
    else if(s->kp_mode){pc_diag(D_DONE,0,now-(s->kp_mode-1u));s->kp_mode=0;}
    uint32_t bank=fw_get(PC_SETTINGS,PC_BANK_CC)==1 ? lsb : msb;
    if((bank&PC_MSG) && pc_channel_ok(PC_CH,bank)){
        unsigned n=(bank&0x7fu)+1u;
        if(busy || !pc_bank_target(bank)){
            s->want=0;
            if(PC_RECORDING)pc_diag(D_REC,n,0);
            else if(pc_loading())pc_diag(D_RUNNING,n,s->kp_mode?now-(s->kp_mode-1u):0);
            else if(t->phase)pc_diag(D_WAITING,n,now-t->posted);
            else pc_diag(fw_get(PC_SETTINGS,PC_TAG0+(bank&0x7fu))?D_SAME:D_NONE,n,0);
        }
        else {s->want=bank;s->since=now;}
    }
    if((p&PC_MSG) && pc_channel_ok(PC_CH,p))sc_request(p&0x7fu);
    if(s->want&PC_MSG){
        if(busy){pc_diag(D_DROPPED,(s->want&0x7fu)+1u,0);s->want=0;}
        else if(now-s->since>=PC_SETTLE_MS){
            uint32_t h=pc_bank_target(s->want);
            unsigned n=(s->want&0x7fu)+1u,found=0;
            s->want=0;
            char name[256];
            if(h)for(unsigned i=0;PC_LIST_NAME(PC_LIST,i,name);i++)
                if(pc_hash(name)==h){
                    found=1;pc_diag(D_LOADING,n,0);
                    int external=t->clock_ms && now-t->clock_ms<PC_CLOCK_MS;
                    s->page=0x100u|PC_PAGE;
                    t->posted=now;t->quiet=now;
                    t->phase=PC_PHASE_POSTED|(playing && !external ? PC_RESTART : 0u);
                    pc_post_load(i);
                    break;
                }
            if(h && !found)pc_diag(D_MISSING,n,0);
        }
    }
    sc_main(pc_loading() || t->phase || (s->want&PC_MSG));
    pc_quicksave(now);
    pc_autosave(PC_RECORDING || pc_loading() || t->phase || (s->want&PC_MSG));
    pc_band_refresh(now);
    pc_list_scroll(now);
    mo_main(now);
    mc_main(now);                  /* MIDI Controls */
}
/* Load event 0x18 then shows MIXER (0x08125e2a). After a PC load, show the
 * page that was current instead (keyboard 0x0a / keypad 0x1e overlays excepted). */
void pc_after_load(void *session,unsigned page,unsigned a,unsigned b) {
    volatile struct pc_state *s=pc_state();
    uint32_t back=s->page;s->page=0;
    if(back&0x100u){unsigned p=back&0xffu;if(p && p!=0x0au && p!=0x1eu)page=p;}
    ((void (*)(void *,unsigned,unsigned,unsigned))0x08122509u)(session,page,a,b);
}
/* Tools (settings) panel lists every settings tag (0x08121e82): keep the PC slots out. */
void pc_tools_append(void *list,unsigned id,int value) {
    if(id>=PC_TAG0 && id<=PC_LAST_TAG && id!=PC_MIDI_ROW)return; /* Bank # slots, MIDI and User Settings page settings */
    if(id==PC_TRACK_KNOB8 || id==PC_HIDE_TEMPLATE || id==DISARM_ID || id==HEAR_ID || id==PC_CC_ECHO || id==PC_MCTRL_ROW)return; /* User Settings and MIDI pages */
    if(id==0x117u)return; /* MIDIStopRcv: moved to the MIDI page */
    if(mc_index(id)>=0 || MC_IS_HEAD(id))return; /* step 118: the MIDI Controls at ids below PC_TAG0 (step 74) showed on Tools too */
    ((void (*)(void *,unsigned,int))0x08138547u)(list,id,value);
}

/* ------------------------------------------------- Scene page, MIDI page
 * Both are the stock edit page (the B page: view at app+0x1e978, event 0xab
 * with a cell) showing cells of our own: rows from pc_page_rows (builder call
 * 0x0813d20a), edits caught in pc_knob (event 0x6e -> knob path, 0x08125e04).
 * - Scene page: A on PROJ opens it as page 0x19 (the project-settings page)
 *   with cell 0x17 instead of 0x16 (pc_projset_post at 0x081227f8). Rows
 *   Load Scene / Save Scene / Bank #; encoders pick numbers, the Select button
 *   confirms the selected row, A leaves.
 * - MIDI page: a tap on the Tools "MIDI Settings" row, or B on Tools, opens
 *   it with cell 0x1b. Its edits are applied as settings (cell 0x18) and
 *   saved. */
struct sc_bank;
static struct sc_bank *sc_bank(void);
static int mc_sel_done(void);
static void mc_learn_set(unsigned id);   /* step 73: the control waiting for Learn's press (0 none) */
static unsigned sc_current(void);
static int sc_next_free(void);
static int sc_used(unsigned scene);
static void sc_save(unsigned scene);
static void sc_recall(unsigned scene);
static uint32_t *sc_field(unsigned which);
static char *sc_name(void);
static void sc_clear(void);
enum {F_SEL_SCENE,F_SEL_SAVE,F_SEL_BANK,F_BANK_HASH,F_PAGE,F_ABTN,F_HELD,F_DONE,F_TOAST,F_TOAST_UNTIL,
      F_AUTOSAVE,F_BAND,F_REDRAWN,F_SCROLL_KEY,F_SCROLL_AT,F_SCROLL_OFF,F_DUCK};
#define PC_TOAST(kind,n) (((kind)<<8)|(n))
static void pc_toast(unsigned kind,unsigned n) {
    uint32_t *t=sc_field(F_TOAST),*u=sc_field(F_TOAST_UNTIL);
    if(t && u){*t=PC_TOAST(kind,n);*u=PC_UI_NOW+1500u;}
}
static void pc_diag(unsigned code,unsigned bank,uint32_t ms) {
    volatile struct pc_state *s=pc_state();
    s->kb=code|bank<<8;s->kb_hash=(ms+50u)/100u;
}
#define PC_EDIT_VT 0x0814ca10u
static uint8_t *pc_app_view(uint32_t offset,uint32_t vtable) {
    uint32_t app=PC_APP;
    if(!pc_ram(app,0x150cb0u))return 0;
    uint8_t *v=(uint8_t *)(app+offset);
    return *(uint32_t *)v==vtable ? v : 0;
}
static void pc_post_ui(unsigned id,unsigned sub) {
    struct pc_event e={(uint16_t)id,0,0x08148664u,(uint16_t)sub,0,0,0,0};
    ((void (*)(void *,void *))0x0813c385u)(PC_SESSION,&e);
}
/* Page 0x19's case posts {0xab, cell 0x16}: show our cell while the scene page is open. */
void pc_projset_post(void *session,struct pc_event *e) {
    uint32_t *page=sc_field(F_PAGE);
    if(page && *page && e->id==0xabu)e->sub=PC_CELL_SCENES;
    ((void (*)(void *,void *))0x0813c385u)(session,e);
}
static void pc_open_scenes(void) {
    uint32_t *page=sc_field(F_PAGE);
    uint8_t *browser=pc_app_view(0x28d60u,0x0814cb14u);
    if(!page)return;
    unsigned cur=sc_current();
    int next=sc_next_free();
    *sc_field(F_SEL_SCENE)=cur ? cur : 1u;
    *sc_field(F_SEL_SAVE)=next>=0 ? (unsigned)next+1u : (cur ? cur : 1u);
    *sc_field(F_SEL_BANK)=0;*sc_field(F_BANK_HASH)=0;
    char name[256],*keep=sc_name();
    keep[0]=0;
    if(browser && PC_LIST_NAME(PC_LIST,*(uint32_t *)(browser+0x614),name)){
        uint32_t h=pc_hash(name);
        *sc_field(F_BANK_HASH)=h;
        *sc_field(F_SEL_BANK)=(uint32_t)(pc_slot_of(h)+1);
        unsigned i=0;
        for(;name[i] && i<31u;i++)keep[i]=name[i];
        keep[i]=0;
    }
    *page=1;
    ((void (*)(void *,unsigned,unsigned,unsigned))0x08122509u)(PC_SESSION,PC_PAGE_PROJSET,0,0);
}
static void pc_open_midi(void) {pc_post_ui(0xabu,PC_CELL_MIDI);}
static void pc_open_user(void) {pc_post_ui(0xabu,PC_CELL_USER);}
static void pc_open_mctrl(void) {pc_post_ui(0xabu,PC_CELL_MCTRL);}
static unsigned pc_menu_row(unsigned id) {return id==PC_MIDI_ROW || id==PC_USER_ROW;}
/* The edit page's bottom bar (view+0x34) holds one button (view+0x888, id at
 * +0x14) that stock leaves empty, full width. The scene page labels it
 * "Select" at the right, where the browser's Load button sits; a tap posts
 * event 2 with the id (caught in pc_edit_event). */
#define PC_SELECT_ID 0x2b0u  /* a button id, past the definition table (0x2a8 records) */
static void pc_select_button(const char *on) {   /* step 73: "Select" (scenes), "Learn" (MIDI Controls) or none */
    uint8_t *edit=pc_app_view(0x1e978u,PC_EDIT_VT);
    if(!edit)return;
    uint8_t *b=edit+0x888u;
    ((void (*)(void *,const char *))0x0813820du)(b,on ? on : "");
    *(uint32_t *)(b+0x14u)=on ? PC_SELECT_ID : 0u;
    int32_t r[4]={on ? 226 : 0,182,on ? 93 : 320,38};
    ((void (*)(void *,int32_t *))*(uint32_t *)(*(uint32_t *)b+0x20u))(b,r);
}
/* cm4: the external insert's rows and knob path (ext_insert_m4.h). */
_Static_assert(PC_CELL_USER==GL_CELL,"the page Gate Learn is on");
int ext_rows(void *session,uint16_t *cell,void *list);
void ext_knob(void *session,uint16_t *cell,unsigned id,int value,int extra);
/* Edit page builder (0x0813d20a). */
int pc_page_rows(void *session,uint16_t *cell,void *list) {
    typedef void (*append_fn)(void *,unsigned,int);
    append_fn append=(append_fn)0x08138547u;
    pc_select_button(*cell==PC_CELL_SCENES && sc_bank() ? "Select" : *cell==PC_CELL_MCTRL ? "Learn" : 0);
    if(*cell!=PC_CELL_MCTRL)mc_learn_set(0);
    if(*cell==PC_CELL_SCENES && sc_bank()){
        *(uint32_t *)list=0;
        append(list,PC_SCENE_ROW,(int)*sc_field(F_SEL_SCENE));
        append(list,PC_SAVE_ROW,(int)*sc_field(F_SEL_SAVE));
        append(list,PC_BANKNUM_ROW,(int)*sc_field(F_SEL_BANK));
        return 1;
    }
    if(*cell==PC_CELL_MIDI){
        static const uint16_t ids[]={PC_BANK_CC,PC_CH,0x117,PC_DIN_OUT,PC_CC_SYNC,PC_CC_ECHO,PC_CC_BTN,PC_CLK_SRC,PC_USB_CLK,PC_MCTRL_ROW};
        *(uint32_t *)list=0;
        for(unsigned i=0;i<sizeof ids/sizeof ids[0];i++)append(list,ids[i],fw_get(PC_SETTINGS,ids[i]));
        return 1;
    }
    if(*cell==PC_CELL_MCTRL){   /* step 73: Ctrl Ch, then the controls in groups */
        static const uint16_t ids[]={MC_CH,
            MC_HEAD_TRANSPORT,MC_FIRST+0,MC_FIRST+1,MC_FIRST+2,MC_FIRST+9,MC_FIRST+10,MC_FIRST+5,0x18du,0x1cbu,AUTO_CTRL,       /* + Punch, Metronome, Auto */
            MC_HEAD_TRACK,MC_FIRST+3,MC_FIRST+4,MC_SEL_ID,0x193u,0x194u,0x195u,                                    /* Track -/+, Select 1-12, Mute, Solo, Arm Sel */
            MC_HEAD_EDIT,0x18eu,0x18fu,0x190u,0x191u,0x192u,                                                       /* Undo Redo Split Copy Paste */
            MC_HEAD_MOVE,0x196u,MC_FIRST+6,MC_FIRST+7,MC_FIRST+8,0x197u,0x198u,0x199u,0x19au,0x1c1u,0x1c2u,         /* To Start, markers, To IN/OUT, Set IN/OUT, Zoom -/+ */
            MC_HEAD_SCENES,0x1c3u,0x1c4u,0x1c5u,
            MC_HEAD_PAGES,0x1c6u,0x1c7u,0x1c8u,0x1c9u,0x1cau};
        *(uint32_t *)list=0;
        for(unsigned i=0;i<sizeof ids/sizeof ids[0];i++)append(list,ids[i],MC_IS_HEAD(ids[i]) ? 0 : fw_get(PC_SETTINGS,ids[i]));
        return 1;
    }
    if(*cell==PC_CELL_USER){
        static const uint16_t ids[]={PC_BANK_CH,PC_TRACK_KNOB8,PC_HIDE_TEMPLATE,DISARM_ID,HEAR_ID}; /* Dim No Input, Track Knob 8, Hide DEFAULT, Auto Disarm, Hear Inputs */
        *(uint32_t *)list=0;
        for(unsigned i=0;i<sizeof ids/sizeof ids[0];i++)append(list,ids[i],fw_get(PC_SETTINGS,ids[i]));
        append(list,GL_ROW,gate_learn_value());
        return 1;
    }
    return ext_rows(session,cell,list);   /* stock rows; OUT2/OUT3 Insert on Main's page */
}
/* Bank # n (1-128) already belongs to a project other than h. */
static int pc_bank_taken(unsigned n,uint32_t h) {
    if(!n || n>PC_SLOTS)return 0;
    uint32_t owner=(uint32_t)fw_get(PC_SETTINGS,PC_TAG0+n-1u);
    return owner && owner!=h;
}
static unsigned pc_clamp(int v,unsigned lo,unsigned hi) {return v<(int)lo ? lo : v>(int)hi ? hi : (unsigned)v;}
/* Step 88: the stock knob path (0x08124b44) only sends ids 501 and 502 on,
 * as special cases, without storing them: FX1 Duck Release (0x1f5) and FX2
 * Duck Src (0x1f6) worked but read back their old value (Off) and were not
 * saved. Store them in their FX set and redraw, as stock does for the rest. */
static void pc_fx_knob(void *session,uint16_t *cell,unsigned id,int value,int extra) {
    ((void (*)(void *,uint16_t *,unsigned,int,int))0x08124b45u)(session,cell,id,value,extra);
    if((id!=0x1f5u && id!=0x1f6u) || *cell<0x14u || *cell>0x15u)return;
    ((void (*)(void *,unsigned,int))0x08120265u)(PC_SESSION+0xe48u+(*cell-0x14u)*0x10u,id,value);
    uint32_t ev[6]={0x66u,0x08148664u,*cell,0,0,0};
    ((void (*)(void *,void *))0x0813c385u)(session,ev);
}
static void duck_edit(void *session,unsigned cell,unsigned id,int value,int extra);   /* step 131: stock's duck view */
static int duck_shown(void);
static int fx_side(void *session,unsigned cell,unsigned id,int value,int extra);
static int fx_side_on(unsigned cell);
static void duck_open(unsigned cell,unsigned mode);
/* Event 0x6e -> knob path (0x08125e04): our cells never reach the engine. */
void pc_knob(void *session,uint16_t *cell,unsigned id,int value,int extra) {
    typedef void (*knob_fn)(void *,uint16_t *,unsigned,int,int);
    knob_fn knob=(knob_fn)0x08124b45u;
    if(*cell==PC_CELL_SCENES){
        if(!sc_bank())return;
        if(id==PC_SCENE_ROW)*sc_field(F_SEL_SCENE)=pc_clamp(value,1,16);
        else if(id==PC_SAVE_ROW)*sc_field(F_SEL_SAVE)=pc_clamp(value,1,16);
        else if(id==PC_BANKNUM_ROW){
            unsigned n=pc_clamp(value,0,PC_SLOTS);
            *sc_field(F_SEL_BANK)=n;
            if(pc_bank_taken(n,*sc_field(F_BANK_HASH)))pc_toast(T_BANK_USED,n); /* warn while turning */
            else if(*sc_field(F_TOAST)>>8==T_BANK_USED)*sc_field(F_TOAST_UNTIL)=PC_UI_NOW;
        }
        return;
    }
    if(PC_IS_DUCK_CELL(*cell)){
        duck_edit(session,*cell,id,value,extra);
        return;
    }
    if(fx_side(session,*cell,id,value,extra))return;
    if(*cell==PC_CELL_MCTRL && MC_IS_HEAD(id))return;   /* a heading has nothing to change */
    if(id==GL_ROW){gate_learn_press(0);return;}   /* step 140: only a tap */
    if(*cell==PC_CELL_MIDI || *cell==PC_CELL_USER || *cell==PC_CELL_MCTRL){
        uint16_t settings=0x18;
        knob(session,&settings,id,value,extra);
        pc_save();
        return;
    }
    ext_knob(session,cell,id,value,extra);   /* the stock knob path */
}
/* Tools view event method (vtable 0x0814ba3c, stock 0x08131210): the "MIDI:"
 * row has no value to change; swallow its edits (0x3c/0x3d, id at +0x10). */
int pc_tools_event(void *view,struct pc_event *e) {
    if((e->id==0x3cu || e->id==0x3du) && pc_menu_row(e->b))return 0;
    return ((int (*)(void *,void *))0x08131211u)(view,e);
}
/* List widget event method (vtable slot 0x0814cac4, stock 0x0813d89c, shared by
 * every row list): a tap posts 0x145 with the row index. After the stock
 * selection, a tap on the MIDI row (only the Tools list has one) opens the
 * MIDI page. Rows: list+0xe8+i*0x330, id at +0x32c; count at list+0x99e8. */
int pc_list_event(uint8_t *list,struct pc_event *e) {
    int r=((int (*)(void *,void *))0x0813d89du)(list,e);
    if(e->id==0x145u && e->a<*(uint32_t *)(list+0x99e8u)) {
        unsigned id=*(uint16_t *)(list+0xe8u+e->a*0x330u+0x32cu);
        if(id==PC_MIDI_ROW)pc_open_midi();
        else if(id==PC_USER_ROW)pc_open_user();
        else if(id==PC_MCTRL_ROW)pc_open_mctrl();
        else if(id==GL_ROW)gate_learn_press(1);
    }
    return r;
}
/* Select on the scene page: act on the selected row. */
static void pc_scene_action(void) {
    uint8_t *edit=pc_app_view(0x1e978u,PC_EDIT_VT);
    if(!edit)return;
    unsigned row=*(uint32_t *)(edit+0x9c8u+0x99ecu);
    if(row==0){
        unsigned n=*sc_field(F_SEL_SCENE);
        if(sc_used(n)){sc_recall(n);pc_toast(T_RECALL,n);} else pc_toast(T_EMPTY,n);
    } else if(row==1){
        unsigned n=*sc_field(F_SEL_SAVE);
        sc_save(n);pc_toast(T_SAVED,n);*sc_field(F_AUTOSAVE)=1;
    } else if(row==2){
        uint32_t h=*sc_field(F_BANK_HASH);
        unsigned n=*sc_field(F_SEL_BANK);
        if(!h)return;
        if(pc_bank_taken(n,h)){pc_toast(T_BANK_USED,n);return;}
        pc_forget(h);
        if(n){PC_TAG_SET(PC_SETTINGS,PC_TAG0+n-1u,(int)h);pc_toast(T_BANK,n);} else pc_toast(T_BANK_CLEAR,0);
        pc_save();
    }
}
/* Edit page event method (vtable slot 0x0814ca40, stock 0x0813cfb8): the
 * scene page's Select button. */
int pc_edit_event(void *view,struct pc_event *e) {
    if(e->id==2u && e->a==PC_SELECT_ID && *(uint16_t *)((uint8_t *)view+0xa3e0u)==PC_CELL_MCTRL){
        /* step 73: Learn: the selected control takes the next press */
        uint8_t *list=(uint8_t *)view+0x9c8u;
        uint32_t sel=*(uint32_t *)(list+0x99ecu);
        unsigned id=sel<*(uint32_t *)(list+0x99e8u) ? *(uint16_t *)(list+0xe8u+sel*0x330u+0x32cu) : 0u;
        if(mc_sel_done() && id==MC_SEL_ID)return 0;   /* step 83: Learn again ends the row of Select presses */
        if(mc_index(id)>=0){mc_learn_set(id);pc_toast(id==MC_SEL_ID ? T_SEL : T_LEARN,id==MC_SEL_ID ? 1u : 0u);}
        return 0;
    }
    if(e->id==2u && e->a==PC_SELECT_ID){
        uint32_t *page=sc_field(F_PAGE);
        if(page && *page && PC_PAGE==PC_PAGE_PROJSET)pc_scene_action();
        return 0;
    }
    return ((int (*)(void *,void *))0x0813cfb9u)(view,e);
}
/* A-button default path 0x08123902 (bl 0x08123818, r1=0) for every page:
 * PROJ opens the scene page; on the scene page A leaves it (back to PROJ).
 * G20: with a list open (popup state 18) over FX1's controls (14/15 under
 * it), A switches the FX1 list between Delay and Spectral (delay_m4.h,
 * through the FX1 page record in backup SRAM 0x38800ca0). */
static int duck_a(void);
struct fx1_a_hook {uint32_t magic;void *popup;uint32_t open,spectral,flipped;void (*a_flip)(void);};
/* The FX button (stock case 0x08123b54, step 61): stock goes FX1 (page 14)
 * -> FX2 (16) -> XY (19) -> FX1, other pages to the last FX page (+0x739f).
 * Step 62: the Duck pages after XY: FX1 -> FX2 -> XY -> FX1 Duck -> FX2 Duck
 * -> FX1. A Duck page is stock's view of a track's duck (step 131) over that
 * FX's page (shown first, it stays current). Then the stock tail: 0x08123818
 * with 0. */
void pc_button_fx(void *session) {
    uint8_t *st=(uint8_t *)session+0x739au;
    unsigned page=st[0],go;
    int duck=duck_shown()>=0 && page-14u<4u;
    unsigned cell=0;
    uint32_t *last=sc_field(F_DUCK);
    if(duck){go=page<16u ? 16u : 14u;cell=page<16u ? PC_CELL_DUCK2 : 0u;}
    else if(page==19u){go=14u;cell=PC_CELL_DUCK1;}
    else if(page==14u || page==16u)go=page==14u ? 16u : 19u;
    else if(last && PC_IS_DUCK_CELL(*last)){cell=*last;go=cell==PC_CELL_DUCK1 ? 14u : 16u;}   /* step 66: back to the Duck page it was on */
    else go=st[5];
    if(last)*last=cell;
    ((void (*)(void *,unsigned,unsigned,unsigned))0x08122509u)(session,go,0,0);
    if(cell)duck_open(cell,0);
    ((void (*)(void *,unsigned))0x08123819u)(session,0);
}
/* EDIT (page 29): A switches between its pages 1 and 2, B opens and leaves
 * the clip view (edit_page_m4.c
 * leaves edit_page_flip in LOOP_LINE->spare[0] when it builds the view);
 * showing the view again (UI event 0xce) draws it. Stock A does nothing
 * on page 29. */
#define PC_PAGE_EDIT 29u
PC2 static unsigned pc_edit_flip(unsigned b) {
    uint32_t fn=LOOP_LINE->spare[0];
    if(PC_PAGE!=PC_PAGE_EDIT || !(fn&1u) || fn-0x0809a800u>=0x1800u)return 0;
    if(((unsigned (*)(unsigned))fn)(b)) {        /* step 130: from the LFO page back to MAIN */
        ((void (*)(void *,unsigned,unsigned,unsigned))0x08122509u)(PC_SESSION,PC_PAGE_MAIN,0,0);
        return 1;
    }
    pc_post_ui(0xceu,0);
    return 1;
}
void pc_button_a(void *session,unsigned arg) {
    ((void (*)(void *,unsigned))0x08123819u)(session,arg);
    if(pc_edit_flip(0) || duck_a())return;
    const uint8_t *st=(const uint8_t *)session+0x739au;
    if(st[0]==18u && (unsigned)st[1]-14u<2u) {
        const struct fx1_a_hook *h=(const struct fx1_a_hook *)0x38800ca0u;
        uint32_t fn=(uint32_t)h->a_flip;
        if(h->magic==0x46585048u && h->open && fn-0x08000001u<0x200000u)h->a_flip();
        return;
    }
    uint32_t *page=sc_field(F_PAGE);
    if(!page)return;
    if(PC_PAGE==PC_PAGE_PROJ)pc_open_scenes();
    else if(PC_PAGE==PC_PAGE_PROJSET && *page){
        *page=0;
        ((void (*)(void *,unsigned,unsigned,unsigned))0x08122509u)(PC_SESSION,PC_PAGE_PROJ,0,0);
    }
}
/* B-button default path 0x081239e0 (bl 0x08123818, r1=0). The root view
 * (app+0x280) keeps the shown view at +0x34; Tools is app+0x119a88 (its row
 * list at +0x590), the edit page app+0x1e978 (cell at +0xa3e0).
 * - Tools with the "MIDI Settings" row selected: open the MIDI page.
 * - MIDI page: back to Tools (UI event 0xcb shows the Tools view). */
#define PC_PAGE_TAKES 26u          /* Edit Configuration: B there goes back to EDIT */
#define PC_SHOW ((void (*)(void *,unsigned,unsigned,unsigned))0x08122509u)
void pc_button_b(void *session,unsigned arg) {
    uint32_t app=PC_APP;
    unsigned go=0;
    if(pc_ram(app,0x150cb0u)){
        uint32_t shown=*(uint32_t *)(app+0x2b4u);
        uint8_t *list=(uint8_t *)(app+0x119a88u+0x590u);
        uint32_t sel=*(uint32_t *)(list+0x99ecu);
        unsigned row=shown==app+0x119a88u && sel<*(uint32_t *)(list+0x99e8u) ? *(uint16_t *)(list+0xe8u+sel*0x330u+0x32cu) : 0u;
        unsigned cell=*(uint16_t *)(app+0x1e978u+0xa3e0u);
        uint8_t *el=(uint8_t *)(app+0x1e978u+0x9c8u);
        uint32_t es=*(uint32_t *)(el+0x99ecu);
        unsigned erow=shown==app+0x1e978u && es<*(uint32_t *)(el+0x99e8u) ? *(uint16_t *)(el+0xe8u+es*0x330u+0x32cu) : 0u;
        if(row==PC_MIDI_ROW)go=1;
        else if(row==PC_USER_ROW)go=3;
        else if(shown==app+0x1e978u && cell==PC_CELL_MIDI && erow==PC_MCTRL_ROW)go=5;   /* step 73: B opens MIDI Controls */
        else if(shown==app+0x1e978u && cell==PC_CELL_MCTRL)go=1;                        /* and back to the MIDI page */
        else if(shown==app+0x1e978u && (cell==PC_CELL_MIDI || cell==PC_CELL_USER))go=2;
    }
    if(PC_PAGE==PC_PAGE_TAKES)go=4;
    ((void (*)(void *,unsigned))0x08123819u)(session,arg);
    if(go==1)pc_open_midi();
    else if(go==3)pc_open_user();
    else if(go==2)pc_post_ui(0xcbu,0);
    else if(go==4)PC_SHOW(session,PC_PAGE_EDIT,0,0);
    else if(go==5)pc_open_mctrl();
}
/* B on EDIT (0x08123a60): the clip view. Stock shows the take list (page 26;
 * the EDIT button does that too, from EDIT) and then goes
 * on to the default path, where pc_button_b would take it for a B on the
 * list. The default's work is done here and the path skips it. */
void pc_button_b_edit(void *session,unsigned page,unsigned a,unsigned b) {
    if(!pc_edit_flip(1))PC_SHOW(session,page,a,b);
    ((void (*)(void *,unsigned))0x08123819u)(session,0);
}
/* PROJ Save button (0x0813e4a8, bl SessionMgr::Save 0x081224d4): a Bank #
 * chosen on the scene page for the loaded project is assigned on save
 * (None: the project keeps its number; a number another project has: not
 * applied, "BANK n IN USE"). */
/* Step 128: the loaded project is the template for new ones. */
static int pc_on_template(void) {
    char cur[256];cur[0]=0;
    ((void (*)(void *,char *))0x08122459u)(PC_SESSION,cur);
    return pc_is_template(cur);
}
#define PC_ASK_MS 4000u
/* Step 139: Save on the template asks for the song's name, on stock's own
 * keyboard, as File > Rename does (0x0813e25c). view: the PROJ page; +0x1bd8 its
 * keyboard (the text at +0x31), +0x1bdc a rename waits for it, +0x1bdf the name
 * it had. A mark after that name tells pc_rename the two apart; stock's Rename
 * fills the field with zeros behind the name. */
#define PC_SONG_MARK 0xa5u
PC2 static int pc_name_song(uint8_t *view) {
    uint8_t *kb=*(uint8_t **)(view+0x1bd8u),*old=view+0x1bdfu;
    if(!kb)return 0;
    for(unsigned i=0;i<255u;i++)old[i]=0;
    ((void (*)(void *,char *))0x08122459u)(PC_SESSION,(char *)old);
    unsigned n=0;
    while(old[n] && n<200u)n++;
    old[n]=0;old[n+1u]=PC_SONG_MARK;
    ((void (*)(void *,const char *))0x081405adu)(kb,"");
    view[0x1cdeu]=0;
    struct pc_event e={0xd0u,0,0x08148664u,0,0,0,0,0};
    ((void (*)(void *,void *))0x0813a415u)(view,&e);
    view[0x1bdcu]=1;
    return 1;
}
/* The name is there: the folder with its recordings becomes the song, and the
 * save puts the template back (sd_m4.c). DEFAULT typed: the template itself. */
PC2 static int pc_song_named(void *session,char *old,char *name) {
    unsigned n=0;
    while(old[n])n++;
    if((uint8_t)old[n+1u]!=PC_SONG_MARK)return 0;
    old[n+1u]=0;
    int same=pc_is_template(*(const char **)(old-7)+0x31);
    if(same)for(unsigned i=0;i<=n;i++)name[i]=old[i];        /* the page selects it */
    else {
        ((struct sd_box *)((uint8_t *)sc_bank()+SD_BOX_AT))->keep=old;
        ((void (*)(void *,const char *,const char *))0x08122469u)(session,old,name);
    }
    ((void (*)(void *))0x081224d5u)(session);
    if(!same)((void (*)(void *))0x0811e491u)((void *)0x30016fd0u);   /* then the list of projects is read again: DEFAULT is back on the card */
    pc_toast(T_DEFAULT,(unsigned)same);
    return 1;
}
/* The button's call has the page in r4. */
__attribute__((section(".cave2"),naked,used)) void pc_project_save_button(void) {
    __asm volatile("mov r1,r4\n b.w pc_project_save");
}
void pc_project_save(void *session,uint8_t *view) {
    if(pc_on_template() && view && sc_bank() && pc_name_song(view))return;
    uint32_t *sel=sc_field(F_SEL_BANK),*hash=sc_field(F_BANK_HASH);
    if(sel && *sel && *sel<=PC_SLOTS && *hash){
        char cur[256];cur[0]=0;
        ((void (*)(void *,char *))0x08122459u)(PC_SESSION,cur);
        uint32_t owner=(uint32_t)fw_get(PC_SETTINGS,PC_TAG0+*sel-1u);
        if(cur[0] && pc_hash(cur)==*hash && owner && owner!=*hash)pc_toast(T_BANK_USED,*sel);
        else if(cur[0] && pc_hash(cur)==*hash && owner!=*hash){
            pc_forget(*hash);
            PC_TAG_SET(PC_SETTINGS,PC_TAG0+*sel-1u,(int)*hash);
            pc_save();
            pc_toast(T_BANK,*sel);
        }
    }
    ((void (*)(void *))0x081224d5u)(session);
}
/* Quick save: hold A for 2 s on MAIN (page 8). A's button entry is the one
 * whose press id is 0x0c in the debounced button table 0x30009d80 (13
 * buttons of 24 B, set up at 0x081047a0: 0-7 track keys 0xf9, 8 REC 0xf4,
 * 9 STOP 0xf6, 10 PLAY 0xf7, 11 B 0x07, 12 A 0x0c; level at +0x0e); idle
 * level = majority of the eight track keys. */
#define PC_BTN(k) (*(volatile uint8_t *)(0x30009d80u+24u*(k)+0x0eu))
#define PC_BTN_PRESS(k) (*(volatile uint16_t *)(0x30009d80u+24u*(k)+0x08u))
#define PC_HOLD_MS 2000u
#define PC_HOLD_SHOW_MS 250u
static int pc_a_held(void) {
    uint32_t *abtn=sc_field(F_ABTN);
    if(!*abtn){
        for(unsigned k=0;k<13u;k++)if(PC_BTN_PRESS(k)==0x0cu){*abtn=k+1u;break;}
        if(!*abtn)return 0;
    }
    unsigned ones=0;
    for(unsigned k=0;k<8u;k++)ones+=PC_BTN(k)!=0;
    unsigned idle=ones>=4u;
    return (PC_BTN(*abtn-1u)!=0)!=idle;
}
/* Step 130: A on MAIN let go at once: the LFO page, one of the EDIT view's. */
#define PC_TAP_MS 600u
PC2 static void pc_open_lfo(void) {
    uint32_t fn=LOOP_LINE->spare[0];
    if(!(fn&1u) || fn-0x0809a800u>=0x1800u)return;
    ((unsigned (*)(unsigned))fn)(3u);
    PC_SHOW(PC_SESSION,PC_PAGE_EDIT,0,0);
}
static void pc_quicksave(uint32_t now) {
    if(!sc_bank())return;
    uint32_t *held=sc_field(F_HELD),*done=sc_field(F_DONE),*page=sc_field(F_PAGE);
    if(*page && PC_PAGE!=PC_PAGE_PROJSET)*page=0; /* left the scene page */
    if(PC_PAGE!=PC_PAGE_MAIN){*held=0;*done=2;return;}   /* 2: an A that is down when MAIN comes was for the page before */
    if(!pc_a_held()) {
        int tap=*held && !*done && now-*held<PC_TAP_MS;
        *held=0;*done=0;
        if(tap)pc_open_lfo();
        return;
    }
    if(!*held)*held=now ? now : 1u;
    if(*done || now-*held<PC_HOLD_MS)return;
    *done=1;
    int k=sc_next_free();
    if(k<0){pc_toast(T_NOSLOTS,0);return;}
    sc_save((unsigned)k+1u);
    pc_toast(T_SAVED,(unsigned)k+1u);
    *sc_field(F_AUTOSAVE)=1;
}
/* A scene save is followed by a project save (scenes live in the project
 * XML): SessionMgr::Save (0x081224d4, what PROJ Save calls) queues the SD
 * write. Deferred while recording or loading. */
static void pc_autosave(int busy) {
    uint32_t *a=sc_field(F_AUTOSAVE);
    if(!a || !*a || busy)return;
    *a=0;
    if(pc_on_template()){PC_SESSION[0x73a1]=1;pc_toast(T_DEFSCENE,0);*sc_field(F_TOAST_UNTIL)=PC_UI_NOW+PC_ASK_MS;return;}   /* step 128: only its own Save writes it */
    ((void (*)(void *))0x081224d5u)(PC_SESSION);
}
/* The band is drawn at the screen flip, which only runs when the UI is dirty:
 * while it shows (and once after, to clear it), mark the root view's layer 1
 * dirty (app+0x280, +0x39) every 40 ms. */
static int pc_band_on(uint32_t now) {
    uint32_t held=*sc_field(F_HELD),toast=*sc_field(F_TOAST);
    return (held && !*sc_field(F_DONE) && now-held>=PC_HOLD_SHOW_MS) ||
           (toast && (int32_t)(now-*sc_field(F_TOAST_UNTIL))<0);
}
static void pc_band_refresh(uint32_t now) {
    if(!sc_bank())return;
    uint32_t on=(uint32_t)pc_band_on(now),*last=sc_field(F_BAND),*at=sc_field(F_REDRAWN);
    if(!on && !*last)return;
    if(on && *last && now-*at<40u)return;
    uint32_t app=PC_APP;
    if(pc_ram(app,0x150cb0u))*(volatile uint8_t *)(app+0x2b9u)=1;
    *last=on;*at=now;
}

/* On-screen feedback: a 12-pixel band at the top of the UI layer, drawn
 * before Cobalt's flip hook (cpu_present). Font from the doom spike. */
void cpu_present(void *display,int layer,int a2,int a3);
struct pc_glyph {char c;uint8_t r[9];}; /* 5x7, rows 7-8 for descenders */
static const struct pc_glyph pc_font[]={
 {'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},{'2',{14,17,1,2,4,8,31}},
 {'3',{30,1,1,14,1,1,30}},{'4',{2,6,10,18,31,2,2}},{'5',{31,16,16,30,1,1,30}},
 {'6',{14,16,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},{'8',{14,17,17,14,17,17,14}},
 {'9',{14,17,17,15,1,1,14}},{'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},
 {'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},
 {'H',{17,17,17,31,17,17,17}},{'I',{14,4,4,4,4,4,14}},{'K',{17,18,20,24,20,18,17}},
 {'L',{16,16,16,16,16,16,31}},{'M',{17,27,21,21,17,17,17}},{'N',{17,25,25,21,19,19,17}},
 {'O',{14,17,17,17,17,17,14}},{'P',{30,17,17,30,16,16,16}},{'R',{30,17,17,30,20,18,17}},
 {'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},{'U',{17,17,17,17,17,17,14}},
 {'V',{17,17,17,17,17,10,4}},{'Y',{17,17,10,4,4,4,4}},{':',{0,6,6,0,6,6,0}},
 {'F',{31,16,16,30,16,16,16}},{'G',{14,17,16,23,17,17,15}},{'J',{7,2,2,2,2,18,12}},
 {'Q',{14,17,17,17,21,18,13}},{'W',{17,17,17,21,21,21,10}},{'X',{17,17,10,4,10,17,17}},
 {'Z',{31,1,2,4,8,16,31}},{'-',{0,0,0,31,0,0,0}},{'_',{0,0,0,0,0,0,31}},
 {'.',{0,0,0,0,0,12,12}},{',',{0,0,0,0,12,4,8}},{'(',{2,4,8,8,8,4,2}},
 {')',{8,4,2,2,2,4,8}},{'!',{4,4,4,4,4,0,4}},{'&',{12,18,20,8,21,18,13}},
 {'\'',{4,4,8,0,0,0,0}},{'+',{0,4,4,31,4,4,0}},{'#',{10,10,31,10,31,10,10}},
 {'/',{1,1,2,4,8,16,16}},{'>',{8,4,2,1,2,4,8}},{'?',{14,17,1,2,4,0,4}},
 {'a',{0,0,14,1,15,17,15}},{'b',{16,16,22,25,17,17,30}},{'c',{0,0,14,16,16,17,14}},
 {'d',{1,1,13,19,17,17,15}},{'e',{0,0,14,17,31,16,14}},{'f',{6,9,8,28,8,8,8}},
 {'g',{0,0,15,17,17,17,15,1,14}},{'h',{16,16,22,25,17,17,17}},{'i',{4,0,12,4,4,4,14}},
 {'j',{2,0,6,2,2,2,2,18,12}},{'k',{16,16,18,20,24,20,18}},{'l',{12,4,4,4,4,4,14}},
 {'m',{0,0,26,21,21,17,17}},{'n',{0,0,22,25,17,17,17}},{'o',{0,0,14,17,17,17,14}},
 {'p',{0,0,30,17,17,17,30,16,16}},{'q',{0,0,15,17,17,17,15,1,1}},{'r',{0,0,22,25,16,16,16}},
 {'s',{0,0,14,16,14,1,30}},{'t',{8,8,28,8,8,9,6}},{'u',{0,0,17,17,17,19,13}},
 {'v',{0,0,17,17,17,10,4}},{'w',{0,0,17,17,21,21,10}},{'x',{0,0,17,10,4,10,17}},
 {'y',{0,0,17,17,17,17,15,1,14}},{'z',{0,0,31,2,4,8,31}}
};
struct pc_canvas {uint8_t *px;unsigned w,h,fmt,bpp;};
static void pc_pixel(struct pc_canvas *c,unsigned x,unsigned y,uint32_t rgb) {
    if(x>=c->w || y>=c->h)return;
    uint8_t *p=c->px+(y*c->w+x)*c->bpp;
    unsigned r=(rgb>>16)&255u,g=(rgb>>8)&255u,b=rgb&255u;
    switch(c->fmt){
    case 1: *(uint32_t *)p=0xff000000u|rgb; break;
    case 2: p[0]=(uint8_t)b;p[1]=(uint8_t)g;p[2]=(uint8_t)r; break;
    case 3: *(uint16_t *)p=(uint16_t)(0x8000u|((r>>3)<<10)|((g>>3)<<5)|(b>>3)); break;
    case 4: *(uint16_t *)p=(uint16_t)(((r>>3)<<11)|((g>>2)<<5)|(b>>3)); break;
    }
}
/* 5x7 glyphs (descenders below), scaled k times. */
static void pc_text_k(struct pc_canvas *c,unsigned x,unsigned y,const char *s,uint32_t rgb,unsigned k) {
    for(;*s;s++,x+=6u*k){
        for(unsigned j=0;j<sizeof pc_font/sizeof pc_font[0];j++)
            if(pc_font[j].c==*s){
                for(unsigned r=0;r<9u*k;r++)for(unsigned b=0;b<5u*k;b++)
                    if(pc_font[j].r[r/k]&(16u>>(b/k)))pc_pixel(c,x+b,y+r,rgb);
                break;
            }
    }
}
static void pc_text(struct pc_canvas *c,unsigned x,unsigned y,const char *s,uint32_t rgb) {pc_text_k(c,x,y,s,rgb,1);}
static char *pc_cat(char *d,const char *s) {while(*s)*d++=*s++;*d=0;return d;}
static char *pc_num(char *d,unsigned n) {
    char t[4];unsigned i=0;
    do{t[i++]=(char)('0'+n%10u);n/=10u;}while(n && i<3u);
    while(i)*d++=t[--i];
    *d=0;return d;
}
/* Tenths of a second as "12.3 S" (up to 99999.9). */
static int pc_message(char *out,unsigned *fill) {
    uint32_t now=PC_UI_NOW;
    uint32_t held=*sc_field(F_HELD),done=*sc_field(F_DONE);
    *fill=0;out[0]=0;
    if(held && !done && now-held>=PC_HOLD_SHOW_MS){
        int k=sc_next_free();
        if(k<0){pc_cat(out,"NO SCENE SLOTS");return 1;}
        pc_num(pc_cat(out,"HOLD A: SAVE SCENE "),(unsigned)k+1u);
        uint32_t e=now-held;
        *fill=e>=PC_HOLD_MS ? 320u : e*320u/PC_HOLD_MS;
        return 1;
    }
    uint32_t t=*sc_field(F_TOAST);
    if(!t || (int32_t)(now-*sc_field(F_TOAST_UNTIL))>=0)return 0;
    unsigned kind=t>>8,n=t&0xffu;
    char *d=out;
    switch(kind){
    case T_RECALL: d=pc_num(pc_cat(d,"SCENE "),n); break;
    case T_EMPTY: d=pc_cat(pc_num(pc_cat(d,"SCENE "),n)," IS EMPTY"); break;
    case T_SAVED: d=pc_cat(pc_num(pc_cat(d,"SCENE "),n)," SAVED"); break;
    case T_NOSLOTS: d=pc_cat(d,"NO SCENE SLOTS"); break;
    case T_BANK: d=pc_num(pc_cat(d,"BANK "),n); break;
    case T_BANK_CLEAR: d=pc_cat(d,"BANK CLEARED"); break;
    case T_BANK_USED: d=pc_cat(pc_num(pc_cat(d,"BANK "),n)," IN USE"); break;
    case T_MOUT: d=mo_message(d,n); break;
    case T_CLOCK: d=pc_cat(d,n ? "CLOCK SRC: USB-B > USB-A > MIDI IN" : "CLOCK SRC: MIDI IN > USB-B > USB-A"); break;
    case T_LEARN: d=pc_cat(d,"LEARN: PRESS A CONTROL"); break;
    case T_LEARNT: d=pc_cat(d,"LEARNT"); break;
    case T_SEL: d=pc_cat(pc_num(pc_cat(d,"PRESS TRACK "),n),n>1u ? " (LEARN: DONE)" : ""); break;
    case T_SELS: d=pc_cat(pc_num(pc_cat(d,"LEARNT: "),n),n>1u ? " TRACKS" : " TRACK"); break;
    case T_AUTO: d=auto_text(d,n); break;
    case T_DEFAULT: d=pc_cat(d,n ? "DEFAULT SAVED" : "SONG SAVED,\nDEFAULT KEPT"); break;
    case T_DEFSCENE: d=pc_cat(d,"SCENE KEPT. THEN\nSAVE ON PROJ"); break;
    default: return 0;
    }
    return 1;
}
/* Scene page shown: the edit page is the root's shown view and our flag is
 * set on page 0x19. */
static int pc_scene_page_shown(void) {
    uint32_t app=PC_APP,*page=sc_field(F_PAGE);
    return page && *page && PC_PAGE==PC_PAGE_PROJSET && pc_ram(app,0x150cb0u) &&
           *(uint32_t *)(app+0x2b4u)==app+0x1e978u;
}
/* The project name goes in the left part of the button strip at the top of
 * the edit page (screen y 24-62, Select at the right from x 226): 2x size
 * when it fits (17 characters), else 1x. */
#define PC_NAME_Y 24u
static void duck_label(struct pc_canvas *c);   /* step 131 */
void pc_present(void *display,int layer,int a2,int a3) {
    char msg[48];unsigned fill; /* longest: "CLOCK SRC: MIDI IN > USB-B > USB-A" */
    int band=layer==1 && sc_bank() && pc_message(msg,&fill);
    const char *name=sc_bank() && pc_scene_page_shown() ? sc_name() : 0;
    int duck=layer==1 && duck_shown()>=0;
    if(band || duck || (name && *name)){
        const uint8_t *d=((const uint8_t *(*)(void *,int))0x0810139bu)(display,layer);
        if(d){
            struct pc_canvas c={*(uint8_t *const *)d,*(const uint16_t *)(d+4),*(const uint16_t *)(d+6),d[8],*(const uint16_t *)(d+10)};
            if(c.w==320u && c.h==240u && pc_ram((uint32_t)c.px,c.w*c.h*c.bpp) &&
               ((c.fmt==1u && c.bpp==4u) || (c.fmt==2u && c.bpp==3u) || ((c.fmt==3u||c.fmt==4u) && c.bpp==2u))){
                if(duck)duck_label(&c);
                if(name && *name){
                    unsigned n=0;while(name[n])n++;
                    unsigned k=n<=17u ? 2u : 1u;
                    unsigned y=PC_NAME_Y+(38u-7u*k)/2u;
                    pc_text_k(&c,8,y,name,0xffffffu,k);
                }
                char *two=msg;
                while(band && *two && *two!='\n')two++;
                if(band && *two){            /* step 129: two lines, a box in the middle of the screen, 2x */
                    *two++=0;
                    for(unsigned y=88;y<152u;y++)for(unsigned x=50;x<270u;x++)
                        pc_pixel(&c,x,y,y<90u || y>149u || x<52u || x>267u ? 0xffffffu : 0x101010u);
                    pc_text_k(&c,64,101,msg,0xffffffu,2);pc_text_k(&c,64,125,two,0x09d7f5u,2);
                }
                else if(band){
                    for(unsigned y=0;y<12u;y++)for(unsigned x=0;x<320u;x++)pc_pixel(&c,x,y,y>=10u && x<fill ? 0x09d7f5u : 0x101010u);
                    pc_text(&c,3,2,msg,0xffffffu);
                }
            }
        }
    }
    cpu_present(display,layer,a2,a3);
}
/* PROJ list rows (0x0813dfba, project list name for each visible row): the
 * loaded project gets a "* " in front. */
int pc_list_row(void *list,unsigned index,char *out) {
    int r=((int (*)(void *,unsigned,char *))0x0810204fu)(list,index,out);
    if(!r || !out[0])return r;
    char cur[256];cur[0]=0;
    ((void (*)(void *,char *))0x08122459u)(PC_SESSION,cur);
    if(!cur[0] || pc_hash(cur)!=pc_hash(out))return r;
    unsigned n=0;while(out[n] && n<250u)n++;
    out[n+2]=0;
    for(;n;n--)out[n+1]=out[n-1];
    out[0]='*';out[1]=' ';
    return r;
}
/* PROJ list: a selected name longer than a row shows (about 23 characters)
 * scrolls in the middle row (browser+0x3ac+3*0x58, text set by 0x0813fe4a as
 * the stock fill does; browser+0x6e5 = its layer-1 dirty flag). It waits
 * PC_SCROLL_HOLD_MS at each end. Another selection, or leaving the list, puts
 * the start of the name back. The name is read only when a step is due. */
#define PC_SCROLL_VIS 23u
#define PC_SCROLL_HOLD_MS 1500u
#define PC_SCROLL_STEP_MS 250u
static void pc_list_scroll(uint32_t now) {
    uint32_t *key=sc_field(F_SCROLL_KEY),*at=sc_field(F_SCROLL_AT),*off=sc_field(F_SCROLL_OFF);
    uint8_t *browser=pc_app_view(0x28d60u,0x0814cb14u);
    if(!key || !browser)return;
    int shown=PC_PAGE==PC_PAGE_PROJ && *(uint32_t *)(PC_APP+0x2b4u)==(uint32_t)browser;
    uint32_t k=shown ? *(uint32_t *)(browser+0x614)+1u : 0u;
    unsigned o=*off;
    if(k==*key && (!k || now-*at<(o ? PC_SCROLL_STEP_MS : PC_SCROLL_HOLD_MS)))return;
    char name[256];
    unsigned n=0;
    if(pc_list_row(PC_LIST,*(uint32_t *)(browser+0x614),name))while(name[n])n++;
    if(k!=*key)o=0; /* another selection or view: back to the start */
    else if(n<=PC_SCROLL_VIS)o=0;
    else if(o<n-PC_SCROLL_VIS)o++;
    else if(now-*at>=PC_SCROLL_HOLD_MS)o=0;
    else return;
    if(o!=*off && o<=n){
        ((int (*)(void *,const char *))0x0813fe4bu)(browser+0x3acu+3u*0x58u,name+o);
        browser[0x6e5]=1;
    }
    *key=k;*at=now;*off=o;
}
/* Rename 0x0813e822 / delete 0x0813e5c0: keep assignments following the name. */
void pc_rename(void *session,char *old,char *name) {
    if(old && name && pc_song_named(session,old,name))return;     /* its Bank # stays with the template */
    ((void (*)(void *,const char *,const char *))0x08122469u)(session,old,name);
    if(!old||!name)return;
    int slot=pc_slot_of(pc_hash(old));
    if(slot<0)return;
    PC_TAG_SET(PC_SETTINGS,PC_TAG0+(unsigned)slot,(int)pc_hash(name));
    pc_save();
}
void pc_delete(void *session,const char *name) {
    if(name && pc_forget(pc_hash(name)))pc_save();
    ((void (*)(void *,const char *))0x08122f51u)(session,name);
}

/* ---------------------------------------------------------------- Scenes
 * Template: the (cell,id) pairs a scene holds, built from the live tables
 * (tracks 0-11, master 0x0c, aux buses 0x0d-0x12, FX 0x14-0x16; cell map from
 * the panel list builder 0x08121cf4). Values: one row per scene. The bank is
 * allocated once per boot from the stock heap; its pointer lives in the
 * M4-only backup-SRAM line 0xfc0 (after Cobalt's 14-byte GR tick). */
#define SC_SCENES 16u
#define SC_MAX 768u /* inserts (7/track) took it past 640 */
#define SC_BATCH 24u /* knob-path replays per main-loop pass (engine queue: 256) */
#define SC_CELL_MAX 64u
struct sc_item {uint8_t cell,pad;uint16_t id;};
struct sc_entry {uint16_t id,pad;int32_t value;}; /* native tag-table entry */
#define CB_MAX 48u /* 12 tracks x 3, the master and 6 aux mutes: 43, one CC each */
struct sc_bank {
    uint32_t magic,n,used,current,recall,cursor,want,spare;   /* spare: F_DUCK, the Duck page the FX button left (step 66) */
    struct sc_item item[SC_MAX];
    int32_t value[SC_SCENES][SC_MAX];
    struct sc_entry scratch[SC_CELL_MAX]; /* project writer/reader only */
    uint16_t index[SC_CELL_MAX];
    /* s3: scene page selections, quick save, on-screen messages */
    uint32_t sel_scene,sel_save,sel_bank,bank_hash,page;
    uint32_t abtn,held_since,hold_done,toast,toast_until;
    /* s3.3: project save after a scene save; band redraw state */
    uint32_t autosave,band,redrawn;
    /* s3.4: name of the project the scene page was opened for */
    char name[32];
    /* s3.6: PROJ list scrolling of the selected row */
    uint32_t scroll_key,scroll_at,scroll_off;
    /* m1/m2: USB MIDI feedback (mo_main) */
    uint32_t mo_attached,mo_loading,mo_pending,mo_at,mo_flip,mo_mark,mo_count;
    uint32_t mo_dumping,mo_cursor,mo_busy_since;
    /* m3: DIN Out mode (copy of the setting for the TIM4 IRQ), dump targets */
    uint32_t mo_din,mo_to;
    /* m5: clock owner (mo_next, TIM4 IRQ): input rank (0 none), its last tick */
    uint32_t mo_clk_src,mo_clk_at;
    /* m6: copy of the Clock Src setting (1 = USB inputs outrank MIDI in) */
    uint32_t mo_clk_usb;
    /* m7: Clock Src value last seen + 1 (0 before the first look), for the band */
    uint32_t mo_clk_seen;
    /* copy of the USB Clock setting for the TIM4 IRQ: 0 Off, else port */
    uint32_t mo_clk_out;
    /* S27: project template. tpl_seen: the last Projects scan found the
     * template (tpl_src: its name as listed); tpl_wait == PC_TPL_WAIT: a New
     * is waiting for it to load, tpl_name the new project's name. */
    uint32_t tpl_seen,tpl_wait,tpl_at;
    char tpl_name[64];
    char tpl_src[16];
    /* MIDI Controls: copies of the settings for the TIM4 IRQ (mc_code: row
     * values, mc_ch: Ctrl Ch), set there: presses and held controls (a bit
     * per control), the last press (0x80000000|channel<<16|value) to learn */
    uint32_t mc_code[MC_COUNT],mc_ch,mc_last,mc_sync,mc_rep,mc_step;   /* step 74: press and held below, 64 bits */
    /* step 71: live Map CC Sync. The value each map item last had (its CC
     * value 0..127; 0xff unknown) and when the map was last looked at. */
    uint8_t mo_last[128];
    uint32_t mo_live_at,mo_live_items,mo_live_count;   /* the map they belong to */
    uint32_t mc_learn;   /* step 73: the control waiting for a press (Learn), 0 none */
    uint64_t mc_press,mc_held;   /* step 74: a bit per control (36) */
    struct sd_box sd;                    /* step 78: card work for PcmThread (sd_m4.h), here at SD_BOX_AT */
    /* new fields after sd: nothing before it may grow without SD_BOX_AT */
    volatile uint32_t mc_pick;   /* step 79: the track (1..12) a Select press chose, set in the IRQ; 0 none */
    uint64_t light_known,light_on;   /* step 79: the lights last sent (mc_lights), if any */
    uint32_t mc_sel[12],mc_sel_n;    /* step 83: the Select buttons (0 none), and how many Learn has taken so far (not saved yet) */
    /* step 119, CC Buttons Toggle: the mapped Mute / Solo / Arm CCs and the value a press gives, for the TIM4 IRQ */
    struct cb_item {uint8_t chan,ctrl,send;} cb[CB_MAX];
    uint32_t cb_n,cb_at;
    void *autom;                     /* step 121: the automation (auto_m4.c), here at AUTO_PTR_AT */
    uint32_t duck_mem[2];            /* step 131: FX1's and FX2's duck: the trigger kinds not in use (DUCK_MEM) */
};
_Static_assert(__builtin_offsetof(struct sc_bank,autom)==AUTO_PTR_AT,"where auto_m4.c looks");
static void mc_learn_set(unsigned id) {struct sc_bank *b=sc_bank();if(b)b->mc_learn=id;}
#define DUCK_MEM (1u<<2|36u<<13)   /* Clock, 1/8, track 1, channel 1, C2: a track's defaults */
struct sc_ptr {uint32_t magic;struct sc_bank *bank;};
#define SC_PTR ((volatile struct sc_ptr *)0x38800fd0u)
_Static_assert(0xfd0+sizeof(struct sc_ptr)<=0xfe0,"scene pointer between Cobalt's GR tick (0xfc0..0xfcd) and the PC state (0xfe0)");
#define SC_MAGIC 0x53434e31u
_Static_assert(__builtin_offsetof(struct sc_bank,sd)==SD_BOX_AT && SC_MAGIC==SD_BANK_MAGIC,"where sd_m4.c looks");
/* Header of a native tag table: vtable[0] returns the type byte at +8. */
struct sc_table {uint32_t vtable;struct sc_entry *data;uint8_t type,pad;uint16_t count,cap,pad2;};
#define SC_NO_TYPE 0xffu /* no "type" attribute, so the table reader never re-initialises it */
#define SC_ITER ((int (*)(void *,unsigned,uint16_t *,int32_t *))0x08120a25u)
#define SC_KNOB ((void (*)(void *,uint16_t *,unsigned,int,int))0x08124b45u)
#define SC_ALLOC ((void *(*)(unsigned,unsigned))0x08103129u)
#define X_NEW ((void *(*)(void *,const char *))0x08107b17u)
#define X_INSERT ((void *(*)(void *,void *))0x08106c93u)
#define X_FIRST ((void *(*)(void *,const char *))0x08106ae9u)
#define X_NEXT ((void *(*)(void *,const char *))0x08106b2bu)
#define X_ATTR ((void *(*)(void *,const char *))0x081074ddu)
#define X_SETINT ((void (*)(void *,int))0x08106dc7u)
#define X_FIND ((void *(*)(void *,const char *))0x0810747du)
#define X_QUERY ((int (*)(void *,int *))0x08106d9fu)
#define X_TABLE_WRITE ((void (*)(void *,void *,void *))0x08120b85u)
#define X_TABLE_READ ((void (*)(void *,void *))0x08120c3du)
#define X_DOC_FREE ((void (*)(void *))0x081079c1u)

static uint8_t *sc_table(unsigned cell) {
    if(cell<12u)return PC_SESSION+0xc08u+cell*0x30u;
    if(cell>=0x0cu && cell<=0x12u)return PC_SESSION+0xe78u+(cell-0x0cu)*0x10u;
    if(cell>=0x14u && cell<=0x16u)return PC_SESSION+0xe48u+(cell-0x14u)*0x10u;
    return 0;
}
/* Mixer + FX + BPM: track level/pregain/pan/sends/mute/solo/comp/EQ/gate;
 * master compressor/EQ/level/mute/saturation; aux level/mute; every FX1/FX2
 * parameter (cells 0x14/0x15); BPM from the project settings (cell 0x16). */
static int sc_allowed(unsigned cell,unsigned id) {
    int eq=id>=0x119u && id<=0x12fu;
    /* F6: and the insert (type, Drive/Tone/Mix/Output, On, chord 0x1de). */
    if(cell<12u)return eq || id==0x4u || id==0x3u || id==0x63u || id==0xdau || id==0xdbu ||
        (id>=0x15du && id<=0x161u) || id==0x163u || id==0x1aeu || (id>=0x1bau && id<=0x1beu) || id==0x1d5u || id==0x1deu;
    if(cell==0x0cu)return eq || id==0x4u || id==0x160u || id==0xb5u || (id>=0x130u && id<=0x13bu) ||
        id==0x43u || (id>=0x1b6u && id<=0x1b8u);
    if(cell<=0x12u)return id==0x4u || id==0x160u;
    if(cell==0x16u)return id==0x85u; /* project settings: BPM only */
    return 1;
}
static int sc_mode(unsigned id) {return id==0x1a0u || id==0x155u;} /* FX type first */
static struct sc_bank *sc_bank(void) {
    backup_enable();PWR_CR1|=1u<<8;
    volatile struct sc_ptr *p=SC_PTR;
    struct sc_bank *b=p->magic==SC_MAGIC ? p->bank : 0;
    return b && pc_ram((uint32_t)b,sizeof *b) && b->magic==SC_MAGIC ? b : 0;
}
static void sc_boot(void) {
    backup_enable();PWR_CR1|=1u<<8;
    volatile struct sc_ptr *p=SC_PTR;
    p->magic=0;
    struct sc_bank *b=SC_ALLOC(sizeof(struct sc_bank),1);
    if(!pc_ram((uint32_t)b,sizeof *b))return;
    b->n=0;b->used=0;b->current=0;b->recall=0;b->cursor=0;b->want=0;b->spare=0;
    b->sd.state=SD_IDLE;b->sd.keep=0;b->mc_pick=0;b->light_known=0;b->light_on=0;b->mc_sel_n=0;b->cb_n=0;b->cb_at=0;b->autom=auto_boot();b->duck_mem[0]=b->duck_mem[1]=DUCK_MEM;
    for(unsigned i=0;i<12u;i++)b->mc_sel[i]=0;
    b->sel_scene=1;b->sel_save=1;b->sel_bank=0;b->bank_hash=0;b->page=0;
    b->abtn=0;b->held_since=0;b->hold_done=0;b->toast=0;b->toast_until=0;
    b->autosave=0;b->band=0;b->redrawn=0;b->name[0]=0;
    b->scroll_key=0;b->scroll_at=0;b->scroll_off=0;
    b->mo_attached=0;b->mo_loading=0;b->mo_pending=0;b->mo_at=0;b->mo_flip=0;b->mo_mark=0;b->mo_count=0;
    for(unsigned i=0;i<sizeof b->mo_last;i++)b->mo_last[i]=0xffu;
    b->mo_live_at=0;b->mo_live_items=0;b->mo_live_count=0;b->mc_learn=0;
    b->mo_dumping=0;b->mo_cursor=0;b->mo_busy_since=0;b->mo_din=0;b->mo_to=0;b->mo_clk_src=0;b->mo_clk_at=0;b->mo_clk_usb=0;b->mo_clk_seen=0;b->mo_clk_out=0;
    /* S28: the allocation is not zeroed: a stale tpl_wait made the boot load
     * create a project with a garbage name. */
    b->tpl_seen=0;b->tpl_wait=0;b->tpl_at=0;b->tpl_name[0]=0;b->tpl_src[0]=0;
    b->magic=SC_MAGIC;
    p->bank=b;p->magic=SC_MAGIC;
}
static int sc_get(unsigned cell,unsigned id) {return fw_get(sc_table(cell),id);}
static void sc_template(struct sc_bank *b) {
    /* 0x16 is the project settings table (B on PROJ): only its BPM is captured. */
    static const uint8_t cells[]={0,1,2,3,4,5,6,7,8,9,10,11,0x0c,0x0d,0x0e,0x0f,0x10,0x11,0x12,0x14,0x15,0x16};
    unsigned n=0;
    for(unsigned c=0;c<sizeof cells;c++){
        unsigned cell=cells[c];
        uint8_t *t=sc_table(cell);
        if(!*(void *const *)(t+4))continue;
        for(unsigned pass=0;pass<2u;pass++){
            uint16_t id;int32_t v;
            for(unsigned i=0;SC_ITER(t,i,&id,&v);i++){
                if(!sc_allowed(cell,id) || (cell>=0x14u && (pass==0)!=sc_mode(id)) || (cell<0x14u && pass))continue;
                if(n<SC_MAX){b->item[n].cell=(uint8_t)cell;b->item[n].pad=0;b->item[n].id=id;n++;}
            }
        }
    }
    b->n=n;
}
static void sc_clear(void) {
    auto_clear();
    struct sc_bank *b=sc_bank();
    if(!b)return;
    b->used=0;b->current=0;b->recall=0;b->cursor=0;b->want=0;b->n=0;
    b->sel_scene=1;b->sel_save=1;
}
static unsigned sc_current(void) {struct sc_bank *b=sc_bank();return b ? b->current : 0;}
static int sc_used(unsigned scene) {struct sc_bank *b=sc_bank();return b && scene>=1u && scene<=SC_SCENES && (b->used>>(scene-1u)&1u);}
static int sc_next_free(void) {
    struct sc_bank *b=sc_bank();
    if(!b)return -1;
    for(unsigned k=0;k<SC_SCENES;k++)if(!(b->used>>k&1u))return (int)k;
    return -1;
}
static char *sc_name(void) {struct sc_bank *b=sc_bank();return b ? b->name : 0;}
static uint32_t *sc_field(unsigned which) {
    struct sc_bank *b=sc_bank();
    if(!b)return 0;
    uint32_t *f[]={&b->sel_scene,&b->sel_save,&b->sel_bank,&b->bank_hash,&b->page,&b->abtn,&b->held_since,&b->hold_done,&b->toast,&b->toast_until,
                   &b->autosave,&b->band,&b->redrawn,&b->scroll_key,&b->scroll_at,&b->scroll_off,&b->spare};
    return f[which];
}
/* Save Scene n: snapshot the template values (a new template when no scene
 * exists yet). Scenes live in the project XML: callers request a project save
 * (F_AUTOSAVE) so they reach the SD card. */
static void sc_save(unsigned scene) {
    struct sc_bank *b=sc_bank();
    if(!b || scene<1u || scene>SC_SCENES)return;
    if(!b->used || !b->n)sc_template(b);
    unsigned k=scene-1u;
    for(unsigned j=0;j<b->n;j++)b->value[k][j]=sc_get(b->item[j].cell,b->item[j].id);
    b->used|=1u<<k;
    b->current=scene;
}
static void sc_recall(unsigned scene) {
    struct sc_bank *b=sc_bank();
    if(!b || scene<1u || scene>SC_SCENES || !(b->used>>(scene-1u)&1u))return;
    b->recall=scene;b->cursor=0;
}
/* Program Change: recall in the main loop, after any bank load in progress. */
static void sc_request(unsigned program) {
    struct sc_bank *b=sc_bank();
    if(b && program<SC_SCENES)b->want=0x100u|program;
}
static void sc_main(int busy) {
    struct sc_bank *b=sc_bank();
    if(!b || busy)return;
    if(b->want&0x100u){
        unsigned scene=(b->want&0x7fu)+1u;
        b->want=0;
        sc_recall(scene);
    }
    if(!b->recall)return;
    unsigned k=b->recall-1u,done=0;
    while(b->cursor<b->n && done<SC_BATCH){
        unsigned j=b->cursor++;
        uint16_t cell=b->item[j].cell;
        unsigned id=b->item[j].id;
        int v=b->value[k][j];
        if(sc_get(cell,id)!=v){pc_fx_knob(PC_SESSION,&cell,id,v,0);done++;}
    }
    if(b->cursor>=b->n){b->current=b->recall;b->recall=0;mo_request(PC_UI_NOW,50u,MO_TO_USB|MO_TO_DIN);}
}

static void *x_el(void *node) {return node ? (*(void *(**)(void *))*(void **)node)(node) : 0;}
static void x_setint(void *el,const char *name,int v) {void *a=X_ATTR(el,name);if(a)X_SETINT(a,v);}
static int x_getint(void *el,const char *name,int *v) {void *a=X_FIND(el,name);return a && X_QUERY(a,v)==0;}
static void sc_header(struct sc_table *h,unsigned cell,struct sc_entry *data,unsigned m) {
    h->vtable=*(const uint32_t *)sc_table(cell);h->data=data;h->type=SC_NO_TYPE;h->pad=0;
    h->count=(uint16_t)m;h->cap=(uint16_t)m;h->pad2=0;
}
/* Project writer 0x0812109e: InsertEndChild(session, <cvmap>) with r6 = the
 * document. Append <scenes current=..><scene n=..><cell row=..><params ../>. */
void *sc_write(void *session,void *child,void *doc) {
    void *r=X_INSERT(session,child);
    auto_save(session,doc);
    struct sc_bank *b=sc_bank();
    if(!b || !b->used || !b->n)return r;
    void *scenes=x_el(X_INSERT(session,X_NEW(doc,"scenes")));
    if(!scenes)return r;
    x_setint(scenes,"current",(int)b->current);
    for(unsigned k=0;k<SC_SCENES;k++){
        if(!(b->used>>k&1u))continue;
        void *scene=x_el(X_INSERT(scenes,X_NEW(doc,"scene")));
        if(!scene)continue;
        x_setint(scene,"n",(int)k+1);
        for(unsigned j=0;j<b->n;){
            unsigned cell=b->item[j].cell,m=0;
            while(j<b->n && b->item[j].cell==cell && m<SC_CELL_MAX){
                b->scratch[m].id=b->item[j].id;b->scratch[m].pad=0;b->scratch[m].value=b->value[k][j];
                m++;j++;
            }
            void *el=x_el(X_INSERT(scene,X_NEW(doc,"cell")));
            if(!el)continue;
            x_setint(el,"row",(int)cell);
            struct sc_table h;
            sc_header(&h,cell,b->scratch,m);
            X_TABLE_WRITE(doc,el,&h);
        }
    }
    return r;
}
__attribute__((naked)) void sc_write_hook(void) {
    __asm volatile("mov r2,r6\nb.w sc_write\n");
}
/* Project reader 0x08121416: every exit frees the document here. Rebuild the
 * template from the freshly loaded tables, then read <scenes> (values missing
 * from the file keep the project's own values). */
void sc_read(void *doc) {
    void *s0=X_FIRST(doc,"document");
    auto_load(s0 ? X_FIRST(s0,"session") : 0);
    struct sc_bank *b=sc_bank();
    if(b){
        b->recall=0;b->cursor=0;b->used=0;b->current=0;
        sc_template(b);
        void *e=X_FIRST(doc,"document");
        if(e)e=X_FIRST(e,"session");
        void *scenes=e ? X_FIRST(e,"scenes") : 0;
        for(void *scene=scenes ? X_FIRST(scenes,"scene") : 0;scene;scene=X_NEXT(scene,"scene")){
            int n=0;
            if(!x_getint(scene,"n",&n) || n<1 || n>(int)SC_SCENES)continue;
            unsigned k=(unsigned)n-1u;
            for(unsigned j=0;j<b->n;j++)b->value[k][j]=sc_get(b->item[j].cell,b->item[j].id);
            for(void *el=X_FIRST(scene,"cell");el;el=X_NEXT(el,"cell")){
                int row=-1;
                if(!x_getint(el,"row",&row) || !sc_table((unsigned)row))continue;
                unsigned m=0;
                for(unsigned j=0;j<b->n && m<SC_CELL_MAX;j++)
                    if(b->item[j].cell==(unsigned)row){
                        b->scratch[m].id=b->item[j].id;b->scratch[m].pad=0;b->scratch[m].value=b->value[k][j];
                        b->index[m++]=(uint16_t)j;
                    }
                if(!m)continue;
                struct sc_table h;
                sc_header(&h,(unsigned)row,b->scratch,m);
                X_TABLE_READ(el,&h);
                for(unsigned i=0;i<m;i++)b->value[k][b->index[i]]=b->scratch[i].value;
            }
            b->used|=1u<<k;
        }
        int cur=0;
        if(scenes && x_getint(scenes,"current",&cur) && cur>=1 && cur<=(int)SC_SCENES && (b->used>>(cur-1)&1u))
            b->current=(unsigned)cur;
    }
    X_DOC_FREE(doc);
}

/* m2: USB MIDI feedback (../EXPLORATION.md). After a project load completes,
 * when a controller is plugged in and after a scene recall, every CC item of
 * the project's MIDI map is sent to the USB controller with the current value
 * of its parameter, so the controller shows what the bluebox has.
 * Transport: the stock USB-host MIDI class opens an OUT pipe and its SOF
 * handler (0x0810596c) sends MidiPort's TX slots (+0x6180), filled from the
 * USB-out ring (+0x5070) by the flush at the end of the TIM4 MIDI pump; stock
 * never writes that ring. Main loop = only producer, TIM4 IRQ = consumer.
 * m9: the m2 Launchpad Pro MK3 profile (DAW Fader layout, values on cable 2)
 * is gone; every device gets the same dump on cable 0.
 * m3: the same dump on the DIN outputs (m8: MIDI page "Map CC Sync"), and the
 * "DIN Out" thru modes (mo_next). */
#define MO_PORT ((uint8_t *)0x30002c50u)
#define MO_RING (MO_PORT+0x5070u) /* 256 MidiMsg {status,d1,d2,cable,length} */
#define MO_RING_R (*(volatile uint32_t *)(MO_PORT+0x5570u))
#define MO_RING_W (*(volatile uint32_t *)(MO_PORT+0x5574u))
#define MO_SLOT_R (*(volatile uint32_t *)(MO_PORT+0x6d88u))
#define MO_SLOT_W (*(volatile uint32_t *)(MO_PORT+0x6d8cu))
/* USBH MIDI class (flash 0x0814d2c8, .data copy at 0x30000098): pData = the
 * handle 0x3000a854 from Init until DeInit. Handle +3 OUT endpoint, +0x18 tx
 * state (0 idle). phost 0x30009fe8: device descriptor at +0x326. */
#define MO_CLASS_DATA (*(volatile uint32_t *)0x300000b4u)
#define MO_HANDLE ((volatile uint8_t *)0x3000a854u)
/* Project MIDI map (SessionMgr+0x5ef8): {items, count}, 20-byte items. */
struct mo_item {uint16_t chan,msg,ctrl,param,cell,pad;int32_t range,offset;};
struct mo_map {struct mo_item *items;uint32_t count;};
#define MO_MAP ((volatile struct mo_map *)0x3001d2c8u)
#define MO_DEFS (*(uint8_t *volatile *)0x3001eb30u) /* parameter definitions, 28 bytes per id */
#define MO_LAST_ID 0x291u
#define MO_SETTLE_MS 500u
#define MO_TOAST_MS 3000u
#define MO_STUCK_MS 1000u
#define MO_BATCH 48u /* messages per TX slot (0x300 bytes = 192 packets max) */
#define MO_RAW 0x80u /* MidiMsg byte 3: raw USB packet, CIN 4 + bits 4-5 (unused since m9) */
enum {MO_STUCK=3,MO_DIN_STUCK=5}; /* toast codes (1, 2, 4 retired in m8) */
static int mo_attached(void) {return MO_CLASS_DATA==(uint32_t)MO_HANDLE;}
static unsigned mo_out_ep(void) {return mo_attached() ? MO_HANDLE[3]&0x0fu : 0u;}
/* Stock converter (0x08103b9a) builds USB-MIDI packets for Note On/Off and
 * F8/FA/FC only; at its type check (0x08103c3e) every channel message now gets
 * CIN = status >> 4, system realtime keeps the stock test, and MO_RAW messages
 * (ours: SysEx) give their own CIN. The cable number is MidiMsg byte 3 bits
 * 0-3 (unused by stock, zero in stock messages), from the message copy at r4. */
__attribute__((naked)) void mo_convert(void) {
    __asm volatile(
    "ldrb r2,[r4,#3]\n"
    "tst r2,#0x80\n"
    "beq 0f\n"
    "ubfx r3,r2,#4,#2\n"
    "adds r3,#4\n"
    "b 3f\n"
    "0: cmp r0,#0x80\n"
    "blo 1f\n"
    "cmp r0,#0xf0\n"
    "bhs 2f\n"
    "lsrs r3,r0,#4\n"
    "b 3f\n"
    "2: adds r0,#8\n"
    "uxtb r0,r0\n"
    "cmp r0,#4\n"
    "bhi 1f\n"
    "movs r3,#0x15\n"
    "lsrs r3,r3,r0\n"
    "tst r3,#1\n"
    "beq 1f\n"
    "movs r3,#15\n"
    "3: ldrb r2,[r4,#3]\n"
    "and r2,r2,#15\n"
    "orr r3,r3,r2,lsl #4\n"
    "b.w 0x08103bb8\n"
    "1: b.w 0x08103bee\n");
}
/* Nothing is written while a batch is still in the ring, a TX slot or the USB
 * transfer: the SOF handler can replace a slot that is still waiting, so one
 * batch at a time. */
static int mo_idle(void) {
    return MO_RING_R==MO_RING_W && MO_SLOT_R==MO_SLOT_W && MO_HANDLE[0x18]==0u;
}
struct mo_batch {uint8_t m[MO_BATCH][4];unsigned n;};
static void mo_add(struct mo_batch *q,unsigned a,unsigned b,unsigned c,unsigned cable) {
    if(q->n>=MO_BATCH)return;
    uint8_t *m=q->m[q->n++];
    m[0]=(uint8_t)a;m[1]=(uint8_t)b;m[2]=(uint8_t)c;m[3]=(uint8_t)cable;
}
/* One batch with IRQs masked, so the next TIM4 flush puts it in one TX slot. */
static void mo_push(const struct mo_batch *q) {
    uint32_t primask;
    __asm volatile("mrs %0,primask\ncpsid i":"=r"(primask)::"memory");
    uint32_t w=MO_RING_W,room=256u-(w-MO_RING_R);
    unsigned n=q->n<room ? q->n : room;
    for(unsigned i=0;i<n;i++){
        uint8_t *e=MO_RING+((w+i)&0xffu)*5u;
        e[0]=q->m[i][0];e[1]=q->m[i][1];e[2]=q->m[i][2];e[3]=q->m[i][3];e[4]=3;
    }
    __asm volatile("dmb":::"memory");
    MO_RING_W=w+n;
    __asm volatile("msr primask,%0"::"r"(primask):"memory");
}
/* The M7 maps CC -> value as round(min + (max-min)*cc/127) with the
 * parameter's definition range (0x0804f2d2; enums 0..count-1, 0x080555e8);
 * this is the inverse. Toggles (0..1) give 0 / 127. */
static int mo_cc(const struct mo_item *it,unsigned *cc) {
    if(it->msg!=0xb0u || it->chan>15u || it->ctrl>127u || it->param>MO_LAST_ID)return 0;
    uint8_t *t=sc_table(it->cell),*defs=MO_DEFS;
    if(!t || !pc_ram((uint32_t)defs,(MO_LAST_ID+1u)*28u))return 0;
    const uint8_t *d=defs+it->param*28u;
    if(!*(const uint16_t *)d)return 0;
    int lo=*(const int32_t *)(d+0x10),hi=d[2]==5u || d[2]==6u ? *(const int32_t *)(d+0x0c)-1 : *(const int32_t *)(d+0x14);
    if(hi<=lo)return 0;
    int v=it->param==DUCK_SIDE ? fx_side_on(it->cell) : fw_get(t,it->param);
    if(v<lo)v=lo;
    if(v>hi)v=hi;
    *cc=(unsigned)((float)(v-lo)*127.0f/(float)(hi-lo)+0.5f);
    return 1;
}
static void mo_request(uint32_t now,uint32_t delay,unsigned to) {
    struct sc_bank *b=sc_bank();
    if(b){b->mo_pending|=to;b->mo_at=now+delay;}
}
static void mo_toast(unsigned n) {
    uint32_t *u=sc_field(F_TOAST_UNTIL);
    pc_toast(T_MOUT,n);
    if(u)*u=PC_UI_NOW+MO_TOAST_MS;
}
/* m3: DIN out. MidiPort has two serial outputs (USART6 / USART2, 31250 baud),
 * each a queue of 4 slots x 0x804 bytes (256 MidiMsg + count at +0x500); the
 * writer appends to slot w (+0x2010), the TIM4 flush closes that slot and starts
 * sending slot r (+0x2014). Stock (M7 notes, clock out) sends to both. Neither
 * index has a full check, so we only write while at most 2 slots wait. */
#define MO_SERIAL(i) (MO_PORT+0x630u+(i)*0x2018u)
#define MO_SERIAL_ADD ((void (*)(void *,const void *))0x08104481u)
#define MO_DIN_BATCH 16u /* 48 bytes, about 15 ms on the wire */
static uint32_t mo_q_w(const uint8_t *q) {return *(volatile const uint32_t *)(q+0x2010u);}
static uint32_t mo_q_r(const uint8_t *q) {return *(volatile const uint32_t *)(q+0x2014u);}
static uint32_t mo_q_open(const uint8_t *q) {return *(volatile const uint32_t *)(q+(mo_q_w(q)&3u)*0x804u+0x500u);}
static int mo_q_room(const uint8_t *q,unsigned n) {return mo_q_w(q)-mo_q_r(q)<=2u && mo_q_open(q)+n<=200u;}
static int mo_din_idle(void) {
    for(unsigned i=0;i<2u;i++){const uint8_t *q=MO_SERIAL(i);if(mo_q_w(q)!=mo_q_r(q) || mo_q_open(q))return 0;}
    return 1;
}
static void mo_din_push(const struct mo_batch *d) {
    uint32_t primask;
    __asm volatile("mrs %0,primask\ncpsid i":"=r"(primask)::"memory");
    for(unsigned i=0;i<2u;i++){
        uint8_t *q=MO_SERIAL(i);
        if(!mo_q_room(q,d->n))continue;
        for(unsigned k=0;k<d->n;k++){
            uint8_t m[5]={d->m[k][0],d->m[k][1],d->m[k][2],0,3};
            MO_SERIAL_ADD(q,m);
        }
    }
    __asm volatile("msr primask,%0"::"r"(primask):"memory");
}
/* DIN Out thru. Replaces the stock input merger 0x08103c62 (called by the TIM4
 * MIDI poll at 0x081033c0 / 0x0810343a) with the same sources in the same
 * order: serial parsers +0x000 / +0x210 (src 0), parser +0x420 (src 1, not fed
 * by stock), USB host ring +0x4660 and M7 ring +0x4b68 (USB from the computer)
 * (src 1). Each message it returns is also queued on both serial outputs:
 * USB Thru for the two USB rings, All Thru for every source, except clock,
 * start/continue/stop and song position. Runs in the IRQ:
 * the scene pointer is read without touching RCC/PWR (sc_bank does). */
#define MO_PARSE ((int (*)(void *,uint8_t *))0x0810329fu)
#define MO_BUMP ((void (*)(volatile uint32_t *))0x08100b19u)
static int mo_take(uint8_t *ring,volatile uint32_t *idx,uint8_t *msg) {
    if(idx[0]==idx[1])return 0;
    const uint8_t *e=ring+(idx[0]&0xffu)*5u;
    for(unsigned i=0;i<5u;i++)msg[i]=e[i];
    MO_BUMP(idx);
    return 1;
}
static int mo_clock(unsigned status) {return status==0xf2u || status==0xf8u || (status>=0xfau && status<=0xfcu);}
static struct sc_bank *mo_irq_bank(void) {
    volatile struct sc_ptr *p=SC_PTR;
    struct sc_bank *b=p->magic==SC_MAGIC ? p->bank : 0;
    return b && pc_ram((uint32_t)b,sizeof *b) && b->magic==SC_MAGIC ? b : 0;
}
static void mo_thru(struct sc_bank *b,const uint8_t *msg,int usb) {
    unsigned mode=b->mo_din,len=msg[4];
    if(!(mode==2u || (mode==1u && usb)) || !len || len>3u)return;
    /* m4: clock and transport stay the bluebox's own, never thru'd. */
    if(mo_clock(msg[0]))return;
    for(unsigned i=0;i<2u;i++){uint8_t *q=MO_SERIAL(i);if(mo_q_room(q,1))MO_SERIAL_ADD(q,msg);}
}
/* m5: stock follows clock from every input at once, so two clocked inputs (the
 * OXI on MIDI in and a Launchpad on USB, both at 120) double the tempo. One
 * input owns clock and transport: MIDI in before the computer (USB device)
 * before the USB host port, or with Clock Src USB (m6) the computer, the USB
 * host port, then MIDI in. A higher one takes over at once, a lower one only
 * after the owner has been silent for MO_CLK_MS; the others' clock and
 * transport are dropped. */
#define MO_CLK_MS 300u
static unsigned mo_clk_rank(const struct sc_bank *b,unsigned from) {
    if(b->mo_clk_usb)return from==4u ? 1u : from==3u ? 2u : 3u;
    return from<=2u ? 1u : from==4u ? 2u : 3u;
}
static int mo_clock_ok(struct sc_bank *b,unsigned from) {
    uint32_t now=PC_UI_NOW;
    unsigned rank=mo_clk_rank(b,from);
    if(!b->mo_clk_src || now-b->mo_clk_at>MO_CLK_MS || rank<b->mo_clk_src)b->mo_clk_src=rank;
    if(b->mo_clk_src!=rank)return 0;
    b->mo_clk_at=now;
    return 1;
}
/* MIDI Controls, in the IRQ: a CC (on = value > 0) or a note (Note On with
 * velocity, off = Note Off or velocity 0) on Ctrl Ch sets the press / held
 * bits of the controls bound to it. Every press is kept for learning. The
 * message goes on to stock as before. */
static void mc_irq(struct sc_bank *b,const uint8_t *msg) {
    unsigned st=msg[0]&0xf0u,ch=msg[0]&0x0fu,v,on;
    if(msg[4]!=3u)return;
    if(st==0xb0u){v=1u+(msg[1]&0x7fu);on=msg[2]!=0;}
    else if(st==0x90u || st==0x80u){v=129u+(msg[1]&0x7fu);on=st==0x90u && msg[2]!=0;}
    else return;
    if(on)b->mc_last=0x80000000u|ch<<16|v;
    if(b->mc_ch==1u || (b->mc_ch>=2u && ch!=b->mc_ch-2u))return;
    unsigned own=0;
    for(unsigned k=0;k<MC_SEL;k++)
        if(b->mc_code[k]==v){
            own=1;
            if(on){b->mc_press|=(uint64_t)1<<k;b->mc_held|=(uint64_t)1<<k;}
            else b->mc_held&=~((uint64_t)1<<k);
        }
    for(unsigned t=0;on && !own && t<12u;t++)if(b->mc_sel[t]==v)b->mc_pick=t+1u;             /* a number with its own row does only that */
}
/* Step 119, CC Buttons Toggle, in the IRQ: a CC mapped to a Mute, Solo or Arm
 * (cb_main's list) is a button: a press (value > 0) goes on as the value that
 * flips it, its release goes nowhere. 1: drop the message. */
static int cb_irq(const struct sc_bank *b,uint8_t *msg) {
    if((msg[0]&0xf0u)!=0xb0u || msg[4]!=3u)return 0;
    for(unsigned i=0;i<b->cb_n;i++)
        if(b->cb[i].ctrl==msg[1] && b->cb[i].chan==(msg[0]&0x0fu)) {
            if(!msg[2])return 1;
            msg[2]=b->cb[i].send;
            return 0;
        }
    return 0;
}
int mo_next(uint8_t *port,uint8_t *msg,uint8_t *src) {
    struct sc_bank *b=mo_irq_bank();
    for(;;){
        unsigned from;
        *src=0;
        if(MO_PARSE(port,msg))from=0;
        else if(MO_PARSE(port+0x210u,msg))from=1;
        else{
            *src=1;
            if(MO_PARSE(port+0x420u,msg))from=2;
            else if(mo_take(port+0x4660u,(volatile uint32_t *)(port+0x4b60u),msg))from=3;
            else if(mo_take(port+0x4b68u,(volatile uint32_t *)(port+0x5068u),msg))from=4;
            else return 0;
        }
        if(!b)return 1;
        /* USB Clock on: the bluebox is the master of the USB-A device, so clock
         * coming back from it (the SQ-1 has its own) is never followed. */
        if(from==3u && b->mo_clk_out && msg[4] && mo_clock(msg[0]))continue;
        if(msg[4] && mo_clock(msg[0]) && !mo_clock_ok(b,from))continue;
        mo_thru(b,msg,from>=3u);
        mc_irq(b,msg);
        if(cb_irq(b,msg))continue;
        return 1;
    }
}
/* USB Clock. Stock sends its Start, Stop and 24 PPQ Clock (M7 events 0x57,
 * 0x58, 0x56; calls at 0x081035ce, 0x081035ea, 0x08103606 in the TIM4 pump) to
 * the serial outputs only. Same call, and the message also goes into the
 * USB-out ring, which the flush at the end of the same pump puts in a TX slot.
 * Only with an OUT endpoint attached, and while the device keeps up: the TX
 * slot ring (4) has no full check, so a clock for a stalled device is dropped. */
void mo_clock_out(uint8_t *port,const uint8_t *msg,unsigned to) {
    ((void (*)(void *,const void *,unsigned))0x08103d09u)(port,msg,to);
    struct sc_bank *b=mo_irq_bank();
    if(!b || !b->mo_clk_out || !mo_out_ep())return;
    if(MO_SLOT_W-MO_SLOT_R>2u || MO_RING_W-MO_RING_R>=256u)return;
    uint32_t w=MO_RING_W;
    uint8_t *e=MO_RING+(w&0xffu)*5u;
    e[0]=msg[0];e[1]=0;e[2]=0;e[3]=(uint8_t)(b->mo_clk_out-1u);e[4]=1;
    __asm volatile("dmb":::"memory");
    MO_RING_W=w+1u;
}
/* MIDI Controls, in the main loop. Settings copied for the IRQ every 250 ms.
 * On the MIDI page a press is learnt by the selected control row (with its
 * channel as Ctrl Ch) and nothing else happens. Otherwise: Play, Stop and
 * Rec as the keys (stock handler 0x08123c04, events 0xf7 / 0xf6 / 0xf4, and
 * 0xf5 REC let go: without it the M7 takes REC as held, and PLAY records),
 * Track -/+ the stock selection (0x08121c90), Loop and the markers as the
 * EDIT buttons, Rewind / Forward move the cursor a bar, repeating while held
 * (after 300 ms, every 80 ms; 4 bars a step after 1.5 s; 10 s at most). */
enum {MC_PLAY,MC_STOP,MC_REC,MC_TRK_DN,MC_TRK_UP,MC_LOOP,MC_MRK_DN,MC_MRK_UP,MC_MARK,MC_REW,MC_FF,
      MC_PUNCH,MC_UNDO,MC_REDO,MC_SPLIT,MC_COPY,MC_PASTE,MC_MUTE,MC_SOLO,MC_ARM,MC_START,MC_TO_IN,MC_TO_OUT,MC_SET_IN,MC_SET_OUT,
      MC_ZOOM_DN,MC_ZOOM_UP,MC_SCN_DN,MC_SCN_UP,MC_SCN_SAVE,MC_PG_MAIN,MC_PG_TRACK,MC_PG_FX,MC_PG_EDIT,MC_CLIP,MC_METRO,MC_AUTO};
_Static_assert(MC_AUTO+1==MC_SEL && MC_SEL+1==MC_COUNT,"one bit per control");
#define MC_BIT(k) ((uint64_t)1<<(k))
#define MC_SPOOL (MC_BIT(MC_REW)|MC_BIT(MC_FF))
void edit_action(unsigned which,int bars);   /* edit4, --defsym: 0 LOOP, 1 MARK, 2 <, 3 >, 4 cursor by bars; step 74: 5.. (edit_page_m4.c) */
/* Step 74: the selected track's Mute (0x160), Solo (0x161) or Arm (0x162), on/off, as its buttons */
PC2 static void mc_track_flip(unsigned id) {
    uint16_t t=*(volatile uint16_t *)(PC_SESSION+0x7398u);
    uint8_t *tb=t<12u ? sc_table(t) : 0;
    if(tb)SC_KNOB(PC_SESSION,&t,id,!fw_get(tb,id),0);
}
/* the next (dir 1) or previous used scene from the current one */
PC2 static void mc_scene(int dir) {
    int n=(int)sc_current();
    for(int k=0;k<16;k++) {
        n+=dir;
        if(n<1 || n>16)break;
        if(sc_used((unsigned)n)){sc_recall((unsigned)n);pc_toast(T_RECALL,(unsigned)n);return;}
    }
    pc_toast(T_EMPTY,(unsigned)(n<1 ? 1 : n>16 ? 16 : n));
}
/* a front key (0xf9, 0..7: 2 MAIN, 3 TRACK, 4 FX, 5 EDIT) as pressed, through the stock dispatcher */
PC2 static void mc_front(unsigned k) {
    struct pc_event e={0xf9u,0,0x08148664u,0,0,k,0,0};
    ((void (*)(void *,void *))0x08123863u)(PC_SESSION,&e);
}
PC2 static void mc_key(unsigned id) {
    struct pc_event e={(uint16_t)id,0,0x08148664u,0,0,0,0,0};
    ((void (*)(void *,void *))0x08123c05u)(PC_SESSION,&e);
}
#define MC_SPOOL_MS 10000u             /* longest spool: a lost release (a cable pulled out) ends here */
PC2 static void mc_release(struct sc_bank *b,uint64_t bits) {
    uint32_t primask;
    __asm volatile("mrs %0,primask\ncpsid i":"=r"(primask)::"memory");
    b->mc_held&=~bits;
    __asm volatile("msr primask,%0"::"r"(primask):"memory");
}
/* Step 83: Select 1-12 learns one button per track, whatever their numbers:
 * Learn, then the button for track 1, for track 2 .. ; Learn again (or the
 * twelfth, or leaving the page) ends it and saves. The first press forgets
 * the old ones; a button already taken is passed over. */
PC2 static uint32_t mc_sel_get(unsigned t) {
    return t ? (uint32_t)fw_get(PC_SETTINGS,MC_SEL_REST+(t-1u)/3u)>>((t-1u)%3u*9u)&0x1ffu : (uint32_t)fw_get(PC_SETTINGS,MC_SEL_ID);
}
PC2 static void mc_sel_put(unsigned t,uint32_t v) {
    if(!t){uint16_t cell=0x18;SC_KNOB(PC_SESSION,&cell,MC_SEL_ID,(int)v,0);return;}
    unsigned id=MC_SEL_REST+(t-1u)/3u,sh=(t-1u)%3u*9u;
    PC_TAG_SET(PC_SETTINGS,id,(int)(((uint32_t)fw_get(PC_SETTINGS,id)&~(0x1ffu<<sh))|v<<sh));
}
/* Ends a started row: 1 if there was one (also one without a press). */
PC2 static int mc_sel_done(void) {
    struct sc_bank *b=sc_bank();
    if(!b || (b->mc_learn!=MC_SEL_ID && !b->mc_sel_n))return 0;
    unsigned n=b->mc_sel_n;
    b->mc_learn=0;b->mc_sel_n=0;
    if(n){pc_save();b->mc_sync=PC_UI_NOW-250u;}
    pc_toast(n ? T_SELS : T_SEL,n);
    if(!n)pc_toast(0,0);
    return 1;
}
PC2 static void mc_sel_learn(struct sc_bank *b,uint32_t last) {
    unsigned n=b->mc_sel_n;
    uint32_t v=last&0x1ffu,ch=((last>>16)&0xfu)+2u;
    for(unsigned t=0;t<n;t++)if(mc_sel_get(t)==v)return;
    if(!n)for(unsigned i=0;i<MC_SEL_RESTS;i++)PC_TAG_SET(PC_SETTINGS,MC_SEL_REST+i,0);
    if(n && (uint32_t)fw_get(PC_SETTINGS,MC_CH)!=ch)ch=0;   /* buttons on several channels: All */
    uint16_t cell=0x18;
    mc_sel_put(n,v);
    SC_KNOB(PC_SESSION,&cell,MC_CH,(int)ch,0);
    b->mc_sel_n=n+1u;
    if(n==11u)mc_sel_done();
}
PC2 static void mc_main(uint32_t now) {
    struct sc_bank *b=sc_bank();
    if(!b)return;
    if(now-b->mc_sync>=250u) {
        b->mc_sync=now;
        uint64_t drop=0;uint32_t ch=(uint32_t)fw_get(PC_SETTINGS,MC_CH);
        for(unsigned k=0;k<MC_COUNT;k++) {
            uint32_t v=(uint32_t)fw_get(PC_SETTINGS,mc_id(k));
            if(v!=b->mc_code[k] || ch!=b->mc_ch){drop|=(uint64_t)1<<k;b->light_known=0;}   /* the lights are sent anew */
            b->mc_code[k]=v;
        }
        for(unsigned t=0;t<12u;t++) {
            uint32_t v=mc_sel_get(t);
            if(v!=b->mc_sel[t]){b->mc_sel[t]=v;b->light_known=0;}
        }
        b->mc_ch=ch;
        mc_release(b,drop);                      /* bound anew or Off: its release never comes */
    }
    uint32_t primask;
    __asm volatile("mrs %0,primask\ncpsid i":"=r"(primask)::"memory");
    uint64_t p=b->mc_press,held=b->mc_held;uint32_t last=b->mc_last,pick=b->mc_pick;b->mc_press=0;b->mc_last=0;b->mc_pick=0;
    __asm volatile("msr primask,%0"::"r"(primask):"memory");
    uint32_t app=PC_APP;
    if(pc_ram(app,0x150cb0u) && *(uint32_t *)(app+0x2b4u)==app+0x1e978u && *(uint16_t *)(app+0x1e978u+0xa3e0u)==PC_CELL_MCTRL) {
        /* step 73: only after Learn; the page's controls do nothing else meanwhile */
        unsigned id=b->mc_learn;
        if(id==MC_SEL_ID) {                      /* step 83: the band asks until it is done */
            if(last)mc_sel_learn(b,last);
            if(b->mc_learn==MC_SEL_ID)pc_toast(T_SEL,b->mc_sel_n+1u);
            return;
        }
        if(last && mc_index(id)>=0) {
            uint16_t cell=0x18;
            b->mc_learn=0;
            SC_KNOB(PC_SESSION,&cell,id,(int)(last&0x1ffu),0);
            SC_KNOB(PC_SESSION,&cell,MC_CH,(int)(((last>>16)&0xfu)+2u),0);
            pc_save();
            pc_toast(T_LEARNT,0);
            b->mc_sync=now-250u;
        }
        return;
    }
    if(b->mc_sel_n || b->mc_learn==MC_SEL_ID)mc_sel_done();   /* the page was left */
    if(pc_loading())return;
    if(p&MC_BIT(MC_PLAY))mc_key(0xf7u);
    if(p&MC_BIT(MC_STOP))mc_key(0xf6u);
    if(p&MC_BIT(MC_REC)){mc_key(0xf4u);mc_key(0xf5u);}
    if(pick || p&(MC_BIT(MC_TRK_DN)|MC_BIT(MC_TRK_UP))) {
        uint16_t t=*(volatile uint16_t *)(PC_SESSION+0x7398u),was=t;
        if(pick)t=(uint16_t)(pick-1u);
        if(p&MC_BIT(MC_TRK_DN) && t>0u)t--;
        if(p&MC_BIT(MC_TRK_UP) && t<11u)t++;
        if(t!=was)((void (*)(void *,const uint16_t *))0x08121c91u)(PC_SESSION,&t);
    }
    if(p&MC_BIT(MC_LOOP))edit_action(0,0);
    if(p&MC_BIT(MC_MARK))edit_action(1,0);
    if(p&MC_BIT(MC_MRK_DN))edit_action(2,0);
    if(p&MC_BIT(MC_MRK_UP))edit_action(3,0);
    /* step 74: PUNCH .. Zoom + are edit_action 5..17, in the order of the enum */
    for(unsigned k=MC_PUNCH;k<=MC_ZOOM_UP;k++)
        if(k!=MC_MUTE && k!=MC_SOLO && k!=MC_ARM && p&MC_BIT(k))edit_action(k<MC_MUTE ? 5u+(k-MC_PUNCH) : 11u+(k-MC_START),0);
    if(p&MC_BIT(MC_MUTE))mc_track_flip(0x160u);
    if(p&MC_BIT(MC_SOLO))mc_track_flip(0x161u);
    if(p&MC_BIT(MC_ARM))mc_track_flip(0x162u);
    if(p&MC_BIT(MC_SCN_DN))mc_scene(-1);
    if(p&MC_BIT(MC_SCN_UP))mc_scene(1);
    if(p&MC_BIT(MC_SCN_SAVE)) {                  /* as the quick save (hold A on MAIN): the next free scene */
        int k=sc_next_free();
        if(k<0)pc_toast(T_NOSLOTS,0);
        else{sc_save((unsigned)k+1u);pc_toast(T_SAVED,(unsigned)k+1u);*sc_field(F_AUTOSAVE)=1;}
    }
    if(p&MC_BIT(MC_PG_MAIN))mc_front(2);
    if(p&MC_BIT(MC_PG_TRACK))mc_front(3);
    if(p&MC_BIT(MC_PG_FX))mc_front(4);
    if(p&MC_BIT(MC_PG_EDIT))mc_front(5);
    if(p&MC_BIT(MC_CLIP) && !pc_edit_flip(2))PC_SHOW(PC_SESSION,PC_PAGE_EDIT,0,0);   /* the clip view on EDIT; elsewhere EDIT first */
    if(p&MC_BIT(MC_AUTO)){edit_action(18,0);pc_toast(T_AUTO,1);}
    if(p&MC_BIT(MC_METRO)) {                     /* the project's Metronome (0xce, cell 0x16): Off, Rec, Play */
        uint16_t c=0x16u;
        uint8_t *tb=sc_table(c);
        if(tb)SC_KNOB(PC_SESSION,&c,0xceu,(fw_get(tb,0xceu)+1)%3,0);
    }
    if(p&MC_SPOOL) {
        edit_action(4,p&MC_BIT(MC_REW) ? -1 : 1);
        b->mc_rep=b->mc_step=now;
    } else if(held&MC_SPOOL && now-b->mc_rep>=MC_SPOOL_MS)mc_release(b,MC_SPOOL);
    else if(held&MC_SPOOL && now-b->mc_rep>=300u && now-b->mc_step>=80u) {
        b->mc_step=now;
        int n=now-b->mc_rep>=1500u ? 4 : 1;
        edit_action(4,held&MC_BIT(MC_REW) ? -n : n);
    }
}
/* Next batch of the dump: map items from the cursor until a batch is full (USB: MO_BATCH messages,
 * DIN: MO_DIN_BATCH). */
static void mo_step(struct sc_bank *b,uint32_t now) {
    int usb=(b->mo_to&MO_TO_USB)!=0u,din=(b->mo_to&MO_TO_DIN)!=0u;
    int usb_busy=usb && !mo_idle(),din_busy=din && !mo_din_idle();
    if(usb_busy || din_busy){
        if(now-b->mo_busy_since>=MO_STUCK_MS){b->mo_dumping=0;mo_toast(usb_busy ? MO_STUCK : MO_DIN_STUCK);}
        return;
    }
    b->mo_busy_since=now;
    struct mo_batch q,d;q.n=0;d.n=0;
    volatile struct mo_map *map=MO_MAP;
    struct mo_item *items=map->items;
    unsigned count=map->count<=128u && pc_ram((uint32_t)items,128u*sizeof *items) ? map->count : 0u;
    while(b->mo_cursor<count && q.n<MO_BATCH && (!din || d.n<MO_DIN_BATCH)){
        unsigned cc;
        const struct mo_item *it=&items[b->mo_cursor++];
        if(!mo_cc(it,&cc))continue;
        b->mo_last[b->mo_cursor-1u]=(uint8_t)cc;   /* step 71: what the controller now shows */
        if(usb)mo_add(&q,0xb0u|it->chan,it->ctrl,cc,0);
        if(din)mo_add(&d,0xb0u|it->chan,it->ctrl,cc,0);
    }
    if(q.n)mo_push(&q);
    if(d.n)mo_din_push(&d);
    if(b->mo_cursor>=count)b->mo_dumping=0; /* m8: no band when it completes */
}
/* Step 71: between dumps, a map item whose value changed (on the box, from
 * the controller, by a scene or MIDI) is sent on its own, where Map CC Sync
 * sends: a nanoKONTROL2's Mute and Rec buttons light as the track is (with
 * its LED mode set to External). Unknown values (after boot) are only noted:
 * the dump on plug-in or project load sends everything. */
#define MO_LIVE_MS 20u
PC2 static void mo_live(struct sc_bank *b,uint32_t now,uint32_t att) {
    b->mo_live_at=now;
    unsigned sync=(unsigned)fw_get(PC_SETTINGS,PC_CC_SYNC);
    int usb=att && (sync==1u || sync==2u) && mo_out_ep(),din=sync==2u || sync==3u;
    if((usb && !mo_idle()) || (din && !mo_din_idle()))return;   /* the next look sends it */
    struct mo_batch q,d;q.n=0;d.n=0;
    volatile struct mo_map *map=MO_MAP;
    struct mo_item *items=map->items;
    unsigned count=map->count<=128u && pc_ram((uint32_t)items,128u*sizeof *items) ? map->count : 0u;
    if((uint32_t)items!=b->mo_live_items || count!=b->mo_live_count) {   /* another map (a load, a learn): values unknown */
        b->mo_live_items=(uint32_t)items;b->mo_live_count=count;
        for(unsigned i=0;i<sizeof b->mo_last;i++)b->mo_last[i]=0xffu;
    }
    for(unsigned i=0;i<count && q.n<MO_BATCH && d.n<MO_DIN_BATCH;i++) {
        unsigned cc;
        if(!mo_cc(&items[i],&cc) || cc==b->mo_last[i])continue;
        int known=b->mo_last[i]!=0xffu;
        b->mo_last[i]=(uint8_t)cc;
        if(!known)continue;
        if(usb)mo_add(&q,0xb0u|items[i].chan,items[i].ctrl,cc,0);
        if(din)mo_add(&d,0xb0u|items[i].chan,items[i].ctrl,cc,0);
    }
    if(q.n)mo_push(&q);
    if(d.n)mo_din_push(&d);
}
/* Step 79: the controls' lights, sent as mo_live sends, on Ctrl Ch (All:
 * channel 1): 127 while on, 0 while off. Select 1-12: the selected track's
 * button; Play, Rec (asked for or recording), Loop, Punch, Metronome and
 * Mute / Solo / Arm Sel as the box is. The other controls have no state:
 * step 84: lit while held (with LED Mode External the controller itself lights nothing).
 * Only what changed; everything after a dump (plug-in, project load) or a
 * new binding. Bits: the controls, then tracks 1..12 from LIGHT_SEL. */
#define LIGHT_SEL 40u
_Static_assert(MC_COUNT<=LIGHT_SEL,"lights: controls below the tracks");
PC2 static void mc_lights(struct sc_bank *b,uint32_t att) {
    const uint8_t *ses=PC_SESSION;
    uint32_t sel=*(const volatile uint16_t *)(ses+0x7398u);
    unsigned sync=(unsigned)fw_get(PC_SETTINGS,PC_CC_SYNC),ch=b->mc_ch>=2u ? b->mc_ch-2u : 0u;
    int usb=att && (sync==1u || sync==2u) && mo_out_ep(),din=sync==2u || sync==3u;
    if(b->mc_ch==1u || sel>11u || !(usb || din))return;
    if((usb && !mo_idle()) || (din && !mo_din_idle()))return;   /* the next look sends it */
    uint8_t *track=sc_table(sel),*project=sc_table(0x16u);
    void *trans=loop_transport_set();
    struct mo_batch q;q.n=0;
    for(unsigned i=0;i<MC_SEL+12u && q.n<MO_DIN_BATCH;i++) {
        uint32_t v,bit;int on=0;
        if(i<MC_SEL) {
            unsigned k=i;
            v=b->mc_code[k];bit=k;
            if(k==MC_PLAY)on=ses[0x7408]!=0;
            else if(k==MC_REC)on=PC_RECORDING;
            else if(k==MC_LOOP)on=trans && fw_get(trans,LOOP_ID_ON);
            else if(k==MC_PUNCH)on=ses[0x7401] || ses[0x7402];
            else if(k==MC_AUTO)on=auto_is_on();
            else if(k==MC_METRO)on=project && fw_get(project,0xceu);
            else if(k>=MC_MUTE && k<=MC_ARM)on=track && fw_get(track,0x160u+(k-MC_MUTE));
            else on=(b->mc_held>>k&1u)!=0;
        } else {
            unsigned t=i-MC_SEL;
            v=b->mc_sel[t];bit=LIGHT_SEL+t;on=t==sel;
            for(unsigned k=0;k<MC_SEL;k++)if(b->mc_code[k]==v)v=0;   /* that button is another control's */
        }
        uint64_t m=(uint64_t)1<<bit,now=on ? m : 0u;
        if(!v || v>=MC_VALUES || (b->light_known&m && (b->light_on&m)==now))continue;
        mo_add(&q,(v>128u ? 0x90u : 0xb0u)|ch,v>128u ? v-129u : v-1u,on ? 127u : 0u,0);
        b->light_known|=m;b->light_on=(b->light_on&~m)|now;
    }
    if(!q.n)return;
    if(usb)mo_push(&q);
    if(din)mo_din_push(&q);
}
/* Step 119, CC Buttons (MIDI page). Stock takes a mapped CC as the value (127
 * on, 0 off), so a controller button that keeps its own on/off (a
 * nanoKONTROL2 in Toggle: a CC sent to it moves the light, not that state) is
 * out of step once the box changes the track, and the next press does
 * nothing. Toggle: the controller only says "pressed" (Momentary) and the box
 * flips what it has. Here, every 20 ms: the list for the IRQ. Empty with
 * Value, and while the stock MIDI Learn is on (session+0x73b3): the M7 learns
 * a CC from two different values, the press and its release. */
PC2 static void cb_main(struct sc_bank *b,uint32_t now) {
    if(now-b->cb_at<MO_LIVE_MS)return;
    b->cb_at=now;
    struct cb_item l[CB_MAX];unsigned n=0;
    if(fw_get(PC_SETTINGS,PC_CC_BTN)==1 && !*(volatile uint8_t *)(PC_SESSION+0x73b3u)) {
        volatile struct mo_map *map=MO_MAP;
        struct mo_item *items=map->items;
        unsigned count=map->count<=128u && pc_ram((uint32_t)items,128u*sizeof *items) ? map->count : 0u;
        for(unsigned i=0;i<count && n<CB_MAX;i++) {
            unsigned cc;
            if(items[i].param<0x160u || items[i].param>0x162u || !mo_cc(&items[i],&cc))continue;
            l[n].chan=(uint8_t)items[i].chan;l[n].ctrl=(uint8_t)items[i].ctrl;l[n++].send=cc ? 0u : 127u;
        }
    }
    uint32_t primask;
    __asm volatile("mrs %0,primask\ncpsid i":"=r"(primask)::"memory");
    for(unsigned i=0;i<n;i++)b->cb[i]=l[i];
    b->cb_n=n;
    __asm volatile("msr primask,%0"::"r"(primask):"memory");
}
static void mo_main(uint32_t now) {
    struct sc_bank *b=sc_bank();
    if(!b)return;
    cb_main(b,now);
    b->mo_din=(uint32_t)fw_get(PC_SETTINGS,PC_DIN_OUT); /* read by mo_thru in the IRQ */
    b->mo_clk_usb=fw_get(PC_SETTINGS,PC_CLK_SRC)==1; /* read by mo_clock_ok in the IRQ */
    uint32_t out=(uint32_t)fw_get(PC_SETTINGS,PC_USB_CLK); /* read by mo_clock_out and mo_next in the IRQ */
    b->mo_clk_out=out<=2u ? out : 0u;
    /* m7: a change of Clock Src shows the input order on the band. */
    if(b->mo_clk_seen && b->mo_clk_seen!=b->mo_clk_usb+1u){
        uint32_t *u=sc_field(F_TOAST_UNTIL);
        pc_toast(T_CLOCK,b->mo_clk_usb);
        if(u)*u=PC_UI_NOW+MO_TOAST_MS;
    }
    b->mo_clk_seen=b->mo_clk_usb+1u;
    uint32_t att=(uint32_t)mo_attached(),ld=(uint32_t)pc_loading();
    if(att && !b->mo_attached)mo_request(now,MO_SETTLE_MS,MO_TO_USB);
    if(!att)b->mo_to&=~MO_TO_USB;
    if(b->mo_loading && !ld)mo_request(now,MO_SETTLE_MS,MO_TO_USB|MO_TO_DIN);
    b->mo_attached=att;b->mo_loading=ld;
    if(b->mo_pending && !ld && (int32_t)(now-b->mo_at)>=0){
        unsigned want=b->mo_pending,to=0;
        b->mo_pending=0;
        /* USB only while a device with an OUT endpoint is attached: the TX slot
         * ring has no full check and is drained only by the attached class. */
        unsigned sync=(unsigned)fw_get(PC_SETTINGS,PC_CC_SYNC);
        if((want&MO_TO_USB) && att && (sync==1u || sync==2u) && mo_out_ep())to|=MO_TO_USB;
        if((want&MO_TO_DIN) && (sync==2u || sync==3u))to|=MO_TO_DIN;
        if(to){b->light_known=0;b->mo_to=to;b->mo_dumping=1;b->mo_cursor=0;b->mo_busy_since=now;}
    }
    if(!b->mo_to)b->mo_dumping=0;
    if(b->mo_dumping && !ld)mo_step(b,now);
    else if(!ld && !b->mo_pending && now-b->mo_live_at>=MO_LIVE_MS && fw_get(PC_SETTINGS,PC_CC_ECHO)==1){mo_live(b,now,att);mc_lights(b,att);}
    else if(fw_get(PC_SETTINGS,PC_CC_ECHO)!=1){b->mo_live_items=0;b->light_known=0;}   /* turned on later: the values from then on */   /* a dump on its way sends it all */
}
/* m8: the band only reports a dump that could not be sent. */
static char *mo_message(char *d,unsigned n) {
    return pc_cat(d,n==MO_STUCK ? "MAP CC SYNC: USB OUT STUCK" : "MAP CC SYNC: MIDI OUT STUCK");
}

/* PROJ File > New (0x0813e8a2) and LoadBank with no projects (0x08125cfc)
 * create the project through 0x08122e3c without the project reader, so the
 * scene bank is cleared here: a new project starts at scene 1. */
/* The stock "SaveAs Template" (0x08122e7c, its menu line 0x0813e85c and New
 * from DEFAULT): it clears the clips, so the automation written over them
 * goes too; what the knobs of the automation view are stays. */
void pc_save_template(void *session,const char *name) {
    auto_wipe();
    ((void (*)(void *,const char *,unsigned))0x08122e7du)(session,name,0);
}
void pc_new_project(void *session,const char *name) {
    sc_clear();
    /* S27: a project named DEFAULT is the template for new projects: load
     * it, then (pc_load_result) the stock "SaveAs Template" (0x08122e7c)
     * makes the new project from it. That call uses the loaded project, not
     * the browser selection: it keeps every setting and clears the clips
     * and track recordings. Without DEFAULT, or for DEFAULT itself, the
     * stock New runs. */
    struct sc_bank *b=sc_bank();
    unsigned n=0;
    if(name)while(name[n] && n<sizeof b->tpl_name)n++;
    if(b && b->tpl_seen==1u && b->tpl_src[0] && name && n && n<sizeof b->tpl_name && !pc_is_template(name)) {
        b->tpl_wait=0;
        char src[sizeof b->tpl_src];
        for(unsigned i=0;i<sizeof src;i++)src[i]=b->tpl_src[i];
        if(pc_load_named(src)) {
            for(unsigned i=0;i<=n;i++)b->tpl_name[i]=name[i];
            b->tpl_wait=PC_TPL_WAIT;b->tpl_at=PC_UI_NOW;
            return;
        }
    }
    ((void (*)(void *,const char *))0x08122e3du)(session,name);
}
/* Any other load requested while a New waits for the template: forget the New. */
static void pc_template_cancel(const char *name) {
    struct sc_bank *b=sc_bank();
    if(b && b->tpl_wait && !(name && pc_same(name,b->tpl_src)))b->tpl_wait=0;
}
/* After the template loaded: make the waiting new project from it. */
static void pc_template_done(void) {
    struct sc_bank *b=sc_bank();
    if(!b || b->tpl_wait!=PC_TPL_WAIT)return;
    b->tpl_wait=0;
    unsigned n=0;
    while(n<sizeof b->tpl_name && b->tpl_name[n]>=0x20 && b->tpl_name[n]<0x7f)n++;
    if(!n || n>=sizeof b->tpl_name || b->tpl_name[n])return; /* not a name: do nothing */
    sc_clear();
    if(PC_SESSION[0x73a2])pc_save_template(PC_SESSION,b->tpl_name);
    else ((void (*)(void *,const char *))0x08122e3du)(PC_SESSION,b->tpl_name); /* not loaded: stock New */
}
/* Projects scan (0x0811f70c): its list clear (0x0811f726) and both appends
 * (0x0811f770, 0x0811f7be) to the PROJ list. the template is noted, and left
 * out while Hide DEFAULT is On, so every list index stays consistent. */
void pc_list_clear(void *list) {
    struct sc_bank *b=sc_bank();
    if(b){b->tpl_seen=0;b->tpl_src[0]=0;}
    ((void (*)(void *))0x08101e95u)(list);
}
void pc_list_add(void *list,const char *name) {
    if(name && pc_is_template(name)) {
        struct sc_bank *b=sc_bank();
        if(b && !b->tpl_seen){
            unsigned i=0;
            for(;name[i] && i<sizeof b->tpl_src-1u;i++)b->tpl_src[i]=name[i];
            b->tpl_src[i]=0;b->tpl_seen=1;
        }
        if(fw_get(PC_SETTINGS,PC_HIDE_TEMPLATE)==1)return;
    }
    ((void (*)(void *,const char *))0x08101e9bu)(list,name);
}

/* Step 131: FX1's and FX2's duck in stock's own view of a track's duck
 * (constructor 0x081284f0, one, at app+0x54138): the curve with Attack, Hold,
 * Release and Depth on the knobs, and the trigger's list. Stock opens it with
 * the UI event 0x8f {cell, 0 curve or 1 list}. It reads and writes a track's
 * ids 31..40 for the cell it was opened with; for our cells 0x1d and 0x1e
 * the reader (0x08121b64), the knob path (pc_knob) and Learn (0x08126b32)
 * come here, and the values are those of the FX (duck_params.h). */
#define DUCK_VIEW 0x54138u
#define DUCK_CELL(view) (*(uint16_t *)((view)+0xbc9cu))
#define DUCK_MODE(view) (*(uint32_t *)((view)+0xbcc0u))
#define DUCK_SET(fx) (PC_SESSION+((fx) ? 0xe58u : 0xe48u))
enum {DK_CLOCK,DK_AUDIO,DK_MIDI};
/* Which FX's duck is on the screen, -1 none. */
PC2 static int duck_shown(void) {
    uint32_t app=PC_APP;
    if(!pc_ram(app,0x150cb0u) || *(uint32_t *)(app+0x2b4u)!=app+DUCK_VIEW)return -1;
    unsigned cell=DUCK_CELL(app+DUCK_VIEW);
    return PC_IS_DUCK_CELL(cell) ? (int)(cell-PC_CELL_DUCK1) : -1;
}
PC2 static void duck_open(unsigned cell,unsigned mode) {
    struct pc_event e={0x8fu,0,0x08148664u,(uint16_t)cell,0,mode,0,0};
    ((void (*)(void *,void *))0x0813c385u)(PC_SESSION,&e);
}
/* The trigger as the list has it. Src keeps the kind in use; the others are
 * remembered until the box is turned off, as DUCK_MEM: kind, division << 2,
 * track << 5, channel << 9, note << 13. any: a MIDI trigger from before, on
 * every note. */
struct duck_trig {uint32_t v;int on,any;};
PC2 static void duck_trig_get(unsigned fx,struct duck_trig *t) {
    struct sc_bank *b=sc_bank();
    uint32_t v=b ? b->duck_mem[fx] : DUCK_MEM;
    int s=fw_get(DUCK_SET(fx),DUCK_ID(fx,0));
    t->on=s>0;t->any=0;
    if(s<0)s=-s;
    if(DUCK_SRC_IS_NOTE(s)){s-=DUCK_SRC_NOTE0;v=(v&(7u<<2|15u<<5))|DK_MIDI|(uint32_t)(s>>7)<<9|(uint32_t)(s&127)<<13;}
    else if(DUCK_SRC_IS_TRACK(s))v=(v&~(3u|15u<<5))|DK_AUDIO|(uint32_t)(s-DUCK_SRC_TRACK0)<<5;
    else if(DUCK_SRC_IS_CLOCK(s))v=(v&~(3u|7u<<2))|DK_CLOCK|(uint32_t)(s-DUCK_SRC_CLOCK0)<<2;
    else if(DUCK_SRC_IS_MIDI(s)){v=(v&~(3u|15u<<9))|DK_MIDI|(uint32_t)(s-DUCK_SRC_MIDI0)<<9;t->any=1;}
    t->v=v;
}
PC2 static void duck_trig_put(void *session,unsigned fx,const struct duck_trig *t,int extra) {
    struct sc_bank *b=sc_bank();
    uint32_t v=t->v;
    if(b)b->duck_mem[fx]=v;
    int ch=(int)(v>>9&15u),s=(v&3u)==DK_CLOCK ? DUCK_SRC_CLOCK0+(int)(v>>2&7u) : (v&3u)==DK_AUDIO ? DUCK_SRC_TRACK0+(int)(v>>5&15u) :
        t->any ? DUCK_SRC_MIDI0+ch : DUCK_SRC_NOTE0+ch*128+(int)(v>>13&127u);
    uint16_t cell=(uint16_t)(0x14u+fx);
    pc_fx_knob(session,&cell,DUCK_ID(fx,0),t->on ? s : -s,extra);
}
/* Threshold: stored in milli-dB, shown as stock's % of full level. */
PC2 static int duck_pct(int mdb) {return (int)(duck_exp2((float)mdb*(.16609640f/1000.f))*1000.f+.5f);}
PC2 static int duck_mdb(int pct) {
    int lo=DUCK_THR_MIN;
    for(int step=32768;step;step>>=1)
        if(lo+step<=DUCK_THR_MAX && duck_exp2((float)(lo+step)*(.16609640f/1000.f))*1000.f<=(float)pct+.01f)lo+=step;
    return lo;
}
static int duck_which_of(unsigned id) {return id==31u ? 3 : id==32u ? 4 : id==33u ? 5 : id==34u ? 2 : id==38u ? 1 : 0;}
/* A value of the view: 1 and the value, 0 for what is not ours. */
PC2 __attribute__((used)) int duck_value(void *session,const uint16_t *cell,const uint16_t *id,int32_t *out) {
    (void)session;
    if(!PC_IS_DUCK_CELL(*cell) || *id<31u || *id>40u)return 0;
    unsigned fx=*cell-PC_CELL_DUCK1;
    int w=duck_which_of(*id),v;
    if(w){
        v=fw_get(DUCK_SET(fx),DUCK_ID(fx,w));
        if(w==1)v=duck_pct(v);
        else if(w>2)v=v>=DUCK_TENTHS ? v-DUCK_TENTHS : v*10;
    } else {
        struct duck_trig t;
        duck_trig_get(fx,&t);
        v=(int)(*id==35u ? t.v&3u : *id==36u ? t.v>>2&7u : *id==37u ? t.v>>5&15u : *id==39u ? t.v>>13&127u : (t.v>>9&15u)+1u);
    }
    *out=v;
    return 1;
}
/* Stock's reader for a cell it has no table for (0x08121b64, r4: where the
 * value goes, {r4, lr} on the stack). */
__attribute__((section(".cave2"),naked,used)) void pc_duck_read(void) {
    __asm volatile("mov r3,r4\nbl duck_value\npop {r4,pc}");
}
PC2 static void duck_edit(void *session,unsigned cell,unsigned id,int v,int extra) {
    unsigned fx=cell-PC_CELL_DUCK1;
    uint16_t set=(uint16_t)(0x14u+fx);
    if(id<31u || id>40u)return;
    int w=duck_which_of(id);
    if(w){
        if(w==1)v=duck_mdb(v);
        else if(w>2)v+=DUCK_TENTHS;
        pc_fx_knob(session,&set,DUCK_ID(fx,w),v,extra);
    } else {
        struct duck_trig t;
        duck_trig_get(fx,&t);
        unsigned at=id==35u ? 0u : id==36u ? 2u : id==37u ? 5u : id==39u ? 13u : 9u,
                 max=id==35u ? 2u : id==36u ? 4u : id==37u ? 11u : id==39u ? 127u : 15u,
                 mask=id==35u ? 3u : id==36u ? 7u : id==39u ? 127u : 15u;
        t.v=(t.v&~(mask<<at))|pc_clamp(id==40u ? v-1 : v,0,max)<<at;
        if(id==39u || id==35u)t.any=0;
        duck_trig_put(session,fx,&t,extra);
    }
    pc_post_ui(0x66u,cell);
}
/* A: the curve or the trigger's list. B (0x08123a42, stock's list of FX
 * types): the duck On or Off; a track has SIDE CHAIN on its own page for that. */
PC2 static int duck_a(void) {
    int fx=duck_shown();
    if(fx<0 || PC_PAGE-14u>=4u)return 0;
    duck_open(PC_CELL_DUCK1+(unsigned)fx,DUCK_MODE(PC_APP+DUCK_VIEW) ? 0u : 1u);
    return 1;
}
/* Step 132: SIDE on the FX pages (delay_m4.h), and what the PITCH switch it
 * replaced did: on Warp and Ducked a turn of Pitch turns the pitch on. A
 * project where it was off stays so until then. 1: nothing more to do. */
PC2 static int fx_side_on(unsigned cell) {return cell-0x14u<2u && fw_get(DUCK_SET(cell-0x14u),DUCK_ID(cell-0x14u,0))>0;}
PC2 static int fx_side(void *session,unsigned cell,unsigned id,int value,int extra) {
    if(cell-0x14u>=2u)return 0;
    if(id==DUCK_SIDE){
        struct duck_trig t;
        duck_trig_get(cell-0x14u,&t);
        if(t.on!=(value!=0)){t.on=value!=0;duck_trig_put(session,cell-0x14u,&t,extra);}
        return 1;
    }
    if(cell==0x14u && id==0x4au){
        uint16_t c=0x14;
        int mode=fw_get(DUCK_SET(0),0x1a0);
        if((mode==0 || mode==3) && !fw_get(DUCK_SET(0),0x4b))
            ((void (*)(void *,uint16_t *,unsigned,int,int))0x08124b45u)(session,&c,0x4b,1,0);
    }
    return 0;
}
/* The same for a value from the audio core, a mapped CC (0x08126b3c). */
void dly_param_from_m7(void *session,uint8_t *msg);   /* cm4, --defsym */
PC2 void pc_param_from_m7(void *session,uint8_t *msg) {
    dly_param_from_m7(session,msg);
    if(msg[0]==0x39u)fx_side(session,*(uint16_t *)(msg+8),*(uint16_t *)(msg+0xc),*(int32_t *)(msg+0x10),0);
}
void dly_choose_action(void *model,unsigned action,unsigned arg,unsigned extra);   /* cm4, --defsym */
PC2 void pc_fx_b(void *session,unsigned action,unsigned arg,unsigned extra) {
    int fx=duck_shown();
    if(fx<0 || PC_PAGE-14u>=4u){dly_choose_action(session,action,arg,extra);return;}
    struct duck_trig t;
    duck_trig_get((unsigned)fx,&t);
    t.on=!t.on;
    duck_trig_put(session,(unsigned)fx,&t,0);
    pc_post_ui(0x66u,PC_CELL_DUCK1+(unsigned)fx);
}
/* Learn has been given a CC (0x08126b32): the map gets the FX's own setting. */
PC2 void pc_learn_cc(uint8_t *session,void *event) {
    uint16_t *id=(uint16_t *)(session+0x73bau),*cell=(uint16_t *)(session+0x73bcu);
    if(PC_IS_DUCK_CELL(*cell) && *id>=31u && *id<=40u){
        unsigned fx=*cell-PC_CELL_DUCK1;
        *id=DUCK_ID(fx,duck_which_of(*id));*cell=(uint16_t)(0x14u+fx);
    }
    ((void (*)(void *,void *))0x08123e45u)(session,event);
}
/* The view's notify (vtable +52): a tap on a track's meter makes the view
 * that track's (event 99). Over an FX page it stays the FX's. */
PC2 void pc_duck_notify(uint32_t view,struct pc_event *e) {
    unsigned was=DUCK_CELL(view);
    ((void (*)(uint32_t,void *))0x08128ff5u)(view,e);
    if(e->id==99u && PC_IS_DUCK_CELL(was) && !PC_IS_DUCK_CELL(DUCK_CELL(view)) && PC_PAGE-14u<4u)DUCK_CELL(view)=(uint16_t)was;
}
/* The view's tick (vtable +0): the dot along the curve and the lamp in the
 * list at each trigger. Stock counts a track's triggers; the audio core turns
 * a bit in the duck's flags (duck_m7.h). */
PC2 void pc_duck_tick(uint32_t view,void *ctx) {
    unsigned cell=DUCK_CELL(view),lamp=0;
    if(PC_IS_DUCK_CELL(cell)){
        uint32_t now=PC_UI_NOW,seen=0xd0c00000u|cell<<1|(*(volatile uint16_t *)0x38800e68u>>(14u+cell-PC_CELL_DUCK1)&1u);
        uint32_t *last=(uint32_t *)(view+0xbd14u),*lit=(uint32_t *)(view+0xbd2cu);
        if(*last!=seen){
            int fired=(*last^seen)==1u;
            *last=seen;
            if(fired){
                uint32_t ms=((uint32_t (*)(uint32_t))0x081286cdu)(view);
                *(uint32_t *)(view+0xbd18u)=now;*(uint32_t *)(view+0xbd1cu)=ms;*(uint32_t *)(view+0xbd20u)=ms<50u ? 50u : ms;
                *(uint8_t *)(view+0xbd24u)=1;*lit=now;
            } else {*lit=now-250u;*(uint8_t *)(view+0xbd24u)=0;}
        }
        lamp=DUCK_MODE(view) && now-*lit<250u;
    }
    ((void (*)(uint32_t,void *))0x08128e9du)(view,ctx);
    if(lamp)*(uint8_t *)(view+0xbd25u)=1;
}
/* Which FX, and On or Off: at the foot of the curve, or in the list's strip. */
PC2 static void duck_label(struct pc_canvas *c) {
    int fx=duck_shown();
    if(fx<0)return;
    struct duck_trig t;
    duck_trig_get((unsigned)fx,&t);
    unsigned list=DUCK_MODE(PC_APP+DUCK_VIEW)!=0u,x=list ? 274u : 118u,y=list ? 36u : 229u;
    char s[8];
    s[0]='F';s[1]='X';s[2]=(char)('1'+fx);s[3]=' ';s[4]='O';s[5]=t.on ? 'N' : 'F';s[6]=t.on ? ' ' : 'F';s[7]=0;
    const uint8_t *from=c->px+((y-2u)*c->w+x-2u)*c->bpp;      /* over what was there: the ground beside it */
    for(unsigned j=y;j<y+7u;j++)for(unsigned i=x*c->bpp;i<(x+42u)*c->bpp;i++)c->px[j*c->w*c->bpp+i]=from[i%c->bpp];
    pc_text_k(c,x,y,s,t.on ? 0x09d7f5u : 0xffffffu,1);
}
