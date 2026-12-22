/* Pointer clips (POINTER_CLIPS.md): takes that play a part of a file, and
 * COPY, CUT, PASTE, UNDO on EDIT page 2. Own M4 payload (src/clip4.ld,
 * 0x0809E000).
 *
 * A take (asset set at session+0xef8, 20 bytes each, 1024: Track ID 0x164,
 * Start / End Time 0x166 / 0x167 in ticks, take number 0x169, Play 0x16d,
 * file name at +16) gets two fields: its start in the file (0x86) and a loop
 * length with a pointer flag (0x87). Nothing is written to the WAV files:
 * a cut or pasted clip is a take with the same file name as its source.
 * Stock saves and reads the takes (assets.xml); this file only changes them.
 *
 * Play list: stock builds each track's list in 0x08124030(session, &track):
 * every take becomes a segment {start, end, file offset, priority = take
 * number, asset} (insert 0x08120114, at most 255); the resolver 0x0811fe7e
 * trims what lies under a newer take; the M7 player crossfades 256 samples
 * at each segment switch (0x08056e34). The track's lane (session +
 * track*276 + 0x5f0c, count +0x5f10; 6-byte entries {asset, slot, open,
 * used}) maps assets to stream slots (64 for the project, 0x08124004).
 * The resolver call (0x081241e4) comes here first: a track whose takes use
 * the clip fields or share a file builds from the takes, each from its start
 * in its file, lap after lap when it loops; takes of one file on one track
 * play through one stream. */
#include "clip_params.h"
#include "loop_params.h"
#include "markers_params.h"
#include "wav_mix.h"
#define SESSION ((uint8_t *)0x300173d0u)
#define GET ((int (*)(void *,unsigned))0x08120235u)
#define PUT ((void (*)(void *,unsigned,int))0x08120265u)
#define SET_ADD ((void (*)(void *,unsigned,int))0x0812028fu)
#define DEF_INT ((void (*)(void *,unsigned,unsigned,const char *,int,int,const char *))0x08134c8du)
#define SEG_INSERT  ((void (*)(uint8_t *,const struct seg *))0x08120115u)
#define SEG_CLEAR   ((void (*)(uint8_t *))0x0811fe73u)
#define SEG_RESOLVE ((void (*)(uint8_t *))0x0811fe7fu)
#define TRACK_BUILD ((void (*)(uint8_t *,const uint16_t *))0x08124031u)
#define T_READ      ((void (*)(uint8_t *,struct transport *))0x08122419u)
#define T_WRITE     ((void (*)(uint8_t *,struct transport *))0x08125441u)
#define PROJECT_NAME ((void (*)(uint8_t *,char *))0x08122459u)
/* first free take (empty name): copies the name, sets the track; 0: full */
#define TAKE_NEW    ((int (*)(uint8_t *,const char *,const uint16_t *,uint32_t *))0x08123219u)
/* stock: drop a take from the lanes (closing its stream), clear it, save
 * assets.xml, tell the UI, build its track again; the file stays */
#define TAKE_DROP   ((void (*)(uint8_t *,const uint32_t *))0x08126195u)
#define NAME_SET    ((void (*)(void *,const char *))0x0810526du)
#define ASSETS_SAVE ((void (*)(uint8_t *))0x08123455u)
#define ASSETS 1024u
#define ASSET(i) (SESSION+0xef8u+(i)*20u)
#define TAKES   (SESSION+0xee8u)           /* take counter 0x165 */
#define LANE(t)   (*(uint8_t **)(SESSION+(t)*276u+0x5f0cu))
#define LANE_N(t) (*(uint16_t *)(SESSION+(t)*276u+0x5f10u))
#define A_TRACK 0x164u
#define A_START 0x166u
#define A_END   0x167u
#define A_TAKE  0x169u
#define A_PLAY  0x16du
/* a track's mixer settings; KNOB sets one as a turn of its knob does */
#define CHANNEL(t) (SESSION+0xc08u+(unsigned)(t)*0x30u)
#define C_LEVEL 4u                         /* 0.001 dB, at most 6000 */
#define C_PAN   0x63u                      /* -1000..1000 */
#define C_MUTE  0x160u
#define C_SOLO  0x161u
#define KNOB ((void (*)(uint8_t *,uint16_t *,unsigned,int,int))0x08124b45u)
#define SELECTED (*(volatile uint16_t *)(SESSION+0x7398u))
#define PLAYING (SESSION[0x7408])
#define RECORDING (SESSION[0x73d7])
#define MS_NOW (*(volatile uint32_t *)0x3001eb3cu)
#define SEG_MAX 255u
struct seg {int64_t start,end,offset;int32_t prio,asset,extra,pad;};
#define SEG_TAKE 0x46410000u              /* extra: the take that made the segment (FADE.md), low 16 bits */
_Static_assert(sizeof(struct seg)==40,"stock segment");
struct transport {int64_t cursor,play_from,in,out;uint8_t play_on,in_on,out_on,pad[5];};

static int same(const char *a,const char *b) {
    unsigned i=0;
    for(;a[i] && a[i]==b[i];i++);
    return a[i]==b[i];
}

/* ---- clip fields ---- */
/* Definitions with their assets.xml keys (from loop_defs, pc_m4.c). */
void clip_defs(void *table) {
    DEF_INT(table,CLIP_ID_OFS,1,"Clip:",0,0x3fffffff,"trackofs");
    DEF_INT(table,CLIP_ID_LOOP,1,"Clip:",0,0x7fffffff,"trackloop");
    DEF_INT(table,CLIP_ID_PHASE,1,"Clip:",0,0x3fffffff,"trackphase");
    DEF_INT(table,CLIP_ID_FADE,1,"Clip:",0,0x3fffffff,"trackfade");
    DEF_INT(table,CLIP_ID_SLIP,1,"Clip:",0,0x3fffffff,"trackslip");
}
/* The defaults of a take set (0x081202b8, type 6; stock 0x081209d4, branched
 * here): the stock five, then the clip fields. Every take gets them, also
 * when a project loads (all 1024 reset with room for 68 before assets.xml
 * is read), so stock saves and reads them. */
void clip_take_defaults(void *set) {
    SET_ADD(set,A_TRACK,0);SET_ADD(set,A_TAKE,0);SET_ADD(set,A_START,0);
    SET_ADD(set,A_END,0);SET_ADD(set,A_PLAY,0);
    SET_ADD(set,CLIP_ID_OFS,0);SET_ADD(set,CLIP_ID_LOOP,0);SET_ADD(set,CLIP_ID_PHASE,0);
    SET_ADD(set,CLIP_ID_FADE,0);SET_ADD(set,CLIP_ID_SLIP,0);
}
__attribute__((naked)) void clip_take_defaults_shim(void) {
    __asm volatile("mov r0,r4\nbl clip_take_defaults\nldr r0,=0x08120539\nbx r0\n.ltorg");  /* r4: set; r5: type */
}
static const char *file_of(unsigned i) {return *(const char *const *)(ASSET(i)+16u);}
static int used(unsigned i) {const char *n=file_of(i);return n && n[0];}
static int same_file(unsigned a,unsigned b) {return used(a) && used(b) && same(file_of(a),file_of(b));}
#define B2 __attribute__((section(".cave2"),noinline))   /* clip4's second area */
#define B3 __attribute__((section(".cave3"),noinline))   /* clip4's third area */
#define B4 __attribute__((section(".cave4"),noinline))   /* clip4's fourth area (step 97) */
static int pointer(unsigned i);
static int32_t loop_of(unsigned i) {return (int32_t)((uint32_t)GET(ASSET(i),CLIP_ID_LOOP)&CLIP_LOOP_LEN);}
static int32_t phase_of(unsigned i) {
    int32_t p=GET(ASSET(i),CLIP_ID_PHASE),len=loop_of(i);
    return len && p>0 ? p%len : 0;
}
/* Where the lap take i starts in began. */
static int32_t lap0(unsigned i) {return GET(ASSET(i),A_START)-phase_of(i);}
/* A take of track t that can play: a file, Play on, ended. */
static int take(unsigned i,unsigned t,int32_t *start,int32_t *end) {
    uint8_t *a=ASSET(i);
    if(!used(i) || (unsigned)GET(a,A_TRACK)!=t || !GET(a,A_PLAY))return 0;
    *start=GET(a,A_START);*end=GET(a,A_END);
    return *end>*start;
}
/* The take that opens the file for track t: one with an open stream on the
 * track if there is one, else the first; clips of one file share it. */
static unsigned file_owner(unsigned i,unsigned t) {
    uint8_t *e=LANE(t);
    for(unsigned k=0;e && k<LANE_N(t);k++) {
        unsigned a=*(uint16_t *)(e+6u*k);
        int32_t s,x;
        if(a<ASSETS && e[6u*k+4u] && take(a,t,&s,&x) && same_file(i,a))return a;
    }
    for(unsigned j=0;j<i;j++) {
        int32_t s,x;
        if(take(j,t,&s,&x) && same_file(i,j))return j;
    }
    return i;
}
/* Track t has a take that needs more than stock: a start in its file, a
 * loop, or a file another take on the track plays. */
static int clipped(unsigned t) {
    for(unsigned i=0;i<ASSETS;i++) {
        int32_t s,e;
        if(!take(i,t,&s,&e))continue;
        if(GET(ASSET(i),CLIP_ID_OFS) || loop_of(i) || file_owner(i,t)!=i)return 1;
    }
    return 0;
}
/* The play list from the clips; segments name the file's owner take. Then
 * the lane entries of the other takes of a shared file are dropped before
 * stock opens streams for them (not open: no stream to free; Play stays). */
static void clip_list(uint8_t *list,unsigned t) {
    SEG_CLEAR(list);
    unsigned n=0;
    for(unsigned i=0;i<ASSETS;i++) {
        int32_t s,e;
        if(!take(i,t,&s,&e))continue;
        int32_t ofs=GET(ASSET(i),CLIP_ID_OFS),len=loop_of(i);
        unsigned own=file_owner(i,t);
        for(int32_t a=s;a<e && n<SEG_MAX;n++) {
            int32_t in=len ? (a-lap0(i))%len : 0,b=len && a+len-in<e ? a+len-in : e;
            struct seg g={a,b,ofs+in,GET(ASSET(i),A_TAKE)&0xfffff,(int32_t)own,(int32_t)(SEG_TAKE|i),0};
            SEG_INSERT(list,&g);
            a=b;
        }
    }
    uint8_t *e=LANE(t);
    unsigned m=LANE_N(t),k=0;
    for(unsigned i=0;e && i<m;i++) {
        uint8_t *x=e+6u*i;
        unsigned asset=*(uint16_t *)x;
        if(asset<ASSETS && !x[4] && file_owner(asset,t)!=asset)continue;   /* shares its owner's stream */
        if(k!=i)for(unsigned b=0;b<6u;b++)e[6u*k+b]=x[b];
        k++;
    }
    if(e)LANE_N(t)=(uint16_t)k;
}
void clip_resolve(uint8_t *list,const uint16_t *track) {
    unsigned t=*track;
    int clip=t<CLIP_TRACKS && clipped(t);
    if(clip)clip_list(list,t);
    SEG_RESOLVE(list);
    /* With clips, keep every lane entry of the track: stock would turn Play
     * off for a take whose stream the list no longer uses (a clip's owner
     * changed). A slot stays until the track is built without it. */
    uint8_t *e=LANE(t);
    for(unsigned i=0;clip && e && i<LANE_N(t);i++)e[6u*i+5u]=1;
}
__attribute__((naked)) void clip_resolve_shim(void) {
    __asm volatile("mov r1,r5\nb clip_resolve");      /* r5: &track (0x08124030) */
}
/* Fades (FADE.md): after stock sends a segment's offset (0x08124030, the
 * call at 0x0812428c, r7 the segment), 0x169 when it lies in its take's fade
 * in, 0x16a when it lies in its fade out (ticks, the distance low, the
 * length high). Nothing more for a take without fades. */
#define M7_SEND ((void (*)(void *,unsigned,unsigned,uint32_t))0x08108785u)
static unsigned seg_take(const struct seg *g,unsigned t) {
    for(int k=0;k<2;k++) {
        uint32_t i=k ? (uint32_t)g->asset : ((uint32_t)g->extra>>16==SEG_TAKE>>16 ? (uint32_t)g->extra&0xffffu : CLIP_NONE);
        int32_t s,e;
        if(i<ASSETS && take(i,t,&s,&e) && g->start>=s && g->end<=e)return i;
    }
    return CLIP_NONE;
}
void clip_fade_send(void *m7,unsigned t,const struct seg *g) {
    unsigned i=seg_take(g,t);
    if(i>=ASSETS)return;
    int32_t f=GET(ASSET(i),CLIP_ID_FADE),in=FADE_IN(f),out=FADE_OUT(f);
    int64_t lead=g->start-GET(ASSET(i),A_START),tail=GET(ASSET(i),A_END)-g->end;
    if(in>FADE_MAX)in=FADE_MAX;
    if(out>FADE_MAX)out=FADE_MAX;
    if(in && lead>=0 && lead<in)M7_SEND(m7,t,0x169u,(uint32_t)lead|(uint32_t)in<<16);
    if(out && tail>=0 && tail<out)M7_SEND(m7,t,0x16au,(uint32_t)tail|(uint32_t)out<<16);
}
__attribute__((naked)) void clip_fade_send_shim(void) {
    __asm volatile(
        "push {r0,r1,r7,lr}\n"
        "ldr ip,=0x08108785\n"                 /* stock's send of the offset */
        "blx ip\n"
        "pop {r0,r1,r2,lr}\n"
        "b clip_fade_send\n"                    /* (m7, track, segment) */
        ".ltorg");
}

/* ---- edits ---- */
/* A bounce being made (File menu, below): the range a..b of the tracks in
 * mask, onto track; group: the last edit when it began; gone: another project. */
struct bounce {struct wav_mix m;uint8_t *view;uint32_t on,gone,group,mask,track,all,shown;int32_t a,b;
    uint32_t rev,src,only;};   /* only: Reverse of take src alone (the clip view's REV), view 0 */   /* rev: File -> Reverse of take src's file (step 56) */
static struct clip_store *store(void) {
    uint32_t b=LOOP_LINE->ui_button;
    if(!b)return 0;
    struct clip_store *s=((struct edit_state *)(b+EDIT_BUTTONS*EDIT_BUTTON_BYTES))->store;
    if(!s || s->magic!=CLIP_MAGIC)return 0;
    char name[256];
    name[0]=0;
    PROJECT_NAME(SESSION,name);
    if(!same(name,s->project)) {                   /* another project: start over */
        unsigned i=0;
        for(;i<sizeof s->project-1u && name[i];i++)s->project[i]=name[i];
        s->project[i]=0;
        s->board_n=0;s->undo_n=0;s->redo_n=0;s->names_n=0;s->mark_on=0;
        for(i=0;i<32u;i++)s->marks[i]=0;
        if(s->bounce)((struct bounce *)s->bounce)->gone=1;
    }
    return s;
}
/* The save in stock's take drop and file delete (0x08126306, 0x081263f4):
 * one edit that drops several takes saved assets.xml once for each, and the
 * screen took no touches meanwhile (a tap on CUT right after UNDO was lost).
 * While an edit runs they wait for the one at its end. */
