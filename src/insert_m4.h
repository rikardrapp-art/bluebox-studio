/* Experimental TRACK banks. Native B input routing is preserved. A cycles
 * native left/right controls, then insert left/right controls. State belongs
 * only to M4 and occupies an isolated unused backup-SRAM cache line. */
struct insert_ui {
    uint32_t magic,active,rendered,group;
    uint32_t select_ch;int32_t select_value,select_fraction;
};
#define INS_UI ((struct insert_ui *)0x388001e0u)
#define INS_UI_MAGIC 0x53554935u
_Static_assert(0x1c0+sizeof(struct gate_accel)<=0x1e0,"insert UI after Gate acceleration");
_Static_assert(0x1e0+sizeof(struct insert_ui)<=0x200,"insert UI before delay state");
static struct insert_ui *insert_ui(void) {
    backup_enable();PWR_CR1|=1u<<8;
    if(INS_UI->magic!=INS_UI_MAGIC) {
        INS_UI->active=INS_UI->rendered=INS_UI->group=0;
        INS_UI->select_ch=0xffffffffu;INS_UI->select_value=INS_UI->select_fraction=0;
        INS_UI->magic=INS_UI_MAGIC;
    }
    return INS_UI;
}
static uint8_t *insert_knob(uint8_t *p,unsigned i) {
    static const uint16_t offsets[]={0xc398,0xcb38,0xc768,0xd6a8,0xcf08,0xd2d8,0xda78,0xde48};
    return p+offsets[i];
}
#define INS_BUTTON_OFFSET 0xe814u /* existing native GAIN toggle, reused as INSRT */
/* S9a: MIDI Learn. The native TRACK refresh gives each knob and toggle the
 * learn state of its native parameter: 0x08123d00(session, &cell, id, info)
 * fills learn on / mapped / armed and the "ch/cc" text, 0x08127f7c (knob) or
 * 0x08127076 (toggle) shows it on the widget's learn overlay. A widget
 * rebound to an insert id is refreshed again for that id, so Learn
 * outlines it, a tap arms that id (the widget posts 0x13e with its own cell
 * and id) and its mapped CC shows. id 0 hides the overlay. */
static void learn_bind(uint8_t *w,unsigned ch,unsigned id,unsigned toggle) {
    uint8_t info[32];
    for(unsigned i=0;i<sizeof info;i++)info[i]=0;
    uint16_t cell=(uint16_t)ch;
    if(id && ch<12)((int (*)(void *,uint16_t *,unsigned,void *))0x08123d01u)((void *)0x300173d0u,&cell,id,info);
    ((void (*)(void *,void *))(toggle?0x08127077u:0x08127f7du))(w,info);
}
/* A native toggle w takes the place of the knob at `at`, bound to an id. */
static void toggle_bind(uint8_t *w,uint8_t *at,unsigned ch,unsigned id,unsigned enabled,unsigned show,const char *on,const char *off) {
    /* S8e: inset into the knob cell like the stock REC / MUTE / SOLO /
     * SIDECHAIN grid (1 px right gap, lower row 2 px and upper row 1 px off
     * the bottom), so the page background shows as the same thin border. */
    const int *cell=(const int *)(at+4);
    int lift=cell[1]<=1?2:1;
    int rect[4]={cell[0],cell[1]+lift,cell[2]-1,cell[3]-lift};
    (*(void (***)(void *,int *))w)[0x20/4](w,rect);
    *(uint16_t *)(w+0xf8)=(uint16_t)ch;
    *(uint16_t *)(w+0xfa)=(uint16_t)id;w[0xfc]=0;
    w[0x9c]=1;w[0x30]=(uint8_t)!show;
    ((void (*)(void *,unsigned))0x08127061u)(w,enabled);
    ((void (*)(void *,const char *))0x0813820du)(w,enabled?on:off);
    learn_bind(w,ch,show && id!=INS_GROUP?id:0,1); /* DRV / FLTR picks a type group, not a value */
}
static void toggle_button_bind(uint8_t *p,uint8_t *at,unsigned ch,unsigned id,unsigned enabled,unsigned show,const char *on,const char *off) {
    toggle_bind(p+INS_BUTTON_OFFSET,at,ch,id,enabled,show,on,off);
}
/* S8d: the TRACK page has no spare native button for DRV / FLTR, so one more
 * native toggle is built with the page (once per boot, from the permanent
 * arena) and linked as its child. Its address lives in free backup SRAM
 * after the FX UI state; it is rewritten at every boot before any use. */
