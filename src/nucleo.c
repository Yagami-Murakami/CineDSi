// CineDSi 0.28.9: nucleo em ITCM (JPEG -> tela, nivelador de som, zoom, escolha do servidor e RAM sempre cheia)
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
// ---- rede: ChaCha20-Poly1305 e copia desalinhada em ITCM (mesmo resultado do mbedTLS, em menos tempo)
typedef unsigned long long u64;
#define AL32 __attribute__((aligned(4)))
#define QA(a,b,c,d,ra,rd) "add " a "," a "," b ",ror #" ra "\n eor " d "," a "," d ",ror #" rd "\n add " c "," c "," d ",ror #16\n eor " b "," c "," b ",ror #" ra "\n"
#define QB(a,b,c,d) "add " a "," a "," b ",ror #20\n eor " d "," a "," d ",ror #16\n add " c "," c "," d ",ror #24\n eor " b "," c "," b ",ror #20\n"
#define QR(a,b,c,d) QA(a,b,c,d,"25","24") QB(a,b,c,d)
// x0-x7=r0-r7, x8/x10=r8, x9/x11=r9, x12-x15=r10,r11,r12,lr; b guardado girado 7, d girado 8 (somem as rotacoes soltas)
#define DR QR("r0","r4","r8","r10") QR("r1","r5","r9","r11") "strd r8,[sp,#0]\n ldrd r8,[sp,#8]\n" QR("r2","r6","r8","r12") QR("r3","r7","r9","lr") \
 QR("r0","r5","r8","lr") QR("r1","r6","r9","r10") "strd r8,[sp,#8]\n ldrd r8,[sp,#0]\n" QR("r2","r7","r8","r11") QR("r3","r4","r9","r12")
__attribute__((naked,noinline)) static void ccblk(const u32*st,u32*ks){ asm volatile(
 "push {r0,r1,r4-r11,lr}\n sub sp,sp,#20\n"
 "ldr r8,[r0,#40]\n ldr r9,[r0,#44]\n str r8,[sp,#8]\n str r9,[sp,#12]\n mov r1,#5\n str r1,[sp,#16]\n"
 "ldr r10,[r0,#48]\n ldr r11,[r0,#52]\n ldr r12,[r0,#56]\n ldr lr,[r0,#60]\n ldr r8,[r0,#32]\n ldr r9,[r0,#36]\n ldmia r0,{r0-r7}\n"
 "mov r4,r4,ror #7\n mov r5,r5,ror #7\n mov r6,r6,ror #7\n mov r7,r7,ror #7\n mov r10,r10,ror #8\n mov r11,r11,ror #8\n mov r12,r12,ror #8\n mov lr,lr,ror #8\n"
 "1:\n" DR DR
 "str r9,[sp,#4]\n ldr r9,[sp,#16]\n subs r9,r9,#1\n str r9,[sp,#16]\n ldr r9,[sp,#4]\n bne 1b\n"
 "strd r8,[sp,#0]\n ldr r8,[sp,#24]\n stmia r8!,{r0-r3}\n ldr r9,[sp,#20]\n"                       // r8=ks r9=st
 "ldmia r9!,{r0-r3}\n str r9,[sp,#20]\n ldr r9,[r8,#-16]\n add r0,r0,r9\n ldr r9,[r8,#-12]\n add r1,r1,r9\n ldr r9,[r8,#-8]\n add r2,r2,r9\n ldr r9,[r8,#-4]\n add r3,r3,r9\n stmdb r8,{r0-r3}\n"
 "ldr r9,[sp,#20]\n ldmia r9!,{r0-r3}\n add r4,r0,r4,ror #25\n add r5,r1,r5,ror #25\n add r6,r2,r6,ror #25\n add r7,r3,r7,ror #25\n stmia r8!,{r4-r7}\n"
 "ldmia r9!,{r0-r3}\n ldmia sp,{r4-r7}\n add r0,r0,r4\n add r1,r1,r5\n add r2,r2,r6\n add r3,r3,r7\n stmia r8!,{r0-r3}\n"
 "ldmia r9,{r0-r3}\n add r0,r0,r10,ror #24\n add r1,r1,r11,ror #24\n add r2,r2,r12,ror #24\n add r3,r3,lr,ror #24\n stmia r8!,{r0-r3}\n"
 "add sp,sp,#28\n pop {r4-r11,pc}\n"); }
