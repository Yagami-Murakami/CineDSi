// CineDSi 0.28.8: nucleo em ITCM (JPEG -> tela, nivelador de som, zoom e escolha do servidor)
typedef unsigned char u8; typedef unsigned short u16; typedef short s16; typedef unsigned int u32; typedef int s32;
#define J   0x2137e6c
#define I(o) (*(volatile s32*)(J+(o)))
#define HUFF 0x690
#define YB  ((u8*)0x2ff4e40)
#define CBB ((u8*)0x2ff4dc0)
#define CRB ((u8*)0x2ff4e00)
#define likely(x) __builtin_expect(!!(x),1)
#define unlikely(x) __builtin_expect(!!(x),0)
typedef struct { u32 buf; s32 cnt; const u8 *p,*end; } B;
typedef struct { const u8 *dc,*ac; const s16 *fac; const u16 *dq; s32 pred; } C;
extern int orig(u16*dst);
extern void coltab(void);
extern void *memset(void*,int,unsigned);
static const u8 dz[80] __attribute__((aligned(4)))={0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5,12,19,26,33,40,48,41,34,27,20,13,6,7,14,21,28,35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51,58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63,
 63,63,63,63,63,63,63,63,63,63,63,63,63,63,63,63};

#define FILL() do{ while(cnt<=24){ u32 _b=0; if(likely(p<end)){ _b=*p; if(unlikely(_b==0xff)){ if(p+1<end&&p[1]==0) p+=2; else _b=0; } else p++; } buf|=_b<<(24-cnt); cnt+=8; } }while(0)
// p para no marcador; dali em diante entram zeros

static __attribute__((noinline)) int hslow(const u8*h,u32 buf){   // codigos com mais de 9 bits: devolve simbolo<<8|tamanho
    const u32*mx=(const u32*)(h+0x604); const s32*dl=(const s32*)(h+0x64c); u32 t=buf>>16; int s=10;
    while(s<17&&t>=mx[s]) s++;
    if(s>=17) return -1;
    u32 c=(buf>>(32-s))+dl[s]; if(c>255) return -1;
    return h[0x400+c]<<8|s;
}
#define HUFFSYM(h,sym) do{ u32 _c=(h)[buf>>23]; int _s; if(likely(_c!=255)){ _s=(h)[0x500+_c]; sym=(h)[0x400+_c]; } else { _s=hslow(h,buf); if(_s<0) return -1; sym=_s>>8; _s&=255; } buf<<=_s; cnt-=_s; }while(0)
#define EXT(v,s) do{ v=buf>>(32-(s)); if(!(buf>>31)) v-=(1<<(s))-1; buf<<=(s); cnt-=(s); }while(0)

