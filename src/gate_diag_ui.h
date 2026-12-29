#include "gate_diag_shared.h"
static void gate_ux_reset(void);
static volatile struct gate_ui_diag *gd_ui(void) {
    backup_enable();PWR_CR1|=1u<<8;
    if(GD_UI->magic!=GD_UI_MAGIC) {
        volatile uint32_t *p=(volatile uint32_t *)GD_UI;
        for(unsigned i=0;i<sizeof(*GD_UI)/4;i++)p[i]=0;
        gate_ux_reset();
        GD_UI->magic=GD_UI_MAGIC;
    }
    return GD_UI;
}
static void gd_track_bind(uint8_t *w) {gd_ui()->track_knob=(uint32_t)w;}
struct gd_line {char *s;unsigned n;};
static void gd_char(struct gd_line *p,char c){if(p->n<53)p->s[p->n++]=c;p->s[p->n]=0;}
static void gd_string(struct gd_line *p,const char *s){while(*s)gd_char(p,*s++);}
static void gd_uint(struct gd_line *p,unsigned n){char s[10];unsigned k=0;do{s[k++]=(char)('0'+n%10);n/=10;}while(n);while(k)gd_char(p,s[--k]);}
static void gd_db(struct gd_line *p,int v,unsigned off) {
    if(off && v<=-96000){gd_string(p,"OFF");return;}
    if(v<-120000){gd_string(p,"<-120");return;}
    if(v>999000)v=999000;
    if(v<0){gd_char(p,'-');v=-v;}
    unsigned n=((unsigned)v+50u)/100u;gd_uint(p,n/10u);gd_char(p,'.');gd_uint(p,n%10u);
}
/* Log conversion is diagnostic formatting only; Gate's conversion is untouched. */
int gate_diag_db(float a) {
    if(!(a>0.f && a<1e12f))return -999000;
    union{float f;uint32_t u;} v={a};int e=(int)((v.u>>23)&255)-127;
    v.u=(v.u&0x7fffffu)|0x3f800000u;
    float z=(v.f-1.f)/(v.f+1.f),z2=z*z;
    float db=6.020599913f*(float)e+17.37177928f*z*(1.f+z2*(1.f/3.f+z2/5.f));
    return (int)(db*1000.f);
}
static int gd_snapshot(int ch,struct gate_audio_diag *out) {
    if(ch<0 || ch>=12)return 0;
    volatile const struct gate_audio_diag *d=&GD_AUDIO[ch];
    uint32_t seq=d->seq;if(!seq || (seq&1u) || d->magic!=GD_AUDIO_MAGIC)return 0;
    out->magic=d->magic;out->seq=seq;out->threshold=d->threshold;
    out->left=d->left;out->right=d->right;out->env=d->env;out->gain=d->gain;out->events=d->events;
    __asm volatile("dmb" ::: "memory");
    return d->seq==seq && d->magic==GD_AUDIO_MAGIC;
}
struct gd_glyph {char c;uint8_t r[7];};
static const struct gd_glyph gd_font[]={
 {'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},{'2',{14,17,1,2,4,8,31}},
 {'3',{30,1,1,14,1,1,30}},{'4',{2,6,10,18,31,2,2}},{'5',{31,16,16,30,1,1,30}},
 {'6',{14,16,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},{'8',{14,17,17,14,17,17,14}},
 {'9',{14,17,17,15,1,1,14}},{'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},
 {'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},
 {'H',{17,17,17,31,17,17,17}},
 {'F',{31,16,16,30,16,16,16}},{'G',{14,17,16,23,17,17,15}},{'I',{14,4,4,4,4,4,14}},
 {'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},{'M',{17,27,21,21,17,17,17}},
 {'N',{17,25,25,21,19,19,17}},{'O',{14,17,17,17,17,17,14}},{'P',{30,17,17,30,16,16,16}},
 {'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},{'S',{15,16,16,14,1,1,30}},
 {'T',{31,4,4,4,4,4,4}},{'U',{17,17,17,17,17,17,14}},{'V',{17,17,17,17,17,10,4}},
 {'W',{17,17,17,21,21,21,10}},{'X',{17,17,10,4,10,17,17}},{'-',{0,0,0,31,0,0,0}},
 {'.',{0,0,0,0,0,6,6}},{'%',{25,25,2,4,8,19,19}},{'(',{2,4,8,8,8,4,2}},
 {')',{8,4,2,2,2,4,8}},{'<',{1,2,4,8,4,2,1}},{':',{0,6,6,0,6,6,0}},{'Y',{17,17,10,4,4,4,4}},{'Z',{31,1,2,4,8,16,31}},{'J',{7,2,2,2,2,18,12}}
};
