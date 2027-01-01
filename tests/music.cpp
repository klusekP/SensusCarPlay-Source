// src/music.h: AAC that ffmpeg has packed comes out as it went in; a lost packet and nonsense do no harm.
// Arguments: a stream with ADTS heads (a tone of 440 Hz left, 1000 Hz right, 8000 loud); a file for tests/phone.py: twelve packets without heads, each with its length in front.
#include "../src/music.h"
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>
using Bytes=std::vector<unsigned char>;
static double power(const std::vector<short> &v,int side,double hz) { double a=0,b=0; const size_t n=v.size()/2,from=n/4; for(size_t i=from;i<n;i++) { a+=v[2*i+side]*cos(2*M_PI*hz*i/44100); b+=v[2*i+side]*sin(2*M_PI*hz*i/44100); } return 2*sqrt(a*a+b*b)/(n-from); }
int main(int,char **v) {
    Bytes all; FILE *f=fopen(v[1],"rb"); assert(f); for(int c;(c=fgetc(f))!=EOF;) all.push_back((unsigned char)c); fclose(f);
    std::vector<Bytes> parts;
    for(size_t i=0;i+7<all.size();) { assert(all[i]==0xff && (all[i+1]&0xf0)==0xf0); const unsigned head=all[i+1]&1 ? 7 : 9,n=(all[i+3]&3)<<11|all[i+4]<<3|all[i+5]>>5; assert(n>head && i+n<=all.size()); parts.emplace_back(all.begin()+i+head,all.begin()+i+n); i+=n; }
    assert(parts.size()>80);
    static short out[2*MusicPart];
    assert(music_take_packet(parts[0].data(),(unsigned)parts[0].size(),out)<0);          // not opened
    for(int round=0;round<3;round++) {                     // each stream starts anew, also after nonsense
        assert(!music_open());
        std::vector<short> heard;
        for(size_t i=0;i<parts.size();i++) {
            if(round==1 && i==40) continue;                // one is lost
            const int n=music_take_packet(parts[i].data(),(unsigned)parts[i].size(),out);
            assert(n==(i ? (int)MusicPart : 0));
            heard.insert(heard.end(),out,out+2*n);
        }
        const double left=power(heard,0,440),right=power(heard,1,1000),other=power(heard,0,1000);
        printf("round %d: %.0f and %.0f of 8000, the other side %.0f\n",round,left,right,other);
        if(round!=1) assert(left>7000 && left<9000 && right>7000 && right<9000 && other<200);
        unsigned x=7; Bytes bad;
        for(int k=0;k<30000;k++) {
            if(k&1) { bad=parts[k%parts.size()]; for(int j=0;j<3;j++) { x=x*1103515245+12345; bad[(x>>8)%bad.size()]^=(unsigned char)(x>>20); } }
            else { bad.resize(1+(x>>9)%700); for(auto &b:bad) b=(unsigned char)((x=x*1103515245+12345)>>16); }
            const int n=music_take_packet(bad.data(),(unsigned)bad.size(),out); assert(n<=(int)MusicPart);
            if(n<0 && k%16==0) assert(!music_open());
        }
    }
    assert(!music_open()); const auto t=std::chrono::steady_clock::now(); for(const Bytes &p:parts) music_take_packet(p.data(),(unsigned)p.size(),out);
    printf("%.1f ms for %zu packets\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count(),parts.size());
    f=fopen(v[2],"wb"); assert(f); for(int i=0;i<12;i++) { const unsigned n=(unsigned)parts[i].size(); fputc(n&255,f); fputc(n>>8,f); fwrite(parts[i].data(),1,n,f); } fclose(f);
    puts("OK");
}
