// src/speech.h: a voice packed and unpacked again, at the rates the phone may choose; a lost packet; and nonsense.
// Writes ten packets at 24 kHz for tests/phone.py, each with its length in front.
#include "../src/speech.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
static double power(const std::vector<short> &v,double hz,int rate) { double a=0,b=0; const size_t from=v.size()/2,n=v.size()-from; for(size_t i=from;i<v.size();i++) { a+=v[i]*cos(2*M_PI*hz*i/rate); b+=v[i]*sin(2*M_PI*hz*i/rate); } return 2*sqrt(a*a+b*b)/n; }
int main(int,char **v) {
    short made[SpeechMost]; unsigned char box[SpeechFrame];
    assert(speech_take(0,box,10,made,SpeechMost)<0 && speech_give(made,480,box,sizeof box)<0);      // not opened
    FILE *f=fopen(v[1],"wb"); assert(f);
    for(int rate:{16000,24000}) for(int out:{16000,24000,48000}) for(int which:{0,1}) {
        assert(!speech_mic(rate) && !speech_open(which,out));
        std::vector<short> heard; const int size=rate/50;
        for(int k=0;k<60;k++) {
            short in[480]; for(int i=0;i<size;i++) in[i]=(short)(8000*sin(2*M_PI*400*(k*size+i)/rate));
            const int n=speech_give(in,size,box,sizeof box); assert(n>2 && n<400);
            if(rate==24000 && out==24000 && !which && k<10) { const unsigned char l[2]={(unsigned char)n,(unsigned char)(n>>8)}; fwrite(l,1,2,f); fwrite(box,1,n,f); }
            const int m=k==20 ? speech_take(which,0,0,made,out/50) : speech_take(which,box,n,made,SpeechMost); assert(m==out/50);
            heard.insert(heard.end(),made,made+m);
        }
        const double p=power(heard,400,out); printf("%d -> %d: %.0f of 8000\n",rate,out,p); assert(p>6000 && p<9500);
    }
    fclose(f);
    unsigned x=1; for(int k=0;k<20000;k++) { const unsigned n=1+(x>>7)%300; for(unsigned i=0;i<n;i++) box[i]=(unsigned char)((x=x*1103515245+12345)>>16); const int m=speech_take(0,box,n,made,SpeechMost); assert(m<=(int)SpeechMost); }
    puts("OK");
}