void clip_save(uint8_t *session) {
    struct clip_store *s=store();
    if(s && s->hold){s->hold=2;return;}
    ASSETS_SAVE(session);
}
static int marked(const struct clip_store *s,unsigned i) {return i<ASSETS && (s->marks[i/32u]>>(i%32u)&1u);}
/* The pool index of a file name; CLIP_NONE when the pool is full. */
static unsigned name_of(struct clip_store *s,const char *n) {
    for(unsigned i=0;i<s->names_n;i++)if(same(s->names[i],n))return i;
    if(s->names_n>=CLIP_NAMES)return CLIP_NONE;
    unsigned i=0;
    for(;i<CLIP_NAME-1u && n[i];i++)s->names[s->names_n][i]=n[i];
    s->names[s->names_n][i]=0;
    return n[i] ? CLIP_NONE : s->names_n++;    /* longer names are not kept */
}
/* Note take i as it is now in UNDO's or REDO's list (made: that it does not
 * exist), for the current edit (group). 0: no room. */
static int note(struct clip_store *s,struct clip_undo *list,uint32_t *count,unsigned i,int made) {
    if(*count>=CLIP_UNDO) {                        /* drop the oldest edit */
        uint32_t g=list[0].group;
        unsigned k=0;
        while(k<*count && list[k].group==g)k++;
        if(k>=*count || g==s->group)return 0;      /* one edit fills it all */
        for(unsigned j=k;j<*count;j++)list[j-k]=list[j];
        *count-=k;
    }
    if(i==CLIP_MARKS) {
        uint8_t *set=loop_transport_set();
        list[(*count)++]=(struct clip_undo){CLIP_MARKS,0,s->group,-1,GET(set,markers_ids[0]),GET(set,markers_ids[1]),
            GET(set,markers_ids[2]),GET(set,markers_ids[3]),(int32_t)*(const int64_t *)(SESSION+0x73e8u),0,0,0,0};
        return 1;
    }
    if(i==CLIP_LEVEL) {                             /* made: the track */
        uint8_t *c=CHANNEL(made);
        list[(*count)++]=(struct clip_undo){CLIP_LEVEL,0,s->group,made,GET(c,C_LEVEL),GET(c,C_PAN),0,0,0,0,0,0,0};
        return 1;
    }
    uint8_t *a=ASSET(i);
    struct clip_undo u={(uint16_t)i,CLIP_NONE,s->group,GET(a,A_TRACK),GET(a,A_START),GET(a,A_END),
        GET(a,A_TAKE),GET(a,A_PLAY),GET(a,CLIP_ID_OFS),GET(a,CLIP_ID_LOOP),GET(a,CLIP_ID_PHASE),GET(a,CLIP_ID_FADE),GET(a,CLIP_ID_SLIP)};
    if(!made && (u.name=(uint16_t)name_of(s,file_of(i)))==CLIP_NONE)return 0;
    list[(*count)++]=u;
    if(u.track>=0 && (unsigned)u.track<CLIP_TRACKS)s->touched|=1u<<u.track;
    return 1;
}
/* Remember take i as it is now, for UNDO of the current edit. */
static int remember(struct clip_store *s,unsigned i,int made) {
    s->redo_n=0;                                   /* something new: nothing to do again */
    return note(s,s->undo,&s->undo_n,i,made);
}
/* A recording just made: an edit of its own, whose UNDO turns its takes off
 * (files and takes stay) and whose REDO turns them on. */
B3 static void rec_flush(struct clip_store *s) {
    if(!s->rec)return;
    s->rec=0;s->group++;
    for(unsigned i=0;i<ASSETS;i++)
        if(used(i) && !(s->active[i/32u]>>(i%32u)&1u) && GET(ASSET(i),A_PLAY) && !pointer(i) && remember(s,i,0))
            s->undo[s->undo_n-1u].play=0;
}
/* From the main loop: stock makes the takes as it starts to record, so the
 * ones before are noted all the time it does not. */
B3 static void rec_tick(struct clip_store *s) {
    uint32_t now=MS_NOW;
    if(RECORDING){s->rec=1;return;}
    if(s->rec==1u){s->rec=2;s->rec_time=now;}
    if(s->rec && now-s->rec_time<500u)return;      /* stock finishes the takes */
    if(s->rec && store())rec_flush(s);
    if(now-s->rec_last<100u)return;
    s->rec_last=now;
    for(unsigned i=0;i<ASSETS;i++) {
        uint32_t m=1u<<(i%32u);
        if(used(i) && GET(ASSET(i),A_PLAY))s->active[i/32u]|=m;else s->active[i/32u]&=~m;
    }
}
static void fields(unsigned i,int32_t start,int32_t end,int32_t ofs,int32_t loop,int32_t phase) {
    uint8_t *a=ASSET(i);
    PUT(a,A_START,start);PUT(a,A_END,end);PUT(a,CLIP_ID_OFS,ofs);PUT(a,CLIP_ID_LOOP,loop);PUT(a,CLIP_ID_PHASE,phase);
}
/* A new take on track t playing file name from ofs; CLIP_NONE if none free. */
static unsigned make(struct clip_store *s,const char *name,unsigned t,int32_t take_no,
                     int32_t start,int32_t end,int32_t ofs,int32_t loop,int32_t phase) {
    uint16_t tr=(uint16_t)t;
    uint32_t i=CLIP_NONE;
    if(end<=start || !TAKE_NEW(SESSION,name,&tr,&i) || i>=ASSETS)return CLIP_NONE;
    uint8_t *a=ASSET(i);
    PUT(a,A_TAKE,take_no);PUT(a,A_PLAY,1);PUT(a,CLIP_ID_FADE,0);PUT(a,CLIP_ID_SLIP,0);
    fields(i,start,end,ofs,(int32_t)CLIP_POINTER|loop,phase);
    if(!pointer(i) || !remember(s,i,1)) {          /* a clip field did not hold, or no room to undo it */
        TAKE_DROP(SESSION,&i);
        return CLIP_NONE;
    }
    s->touched|=1u<<t;
    return i;
}
static int pointer(unsigned i) {return i<ASSETS && used(i) && (GET(ASSET(i),CLIP_ID_LOOP)&(int32_t)CLIP_POINTER);}
/* An edit never changes a recorded take: it goes inactive (Play off) and a
 * clip with all of it takes its place, which the edit then changes. Turning
 * the take on again brings back what the edit took out. Returns the clip;
 * CLIP_NONE if none could be made. */
static unsigned to_clip(struct clip_store *s,unsigned i) {
    if(pointer(i))return i;
    if(!remember(s,i,0))return CLIP_NONE;
    uint8_t *a=ASSET(i);
    const char *name=s->names[s->undo[s->undo_n-1u].name];
    unsigned j=make(s,name,(unsigned)GET(a,A_TRACK),GET(a,A_TAKE),GET(a,A_START),GET(a,A_END),
                    GET(a,CLIP_ID_OFS),loop_of(i),phase_of(i));
    if(j!=CLIP_NONE){PUT(a,A_PLAY,0);PUT(ASSET(j),CLIP_ID_FADE,GET(a,CLIP_ID_FADE));PUT(ASSET(j),CLIP_ID_SLIP,GET(a,CLIP_ID_SLIP));}
    return j;
}
/* Where take i plays its file at position p (inside the take). */
static int32_t file_at(unsigned i,int32_t p) {
    int32_t s=lap0(i),len=loop_of(i);
    return GET(ASSET(i),CLIP_ID_OFS)+(len ? (p-s)%len : p-s);
}
/* The clip fields of the part p..e of take i: a loop that starts in the
 * middle of a lap, or, when it does not reach the next lap, a plain part. */
struct part {int32_t ofs,loop,phase;};
static struct part part_of(unsigned i,int32_t p,int32_t e) {
    int32_t len=loop_of(i),in=len ? (p-lap0(i))%len : 0;
    if(len && e-p>len-in)return (struct part){GET(ASSET(i),CLIP_ID_OFS),len,in};
    return (struct part){file_at(i,p),0,0};
}
/* The newest take of track t heard at p; -1 if none. *until: where it stops
 * being heard (its end or lap, or a newer take starting). */
static int heard_at(unsigned t,int32_t p,int32_t *until) {
    int best=-1,bt=-1;
    for(unsigned i=0;i<ASSETS;i++) {
        int32_t s,e;
        if(!take(i,t,&s,&e) || p<s || p>=e)continue;
        int n=GET(ASSET(i),A_TAKE)&0xfffff;
        if(n>bt){bt=n;best=(int)i;}
    }
    int32_t u=0x3fffffff;
    for(unsigned i=0;i<ASSETS;i++) {
        int32_t s,e;
        if(!take(i,t,&s,&e) || e<=p)continue;
        if(s>p && s<u && (best<0 || (GET(ASSET(i),A_TAKE)&0xfffff)>bt))u=s;   /* newer on top, or the next one */
    }
    if(best>=0) {
        int32_t e=GET(ASSET(best),A_END),len=loop_of((unsigned)best);
        if(e<u)u=e;
        if(len) {
            int32_t lap=p+len-(p-lap0((unsigned)best))%len;
            if(lap<u)u=lap;
        }
    }
    *until=u;
    return best;
}
/* The clipboard: what track t plays between a and b. Laps of a looping
 * clip that start on a lap stay one looping piece. */
static int copy_add(struct clip_store *s,unsigned t,int32_t a,int32_t b) {
    for(int32_t p=a;p<b;) {
        int32_t u;
        int i=heard_at(t,p,&u);
        if(u>b)u=b;
        if(i<0){p=u;continue;}
        if(loop_of((unsigned)i)) {                  /* as far as it is heard */
            int32_t e=GET(ASSET(i),A_END),q=p;
            while(q<e && q<b) {
                int32_t v;
                if(heard_at(t,q,&v)!=i)break;
                q=v<b ? v : b;
            }
            u=q;
        }
        unsigned name=name_of(s,file_of((unsigned)i));
        if(name==CLIP_NONE || s->board_n>=CLIP_BOARD)return 0;
        struct clip_piece *x=s->board_n ? &s->board[s->board_n-1u] : 0;
        struct part y=part_of((unsigned)i,p,u);
        int32_t f=GET(ASSET(i),CLIP_ID_FADE),fi=FADE_IN(f),fo=FADE_OUT(f),st,e;   /* step 65: its take's fades where they reach it */
        take((unsigned)i,t,&st,&e);
        int32_t li=p-st,lo=e-u;
        if(li<0)li=0;
        if(lo<0)lo=0;
        if(li>=fi)fi=li=0;
        if(lo>=fo)fo=lo=0;
        f=FADE_PACK(fi,fo);
        int32_t lead=FADE_PACK(li,lo);
        if(x && x->track==t && !y.loop && !x->loop && x->name==name && x->at+x->len==p-a && x->ofs+x->len==y.ofs && !f && !x->fade && x->slip==GET(ASSET(i),CLIP_ID_SLIP))x->len+=u-p;
        else s->board[s->board_n++]=(struct clip_piece){p-a,u-p,y.ofs,y.loop,y.phase,(uint16_t)name,(uint16_t)t,f,lead,GET(ASSET(i),CLIP_ID_SLIP)};
        p=u;
    }
    return 1;
}
/* CUT: takes of track t lose a..b; a recorded take goes inactive and its
 * clip is cut (to_clip). A clip across it splits in two, a clip inside goes. A part after b keeps its place in the file (and its laps:
 * a part lap first, then the rest looping). 0: no room, the caller takes it back.
 * under: only takes with a lower number (what a take covers). */
static int cut_under(struct clip_store *s,unsigned t,int32_t a,int32_t b,int32_t under) {
    for(unsigned i=0;i<ASSETS;i++) {
        int32_t st,e;
        if(!take(i,t,&st,&e) || e<=a || st>=b || (GET(ASSET(i),A_TAKE)&0xfffff)>=under)continue;
        if(!pointer(i)) {
            if(st>=a && e<=b) {                      /* all of it: the take goes inactive */
                if(!remember(s,i,0))return 0;
                PUT(ASSET(i),A_PLAY,0);
                continue;
            }
            unsigned j=to_clip(s,i);                 /* the clip made from it comes later */
            if(j==CLIP_NONE)return 0;
            if(j>i)continue;
            i=j;                                     /* in a lower slot: cut it now */
        }
        if(!remember(s,i,0))return 0;
        int32_t no=GET(ASSET(i),A_TAKE);
        const char *name=s->names[s->undo[s->undo_n-1u].name];
        if(e>b) {                                   /* the part after b */
            struct part y=part_of(i,b,e);
            if(st<a) {
                if(make(s,name,t,no,b,e,y.ofs,y.loop,y.phase)==CLIP_NONE)return 0;
                PUT(ASSET(i),A_END,a);
            } else fields(i,b,e,y.ofs,(int32_t)CLIP_POINTER|y.loop,y.phase);
        } else if(st<a)PUT(ASSET(i),A_END,a);       /* the part before a */
        else {
            uint32_t k=i;
            TAKE_DROP(SESSION,&k);                  /* all of it */
        }
    }
    return 1;
}
static int cut(struct clip_store *s,unsigned t,int32_t a,int32_t b) {return cut_under(s,t,a,b,0x100000);}
/* SPLIT: the take heard at p becomes two there (the part after it as in
 * CUT), so they sound as before. 0: nothing is heard there, or p is already
 * an edge; -1: no room. */
B4 static int split_take(struct clip_store *s,unsigned t,unsigned i,int32_t p) {
    i=to_clip(s,i);
    if(i==CLIP_NONE || !remember(s,i,0))return -1;
    const char *name=s->names[s->undo[s->undo_n-1u].name];
    int32_t e=GET(ASSET(i),A_END);
    struct part y=part_of(i,p,e);
    unsigned j=make(s,name,t,GET(ASSET(i),A_TAKE),p,e,y.ofs,y.loop,y.phase);
    if(j==CLIP_NONE)return -1;
    int32_t f=GET(ASSET(i),CLIP_ID_FADE);   /* the fade in stays on the first part, the fade out goes with the second */
    PUT(ASSET(j),CLIP_ID_FADE,FADE_PACK(0,FADE_OUT(f)));
    PUT(ASSET(i),CLIP_ID_FADE,FADE_PACK(FADE_IN(f),0));
    PUT(ASSET(j),CLIP_ID_SLIP,GET(ASSET(i),CLIP_ID_SLIP));
    PUT(ASSET(i),A_END,p);
    return 1;
}
static int split(struct clip_store *s,unsigned t,int32_t p) {
    int32_t u;
    int h=heard_at(t,p,&u);
    return h<0 || GET(ASSET(h),A_START)>=p ? 0 : split_take(s,t,(unsigned)h,p);
}
/* PASTE at p: one new take per piece, all with the next take number, so
 * they play on top: on track t, or what ALL copied on the tracks it came
 * from. 0: no room. */
B4 static int paste(struct clip_store *s,unsigned t,int32_t p) {
    int32_t no=GET(TAKES,0x165);
    PUT(TAKES,0x165,no+1);
    for(unsigned k=0;k<s->board_n;k++) {
        const struct clip_piece *x=&s->board[k];
        unsigned j=make(s,s->names[x->name],s->board_all ? x->track : t,no,p+x->at,p+x->at+x->len,x->ofs,x->loop,x->phase);
        if(j==CLIP_NONE)return 0;
        int32_t fi=FADE_IN(x->lead)!=0 ? 0 : FADE_IN(x->fade),fo=FADE_OUT(x->lead)!=0 ? 0 : FADE_OUT(x->fade);   /* step 60: the fades it starts / ends with */
        if(fi>x->len)fi=x->len;
        if(fo>x->len)fo=x->len;
        if(fi || fo)PUT(ASSET(j),CLIP_ID_FADE,FADE_PACK(fi,fo));
        PUT(ASSET(j),CLIP_ID_SLIP,x->slip);
    }
    return 1;
}
/* The markers (two in each of m) and START. */
B3 static void marks_put(const int32_t *m,int32_t from) {
    uint8_t *set=loop_transport_set();
    for(unsigned k=0;k<4u;k++)PUT(set,markers_ids[k],m[k]);
    struct transport t;
    uint8_t *p=(uint8_t *)&t;
    for(unsigned i=0;i<sizeof t;i++)p[i]=0;
    T_READ(SESSION,&t);
    if(t.play_from!=from){t.play_from=from;T_WRITE(SESSION,&t);}
}
B3 static void level_put(unsigned t,int32_t level,int32_t pan) {
    uint16_t cell=(uint16_t)t;
    KNOB(SESSION,&cell,C_LEVEL,level,0);
    KNOB(SESSION,&cell,C_PAN,pan,0);
}
/* RIPL with ALL: the markers and START go with the takes. Those from b on move
 * by `by`; after a CUT the markers between a and b go and START there goes to a. */