struct insert_group_ui {uint32_t magic;uint8_t *page,*button;
    /* F4/F6: knobs 1..3 showing a value until their caption returns (bit i,
     * due time per knob), so several CC-moved knobs each return. */
    uint32_t caption_mask;uint32_t caption_due[3];};
#define INS_GROUP_UI ((struct insert_group_ui *)0x38800c00u)
#define INS_GROUP_MAGIC 0x49475231u
_Static_assert(0xb00+sizeof(struct fx_ui)<=0xc00,"FX UI state below the insert group button");
_Static_assert(0xc00+sizeof(struct insert_group_ui)<=0xc20,"insert group button in its own line");
void *insert_track_construct(uint8_t *p) {
    void *result=((void *(*)(void *))0x081323b9u)(p);
    backup_enable();PWR_CR1|=1u<<8;
    struct insert_group_ui *g=INS_GROUP_UI;g->magic=0;g->caption_mask=0;
    gl_construct();      /* Gate Learn's block (gate_learn.h) */
    FX1_PAGE->magic=0;   /* G19: the FX1 list page record starts clear after every boot */
    uint8_t *w=((uint8_t *(*)(unsigned,unsigned))0x08103129u)(0x1d4u,1);
    if(!w)return result;
    for(unsigned i=0;i<0x1d4u;i++)w[i]=0;
    /* As the native constructor builds its GAIN toggle. */
    ((void (*)(void *))0x08126fc1u)(w);
    ((void (*)(void *,const char *))0x0813820du)(w,"DRV");
    w[0x88]=8;w[0xf4]=8;*(uint16_t *)(w+0xfa)=INS_GROUP;
    ((void (*)(void *,unsigned))0x081382b1u)(w,5);
    ((void (*)(void *,void *))0x0813a345u)(p,w);
    w[0x30]=1;
    g->page=p;g->button=w;g->magic=INS_GROUP_MAGIC;
    return result;
}
static uint8_t *ins_group_button(uint8_t *p) {
    backup_enable();PWR_CR1|=1u<<8;
    struct insert_group_ui *g=INS_GROUP_UI;
    return g->magic==INS_GROUP_MAGIC && g->page==p?g->button:0;
}
/* The GAIN toggle back from INSRT. */
static void ins_button_restore(uint8_t *p) {
    uint8_t *w=p+INS_BUTTON_OFFSET;
    unsigned id=*(uint16_t *)(w+0xfa);
    if(id!=INS_ON)return;
    *(uint16_t *)(w+0xfa)=0x173u;w[0xfc]=0;
    ((void (*)(void *,const char *))0x0813820du)(w,"GAIN");
    /* Restore all original layout/visibility choices, including native GAIN. */
    ((void (*)(void *))0x08132ed5u)(p);
}
/* active: 0 normal, 1 inserts, 4 (S25) the third TRACK page: only the
 * eighth knob, with Gate or OUT3 (whichever page 1 does not show; OUT2 Mode
 * Mono only). */
#define INS_EXTRA 4u
static unsigned ins_extra_available(void) {return gate_out3_live();}
static void ins_captions(uint8_t *p,int mode);
static int ins_is_spec(int mode);
static void ins_chord_bind(uint8_t *p,unsigned ch);
/* INSRT is lit when switched On and a type has been chosen (stored type 0 is
 * the fresh-track default: Off by default, see ins_order). */
