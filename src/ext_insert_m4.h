/* External insert on Out 2, the settings (EXT_INSERT.md, ext_insert_m7.c):
 * rows on the main channel's settings page, under OUT2 Mode. Stereo shows
 * one insert, Mono two. Values live in the main set, saved by the project
 * and sent to the audio core as every main setting. */
#include "ext_insert_params.h"
#define EI_MAIN_SET ((uint8_t *)0x300173d0u+0xe78)
#define EI_OUT2_MODE 0x18cu     /* 0 Mono, 1 Stereo */
#define EI_EDIT_VT 0x0814ca10u
#define EI_STOCK_SOURCES 0x0814bfd8u   /* None, In1, In1L, In1R .. In6R */
static void ext_defs(void *table) {
    typedef void (*enum_fn)(void *,unsigned,const char *,const char *const *,unsigned,const char *);
    enum_fn def_enum=(enum_fn)0x08134c39u;
    static const char *const tracks[EI_TRACKS]={"Off","Track 1","Track 2","Track 3","Track 4","Track 5","Track 6",
        "Track 7","Track 8","Track 9","Track 10","Track 11","Track 12"};
    /* The names of a track's Source list (stock), without its first, None. */
    const char *const *inputs=(const char *const *)EI_STOCK_SOURCES+1;
    def_enum(table,EI_TRACK2,"OUT2 Insert:",tracks,EI_TRACKS,"o2instrk");
    def_enum(table,EI_RET2,"OUT2 Return:",inputs,EI_RETS,"o2insret");
    def_enum(table,EI_TRACK3,"OUT3 Insert:",tracks,EI_TRACKS,"o3instrk");
    def_enum(table,EI_RET3,"OUT3 Return:",inputs,EI_RETS,"o3insret");
}
static void ext_defaults(void *set) {
    STOCK_ADD(set,EI_TRACK2,0);STOCK_ADD(set,EI_RET2,EI_RET2_DEFAULT);
    STOCK_ADD(set,EI_TRACK3,0);STOCK_ADD(set,EI_RET3,EI_RET3_DEFAULT);
}
/* Edit page rows (from pc_page_rows): the stock list, ours after OUT2 Mode. */
struct ei_row {uint32_t id,info,value;};
struct ei_rows {uint32_t n;struct ei_row row[47];};
int ext_rows(void *session,uint16_t *cell,struct ei_rows *list) {
    int r=((int (*)(void *,uint16_t *,void *))0x08121cf5u)(session,cell,list);
    if(*cell!=12u)return r;
    static const uint16_t ids[4]={EI_TRACK2,EI_RET2,EI_TRACK3,EI_RET3};
    unsigned at=0,n=list->n,add=fw_get(EI_MAIN_SET,EI_OUT2_MODE) ? 2u : 4u;
    while(at<n && (uint16_t)list->row[at].id!=EI_OUT2_MODE)at++;
    if(at>=n || n+add>47u)return r;
    at++;
    for(unsigned i=n;i-->at;)list->row[i+add]=list->row[i];
    for(unsigned i=0;i<add;i++) {
        list->row[at+i].id=ids[i];list->row[at+i].info=0;
        list->row[at+i].value=(uint32_t)fw_get(EI_MAIN_SET,ids[i]);
    }
    list->n=n+add;
    return r;
}
/* The knob path for stock cells (from pc_knob): a new OUT2 Mode shows or
 * hides the OUT3 rows, through the edit page's own rebuild flag. */
void ext_knob(void *session,uint16_t *cell,unsigned id,int value,int extra) {
    int mode=*cell==12u && id==EI_OUT2_MODE,was=mode ? fw_get(EI_MAIN_SET,id) : 0;
    ((void (*)(void *,uint16_t *,unsigned,int,int))0x08124b45u)(session,cell,id,value,extra);
    if(!mode || was==value)return;
    uint32_t app=APP_POINTER;
    if(app<0xc0000000u || app>0xc4000000u-0x30000u)return;
    uint8_t *edit=(uint8_t *)app+0x1e978u;
    if(*(uint32_t *)edit==EI_EDIT_VT)edit[0xa3e2u]=1;
}