B3 static int marks_shift(struct clip_store *s,int32_t a,int32_t b,int32_t by) {
    uint8_t *set=loop_transport_set();
    if(!set)return 1;
    if(!remember(s,CLIP_MARKS,0))return 0;
    int32_t m[4],seen[MARKERS_MAX],from=(int32_t)*(const int64_t *)(SESSION+0x73e8u);
    unsigned n=0;
    m[0]=m[1]=m[2]=m[3]=0;
    for(unsigned k=0;k<MARKERS_MAX;k++) {
        int32_t f=GET(set,markers_ids[k/2u])>>(k&1u ? 15 : 0)&(int32_t)MARKERS_FIELD,t=(f-1)*MARKERS_BEAT;
        if(!f || (t>a && t<b))continue;
        if(t>=b)f=(t+by+MARKERS_BEAT/2)/MARKERS_BEAT+1;
        unsigned j=0;
        while(j<n && seen[j]!=f)j++;
        if(j<n || f>(int32_t)MARKERS_FIELD)continue;  /* two in one place: one */
        seen[n]=f;
        m[n/2u]|=f<<(n&1u ? 15 : 0);
        n++;
    }
    if(from>=b)from+=by;else if(from>a)from=a;
    marks_put(m,from);
    return 1;
}
/* RIPL: the takes of track t that start at or after `from` move by `by`
 * (recordings too: only their place). Their number; -1: no room. */
B3 static int shift(struct clip_store *s,unsigned t,int32_t from,int32_t by) {
    int n=0;
    for(unsigned i=0;i<ASSETS;i++) {
        int32_t st,e;
        if(!take(i,t,&st,&e) || st<from)continue;
        if(e+by>0x3ff00000 || !remember(s,i,0))return -1;
        PUT(ASSET(i),A_START,st+by);PUT(ASSET(i),A_END,e+by);
        n++;
    }
    return n;
}
/* UNDO (back) and REDO: the takes of the last edit in the one list as they
 * were, newest change first; as they are now goes to the other one. Without
 * keep (an edit that found no room) there is nothing to do again. */
B3 static int undo(struct clip_store *s,int back,int keep) {
    struct clip_undo *from=back ? s->undo : s->redo,*to=back ? s->redo : s->undo;
    uint32_t *fn=back ? &s->undo_n : &s->redo_n,*tn=back ? &s->redo_n : &s->undo_n;
    if(!*fn)return 0;
    uint32_t g=from[*fn-1u].group;
    for(unsigned k=*fn;keep && k && from[k-1u].group==g;k--) {
        const struct clip_undo *u=&from[k-1u];
        unsigned i=u->asset,j=k;
        while(j<*fn && from[j].asset!=i)j++;
        if(j<*fn || (i>=ASSETS && i<CLIP_LEVEL))continue;   /* noted already */
        if(!note(s,to,tn,i,i==CLIP_LEVEL ? (int)u->track : i<ASSETS && !used(i))){*tn=0;keep=0;break;}
    }
    while(*fn && from[*fn-1u].group==g) {
        struct clip_undo *u=&from[--*fn];
        uint32_t i=u->asset;
        if(i==CLIP_MARKS) {
            const int32_t m[4]={u->start,u->end,u->take,u->play};
            marks_put(m,u->ofs);
            continue;
        }
        if(i==CLIP_LEVEL){level_put((unsigned)u->track,u->start,u->end);continue;}
        if(u->track>=0 && (unsigned)u->track<CLIP_TRACKS)s->touched|=1u<<u->track;
        if(i<ASSETS && used(i) && (unsigned)GET(ASSET(i),A_TRACK)<CLIP_TRACKS)s->touched|=1u<<GET(ASSET(i),A_TRACK);
        if(u->name==CLIP_NONE) {                   /* it did not exist */
            if(i<ASSETS && used(i))TAKE_DROP(SESSION,&i);
            continue;
        }
        if(i<ASSETS && used(i) && same(file_of(i),s->names[u->name]))goto put;   /* still there */
        if(!back && i<ASSETS && used(i)) {           /* what UNDO put there: the edit gave its place to this one */
            TAKE_DROP(SESSION,&i);
            if(keep)note(s,to,tn,i,1);
        }
        if(i>=ASSETS || used(i)) {
            uint16_t tr=(uint16_t)u->track;           /* its place was taken: a new one */
            if(!TAKE_NEW(SESSION,s->names[u->name],&tr,&i) || i>=ASSETS)continue;
            for(unsigned k=0;k<*fn;k++)if(from[k].asset==u->asset)from[k].asset=(uint16_t)i;   /* it is there for the edits before too */
            if(keep)note(s,to,tn,i,1);
        } else {
            NAME_SET(ASSET(i)+16u,s->names[u->name]);
        }
    put:
        PUT(ASSET(i),A_TRACK,u->track);PUT(ASSET(i),A_TAKE,u->take);PUT(ASSET(i),A_PLAY,u->play);
        fields(i,u->start,u->end,u->ofs,u->loop,u->phase);
        PUT(ASSET(i),CLIP_ID_FADE,u->fade);PUT(ASSET(i),CLIP_ID_SLIP,u->slip);
    }
    return 1;
}
/* Something to copy or cut on track t between a and b. */
static int any(unsigned t,int32_t a,int32_t b) {
    for(unsigned i=0;i<ASSETS;i++) {
        int32_t s,e;
        if(take(i,t,&s,&e) && s<b && e>a)return 1;
    }
    return 0;
}
/* The EDIT page's edits (edit_page_m4.c), with the transport stopped: on the
 * selected track, or with ALL on every track, as one edit for UNDO. 1:
 * something changed, 0: nothing to do, -1: no room (takes, clipboard or
 * UNDO), and then the takes are as before on every track. */
int clip_button(unsigned which,struct clip_copy *unused) {
    (void)unused;
    if(PLAYING || RECORDING)return 0;
    struct clip_store *s=store();
    if(!s)return 0;
    unsigned t=SELECTED;
    struct transport tr;
    uint8_t *p=(uint8_t *)&tr;
    for(unsigned i=0;i<sizeof tr;i++)p[i]=0;
    T_READ(SESSION,&tr);
    int32_t a=tr.in<0 ? 0 : tr.in>0x3fffffff ? 0x3fffffff : (int32_t)tr.in;
    int32_t b=tr.out<0 ? 0 : tr.out>0x3fffffff ? 0x3fffffff : (int32_t)tr.out;
    int32_t at=tr.cursor<0 ? 0 : tr.cursor>0x3fffffff ? 0x3fffffff : (int32_t)tr.cursor;
    rec_flush(s);
    s->touched=0;
    s->group++;
    s->hold=1;                                      /* one save, at the end */
    int done=0,full=0;
    uint32_t mask=s->all ? (1u<<CLIP_TRACKS)-1u : t<CLIP_TRACKS ? 1u<<t : 0u;
    if(which==CLIP_B_UNDO || which==CLIP_B_REDO)done=undo(s,which==CLIP_B_UNDO,1);
    else if(which==CLIP_B_PASTE) {
        if(s->board_n && mask) {
            if(s->ripl) {                           /* room first: all that lies over the place is split there */
                if(s->board_all)mask=(1u<<CLIP_TRACKS)-1u;
                for(unsigned k=0;k<CLIP_TRACKS && !full;k++) {
                    int32_t st,e;
                    for(unsigned i=0;mask>>k&1u && i<ASSETS && !full;i++)
                        if(take(i,k,&st,&e) && st<at && e>at)full=split_take(s,k,i,at)<0;
                    if(mask>>k&1u && !full)full=shift(s,k,at,s->board_len)<0;
                }
                if(!full && s->all)full=!marks_shift(s,at,at,s->board_len);
            }
            done=1;
            if(!full)full=!paste(s,t,at);
        }
    } else if(which==CLIP_B_SPLIT) {
        for(unsigned k=0;k<CLIP_TRACKS && !full;k++) {
            int r=mask>>k&1u ? split(s,k,at) : 0;
            if(r<0)full=1;
            else done|=r;
        }
    } else {
        unsigned k=0;
        while(k<CLIP_TRACKS && !(mask>>k&1u && any(k,a,b)))k++;
        /* an empty range changes nothing, and the clipboard stays */
        int found=k<CLIP_TRACKS;
        if(b<=a || (!found && (which==CLIP_B_COPY || !s->ripl))){s->hold=0;return 0;}
        if(found){s->board_n=0;s->board_all=s->all;s->board_len=b-a;}
        for(k=0;k<CLIP_TRACKS && found;k++)
            if(mask>>k&1u && !copy_add(s,k,a,b)){s->board_n=0;s->hold=0;return -1;}
        if(which==CLIP_B_COPY){s->hold=0;return s->board_n!=0;}
        done=found;
        for(k=0;k<CLIP_TRACKS && !full;k++) {
            if(!(mask>>k&1u))continue;
            full=!cut(s,k,a,b);
            int r=s->ripl && !full ? shift(s,k,b,a-b) : 0;   /* close the gap (or the empty bars) */
            if(r<0)full=1;else if(r)done=1;
        }
        if(done && !full && s->ripl && s->all)full=!marks_shift(s,a,b,a-b);
    }
    if(full) {                                      /* as it was, on every track */
        if(s->undo_n && s->undo[s->undo_n-1u].group==s->group)undo(s,1,0);
        done=-1;
    }
    for(unsigned k=0;k<CLIP_TRACKS;k++)
        if(s->touched>>k&1u) {
            uint16_t x=(uint16_t)k;
            TRACK_BUILD(SESSION,&x);
        }
    int due=s->hold==2u;
    s->hold=0;
    if(done || due) {
        SESSION[0x73a1]=1;                          /* project changed */
        ASSETS_SAVE(SESSION);                       /* as stock after a take */
    }
    return done;
}

/* ---- the takes on the EDIT timeline (edit_timeline_under) ----
 * Stock drew up to 64 boxes, each a fill with a frame in the upper screen
 * layer, so the frames of takes under others showed through. Here the
 * oldest is drawn first and a newer one covers what it covers in the sound.
 * Every other lap is darker, with a black line between (every k-th lap when
 * closer than 4 px). The take just left in the clip view is cyan a moment.
 * Grey while the track is muted. */
#define FILL ((void (*)(const int *,unsigned,void *))0x0813647fu)
B2 static void box(void *surface,int x,int y,int w,int h,unsigned color) {
    int r[4]={x,y,w,h};
    if(w>0 && h>0)FILL(r,color,surface);
}
/* The takes on the screen, oldest first (only: of one track, else -1). */
B2 static unsigned boxes_of(struct clip_store *s,const struct tl_geo *g,int only) {
    float px=(float)g->width/(float)g->span;
    unsigned n=0;
    for(unsigned i=0;i<ASSETS;i++) {
        uint8_t *a=ASSET(i);
        if(!used(i) || !GET(a,A_PLAY))continue;
        int32_t st=GET(a,A_START),e=GET(a,A_END),t=GET(a,A_TRACK);
        if(t<0 || (only<0 ? t>=g->rows : t!=only) || t>=(int32_t)CLIP_TRACKS || e<=st || e<=g->start || st>=g->start+g->span)continue;
        struct clip_box b={GET(a,A_TAKE)&0xfffff,(uint16_t)i,
            (int16_t)(st<=g->start ? g->x0 : g->x0+(int)((float)(st-g->start)*px)),
            (int16_t)(e>=g->start+g->span ? g->x0+g->width : g->x0+(int)((float)(e-g->start)*px)),(uint16_t)t};
        unsigned k=n++;
        for(;k && s->boxes[k-1u].no>b.no;k--)s->boxes[k]=s->boxes[k-1u];
        s->boxes[k]=b;
    }
    return n;
}
/* The laps of a looping take from st to e: every other one dark, a black line
 * between (several in one when closer than 4 px). */
B2 static void laps(void *surface,const struct tl_geo *g,int32_t st,int32_t e,int32_t len,int y,int h) {
    if(!len || e-st<=len)return;
    float px=(float)g->width/(float)g->span;
    int32_t step=((int32_t)(4.0f/((float)len*px))+1)*len,last=g->start+g->span;
    int dark=1;
    for(int32_t p=st+step;p<e && p<last;p+=step,dark^=1) {
        int32_t to=p+step<e ? p+step : e;
        if(to<=g->start)continue;
        int xa=p<=g->start ? g->x0 : g->x0+(int)((float)(p-g->start)*px),xb=to>=last ? g->x0+g->width : g->x0+(int)((float)(to-g->start)*px);
        if(dark)box(surface,xa,y+1,xb-xa-(to==e && e<=last),h-2,25u);
        if(p>g->start)box(surface,xa,y,1,h,14u);
    }
}
B3 static void fade_lines(void *surface,const struct tl_geo *g,int32_t st,int32_t e,int32_t f,int y,int h,int xl,int xr);
/* step 100: take i is being recorded (a stock recording slot, session+0x5f00
 * + k*276: [0] on, +8 its take). Not drawn as a clip then: stock makes it at
 * Record, over the punch range before anything is written; the timeline
 * draws what is recorded in red instead. */
B4 static int recording_take(unsigned i) {
    if(!SESSION[0x73d7])return 0;
    for(unsigned k=0;k<19u;k++) {
        const uint8_t *sl=SESSION+0x5f00u+k*276u;
        if(sl[0] && *(const uint16_t *)(sl+8)==i)return 1;
    }
    return 0;
}
B2 void clip_paint(void *surface,const struct tl_geo *g,uint32_t muted) {
    struct clip_store *s=store();
    if(!s)return;
    unsigned n=boxes_of(s,g,-1);
    int32_t u;                                   /* what B opens: the take at the cursor on the selected track */
    int cur=SELECTED<CLIP_TRACKS ? heard_at(SELECTED,(int32_t)*(const int64_t *)(SESSION+0x73e0u),&u) : -1;
    for(unsigned k=0;k<n;k++) {
        const struct clip_box *b=&s->boxes[k];
        if(recording_take(b->i))continue;
        uint8_t *a=ASSET(b->i);
        int32_t st=GET(a,A_START),e=GET(a,A_END),len=loop_of(b->i);
        int y=g->top-(b->t+1)*(g->row_h+2),w=b->b-b->a,mute=(int)(muted>>b->t&1u),me=(int)b->i==cur;
        int l=st>=g->start,q=e<=g->start+g->span;    /* an end off the screen has no edge */
        box(surface,b->a,y,w<1 ? 1 : w,g->row_h,me ? 5u : mute ? 9u : 4u);
        box(surface,b->a+l,y+1,w-l-q,g->row_h-2,me ? 26u : mute ? 16u : 1u);
        laps(surface,g,st-phase_of(b->i),e,len,y,g->row_h);
        int32_t f=GET(a,CLIP_ID_FADE);
        if(f)fade_lines(surface,g,st,e,f,y,g->row_h,b->a,b->b);   /* step 66: the fades on the timeline too, inside its box */
        if(l) {                                  /* where it starts: a gap, then a thick line */
            box(surface,b->a,y,1,g->row_h,14u);
            if(w>3)box(surface,b->a+1,y,w>6 ? 2 : 1,g->row_h,me ? 5u : mute ? 9u : 4u);
        }
    }
}