static unsigned ins_switched_on(unsigned ch) {
    uint8_t *setting=(uint8_t *)0x300173d0u+0xc08+ch*0x30;
    return fw_get(setting,INS_ON)!=0 && fw_get(setting,INS_MODE)!=0;
}
void insert_knob_text(uint8_t *w,unsigned caption);
#define INS_BUTTON_KNOB(p) insert_knob(p,6) /* under Output */
#define INS_GROUP_KNOB(p) insert_knob(p,7)  /* beside INSRT */
static void ins_group_bind(uint8_t *p,unsigned ch);
void insert_track_bind(uint8_t *p,uint8_t *info) {
    struct insert_ui *ui=insert_ui();
    /* Step 115: each turn or drag of an insert knob rebinds the page (native
     * first, then ours), which set the knob's position (w+0x84) from its value
     * again. A screen drag adds all it has gone since the touch to that
     * position, so the knob ran on after the finger turned. A knob being
     * touched (w+0x2d4, stock's event 0x168) whose value is unchanged gets
     * its position and touch back; stock's release then settles it. */
    struct {int64_t at;int32_t pos,value;unsigned id,ch,touched;} was[5];
    for(unsigned i=0;i<5;i++) {
        uint8_t *w=insert_knob(p,i);
        was[i].at=*(int64_t *)(w+0x78);was[i].pos=*(int32_t *)(w+0x84);was[i].value=*(int *)(w+0x98);
        was[i].id=*(uint16_t *)(w+0x94);was[i].ch=*(uint16_t *)(w+0x32);was[i].touched=w[0x2d4] && !w[0x30];
    }
    if(ui->rendered)for(unsigned i=0;i<8;i++) {
        uint8_t *w=insert_knob(p,i);
        if(w[0x30])w[0x30]=w[0x2d4]=0;   /* hidden ones shown again; step 116: a touched one keeps its touch (Gate's below) */
    }
    /* Native VOL/GAIN/PAN override captions are set once by construction,
     * not recreated by native binding. Restore them before normal binding. */
    static const char *const native_labels[]={"VOL","GAIN","PAN"};
    for(unsigned i=0;i<3;i++) {
        char *to=(char *)insert_knob(p,i)+0xf8;const char *from=native_labels[i];
        do {*to++=*from;}while(*from++);
    }
    ins_button_restore(p);
    uint8_t *group=ins_group_button(p);
    if(group)group[0x30]=1;
    if(ui->active==INS_EXTRA && !ins_extra_available())ui->active=0; /* Stereo or Clk Out R: no third page */
    unsigned extra=ui->active==INS_EXTRA;
    unsigned ch=*(uint16_t *)(info+4);
    /* F6: a mapped CC (or a scene) changes a value on the shown track and
     * the page rebinds every knob (event 0x66), always with its caption. A
     * SPEC Shift / Pitch / Decay whose value moved on the same track, id and
     * type shows the value, as when turning (insert_knob_text, caption 0). */
    int moved[3]={0,0,0};
    if(ui->rendered && !extra && ui->active && ch<12) {
        uint8_t *t=insert_knob(p,0);
        int mode=fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,INS_MODE);
        if(ins_is_spec(mode) && *(uint16_t *)(t+0x32)==ch && *(uint16_t *)(t+0x94)==INS_MODE && *(int *)(t+0x98)==mode)
            for(unsigned i=1;i<4;i++) {
                uint8_t *w=insert_knob(p,i);unsigned id=INS_MODE+i;
                moved[i-1]=*(uint16_t *)(w+0x32)==ch && *(uint16_t *)(w+0x94)==id &&
                    *(int *)(w+0x98)!=fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,id);
            }
    }
    gate_track_bind_page(p,info,extra);
    /* S9c: Gate threshold (OUT3's knob, rebound by gate_track_bind) is
     * learnable on TRACK as on MIXER. */
    if(!ui->active || ch>=12){ui->rendered=0;if(ch<12)learn_bind(p+0xde48,ch,gate_knob8_gate(0)?NG_ID4:0x15fu,0);return;}
    if(extra) {
        /* Third page: the eighth knob alone (Gate or OUT3), the rest hidden. */
        learn_bind(p+0xde48,ch,gate_knob8_gate(1)?NG_ID4:0x15fu,0);
        for(unsigned i=0;i<7;i++){uint8_t *w=insert_knob(p,i);w[0x30]=w[0x2d4]=1;learn_bind(w,ch,0,0);}
        ui->rendered=1;return;
    }
    for(unsigned i=0;i<8;i++) {
        uint8_t *w=insert_knob(p,i);
        if(i<5) {
            w[0xf8]=0; /* use the new parameter caption, not the original knob caption */
            unsigned id=INS_MODE+i;
            int value=fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,id);
            ((void (*)(void *,unsigned,int,unsigned))0x08127b85u)(w,id,value,1);
            int edge=i>=1 && i<=3 && (value<=0 || value>=1000),same=!edge && was[i].touched && was[i].id==id && was[i].ch==ch && was[i].value==value;   /* at an end: as before, below */
            if(same){*(int64_t *)(w+0x78)=was[i].at;*(int32_t *)(w+0x84)=was[i].pos;}   /* step 115: where it was */
            *(uint16_t *)(w+0x32)=(uint16_t)ch;w[0x30]=0;w[0x2d4]=(uint8_t)same;
            /* The type knob is not offered: a CC would sweep raw stored modes
             * across both groups, past the type order and INSRT rules. */
            learn_bind(w,ch,i?id:0,0);
            if(edge) {
                int position=value<=0?10:1010;
                ((void (*)(void *,int))0x0813b295u)(w+0x78,position);
                *(int *)(w+0x90)=position;
            }
        } else {w[0x30]=w[0x2d4]=1;learn_bind(w,ch,0,0);}
    }
    ins_captions(p,fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,INS_MODE));
    for(unsigned i=1;i<4;i++)if(moved[i-1])insert_knob_text(insert_knob(p,i),0);
    ins_chord_bind(p,ch);
    /* Insert On/Off in the empty slot under Output, touch only (an encoder
     * here toggled on jitter). The lit state shows On. */
    unsigned on=ins_switched_on(ch);
    toggle_button_bind(p,INS_BUTTON_KNOB(p),ch,INS_ON,on,1,"INSRT","INSRT");
    ins_group_bind(p,ch);
    ui->rendered=1;
}
/* Observe the actual root TRACK focus selection, including touch changes.
 * TRACK uses native actions 5/6, event 0x8c. MIXER uses actions 2/3 and
 * event 0x7f; never intercept its independent A/0x164 notification path. */
