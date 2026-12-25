/* External insert on Out 2, the settings (EXT_INSERT.md, ext_insert_m7.c):
 * rows on the main channel's settings page, under OUT2 Mode, and the channel
 * count of a take recorded through an insert (Ins Pos Input). Stereo shows
 * one insert, Mono two. Values live in the main set, saved by the project
 * and sent to the audio core as every main setting. */
#include "ext_insert_params.h"
#include "lfo_params.h"
#define EI_MAIN_SET ((uint8_t *)0x300173d0u+0xe78)
#define EI_OUT2_MODE 0x18cu     /* 0 Mono, 1 Stereo */
#define EI_EDIT_VT 0x0814ca10u
#define EI_SES ((uint8_t *)0x300173d0u)
#define EI_RECORDING (EI_SES[0x73d6] || EI_SES[0x73d7])
#define EI_SOURCE 0x112u        /* a track's Source: 0 None, then In1, In1L, In1R .. */
static const uint16_t ei_ids[2][3]={{EI_TRACK2,EI_POS2,EI_RET2},{EI_TRACK3,EI_POS3,EI_RET3}};
static void ext_defs(void *table) {
    typedef void (*enum_fn)(void *,unsigned,const char *,const char *const *,unsigned,const char *);
    enum_fn def_enum=(enum_fn)0x08134c39u;
    static const char *const tracks[EI_TRACKS]={"Off","Track 1","Track 2","Track 3","Track 4","Track 5","Track 6",
        "Track 7","Track 8","Track 9","Track 10","Track 11","Track 12"};
    static const char *const inputs[EI_RETS]={"In1","In1L","In1R","In1 L+R","In2","In2L","In2R","In2 L+R","In3","In3L","In3R","In3 L+R",
        "In4","In4L","In4R","In4 L+R","In5","In5L","In5R","In5 L+R","In6","In6L","In6R","In6 L+R"};
    static const char *const places[2]={"Input","Track"};
    def_enum(table,EI_TRACK2,"OUT2 Insert:",tracks,EI_TRACKS,"o2instrk");
    def_enum(table,EI_RET2,"OUT2 Return:",inputs,EI_RETS,"o2insret");
    def_enum(table,EI_TRACK3,"OUT3 Insert:",tracks,EI_TRACKS,"o3instrk");
    def_enum(table,EI_RET3,"OUT3 Return:",inputs,EI_RETS,"o3insret");
    def_enum(table,EI_POS2,"OUT2 Ins Pos:",places,2,"o2inspos");
    def_enum(table,EI_POS3,"OUT3 Ins Pos:",places,2,"o3inspos");
    static const char *const rates[LFO_RATES]={"1/16","1/8","1/4","1/2","1 Bar","2 Bars","4 Bars","8 Bars"};
    static const char *const shapes[LFO_SHAPES]={"Sine","Triangle","Fall","Rise","Square","Random"};
    def_enum(table,LFO_TRACK,"LFO Vol:",tracks,EI_TRACKS,"lfotrk");
    STOCK_DEF(table,LFO_DEPTH,8,"LFO Depth:",0,1000,"lfodepth");
    def_enum(table,LFO_RATE,"LFO Rate:",rates,LFO_RATES,"lforate");
    def_enum(table,LFO_SHAPE,"LFO Shape:",shapes,LFO_SHAPES,"lfoshape");
}
static void ext_defaults(void *set) {
    STOCK_ADD(set,EI_TRACK2,0);STOCK_ADD(set,EI_RET2,EI_RET2_DEFAULT);
    STOCK_ADD(set,EI_TRACK3,0);STOCK_ADD(set,EI_RET3,EI_RET3_DEFAULT);
    STOCK_ADD(set,EI_POS2,EI_POS_INPUT);STOCK_ADD(set,EI_POS3,EI_POS_INPUT);
    STOCK_ADD(set,LFO_TRACK,0);STOCK_ADD(set,LFO_DEPTH,LFO_DEPTH_DEFAULT);
    STOCK_ADD(set,LFO_RATE,LFO_RATE_DEFAULT);STOCK_ADD(set,LFO_SHAPE,LFO_SINE);
}
/* Edit page rows (from pc_page_rows): the stock list, ours after OUT2 Mode. */
struct ei_row {uint32_t id,info,value;};
struct ei_rows {uint32_t n;struct ei_row row[47];};
int ext_rows(void *session,uint16_t *cell,struct ei_rows *list) {
    int r=((int (*)(void *,uint16_t *,void *))0x08121cf5u)(session,cell,list);
    if(*cell==0x16u) {
        /* PROJ's B page lists the whole transport set: not ours, which EDIT's
         * buttons and the B page's Sort already set (a turn on a Markers row
         * moved a marker). They stay in the project. */
        static const uint16_t hide[]={0x17du,0x17eu,0x17fu,0x180u,0x181u,0x189u,0x18au};   /* Loop, Markers x4 and Snap, Sort */
        for(unsigned i=0;i<sizeof hide/sizeof hide[0];i++)((void (*)(void *,unsigned))0x0813857bu)(list,hide[i]);
        return r;
    }
    if(*cell!=12u)return r;
    unsigned at=0,n=list->n,ins=fw_get(EI_MAIN_SET,EI_OUT2_MODE) ? 3u : 6u,add=ins+4u;   /* then the LFO (step 120) */
    while(at<n && (uint16_t)list->row[at].id!=EI_OUT2_MODE)at++;
    if(at>=n || n+add>47u)return r;
    at++;
    for(unsigned i=n;i-->at;)list->row[i+add]=list->row[i];
    for(unsigned i=0;i<add;i++) {
        unsigned id=i<ins ? ei_ids[i/3u][i%3u] : LFO_TRACK+i-ins;
        list->row[at+i].id=id;list->row[at+i].info=0;
        list->row[at+i].value=(uint32_t)fw_get(EI_MAIN_SET,id);
    }
    list->n=n+add;
    return r;
}
/* The insert on Out 2 side i (0 OUT2, 1 OUT3) records track ch+1. */
static int ei_records(unsigned i,unsigned ch) {
    return !(i && fw_get(EI_MAIN_SET,EI_OUT2_MODE)) && fw_get(EI_MAIN_SET,ei_ids[i][0])==(int)ch+1 &&
           fw_get(EI_MAIN_SET,ei_ids[i][1])==EI_POS_INPUT;
}
/* Channels of a new take (from the stock arm code 0x08124912, which makes the
 * file): stereo for a stereo Source, as stock, and for a stereo return. */