static char *b_time(char *p,int32_t t) {
    int32_t bar=t/3840+1,beat=t%3840/960+1;
    char d[8];unsigned n=0;
    do{d[n++]=(char)('0'+bar%10);bar/=10;}while(bar && n<7u);
    while(n)*p++=d[--n];
    *p++=':';*p++=(char)('0'+beat);
    return p;
}
static char *put_number(char *p,unsigned v) {
    char d[8];unsigned m=0;
    do{d[m++]=(char)('0'+v%10u);v/=10u;}while(v && m<7u);
    while(m)*p++=d[--m];
    *p=0;
    return p;
}

/* ---- the clip view (EDIT page 3, edit_page_m4.c) ----
 * One take on the selected track, large, with its neighbours; the four knobs
 * are drawn where the real ones sit (0 upper left, 1 lower left, 2 upper
 * right, 3 lower right):
 *   set 0: START | END      set 1: MOVE | SOUND (where in the file it starts)
 *          REPEAT| ZOOM              -  | ZOOM
 * Stopped only. A recorded take is not changed: its clip is (to_clip). One
 * UNDO per turn of a knob. A take that grows over a newer one goes on top of
 * it; the other is whole under it and comes back when this one shrinks. When
 * the take is left (CV_CLOSE, CV_NEXT) what it has newly covered is cut away
 * (settle), in the last turn's UNDO. */
#define CV_BAR 3840
#define CV_BEAT 960
#define CV_ZOOMS 25u                  /* 256 bars, then steps of 3/4 and 2/3, down to 1/16 note */
#define CV_FITS  0xffu                 /* zoom: the level the take fits in, found by cv_fit */
static int32_t cv_span(unsigned z) {
    int32_t span=(256*CV_BAR)>>(z/2u);
    return z&1u ? span/4*3 : span;
}
#define CV_SAVE_MS 700u
#define CV_LIT_MS 400u                 /* MOVE's arrow lights this long after a turn */
enum {E_START,E_REPEAT,E_END,E_ZOOM,E_MOVE,E_SOUND,E_FIN,E_FOUT,E_NONE};
/* Step 64: two groups (A, or a touch, picks one), knobs 0 upper left,
 * 1 lower left, 2 upper right, 3 lower right. FADE IN, FADE OUT: FADE.md.
 * The third field is buttons only (edit4): < >, REV, SOLO, SNAP. */
static const uint8_t cv_map[CV_GROUPS][4]={{E_START,E_REPEAT,E_END,E_ZOOM},{E_MOVE,E_SOUND,E_FIN,E_FOUT}};
static struct edit_state *es_of(void) {
    uint32_t b=LOOP_LINE->ui_button;
    return b ? (struct edit_state *)(b+EDIT_BUTTONS*EDIT_BUTTON_BYTES) : 0;
}
B3 static int cv_rev(struct clip_view *v,int want);
B3 static int cv_fade(struct clip_view *v,unsigned what,int32_t d);
static int rev_name(const char *n);
/* edit4's redraw of the EDIT page (it links after clip4). */
static void edit_redraw(void) {
    struct edit_state *es=es_of();
    if(es && es->redraw)((void (*)(void))es->redraw)();
}
static int32_t cv_grid(void) {
    static const int16_t grid[SNAP_COUNT]={15,240,480,960,3840};   /* Off: 1/64 */
    void *set=loop_transport_set();
    unsigned v=set ? (unsigned)GET(set,SNAP_ID) : SNAP_BAR;
    return grid[v<SNAP_COUNT ? v : SNAP_BAR];
}
/* The next grid line before or after t (t may be before 0: a count-in). */
static int32_t on_grid(int32_t t,int32_t g,int dir) {
    int32_t r=t/g*g;
    if(r>t)r-=g;
    return dir<0 ? (r<t ? r : r-g) : r+g;
}
/* The same, but not as far as `end`: when the grid is too coarse for what is
 * left (a clip of a bar, SNAP Bar) the step is halved until it fits. */
B2 static int32_t within(int32_t t,int32_t g,int dir,int32_t end) {
    int32_t to=on_grid(t,g,dir);
    while(g>15 && (dir>0 ? to>=end : to<=end)){g/=2;to=on_grid(t,g,dir);}
    return to;
}
/* Step 55: away from `end` the step that within() took towards it, so that
 * a turn back lands where it came from: the coarsest of g, g/2, g/4 .. on
 * which t lies; t on none of them (a point not on the grid): g. */
B2 static int32_t away(int32_t t,int32_t g,int dir) {
    int32_t h=g;
    while(h>30 && t%h)h/=2;
    return on_grid(t,t%h ? g : h,dir);
}
/* How long the file of take i is, from the takes that play it as recorded
 * (or made by To WAV); 0: not known. */
B2 static int32_t file_len(unsigned i) {
    int32_t n=0;
    for(unsigned j=0;j<ASSETS;j++) {
        if(!same_file(i,j) || pointer(j))continue;
        int32_t l=loop_of(j);
        if(!l)l=GET(ASSET(j),A_END)-GET(ASSET(j),A_START);
        l+=GET(ASSET(j),CLIP_ID_OFS);
        if(l>n)n=l;
    }
    return n;
}
/* What the timeline shows of it. */
/* Where END of take i is: the end of its first lap when it repeats. */
static int32_t first_end(unsigned i) {
    int32_t st=GET(ASSET(i),A_START),e=GET(ASSET(i),A_END),len=loop_of(i);
    if(len && st+len-phase_of(i)<e)e=st+len-phase_of(i);
    return e;
}
B2 static void cv_fit(struct clip_view *v,int force) {
    int32_t st=GET(ASSET(v->clip),A_START),e=GET(ASSET(v->clip),A_END),wide=e-st+(e-st)/4;
    v->pos=st;
    if(st<0)st=0;
    if(v->zoom>=CV_ZOOMS) {                      /* opened: as close as it all fits */
        unsigned z=0;
        while(z+1u<CV_ZOOMS && cv_span(z+1u)>=wide)z++;
        v->zoom=z;force=1;
    }
    int32_t span=cv_span(v->zoom),from,a,b;
    if(span>=wide){a=st;b=e;}                    /* all of it, in the middle */
    else{a=b=v->end ? first_end(v->clip) : st;}   /* the end turned last */
    if(!force && span==v->span && a>=v->start+span/16 && b<=v->start+span-span/16)return;
    from=a/2+b/2-span/2;
    from=from<0 ? 0 : from/(span/16)*(span/16);
    v->start=from;v->span=span;
}
/* The take shown is still there; else the one heard at its place. */
B2 static int cv_find(struct clip_view *v) {
    int32_t a,b;
    if(v->clip<ASSETS && take(v->clip,SELECTED,&a,&b))return 1;
    int i=heard_at(SELECTED,v->pos,&a);
    if(i<0)return 0;
    v->clip=(uint32_t)i;
    return 1;
}
/* Take i of track t had ost..oe: on top of the newer takes it has grown
 * over. Those that lay on it before stay on it. */
B2 static void lift(struct clip_store *s,unsigned t,unsigned i,int32_t ost,int32_t oe) {
    int32_t no=GET(ASSET(i),A_TAKE)&0xfffff,st=GET(ASSET(i),A_START),e=GET(ASSET(i),A_END),top=GET(TAKES,0x165),a,b;
    int need=0;
    for(unsigned j=0;j<ASSETS;j++) {
        if(j==i || !take(j,t,&a,&b))continue;
        int32_t n=GET(ASSET(j),A_TAKE)&0xfffff;
        if(n>=top)top=n+1;
        if(n>=no && a<e && b>st && !(a<oe && b>ost))need=1;
    }
    if(!need)return;
    int32_t next=top,last=no;
    PUT(ASSET(i),A_TAKE,next++);
    for(;;) {
        int32_t m=top;
        for(unsigned j=0;j<ASSETS;j++) {
            if(j==i || !take(j,t,&a,&b) || a>=oe || b<=ost)continue;
            int32_t n=GET(ASSET(j),A_TAKE)&0xfffff;
            if(n>last && n<m)m=n;
        }
        if(m>=top)break;
        for(unsigned j=0;j<ASSETS;j++)
            if(j!=i && take(j,t,&a,&b) && a<oe && b>ost && (GET(ASSET(j),A_TAKE)&0xfffff)==m && remember(s,j,0))PUT(ASSET(j),A_TAKE,next);
        next++;last=m;
    }
    PUT(TAKES,0x165,next);
}
/* Where in its file a clip starts when its sound lies where it was recorded
 * (the recorded take of the same file), -1 without that take. */
/* d steps of one value. 1: changed, 0: not, -1: the transport runs. */
B2 static int cv_edit(struct clip_view *v,unsigned what,int32_t d) {
    if(PLAYING || RECORDING)return -1;
    struct clip_store *s=store();
    if(!s || !d)return 0;
    unsigned i=v->clip,t=SELECTED;
    uint8_t *a=ASSET(i);
    const int32_t st0=GET(a,A_START),e0=GET(a,A_END),ofs0=GET(a,CLIP_ID_OFS),len0=loop_of(i),ph0=phase_of(i),g=cv_grid(),file=file_len(i);
    int32_t st=st0,e=e0,ofs=ofs0,len=len0,ph=ph0,laps=1,moved=0;
    int dir=d>0 ? 1 : -1;
    if(len && (what==E_START || what==E_END)) {  /* START..END is the first lap, the one that repeats */
        ofs+=ph;len-=ph;ph=0;
        if(len>e-st)len=e-st;
        laps=(e-st+len-1)/len;
    }
    for(int32_t n=d>0 ? d : -d;n;n--) {
        if(what==E_REPEAT) {
            if(!len)len=e-st;
            int32_t laps=(e-st+len-1)/len+dir;
            if(laps<1 || laps>999)break;
            e=st+laps*len;
        } else if(what==E_MOVE) {
            int32_t to=on_grid(st,g,dir);
            if(to<0)to=0;
            if(dir<0 && to>st)break;
            e+=to-st;st=to;
        } else if(what==E_END && len) {
            int32_t to=dir<0 ? within(st+len,g,dir,st) : away(st+len,g,dir);
            if(file && ofs+(to-st)>file)to=st+file-ofs;
            if(to<=st || (dir>0 && to<=st+len))break;
            len=to-st;e=st+laps*len;
        } else if(what==E_END) {
            int32_t to=dir<0 ? within(e,g,dir,st) : away(e,g,dir);
            if(!len && file && ofs+(to-st)>file)to=st+file-ofs;   /* to the end of the recording */
            if(to<=st || (dir>0 && to<=e))break;
            e=to;
        } else if(what==E_SOUND) {
            /* the take stays in its file: one using all of it has nowhere to go */
            int32_t to=on_grid(ofs,g,dir),most=file ? file-(len ? len : e-st) : 0x3fffffff;
            int32_t home=ofs0-SLIP_VAL(GET(a,CLIP_ID_SLIP));   /* step 97: SLIP 0, the sound as recorded in the clip */
            if(d==CV_HOME){if(home==ofs)break;to=home;dir=home>ofs ? 1 : -1;}
            else if(dir>0 ? ofs<home && to>home : ofs>home && to<home)to=home;
            if(to>most)to=most;
            if(to<0)to=0;
            if(dir>0 ? to<=ofs : to>=ofs)break;
            ofs=to;
        } else {                                 /* START: the sound stays where it is */
            int32_t last=len ? st+len : e,to=dir>0 ? within(st,g,dir,last) : away(st,g,dir);
            if(to<0)to=0;
            if(to<st-ofs)to=st-ofs;              /* to the start of the recording */
            if(to>=last || (dir<0 ? to>=st : to<=st))break;
            ofs+=to-st;
            if(len){len-=to-st;e=to+laps*len;}   /* the lap ends where it did */
            st=to;
        }
        if(e>0x3ff00000)return 0;
        moved=1;
    }
    if(!moved || (st==st0 && e==e0 && ofs==ofs0 && len==len0 && ph==ph0))return 0;
    uint32_t now=MS_NOW;
    s->touched=0;
    int fresh=v->knob!=what || now-v->time>1500u || v->group!=s->group || !s->undo_n;
    if(fresh)s->group++;
    if(!pointer(i)) {                            /* a recorded take: its clip changes */
        i=to_clip(s,i);
        if(i==CLIP_NONE)return 0;
        v->clip=i;
    } else if(fresh && !remember(s,i,0))return 0;
    v->knob=what;v->time=now;v->group=s->group;
    if(!v->changed){v->changed=1;v->was_a=st0;v->was_b=e0;}
    fields(i,st,e,ofs,(int32_t)CLIP_POINTER|len,ph);
    if(what==E_SOUND)PUT(ASSET(i),CLIP_ID_SLIP,SLIP_PACK(SLIP_VAL(GET(ASSET(i),CLIP_ID_SLIP))+ofs-ofs0));
    lift(s,t,i,st0,e0);
    uint16_t tr=(uint16_t)t;
    TRACK_BUILD(SESSION,&tr);
    SESSION[0x73a1]=1;
    v->save=now|1u;                              /* clip_tick saves when the knob rests */
    if(what!=E_REPEAT)v->end=what==E_END;
    cv_fit(v,0);
    return 1;
}
/* What the take shown has grown over since it was opened: cut away under it,
 * so that nothing lies hidden there. What it lay on before stays. */
B2 static void settle(struct clip_view *v) {
    struct clip_store *s=store();
    if(!s || !v->changed || PLAYING || RECORDING)return;
    v->changed=0;
    uint32_t t=SELECTED;
    int32_t a,b,no=GET(ASSET(v->clip),A_TAKE)&0xfffff;
    if(!take(v->clip,t,&a,&b))return;
    s->touched=0;s->hold=1;
    if(v->group!=s->group)s->group++;
    int32_t m=b<v->was_a ? b : v->was_a;
    if(a<m)cut_under(s,t,a,m,no);
    m=a>v->was_b ? a : v->was_b;
    if(m<b)cut_under(s,t,m,b,no);
    s->hold=0;
    if(!s->touched)return;
    uint16_t tr=(uint16_t)t;
    TRACK_BUILD(SESSION,&tr);
    SESSION[0x73a1]=1;
    v->save=MS_NOW|1u;
}
/* The cursor to p, stopped. */
B2 static void cursor_to(int32_t p) {
    if(PLAYING || RECORDING)return;
    struct transport t;
    uint8_t *c=(uint8_t *)&t;
    for(unsigned k=0;k<sizeof t;k++)c[k]=0;
    T_READ(SESSION,&t);
    t.cursor=p<0 ? 0 : p;
    T_WRITE(SESSION,&t);
}
/* The next place after p (dir > 0) or the last before it where what is heard
 * on the selected track changes: an edge that shows, or a lap. -1: none. */
B2 int32_t clip_edge(int32_t p,int dir) {
    unsigned t=SELECTED;
    int32_t u,best=-1,no=-1;
    if(t>=CLIP_TRACKS)return -1;
    if(dir>0){heard_at(t,p,&u);return u<0x3fffffff ? u : -1;}
    int i=heard_at(t,--p,&u);
    if(i>=0) {
        int32_t st=GET(ASSET(i),A_START),len=loop_of((unsigned)i);
        best=len ? p-(p-lap0((unsigned)i))%len : st;
        if(best<st)best=st;
        no=GET(ASSET(i),A_TAKE)&0xfffff;
    }
    for(unsigned k=0;k<ASSETS;k++) {
        int32_t st,e;
        if(take(k,t,&st,&e) && e<=p && e>best && (GET(ASSET(k),A_TAKE)&0xfffff)>no)best=e;
    }
    return best;
}
/* <->: IN and OUT on the exact edges of take i; there already: no range. */
B2 static int range_button(unsigned i) {
    struct transport t;
    uint8_t *p=(uint8_t *)&t;
    for(unsigned k=0;k<sizeof t;k++)p[k]=0;
    T_READ(SESSION,&t);
    int32_t a=GET(ASSET(i),A_START),b=GET(ASSET(i),A_END);
    if(a<0)a=0;                                  /* a count-in starts before 0 */
    if(t.in==a && t.out==b)a=b=0;
    t.in=a;t.out=b;
    T_WRITE(SESSION,&t);
    return 1;
}
/* At tick d on the selected track, OPEN: the take heard; RANGE: above, with
 * it. NEXT: the take before or after the one shown, and the cursor to it
 * (stopped); FIT: after UNDO or a new range; CLOSE: the
 * view is left, the cursor goes to the take unless it is in it; PICK: the
 * take heard at d instead; KNOB+k: d steps. 1: shown or
 * changed, 0: no take or no change, -1: stop first. */