void insert_track_group(uint8_t *p,unsigned group) {
    struct insert_ui *ui=insert_ui();
    if(ui->group!=(group!=0))ui->select_ch=0xffffffffu;
    ui->group=group!=0;
    ((void (*)(void *,unsigned))0x081327cdu)(p,group);
}
void insert_track_a_action(uint8_t *app,unsigned requested,unsigned a,unsigned b) {
    struct insert_ui *ui=insert_ui();unsigned group=ui->group;
    (void)requested;
    if(ui->active==INS_EXTRA) {
        /* Third page -> page 1 left. */
        ui->active=0;ui->group=0;
        ((void (*)(void *,unsigned,unsigned,unsigned))0x08122509u)(app,5,a,b);return;
    } else if(group) {
        /* S25: inserts right -> the third page (right focus: the eighth
         * knob is on the bottom-right encoder) when OUT3 exists. */
        if(ui->active==1 && ins_extra_available()) {
            /* Already on the right focus (6): pass by the left one so the
             * page rebinds with the new state, then back to the right. */
            ui->active=INS_EXTRA;
            ((void (*)(void *,unsigned,unsigned,unsigned))0x08122509u)(app,5,a,b);
            ((void (*)(void *,unsigned,unsigned,unsigned))0x08122509u)(app,6,a,b);return;
        }
        ui->active=!ui->active;
    }
    ((void (*)(void *,unsigned,unsigned,unsigned))0x08122509u)(app,group?5:6,a,b);
}
/* Insert types in encoder order, per group: DRV (CLIP, FOLD, WRAP), FLTR
 * (LP, BP, HP, DJ) and SPEC (SHFT, SPRD, RING frequency shifter; HARM,
 * CHRD, BELL resonator bank). The type encoder steps inside the shown
 * group; the group button cycles DRV -> FLTR -> SPEC. No Off: INSRT switches the insert. Stored 0 (every fresh track,
 * and pre-S8c Off) shows as CLIP not yet switched on; ordinal 2 (legacy SIN)
 * is CLIP. */
static const uint8_t ins_order[3][6]={{1,15,3,4},{5,6,7,8},{9,10,11,12,13,14}}; /* DRV: CLIP, SAT (15, pull request #7), FOLD, WRAP */
static const uint8_t ins_order_n[3]={4,4,6};
static int ins_is_filter(int mode){return mode>=5 && mode<=8;}
static int ins_is_spec(int mode){return mode>=9 && mode<=14;}
static int ins_is_shift(int mode){return mode>=9 && mode<=11;}
static int ins_is_reso(int mode){return mode>=12 && mode<=14;}
static unsigned ins_group_of(int mode){return ins_is_filter(mode)?1u:ins_is_spec(mode)?2u:0u;}
static unsigned ins_order_index(int mode) {
    if(mode==0 || mode==2)mode=1;
    unsigned group=ins_group_of(mode);
    for(unsigned i=0;i<ins_order_n[group];i++)if(ins_order[group][i]==mode)return i;
    return 0;
}
static void ins_commit(unsigned ch,unsigned id,int value) {
    uint16_t track=(uint16_t)ch;
    ((void (*)(void *,uint16_t *,unsigned,int,unsigned))0x08124b45u)((void *)0x300173d0u,&track,id,value,0);
}
/* TRACK knobs draw one text line, written by the native formatter only when
 * it is asked to show the caption (binding; turns leave it): the +0xf8
 * override if set, else the definition name. Filter types caption Tone and
 * Mix as RES and ENV, and Drive always shows the cutoff (insert_knob_text).
 * SPEC types caption Drive SHIFT / PITCH and Tone FDBK / DECAY (Mix stays
 * MIX); Shift, Pitch and Decay show their value while turning, then the
 * caption again (insert_caption_tick). Drive types use the definition names
 * DRIVE / TONE / MIX. */
