#pragma once
// AAC, for music over Wi-Fi: over the air the phone wants to send it so (stream 102), and without it refuses all of the car's sound, voices too (its
// log, logi73: "Error in creating formats for type 102 / media"). LIVI offers the same. One stream at a time, 44100 Hz, two channels. One thread only.
#ifdef __cplusplus
extern "C" {
#endif
enum { MusicPart=1024 };                                  // samples of a packet, for each channel
int music_open(void);                                     // 0 is good
// to: room for 2*MusicPart. Returns the samples for each channel, 0 for the first packet of a stream, or below 0 an error
int music_take_packet(const unsigned char *p,unsigned n,short *to);
#ifdef __cplusplus
}
#endif