B2 int clip_view_op(struct clip_view *v,unsigned op,int32_t d) {
    int32_t a,b;
    if(!store())return 0;
    if(op==CV_OPEN || op==CV_RANGE) {
        int i=SELECTED<CLIP_TRACKS ? heard_at(SELECTED,d,&a) : -1;
        if(i<0)return 0;
        if(op==CV_RANGE)return range_button((unsigned)i);
        v->clip=(uint32_t)i;
        v->set=v->end=v->changed=0;v->zoom=CV_FITS;v->knob=99;
        cv_fit(v,1);
        return 1;
    }
    if(!cv_find(v))return 0;
    if(op==CV_PICK) {                            /* the one heard at d, the view stays */
        int i=heard_at(SELECTED,d,&a);
        if(i<0 || (uint32_t)i==v->clip)return 0;
        settle(v);
        v->clip=(uint32_t)i;v->pos=GET(ASSET(i),A_START);v->knob=99;
        return 1;
    }
    if(op==CV_FIT)v->changed=0;                  /* UNDO: what it was over stays */
    if(op==CV_CLOSE) {
        settle(v);
        a=GET(ASSET(v->clip),A_START);b=GET(ASSET(v->clip),A_END);
        const int64_t c=*(const int64_t *)(SESSION+0x73e0u);
        if(c<a || c>=b)cursor_to(a);
        return 1;
    }
    if(op==CV_NEXT) {
        settle(v);
        int best=-1;int32_t bs=0,s0=GET(ASSET(v->clip),A_START);
        for(unsigned i=0;i<ASSETS;i++) {
            if(i==v->clip || !take(i,SELECTED,&a,&b))continue;
            /* takes that start together follow each other by slot */
            int after=a!=s0 ? a>s0 : i>v->clip;
            if(after!=(d>0))continue;
            if(best<0 || (d>0 ? a<bs : a>=bs)){best=(int)i;bs=a;}
        }
        if(best<0)return 0;
        v->clip=(uint32_t)best;v->zoom=CV_FITS;v->knob=99;
        cursor_to(bs);                           /* B and <-> mean this one then */
    }
    if(op==CV_SOLO) {                            /* step 60: the track's own solo, as the mixer's SOLO */
        if(SELECTED>=CLIP_TRACKS)return 0;
        uint16_t tr=SELECTED;
        int on=GET(CHANNEL(tr),C_SOLO)!=0,want=d ? d>0 : !on;
        if(want!=on){KNOB(SESSION,&tr,C_SOLO,want,0);SESSION[0x73a1]=1;}
        return 1;
    }
    if(op==CV_REV)return cv_rev(v,d ? d>0 : 2);
    if(op>=CV_KNOB) {
        unsigned what=cv_map[v->set%CV_GROUPS][(op-CV_KNOB)&3u];
        struct edit_state *es=es_of();
        if(what==E_NONE || !d)return 1;          /* a knob with nothing on it; a tap */
        if(what==E_MOVE && es){es->move_ms=MS_NOW|1u;es->move_dir=d>0 ? 1 : -1;}
        if(what==E_FIN || what==E_FOUT)return cv_fade(v,what,d);
        if(what!=E_ZOOM)return cv_edit(v,what,d);
        int z=(int)v->zoom+(d>0 ? -1 : 1);       /* tested on the box: this way turns as the timeline zoom does */
        if(z<0 || z>=(int)CV_ZOOMS)return 0;
        v->zoom=(uint32_t)z;
    }
    cv_fit(v,1);
    return 1;
}
B2 static void cv_pos(char *p,int32_t t) {
    if(t<0)t=0;
    p=b_time(p,t);
    *p++=':';*p++=(char)('1'+t%CV_BEAT/240);   /* step 67: the sixteenth always */
    *p=0;
}
B2 static void cv_len(char *p,int32_t t) {
    const char *u=" BAR";
    int32_t n=t/CV_BAR;
    if(t%CV_BAR){n=t/CV_BEAT;u=" BEAT";}
    if(t%CV_BEAT){n=t/240;u="/16";}
    p=put_number(p,(unsigned)n);
    while(*u)*p++=*u++;
    if(n!=1 && t%CV_BEAT==0)*p++='S';
    *p=0;
}
/* Stock's small knob (TRACK page, 0x0812808c with +0x3c9 clear), drawn as
 * it does about the middle cx, cy of its cell: the bitmap (28 x 24,
 * 0x0814b3d4, 4 bytes a row, first bit left) from cy + 18 down at cx - 14,
 * and the pointer a line about cx, cy + 4 from 4 to 14 px out at
 * (1-f)*3pi/2 - pi/4; in the knob colour (theme entry 34, knob_theme.h). */
#define KNOB_BITS ((const uint8_t *)0x0814b3d4u)
#define KNOB_COS  ((float (*)(float))0x081426f1u)
#define KNOB_SIN  ((float (*)(float))0x08142c45u)
void theme_knob_pixel(uint8_t *surface,unsigned x,unsigned y,unsigned index);   /* cm4 (knob_theme.h), --defsym */
B3 static void cv_knob(void *surface,int cx,int cy,float f,float mark) {
    for(int r=0;r<24;r++)
        for(int b=0;b<28;b++)
            if(KNOB_BITS[r*4+(b>>3)]&(0x80>>(b&7)))theme_knob_pixel(surface,(unsigned)(cx-14+b),(unsigned)(cy+18-r),15u);
    float a=(1.f-f)*4.712389f-.7853982f,c=KNOB_COS(a),sn=KNOB_SIN(a);
    int x0=cx+(int)(4.f*c),y0=cy+4+(int)(4.f*sn),x1=cx+(int)(14.f*c),y1=cy+4+(int)(14.f*sn);
    int dx=x1-x0,dy=y1-y0,n=dx<0 ? -dx : dx,m=dy<0 ? -dy : dy;
    if(m>n)n=m;
    for(int i=0;i<=n;i++)theme_knob_pixel(surface,(unsigned)(x0+(n ? (dx*i+(dx<0 ? -n : n)/2)/n : 0)),(unsigned)(y0+(n ? (dy*i+(dy<0 ? -n : n)/2)/n : 0)),15u);
    if(mark<0.f)return;                          /* step 82: SLIP's own place, a yellow line at the edge */
    a=(1.f-mark)*4.712389f-.7853982f;c=KNOB_COS(a);sn=KNOB_SIN(a);
    for(int i=10;i<16;i++)box(surface,cx+(int)((float)i*c),cy+4+(int)((float)i*sn),2,2,20u);
}
/* Stock's frame and 8 px text, as its TRACK page draws them: the outline
 * of a rectangle (0x081363f0), and a knob label (0x0813fe9e, centred: the
 * text's width from 0x08136780, a quarter of it left of the middle; drawn
 * by 0x08136e8c in its colour 3). */
#define STOCK_FRAME ((void (*)(const int *,unsigned,void *))0x081363f1u)
#define STOCK_TEXT_W ((int (*)(const char *))0x08136781u)
#define STOCK_TEXT ((void (*)(const char *,const int *,unsigned,void *))0x08136e8du)
B3 static void stock_text(void *surface,int cx,int y,const char *t) {
    int w=STOCK_TEXT_W(t);
    int r[4]={cx-(w<0 ? w+3 : w)/4,y,CV_CELL,8};
    STOCK_TEXT(t,r,3u,surface);
}
/* The take and its neighbours in the timeline, then the knobs under it. */
B2 void clip_view_paint(void *surface,const struct tl_geo *g,struct clip_view *v,clip_text text) {
    struct clip_store *s=store();
    {   /* step 64: stock's panel colour (0x08138658), not black; step 66: not over the button field (stock
         * buttons, drawn by the view, not again when only the timeline is) */
        int bx=v->kx+(v->kw-(int)CV_COLS*CV_CELL)/2+4*CV_CELL,be=bx+2*CV_CELL;
        box(surface,v->kx,v->ky,bx-v->kx,v->kh,2u);
        box(surface,be,v->ky,v->kx+v->kw-be,v->kh,2u);
    }
    if(!s || !cv_find(v)){text(surface,v->kx+100,v->ky+v->kh/2,"NO CLIP",2,9u);return;}
    float px=(float)g->width/(float)g->span;
    int y=g->bottom+17,h=g->top-y-12;
    unsigned n=boxes_of(s,g,(int)SELECTED);
    uint8_t *a=ASSET(v->clip);
    int32_t st=GET(a,A_START),e=GET(a,A_END),len=loop_of(v->clip),ofs=GET(a,CLIP_ID_OFS);
    for(unsigned k=0;k<2u*n;k++) {                 /* the others, then this one over them */
        const struct clip_box *b=&s->boxes[k%n];
        if((b->i==v->clip)!=(k>=n))continue;
        int me=b->i==v->clip,w=b->b-b->a;
        box(surface,b->a,y,w<1 ? 1 : w,h,me ? 5u : 9u);
        box(surface,b->a+1,y+1,w-2,h-2,me ? 26u : 16u);
        if(!me)continue;
        laps(surface,g,st-phase_of(v->clip),e,len,y,h);
    }
    /* its outline, over what covers it; the ends as thick lines */
    {
        int32_t last=g->start+g->span;
        int xa=st<=g->start ? g->x0 : g->x0+(int)((float)(st-g->start)*px);
        int xb=e>=last ? g->x0+g->width : g->x0+(int)((float)(e-g->start)*px);
        if(st<last && e>g->start) {
            box(surface,xa,y,xb-xa,1,15u);box(surface,xa,y+h-1,xb-xa,1,15u);
            if(st>=g->start)box(surface,xa,y-3,2,h+6,15u);
            if(e<=last)box(surface,xb-2,y-3,2,h+6,15u);
        }
    }
    fade_lines(surface,g,st,e,GET(a,CLIP_ID_FADE),y,h,g->x0,g->x0+g->width);
    int32_t file=file_len(v->clip);
    /* step 56: its file as a strip along the bottom of the take: all of
     * the recording dim, the part that plays (the first lap) yellow. SOUND
     * slides the file under the take, so the strip shows which part is
     * heard. */
    {
        int32_t last=g->start+g->span,f0=st-ofs,f1=f0+(file ? file : ofs+(e-st)),p1=len && st+len<e ? st+len : e;
        int32_t a0=f0<g->start ? g->start : f0,a1=f1>last ? last : f1;
        if(a1>a0) {
            int xa=g->x0+(int)((float)(a0-g->start)*px),xb=g->x0+(int)((float)(a1-g->start)*px);
            box(surface,xa,y+2,xb-xa<1 ? 1 : xb-xa,4,9u);
        }
        a0=st<g->start ? g->start : st;a1=p1>last ? last : p1;
        if(a1>a0) {
            int xa=g->x0+(int)((float)(a0-g->start)*px),xb=g->x0+(int)((float)(a1-g->start)*px);
            box(surface,xa,y+2,xb-xa<1 ? 1 : xb-xa,4,20u);
        }
    }
    static const char names[E_NONE][9]={"START","REPEAT","END","ZOOM","MOVE","SLIP","FADE IN","FADE OUT"};
    /* as stock's TRACK page: columns of two knobs, 48 px apart (CV_CELL),
     * in the middle under the timeline, two groups of two columns, then
     * the buttons' two columns (stock buttons, edit4); stock's frame round
     * the group the encoders turn (A, or a touch, moves it). Each knob shows
     * its value over it and its name under it. The touch and drag come from
     * stock knob widgets on the same cells that draw nothing
     * (edit_page_m4.c). MOVE: two arrows, the one turned lit. */
    struct edit_state *es=es_of();
    int x0=v->kx+(v->kw-(int)CV_COLS*CV_CELL)/2,ch=v->kh/2;
    {                                            /* stock's frame (0x0813f4c2): colour 4, 2 px, inwards */
        int r[4]={x0+(int)(v->set%CV_GROUPS)*2*CV_CELL,v->ky+1,2*CV_CELL,v->kh-2};
        STOCK_FRAME(r,4u,surface);
        r[0]++;r[1]++;r[2]-=2;r[3]-=2;
        STOCK_FRAME(r,4u,surface);
    }
    for(unsigned q=0;q<CLIP_KNOBS;q++) {
        unsigned grp=q>>2,k=q&3u,what=cv_map[grp][k];
        if(what==E_NONE)continue;
        int col=(int)(grp*2u+(k>>1)),cx=x0+col*CV_CELL+CV_CELL/2,cy=v->ky+(k&1u ? 0 : ch)+ch/2-3;   /* 3 px down: the value clear of the frame */
        char t[16];
        t[0]=0;
        int32_t val=0,of=1;
        if(what==E_START || what==E_MOVE || what==E_END) {
            int32_t p=what==E_END ? first_end(v->clip) : st;
            cv_pos(t,p);
            /* step 81: where in the recording: its start left, its end right */
            val=ofs+phase_of(v->clip)+(what==E_END ? p-st : 0);
            of=file ? file : ofs+phase_of(v->clip)+first_end(v->clip)-st;
        } else if(what==E_REPEAT) {
            val=len && e>st ? (e-st+len-1)/len : 1;
            t[0]='X';put_number(t+1,(unsigned)val);val--;of=15;
        } else if(what==E_ZOOM) {
            val=(int32_t)(CV_ZOOMS-1u-v->zoom);of=(int32_t)CV_ZOOMS-1;
            cv_len(t,g->span);
        } else if(what==E_FIN || what==E_FOUT) {
            int32_t f=GET(a,CLIP_ID_FADE);
            val=what==E_FIN ? FADE_IN(f) : FADE_OUT(f);of=e-st<FADE_MAX ? e-st : FADE_MAX;
            if(val)cv_len(t,val);else{t[0]='O';t[1]='F';t[2]='F';t[3]=0;}
        } else {                                 /* step 97: SLIP, 0 in the middle: +/- how far it moved the sound */
            int32_t sl=SLIP_VAL(GET(a,CLIP_ID_SLIP)),hi=sl+(file ? file-(len ? len : e-st)-ofs : 0),r=sl-ofs<0 ? ofs-sl : sl-ofs;
            if(hi>r)r=hi;
            if(r<CV_BAR)r=CV_BAR;
            if(!sl){t[0]='0';t[1]=0;}else{t[0]=sl<0 ? '-' : '+';cv_len(t+1,sl<0 ? -sl : sl);}
            val=sl+r;of=2*r;
        }
        if(what==E_MOVE) {                       /* two arrows; the one turned lights a moment */
            int lit=es && es->move_ms && MS_NOW-es->move_ms<CV_LIT_MS ? es->move_dir : 0;
            for(int side=-1;side<=1;side+=2) {
                unsigned c=lit==side ? 15u : 9u;
                for(int i=0;i<8;i++)            /* a triangle, its point outwards */
                    box(surface,side<0 ? cx-14+i : cx+13-i,cy+4-i,1,2*i+1,c);
            }
        } else {
            val=val<0 ? 0 : val>of ? of : val;
            float f=of>0 ? (float)val/(float)of : 0.f;
            cv_knob(surface,cx,cy,what==E_FOUT ? 1.f-f : f,-1.f);   /* step 69: FADE OUT turns as the knob does (OFF right, longer to the left) */
        }
        stock_text(surface,cx,cy-16,names[what]);   /* the name under it, as stock's knob label */
        stock_text(surface,cx,cy+19,t);             /* the value over it */
    }
}

