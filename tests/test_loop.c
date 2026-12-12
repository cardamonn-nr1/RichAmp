/* Run the actual IPC worker loop against a scripted Winamp/Discord peer.
   The Windows named pipe and clock are simulated; no real client is used. */
#define main unit_pause_main
#include "test_pause.c"
#undef main
static DWORD simtick=1000,winerror;
static int pipeopen,readyframe,failonce,customhandshake;
DWORD GetTickCount(void){return simtick;}
DWORD GetLastError(void){return winerror;}
DWORD GetTempPathW(DWORD n,wchar_t *out){(void)n;(void)out;assert(!"diagnostic log should be disabled");return 0;}
void OutputDebugStringA(const char*s){(void)s;}
HANDLE CreateFileW(LPCWSTR path,DWORD access,DWORD share,void*sa,DWORD disposition,DWORD flags,HANDLE template){(void)access;(void)share;(void)sa;(void)disposition;(void)flags;(void)template;assert(weq(path,L"\\\\.\\pipe\\discord-ipc-0"));assert(!pipeopen);pipeopen=1;return (HANDLE)(uintptr_t)42;}
BOOL CloseHandle(HANDLE h){assert(h==(HANDLE)(uintptr_t)42&&pipeopen);pipeopen=0;readyframe=0;return 1;}
BOOL SetNamedPipeHandleState(HANDLE h,DWORD*mode,DWORD*a,DWORD*b){(void)a;(void)b;assert(h==(HANDLE)(uintptr_t)42&&*mode==PIPE_NOWAIT);return 1;}
BOOL WriteFile(HANDLE h,const void*buf,DWORD size,DWORD*sentbytes,void*overlapped){const unsigned char*b=buf;uint32_t op=get32(b),n=get32(b+4);(void)overlapped;assert(h==(HANDLE)(uintptr_t)42&&pipeopen&&size==n+8);if(op==0){if(customhandshake){const char expected[]="{\"v\":1,\"client_id\":\"987654321098765432\"}";assert(n==sizeof(expected)-1&&!memcmp(b+8,expected,n));}else{uint64_t hash=UINT64_C(14695981039346656037);for(uint32_t i=0;i<n;i++)hash=(hash^b[8+i])*UINT64_C(1099511628211);assert(n==41&&hash==UINT64_C(0x7486cb37d9d3f813));}readyframe=1;}else{assert(op==1&&n>0);printf("%u ",simtick);fwrite(b+8,1,n,stdout);putchar('\n');}*sentbytes=size;return 1;}
BOOL ReadFile(HANDLE h,void*buf,DWORD size,DWORD*got,void*overlapped){const char msg[]="{\"cmd\":\"DISPATCH\",\"evt\":\"READY\",\"data\":{}}";unsigned char*b=buf;(void)overlapped;assert(h==(HANDLE)(uintptr_t)42&&pipeopen);if(failonce){failonce=0;winerror=109;return 0;}if(readyframe){assert(size>=sizeof(msg)+7);put32(b,1);put32(b+4,sizeof(msg)-1);cp(b+8,msg,sizeof(msg)-1);*got=sizeof(msg)+7;readyframe=0;return 1;}winerror=ERROR_NO_DATA;return 0;}
static void advance(DWORD n){
    assert(n==200);simtick+=n;
    if(simtick>=22000){__atomic_store_n(&stopping,1,__ATOMIC_RELEASE);return;}
    if(simtick<2000){fakestatus=1;fakepos=83000+(int)(simtick-1000);}
    else if(simtick<17000){fakestatus=3;fakepos=simtick<5000?84000:120000;}
    else if(simtick<21000){fakestatus=1;fakepos=simtick<19000?120000+(int)(simtick-17000):150000+(int)(simtick-19000);}
    else {fakestatus=0;fakepos=0;}
    fakemode=simtick<4000?L"elapsed":simtick<6000?L"hide":simtick<8000?L"elapsed":L"progress";
    snapshot(simtick,base+simtick-1000);
    if(simtick==3000){artcomplete=artgeneration;copy(resultart,sizeof(resultart),"https://example.com/late-art.jpg");copy(resultartist,N,"Artist");copy(resulttitle,N,"Identified Song");}
    if(simtick==7000)failonce=1;
}
int main(void){
    customhandshake=1;connectpipe("987654321098765432");assert(readyframe);for(size_t i=0;i<sizeof(outgoing);i++)assert(!outgoing[i]);disconnect();customhandshake=0;
    fakeappid=0;readsettings();assert(eq(cfg.id,DEFAULT_APP_SELECTOR));snapshot(simtick,base);onSleep=advance;
    assert(loop(0)==0);assert(!pipeopen&&done());
    return 0;
}