static void ins_captions(uint8_t *p,int mode) {
    static const char *const filter_caption[3]={"","RES","ENV"};
    static const char *const shift_caption[3]={"SHIFT","FDBK",""};
    static const char *const reso_caption[3]={"PITCH","DECAY",""};
    for(unsigned i=1;i<4;i++) {
        uint8_t *w=insert_knob(p,i);char *to=(char *)w+0xf8;
        const char *from=ins_is_filter(mode)?filter_caption[i-1]:ins_is_shift(mode)?shift_caption[i-1]:
            ins_is_reso(mode)?reso_caption[i-1]:mode==15 && i==2?"CURVE":"";
        do {*to++=*from;}while(*from++);
        insert_knob_text(w,1);
    }
}
/* Picking a filter type opens its cutoff (LP top, HP bottom, BP/DJ centre).
 * Changing family loads that family's defaults for Drive/Tone/Mix, so a drive
 * never inherits a cutoff and Env always starts at centre (off). Entering the
 * shifter starts at +14 Hz, no feedback, half mix; the resonator at C2, 1 s
 * decay, 60% mix. Types inside the shifter or the resonator keep their
 * values; moving between them (same SPEC group, different meanings) loads
 * the other's defaults. */
static void ins_type_defaults(uint8_t *p,unsigned ch,int old,int next) {
    static const int16_t open_cutoff[4]={1000,500,0,500};
    int values[3]={-1,-1,-1};
    if(ins_is_filter(next)) {
        values[0]=open_cutoff[next-5];
        if(!ins_is_filter(old)){values[1]=300;values[2]=500;}
    } else if(ins_is_shift(next)) {
        if(!ins_is_shift(old)){values[0]=750;values[1]=0;values[2]=500;}
    } else if(ins_is_reso(next)) {
        if(!ins_is_reso(old)){values[0]=167;values[1]=547;values[2]=600;} /* C2, ~1 s */
    } else if(next==15) {
        /* SAT: about 11 dB of drive on the Soft curve, fully wet. */
        if(old!=15){values[0]=300;values[1]=0;values[2]=1000;}
    } else if(ins_group_of(old) || old==15) {
        values[0]=350;values[1]=650;values[2]=1000;
    }
    for(unsigned i=0;i<3;i++) {
        if(values[i]<0)continue;
        ins_commit(ch,INS_DRIVE+i,values[i]);
        ((void (*)(void *,unsigned,int,unsigned))0x08127b85u)(insert_knob(p,i+1),INS_DRIVE+i,values[i],1);
    }
    ins_captions(p,next);
    for(unsigned i=1;i<4;i++)((void (*)(void *,unsigned,int,unsigned))0x08127b85u)
        (insert_knob(p,i),INS_DRIVE+i-1,fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,INS_DRIVE+i-1),1);
}
/* Commit a new type from the stored one, as the encoder and group button do. */
static void ins_set_type(uint8_t *p,unsigned ch,int stored,int mode) {
    /* Picking a type on a fresh track (stored 0, INSRT unlit) keeps it Off. */
    if(stored==0 && fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,INS_ON))ins_commit(ch,INS_ON,0);
    /* Commit directly (the same native setter the 0x6e edit event reaches),
     * so the knobs re-formatted below already see the new mode. */
    ins_commit(ch,INS_MODE,mode);
    ((void (*)(void *,unsigned,int,unsigned))0x08127b85u)(insert_knob(p,0),INS_MODE,mode,1);
    ins_type_defaults(p,ch,stored==0 || stored==2?1:stored,mode);
    ins_group_bind(p,ch);
    ins_chord_bind(p,ch);
}
/* F6: CHRD's chord on the free knob beside Output (right page, top right encoder),
 * shown only for CHRD. Its text is always the chord name. */
static void ins_chord_bind(uint8_t *p,unsigned ch) {
    uint8_t *w=insert_knob(p,5);
    if(ch<12 && insert_ui()->active==1 && fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,INS_MODE)==13) {
        w[0xf8]=0;
        int value=fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,INS_CHORD);
        ((void (*)(void *,unsigned,int,unsigned))0x08127b85u)(w,INS_CHORD,value,1);
        *(uint16_t *)(w+0x32)=(uint16_t)ch;w[0x30]=w[0x2d4]=0;
        learn_bind(w,ch,INS_CHORD,0);
    } else {w[0x30]=w[0x2d4]=1;learn_bind(w,ch,0,0);}
}
/* One chord per 400 raw encoder units, no acceleration, stops at each end
 * (as the type knob). */
