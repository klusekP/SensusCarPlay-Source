#pragma once
// Opus, for voices over Wi-Fi: over the air the phone wants it for calls, and without it refuses all of the car's sound (its log, logi61 and logi71:
// "Error in creating formats for type 100 / telephony"). LIVI offers it in the same places. Used by one thread only.
#ifdef __cplusplus
extern "C" {
#endif
enum { SpeechMost=5760, SpeechFrame=1275 };               // samples of the longest packet, 120 ms at 48 kHz; bytes of the largest one of ours
// which: 0 the main stream, 1 the second. rate: what comes out, 8000, 12000, 16000, 24000 or 48000, one channel. 0 is good
int speech_open(int which,int rate);
// p 0: a packet is lost, room samples are made up. Returns samples, or below 0 an error
int speech_take(int which,const unsigned char *p,unsigned n,short *to,unsigned room);
int speech_mic(int rate);
// samples: 10 or 20 ms or another length that Opus has. Returns bytes, or below 0 an error
int speech_give(const short *from,unsigned samples,unsigned char *to,unsigned room);
#ifdef __cplusplus
}
#endif