// devolve o ultimo indice zigzag usado (0 = so DC); -1 = erro
static __attribute__((noinline)) int block(B*b,C*c,s16*d){
    u32 buf=b->buf; s32 cnt=b->cnt; const u8*p=b->p,*end=b->end; int s,k,last=0;
    if(cnt<16) FILL();
    HUFFSYM(c->dc,s);
    if(s){ int v; if(s>11) return -1; if(cnt<s) FILL(); EXT(v,s); c->pred+=v; }
    const u8*ac=c->ac; const s16*fac=c->fac; const u16*dq=c->dq;
    d[0]=c->pred*dq[0];
    k=1;
    do{
        if(cnt<16) FILL();
        int r=fac[buf>>23];
        if(likely(r)){ k+=(r>>4)&15; s=r&15; buf<<=s; cnt-=s; u32 z=dz[k]; d[z]=(r>>8)*dq[z]; last=k++; }
        else{ int rs; HUFFSYM(ac,rs); s=rs&15; r=rs>>4;
            if(!s){ if(rs!=0xf0) break; k+=16; }
            else{ int v; k+=r; if(cnt<s) FILL(); EXT(v,s); u32 z=dz[k]; d[z]=v*dq[z]; last=k++; } }
    }while(k<64);
    b->buf=buf; b->cnt=cnt; b->p=p; return last;
}
static __attribute__((noinline)) int skip(B*b,C*c){    // so avanca o fluxo
    u32 buf=b->buf; s32 cnt=b->cnt; const u8*p=b->p,*end=b->end; int s,k;
    if(cnt<16) FILL();
    HUFFSYM(c->dc,s);
    if(s){ int v; if(s>11) return -1; if(cnt<s) FILL(); EXT(v,s); c->pred+=v; }
    const u8*ac=c->ac; const s16*fac=c->fac; k=1;
    do{
        if(cnt<16) FILL();
        int r=fac[buf>>23];
        if(likely(r)){ k+=((r>>4)&15)+1; s=r&15; buf<<=s; cnt-=s; }
        else{ int rs; HUFFSYM(ac,rs); s=rs&15; r=rs>>4;
            if(!s){ if(rs!=0xf0) break; k+=16; }
            else{ k+=r+1; if(cnt<s) FILL(); buf<<=s; cnt-=s; } }
    }while(k<64);
    b->buf=buf; b->cnt=cnt; b->p=p; return 0;
}
// IDCT inteira igual a da stb_image (mesmas constantes), com atalhos quando faltam frequencias altas
#define F(x) ((int)((x)*4096+((x)<0?-0.5:0.5)))
#define ODD(a7,a5,a3,a1) int p3=a7+a3,p4=a5+a1,p1=a7+a1,p2=a5+a3,p5=(p3+p4)*F(1.175875602);\
  int t0=a7*F(0.298631336),t1=a5*F(2.053119869),t2=a3*F(3.072711026),t3=a1*F(1.501321110);\
  p1=p5+p1*F(-0.899976223);p2=p5+p2*F(-2.562915447);p3*=F(-1.961570560);p4*=F(-0.390180644);t3+=p1+p4;t2+=p2+p3;t1+=p2+p4;t0+=p1+p3;
#define EVEN(s0,s2,s4,s6) int e1=(s2+s6)*F(0.5411961),e2=e1+s6*F(-1.847759065),e3=e1+s2*F(0.765366865),g0=(s0+s4)<<12,g1=(s0-s4)<<12;\
  int x0=g0+e3,x3=g0-e3,x1=g1+e2,x2=g1-e2;
#define ODD2(a3,a1) int t0,t1,t2,t3;{int p5=(a3+a1)*F(1.175875602),p1=p5+a1*F(-0.899976223),p2=p5+a3*F(-2.562915447),q3=a3*F(-1.961570560),q4=a1*F(-0.390180644);\
  t3=a1*F(1.501321110)+p1+q4;t2=a3*F(3.072711026)+p2+q3;t1=p2+q4;t0=p1+q3;}
#define EVEN2(s0,s2) int e1=(s2)*F(0.5411961),e3=(s2)*(F(0.5411961)+F(0.765366865)),g0=(s0)<<12;int x0=g0+e3,x3=g0-e3,x1=g0+e1,x2=g0-e1;
static inline u32 clp(int v){ v>>=17; if(unlikely((u32)v>255)) v=(~v)>>31&255; return v; }
#define OUTC(k) x0+=k;x1+=k;x2+=k;x3+=k; v[0]=(x0+t3)>>10;v[56]=(x0-t3)>>10;v[8]=(x1+t2)>>10;v[48]=(x1-t2)>>10;v[16]=(x2+t1)>>10;v[40]=(x2-t1)>>10;v[24]=(x3+t0)>>10;v[32]=(x3-t0)>>10;
#define OUTR x0+=65536+(128<<17);x1+=65536+(128<<17);x2+=65536+(128<<17);x3+=65536+(128<<17);\
  o[0]=clp(x0+t3);o[7]=clp(x0-t3);o[1]=clp(x1+t2);o[6]=clp(x1-t2);o[2]=clp(x2+t1);o[5]=clp(x2-t1);o[3]=clp(x3+t0);o[4]=clp(x3-t0);
