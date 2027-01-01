// src/questions.h with real sockets of this computer: a phone that looks for the internet asks a name server elsewhere, the radio takes that address, answers, and
// gives the test page. All addresses of the radio are 127.0.0.1 here, each with a port of its own.
#include <ihu/ihu.h>
#include "../src/questions.h"
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
static std::string said; static std::mutex m;
void ihu_log(const wchar_t *f,...) { std::lock_guard<std::mutex> l(m); va_list v; va_start(v,f); for(;*f;f++) { if(*f!='%') { said+=(char)*f; continue; } switch(*++f) { case 's': for(auto s=va_arg(v,const wchar_t*);*s;s++) said+=(char)*s; break; case 'u': said+=std::to_string(va_arg(v,unsigned)); break; case 'd': said+=std::to_string(va_arg(v,int)); break; default: va_arg(v,unsigned); } } va_end(v); said+='\n'; }
static bool has(const char *s) { std::lock_guard<std::mutex> l(m); return said.find(s)!=said.npos; }
DWORD GetTickCount() { return (DWORD)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); } void Sleep(DWORD ms) { usleep(ms*1000); } DWORD GetLastError() { return 0; }
HANDLE LoadLibraryW(const wchar_t*) { return (HANDLE)1; } BOOL CloseHandle(HANDLE) { return 1; }
static std::string disk; static bool on; static size_t at_;       // the one file
HANDLE CreateFileW(const wchar_t *n,DWORD,DWORD,void*,DWORD how,DWORD,HANDLE) { assert(std::wstring(n).find(L"name-servers")!=std::wstring::npos); if(how==CREATE_ALWAYS) { disk.clear(); on=true; } else if(!on) return INVALID_HANDLE_VALUE; at_=0; return (HANDLE)3; } BOOL DeleteFileW(const wchar_t*) { on=false; return 1; }
BOOL ReadFile(HANDLE,void *p,DWORD n,DWORD *k,void*) { *k=(DWORD)std::min<size_t>(n,disk.size()-at_); memcpy(p,disk.data()+at_,*k); at_+=*k; return 1; } BOOL WriteFile(HANDLE,const void *p,DWORD n,DWORD*,void*) { disk.append((const char*)p,n); return 1; }
int wsprintfW(wchar_t *to,const wchar_t*,...) { wcscpy(to,L"name-servers"); return 12; }
// ---- the radio's sockets
static std::map<std::pair<unsigned,unsigned>,unsigned> doors; static std::atomic<int> early{0},opened{0}; static int fault; static std::string wire; static std::vector<unsigned> added,gone;
enum { Raw=5000 };
static int s_start(WORD,void*) { return 0; } static int s_error() { return fault; }
static unsigned s_open(int,int type,int) { ++opened; return type==3 ? Raw : (unsigned)socket(AF_INET,type,0); }
static int s_close(unsigned s) { --opened; return s==Raw ? 0 : close((int)s); }
static int s_bind(unsigned s,const void *p,int) {
    const auto *b=(const unsigned char*)p; const unsigned ip=(unsigned)b[4]<<24|b[5]<<16|b[6]<<8|b[7],port=b[2]<<8|b[3];
    if(ip==lever::Ours && early++<4) { fault=10049; return -1; }      // the address is not ready yet
    if(s==Raw) return 0;
    sockaddr_in a={}; a.sin_family=AF_INET; a.sin_addr.s_addr=htonl(INADDR_LOOPBACK); socklen_t n=sizeof a; assert(!bind((int)s,(sockaddr*)&a,n) && !getsockname((int)s,(sockaddr*)&a,&n));
    std::lock_guard<std::mutex> l(m); doors[{ip,port}]=ntohs(a.sin_port); return 0;
}
static int s_listen(unsigned s,int n) { return listen((int)s,n); } static int s_control(unsigned s,long,unsigned*) { return s==Raw ? 0 : fcntl((int)s,F_SETFL,O_NONBLOCK); }
static unsigned s_accept(unsigned s,void *a,int *n) { socklen_t k=(socklen_t)*n; const int c=accept((int)s,(sockaddr*)a,&k); if(c>=0) ++opened; return (unsigned)c; }
static int s_recv(unsigned s,void *p,int n,int) { if(s!=Raw) return (int)recv((int)s,p,(size_t)n,0); std::lock_guard<std::mutex> l(m); const int k=(int)wire.size(); memcpy(p,wire.data(),(size_t)k); wire.clear(); return k ? k : -1; }
static int s_from(unsigned s,void *p,int n,int,void *a,int *k) { socklen_t z=(socklen_t)*k; return (int)recvfrom((int)s,p,(size_t)n,0,(sockaddr*)a,&z); }
static int s_to(unsigned s,const void *p,int n,int,const void *a,int k) { return (int)sendto((int)s,p,(size_t)n,0,(const sockaddr*)a,(socklen_t)k); } static int s_send(unsigned s,const void *p,int n,int) { return (int)send((int)s,p,(size_t)n,0); }
static int s_io(unsigned s,DWORD c,const void*,DWORD,void*,DWORD,DWORD*,void*,void*) { assert(s==Raw && c==0x98000001u); return 0; }
static unsigned n_address(unsigned ip,unsigned mask,unsigned card,unsigned *one,unsigned*) { assert(mask==~0u && card==5); added.push_back(ip); *one=70+(unsigned)added.size(); return 0; } static unsigned n_unaddress(unsigned c) { gone.push_back(c); return 0; }
void *GetProcAddressW(HANDLE,const wchar_t *n) { const std::map<std::wstring,void*> f={{L"WSAStartup",(void*)s_start},{L"socket",(void*)s_open},{L"bind",(void*)s_bind},{L"listen",(void*)s_listen},{L"accept",(void*)s_accept},{L"recv",(void*)s_recv},{L"recvfrom",(void*)s_from},{L"sendto",(void*)s_to},{L"send",(void*)s_send},
    {L"closesocket",(void*)s_close},{L"ioctlsocket",(void*)s_control},{L"WSAGetLastError",(void*)s_error},{L"WSAIoctl",(void*)s_io},{L"AddIPAddress",(void*)n_address},{L"DeleteIPAddress",(void*)n_unaddress}}; auto i=f.find(n); return i==f.end() ? (void*)n_address : i->second; }