/* ---- B page (Edit Configuration, stock list builder 0x081293ac) ----
 * Stock lists per track a header row, then a row per take: name (col 0,
 * 0x081233b0), "ACTIVE" when Play is on (col 2), rows 4 px (between
 * tracks) and 20 px high; columns: 0 track name (on the first row of the track),
 * 1 take name, 2 ACTIVE. Here a row per file on the track, under its real
 * name, by start time; the clips of a file are edited on the timeline, not
 * listed. The row's take is the recorded one when the file has it. Column
 * 2: how many takes play the file ("2 CLIPS"), or UNUSED. */
#define B_TAKES    ((void (*)(uint8_t *,const uint16_t *,uint8_t *))0x08121f4du)
#define B_NAME     ((int (*)(uint8_t *,const uint32_t *,char *))0x081233b1u)
#define B_HEIGHT   ((void (*)(uint8_t *,int,int))0x0813f951u)
/* How many takes play the file of take i, on any track. */
static unsigned plays(unsigned i) {
    unsigned n=0;
    for(unsigned j=0;j<ASSETS;j++)if(same_file(i,j) && GET(ASSET(j),A_PLAY))n++;
    return n;
}
/* The track's takes: indices at +32, count at +0x220. */
void b_takes(uint8_t *session,const uint16_t *track,uint8_t *out) {
    B_TAKES(session,track,out);
    uint16_t *x=(uint16_t *)(out+32),*count=(uint16_t *)(out+0x220u);
    unsigned n=0,m=*count>256u ? 256u : *count;
    for(unsigned k=0;k<m;k++) {                 /* insertion sort, stable */
        uint16_t v=x[k];
        unsigned j=0;
        while(v<ASSETS && j<n && !same_file(x[j],v))j++;
        if(v<ASSETS && j<n) {                    /* the file has a row */
            if(!pointer(x[j]) || pointer(v))continue;
            for(n--;j<n;j++)x[j]=x[j+1u];         /* the recorded take instead */
        }
        int32_t sv=v<ASSETS ? GET(ASSET(v),A_START) : 0;
        j=n++;
        for(;j && x[j-1u]<ASSETS && GET(ASSET(x[j-1u]),A_START)>sv;j--)x[j]=x[j-1u];
        x[j]=v;
    }
    *count=(uint16_t)n;
}
/* The name column (1): "* " when marked, "start-end", "x<laps>" for a looping
 * take, then the name without .wav. */
int b_name(uint8_t *session,const uint32_t *asset,char *buf) {
    int r=B_NAME(session,asset,buf);
    struct clip_store *s=store();
    unsigned n=0;
    if(!r || !s || !marked(s,*asset))return r;
    while(n<200u && buf[n])n++;
    for(buf[n+2u]=0;n;n--)buf[n+1u]=buf[n-1u];
    buf[0]='*';buf[1]=' ';
    return r;
}
/* Text colours of a take row (stock: 3, white). 0x0813f950, which steps
 * 2-36 took for the colour, sets the row's height. */
#define B_OFF      9                   /* grey: does not play */
#define B_MARKED   20                  /* yellow: marked */
#define B_HEARD    5                   /* step 64: cyan, as the highlighted clip on the timeline: heard now */
#define B_VIEW_TABLE 0x1a38u           /* the list in the B view */
#define B_VIEW_STALE 0x1a30u           /* set: the view builds its list again */
/* At the row height call of the list build. Cells: table+0x11c, 272 bytes
 * each, in row order; count +0x8c13c; row +50, text colour +143. */
void b_color(uint8_t *table,int row,int height) {
    struct clip_store *s=store();
    if(s){s->b_view=(uint32_t)(table-B_VIEW_TABLE);s->b_page=SESSION[0x739a];}
    B_HEIGHT(table,row,height);
    unsigned n=*(uint32_t *)(table+0x90154u),color=3;
    char uses[16];                               /* column 2, in place of ACTIVE */
    uses[0]=0;
    const int32_t *rows=(const int32_t *)(table+0x8c154u),*takes=(const int32_t *)(table+0x8e154u);
    for(unsigned k=0;k<n && k<2048u;k++) {
        if(rows[k]!=row)continue;
        int32_t i=takes[k];
        if(i>=0 && (unsigned)i<ASSETS && used((unsigned)i)) {
            unsigned tr=(unsigned)GET(ASSET(i),A_TRACK),on=plays((unsigned)i);
            unsigned h=s && tr<CLIP_TRACKS ? s->b_heard[tr] : CLIP_NONE;
            char *p=uses;
            if(!on)color=B_OFF;
            if(on && h<ASSETS && same_file((unsigned)i,h))color=B_HEARD;
            if(s && marked(s,(unsigned)i))color=B_MARKED;
            if(on){p=put_number(p,on);*p++=' ';*p++='C';*p++='L';*p++='I';*p++='P';if(on>1u)*p++='S';}
            else {const char *w="UNUSED";while(*w)*p++=*w++;}
            *p=0;
        }
        break;
    }
    unsigned cells=*(uint32_t *)(table+0x8c13cu),lo=0,hi=cells>2048u ? 2048u : cells;
    cells=hi;
    while(lo<hi) {                               /* the row's first cell: a row between tracks has none */
        unsigned m=(lo+hi)/2u;
        if(*(int16_t *)(table+0x11cu+m*272u+50u)<row)lo=m+1u;else hi=m;
    }
    for(;lo<cells && *(int16_t *)(table+0x11cu+lo*272u+50u)==row;lo++) {
        uint8_t *cell=table+0x11cu+lo*272u;
        if(uses[0] && *(uint16_t *)(cell+52u)==2u)for(unsigned k=0;k<sizeof uses;k++)cell[109u+k]=(uint8_t)uses[k];
        if(color!=3u)cell[143u]=(uint8_t)color;
    }
}
B3 static void bounce_tick(struct clip_store *s);
/* From the M4 main loop (pc_m4.c): while the B page shows, 10 times a second
 * the take heard on each track; when one changes, the list is built again
 * (stock rebuild flag), which colours it. */
/* Step 60: the clip view's REV and SOLO are stock buttons (edit4 makes
 * and places them): on when the clip plays its reversed file / the track is
 * soloed; REV shows how far while that file is made. Stock's state call only
 * redraws a change. */
#define BUTTON_TEXT  ((void (*)(uint8_t *,const char *))0x0813820du)
#define BUTTON_STATE ((void (*)(uint8_t *,unsigned))0x08138221u)
B3 static void cv_buttons(struct edit_state *es) {
    uint8_t *base=(uint8_t *)es-EDIT_BUTTONS*EDIT_BUTTON_BYTES;
    struct clip_store *s=store();
    int rev=s && cv_find(&es->cv) && rev_name(file_of(es->cv.clip));
    BUTTON_STATE(base+EB_REV*EDIT_BUTTON_BYTES,(unsigned)rev);
    BUTTON_STATE(base+EB_SOLO*EDIT_BUTTON_BYTES,SELECTED<CLIP_TRACKS && GET(CHANNEL(SELECTED),C_SOLO));
    struct bounce *x=s ? (struct bounce *)s->bounce : 0;
    uint32_t want=x && x->on && x->only ? 1u+(x->shown<=100u ? x->shown : 0u) : 0u;
    if(want==es->rev_shown)return;
    es->rev_shown=want;
    char t[8];
    if(want){char *p=put_number(t,want-1u);*p++='%';*p=0;}
    else{t[0]='R';t[1]='E';t[2]='V';t[3]=0;}
    BUTTON_TEXT(base+EB_REV*EDIT_BUTTON_BYTES,t);
}
void clip_tick(void) {
    uint32_t b=LOOP_LINE->ui_button;
    if(!b)return;
    struct edit_state *es=(struct edit_state *)(b+EDIT_BUTTONS*EDIT_BUTTON_BYTES);
    struct clip_store *s=es->store;
    if(s && s->magic==CLIP_MAGIC){rec_tick(s);bounce_tick(s);}
    if(s && s->magic==CLIP_MAGIC && es->cv.save && (int32_t)(MS_NOW-es->cv.save)>(int32_t)CV_SAVE_MS && !PLAYING && !RECORDING) {
        es->cv.save=0;                           /* the clip view: its knob rests */
        ASSETS_SAVE(SESSION);
    }
    if(es->move_ms && MS_NOW-es->move_ms>=CV_LIT_MS){es->move_ms=0;edit_redraw();}   /* MOVE's arrow goes dark */
    if(es->page==3u && SESSION[0x739a]==29u)cv_buttons(es);
    if(!s || s->magic!=CLIP_MAGIC || !s->b_view || SESSION[0x739a]!=s->b_page)return;
    uint32_t now=MS_NOW;
    if(now-s->b_last<100u)return;
    s->b_last=now;
    int64_t p=PLAYING ? *(volatile int64_t *)(*(uint8_t **)0x3000a894u+0x78b0u) : *(const int64_t *)(SESSION+0x73e0u);   /* stopped: the cursor */
    int32_t pos=p<0 ? 0 : p>0x3fffffff ? 0x3fffffff : (int32_t)p;
    int changed=0;
    for(unsigned t=0;t<CLIP_TRACKS;t++) {
        int32_t u;
        int i=heard_at(t,pos,&u);
        uint16_t h=i<0 ? (uint16_t)CLIP_NONE : (uint16_t)i;
        if(h!=s->b_heard[t]){s->b_heard[t]=h;changed=1;}
    }
    if(changed)((uint8_t *)s->b_view)[B_VIEW_STALE]=1;
}

/* ---- B page events (stock vtable slot 0x0814b544, notify 0x08129a08) ----
 * Every knob moves the list selection, as stock; the selected take is at
 * view+0x1a2c. Takes are changed on EDIT, not here. */
#define B_STOCK_NOTIFY ((int (*)(uint8_t *,const uint8_t *))0x08129a09u)
#define B_SELECTED 0x1a2cu
#define B_FILE     0x16bcu
#define B_LAYOUT_EV 212u
#define ALLOC        ((uint8_t *(*)(unsigned,unsigned))0x08103129u)
#define BUTTON_TEXT  ((void (*)(uint8_t *,const char *))0x0813820du)
static int b_selected(uint8_t *view) {
    int32_t i=*(const int32_t *)(view+B_SELECTED);
    return i>=0 && (uint32_t)i<ASSETS && used((unsigned)i) ? i : -1;
}
/* The File button shows the number of marked rows while marking: "* 3". */
/* The files marked (a row marks its take). */
static unsigned mark_count(const struct clip_store *s) {
    unsigned n=0;
    for(unsigned i=0;i<ASSETS;i++) {
        if(!marked(s,i) || !used(i))continue;
        unsigned j=0;
        while(j<i && !(marked(s,j) && same_file(i,j)))j++;
        n+=j==i;
    }
    return n;
}
/* Every take of a marked file marked too, on any track; a file a take
 * plays is not marked any more. 1: there was one. */
static unsigned marks_files(struct clip_store *s) {
    unsigned busy=0;
    for(unsigned i=0;i<ASSETS;i++) {
        if(!marked(s,i) || !used(i))continue;
        int on=plays(i)!=0;
        busy+=(unsigned)on;
        for(unsigned j=0;j<ASSETS;j++) {
            if(!same_file(i,j))continue;
            if(on)s->marks[j/32u]&=~(1u<<(j%32u));else s->marks[j/32u]|=1u<<(j%32u);
        }
    }
    return busy;
}
static void mark_show(uint8_t *view,const struct clip_store *s) {
    char t[12];
    t[0]='*';t[1]=' ';t[2]=0;
    if(s->mark_on)put_number(t+2,mark_count(s));
    BUTTON_TEXT(view+B_FILE,s->mark_on ? t : "File");
}
int b_notify(uint8_t *view,const uint8_t *ev) {
    unsigned type=*(const uint16_t *)ev;
    struct clip_store *s=store();
    if(s)s->mark_knob=type==50u;                 /* the selection moves by a knob: no mark */
    int r=B_STOCK_NOTIFY(view,ev);
    if(s)s->mark_knob=0;
    if(s && type==B_LAYOUT_EV)mark_show(view,s);
    return r;
}

/* ---- B page File menu (stock: Add 17, Remove 0x12a, Rename 0x129, Delete
 * 0x128, added with 0x0813dd90; picks reach the event handler 0x08129790,
 * vtable slot 0x0814b540, as event 2 with the id at +12) ----
 * After Delete: "Mark" (below), "Clean" and "Bounce" (Bounce sel). */
#define MENU_ADD     ((void (*)(void *,const char *,unsigned,int))0x0813dd91u)
#define MENU_SHOW    ((void (*)(void *,int))0x0813dc67u)
#define PANEL_SHOW   ((void (*)(void *,int))0x08138221u)
#define B_STOCK_EVENT ((int (*)(uint8_t *,const uint8_t *))0x08129791u)
#define B_MENU_REMOVE 0x12au
#define B_MENU_DELETE 0x128u
#define B_MENU_MARK  0x12bu
#define B_DELETE_YES 301u              /* the Delete question answered */
#define B_DIALOG_CLOSE 293u            /* the question box closed without Yes */
enum {INFO_NONE,INFO_NOTICE,INFO_REMOVE,INFO_DELETE};
#define B_ROW_EV     326u              /* a row selected: its take at +16 */
#define DIALOG_TEXT  ((void (*)(uint8_t *,const char *))0x081386f9u)
#define B_MENU_CLEAN 0x1b3u
#define B_MENU_FLAT  0x1b5u
#define B_MENU_REV   0x1b4u   /* ours, as Clean and Bounce sel: the event handler takes it before stock */
static void marks_clear(struct clip_store *s);
B2 static void drop_marked(struct clip_store *s,int del);
B2 void b_menu(void *menu,const char *label,unsigned id,int c) {
    MENU_ADD(menu,label,id,c);
    MENU_ADD(menu,"Mark",B_MENU_MARK,c);
    MENU_ADD(menu,"Clean",B_MENU_CLEAN,c);
    MENU_ADD(menu,"Bounce",B_MENU_FLAT,c);   /* step 70: "Bounce sel" did not fit the button */
    MENU_ADD(menu,"Reverse",B_MENU_REV,c);
}

/* ---- the list built again (stock 0x081293ac, the call at 0x08129d74) ----
 * Stock keeps the selected row number and takes the selected take from it,
 * so after a knob made a clip of a recorded take (a new row) the recorded
 * take was selected again, and the next click made another clip. Here the
 * take stays selected wherever its row went. Table: rows +0x8c154, takes
 * +0x8e154, count +0x90154, the selection's knob model +0x90160. */
#define B_BUILD     ((void (*)(uint8_t *))0x081293adu)
#define MODEL_SET   ((void (*)(uint8_t *,int))0x0813b295u)
#define TABLE_SHOW  ((void (*)(uint8_t *,int))0x0813fd29u)     /* scroll to a row */
#define TABLE_PLACE ((void (*)(uint8_t *))0x0813fa1bu)         /* selection from the model, layout */
B2 void b_build(uint8_t *view) {
    int32_t keep=b_selected(view);
    B_BUILD(view);
    if(keep<0 || *(const int32_t *)(view+B_SELECTED)==keep)return;
    uint8_t *table=view+B_VIEW_TABLE;
    const int32_t *rows=(const int32_t *)(table+0x8c154u),*takes=(const int32_t *)(table+0x8e154u);
    unsigned n=*(const uint32_t *)(table+0x90154u);
    for(unsigned k=0;k<n && k<2048u;k++) {
        if(takes[k]!=keep)continue;
        MODEL_SET(table+0x90160u,(int)k);
        TABLE_SHOW(table,rows[k]);
        TABLE_PLACE(table);
        *(int32_t *)(view+B_SELECTED)=keep;
        return;
    }
}