static void ins_chord_turn(uint8_t *w,int delta) {
    unsigned ch=*(uint16_t *)(w+0x32);
    if(ch>=12 || *(uint16_t *)(w+0x94)!=INS_CHORD || w[0x30] || w[0x2d4] || !delta)return;
    struct insert_ui *ui=insert_ui();int old=*(int *)(w+0x98),hi=(int)INS_CHORD_COUNT-1;
    if(old<0)old=0;
    if(old>hi)old=hi;
    unsigned key=ch|(INS_CHORD<<8);int f=ui->select_fraction;
    if(ui->select_ch!=key || ui->select_value!=old || (delta<0 && f>0) || (delta>0 && f<0))f=0;
    ui->select_ch=key;ui->select_value=old;
    if((old==0 && delta<0)||(old==hi && delta>0)){ui->select_fraction=0;return;}
    if(delta>400)delta=400;
    if(delta< -400)delta=-400;
    int total=f+delta,step=total/400,next=old+step;
    ui->select_fraction=total-step*400;
    if(next<0)next=0;
    if(next>hi)next=hi;
    if(next==old)return;
    ins_commit(ch,INS_CHORD,next);
    ((void (*)(void *,unsigned,int,unsigned))0x08127b85u)(w,INS_CHORD,next,1);
    ui->select_value=next;
}
/* Hardware encoder events contain travel, not a single +/-1 choice.
 * Accumulate 400 raw units per mode, with no speed acceleration. Cap each
 * message before accumulation so a burst cannot skip intermediate modes.
 * This follows the native edit/bind path but bypasses enum cursor scaling. */
unsigned insert_mode_turn(uint8_t *p,uint8_t *w,int delta) {
    unsigned ch=*(uint16_t *)(w+0x32);
    if(ch>=12 || *(uint16_t *)(w+0x94)!=INS_MODE || w[0x30] || w[0x2d4] || !delta)return 0;
    struct insert_ui *ui=insert_ui();int stored=*(int *)(w+0x98);
    unsigned group=ins_group_of(stored);
    int old=(int)ins_order_index(stored),last=(int)ins_order_n[group]-1;
    int f=ui->select_fraction;
    if(ui->select_ch!=ch || ui->select_value!=stored ||
       (delta<0 && f>0) || (delta>0 && f<0))f=0;
    ui->select_ch=ch;ui->select_value=stored;
    if((old==0 && delta<0)||(old==last && delta>0)) {ui->select_fraction=0;return 0;}
    if(delta>400)delta=400;
    if(delta< -400)delta=-400;
    int total=f+delta,step=total/400,next=old+step;
    ui->select_fraction=total-step*400;
    if(next<0)next=0;
    if(next>last)next=last;
    if((next==0 && total<0)||(next==last && total>0))ui->select_fraction=0;
    if(next==old)return 0;
    ins_set_type(p,ch,stored,ins_order[group][next]);
    ui->select_value=*(int *)(w+0x98);
    return 1;
}
/* The group button cycles DRV (to CLIP) -> FLTR (to LP) -> SPEC (to SHFT). */
static void ins_group_bind(uint8_t *p,unsigned ch) {
    static const char *const names[3]={"DRV","FLTR","SPEC"};
    uint8_t *w=ins_group_button(p);
    if(!w)return;
    const char *name=names[ins_group_of(fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,INS_MODE))];
    toggle_bind(w,INS_GROUP_KNOB(p),ch,INS_GROUP,0,1,name,name);
}
static void ins_group_tap(uint8_t *p,unsigned ch) {
    static const uint8_t next_first[3]={5,9,1};
    if(ch>=12)return;
    int stored=fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,INS_MODE);
    insert_ui()->select_ch=0xffffffffu;
    ins_set_type(p,ch,stored,next_first[ins_group_of(stored)]);
}
/* Drive's text in filter modes, after the native knob formatter (all six of
 * its call sites go through here): Cutoff in Hz, DJ as OFF / LP / HP, also
 * while turning. Other knobs are untouched. */
static char *ins_put_uint(char *t,unsigned v) {
    char d[10];unsigned n=0;
    do {d[n++]=(char)('0'+v%10u);v/=10u;}while(v && n<10);
    while(n)*t++=d[--n];
    return t;
}
static char *ins_put_hz(char *t,float hz) {
    unsigned v=(unsigned)(hz+.5f);
    if(v<1000u)return ins_put_uint(t,v);
    unsigned c=(v+50u)/100u;
    if(c<100u){t=ins_put_uint(t,c/10u);*t++='.';t=ins_put_uint(t,c%10u);}
    else t=ins_put_uint(t,(v+500u)/1000u); /* 10K, not 10.0K */
    *t++='K';return t;
}
static float ins_ui_exp2(float x) {
    int e=(int)x;if((float)e>x)e--;
    float f=x-(float)e,p=1.f+f*(.69314718f+f*(.24022651f+f*(.05550411f+f*.00961813f)));
    union{float f;uint32_t u;} v={p};v.u+=(uint32_t)e<<23;return v.f;
}
/* F4: SPEC Shift / Pitch / Decay show their value while turning (the edit
 * paths format with caption 0), and the caption again ~1 s after the last
 * turn; a rebinding in that second keeps the value. */