unsigned ext_channels(unsigned ch,int source) {
    if((source-1)%3==0)return 2;
    for(unsigned i=0;i<2u;i++)
        if(ei_records(i,ch) && EI_RET_PART((unsigned)fw_get(EI_MAIN_SET,ei_ids[i][2]))==0)return 2;
    return 1;
}
static unsigned ei_take_channels(void) {   /* a bit per track whose takes are stereo */
    unsigned m=0;
    for(unsigned ch=0;ch<12u;ch++) {
        int source=fw_get(EI_SES+0xc08u+ch*48u,EI_SOURCE);
        if(source>0 && ext_channels(ch,source)==2u)m|=1u<<ch;
    }
    return m;
}
/* An armed track has its file already. When its channel count changes, close
 * the file and let the arm code make a new one: as stock does when a Source
 * moves to another track (0x081231ae). */
static void ei_remake(unsigned changed) {
    unsigned any=0;
    for(unsigned ch=0;ch<12u;ch++) {
        uint8_t *slot=EI_SES+0x5f00u+ch*276u;
        if(!(changed>>ch&1u) || !slot[0])continue;
        uint32_t take=*(uint32_t *)(slot+4);
        ((void (*)(void *,uint32_t))0x0810a73du)((void *)0x3000ab38u,take);
        EI_SES[0x7618u+(uint16_t)take]=0;
        *(uint32_t *)(slot+4)=0xffffu;slot[0]=0;slot[18]=0;*(uint16_t *)(slot+8)=0xffffu;
        any=1;
    }
    if(any)((void (*)(void *,int))0x081247c9u)(EI_SES,0);
}
/* The knob path for stock cells (from pc_knob): a new OUT2 Mode shows or
 * hides the OUT3 rows, through the edit page's own rebuild flag. While
 * recording the insert stays as it is, as a Source does. */