// xor de 64 bytes no proprio lugar; d alinhado para baixo, desvio k: gira a chave em vez dos dados
#define X4(l,r) "ldmia r1!,{r4-r7}\n ldmia r0,{r8-r11}\n eor r8,r8,r3,lsr #" r "\n eor r8,r8,r4,lsl #" l "\n eor r9,r9,r4,lsr #" r "\n eor r9,r9,r5,lsl #" l "\n eor r10,r10,r5,lsr #" r "\n eor r10,r10,r6,lsl #" l "\n eor r11,r11,r6,lsr #" r "\n eor r11,r11,r7,lsl #" l "\n stmia r0!,{r8-r11}\n mov r3,r7\n"
#define XF(name,l,r) __attribute__((naked,noinline)) static u32 name(u32*d,const u32*ks,u32 z,u32 prev){ asm volatile("push {r4-r11,lr}\n" X4(l,r) X4(l,r) X4(l,r) X4(l,r) "mov r0,r3\n pop {r4-r11,pc}"); }
XF(xor1,"8","24") XF(xor2,"16","16") XF(xor3,"24","8")
__attribute__((naked,noinline)) static u32 xor0(u32*d,const u32*ks,u32 z,u32 prev){ asm volatile("push {r4-r11,lr}\n mov r2,#4\n"
 "1: ldmia r1!,{r4-r7}\n ldmia r0,{r8-r11}\n subs r2,r2,#1\n eor r8,r8,r4\n eor r9,r9,r5\n eor r10,r10,r6\n eor r11,r11,r7\n stmia r0!,{r8-r11}\n bne 1b\n mov r0,#0\n pop {r4-r11,pc}"); }