#define INS_CAPTION_MS 1000u
static struct insert_group_ui *ins_caption_state(void) {
    backup_enable();PWR_CR1|=1u<<8;
    return INS_GROUP_UI->magic==INS_GROUP_MAGIC?INS_GROUP_UI:0;
}
/* Caption slot k (1..3 insert Drive/Tone/Mix) -> its knob. */
static uint8_t *ins_caption_knob(uint8_t *p,unsigned k) {return insert_knob(p,k);}
static const char *const ins_note_names[12]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
void insert_knob_text(uint8_t *w,unsigned caption) {
    ((void (*)(void *,unsigned))0x081278b1u)(w,caption);
    unsigned id=*(uint16_t *)(w+0x94),ch=*(uint16_t *)(w+0x32);
    if(ch<12 && id==INS_CHORD) {
        static const char *const chords[INS_CHORD_COUNT]={"MIN9","MAJ9","MIN7","MAJ7","SUS","5THS","4THS","DIM"};
        int v=*(int *)(w+0x98);
        ((void (*)(void *,const char *))0x0813fe4bu)(w+0xa0,chords[v>=0 && v<(int)INS_CHORD_COUNT?v:0]);
        return;
    }
    if(ch>=12 || id<INS_DRIVE || id>INS_MIX)return;
    int mode=fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,INS_MODE);
    if(ins_is_filter(mode) ? id!=INS_DRIVE : !ins_is_spec(mode))return;
    if(ins_is_spec(mode)) {
        /* F6: all three SPEC knobs (also FDBK and MIX, which keep the
         * native value text) go back to their caption ~1 s after a change. */
        struct insert_group_ui *g=ins_caption_state();
        uint32_t now=*(volatile uint32_t *)0x3001eb3cu;
        unsigned k=0;
        if(g)for(unsigned i=1;i<4;i++)if(insert_knob(g->page,i)==w)k=i;
        if(caption) {
            /* Binding: the caption (already drawn), unless this knob was
             * just turned. */
            if(!k || !(g->caption_mask>>k&1u) || (int32_t)(now-g->caption_due[k-1])>=0)return;
        } else if(k){g->caption_mask|=1u<<k;g->caption_due[k-1]=now+INS_CAPTION_MS;}
    }
    int v=*(int *)(w+0x98);
    char text[16],*t=text;
    if(id==INS_MIX || (id==INS_TONE && ins_is_shift(mode))) {
        /* F6: SPEC FDBK and MIX in percent (0..1000 = 0..100%). */
        t=ins_put_uint(t,(unsigned)((v<0?0:v)+5)/10u);*t++='%';
    } else if(ins_is_reso(mode) && id==INS_TONE) {
        /* Decay T60: 50MS .. 950MS, 1.0S .. 12S (same curve as the DSP). */
        float s=.05f*ins_ui_exp2((float)v*(7.9068906f*.001f));
        if(s<.995f)t=ins_put_uint(t,(unsigned)(s*1000.f+.5f)),*t++='M';
        else if(s<9.95f){unsigned c=(unsigned)(s*10.f+.5f);t=ins_put_uint(t,c/10u);*t++='.';t=ins_put_uint(t,c%10u);}
        else t=ins_put_uint(t,(unsigned)(s+.5f));
        *t++='S';
    } else if(ins_is_reso(mode)) {
        /* Pitch: note name, C1..C7 in semitones (same steps as the DSP). */
        int note=24+(int)((float)v*(72.f/1000.f)+.5f);
        const char *name=ins_note_names[note%12];
        while(*name)*t++=*name++;
        t=ins_put_uint(t,(unsigned)(note/12-1));
    } else if(ins_is_shift(mode)) {
        /* Shift in Hz: 0 in the centre dead zone, else signed (RING shows
         * the magnitude), one decimal below 10 Hz. Same curve as the DSP. */
        int d=v-500;
        float u=(float)(d<0?-d:d)/500.f-.02f;
        if(u<=0.f)*t++='0';
        else {
            float hz=.1f*ins_ui_exp2(u*(14.6f/.98f));
            if(mode!=11)*t++=d<0?'-':'+';
            if(hz<9.95f){unsigned c=(unsigned)(hz*10.f+.5f);t=ins_put_uint(t,c/10u);*t++='.';t=ins_put_uint(t,c%10u);}
            else t=ins_put_hz(t,hz);
        }
    } else if(mode==8) {
        int d=v-500;
        if(d>=-10 && d<=10){*t++='O';*t++='F';*t++='F';}
        else {
            float u=((float)(d<0?-d:d)/500.f-.02f)/.98f;
            *t++=d<0?'L':'H';*t++='P';*t++=' ';
            t=ins_put_hz(t,d<0?20000.f*ins_ui_exp2(u*-8.643856f):20.f*ins_ui_exp2(u*8.965784f));
        }
    } else t=ins_put_hz(t,20.f*ins_ui_exp2((float)v*.009965784f));
    *t=0;
    ((void (*)(void *,const char *))0x0813fe4bu)(w+0xa0,text);
}
/* From the periodic UI tick: once the last turn is ~1 s old, the knob
 * shows its caption again (native caption formatting, same widget). */
