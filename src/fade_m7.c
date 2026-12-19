/* Clip fades, audio-core part (FADE.md). Linked into the loop payload
 * (src/loop7.ld, 0x0809A000).
 *
 * Stock's track player (allocated 0x5a8 bytes, 0x08056e20 / 0x08050cd8):
 * segments at +0x98, 40 bytes each, 32 at most ({+8 stream slot, +0x10
 * start, +0x18 end, +0x20 file offset}, ticks; +4 and +0xc unused), the one
 * being set at +0x59c (id 0x16b), the count at +0x598. Its parameter
 * messages are switched on id - 0x162 by the table at 0x0805749c; 0x169 and
 * 0x16a go nowhere in stock. Two voices, at +0x20 and +0x58, 0x38 bytes:
 * +0 on, +1 ending (the 256-sample fade after the segment's end), +4 slot,
 * +8 file position, +0x18 samples before it starts, +0x20 samples left to
 * the segment's end, +0x28 the stock ramp {value, from, to, steps left};
 * +2..3 and +0x10..0x17 unused (the constructor clears +0x10).
 *
 * The M4 sends, after a segment's offset, 0x169 when the segment lies in its
 * take's fade in (ticks: from the take's start to the segment's, low half;
 * the fade's length, high half) and 0x16a when it lies in its fade out
 * (from the segment's end to the take's end; the length). Both are kept in
 * the segment's unused words; 0x16b (a new segment) clears them first.
 *
 * When a voice starts a segment (stock 0x08056e34, its four calls come
 * here) the fade is turned into samples at the tempo then, on the voice:
 * +0x10 samples from the take's start to the segment's end (so that with
 * the samples left, r, the voice is base - r into the take), +2 the fade in
 * in units of 16 samples; +0x14 the samples from the segment's end to the
 * take's end and +0x16 the fade out, both in units of 16. After stock's
 * ramp (0x0805ce20, called once per voice and block) the block is scaled by
 * in(base - r) * out(tail + r), each a straight line from 0 to 1, linear
 * across the block. An ending voice keeps its gain: stock sets r to 0 at the
 * segment's end (the gain there) and leaves it on a stop (the gain then). */
#include <stdint.h>
#define PLAY_START ((void (*)(uint8_t *,void *,uint8_t *,uint8_t *const *))0x08056e35u)
#define RAMP_APPLY ((void (*)(void *,float *,float *,int))0x0805ce21u)
#define TR_SAMPLE  ((void (*)(int64_t *,const uint8_t *,const int64_t *))0x0804cba9u)
#define T_TIMEBASE 0x008u
#define P_VOICE_A  0x20u
#define P_VOICE_B  0x58u
#define SEG_IN     0x0cu
#define SEG_OUT    0x04u
#define V_FIN      0x02u     /* uint16, units of 16 samples */
#define V_BASE     0x10u     /* int32 */
#define V_TAIL     0x14u     /* uint16, units of 16 samples */
#define V_FOUT     0x16u     /* uint16, units of 16 samples */
#define V_LEFT     0x20u     /* int64 */
#define U16(p,o) (*(volatile uint16_t *)((p)+(o)))
#define I32(p,o) (*(volatile int32_t *)((p)+(o)))
#define W32(p,o) (*(volatile uint32_t *)((p)+(o)))

static int64_t sample_at(const uint8_t *T,int64_t tick) {
    int64_t s=0;
    TR_SAMPLE(&s,T+T_TIMEBASE,&tick);
    return s;
}
/* n samples in units of 16, 1..0xffff */
static unsigned units(int64_t n) {
    n=(n+8)>>4;
    return n<1 ? 1u : n>0xffff ? 0xffffu : (unsigned)n;
}