int ccupd(u32*c,u32 n,const u8*in,u8*out){           // = mbedtls_chacha20_update
    u32 pos=c[32]; u8*kb=(u8*)(c+16);
    while(n&&pos<64){ *out++=*in++^kb[pos++]; n--; }
    if(n>=64&&in==out){
        u32 K[16] __attribute__((aligned(8))); u32 k=(u32)out&3,prev=0; u32*d=(u32*)(out-k);
        u32 (*const f)(u32*,const u32*,u32,u32)=k==0?xor0:k==1?xor1:k==2?xor2:xor3;
        do{ ccblk(c,K); c[12]++; prev=f(d,K,0,prev); d+=16; n-=64; }while(n>=64);
        out=(u8*)d; for(pos=0;pos<k;pos++) out[pos]^=((u8*)K)[64-k+pos];
        out+=k; in=out; memset(K,0,64); pos=64;
    }
    while(n){ u32 m=n<64?n:64; ccblk(c,c+16); c[12]++; for(pos=0;pos<m;pos++) out[pos]=in[pos]^kb[pos]; in+=m; out+=m; n-=m; }
    c[32]=pos; return 0;
}
void ppblk(u32*c,u32 nb,const u8*in,u32 pad){        // = poly1305_process
    u32 h0=c[8],h1=c[9],h2=c[10],h3=c[11],h4=c[12];
    const u32 r0=c[0],r1=c[1],r2=c[2],r3=c[3],s1=r1+(r1>>2),s2=r2+(r2>>2),s3=r3+(r3>>2);
    const u32 k=(u32)in&3,sr=k*8,sl=32-sr; const u32*p=(const u32*)(in-k); u32 w=k?*p++:0;
    while(nb--){
        u32 a0,a1,a2,a3; u64 d0,d1,d2,d3;
        if(k==1){ u32 x0=p[0],x1=p[1],x2=p[2],x3=p[3]; a0=w>>8|x0<<24; a1=x0>>8|x1<<24; a2=x1>>8|x2<<24; a3=x2>>8|x3<<24; w=x3; }
        else if(k){ u32 x0=p[0],x1=p[1],x2=p[2],x3=p[3]; a0=w>>sr|x0<<sl; a1=x0>>sr|x1<<sl; a2=x1>>sr|x2<<sl; a3=x2>>sr|x3<<sl; w=x3; }
        else { a0=p[0]; a1=p[1]; a2=p[2]; a3=p[3]; }
        p+=4;
        asm("adds %0,%0,%5\n adcs %1,%1,%6\n adcs %2,%2,%7\n adcs %3,%3,%8\n adc %4,%4,%9":"+r"(h0),"+r"(h1),"+r"(h2),"+r"(h3),"+r"(h4):"r"(a0),"r"(a1),"r"(a2),"r"(a3),"r"(pad):"cc");
        d0=(u64)h0*r0+(u64)h1*s3+(u64)h2*s2+(u64)h3*s1;
        d1=(u64)h0*r1+(u64)h1*r0+(u64)h2*s3+(u64)h3*s2+h4*s1;
        d2=(u64)h0*r2+(u64)h1*r1+(u64)h2*r0+(u64)h3*s3+h4*s2;
        d3=(u64)h0*r3+(u64)h1*r2+(u64)h2*r1+(u64)h3*r0+h4*s3;
        h4=h4*r0;
        d1+=(u32)(d0>>32); d2+=(u32)(d1>>32); d3+=(u32)(d2>>32); h4+=(u32)(d3>>32);
        u32 g=(h4>>2)+(h4&~3u); h4&=3;
        h0=d0;h1=d1;h2=d2;h3=d3;
        asm("adds %0,%0,%5\n adcs %1,%1,#0\n adcs %2,%2,#0\n adcs %3,%3,#0\n adc %4,%4,#0":"+r"(h0),"+r"(h1),"+r"(h2),"+r"(h3),"+r"(h4):"r"(g):"cc");
    }
    c[8]=h0;c[9]=h1;c[10]=h2;c[11]=h3;c[12]=h4;
}
// continuacao do memcpy quando origem e destino tem alinhamentos diferentes (antes: byte a byte)
#define CL(n,r,l) #n ": subs r2,r2,#32\n ldmia r1!,{r4-r11}\n mov r3,r12,lsr #" r "\n orr r3,r3,r4,lsl #" l "\n mov r4,r4,lsr #" r "\n orr r4,r4,r5,lsl #" l "\n mov r5,r5,lsr #" r "\n orr r5,r5,r6,lsl #" l "\n mov r6,r6,lsr #" r "\n orr r6,r6,r7,lsl #" l "\n mov r7,r7,lsr #" r "\n orr r7,r7,r8,lsl #" l "\n mov r8,r8,lsr #" r "\n orr r8,r8,r9,lsl #" l "\n mov r9,r9,lsr #" r "\n orr r9,r9,r10,lsl #" l "\n mov r10,r10,lsr #" r "\n orr r10,r10,r11,lsl #" l "\n mov r12,r11\n stmia r0!,{r3-r10}\n cmp r2,#32\n bge " #n "b\n"
__attribute__((naked)) void cpyodd(void*d,const void*s,u32 n){ asm volatile(
 "cmp r2,#40\n ldrlt pc,=0x209eafc\n b 5f\n"
 ".global cpyhalf\ncpyhalf:\n cmp r2,#40\n ldrlt pc,=0x209eac8\n"
 "5: tst r0,#1\n ldrneb r3,[r1],#1\n strneb r3,[r0],#1\n subne r2,r2,#1\n tst r0,#2\n beq 4f\n tst r1,#1\n ldreqh r3,[r1],#2\n streqh r3,[r0],#2\n ldrneb r3,[r1],#1\n strneb r3,[r0],#1\n ldrneb r3,[r1],#1\n strneb r3,[r0],#1\n sub r2,r2,#2\n"
 "4: push {r4-r11,lr}\n and lr,r1,#3\n bic r1,r1,#3\n ldr r12,[r1],#4\n cmp lr,#2\n beq 2f\n bgt 3f\n"
 CL(1,"8","24") "b 6f\n" CL(2,"16","16") "b 6f\n" CL(3,"24","8")
 "6: sub r1,r1,#4\n add r1,r1,lr\n pop {r4-r11,lr}\n cmp r2,#0\n bxeq lr\n ldr pc,=0x209ea34\n .ltorg"); }