static __attribute__((noinline)) void idct4(u8*o,int st,s16*d){   // so 4x4 frequencias baixas
    int V[64]; int*v=V; int i;
    for(i=0;i<4;i++,d++,v++){
        int a1=d[8],a2=d[16],a3=d[24];
        if(!(a1|a2|a3)){ int c=d[0]<<2; v[0]=v[8]=v[16]=v[24]=v[32]=v[40]=v[48]=v[56]=c; continue; }
        EVEN2(d[0],a2) ODD2(a3,a1) OUTC(512)
    }
    for(i=0,v=V;i<8;i++,v+=8,o+=st){
        EVEN2(v[0],v[2]) ODD2(v[3],v[1]) OUTR
    }
}
static __attribute__((noinline)) void idct8(u8*o,int st,s16*d){
    int V[64]; int*v=V; int i;
    for(i=0;i<8;i++,d++,v++){
        int a1=d[8],a2=d[16],a3=d[24],a4=d[32],a5=d[40],a6=d[48],a7=d[56];
        if(!(a1|a2|a3|a4|a5|a6|a7)){ int c=d[0]<<2; v[0]=v[8]=v[16]=v[24]=v[32]=v[40]=v[48]=v[56]=c; continue; }
        EVEN(d[0],a2,a4,a6) ODD(a7,a5,a3,a1) OUTC(512)
    }
    for(i=0,v=V;i<8;i++,v+=8,o+=st){
        EVEN(v[0],v[2],v[4],v[6]) ODD(v[7],v[5],v[3],v[1]) OUTR
    }
}
static inline void clear(s16*d){ register u32 a asm("r4")=0,b asm("r5")=0,c asm("r6")=0,e asm("r7")=0; int n=4; u32*q=(u32*)d;
    asm volatile("1: stmia %0!,{r4-r7}\n stmia %0!,{r4-r7}\n subs %1,%1,#1\n bne 1b":"+r"(q),"+r"(n):"r"(a),"r"(b),"r"(c),"r"(e):"cc","memory"); }
static inline int put(B*b,C*c,s16*d,u8*o,int st){
    int k=block(b,c,d); if(unlikely(k<0)) return -1;
    if(k==0){ int v=((d[0]+4)>>3)+128; if((u32)v>255) v=(~v)>>31&255; u32 w=v*0x01010101u; int i; for(i=0;i<8;i++,o+=st){ ((u32*)o)[0]=w; ((u32*)o)[1]=w; } d[0]=0; return 0; }
    if(k<=9) idct4(o,st,d); else idct8(o,st,d);
    clear(d); return 0;
}
#define RT ((const u16*)0x2ff6740)
#define GT ((const u16*)0x2ff6140)
#define BT ((const u16*)0x2ff5b40)
#define RI ((const s16*)0x2ff5940)
#define BI ((const s16*)0x2ff5740)
#define GR ((const s32*)0x2ff5340)
#define GB ((const s32*)0x2ff4f40)
#ifndef DITHER
#define DITHER 1
#endif
#if DITHER
#define D00 -1
#define D01 3
#define D10 5
#define D11 1
#else
#define D00 0
#define D01 0
#define D10 0
#define D11 0
#endif
#define PX(y,k) ({ const u8*_y=(const u8*)(y); u32 _i=*_y; (u32)r[_i+k]|g[_i+k]|b[_i+k]; })
static inline __attribute__((always_inline)) void burst(u16*d,const u32*q){
    asm volatile("ldmia %1,{r2-r9}\n stmia %0,{r2-r9}"::"r"(d),"r"(q):"r2","r3","r4","r5","r6","r7","r8","r9","memory"); }
#if DITHER
#define NOD 2
#else
#define NOD 0
#endif
// 16x2 pontos por vez: r0=saida(8+8 palavras) r1=luma r2=cb r3=cr (cb alinhado a 8)
#define PAIR(a,b,ka,kb,o) "ldrb r8,[r1,#" #a "]\n ldrb r9,[r1,#" #b "]\n add r8,r8,#" #ka "\n add r9,r9,#" #kb "\n mov r8,r8,lsl#1\n mov r9,r9,lsl#1\n"\
 "ldrh r10,[r6,r8]\n ldrh r11,[r6,r9]\n ldrh r12,[r7,r8]\n ldrh lr,[r7,r9]\n ldrh r8,[r5,r8]\n ldrh r9,[r5,r9]\n"\
 "orr r10,r10,r12\n orr r11,r11,lr\n orr r10,r10,r8\n orr r11,r11,r9\n orr r10,r10,r11,lsl#16\n str r10,[r0,#" #o "]\n"