void insert_caption_tick(uint8_t *pages) {
    struct insert_group_ui *g=ins_caption_state();
    if(!g || !g->caption_mask)return;
    uint32_t now=*(volatile uint32_t *)0x3001eb3cu;
    for(unsigned k=1;k<4;k++) {
        if(!(g->caption_mask>>k&1u) || (int32_t)(now-g->caption_due[k-1])<0)continue;
        g->caption_mask&=~(1u<<k);
        insert_knob_text(ins_caption_knob(g->page,k),1); /* native caption */
        pages[0x38]=pages[0x39]=1;
    }
}

unsigned insert_track_event(uint8_t *p,uint32_t *ev) {
    struct insert_ui *ui=insert_ui();
    if(ui->active==1 && *(uint16_t *)(p+0xbc9c)<12 && (uint16_t)ev[0]==0x32) {
        int encoder=(int16_t)ev[3];
        unsigned ch=*(uint16_t *)(p+0xbc9c);
        if(ch<12 && encoder>=0 && encoder<4) {
            unsigned group=*(uint32_t *)(p+0xebbc)!=0;
            unsigned i=group?4u+(unsigned)encoder:(unsigned)encoder;
            int delta=(int16_t)ev[4];
            if(i==0)insert_mode_turn(p,insert_knob(p,0),delta);
            /* F7: the chord knob (slot 5) is drawn top right, which is the
             * right page's third encoder (0/2 top row, 1/3 bottom row). */
            else if(i==6)ins_chord_turn(insert_knob(p,5),delta);
            else if(i<5) {
                ui->select_ch=0xffffffffu;
                ((unsigned (*)(void *,int))0x08127d51u)(insert_knob(p,i),delta);
            }
        }
        return 0;
    }
    return ((unsigned (*)(void *,void *))0x08133195u)(p,ev);
}
unsigned insert_track_local(uint8_t *p,uint32_t *ev) {
    unsigned type=(uint16_t)ev[0];
    if(type==0x16a && insert_ui()->active==1 && ((ev[3]>=INS_MODE && ev[3]<=INS_OUTPUT) || ev[3]==INS_ON || ev[3]==INS_GROUP || ev[3]==INS_CHORD)) {
        /* Let native focus routing see a member of the corresponding native
         * bank. The original parameter event remains untouched. */
        uint32_t focus[6];for(unsigned i=0;i<6;i++)focus[i]=ev[i];
        focus[3]=ev[3]==INS_OUTPUT || ev[3]==INS_ON || ev[3]==INS_GROUP || ev[3]==INS_CHORD?0xda:4;
        return gate_track_local(p,focus);
    }
    if(type==0x6e || type==0x3c || type==0x3d) {
        unsigned id=type==0x6e?ev[3]:ev[4];uint16_t ch=(uint16_t)ev[2];
        if(id==INS_GROUP){if(insert_ui()->active==1)ins_group_tap(p,ch);return 0;}
        if(((id>=INS_MODE && id<=INS_OUTPUT)||id==INS_ON||id==INS_CHORD) && ch<12) {
            int value=(int)(type==0x6e?ev[4]:ev[3]);
            /* Switching a fresh track On starts the CLIP it shows. */
            if(id==INS_ON && value && !fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,INS_MODE))ins_commit(ch,INS_MODE,1);
            ((void (*)(void *,uint16_t *,unsigned,int,unsigned))0x08124b45u)
                ((void *)0x300173d0u,&ch,id,value,0);
            return 0;
        }
    }
    return gate_track_local(p,ev);
}