/* ---- Mark (File menu): taps on rows mark them, Mark again ends it ---- */
static void marks_clear(struct clip_store *s) {
    for(unsigned i=0;i<32u;i++)s->marks[i]=0;
    s->mark_on=0;
}
/* ---- Bounce (File menu): what is heard between IN and OUT, as one file ----
 * Without a range, from the first to the last take. ALL off: the selected
 * track; its volume and pan go on working on the new take, so they are not
 * in the file. ALL on: the tracks that sound (not the muted; with a solo
 * only those) mixed with volume and pan onto the selected track, which then
 * stands at 0 dB (or what the file was turned down to fit) and centre. EQ,
 * gate, inserts and FX are not in the file. Then the range is cut out of
 * those tracks (a recorded take is turned off) and the new take put there:
 * one UNDO, the file stays. A part at a time from clip_tick; the File button
 * shows how far. File > Bounce again, playing, recording, an edit or another
 * project ends it. */
B2 static void b_notice(uint8_t *view,struct clip_store *s,const char *t);
B3 static void bounce_word(const struct bounce *x,const char *w) {
    if(x->view && SESSION[0x739a]==0x1au)BUTTON_TEXT(x->view+B_FILE,w);
}
/* 1: begun; else why not: 0 no sound there, 2 the track is not heard, 3 too many pieces or names */
B3 static int bounce_start(struct clip_store *s,uint8_t *view) {
    struct bounce *x=(struct bounce *)s->bounce;
    if(!x) {
        if(!(x=(struct bounce *)ALLOC(sizeof *x,1)))return 0;
        x->on=0;x->m.state=0;
        s->bounce=(uint32_t)x;
    }
    struct transport tr;
    uint8_t *p=(uint8_t *)&tr;
    for(unsigned i=0;i<sizeof tr;i++)p[i]=0;
    T_READ(SESSION,&tr);
    unsigned t=SELECTED;
    if(t>=CLIP_TRACKS)return 0;
    int solo=0;
    uint32_t mask=0;
    for(unsigned k=0;k<CLIP_TRACKS;k++)if(GET(CHANNEL(k),C_SOLO))solo=1;
    for(unsigned k=0;k<CLIP_TRACKS;k++)
        if(s->all ? GET(CHANNEL(k),solo ? C_SOLO : C_MUTE)!=!solo : k==t)mask|=1u<<k;
    if(GET(CHANNEL(t),solo ? C_SOLO : C_MUTE)==!solo)return 2;   /* the bounce would not be heard there */
    int32_t a=0x3fffffff,b=0,st,e;
    if(tr.out>tr.in && tr.in>=0 && tr.out<0x3fffffff){a=(int32_t)tr.in;b=(int32_t)tr.out;}
    else for(unsigned k=0;k<CLIP_TRACKS;k++)
        for(unsigned i=0;mask>>k&1u && i<ASSETS;i++)
            if(take(i,k,&st,&e)){if(st<a)a=st;if(e>b)b=e;}
    if(b<=a)return 0;
    rec_flush(s);
    uint32_t n=s->board_n;                          /* the clipboard lends its place */
    for(unsigned i=0;i<n;i++)x->m.piece[i]=s->board[i];
    s->board_n=0;
    int ok=1;
    for(unsigned k=0;k<CLIP_TRACKS;k++) {
        struct mix_track *q=&x->m.track[k];
        int32_t pan=s->all ? GET(CHANNEL(k),C_PAN) : 0;
        float g=s->all ? mix_gain(GET(CHANNEL(k),C_LEVEL)) : 1.f;
        q->left=pan>0 ? g*(1.f-(float)pan*.001f) : g;
        q->right=pan<0 ? g*(1.f+(float)pan*.001f) : g;
        q->open=0;q->first=(uint16_t)s->board_n;
        if(ok && mask>>k&1u)ok=copy_add(s,k,a,b);
        q->count=(uint16_t)(s->board_n-q->first);
    }
    uint32_t got=s->board_n;
    for(unsigned i=0;i<CLIP_BOARD;i++){struct clip_piece c=x->m.piece[i];x->m.piece[i]=s->board[i];s->board[i]=c;}
    s->board_n=n;
    if(!ok)return 3;
    if(!got)return 0;
    x->m.names=(const char (*)[CLIP_NAME])s->names;
    x->m.total=b-a;x->m.bpm=GET(SESSION+0xe68u,0x85u);x->m.stereo=s->all;x->m.state=1;
    x->view=view;x->a=a;x->b=b;x->mask=mask;x->track=t;x->all=s->all;x->group=s->group;x->shown=0xffffffffu;x->gone=0;x->on=1;
    x->rev=0;x->only=0;x->m.reverse=0;
    return 1;
}
/* ---- Reverse (File menu, step 56): the selected row's file backwards ----
 * A new file (wav_m4.c, rev_step), then every take that plays the old file
 * plays the new one, mirrored, so each sounds backwards where it is: what
 * played ofs..ofs+n of a file of F plays F-ofs-n..F-ofs (a lap the same,
 * its phase turned round). The old takes go off (UNDO brings them back);
 * the file stays. */
B3 static int reverse_start(struct clip_store *s,uint8_t *view) {
    int i=b_selected(view);
    if(i<0)return 0;
    struct bounce *x=(struct bounce *)s->bounce;
    if(!x) {
        if(!(x=(struct bounce *)ALLOC(sizeof *x,1)))return 0;
        x->on=0;x->m.state=0;
        s->bounce=(uint32_t)x;
    }
    rec_flush(s);
    unsigned n=name_of(s,file_of((unsigned)i));
    if(n==CLIP_NONE)return 0;
    for(unsigned t=0;t<CLIP_TRACKS;t++)x->m.track[t].open=0;
    x->m.piece[0].name=(uint16_t)n;
    x->m.names=(const char (*)[CLIP_NAME])s->names;x->m.reverse=1;x->m.state=1;
    x->view=view;x->src=(uint32_t)i;x->only=0;x->rev=1;x->all=0;x->group=s->group;x->shown=0xffffffffu;x->gone=0;x->on=1;
    return 1;
}
/* Take j plays file name (f ticks long) mirrored instead: what played
 * ofs..ofs+n plays f-ofs-n..f-ofs; take j goes off. The new take. */
B3 static unsigned rev_swap(struct clip_store *s,unsigned j,const char *name,int32_t f) {
    uint8_t *a=ASSET(j);
    int32_t st=GET(a,A_START),e=GET(a,A_END),ofs=GET(a,CLIP_ID_OFS),len=loop_of(j),ph=phase_of(j);
    int32_t n=len ? len : e-st,to=f-ofs-n;
    if(to<0)to=0;
    if(!remember(s,j,0))return CLIP_NONE;
    PUT(a,A_PLAY,0);
    return make(s,name,(unsigned)GET(a,A_TRACK),GET(a,A_TAKE),st,e,to,len,len && ph ? len-ph : 0);
}
B3 static int reverse_put(struct clip_store *s,struct bounce *x) {
    int32_t f=wav_ticks(x->m.name,GET(SESSION+0xe68u,0x85u),(uint8_t *)x->m.raw);
    if(f<=0)return 0;
    unsigned src=x->src;
    int any=0;
    if(x->only) {                                /* the clip view's REV: the view follows to the new take (step 60) */
        if(!used(src) || !GET(ASSET(src),A_PLAY))return 0;
        unsigned j=rev_swap(s,src,x->m.name,f);
        struct edit_state *es=es_of();
        if(j!=CLIP_NONE && es && es->cv.clip==src){es->cv.clip=j;es->cv.knob=99;}
        return j!=CLIP_NONE;
    }
    for(unsigned j=0;j<ASSETS;j++) {
        if(!used(j) || !GET(ASSET(j),A_PLAY) || !same_file(j,src))continue;
        if(rev_swap(s,j,x->m.name,f)==CLIP_NONE)return 0;
        any=1;
    }
    return any;
}
/* FADE IN, FADE OUT of the clip view (step 59, FADE.md): d steps of SNAP,
 * from 0 (OFF) to the take's length, at most 16 bars. One UNDO per turn, as
 * cv_edit; a recorded take is not changed, its clip is. */
B3 static int cv_fade(struct clip_view *v,unsigned what,int32_t d) {
    if(PLAYING || RECORDING)return -1;
    struct clip_store *s=store();
    if(!s || !d)return 0;
    if(what==E_FOUT)d=-d;                        /* step 66: right moves where the fade out starts to the right (shorter) */
    unsigned i=v->clip;
    int32_t f=GET(ASSET(i),CLIP_ID_FADE),in=FADE_IN(f),out=FADE_OUT(f),g=cv_grid();
    int32_t len=GET(ASSET(i),A_END)-GET(ASSET(i),A_START),most=len<FADE_MAX ? len : FADE_MAX;
    int32_t *x=what==E_FIN ? &in : &out,was=*x;
    for(int32_t n=d>0 ? d : -d;n;n--) {
        int32_t to=on_grid(*x,g,d>0 ? 1 : -1);
        if(to<0)to=0;
        if(to>most)to=most;
        if(to==*x)break;
        *x=to;
    }
    if(FADE_PACK(in,out)==f || *x==was)return 0;
    uint32_t now=MS_NOW;
    s->touched=0;
    int fresh=v->knob!=what || now-v->time>1500u || v->group!=s->group || !s->undo_n;
    if(fresh)s->group++;
    if(!pointer(i)) {
        i=to_clip(s,i);
        if(i==CLIP_NONE)return 0;
        v->clip=i;
    } else if(fresh && !remember(s,i,0))return 0;
    v->knob=what;v->time=now;v->group=s->group;
    PUT(ASSET(i),CLIP_ID_FADE,FADE_PACK(in,out));
    uint16_t tr=(uint16_t)SELECTED;
    TRACK_BUILD(SESSION,&tr);
    SESSION[0x73a1]=1;
    v->save=now|1u;                              /* clip_tick saves when the knob rests */
    return 1;
}
/* The fades over the take in the clip view: a line from the bottom at its
 * start up to the top where the fade in ends, and down to the bottom at its
 * end from where the fade out begins. */
/* xl..xr: where they may be drawn (the screen; on the timeline the take's box, step 66) */
B3 static void fade_lines(void *surface,const struct tl_geo *g,int32_t st,int32_t e,int32_t f,int y,int h,int xl,int xr) {
    float px=(float)g->width/(float)g->span;
    for(int side=0;side<2;side++) {
        int32_t n=side ? FADE_OUT(f) : FADE_IN(f);
        if(n<=0)continue;
        if(n>e-st)n=e-st;
        int32_t a=side ? e-n : st,b=side ? e : st+n;
        int xa=g->x0+(int)((float)(a-g->start)*px),xb=g->x0+(int)((float)(b-g->start)*px),w=xb-xa;
        for(int x=xa;x<=xb;x++) {
            if(x<xl || x>=xr || x<g->x0 || x>=g->x0+g->width)continue;
            int up=w>0 ? (side ? xb-x : x-xa)*(h-3)/w : h-3,nx=w>0 ? (side ? xb-x-1 : x+1-xa)*(h-3)/w : up;
            if(nx<0)nx=0;
            if(nx>h-3)nx=h-3;
            int lo=up<nx ? up : nx,hi=up<nx ? nx : up;
            box(surface,x,y+1+lo,1,hi-lo+1,15u);   /* y up: y is the take's bottom; steep lines joined; 1 px (step 69) */
        }
    }
}
/* A reversed file's name: "-REV<n>" before its end. */
static int rev_name(const char *n) {
    for(;n && *n;n++)if(n[0]=='-' && n[1]=='R' && n[2]=='E' && n[3]=='V' && n[4]>='0' && n[4]<='9')return 1;
    return 0;
}
/* The clip view's REV (step 58): this clip alone plays its file backwards
 * (want 1), or the file it was made from again (0); 2: the other. The
 * reversed file is <name>-REV<n>.wav: one already on the card is used, else
 * it is made first (as File -> Reverse, the button shows how far). One UNDO. */
B3 static int cv_rev(struct clip_view *v,int want) {
    struct clip_store *s=store();
    if(!s)return 0;
    if(PLAYING || RECORDING)return -1;
    const char *n=file_of(v->clip);
    int on=rev_name(n);
    if(want==2)want=!on;
    if(want==on)return 1;
    struct bounce *x=(struct bounce *)s->bounce;
    if(x && x->on)return 1;                      /* one at a time */
    if(!s->add_buf && !(s->add_buf=(uint32_t)ALLOC(MIX_FIL+768u,1)))return 0;
    char c[CLIP_NAME];
    unsigned k=0,base;
    while(n[k] && k<CLIP_NAME-12u)k++;
    base=k;
    while(base && n[base-1u]!='.' && n[base-1u]!='\\')base--;
    if(!base || n[base-1u]!='.')base=k+1u;        /* no .wav */
    base--;                                      /* before the dot */
    int32_t bpm=GET(SESSION+0xe68u,0x85u),f=0;
    if(on) {                                     /* back: without -REV<n> */
        unsigned r=base;
        while(r && n[r-1u]>='0' && n[r-1u]<='9')r--;
        if(r<4u)return 0;
        r-=4u;                                   /* at "-REV" */
        unsigned m=0;
        for(unsigned i=0;i<r;i++)c[m++]=n[i];
        for(unsigned i=base;i<k;i++)c[m++]=n[i];
        c[m]=0;
        f=wav_ticks(c,bpm,(uint8_t *)s->add_buf);
    } else for(unsigned w=1;w<100u && f<=0;w++) {
        unsigned m=0;
        for(unsigned i=0;i<base;i++)c[m++]=n[i];
        c[m++]='-';c[m++]='R';c[m++]='E';c[m++]='V';
        if(w>=10u)c[m++]=(char)('0'+w/10u);
        c[m++]=(char)('0'+w%10u);
        for(unsigned i=base;i<k;i++)c[m++]=n[i];
        if(base==k){c[m++]='.';c[m++]='w';c[m++]='a';c[m++]='v';}
        c[m]=0;
        f=wav_ticks(c,bpm,(uint8_t *)s->add_buf);
    }
    if(f<=0) {
        if(on)return 0;                          /* the file it came from is gone */
        unsigned name=name_of(s,n);              /* make it: as File -> Reverse, this clip only */
        if(name==CLIP_NONE)return 0;
        if(!x) {
            if(!(x=(struct bounce *)ALLOC(sizeof *x,1)))return 0;
            x->on=0;x->m.state=0;
            s->bounce=(uint32_t)x;
        }
        rec_flush(s);
        for(unsigned t=0;t<CLIP_TRACKS;t++)x->m.track[t].open=0;
        x->m.piece[0].name=(uint16_t)name;
        x->m.names=(const char (*)[CLIP_NAME])s->names;x->m.reverse=1;x->m.state=1;
        x->view=0;x->src=v->clip;x->only=1;x->rev=1;x->all=0;x->group=s->group;x->shown=0;x->gone=0;x->on=1;
        return 1;
    }
    s->touched=0;s->group++;
    unsigned j=rev_swap(s,v->clip,c,f);
    if(j==CLIP_NONE) {
        if(s->undo_n && s->undo[s->undo_n-1u].group==s->group)undo(s,1,0);
        return 0;
    }
    v->clip=j;v->knob=99;
    uint16_t tr=(uint16_t)SELECTED;
    TRACK_BUILD(SESSION,&tr);
    SESSION[0x73a1]=1;
    v->save=MS_NOW|1u;
    return 1;
}
B3 static int bounce_put(struct clip_store *s,struct bounce *x) {
    for(unsigned k=0;k<CLIP_TRACKS;k++)if(x->mask>>k&1u && !cut(s,k,x->a,x->b))return 0;
    int32_t no=GET(TAKES,0x165);
    PUT(TAKES,0x165,no+1);
    unsigned j=make(s,x->m.name,x->track,no,x->a,x->b,0,0,0);
    if(j==CLIP_NONE)return 0;
    PUT(ASSET(j),CLIP_ID_LOOP,0);                  /* an ordinary take */
    if(!x->all)return 1;
    s->redo_n=0;
    if(!note(s,s->undo,&s->undo_n,CLIP_LEVEL,(int)x->track))return 0;
    level_put(x->track,x->m.level>6000 ? 6000 : x->m.level,0);
    return 1;
}
B3 static void bounce_end(struct clip_store *s,struct bounce *x,const char *word) {
    x->on=0;
    mix_stop(&x->m);
    if(!x->view || SESSION[0x739a]!=0x1au)return;   /* the clip view's REV: its button shows it */
    mark_show(x->view,s);                        /* the File button as it was */
    x->view[B_VIEW_STALE]=1;
    if(word) {                                   /* why it ended, in a box (step 51: the button was missed) */
        char t[32],*p=t;
        const char *w=x->rev ? "Reverse: " : "Bounce: ";
        while(*w)*p++=*w++;
        while(*word && p<t+31)*p++=*word++;
        *p=0;
        b_notice(x->view,s,t);
    }
}
B3 static void bounce_tick(struct clip_store *s) {
    struct bounce *x=(struct bounce *)s->bounce;
    if(!x || !x->on)return;
    if(!store() || x->gone || PLAYING || RECORDING || s->group!=x->group){bounce_end(s,x,"Stopped");return;}
    int r=mix_step(&x->m);                       /* step 78: PcmThread makes it (sd_m4.c), we only look */
    if(r<0){bounce_end(s,x,mix_why(&x->m));return;}
    if(r) {
        uint32_t pc=x->m.frames ? x->m.pos/(x->m.frames/100u+1u) : 0;
        if(x->m.state<2u)pc=0;
        if(pc!=x->shown) {
            char t[8],*p=put_number(t,pc);
            *p++='%';*p=0;
            x->shown=pc;
            bounce_word(x,t);
            if(x->only)edit_redraw();
        }
        return;
    }
    s->touched=0;s->group++;s->hold=1;
    int ok=x->rev ? reverse_put(s,x) : bounce_put(s,x);
    if(!ok && s->undo_n && s->undo[s->undo_n-1u].group==s->group)undo(s,1,0);
    for(uint16_t k=0;k<CLIP_TRACKS;k++)if(s->touched>>k&1u)TRACK_BUILD(SESSION,&k);
    s->hold=0;
    SESSION[0x73a1]=1;
    ASSETS_SAVE(SESSION);
    bounce_end(s,x,ok ? 0 : x->rev ? "No take plays it" : "Full");
    if(x->only)edit_redraw();
}
/* Stock's Delete question box (the Delete menu pick opens it about the
 * selected take) with our words. info says what Yes does: INFO_NOTICE only
 * closes it (a notice, no question), INFO_REMOVE takes the marked files out
 * of the project, INFO_DELETE deletes them (stock's Yes, through clip_del).
 * Answers: B_DELETE_YES, or B_DIALOG_CLOSE (stock 0x081297ae). */