#define ROW2(name,a,b,c,d) __attribute__((naked,noinline)) static void name(u32*o,const u8*y,const u8*cb,const u8*cr){ asm volatile(\
 "push {r4-r11,lr}\n ldr r4,=0x2ff4f40\n 1:\n ldrb r5,[r2],#1\n ldrb r6,[r3],#1\n add r7,r4,#0x400\n ldr r8,[r4,r5,lsl#2]\n ldr r7,[r7,r6,lsl#2]\n"\
 "add r5,r4,r5,lsl#1\n add r6,r4,r6,lsl#1\n add r5,r5,#0x800\n add r6,r6,#0xa00\n ldrsh r5,[r5]\n ldrsh r6,[r6]\n add r7,r7,r8\n mov r7,r7,asr#12\n"\
 "add r5,r4,r5,lsl#1\n add r6,r4,r6,lsl#1\n add r7,r4,r7,lsl#1\n add r5,r5,#0xc00\n add r6,r6,#0x1800\n add r7,r7,#0x1400\n"\
 PAIR(0,1,a,b,0) PAIR(16,17,c,d,32) "add r0,r0,#4\n add r1,r1,#2\n tst r2,#7\n bne 1b\n pop {r4-r11,pc}\n .ltorg"); }
#if DITHER
ROW2(row2D,-1,3,5,1)
ROW2(row2N,2,2,2,2)
#else
ROW2(row2D,0,0,0,0)
ROW2(row2N,0,0,0,0)
#endif
static inline __attribute__((always_inline)) void conv(u16*dst,int rows,int two,const int D){
    const u8*y=YB; const u8*cb=CBB,*cr=CRB; int j; u32 L[16];
    for(j=0;j<rows;){
        int i; u32*o=L;
        if(two){ if(D) row2D(L,y,cb,cr); else row2N(L,y,cb,cr); y+=16; cb+=8; cr+=8; }
        else for(i=0;i<8;i++){
            u32 u=*cb++,v=*cr++;
            const u16*r=RT+RI[v],*b=BT+BI[u],*g=GT+((GR[v]+GB[u])>>12)+256;
            if(j&1){ u32 a0=PX(y,(D?D10:NOD)),a1=PX(y+1,(D?D11:NOD)); o[0]=a0|a1<<16; }
            else { u32 a0=PX(y,(D?D00:NOD)),a1=PX(y+1,(D?D01:NOD)); o[0]=a0|a1<<16; }
            y+=2; o++;
        }
        burst(dst,L);
        if(two){ if(j+1<rows) burst(dst+256,L+8); y+=16; dst+=512; j+=2; } else { dst+=256; j++; }
    }
}
static __attribute__((noinline)) void convD(u16*d,int r,int t){ conv(d,r,t,1); }
static __attribute__((noinline)) void convN(u16*d,int r,int t){ conv(d,r,t,0); }
#ifndef LT
#define LT 3700
#define AT 4
#define RATIO 7
#define PK 50000
#endif
#define TIMED (*(volatile u8*)0x218c8a4)
#define TICK  (*(volatile u32*)0x20e3b20)
#define TICK0 (*(volatile u32*)0x218c8a8)
__attribute__((section(".text.entry"))) int decode(u16*dst){
    const u32*s=*(const u32**)J; int w=s[0],h=s[1],i;
    if(I(0x47cc)||I(0x47f0)!=3||w<256||w>512||(u32)(h-1)>191||I(0x47f4)!=0||I(0x47f8)!=1||I(0x47fc)!=2||I(0x47ec)==3||!(I(0x47e8)|I(0x47e4))
       ||I(0x46a0)!=2||(u32)(I(0x46a4)-1)>1||I(0x46e8)!=1||(u32)(I(0x46ec)-1)>1||I(0x46ec)>I(0x46a4)||I(0x4730)!=1||I(0x4734)!=I(0x46ec)
       ||(w==256&&*(volatile s32*)0x213c88c<=20000)) return w==256?orig(dst):w>256?0:-1;   // largo que nao sei ler: erro limpo, nunca o caminho antigo
    if(!*(volatile u8*)0x213c890) coltab();
    int v=I(0x46a4),cv=I(0x46ec),mh=v*8,mx=I(0x468c),my=I(0x4690),c0=((w-256)/2+8)>>4,top=(192-h)>>1;
    if(c0>mx-16) c0=mx-16;
    if(top) memset(dst,0,top*512);
    if(top+h<192) memset(dst+(top+h)*256,0,(192-top-h)*512);
    dst+=top*256;
    B b; C c[3]; s16 d[64] __attribute__((aligned(8)));
    const int dith=(h==192||*(volatile s32*)0x22006e8==0);   // sem pontilhado quando a tela vai ampliar
    b.buf=0;b.cnt=0;b.p=(const u8*)s[0xac/4];b.end=(const u8*)s[0xb0/4];
    for(i=0;i<3;i++){ int o=0x469c+0x48*i; int td=I(o+0x10),ta=I(o+0x14),tq=I(o+0xc);
        c[i].dc=(const u8*)(J+4+HUFF*td); c[i].ac=(const u8*)(J+0x1a44+HUFF*ta); c[i].fac=(const s16*)(J+0x3684+0x400*ta); c[i].dq=(const u16*)(J+0x3484+0x80*tq); c[i].pred=0; }
    clear(d);
    int ri=I(0x4804),todo=ri?ri:0x7fffffff,y,x,left=h;
    for(y=0;y<my&&left>0;y++,left-=mh){
        if(TIMED&&TICK-TICK0>14) return 0;
        u16*o=dst; int rows=left<mh?left:mh;
        for(x=0;x<mx;x++){
            if((u32)(x-c0)<16){
                if(put(&b,c,d,YB,16)||put(&b,c,d,YB+8,16)) return 0;
                if(v==2&&(put(&b,c,d,YB+128,16)||put(&b,c,d,YB+136,16))) return 0;
                if(likely(cv==1)){ if(put(&b,c+1,d,CBB,8)||put(&b,c+2,d,CRB,8)) return 0; }
                else for(i=0;i<2;i++){      // 4:2:2 gravado como 2x2+1x2: usa uma linha de cor a cada duas
                    u32 t[32]; u32*q=(u32*)(i?CRB:CBB); int n;
                    if(put(&b,c+1+i,d,(u8*)t,8)||put(&b,c+1+i,d,(u8*)(t+16),8)) return 0;
                    for(n=0;n<8;n++){ q[2*n]=t[4*n]; q[2*n+1]=t[4*n+1]; }
                }
                if(dith) convD(o,rows,v==2); else convN(o,rows,v==2); o+=16;
            }else{
                for(i=0;i<v*2;i++) if(skip(&b,c)) return 0;
                for(i=0;i<cv;i++) if(skip(&b,c+1)) return 0;
                for(i=0;i<cv;i++) if(skip(&b,c+2)) return 0;
            }
            if(unlikely(--todo<=0)){
                const u8*p=b.p; while(p+1<b.end&&!(p[0]==0xff&&p[1]!=0&&p[1]!=0xff)) p++;
                if(p+1<b.end&&(p[1]&0xf8)==0xd0) p+=2; else if(!(y==my-1&&x==mx-1)) return 0;
                b.p=p; b.buf=0; b.cnt=0; c[0].pred=c[1].pred=c[2].pred=0; todo=ri;
            }
        }
        dst+=mh*256;
    }
    { const u8*p=b.p; while(p+1<b.end&&!(p[0]==0xff&&p[1]!=0&&p[1]!=0xff)) p++;
      u32*ss=(u32*)s; if(p+1<b.end){ I(0x47c4)=(I(0x47c4)&~255)|p[1]; ss[0xac/4]=(u32)(p+2); } else { I(0x47c4)|=255; ss[0xac/4]=(u32)b.end; } }
    return 1;
}