void fade_start(uint8_t *P,void *x,uint8_t *seg,uint8_t *const *Tp) {
    uint8_t *v=P+(P[P_VOICE_A] && !P[P_VOICE_B] ? P_VOICE_B : P_VOICE_A);   /* the voice stock takes */
    PLAY_START(P,x,seg,Tp);
    U16(v,V_FIN)=0;W32(v,V_TAIL)=0;
    if(!v[0])return;
    uint32_t in=W32(seg,SEG_IN),out=W32(seg,SEG_OUT);
    if(!in && !out)return;
    const uint8_t *T=*Tp;
    int64_t s,e;
    __builtin_memcpy(&s,seg+0x10,8);
    __builtin_memcpy(&e,seg+0x18,8);
    int64_t end=sample_at(T,e);
    unsigned lead=in&0xffffu,fin=in>>16,tail=out&0xffffu,fout=out>>16;
    if(fin && lead<fin) {
        int64_t t0=s-(int64_t)lead,a0=sample_at(T,t0),b=end-a0;
        I32(v,V_BASE)=b>0x7fffffff ? 0x7fffffff : (int32_t)b;
        U16(v,V_FIN)=(uint16_t)units(sample_at(T,t0+(int64_t)fin)-a0);
    }
    if(fout && tail<fout) {
        int64_t t1=e+(int64_t)tail,a1=sample_at(T,t1);
        U16(v,V_TAIL)=(uint16_t)(tail ? units(a1-end) : 0u);
        U16(v,V_FOUT)=(uint16_t)units(a1-sample_at(T,t1-(int64_t)fout));
    }
}

static float ramp_part(float x) {return x<0.f ? 0.f : x>1.f ? 1.f : x;}
static float gain_at(const uint8_t *v,unsigned fin,unsigned fout,int32_t r) {
    float g=1.f;
    if(fin)g=ramp_part((float)(I32(v,V_BASE)-r)/(float)(fin*16u));
    if(fout)g*=ramp_part((float)((int32_t)U16(v,V_TAIL)*16+r)/(float)(fout*16u));
    return g;
}

void fade_ramp(uint8_t *ramp,float *l,float *r,int n) {
    RAMP_APPLY(ramp,l,r,n);
    uint8_t *v=ramp-0x28;
    unsigned fin=U16(v,V_FIN),fout=U16(v,V_FOUT);
    if((!fin && !fout) || n<=0)return;
    /* an ending voice: stock set the samples left to 0 at the segment's end,
     * or left them where they were (a stop): its gain stays */
    int32_t left=0,lo=I32(v,V_LEFT),hi=I32(v,V_LEFT+4u);
    if(hi>=0)left=hi>0 || lo<0 ? 0x7fffffff : lo;
    float g0=gain_at(v,fin,fout,left),g1=v[1] ? g0 : gain_at(v,fin,fout,left-n);
    if(g0>=1.f && g1>=1.f)return;
    float d=(g1-g0)/(float)n,g=g0;
    for(int i=0;i<n;i++,g+=d) {
        l[i]*=g;
        if(r)r[i]*=g;
    }
}

/* Parameter messages, entered from stock's switch (its frame: r4 the
 * player, the value at sp+0x30); r2, r3 are free, as in stock's cases. */
__attribute__((naked)) void fade_msg_index(void) {   /* 0x16b: the next segment, its fades cleared */
    __asm volatile(
        "ldr r3,[sp,#0x30]\n"
        "cmp r3,#0x1f\n"
        "bhi 1f\n"
        "add r3,r3,r3,lsl #2\n"
        "add r3,r4,r3,lsl #3\n"
        "movs r2,#0\n"
        "str r2,[r3,#0x9c]\n"                   /* segment +4 */
        "str r2,[r3,#0xa4]\n"                   /* segment +0xc */
        "1: ldr r3,=0x080576a5\n"               /* stock's case */
        "bx r3\n"
        ".ltorg");
}
__attribute__((naked)) void fade_msg_in(void) {      /* 0x169 */
    __asm volatile(
        "ldr r3,[r4,#0x59c]\n"
        "ldr r2,[sp,#0x30]\n"
        "add r3,r3,r3,lsl #2\n"
        "add r3,r4,r3,lsl #3\n"
        "str r2,[r3,#0xa4]\n"
        "ldr r3,=0x08057251\n"                  /* the next message */
        "bx r3\n"
        ".ltorg");
}
__attribute__((naked)) void fade_msg_out(void) {     /* 0x16a */
    __asm volatile(
        "ldr r3,[r4,#0x59c]\n"
        "ldr r2,[sp,#0x30]\n"
        "add r3,r3,r3,lsl #2\n"
        "add r3,r4,r3,lsl #3\n"
        "str r2,[r3,#0x9c]\n"
        "ldr r3,=0x08057251\n"
        "bx r3\n"
        ".ltorg");
}