void ext_knob(void *session,uint16_t *cell,unsigned id,int value,int extra) {
    if(LFO_IS(id) && EI_SES[0x73b3])return;   /* MIDI Learn: past the audio core's table */
    int mode=*cell==12u && id==EI_OUT2_MODE,ours=mode,was=mode ? fw_get(EI_MAIN_SET,id) : 0;
    if(*cell==12u)for(unsigned i=0;i<6u;i++)ours|=ei_ids[i/3u][i%3u]==id;
    if(ours && EI_RECORDING && (!mode || fw_get(EI_MAIN_SET,EI_TRACK2) || fw_get(EI_MAIN_SET,EI_TRACK3)))return;
    ours|=*cell<12u && id==EI_SOURCE && (ei_records(0,*cell) || ei_records(1,*cell)) && !EI_RECORDING;
    unsigned before=ours ? ei_take_channels() : 0;
    ((void (*)(void *,uint16_t *,unsigned,int,int))0x08124b45u)(session,cell,id,value,extra);
    if(ours)ei_remake(before^ei_take_channels());
    if(!mode || was==value)return;
    uint32_t app=APP_POINTER;
    if(app<0xc0000000u || app>0xc4000000u-0x30000u)return;
    uint8_t *edit=(uint8_t *)app+0x1e978u;
    if(*(uint32_t *)edit==EI_EDIT_VT)edit[0xa3e2u]=1;
}

/* Step 87: the inputs a running insert returns on, a bit per side of the
 * input picker's buttons 1L, 1R .. 6L, 6R (as the audio core decides:
 * OUT3 in Mono only, and a Clk Out on its side ends the insert). */
static unsigned ei_reserved(void) {
    uint8_t *proj=EI_SES+0xe68u;
    int mono=!fw_get(EI_MAIN_SET,EI_OUT2_MODE),l=fw_get(proj,0x110u)!=0,r=fw_get(proj,0x111u)!=0;
    unsigned m=0;
    for(unsigned i=0;i<2u;i++) {
        if(fw_get(EI_MAIN_SET,ei_ids[i][0])<=0 || (i && !mono) || (mono ? (i ? r : l) : (l || r)))continue;
        unsigned ret=(unsigned)fw_get(EI_MAIN_SET,ei_ids[i][2]),part=EI_RET_PART(ret);
        if(EI_RET_INPUT(ret)<6u)m|=(part==1u ? 1u : part==2u ? 2u : 3u)<<2u*EI_RET_INPUT(ret);
    }
    return m;
}
#define EI_BUTTON(w,i) ((uint8_t *)(w)+0xbd64u+(i)*0xa0u)
/* TRACK B's input picker: a tap on button i (stock 0x08131f80). A return
 * can't be chosen; one already chosen can still be let go. */
void ext_input_tap(uint8_t *well,unsigned i) {
    if(i<12u && (ei_reserved()>>i&1u) && !EI_BUTTON(well,i)[0x96])return;
    ((void (*)(uint8_t *,unsigned))0x08131f81u)(well,i);
}
/* The picker's events (stock 0x081322f8), then INS on the returns' buttons
 * and the stock "%dL"/"%dR" back on the others, written only on a change. */
void ext_input_event(uint8_t *well,void *ev) {
    ((void (*)(uint8_t *,void *))0x081322f9u)(well,ev);
    unsigned m=ei_reserved();
    for(unsigned i=0;i<12u;i++) {
        uint8_t *b=EI_BUTTON(well,i);
        char t[4]={'I','N','S',0};
        if(!(m>>i&1u)){t[0]=(char)('1'+i/2u);t[1]=i&1u ? 'R' : 'L';t[2]=0;}
        if(b[0x65]!=t[0] || b[0x66]!=t[1])((void (*)(void *,const char *))0x0813820du)(b,t);
    }
}
/* Rec Source (0x18b, stock def call 0x08135bf8): a third choice, Post Bypass
 * (REC_BYPASS.md, rec_bypass_m7.c). Stock's M7 reads 2 as Post Fader. */
void rec_source_def(void *table,unsigned id,const char *label,const char *const *names,unsigned count,const char *key) {
    (void)names;(void)count;
    static const char *const rec_source[3]={"Pre Fader","Post Fader","Post Bypass"};
    ((void (*)(void *,unsigned,const char *,const char *const *,unsigned,const char *))0x08134c39u)(table,id,label,rec_source,3,key);
}