// ---- ligacoes com o aplicativo
#define MODE (*(volatile s32*)0x22006e8)
#define RES  (*(volatile s32*)0x20d1044)
static u32 wide=0;
u32 openwrap(u32 a,u32 b){            // abre o fluxo: no Zoom pede 192 linhas de verdade
    volatile s32*t=(volatile s32*)(0x20cb5a4+0x20); s32 w=t[1],br=t[3];
    wide=(MODE==1&&RES==2);
    if(wide){ t[1]=512; t[3]=740000; }
    u32 r=((u32(*)(u32,u32))0x207a07c)(a,b);
    t[1]=w; t[3]=br; return r;
}
void onmode(void){                    // trocou o modo de tela
    ((void(*)(void))0x20836dd)();
    if(*(volatile u32*)0x2231b28==0&&RES==2&&(MODE==1)!=wide){ s32 p=*(volatile s32*)0x21905e0; *(volatile s32*)0x21905d8=p<0?0:p; }
}
u32 voltouch(u32 x){                  // linha dos botoes Tela / Som
    volatile s32*g=(volatile s32*)0x20d10a8;
    if(x<0xa0) return 0x400;
    if(*g>3) *g=0;                    // depois do 4x volta ao 1x
    return 0x40;
}

// ---- som: corta grave que o alto-falante nao toca, nivela (4:1) e segura os picos
static s32 a_lp=0,a_env=300,a_g=1024;                 // ganho em 1/1024
static inline s32 lg(u32 x){ int z=31-__builtin_clz(x|1); return z*256+(s32)(((x|1)<<(31-z)<<1)>>24); }   // log2 em 1/256
static inline s32 ex(s32 l){ int z=l>>8; return z>=8?(256+(l&255))<<(z-8):(256+(l&255))>>(8-z); }
void audio(s16*p,s32 n,s32 vol){
    if(*(volatile s32*)0x20d10d0){ ((void(*)(s16*,s32,s32))0x207a470)(p,n,vol); return; }
    s32 lp=a_lp,env=a_env,g=a_g; if(vol<1) vol=1; if(vol>4) vol=4;
    while(n>0){
        s32 m=n<64?n:64,i,pk=0,sum=0;
        for(i=0;i<m;i++){ s32 x=p[i]; lp+=((x<<8)-lp)>>5; x-=lp>>8; if(x>32767)x=32767; if(x<-32768)x=-32768; p[i]=x; if(x<0)x=-x; sum+=x; if(x>pk)pk=x; }
        if(m==64){ sum>>=6; if(sum>env) env+=((sum-env)>>AT)+1; else env-=(env-sum)>>8; if(env<16) env=16; }
        s32 l=((LT-160*4+vol*160)-lg(env))*RATIO>>3, mx=256*2+vol*224, c=lg(PK)-lg(pk);
        if(l>mx) l=mx;
        if(l<0) l=0;
        if(l>c) l=c;
        s32 t=ex(l+2560), st=t<=g?(t-g)*(m==64?1:0):(t-g)>>3, q=g<<6;
        for(i=0;i<m;i++){ q+=st; s32 y=p[i]*(q>>6)>>10,a=y<0?-y:y;
            if(a>24000){ s32 d=a-24000; a=d>=16384?32192:24000+d-(s32)((u32)(d*d)>>15); y=y<0?-a:a; }
            p[i]=y; }
        g=q>>6; if(g<64) g=64; p+=m; n-=m;
    }
    a_lp=lp; a_env=env; a_g=g;
}