B2 static void b_ask(uint8_t *view,struct clip_store *s,const char *t,unsigned info) {
    MENU_SHOW(view+0x3acu,1);
    PANEL_SHOW(view+0x16bcu,0);
    int32_t k=-1;
    for(unsigned i=0;i<ASSETS && k<0;i++)if(used(i) && marked(s,i))k=(int32_t)i;
    if(k<0)k=b_selected(view);
    for(unsigned i=0;i<ASSETS && k<0;i++)if(used(i))k=(int32_t)i;
    *(int32_t *)(view+B_SELECTED)=k;
    uint8_t q[24];
    for(unsigned n=0;n<sizeof q;n++)q[n]=0;
    q[0]=2;*(uint16_t *)(q+12)=B_MENU_DELETE;
    B_STOCK_EVENT(view,q);
    DIALOG_TEXT(view+0x1804u,t);
    s->info=info;
}
B2 static void b_notice(uint8_t *view,struct clip_store *s,const char *t) {b_ask(view,s,t,INFO_NOTICE);}
/* Every take of each marked file is marked, also those that play. */
static void marks_whole(struct clip_store *s) {
    for(unsigned i=0;i<ASSETS;i++)
        if(marked(s,i) && used(i))
            for(unsigned j=0;j<ASSETS;j++)if(same_file(i,j))s->marks[j/32u]|=1u<<(j%32u);
}
/* How many marked takes play. */
static unsigned marks_playing(const struct clip_store *s) {
    unsigned n=0;
    for(unsigned i=0;i<ASSETS;i++)if(marked(s,i) && used(i) && GET(ASSET(i),A_PLAY))n++;
    return n;
}
/* "Del file+2 clips?", "Remove 3 files+5 clips?" */
B2 static void ask_files(uint8_t *view,struct clip_store *s,const char *verb,int one,unsigned info) {
    char t[32],*p=t;
    unsigned files=mark_count(s),clips=marks_playing(s);
    while(*verb)*p++=*verb++;
    *p++=' ';
    const char *w="file";
    if(!one){p=put_number(p,files);*p++=' ';if(files>1u)w="files";}
    while(*w)*p++=*w++;
    *p++='+';
    p=put_number(p,clips);
    w=clips>1u ? " clips?" : " clip?";
    while((*p++=*w++));
    b_ask(view,s,t,info);
}
B3 int b_event(uint8_t *view,const uint8_t *ev) {
    unsigned id=*(const uint16_t *)(ev+12);
    if(*(const uint16_t *)ev==2u && id==B_MENU_REV) {
        struct clip_store *s=store();
        MENU_SHOW(view+0x3acu,1);
        PANEL_SHOW(view+0x16bcu,0);
        if(!s || PLAYING || RECORDING)return 0;
        struct bounce *x=(struct bounce *)s->bounce;
        if(x && x->on)bounce_end(s,x,"Stopped");
        else if(!reverse_start(s,view))b_notice(view,s,"Reverse: no file");
        return 0;
    }
    if(*(const uint16_t *)ev==2u && id==B_MENU_FLAT) {
        struct clip_store *s=store();
        MENU_SHOW(view+0x3acu,1);
        PANEL_SHOW(view+0x16bcu,0);
        if(!s || PLAYING || RECORDING)return 0;
        struct bounce *x=(struct bounce *)s->bounce;
        if(x && x->on)bounce_end(s,x,"Stopped");
        else {
            int r=bounce_start(s,view);
            if(r!=1)b_notice(view,s,r==2 ? "Track is muted" : r ? "Too many clips" : "Nothing to bounce");
        }
        return 0;
    }
    struct clip_store *s=store();
    unsigned type=*(const uint16_t *)ev;
    if(s && s->info && (type==B_DELETE_YES || type==B_DIALOG_CLOSE)) {   /* our question answered */
        unsigned info=s->info;
        int r;
        if(type==B_DELETE_YES && info==INFO_DELETE) {
            r=B_STOCK_EVENT(view,ev);            /* stock deletes, clip_del takes the whole files */
        } else {
            if(type==B_DELETE_YES && info==INFO_REMOVE && !PLAYING && !RECORDING)drop_marked(s,0);
            uint8_t q[32];
            for(unsigned k=0;k<sizeof q;k++)q[k]=ev[k];
            *(uint16_t *)q=B_DIALOG_CLOSE;
            r=B_STOCK_EVENT(view,q);             /* closes the box, nothing else */
        }
        s->info=0;
        if(info!=INFO_NOTICE)marks_clear(s);     /* marking ends, as after a Remove */
        mark_show(view,s);
        view[B_VIEW_STALE]=1;
        return r;
    }
    if(s && type==B_ROW_EV && s->mark_on && !s->mark_knob) {     /* a tap on a row */
        int r=B_STOCK_EVENT(view,ev);
        uint32_t i=*(const uint32_t *)(ev+16);
        if(i<ASSETS && used(i)){s->marks[i/32u]^=1u<<(i%32u);view[B_VIEW_STALE]=1;mark_show(view,s);}
        return r;
    }
    if(s && type==2u && id==B_MENU_MARK) {
        int on=!s->mark_on;
        marks_clear(s);
        s->mark_on=(uint32_t)on;
    } else if(s && type==2u && id==B_MENU_REMOVE) {   /* the file out of the project, kept on the card */
        int32_t i=b_selected(view);
        int one=!mark_count(s);
        if(one && i>=0)s->marks[(unsigned)i/32u]|=1u<<((unsigned)i%32u);
        marks_whole(s);
        if(mark_count(s) && marks_playing(s) && !PLAYING && !RECORDING) {   /* the song loses clips: ask */
            mark_show(view,s);
            ask_files(view,s,"Remove",one,INFO_REMOVE);
            return 0;
        }
        if(mark_count(s) && !PLAYING && !RECORDING)drop_marked(s,0);
        else marks_clear(s);                     /* marking ends, as after a Remove */
    } else if(s && type==2u && id==B_MENU_CLEAN) {    /* every file no take plays, after a question */
        marks_clear(s);
        for(unsigned i=0;i<ASSETS;i++)if(used(i) && !plays(i))s->marks[i/32u]|=1u<<(i%32u);
        unsigned n=mark_count(s);
        MENU_SHOW(view+0x3acu,1);
        PANEL_SHOW(view+0x16bcu,0);
        if(!n || PLAYING || RECORDING) {
            marks_clear(s);
            if(n)return 0;
            mark_show(view,s);
            b_notice(view,s,"No unused files");
            return 0;
        }
        for(unsigned i=0;i<ASSETS;i++)if(marked(s,i)){*(int32_t *)(view+B_SELECTED)=(int32_t)i;break;}
        uint8_t q[24];
        for(unsigned k=0;k<sizeof q;k++)q[k]=0;
        q[0]=2;*(uint16_t *)(q+12)=B_MENU_DELETE;
        int r=B_STOCK_EVENT(view,q);                /* stock's Delete question */
        char t[20];
        const char *w="Clean ";
        char *p=t;
        while(*w)*p++=*w++;
        p=put_number(p,n);
        w=n>1u ? " files?" : " file?";
        while((*p++=*w++));
        DIALOG_TEXT(view+0x1804u,t);
        return r;
    } else {
        if(s && type==2u && !s->mark_on)marks_clear(s);   /* a Clean not answered */
        unsigned n=0;
        if(s && type==2u && id==B_MENU_DELETE) {
            int32_t i=b_selected(view);
            int one=!mark_count(s);
            if(!one || (i>=0 && plays((unsigned)i))) {
                if(one)s->marks[(unsigned)i/32u]|=1u<<((unsigned)i%32u);
                marks_whole(s);
                if(marks_playing(s)) {               /* the song loses clips: ask so */
                    mark_show(view,s);
                    ask_files(view,s,"Del",one,INFO_DELETE);
                    return 0;
                }
                n=mark_count(s);
                for(unsigned k=0;n && k<ASSETS;k++)if(marked(s,k) && used(k)){*(int32_t *)(view+B_SELECTED)=(int32_t)k;break;}
            }
        }
        int r=B_STOCK_EVENT(view,ev);
        if(n) {                                  /* stock asks for one file */
            char t[20];
            t[0]='D';t[1]='e';t[2]='l';t[3]=' ';
            char *p=put_number(t+4,n);
            const char *w=n>1u ? " files?" : " file?";
            while((*p++=*w++));
            DIALOG_TEXT(view+0x1804u,t);
        }
        if(s && type==B_DELETE_YES){mark_show(view,s);view[B_VIEW_STALE]=1;}
        return r;
    }
    MENU_SHOW(view+0x3acu,1);                    /* closes the menu, as stock after a pick */
    PANEL_SHOW(view+0x16bcu,0);
    mark_show(view,s);
    view[B_VIEW_STALE]=1;
    return 0;
}

/* ---- Del on the B page (stock 0x08126378: delete the file, then drop the
 * take) ----
 * The delete (0x0810a5d8, at 0x081263c8) comes here first: when another
 * take still plays the file (a clip), the file stays and only this take
 * goes. */
#define FILE_DELETE ((void (*)(void *,const char *))0x0810a5d9u)
#define STOCK_DEL   ((void (*)(uint8_t *,const uint32_t *))0x08126379u)
/* Remove or Delete on every marked row: the clips first, so that a file goes
 * with the last take that plays it. One save. Remove is one UNDO, if it has
 * room for all of them; else the UNDO history is cleared. */
B2 static void drop_marked(struct clip_store *s,int del) {
    int keep=!del && mark_count(s)<CLIP_UNDO/2u;
    if(!keep)s->undo_n=s->redo_n=0;
    s->group++;
    s->hold=1;
    for(unsigned pass=0;pass<2u;pass++)
        for(uint32_t i=0;i<ASSETS;i++) {
            if(!marked(s,i) || !used(i) || (!pass && !pointer(i)))continue;
            if(del){STOCK_DEL(SESSION,&i);continue;}
            if(keep && !remember(s,i,0)){keep=0;s->undo_n=s->redo_n=0;}
            TAKE_DROP(SESSION,&i);
        }
    s->hold=0;
    marks_clear(s);
    SESSION[0x73a1]=1;
    ASSETS_SAVE(SESSION);
}
/* File -> Add (stock 0x0812642c, its Play put at 0x081264b2): the new take
 * starts at the cursor and lasts as long as its file, one UNDO. Stock left
 * it at 0 with no length. */
B3 void clip_added(uint8_t *set,unsigned id,int v) {
    PUT(set,id,v);
    struct clip_store *s=store();
    if(!s || (!s->add_buf && !(s->add_buf=(uint32_t)ALLOC(MIX_FIL+768u,1))))return;
    int32_t len=wav_ticks(*(const char *const *)(set+16),GET(SESSION+0xe68u,0x85u),(uint8_t *)s->add_buf);
    if(len<=0)return;
    int64_t c=*(const int64_t *)(SESSION+0x73e0u);
    int32_t at=c<0 ? 0 : c>0x3f000000 ? 0x3f000000 : (int32_t)c;
    unsigned i=(unsigned)(set-ASSET(0))/20u;
    rec_flush(s);
    s->group++;
    if(i<ASSETS)remember(s,i,1);                  /* UNDO takes it away (the file stays) */
    PUT(set,A_START,at);PUT(set,A_END,at+len);
}
/* Delete's answer (the call at 0x081299da): the file with all its takes, on
 * every track, if none of them plays; or the marked files, or Clean's. */
void clip_del(uint8_t *session,const uint32_t *asset) {
    struct clip_store *s=store();
    if(!s){STOCK_DEL(session,asset);return;}
    if(!mark_count(s) && *asset<ASSETS)s->marks[*asset/32u]|=1u<<(*asset%32u);
    if(s->info==INFO_DELETE)marks_whole(s);      /* asked with its clips */
    else marks_files(s);                         /* the file with all its takes */
    if(mark_count(s) && !PLAYING && !RECORDING)drop_marked(s,1);
    else if(!s->mark_on)marks_clear(s);
}
void clip_delete(void *fs,const char *path,const uint32_t *asset) {
    unsigned i=*asset;
    for(unsigned j=0;i<ASSETS && j<ASSETS;j++)
        if(j!=i && same_file(i,j))return;   /* still in use */
    FILE_DELETE(fs,path);
}
__attribute__((naked)) void clip_delete_shim(void) {
    __asm volatile("mov r2,r4\nb clip_delete");       /* r4: &take (0x08126378) */
}
