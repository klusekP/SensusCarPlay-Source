/* speech.c - see speech.h. libopus by Xiph.Org and others, BSD licence (third_party/opus). */
#include "opus-port.h"
#include "opus.h"
#include "speech.h"
#ifdef __cplusplus
#error C only
#endif
/* No memory of the system's: libopus asks for one block for its large arrays, once, and nothing else. */
static long long scratch[120000/8+8];
void *opus_alloc_scratch(size_t n) { return n<=sizeof scratch ? scratch : 0; }
void *opus_alloc(size_t n) { (void)n; return 0; }
void *opus_realloc(void *p,size_t n) { (void)p; (void)n; return 0; }
void opus_free(void *p) { (void)p; }

static long long in[2][32768/8],out[65536/8];
static int in_good[2],out_good;
int speech_open(int which,int rate) {
    in_good[which]=0;
    if(opus_decoder_get_size(1)>(int)sizeof in[0]) return -100;
    const int e=opus_decoder_init((OpusDecoder*)in[which],rate,1);
    in_good[which]=!e;
    return e;
}
int speech_take(int which,const unsigned char *p,unsigned n,short *to,unsigned room) {
    if(!in_good[which]) return -101;
    return opus_decode((OpusDecoder*)in[which],p,(opus_int32)n,to,(int)room,0);
}
int speech_mic(int rate) {
    out_good=0;
    if(opus_encoder_get_size(1)>(int)sizeof out) return -100;
    OpusEncoder *o=(OpusEncoder*)out;
    int e=opus_encoder_init(o,rate,1,OPUS_APPLICATION_VOIP);
    if(!e) e=opus_encoder_ctl(o,OPUS_SET_BITRATE(rate>24000 ? 96000 : 48000));       /* as LIVI does */
    if(!e) e=opus_encoder_ctl(o,OPUS_SET_COMPLEXITY(2));                             /* the radio's processor has more to do than this */
    out_good=!e;
    return e;
}
int speech_give(const short *from,unsigned samples,unsigned char *to,unsigned room) {
    if(!out_good) return -101;
    return opus_encode((OpusEncoder*)out,from,(int)samples,to,(opus_int32)room);
}