u32 aeadupd(void*c,u32 n,const u8*in,u8*out){        // em pedacos: autenticacao e decifra aproveitam o mesmo dado no cache
    for(;;){ u32 m=n>1024?1024:n,r=((u32(*)(void*,u32,const u8*,u8*))0x206edd8)(c,m,in,out); n-=m; if(r||!n) return r; in+=m; out+=m; }
}
// ---- RAM sempre cheia
#define V32(a) (*(volatile u32*)(a))
#define V8(a)  (*(volatile u8*)(a))
#define TICKS  ((u32(*)(void))0x1ff28c4)            // 523655 Hz (so os 32 bits baixos)
#define PUMP   ((int(*)(int))0x2076778)
__attribute__((section(".data"))) u32 gfull=0,gtot=0,gt=0,gcost=7000;
// quanto a RAM pode encher agora (-1 = nao baixar). RAM grande: enche ate 448 KB do fim e repoe a cada 64 KB;
// parada no alto, baixa 1 registro a cada 10 s para o servidor nao derrubar a conexao (a folga e para isso)
int gate(void){
    const int cap=V32(0x20f0e00),cnt=V32(0x20f0df8); const u32 now=V32(0x20e3b20),tot=V32(0x20f0de8);
    if(cap<2<<20){                                  // RAM pequena: regra antiga
        const int t=V32(0x20f0df4); if(cnt>=t) V8(0x20f0ded)=1;
        gfull=0; return V8(0x20f0ded)&&cnt>(int)V32(0x20f0df0)?-1:t; }
    const int t=cap-(448<<10);
    if(gfull&&cnt<=t-(64<<10)) gfull=0;
    if(!gfull){ if(cnt<t) return t; gfull=1; gtot=tot; gt=now; return -1; }
    if(now-gt<(cap-cnt>224<<10?600u:1200u)) return -1;
    if(tot!=gtot){ gtot=tot; gt=now; return -1; }
    return cnt<cap-1024?cap:-1;
}
__attribute__((naked)) void pumpgate(void){ asm volatile(   // no meio da funcao de baixar: r0=espera, r6=&count
    "push {r0,r1}\n bl gate\n mov r4,r0\n pop {r0,r1}\n ldr r2,[r6]\n cmp r4,r2\n ldrle pc,=0x20768f8\n ldr r3,=0x20f0ded\n ldr pc,=0x20767c8\n .ltorg"); }
static u32 lastrec(void){                           // a proxima leitura pode fechar (e decifrar) o registro?
    const u8*s=(const u8*)0x20e42c0; const u32 l=*(const u32*)(s+0x8c); u32 n=16406;
    if(l>=5){ const u8*h=*(const u8*const*)(s+0x70); n=5+(h[3]<<8|h[4]); }
    return n<=l+10220;
}
#ifdef TRACE
static void tr(u32 a,u32 b,u32 c){ u32*p=(u32*)0x2d00000; u32 i=p[0]&0xffff; u32*q=p+4+i*4; q[0]=TICKS(); q[1]=a; q[2]=b; q[3]=c; p[0]=i+1; }
#define TR(a,b,c) tr(a,b,c)
#else
#define TR(a,b,c)
#endif
static u32 roomy2(u32 left){                                // sobra de tempo do quadro (us): da para baixar mais um pedaco?
    if((int)left<2500) return 0;
    if(lastrec()){                                  // quanto mais vazia a RAM, mais vale passar um pouco do tempo do quadro
        int f=((int)V32(0x20f0e00)-(int)V32(0x20f0df8)-(480<<10))>>8,n=gcost+400;   // f: quantos 1/4 KB faltam
        if(f>0) n-=f>5000?5000:f;                   // 1 ms por 250 KB que faltam, ate 5 ms
        if((int)left<n) return 0; }
    if(gate()<=(int)V32(0x20f0df8)) return 0;
    return ((u32(*)(void))0x20779d0)();
}
u32 roomy(u32 left){ u32 r=roomy2(left); TR(r?2:1,left|*(volatile u32*)0x20e434c<<16,V32(0x20f0df8)); return r; }
int pumpt(void){                                    // baixa e aprende quanto custa um registro inteiro
    u32 t=TICKS(); int r=PUMP(8);
    if(r>8192){ t=(TICKS()-t)*489>>8; if(t>12000) t=12000; gcost+=((int)(t-gcost))>>3; if((int)gcost<3500) gcost=3500; }
    TR(3,r,gcost);
    return r;
}
