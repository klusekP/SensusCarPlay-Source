/* music.c - see music.h. Code from FAAD2 is copyright (c) Nero AG, www.nero.com. GPL-2.0-or-later (third_party/faad2). */
#include "music-port.h"
#include "neaacdec.h"
#include "music.h"
#include <string.h>
/* Its memory: taken from the front. Given back only when it is the last one, as with what faad2 takes while it reads a packet. All of it is new
   with each stream, so what is left behind by a broken one does not stay. */
static long long pool[160000/8];
static size_t used,whole;                                 /* whole: with the first good packet behind it */
void *music_take(size_t n) {
    const size_t k=(n+7)/8;                               /* one more in front: how long it is */
    if(n>sizeof pool || used+k+1>sizeof pool/sizeof *pool) return 0;
    long long *b=pool+used;
    *b=(long long)k; used+=k+1;
    return b+1;
}
void music_give(void *p) {
    long long *b=(long long*)p-1;
    if(p && b+1+*b==pool+used) used=(size_t)(b-pool);
}
static NeAACDecHandle d;
int music_open(void) {
    static unsigned char plain[2]={0x12,0x10};             /* LC, 44100 Hz, two channels */
    unsigned long rate=0; unsigned char channels=0;
    d=0; used=whole=0;
    NeAACDecHandle h=NeAACDecOpen();
    if(!h) return -100;
    NeAACDecConfigurationPtr c=NeAACDecGetCurrentConfiguration(h);
    c->defObjectType=LC; c->outputFormat=FAAD_FMT_16BIT; c->downMatrix=0;
    if(!NeAACDecSetConfiguration(h,c)) return -101;
    if(NeAACDecInit2(h,plain,sizeof plain,&rate,&channels)<0) return -102;
    if(rate!=44100 || channels!=2) return -103;
    d=h;
    return 0;
}
int music_take_packet(const unsigned char *p,unsigned n,short *to) {
    NeAACDecFrameInfo i; void *out=to;
    if(!d) return -104;
    /* Broken packets make it take its buffers again and leave the old ones behind */
    if(whole && used>whole+4000 && music_open()) return -106;
    memset(&i,0,sizeof i);
    NeAACDecDecode2(d,&i,(unsigned char*)p,n,&out,2*MusicPart*sizeof *to);
    if(!whole) whole=used;
    if(i.error) return -(int)i.error;
    if(i.samples && (i.channels!=2 || i.samples>2*MusicPart)) return -105;
    return (int)(i.samples/2);
}