// ---- servidor escolhido pelo usuario: botao Y na tela de entrada ou sd:/CineDSi/servidor.txt
#define DATA __attribute__((section(".data"),aligned(4)))
#define FOPEN  ((void*(*)(const char*,const char*))0x20aa155)
#define FREAD  ((u32(*)(void*,u32,u32,void*))0x20aa1a5)
#define FCLOSE ((int(*)(void*))0x20aa00f)
#define FPRINT ((int(*)(void*,const char*,...))0x20aa18f)
static const char sfile[]="sd:/CineDSi/servidor.txt";
const char menu[]="\n A  Quick Connect\n X  Usuario e senha\n Y  Servidor\n B  Sair\n\n HTTPS direto no DSi.\n Confira a data do DSi.";
DATA char host[64]="";                             // so o nome (DNS e certificado)
DATA char url[80]="Sem servidor: aperte Y";        // https://nome[:porta]; url+8 vai no cabecalho Host
static int srvset(const char*s){                   // aceita [https://]nome[:porta][/]
    char h[64]; u32 n=0,port=443,i;
    while(*s==' ') s++;
    for(i=0;i<8&&(s[i]|(i<5?32:0))=="https://"[i];i++);
    if(i==8) s+=8;
    for(;;s++){ char c=*s; if(c>='A'&&c<='Z') c+=32;
        if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='.')) break;
        if(n>=63) return 0;
        h[n++]=c; }
    if(n<3||h[0]=='.'||h[0]=='-') return 0;
    if(*s==':'){ for(port=0,s++,i=0;*s>='0'&&*s<='9';s++,i++) if(i<5) port=port*10+*s-'0'; else return 0;
        if(!port||port>65535) return 0; }
    if(*s&&*s!='/'&&*s!=' '&&*s!='\r'&&*s!='\n') return 0;
    h[n]=0; for(i=0;i<=n;i++) host[i]=h[i];
    *(volatile u32*)0x2076c58=0x200|(port>>8)<<16|(port&255)<<24;
    char*u=url; for(i=0;i<8;i++) *u++="https://"[i];
    for(i=0;i<n;i++) *u++=h[i];
    if(port!=443){ static const u16 pw[5]={10000,1000,100,10,1}; int on=0; *u++=':';
        for(i=0;i<5;i++){ char c='0'; while(port>=pw[i]){ port-=pw[i]; c++; } if(c!='0') on=1; if(on) *u++=c; } }
    *u=0;
    // a sessao salva so vale para o servidor em que foi criada
    u32 a=2166136261u,b=5381; for(u=url+8;*u;u++){ a=(a^(u8)*u)*16777619u; b=b*33+(u8)*u; }
    char*p=(char*)0x20bcd94+9,*q=(char*)0x20bcdbc+9;
    for(i=0;i<16;i++) p[4+i]=q[4+i]="0123456789abcdef"[((i<8?a:b)>>(28-(i&7)*4))&15];
    return 1;
}
u32 sesload(void){                                 // inicio: le o servidor e depois a sessao
    char b[128]; u32 n=0; void*f=FOPEN(sfile,"rb");
    if(f){ n=FREAD(b,1,127,f); FCLOSE(f); }
    b[n]=0; const char*s=b; if(n>3&&(u8)b[0]==0xef) s+=3;
    if(!n||!srvset(s)) return 0;
    return ((u32(*)(void))0x207a221)();
}
u32 logkeys(void){                                 // teclas da tela de entrada
    u32 k=((u32(*)(void))0x209f025)();
    if((k&0x800)||(!host[0]&&(k&0x401))){
        char b[0x54]; volatile u32*t=(volatile u32*)0x2084f50; volatile u8*fl=(volatile u8*)0x22006ec; u32 ot=*t; u8 of=*fl;
        memset(b,0,sizeof b); *t=(u32)"Servidor (ex: meu.site.org)"; *fl=1;
        u32 r=((u32(*)(char*,u32))0x2084e4d)(b,0); *t=ot; *fl=of;
        if(r&&b[0]){
            if(!srvset(b)) ((void(*)(const char*))0x2084df9)("Endereco invalido");
            else{
                ((void(*)(void))0x2077cd8)(); *(volatile u8*)0x20f0d84=0;   // fecha a conexao e esquece o DNS
                void*f=FOPEN(sfile,"wb"); int ok=0; if(f){ ok=FPRINT(f,"%s\n",url)>0; if(FCLOSE(f)) ok=0; }
                if(!ok) ((void(*)(const char*))0x2084df9)("Nao gravou servidor.txt");
            }
        }
        return 0x2000;                             // so redesenha a tela
    }
    return k;
}
