/* Exercise the real Winamp sampler with a simulated Winamp IPC/INI/clock,
   then the real timing, change-detection, send-throttling and JSON functions.
   No Windows or Discord processes are involved in this portable test. */
#define HOST_TEST 1
#define MINI_WIN32 1
#define __declspec(x)
#define __stdcall
#include "../src/plugin.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const uint64_t base=1700000000000ULL;
static uint64_t fakewall;
static const wchar_t *fakefile=L"C:\\Music\\Artist - Song.mp3";
static const wchar_t *faketitle=L"Artist - Song";
static const wchar_t *fakemode=L"elapsed";
static const wchar_t *fakeappid=L"123456789012345678";
static int fakestatus=1,fakepos=83000,fakeduration=369,fakeprogress=1,fakeshowpaused=1;
DWORD GetCurrentProcessId(void){return 1234;}
void GetSystemTimeAsFileTime(FILETIME*f){uint64_t v=116444736000000000ULL+fakewall*10000ULL;f->dwLowDateTime=(DWORD)v;f->dwHighDateTime=(DWORD)(v>>32);}
static void (*onSleep)(DWORD);
void Sleep(DWORD n){if(onSleep)onSleep(n);}
int WideCharToMultiByte(UINT page,DWORD flags,LPCWSTR w,int count,char*out,int cap,const char*def,BOOL*used){int n=0;(void)page;(void)flags;(void)count;(void)def;(void)used;while(*w&&n+1<cap){assert(*w<128);out[n++]=(char)*w++;}out[n]=0;return n+1;}
DWORD GetPrivateProfileStringW(LPCWSTR section,LPCWSTR name,LPCWSTR def,wchar_t*out,DWORD cap,LPCWSTR path){DWORD n=0;(void)section;(void)path;if(weq(name,L"PauseMode")&&fakemode)def=fakemode;else if(weq(name,L"ApplicationID")&&fakeappid)def=fakeappid;wcopy(out,cap,def);while(out[n])n++;return n;}
UINT GetPrivateProfileIntW(LPCWSTR section,LPCWSTR name,int def,LPCWSTR path){(void)section;(void)path;if(weq(name,L"OnlineArtwork"))return 1;if(weq(name,L"ShowProgress"))return fakeprogress;if(weq(name,L"ShowPaused"))return fakeshowpaused;return (UINT)def;}
LRESULT SendMessageW(HWND h,UINT message,WPARAM p,LPARAM cmd){(void)h;assert(message==WM_WA_IPC);switch(cmd){case IPC_ISPLAYING:return fakestatus;case IPC_GETLISTPOS:return 0;case IPC_GET_PLAYING_FILENAME:case IPC_GETPLAYLISTFILEW:return (LRESULT)(uintptr_t)fakefile;case IPC_GET_PLAYING_TITLE:case IPC_GETPLAYLISTTITLEW:return (LRESULT)(uintptr_t)faketitle;case IPC_GET_EXTENDED_FILE_INFOW:case IPC_GET_EXTENDED_FILE_INFOW_HOOKABLE:return 0;case IPC_GETOUTPUTTIME:return p==0?fakepos:fakeduration;case IPC_GETINFO:return p==5?48000:p==1?128:2;default:assert(0);return 0;}}
static void snapshot(DWORD tick,uint64_t wall){fakewall=wall;sample(0,0,0,tick);assert(shared.status==fakestatus);}
static PresenceTiming plan(DWORD tick,uint64_t wall){return presencetiming(&shared,&cfg,tick,wall);}
static void emit(PresenceTiming p,const char *art){char out[4096];build(out,sizeof(out),&shared,&cfg,art,p);assert(out[0]);puts(out);}
int main(void){
    Track prev;Settings old;PresenceTiming p,q,sent,none={-1,0,0,0};uint64_t anchor;
    assert(parsepause(L"hide")==PAUSE_HIDE);assert(parsepause(L"ELAPSED")==PAUSE_ELAPSED);assert(parsepause(L"PrOgReSs")==PAUSE_PROGRESS);assert(parsepause(L"")==PAUSE_PROGRESS);assert(parsepause(L"invalid")==PAUSE_PROGRESS);assert(parsepause(L"elapsed-extra")==PAUSE_PROGRESS);
    /* Existing INI files: absent key preserves v2.1, old ShowPaused still works. */
    fakemode=0;readsettings();assert(cfg.pausemode==PAUSE_PROGRESS&&cfg.paused&&cfg.progress);
    fakemode=L"elapsed";readsettings();assert(cfg.pausemode==PAUSE_ELAPSED);
    snapshot(1000,base);p=plan(1000,base);assert(p.active&&p.start==base-83000&&p.end==p.start+369000&&!p.refresh);assert(!shared.pausedSince);emit(p,"https://example.com/art.jpg");
    prev=shared;old=cfg;sent=p;
    /* Pause at 84 seconds. The elapsed timestamp is the actual sampled pause time. */
    fakestatus=3;fakepos=84000;snapshot(2000,base+1000);anchor=base+1000;assert(shared.pausedSince==anchor);p=plan(2000,base+1000);assert(p.active&&p.start==anchor&&!p.end&&!p.refresh);assert(presencemetadatachanged(&shared,&prev,&cfg,&old));assert(presenceupdate(&p,&sent,3,1,1000));assert(presencecanwrite(1,&sent,1000));emit(p,"https://example.com/art.jpg");sent=p;prev=shared;old=cfg;
    /* Pause age doesn't restart, even after long pause or late artwork/metadata. */
    snapshot(12000,base+11000);q=plan(12000,base+11000);assert(q.start==anchor&&!q.end&&!presencemetadatachanged(&shared,&prev,&cfg,&old));assert(!presenceupdate(&q,&sent,3,0,10000));assert(presenceupdate(&q,&sent,3,1,10000));emit(q,"https://example.com/late-art.jpg");
    /* A seek while paused changes playback position but not the pause timer. */
    prev=shared;fakepos=120000;snapshot(13000,base+12000);p=plan(13000,base+12000);assert(p.start==anchor&&!p.end);assert(!presencemetadatachanged(&shared,&prev,&cfg,&old));assert(!presenceupdate(&p,&sent,3,0,11000));
    /* Switch modes through the actual INI reload on the next sample. */
    prev=shared;old=cfg;fakemode=L"progress";snapshot(15000,base+14000);assert(cfg.pausemode==PAUSE_PROGRESS);p=plan(15000,base+14000);assert(p.active&&p.refresh&&p.start==base+14000-120000&&p.end==p.start+369000);assert(presencemetadatachanged(&shared,&prev,&cfg,&old));assert(presenceupdate(&p,&sent,3,1,13000));emit(p,"https://example.com/art.jpg");sent=p;
    q=plan(22999,base+21999);assert(!presenceupdate(&q,&sent,3,0,7999));q=plan(23000,base+22000);assert(presenceupdate(&q,&sent,3,0,8000));assert(q.start==p.start+8000&&q.end==p.end+8000);
    prev=shared;old=cfg;fakepos=25000;snapshot(23500,base+22500);p=plan(23500,base+22500);assert(presencemetadatachanged(&shared,&prev,&cfg,&old));assert(p.start==base+22500-25000);assert(presenceupdate(&p,&sent,3,1,8500));emit(p,"");sent=p;
    /* Hide clears once, and stays clear even if artwork arrives or pause seeks. */
    fakemode=L"hide";snapshot(25500,base+24500);p=plan(25500,base+24500);assert(!p.active&&!p.start&&!p.end);assert(presenceupdate(&p,&sent,3,0,2000));assert(!presencecanwrite(1,&sent,899));assert(!presencecanwrite(0,&sent,900));assert(presencecanwrite(1,&sent,900));emit(p,"https://example.com/art.jpg");sent=p;
    fakepos=45000;snapshot(27500,base+26500);p=plan(27500,base+26500);assert(!presenceupdate(&p,&sent,3,1,2000));assert(presenceupdate(&p,&none,3,0,0));assert(presencecanwrite(1,&none,0));
    /* Returning to elapsed retains the original pause anchor, including reconnect. */
    fakemode=L"elapsed";snapshot(29500,base+28500);p=plan(29500,base+28500);assert(p.active&&p.start==anchor&&!p.end);assert(presenceupdate(&p,&sent,3,0,4000));assert(presenceupdate(&p,&none,3,0,0));emit(p,"");sent=p;
    /* Resume: real track progress starts at the seeked position, not pause age. */
    fakestatus=1;snapshot(30000,base+29000);p=plan(30000,base+29000);assert(!shared.pausedSince&&p.start==base+29000-45000&&p.end==p.start+369000&&!p.refresh);assert(presenceupdate(&p,&sent,1,1,500));emit(p,"");sent=p;
    fakepos=10000;snapshot(32000,base+31000);p=plan(32000,base+31000);assert(presenceupdate(&p,&sent,1,0,2000));assert(p.start==base+21000);sent=p;
    /* Second pause must have a fresh anchor, even for the same file. */
    fakestatus=3;snapshot(34000,base+33000);p=plan(34000,base+33000);assert(p.start==base+33000&&p.start!=anchor&&!p.end);emit(p,"");
    /* Global timestamp switch and legacy hide override, even with elapsed selected. */
    fakeprogress=0;snapshot(36000,base+35000);p=plan(36000,base+35000);assert(p.active&&!p.start&&!p.end&&!p.refresh);emit(p,"");
    fakeshowpaused=0;snapshot(38000,base+37000);p=plan(38000,base+37000);assert(!p.active);emit(p,"");
    fakeprogress=1;fakeshowpaused=1;snapshot(40000,base+39000);p=plan(40000,base+39000);assert(p.start==base+33000);
    /* Different file while paused, unknown duration: elapsed still works. */
    fakefile=L"C:\\Music\\Other.mp3";faketitle=L"Other";fakeduration=-1;fakepos=0;snapshot(42000,base+41000);p=plan(42000,base+41000);assert(p.start==base+41000&&!p.end);emit(p,"");
    fakemode=L"progress";snapshot(44000,base+43000);p=plan(44000,base+43000);assert(p.active&&!p.start&&!p.end&&!p.refresh);emit(p,"");
    fakeduration=100;fakepos=100000;snapshot(45000,base+44000);p=plan(45000,base+44000);assert(p.active&&!p.start&&!p.end&&!p.refresh);
    /* Stop clears once; no elapsed timestamp remains. */
    sent=p;fakestatus=0;snapshot(46000,base+45000);p=plan(46000,base+45000);assert(!shared.pausedSince&&!p.active&&presenceupdate(&p,&sent,0,0,1000));emit(p,"");assert(!presenceupdate(&p,&p,0,1,5000));
    /* Startup or re-enable when already paused starts at first observed pause. */
    fakestatus=3;fakepos=5000;fakemode=L"elapsed";snapshot(48000,base+47000);p=plan(48000,base+47000);assert(p.active&&p.start==base+47000&&!p.end);
    /* Normal unsigned tick arithmetic also works across GetTickCount wraparound. */
    shared.status=1;shared.position=1000;shared.tick=0xffffff00u;shared.duration=100;p=plan(0x100u,base+50000);assert(p.start==base+50000-1512);
    return 0;
}