// ---- the phone
static unsigned door(unsigned ip,unsigned port) { for(int i=0;i<300;i++) { { std::lock_guard<std::mutex> l(m); auto d=doors.find({ip,port}); if(d!=doors.end()) return d->second; } usleep(10000); } assert(!"no door"); return 0; }
static sockaddr_in to(unsigned port) { sockaddr_in a={}; a.sin_family=AF_INET; a.sin_port=htons((unsigned short)port); a.sin_addr.s_addr=htonl(INADDR_LOOPBACK); return a; }
static std::string ask(unsigned ip,const std::string &name) {
    const std::string q=std::string("\x12\x34\1\0\0\1\0\0\0\0\0\0",12)+name+std::string("\0\0\1\0\1",5); const int s=socket(AF_INET,SOCK_DGRAM,0); const sockaddr_in a=to(door(ip,53)); timeval t={0,400000}; setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof t);
    sendto(s,q.data(),q.size(),0,(const sockaddr*)&a,sizeof a); char b[600]; const ssize_t k=recv(s,b,sizeof b,0); close(s); return k>0 ? std::string(b,(size_t)k) : "";
}
static std::string get(const std::string &what) {
    const int s=socket(AF_INET,SOCK_STREAM,0); const sockaddr_in a=to(door(lever::Ours,80)); timeval t={3,0}; setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof t); if(connect(s,(const sockaddr*)&a,sizeof a)) { close(s); return ""; }
    send(s,what.data(),5,0); usleep(50000); send(s,what.data()+5,what.size()-5,0); std::string r; char b[600]; for(ssize_t k;(k=recv(s,b,sizeof b,0))>0;) r.append(b,(size_t)k); close(s); return r;
}
int main() {
    const std::string apple("\7captive\5apple\3com",18); const unsigned server=9u<<24|9<<16|9<<8|9,inner=198u<<24|18<<16|32<<8|2;
    // What a run that broke off has left
    disk=std::string("\x4d\0\0\0",4); on=true; questions::repair(L""); assert(gone==std::vector<unsigned>{77} && !on); gone.clear(); questions::repair(L""); assert(gone.empty());
    lever::card_=5; lever::inner_=inner; lever::state=lever::Working;
    std::thread t([]{ questions::run(0); }); usleep(100000); assert(!opened);                // nothing before the way is open
    lever::state=lever::Set;
    std::string r=ask(inner,apple); assert(r.size()==51 && r.substr(47)==std::string("\12\115\67\1",4)); assert(ask(lever::Ours,std::string("\3www\5apple\3com",14)).empty());        // to the radio itself
    r=ask(198u<<24|41<<16|4,apple); assert(r.size()==51); r=ask(202u<<24|12<<16|27<<8|33,apple); assert(r.size()==51);      // to one at the root of the internet
    std::string p(28,'\0'); p[0]=0x45; p[9]=17; p[16]=p[17]=p[18]=p[19]=9; p[23]=53; p+=std::string(12,'x')+apple+std::string(1,'\0'); { std::lock_guard<std::mutex> l(m); wire=p; }
    r=ask(server,apple); assert(r.size()==51); assert(added.size()==14 && added[0]==0x040029c6 && added[13]==0x09090909 && on && disk.size()==56);       // to a server elsewhere
    for(int i=0;i<300 && !questions::ready;i++) usleep(10000); assert(questions::ready && !questions::servedAt); r=get("GET /hotspot-detect.html HTTP/1.0\r\nHost: captive.apple.com\r\n\r\n"); assert(r==questions::Success && questions::servedAt); assert(get("POST / HTTP/1.0\r\n\r\n").empty());
    // The phone is with us: no more answers, and all is put back
    questions::with=true; for(int i=0;i<100 && opened;i++) usleep(10000); assert(!opened && !questions::ready && gone.size()==14 && gone[0]==71 && gone[13]==84 && !on && has("the phone is with us"));
    questions::over=true; t.join(); for(const char *s:{"10.77","198.18","9.9.9"}) assert(!has(s));
    puts("OK");
}
