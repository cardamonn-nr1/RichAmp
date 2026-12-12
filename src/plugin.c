/* Winamp Music Presence 2.12, native x86 plugin. No legacy Discord DLL. */
#ifdef MINI_WIN32
#include "winmini.h"
#else
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <shellapi.h>
#include <commdlg.h>
#endif
#include <stddef.h>
#include <stdint.h>
#define N 512
#define WM_WA_IPC WM_USER
#define IPC_ISPLAYING 104
#define IPC_GETOUTPUTTIME 105
#define IPC_GETLISTPOS 125
#define IPC_GETINFO 126
#define IPC_GETPLAYLISTFILEW 214
#define IPC_GETPLAYLISTTITLEW 213
#define IPC_GET_EXTENDED_FILE_INFOW 3026
#define IPC_GET_EXTENDED_FILE_INFOW_HOOKABLE 3027
#define IPC_GET_PLAYING_TITLE 3034
#define IPC_GET_PLAYING_FILENAME 3031
/* Keep standard SDK calls as fallback for older Winamp versions. */
typedef struct {int version; char *description; int (*init)(void); void (*config)(void); void (*quit)(void); HWND hwndParent; HINSTANCE hDllInstance;} Plugin;
typedef struct {const wchar_t *filename,*metadata; wchar_t *ret; size_t retlen;} Extended;
typedef struct {int status,position,duration,rate,bitrate,channels; wchar_t file[2048]; char format[16]; DWORD tick; uint64_t pausedSince; char title[N],artist[N],album[N],albumartist[N],mbid[64],arturl[1024];} Track;
typedef enum { PAUSE_PROGRESS=0, PAUSE_HIDE=1, PAUSE_ELAPSED=2 } PauseMode;
typedef enum { PROVIDER_LEGACY=0, PROVIDER_MB=1, PROVIDER_SONGREC=2, PROVIDER_BOTH=3, PROVIDER_CATALOG=4 } ProviderMode;
typedef struct {char id[32],fallback[256]; int artwork,paused,enabled,progress,display,fingerprint; int persistent; int hide_filedata,hide_format,hide_rate,hide_bitrate,hide_channels,hide_pause_label; char separator[100]; ProviderMode provider; PauseMode pausemode; wchar_t songrec[1024];} Settings;
static void cleantrack(Track*t);
static int init(void); static void config(void); static void quit(void);
static Plugin plugin={0x10,"Winamp Music Presence 2.12",init,config,quit,0,0};
static wchar_t configpath[1024], plugininipath[1024];
/* 0 is the public built-in application selector. Keep the actual ID out of
   settings and constant strings. This is obfuscation, not secret storage. */
#define DEFAULT_APP_SELECTOR "0"
#define DEFAULT_APP_LEN 19
static const volatile unsigned char default_app_mask[DEFAULT_APP_LEN]={0x66,0x1b,0x85,0xd6,0xa5,0x2,0xf6,0xc5,0x59,0xc2,0x55,0x94,0x31,0x1f,0x5f,0x25,0xe8,0x15,0xb5};
static const volatile unsigned char default_app_data[DEFAULT_APP_LEN]={0x57,0x2e,0xbd,0xe6,0x93,0x37,0xce,0xf0,0x6f,0xf4,0x6d,0xad,0x8,0x26,0x69,0x10,0xd1,0x2c,0x87};
static void decode_default_app(char out[32]){size_t i;for(i=0;i<DEFAULT_APP_LEN;i++)out[i]=(char)(default_app_data[i]^default_app_mask[i]);out[i]=0;}
static int is_builtin_app(const char*s){size_t i;for(i=0;i<DEFAULT_APP_LEN;i++)if(!s[i]||(unsigned char)s[i]!=(default_app_data[i]^default_app_mask[i]))return 0;return !s[i];}
static int validid(const char*s);
static int prepareconfig(void);
static Settings cfg; static Track shared,ui;
static wchar_t previousFile[2048],previousTitle[1024]; static UINT_PTR timer; static HANDLE worker;
static volatile long lockword,stopping,diagnostics; static DWORD metadataTick,settingsTick;
static size_t len(const char *s){size_t n=0;while(s[n])n++;return n;}
static void zero(void *p,size_t n){volatile unsigned char *a=p;while(n--)*a++=0;}
static void cp(void *p,const void *q,size_t n){unsigned char *a=p;const unsigned char*b=q;while(n--)*a++=*b++;}
/* Compiler-generated aggregate copies may call these even without a CRT. */
#if defined(MINI_WIN32) && !defined(HOST_TEST)
void *memcpy(void *p,const void*q,size_t n){cp(p,q,n);return p;}
void *memset(void*p,int c,size_t n){volatile unsigned char*a=p;while(n--)*a++=(unsigned char)c;return p;}
#endif
static int eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int weq(const wchar_t*a,const wchar_t*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void copy(char*d,size_t cap,const char*s){size_t i=0;if(!cap)return;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static void wcopy(wchar_t*d,size_t cap,const wchar_t*s){size_t i=0;if(!cap)return;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;}
/* AppData is the sole active location. The plugin-directory file is import-only. */
static const wchar_t*settingsfile(void){return configpath;}
static int oldinipath(wchar_t*out){DWORD a;if(!plugininipath[0])return 0;wcopy(out,1024,plugininipath);a=GetFileAttributesW(out);return a!=0xffffffffu&&!(a&0x10);}
static int configpaths(void){DWORD n=GetModuleFileNameW(plugin.hDllInstance,plugininipath,1024);if(!n||n>=1000)return 0;while(n&&plugininipath[n-1]!=L'\\')n--;if(!n)return 0;wcopy(plugininipath+n,1024-n,L"WinampMusicPresence.ini");n=GetEnvironmentVariableW(L"LOCALAPPDATA",configpath,1024);if(!n||n>960)return 0;wcopy(configpath+n,1024-n,L"\\WinampMusicPresence");CreateDirectoryW(configpath,0);while(configpath[n])n++;wcopy(configpath+n,1024-n,L"\\WinampMusicPresence.ini");return 1;}
static void add(char*d,size_t cap,const char*s){size_t n=len(d);if(n<cap)copy(d+n,cap-n,s);}
static int starts(const char*s,const char*p){while(*p)if(*p++!=*s++)return 0;return 1;}
static const char *find(const char*s,const char*p){while(*s){if(starts(s,p))return s;s++;}return 0;}
static void enter(void){while(__atomic_exchange_n(&lockword,1,__ATOMIC_ACQUIRE))Sleep(1);}
static void leave(void){__atomic_store_n(&lockword,0,__ATOMIC_RELEASE);}
static int done(void){return __atomic_load_n(&stopping,__ATOMIC_ACQUIRE)!=0;}
static void utf8(char*out,int cap,const wchar_t*w){out[0]=0;if(w&&((uintptr_t)w)>65535)WideCharToMultiByte(CP_UTF8,0,w,-1,out,cap,0,0);out[cap-1]=0;}
static void wide(wchar_t*out,int cap,const char*s){out[0]=0;MultiByteToWideChar(CP_UTF8,0,s,-1,out,cap);out[cap-1]=0;}
static LRESULT ipc(WPARAM p,LPARAM c){return SendMessageW(plugin.hwndParent,WM_WA_IPC,p,c);}
static void meta(const wchar_t*file,const wchar_t*key,char*out,int cap){wchar_t val[1024]; Extended x={file,key,val,1024};val[0]=0;if(!ipc((WPARAM)&x,IPC_GET_EXTENDED_FILE_INFOW_HOOKABLE)||!val[0]){val[0]=0;ipc((WPARAM)&x,IPC_GET_EXTENDED_FILE_INFOW);}val[1023]=0;utf8(out,cap,val);}
/* Keep the old behavior for missing/invalid settings; accept ASCII case variants. */
static int pauseword(const wchar_t *a,const wchar_t *b){
    while(*a&&*b){wchar_t c=*a++;if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';if(c!=*b++)return 0;}
    return !*a&&!*b;
}
static PauseMode parsepause(const wchar_t *s){
    if(pauseword(s,L"hide"))return PAUSE_HIDE;
    if(pauseword(s,L"elapsed"))return PAUSE_ELAPSED;
    return PAUSE_PROGRESS;
}
static ProviderMode parseprovider(const wchar_t *s){
    if(pauseword(s,L"musicbrainz"))return PROVIDER_MB;
    if(pauseword(s,L"songrec"))return PROVIDER_SONGREC;
    if(pauseword(s,L"combined"))return PROVIDER_BOTH;
    if(pauseword(s,L"catalog"))return PROVIDER_CATALOG;
    return PROVIDER_LEGACY;
}
static int usesfingerprint(const Settings*s){return s->provider==PROVIDER_LEGACY?s->fingerprint:(s->provider==PROVIDER_SONGREC||s->provider==PROVIDER_BOTH);}
static int usescatalog(const Settings*s){return s->provider!=PROVIDER_SONGREC;}
static uint64_t unixms(void);
/* Sample the pause boundary on Winamp's UI thread, not when the IPC worker
   happens to send an update. Seeking and metadata changes don't restart it. */
static uint64_t pauseanchor(int oldstatus,int status,int newfile,uint64_t old,uint64_t wall){
    if(status!=3)return 0;
    return oldstatus!=3||newfile||!old?wall:old;
}
static void loadsettings(const wchar_t*path,Settings*out,int*log){wchar_t b[256];Settings next;zero(&next,sizeof(next));GetPrivateProfileStringW(L"Presence",L"ApplicationID",L"0",b,256,path);utf8(next.id,sizeof(next.id),b);if(!validid(next.id)||is_builtin_app(next.id)){zero(next.id,sizeof(next.id));copy(next.id,sizeof(next.id),DEFAULT_APP_SELECTOR);}GetPrivateProfileStringW(L"Presence",L"FallbackImage",L"",b,256,path);utf8(next.fallback,sizeof(next.fallback),b);next.fingerprint=GetPrivateProfileIntW(L"Presence",L"AudioFingerprinting",0,path)!=0;GetPrivateProfileStringW(L"Presence",L"RecognitionProvider",L"",b,256,path);next.provider=parseprovider(b);if(next.provider!=PROVIDER_LEGACY)next.fingerprint=usesfingerprint(&next);next.persistent=GetPrivateProfileIntW(L"Presence",L"PersistentCache",0,path)!=0;GetPrivateProfileStringW(L"Presence",L"SongRecPath",L"",next.songrec,1024,path);next.enabled=GetPrivateProfileIntW(L"Presence",L"Enabled",1,path)!=0;next.artwork=GetPrivateProfileIntW(L"Presence",L"OnlineArtwork",1,path)!=0;next.paused=GetPrivateProfileIntW(L"Presence",L"ShowPaused",1,path)!=0;GetPrivateProfileStringW(L"Presence",L"PauseMode",L"progress",b,256,path);next.pausemode=parsepause(b);next.hide_filedata=!GetPrivateProfileIntW(L"Presence",L"ShowFileDetails",1,path);next.hide_format=!GetPrivateProfileIntW(L"Presence",L"ShowFileType",1,path);next.hide_rate=!GetPrivateProfileIntW(L"Presence",L"ShowSampleRate",1,path);next.hide_bitrate=!GetPrivateProfileIntW(L"Presence",L"ShowBitrate",1,path);next.hide_channels=!GetPrivateProfileIntW(L"Presence",L"ShowChannels",1,path);next.hide_pause_label=!GetPrivateProfileIntW(L"Presence",L"ShowPausedLabel",1,path);GetPrivateProfileStringW(L"Presence",L"DetailSeparator",L"|",b,256,path);if(b[0]){char token[97];utf8(token,sizeof(token),b);int good=token[0]!=0;for(size_t k=0;token[k];k++)if((unsigned char)token[k]<32)good=0;if(good){copy(next.separator,sizeof(next.separator)," ");add(next.separator,sizeof(next.separator),token);add(next.separator,sizeof(next.separator)," ");}}next.progress=GetPrivateProfileIntW(L"Presence",L"ShowProgress",1,path)!=0;next.display=GetPrivateProfileIntW(L"Presence",L"StatusDisplayType",2,path)==0?0:2;*log=GetPrivateProfileIntW(L"Presence",L"DiagnosticLog",0,path)!=0;*out=next;}
static void readsettings(void){Settings next;int log;loadsettings(settingsfile(),&next,&log);__atomic_store_n(&diagnostics,log,__ATOMIC_RELEASE);enter();cfg=next;leave();}
static int validid(const char*s){size_t n=len(s);if(n<16||n>22)return 0;while(*s){if(*s<'0'||*s>'9')return 0;s++;}return 1;}
static int validmbid(const char*s){int i;if(len(s)!=36)return 0;for(i=0;i<36;i++){char c=s[i];if(i==8||i==13||i==18||i==23){if(c!='-')return 0;}else if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return 0;}return 1;}
static void CALLBACK sample(HWND h,UINT m,UINT_PTR id,DWORD now){int status=(int)ipc(0,IPC_ISPLAYING),oldstatus=ui.status,newfile=0;(void)h;(void)m;(void)id;if((DWORD)(now-settingsTick)>=2000){settingsTick=now;readsettings();}ui.status=status;ui.tick=now;if(status==1||status==3){int pos=(int)ipc(0,IPC_GETLISTPOS);const wchar_t*f=(const wchar_t*)ipc(0,IPC_GET_PLAYING_FILENAME);if((uintptr_t)f<=65535)f=(const wchar_t*)ipc(pos,IPC_GETPLAYLISTFILEW);static wchar_t file[2048],title[1024];wcopy(file,2048,(uintptr_t)f>65535?f:L"");const wchar_t*t=(const wchar_t*)ipc(0,IPC_GET_PLAYING_TITLE);if((uintptr_t)t<=65535)t=(const wchar_t*)ipc(pos,IPC_GETPLAYLISTTITLEW);wcopy(title,1024,(uintptr_t)t>65535?t:L"");newfile=!weq(file,previousFile);if(newfile||!weq(title,previousTitle)||!ui.title[0]||(DWORD)(now-metadataTick)>15000){wcopy(previousFile,2048,file);wcopy(ui.file,2048,file);ui.format[0]=0;{const wchar_t *e=file,*dot=0;while(*e){if(*e==L'.')dot=e+1;if(*e==L'\\'||*e==L'/')dot=0;e++;}if(dot&&e-dot<12){int k=0;while(dot[k]&&((dot[k]>=L'a'&&dot[k]<=L'z')||(dot[k]>=L'A'&&dot[k]<=L'Z')||(dot[k]>=L'0'&&dot[k]<=L'9'))){ui.format[k]=(char)(dot[k]>=L'a'&&dot[k]<=L'z'?dot[k]-32:dot[k]);k++;}ui.format[k]=0;if(dot[k])ui.format[0]=0;}}wcopy(previousTitle,1024,title);metadataTick=now;ui.title[0]=ui.artist[0]=ui.album[0]=ui.albumartist[0]=ui.mbid[0]=ui.arturl[0]=0;if(file[0]){meta(file,L"title",ui.title,N);meta(file,L"artist",ui.artist,N);meta(file,L"album",ui.album,N);meta(file,L"albumartist",ui.albumartist,N);meta(file,L"musicbrainz_albumid",ui.mbid,64);meta(file,L"artworkurl",ui.arturl,1024);}if(!ui.title[0])utf8(ui.title,N,title);cleantrack(&ui);if(!ui.title[0])copy(ui.title,N,"Unknown track");}ui.rate=(int)ipc(5,IPC_GETINFO);ui.bitrate=(int)ipc(1,IPC_GETINFO);ui.channels=(int)ipc(2,IPC_GETINFO);ui.position=(int)ipc(0,IPC_GETOUTPUTTIME);ui.duration=(int)ipc(1,IPC_GETOUTPUTTIME);if(ui.position<0)ui.position=0;}else{previousFile[0]=previousTitle[0]=0;ui.title[0]=0;ui.position=0;ui.duration=0;}ui.pausedSince=pauseanchor(oldstatus,status,newfile,ui.pausedSince,status==3&&(oldstatus!=3||newfile||!ui.pausedSince)?unixms():0);enter();shared=ui;leave();}
/* JSON builder. All strings escaped, Discord display fields capped at UTF-8 boundaries. */
typedef struct {char *p;size_t cap,n;int bad;} Json;
static void jch(Json*j,char c){if(j->n+1>=j->cap){j->bad=1;return;}j->p[j->n++]=c;j->p[j->n]=0;}
static void raw(Json*j,const char*s){while(*s)jch(j,*s++);}
static void quote(Json*j,const char*s,size_t max){size_t i=0;const char*hex="0123456789abcdef";jch(j,'"');while(s[i]&&i<max){unsigned char c=(unsigned char)s[i];int width=c<128?1:(c<224?2:(c<240?3:4));if(i+(size_t)width>max)break;if(c=='"'||c=='\\'){jch(j,'\\');jch(j,c);}else if(c<32){raw(j,"\\u00");jch(j,hex[c>>4]);jch(j,hex[c&15]);}else{int k;for(k=0;k<width&&s[i+k];k++)jch(j,s[i+k]);}i+=width;}jch(j,'"');}
static void num(Json*j,uint64_t n){char b[32];int i=0;/* Long division without compiler runtime helpers. */do{uint64_t q=0;unsigned r=0;int k;for(k=63;k>=0;k--){r=(r<<1)|(unsigned)((n>>k)&1);if(r>=10){r-=10;q|=(uint64_t)1<<k;}}b[i++]=(char)('0'+r);n=q;}while(n);while(i)jch(j,b[--i]);}
static uint64_t div64(uint64_t n,unsigned d){uint64_t q=0;unsigned r=0;int k;for(k=63;k>=0;k--){r=(r<<1)|(unsigned)((n>>k)&1);if(r>=d){r-=d;q|=(uint64_t)1<<k;}}return q;}
static uint64_t unixms(void){FILETIME f;uint64_t t;GetSystemTimeAsFileTime(&f);t=((uint64_t)f.dwHighDateTime<<32)|f.dwLowDateTime;return div64(t-116444736000000000ULL,10000);}
static void tech(const Track*t,const Settings*s,char*out,size_t cap){char b[512];const char*sep=s->separator[0]?s->separator:" | ";Json j={b,sizeof(b),0,0};b[0]=0;if(s->hide_filedata){out[0]=0;return;}if(!s->hide_format&&t->format[0])raw(&j,t->format);if(!s->hide_rate&&t->rate>=1000&&t->rate<=768000){if(j.n)raw(&j,sep);num(&j,t->rate/1000);if(t->rate%1000){unsigned r=t->rate%1000;jch(&j,'.');jch(&j,'0'+r/100);if(r%100){jch(&j,'0'+r/10%10);if(r%10)jch(&j,'0'+r%10);}}raw(&j," kHz");}if(!s->hide_bitrate&&t->bitrate>0&&t->bitrate<10000){if(j.n)raw(&j,sep);num(&j,t->bitrate);raw(&j," kbps");}if(!s->hide_channels&&t->channels>0&&t->channels<=32){if(j.n)raw(&j,sep);if(t->channels==1)raw(&j,"Mono");else if(t->channels==2)raw(&j,"Stereo");else{num(&j,t->channels);raw(&j," ch");}}copy(out,cap,b);}
/* Paused timestamps use the fixed Winamp position, never wall-clock extrapolation.
   Discord animates locally, so periodically refresh the pair instead of claiming a true freeze. */
#define PAUSE_REFRESH_MS 8000u
static uint64_t playbackstart(const Track*t,DWORD now,uint64_t wall){
    uint64_t elapsed;
    if(t->status!=1&&t->status!=3)return 0;
    if(t->status==3&&t->duration<=0)return 0;
    elapsed=t->position>0?(uint64_t)(unsigned)t->position:0;
    if(t->status==1&&(DWORD)(now-t->tick)<2000)elapsed+=(DWORD)(now-t->tick);
    if(t->status==3&&elapsed>=(uint64_t)t->duration*1000)return 0;
    return wall>elapsed?wall-elapsed:0;
}
typedef struct {int active;uint64_t start,end;int refresh;} PresenceTiming;
static PresenceTiming presencetiming(const Track*t,const Settings*s,DWORD now,uint64_t wall){
    PresenceTiming p={0};
    p.active=t->status==1||(t->status==3&&s->paused&&s->pausemode!=PAUSE_HIDE);
    if(!p.active||!s->progress)return p;
    if(t->status==3&&s->pausemode==PAUSE_ELAPSED){p.start=t->pausedSince;return p;}
    p.start=playbackstart(t,now,wall);
    if(p.start&&t->duration>0&&t->position/1000<t->duration)p.end=p.start+(uint64_t)t->duration*1000;
    p.refresh=t->status==3&&p.start&&p.end;
    return p;
}
/* Compare against the last successfully written payload (not the last sample).
   Inactive presence is cleared once per connection, never on every paused seek. */
static int presenceupdate(const PresenceTiming*p,const PresenceTiming*sent,int status,int dirty,DWORD age){
    if(p->active!=sent->active)return 1;
    if(!p->active)return 0;
    if(dirty||(!p->start)!=(!sent->start)||(!p->end)!=(!sent->end))return 1;
    if(p->refresh)return age>=PAUSE_REFRESH_MS;
    if(status==3)return p->start!=sent->start||p->end!=sent->end;
    if(p->start&&sent->start&&(p->start>sent->start?p->start-sent->start:sent->start-p->start)>2000)return 1;
    return 0;
}
static int presencecanwrite(int readyNow,const PresenceTiming*sent,DWORD age){return readyNow&&(sent->active<0||age>=900);}
static unsigned nonce;
static void build(char*out,size_t cap,const Track*t,const Settings*s,const char*art,PresenceTiming timing){Json j={out,cap,0,0};out[0]=0;raw(&j,"{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":");num(&j,GetCurrentProcessId());raw(&j,",\"activity\":");if(!timing.active)raw(&j,"null");else{char state[1600],info[512];state[0]=0;tech(t,s,info,sizeof(info));if(t->status==3&&!s->hide_pause_label)copy(state,sizeof(state),"Paused");if(t->artist[0]){if(state[0])add(state,sizeof(state)," | ");add(state,sizeof(state),"by ");add(state,sizeof(state),t->artist);}if(t->album[0]&&!info[0]){if(state[0])add(state,sizeof(state)," | ");add(state,sizeof(state),"on ");add(state,sizeof(state),t->album);}if(info[0]){if(state[0])add(state,sizeof(state),s->separator[0]?s->separator:" | ");add(state,sizeof(state),info);}raw(&j,"{\"type\":2,\"name\":");quote(&j,"Winamp",128);raw(&j,",\"details\":");quote(&j,t->title,128);raw(&j,",\"status_display_type\":");num(&j,s->display==0?0:2);if(state[0]){raw(&j,",\"state\":");quote(&j,state,128);}if(timing.start){raw(&j,",\"timestamps\":{\"start\":");num(&j,timing.start);if(timing.end){raw(&j,",\"end\":");num(&j,timing.end);}jch(&j,'}');}if(art[0]){raw(&j,",\"assets\":{\"large_image\":");quote(&j,art,1024);if(t->album[0]){raw(&j,",\"large_text\":");quote(&j,t->album,128);}jch(&j,'}');}jch(&j,'}');}raw(&j,"},\"nonce\":\"");num(&j,++nonce);raw(&j,"\"}");if(j.bad)out[0]=0;}
/* HTTPS lookup: album artist + release title, with cover-art availability check. */
static char httpbuf[524288];
static unsigned artgeneration,artcomplete;
static unsigned lookupgeneration;
static int cancelled(void){return done()||__atomic_load_n(&artgeneration,__ATOMIC_ACQUIRE)!=lookupgeneration;}
static int waituntil(DWORD start,DWORD interval){while((DWORD)(GetTickCount()-start)<interval){if(cancelled())return 0;Sleep(50);}return !cancelled();}
typedef struct {DWORD last,blocked,delay;int started,blocking;} Provider;
static Provider providers[3];
static int providerok(Provider*p,DWORD now){return !p->blocking||(DWORD)(now-p->blocked)>=p->delay;}
static void providerresult(Provider*p,DWORD now,DWORD status,int ok){if(ok){p->blocking=0;p->delay=0;}else if(status==429||status==503||status>=500||!status){p->blocked=now;p->blocking=1;p->delay=p->delay?p->delay*2:30000;if(p->delay>300000)p->delay=300000;}}
/* Optional local diagnostics: no track names, paths, application IDs or URLs. */
static void diag(const char*line){wchar_t path[1024];DWORD n,written;HANDLE h;if(!__atomic_load_n(&diagnostics,__ATOMIC_ACQUIRE))return;n=GetTempPathW(1024,path);if(!n||n>980)return;wcopy(path+n,1024-n,L"WinampMusicPresence.log");h=CreateFileW(path,4,3,0,4,0,0);if(h==INVALID_HANDLE_VALUE)return;{char b[256];copy(b,sizeof(b),line);add(b,sizeof(b),"\r\n");WriteFile(h,b,(DWORD)len(b),&written,0);}CloseHandle(h);}
static void httpdiag(const wchar_t*host,DWORD status,DWORD error,int ok){char b[256],h[100];Json j={b,sizeof(b),0,0};b[0]=0;utf8(h,sizeof(h),host);raw(&j,h);raw(&j," HTTP ");num(&j,status);raw(&j," Win32 ");num(&j,error);raw(&j,ok?" OK":" failed");diag(b);}
static int httpreq(const wchar_t*host,const wchar_t*path,int head,char*out,size_t cap,const wchar_t*headers,const char*body){HINTERNET session=0,conn=0,req=0;DWORD status=0,size=sizeof(status),got=0;size_t used=0;int ok=0;unsigned which=weq(host,L"musicbrainz.org")?0:weq(host,L"api.deezer.com")?1:2;Provider*pr=&providers[which];DWORD gap=which==0?1200:which==1?1500:250;if(out&&cap)out[0]=0;if(cancelled())return 0;if(!providerok(pr,GetTickCount())){diag("Artwork: provider cooling down");return 0;}if(pr->started&&!waituntil(pr->last,gap))return 0;pr->last=GetTickCount();pr->started=1;session=WinHttpOpen(L"WinampMusicPresence/2.12 (desktop music presence)",4,0,0,0);if(!session)session=WinHttpOpen(L"WinampMusicPresence/2.12 (desktop music presence)",0,0,0,0);if(!session)goto end;WinHttpSetTimeouts(session,2500,2500,3000,3000);conn=WinHttpConnect(session,host,443,0);if(!conn)goto end;req=WinHttpOpenRequest(conn,body?L"POST":head?L"HEAD":L"GET",path,0,0,0,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_ESCAPE_DISABLE);if(!req)goto end;if(body){DWORD policy=0;if(!WinHttpSetOption(req,88,&policy,sizeof(policy)))goto end;}if(!WinHttpSendRequest(req,headers,headers?(DWORD)-1:0,(void*)body,body?(DWORD)len(body):0,body?(DWORD)len(body):0,0)||!WinHttpReceiveResponse(req,0))goto end;if(!WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&status,&size,0)||status!=200)goto end;if(!head&&out){while(used+1<cap&&!cancelled()){if(!WinHttpReadData(req,out+used,(DWORD)(cap-used-1),&got))goto end;if(!got)break;used+=got;}out[used]=0;if(used+1==cap||cancelled())goto end;}ok=1;end:if((!cancelled()||status==429||status==503)&&!(which==1&&ok))providerresult(pr,GetTickCount(),status,ok);httpdiag(host,status,ok||status?0:GetLastError(),ok);if(req)WinHttpCloseHandle(req);if(conn)WinHttpCloseHandle(conn);if(session)WinHttpCloseHandle(session);return ok;}
static void urlenc(Json*j,const char*s){const char*hex="0123456789ABCDEF";while(*s){unsigned char c=(unsigned char)*s++;if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~')jch(j,c);else{jch(j,'%');jch(j,hex[c>>4]);jch(j,hex[c&15]);}}}
static int http(const wchar_t*host,const wchar_t*path,int head,char*out,size_t cap){return httpreq(host,path,head,out,cap,0,0);}
static void lucene(Json*j,const char*s){while(*s){if(*s=='\\'||*s=='"')jch(j,'\\');jch(j,*s++);}}
static const char* skipws(const char*p){while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n')p++;return p;}
/* Lightweight extraction of fields from a single result object, tracking nesting. */
static const char* stringend(const char*p){if(*p!='"')return p;for(p++;*p;p++){if(*p=='\\'&&p[1])p++;else if(*p=='"')return p+1;}return p;}
static const char* objectend(const char*p){int depth=0;while(*p){if(*p=='"'){p=stringend(p);continue;}if(*p=='{')depth++;if(*p=='}'&&!--depth)return p+1;p++;}return p;}
static const char* field(const char*p,const char*end,const char*key){int depth=0;while(p<end&&*p){if(*p=='"'){const char*q=stringend(p);if(depth==1&&(size_t)(q-p)==len(key)+2&&starts(p+1,key)){const char*v=skipws(q);if(*v==':')return skipws(v+1);}p=q;continue;}if(*p=='{'||*p=='[')depth++;else if(*p=='}'||*p==']')depth--;p++;}return 0;}
static int hexval(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;}
static int ucode(const char*p,unsigned*v){int i,h;*v=0;for(i=0;i<4;i++){h=hexval(p[i]);if(h<0)return 0;*v=(*v<<4)|(unsigned)h;}return 1;}
static int getstring(const char*p,char*out,size_t cap){size_t n=0;if(!p||*p!='"'||!cap)return 0;p++;while(*p&&*p!='"'){unsigned c=(unsigned char)*p++;if(c=='\\'){c=(unsigned char)*p++;if(c=='u'){unsigned x,y;if(!ucode(p,&x))return 0;p+=4;if(x>=0xd800&&x<=0xdbff){if(p[0]!='\\'||p[1]!='u'||!ucode(p+2,&y)||y<0xdc00||y>0xdfff)return 0;p+=6;x=0x10000+((x-0xd800)<<10)+(y-0xdc00);}if(!x||(x>=0xdc00&&x<=0xdfff))return 0;if(x<128)c=x;else{int k=x<0x800?2:x<0x10000?3:4;int i;if(n+k>=cap)return 0;for(i=k-1;i>0;i--){out[n+i]=(char)(0x80|(x&63));x>>=6;}out[n]=(char)((k==2?0xc0:k==3?0xe0:0xf0)|x);n+=k;continue;}}else if(c=='n')c='\n';else if(c=='r')c='\r';else if(c=='t')c='\t';else if(c=='b')c='\b';else if(c=='f')c='\f';else if(c!='"'&&c!='\\'&&c!='/')return 0;}if(n+1>=cap)return 0;out[n++]=(char)c;}out[n]=0;return *p=='"';}
/* Read-only artwork resolver. No local image or audio file is uploaded. */
static char coverbuf[524288];
static int publicart(const char*s){return starts(s,"https://")||starts(s,"http://");}
static int coverkind(const char*id,char*out,int group){char path[128],url[1024];wchar_t wpath[128];const char*p,*end,*f,*thumb,*te;if(!validmbid(id)||cancelled())return 0;copy(path,sizeof(path),group?"/release-group/":"/release/");add(path,sizeof(path),id);wide(wpath,128,path);if(!http(L"coverartarchive.org",wpath,0,coverbuf,sizeof(coverbuf)))return 0;p=field(coverbuf,objectend(coverbuf),"images");if(!p||*p!='[')return 0;p=skipws(p+1);while(*p=='{'){end=objectend(p);f=field(p,end,"front");if(f&&starts(f,"true")){thumb=field(p,end,"thumbnails");if(thumb&&*thumb=='{'){te=objectend(thumb);if(getstring(field(thumb,te,"500"),url,sizeof(url))&&publicart(url))goto found;if(getstring(field(thumb,te,"large"),url,sizeof(url))&&publicart(url))goto found;}if(getstring(field(p,end,"image"),url,sizeof(url))&&publicart(url))goto found;}p=skipws(end);if(*p!=',')break;p=skipws(p+1);}return 0;found:if(starts(url,"http://")){copy(out,1024,"https://");add(out,1024,url+7);}else copy(out,1024,url);return 1;}
static int cover(const char*id,char*out){return coverkind(id,out,0);}
static int scoreok(const char*p){int n=0;if(!p)return 0;while(*p>='0'&&*p<='9'){n=n*10+*p++-'0';if(n>100)return 0;}return n>=85;}
static int mbsearch(const char*kind,const char*q){static char path[22000];static wchar_t wpath[22000];Json j={path,sizeof(path),0,0};path[0]=0;raw(&j,"/ws/2/");raw(&j,kind);raw(&j,starts(q,"(recording:")?"/?fmt=json&limit=10&query=":"/?fmt=json&limit=5&query=");urlenc(&j,q);if(j.bad||cancelled())return 0;wide(wpath,22000,path);return http(L"musicbrainz.org",wpath,0,httpbuf,sizeof(httpbuf));}
/* Try actual release covers first, then the distinct release-group covers. A
   release without artwork is not evidence that the whole album lacks artwork. */
static int releases(const char*p,int scores,char*out,int*budget){
    char id[64],groups[10][64];const char*end,*g,*q;int count=0,i;
    if(!p||*p!='[')return 0;q=skipws(p+1);
    while(*q=='{'&&!cancelled()&&*budget>0){
        end=objectend(q);
        if((!scores||scoreok(field(q,end,"score")))&&getstring(field(q,end,"id"),id,sizeof(id))&&validmbid(id)){
            g=field(q,end,"release-group");
            if(g&&*g=='{'&&count<10&&getstring(field(g,objectend(g),"id"),groups[count],64)&&validmbid(groups[count])){
                for(i=0;i<count&&!eq(groups[i],groups[count]);i++){}if(i==count)count++;
            }
            /* Reserve part of the bounded budget for group fallback. */
            if(!count||*budget>3){--*budget;if(cover(id,out))return 1;}
        }
        q=skipws(end);if(*q!=',')break;q=skipws(q+1);
    }
    for(i=0;i<count&&*budget>0&&!cancelled();i++){--*budget;if(coverkind(groups[i],out,1)){diag("Artwork: MusicBrainz release-group cover");return 1;}}
    return 0;
}
static void mbartwork(const Track*t,const Settings*s,char*out){static char query[2200],title[N],artist[N];Json j={query,sizeof(query),0,0};const char*a=t->albumartist[0]?t->albumartist:t->artist;const char*p,*end,*sep;int budget=10;copy(out,1024,s->fallback);if(!s->artwork||cancelled())return;if(validmbid(t->mbid)&&cover(t->mbid,out))return;if(a[0]&&t->album[0]){query[0]=0;raw(&j,"release:\"");lucene(&j,t->album);raw(&j,"\" AND artist:\"");lucene(&j,a);raw(&j,"\"");if(!j.bad&&mbsearch("release",query)&&releases(field(httpbuf,objectend(httpbuf),"releases"),1,out,&budget))return;/* Per-provider pacing is enforced at the HTTP boundary. */}copy(title,N,t->title);copy(artist,N,t->artist);if(!artist[0]&&(sep=find(title," - "))!=0){size_t n=(size_t)(sep-title);if(n<N){cp(artist,title,n);artist[n]=0;copy(title,N,sep+3);}}if(!title[0]||!artist[0]||cancelled())return;query[0]=0;j.n=0;j.bad=0;raw(&j,"recording:\"");lucene(&j,title);raw(&j,"\" AND artist:\"");lucene(&j,artist);raw(&j,"\"");if(j.bad||!mbsearch("recording",query))return;p=field(httpbuf,objectend(httpbuf),"recordings");if(!p||*p!='[')return;budget=10;p=skipws(p+1);while(*p=='{'&&!cancelled()&&budget>0){end=objectend(p);if(scoreok(field(p,end,"score"))&&releases(field(p,end,"releases"),0,out,&budget))return;p=skipws(end);if(*p!=',')break;p=skipws(p+1);}}
/* Deezer plain-text search, with title and artist checks before using a CDN URL. */
/* UTF-8 sanitizing: remove common emoji sequences, keep non-Latin scripts and accents. */
static unsigned rune(const char*s,int*w){unsigned c=(unsigned char)*s;int k,i;*w=1;if(c<128)return c;if(c>=0xc2&&c<=0xdf){k=2;c&=31;}else if(c>=0xe0&&c<=0xef){k=3;c&=15;}else if(c>=0xf0&&c<=0xf4){k=4;c&=7;}else return 0xfffd;for(i=1;i<k;i++){unsigned b=(unsigned char)s[i];if((b&0xc0)!=0x80)return 0xfffd;c=(c<<6)|(b&63);}if((k==3&&c<0x800)||(k==4&&c<0x10000)||c>0x10ffff||(c>=0xd800&&c<=0xdfff))return 0xfffd;*w=k;return c;}
static int emoji(unsigned c){return (c>=0x1f000&&c<=0x1faff)||(c>=0x2600&&c<=0x27bf)||(c>=0x1fc00&&c<=0x1ffff)||(c>=0x2300&&c<=0x23ff)||(c>=0x2b00&&c<=0x2bff)||c==0xfe0f||c==0xfe0e||c==0x200d||c==0x20e3||(c>=0xe0020&&c<=0xe007f)||c==0x3030||c==0x303d||c==0x3297||c==0x3299;}
static void cleantext(char*out,size_t cap,const char*in){size_t n=0;int pending=0;while(*in){int w,w2,w3;unsigned c=rune(in,&w);if(c=='#'||c=='*'||(c>='0'&&c<='9')){unsigned next=rune(in+w,&w2);if(next==0x20e3){in+=w+w2;continue;}if(next==0xfe0f&&rune(in+w+w2,&w3)==0x20e3){in+=w+w2+w3;continue;}}if(emoji(c)||c==0xfffd){in+=w;continue;}if(c<=32||c==0x7f||c==0xa0||(c>=0x2000&&c<=0x200a)){if(n)pending=1;in+=w;continue;}if(n+(size_t)w+(unsigned)pending>=cap)break;if(pending)out[n++]=' ';pending=0;cp(out+n,in,w);n+=w;in+=w;}out[n]=0;}
static void normalized(const char*s,char*out,size_t cap){size_t n=0;while(*s&&n+1<cap){int w;unsigned c=rune(s,&w);switch(c){case 0xc2:case 0xe2:case 0x102:case 0x103:case 0xc0:case 0xe0:case 0xc1:case 0xe1:c='a';break;case 0xce:case 0xee:case 0xcd:case 0xed:c='i';break;case 0x218:case 0x219:case 0x15e:case 0x15f:c='s';break;case 0x21a:case 0x21b:case 0x162:case 0x163:c='t';break;case 0xc9:case 0xe9:case 0xc8:case 0xe8:case 0xca:case 0xea:case 0xcb:case 0xeb:c='e';break;case 0xd3:case 0xf3:case 0xd2:case 0xf2:case 0xd4:case 0xf4:case 0xd6:case 0xf6:case 0xd5:case 0xf5:c='o';break;case 0xda:case 0xfa:case 0xd9:case 0xf9:case 0xdb:case 0xfb:case 0xdc:case 0xfc:c='u';break;case 0xd1:case 0xf1:c='n';break;case 0xc7:case 0xe7:c='c';break;default:break;}if(c>='A'&&c<='Z')c+=32;if((c>='a'&&c<='z')||(c>='0'&&c<='9'))out[n++]=(char)c;else if(c>=0xc0&&!(c>=0x300&&c<=0x36f)&&!emoji(c)&&c!=0xfffd&&!(c>=0x2000&&c<=0x206f)){if(n+(size_t)w>=cap)break;cp(out+n,s,w);n+=w;}s+=w;}out[n]=0;}
static int matchname(const char*a,const char*b,int partial){char x[N],y[N];normalized(a,x,sizeof(x));normalized(b,y,sizeof(y));if(!x[0]||!y[0])return 0;return eq(x,y)||(partial&&len(x)>=4&&len(y)>=4&&(find(x,y)||find(y,x)));}
static void trimjunk(char*t){static const char*labels[]={"officialvideo","officialmusicvideo","officialhdvideo","officialvideohd","officialaudio","lyricvideo","lyricsvideo","lyrics","officiallyricvideo","officialvisualizer","visualizer","musicvideo","hd","4k","1080p","720p",0};char b[N],norm[N],out[N];size_t i=0,k=0;while(t[i]&&k+1<N){if(t[i]=='('||t[i]=='['){size_t e=i+1;char close=t[i]=='('?')':']';int j;while(t[e]&&t[e]!=close)e++;if(t[e]){cp(b,t+i+1,e-i-1);b[e-i-1]=0;normalized(b,norm,N);for(j=0;labels[j]&&!eq(labels[j],norm);j++){}if(labels[j]){if(k&&out[k-1]!=' '&&t[e+1]&&t[e+1]!=' ')out[k++]=' ';i=e+1;continue;}}}out[k++]=t[i++];}out[k]=0;cleantext(t,N,out);}
static int splittrack(const char*source,char*artist,char*title,int requiretitle){const char*sep=find(source," - "),*p;int width=3;char a[N],b[N];size_t n;p=find(source," – ");if(p&&(!sep||p<sep)){sep=p;width=5;}p=find(source," — ");if(p&&(!sep||p<sep)){sep=p;width=5;}if(!sep)return 0;n=(size_t)(sep-source);if(!n||n>=N)return 0;cp(a,source,n);a[n]=0;cleantext(b,N,sep+width);trimjunk(b);if(!a[0]||!b[0])return 0;if(artist[0]&&!matchname(artist,a,0))return 0;if(requiretitle&&!matchname(title,b,0))return 0;if(!artist[0])copy(artist,N,a);if(!requiretitle)copy(title,N,b);return 1;}
static void searchtags(const Track*t,char*artist,char*title){char base[N],clean[N],full[N];cleantext(artist,N,t->artist);cleantext(title,N,t->title);trimjunk(title);if(t->file[0]){const wchar_t*f=t->file,*name=f;while(*f){if(*f==L'\\'||*f==L'/')name=f+1;f++;}utf8(base,N,name);utf8(full,N,t->file);cleantext(clean,N,base);if(eq(title,clean)||eq(title,full)||!title[0]){size_t n=len(base),i=n;while(i&&base[i-1]!='.')i--;if(i&&n-i<=8)base[i-1]=0;cleantext(title,N,base);trimjunk(title);}}if(splittrack(title,artist,title,0)){while(splittrack(title,artist,title,0)){}return;}if(artist[0]){const char*p=title;while(*p){if(*p==' '){size_t n=(size_t)(p-title);char pre[N];cp(pre,title,n);pre[n]=0;if(matchname(pre,artist,0)&&p[1]){copy(title,N,p+1);break;}}p++;}}if(!artist[0]&&t->file[0]){size_t n=len(base),i=n;while(i&&base[i-1]!='.')i--;if(i&&n-i<=8)base[i-1]=0;cleantext(clean,N,base);trimjunk(clean);splittrack(clean,artist,title,1);}}
static void cleantrack(Track*t){char a[N],b[N];searchtags(t,a,b);copy(t->artist,N,a);copy(t->title,N,b);cleantext(b,N,t->album);copy(t->album,N,b);cleantext(b,N,t->albumartist);copy(t->albumartist,N,b);}
/* A separator-free video title is resolved only if its complete text agrees with
   the catalog's artist credit and recording title. Never guess a word boundary. */
static void creditnorm(const char*in,char*out,size_t cap){char token[N],norm[N];size_t n=0;out[0]=0;while(*in){int w;unsigned c=rune(in,&w);if(c<=32||c=='&'||c==','||c=='/'||c==0xd7||c=='+'||c==0x2013||c==0x2014||c=='-'){in+=w;continue;}n=0;while(*in){c=rune(in,&w);if(c<=32||c=='&'||c==','||c=='/'||c==0xd7||c=='+'||c==0x2013||c==0x2014||c=='-')break;if(n+(size_t)w>=N)break;cp(token+n,in,w);n+=w;in+=w;}if(!n){in+=w;continue;}token[n]=0;normalized(token,norm,N);if(!eq(norm,"x")&&!eq(norm,"and")&&!eq(norm,"feat")&&!eq(norm,"ft")&&!eq(norm,"featuring")&&!eq(norm,"with"))add(out,cap,norm);}}
static int combinedmatch(const char*source,const char*artist,const char*title){char a[N],b[N],c[N],full[N*2];if(!artist[0]||!title[0])return 0;creditnorm(source,a,N);creditnorm(artist,b,N);creditnorm(title,c,N);if(!a[0]||!b[0]||!c[0])return 0;copy(full,sizeof(full),b);add(full,sizeof(full),c);return eq(a,full);}
static int mbcredit(const char*obj,const char*end,char*out){const char*p=field(obj,end,"artist-credit"),*e;char name[N],join[N];out[0]=0;if(!p||*p!='[')return 0;p=skipws(p+1);while(*p=='{'){e=objectend(p);if(!getstring(field(p,e,"name"),name,N)){const char*a=field(p,e,"artist");if(!a||*a!='{'||!getstring(field(a,objectend(a),"name"),name,N))return 0;}add(out,N,name);if(getstring(field(p,e,"joinphrase"),join,N))add(out,N,join);p=skipws(e);if(*p!=',')break;p=skipws(p+1);}return out[0]!=0;}
static int hasfulltitle(const char*array,const char*source){const char*p=array,*e;char title[N];if(!p||*p!='[')return 0;p=skipws(p+1);while(*p=='{'){e=objectend(p);if(getstring(field(p,e,"title"),title,N)&&matchname(source,title,0))return 1;p=skipws(e);if(*p!=',')break;p=skipws(p+1);}return 0;}
static const char* mbcombined(const char*json,const char*source,char*artist,char*title){const char*p=field(json,objectend(json),"recordings"),*e;char a[N],t[N];if(!p||*p!='['||hasfulltitle(p,source))return 0;p=skipws(p+1);while(*p=='{'){e=objectend(p);if(mbcredit(p,e,a)&&getstring(field(p,e,"title"),t,N)&&combinedmatch(source,a,t)){copy(artist,N,a);copy(title,N,t);return p;}p=skipws(e);if(*p!=',')break;p=skipws(p+1);}return 0;}
/* Search each word across both recording and artist fields, not just recording. */
static void combinedquery(const char*source,char*out,size_t cap){Json j={out,cap,0,0};const char*p=source;char tok[N],norm[N];int count=0;out[0]=0;while(*p&&count<16){size_t n=0;while(*p==' ')p++;while(*p&&*p!=' '&&n+1<N)tok[n++]=*p++;tok[n]=0;creditnorm(tok,norm,N);if(!norm[0])continue;if(count++)raw(&j," AND ");raw(&j,"(recording:\"");lucene(&j,tok);raw(&j,"\" OR artist:\"");lucene(&j,tok);raw(&j,"\")");}if(j.bad)out[0]=0;}
static int resolvecombined(Track*t,char*out){static char query[6500],a[N],title[N];const char*p;int budget=10;combinedquery(t->title,query,sizeof(query));if(!query[0]||!mbsearch("recording",query))return 0;p=mbcombined(httpbuf,t->title,a,title);if(!p)return 0;copy(t->artist,N,a);copy(t->title,N,title);diag("Metadata: matched combined video title in MusicBrainz");return releases(field(p,objectend(p),"releases"),0,out,&budget);}
static int deezerparse(const char*json,const char*artist,const char*title,char*out){const char*p=field(json,objectend(json),"data"),*e,*a,*al;char rt[N],ra[N],url[1024];if(!p||*p!='[')return 0;p=skipws(p+1);while(*p=='{'){e=objectend(p);a=field(p,e,"artist");al=field(p,e,"album");if(a&&*a=='{'&&al&&*al=='{'&&getstring(field(p,e,"title"),rt,N)&&getstring(field(a,objectend(a),"name"),ra,N)&&matchname(title,rt,0)&&matchname(artist,ra,1)){if((getstring(field(al,objectend(al),"cover_big"),url,sizeof(url))||getstring(field(al,objectend(al),"cover_medium"),url,sizeof(url)))&&starts(url,"https://")&&len(url)<=256){copy(out,1024,url);return 1;}}p=skipws(e);if(*p!=',')break;p=skipws(p+1);}return 0;}
static int deezercombined(const char*json,Track*t,char*out){const char*p=field(json,objectend(json),"data"),*e,*a,*al;char rt[N],ra[N],url[1024];if(!p||*p!='['||hasfulltitle(p,t->title))return 0;p=skipws(p+1);while(*p=='{'){e=objectend(p);a=field(p,e,"artist");al=field(p,e,"album");if(a&&*a=='{'&&getstring(field(a,objectend(a),"name"),ra,N)&&getstring(field(p,e,"title"),rt,N)&&combinedmatch(t->title,ra,rt)){copy(t->artist,N,ra);copy(t->title,N,rt);if(al&&*al=='{'&&(getstring(field(al,objectend(al),"cover_big"),url,sizeof(url))||getstring(field(al,objectend(al),"cover_medium"),url,sizeof(url)))&&starts(url,"https://")&&len(url)<=256){copy(out,1024,url);return 1;}return 0;}p=skipws(e);if(*p!=',')break;p=skipws(p+1);}return 0;}
static int deezer(Track*t,char*out){static char path[6600],artist[N],title[N];static wchar_t wpath[6600];Json j={path,sizeof(path),0,0};copy(artist,N,t->artist);copy(title,N,t->title);if(!title[0])return 0;path[0]=0;raw(&j,"/search?q=");if(artist[0]){urlenc(&j,artist);raw(&j,"%20");}urlenc(&j,title);raw(&j,"&limit=8");if(j.bad||cancelled())return 0;wide(wpath,6600,path);if(!http(L"api.deezer.com",wpath,0,httpbuf,sizeof(httpbuf)))return 0;if(field(httpbuf,objectend(httpbuf),"error")){diag("Deezer returned API error");providerresult(&providers[1],GetTickCount(),503,0);return 0;}providerresult(&providers[1],GetTickCount(),200,1);return artist[0]?deezerparse(httpbuf,artist,title,out):deezercombined(httpbuf,t,out);}
static void put32(unsigned char*p,uint32_t v);
#include "fingerprint.h"
static void artwork(Track*cleaned,const Settings*s,char*out){copy(out,1024,s->fallback);if(!s->artwork||!usescatalog(s)||cancelled()){diag("Artwork lookup disabled");return;}diag(cleaned->artist[0]?"Artwork: artist available":"Artwork: artist missing");if(!cleaned->artist[0]&&resolvecombined(cleaned,out))return;if(s->provider!=PROVIDER_MB&&deezer(cleaned,out)){diag("Artwork: Deezer match");return;}diag("Artwork: trying MusicBrainz");mbartwork(cleaned,s,out);diag(!eq(out,s->fallback)?"Artwork: MusicBrainz match":"Artwork: no match, fallback");}
/* Pipe framing: op 0 handshake, op 1 JSON, op 2 close, op 3 ping, op 4 pong. */
static HANDLE pipeh=INVALID_HANDLE_VALUE;static unsigned char incoming[65536],outgoing[8192];static size_t received;static int ready;static DWORD handshakeTick;
static void disconnect(void){if(pipeh!=INVALID_HANDLE_VALUE)CloseHandle(pipeh);pipeh=INVALID_HANDLE_VALUE;received=0;ready=0;}
static void put32(unsigned char*p,uint32_t v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);p[2]=(unsigned char)(v>>16);p[3]=(unsigned char)(v>>24);}
static uint32_t get32(const unsigned char*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static int frame(unsigned op,const void*p,size_t n){DWORD sent=0;if(pipeh==INVALID_HANDLE_VALUE||n+8>sizeof(outgoing))return 0;put32(outgoing,op);put32(outgoing+4,(uint32_t)n);cp(outgoing+8,p,n);if(!WriteFile(pipeh,outgoing,(DWORD)(n+8),&sent,0)||sent!=n+8){disconnect();return 0;}return 1;}
static void connectpipe(const char*id){wchar_t path[]=L"\\\\.\\pipe\\discord-ipc-0";int i;DWORD mode=PIPE_NOWAIT;char hello[128],actual[32];Json j={hello,sizeof(hello),0,0};for(i=0;i<10;i++){path[sizeof(path)/sizeof(path[0])-2]=(wchar_t)('0'+i);pipeh=CreateFileW(path,GENERIC_READ|GENERIC_WRITE,0,0,OPEN_EXISTING,0,0);if(pipeh!=INVALID_HANDLE_VALUE)break;}if(pipeh==INVALID_HANDLE_VALUE)return;if(!SetNamedPipeHandleState(pipeh,&mode,0,0)){disconnect();return;}hello[0]=0;raw(&j,"{\"v\":1,\"client_id\":");if(eq(id,DEFAULT_APP_SELECTOR)){decode_default_app(actual);quote(&j,actual,32);zero(actual,sizeof(actual));}else quote(&j,id,32);jch(&j,'}');handshakeTick=GetTickCount();frame(0,hello,len(hello));zero(hello,sizeof(hello));zero(outgoing,sizeof(outgoing));}
static void pump(void){DWORD got=0;uint32_t op,n;static char text[65536];size_t i;int attempts=0;while(pipeh!=INVALID_HANDLE_VALUE&&attempts++<8){if(received==sizeof(incoming)){disconnect();return;}if(!ReadFile(pipeh,incoming+received,(DWORD)(sizeof(incoming)-received),&got,0)){if(GetLastError()==ERROR_NO_DATA)break;disconnect();return;}if(!got)break;received+=got;while(received>=8){op=get32(incoming);n=get32(incoming+4);if(n>sizeof(incoming)-8){disconnect();return;}if(received<n+8)break;if(op==2){disconnect();return;}if(op==3&&!frame(4,incoming+8,n))return;if(op==1){cp(text,incoming+8,n);text[n]=0;if(find(text,"\"READY\""))ready=1;if(find(text,"\"SET_ACTIVITY\"")){if(find(text,"\"ERROR\""))diag("Discord SET_ACTIVITY error");else if(find(text,"mp:"))diag("Discord SET_ACTIVITY response: media proxy image");else if(find(text,"\"large_image\""))diag("Discord SET_ACTIVITY response: large image field");else diag("Discord SET_ACTIVITY response: no large image field");}if(find(text,"\"ERROR\"")){OutputDebugStringA("Winamp Music Presence: Discord RPC error.\n");}}for(i=0;i<received-n-8;i++)incoming[i]=incoming[i+n+8];received-=n+8;}}if(!ready&&pipeh!=INVALID_HANDLE_VALUE&&(DWORD)(GetTickCount()-handshakeTick)>10000)disconnect();}
static Track cur,previous;static Settings settings,oldsettings;static char art[1024],artkey[10000],lastid[32],payload[4096];
/* Separate cover worker avoids blocking Discord or Winamp during HTTP requests. */
static HANDLE artthread, fpthread;static Track artrequest;static Settings artsettings;static char resultart[1024],resultartist[N],resulttitle[N];
/* Session-local cache: successful URLs only. Failures get a bounded retry delay, not permanent negative caching. */
#define CACHE_COUNT 128
#define CACHE_TTL 21600000u
#define RETRY_FIRST 30000u
#define RETRY_MAX 300000u
typedef struct {char key[2800],url[1024],artist[N],title[N];DWORD saved,used;} CacheEntry;
static CacheEntry cache[CACHE_COUNT];
static void makekey(const Track*t,char*out,size_t cap){out[0]=0;add(out,cap,t->artist);add(out,cap,"\n");add(out,cap,t->title);add(out,cap,"\n");add(out,cap,t->album);add(out,cap,"\n");add(out,cap,t->albumartist);add(out,cap,"\n");add(out,cap,t->mbid);if(!t->artist[0]){Json j;const wchar_t*f=t->file;uint32_t h=2166136261u;while(*f){h=(h^(unsigned)*f++)*16777619u;}j.p=out;j.cap=cap;j.n=len(out);j.bad=0;raw(&j,"\n");num(&j,t->duration>0?(unsigned)t->duration:0);raw(&j,"\n");num(&j,h);}}
static void lookupkey(const Track*t,const Settings*s,char*out,size_t cap){makekey(t,out,cap);if(usesfingerprint(s)){Json j={out,cap,len(out),0};const wchar_t*f=t->file;uint32_t h=2166136261u;while(*f)h=(h^(unsigned)*f++)*16777619u;raw(&j,"\nFP2:");num(&j,h);raw(&j,":");num(&j,t->duration>0?(unsigned)t->duration:0);}}
static void providerkey(const Track*t,const Settings*s,char*out,size_t cap){makekey(t,out,cap);if(s->provider!=PROVIDER_LEGACY){add(out,cap,s->provider==PROVIDER_MB?"\nProvider:MB":s->provider==PROVIDER_SONGREC?"\nProvider:SR":s->provider==PROVIDER_CATALOG?"\nProvider:Catalog":"\nProvider:Both");}}
static int cacheget(const char*key,DWORD now,char*out){int i;for(i=0;i<CACHE_COUNT;i++)if(cache[i].key[0]&&eq(cache[i].key,key)&&(DWORD)(now-cache[i].saved)<CACHE_TTL){cache[i].used=now;copy(out,1024,cache[i].url);return 1;}return 0;}
static void cacheput(const char*key,const char*url,DWORD now){int i,slot=0;DWORD age=0;if(!key[0]||!publicart(url))return;for(i=0;i<CACHE_COUNT;i++){if(eq(cache[i].key,key)||!cache[i].key[0]||(DWORD)(now-cache[i].saved)>=CACHE_TTL){slot=i;break;}if((DWORD)(now-cache[i].used)>=age){age=(DWORD)(now-cache[i].used);slot=i;}}copy(cache[slot].key,sizeof(cache[slot].key),key);copy(cache[slot].url,sizeof(cache[slot].url),url);cache[slot].artist[0]=cache[slot].title[0]=0;cache[slot].saved=cache[slot].used=now;}
static void cachemeta(const char*key,Track*t,int store){int i;for(i=0;i<CACHE_COUNT;i++)if(eq(cache[i].key,key)){if(store){copy(cache[i].artist,N,t->artist);copy(cache[i].title,N,t->title);}else if(cache[i].artist[0]&&cache[i].title[0]){copy(t->artist,N,cache[i].artist);copy(t->title,N,cache[i].title);}return;}}
static DWORD retrydelay(DWORD old){return !old?RETRY_FIRST:old>=RETRY_MAX/2?RETRY_MAX:old*2;}
/* Fingerprinting starts first but must never monopolize the cover worker.
   Both workers publish only for the current request generation. */
static unsigned fpcomplete, fpmatched;
static int fpcached, fphasidentity;
static FileIdentity fpidentity;
static Track fpresult;
static char fpcover[1024];
static DWORD WINAPI fploop(void*unused){
    static Track t; static Settings s; static char result[1024];
    FileIdentity id; unsigned seen=0,g; int ok,hasid,fromdisk;
    (void)unused;
    while(!done()){
        enter();g=__atomic_load_n(&artgeneration,__ATOMIC_ACQUIRE);
        if(g!=seen){t=artrequest;s=artsettings;}leave();
        if(!g||g==seen){Sleep(100);continue;}
        seen=g;fpgeneration=g;ok=fromdisk=hasid=0;result[0]=0;
        if(s.enabled&&usesfingerprint(&s)&&(t.status==1||t.status==3)){
            diag("Fingerprint: starting request");
            hasid=s.persistent&&fileidentity(t.file,&id);
            if(hasid&&diskget(&id,&t,result,s.provider)){ok=fromdisk=1;diag("Fingerprint: persistent cache hit");}
            else ok=identifyaudio(&t,&s,result);
        }else diag("Fingerprint: disabled in INI");
        enter();if(g==__atomic_load_n(&artgeneration,__ATOMIC_ACQUIRE)){
            fpcomplete=g;fpmatched=ok?g:0;fpcached=fromdisk;fphasidentity=hasid;if(hasid)fpidentity=id;fpresult=t;copy(fpcover,sizeof(fpcover),result);
        }leave();
    }return 0;
}
static void publishart(unsigned g,const Track*t,const char*result){
    enter();if(g==__atomic_load_n(&artgeneration,__ATOMIC_ACQUIRE)){
        copy(resultart,sizeof(resultart),result);copy(resultartist,N,t->artist);copy(resulttitle,N,t->title);artcomplete=g;
    }leave();
}
static int waitforfingerprint(int enabled,int finished,DWORD elapsed){return enabled&&!finished&&elapsed<2000;}
/* A fingerprint match is evidence, not proof: samples/remixes can match a
   different recording. Protect existing credible metadata from contradictions.
   For title-only files, require title or full-credit agreement, except for
   obvious placeholder names. This rule is independent of response order. */
static int placeholdertitle(const char*title){
    char n[N];const char*p;normalized(title,n,sizeof(n));
    if(!n[0]||eq(n,"unknown")||eq(n,"unknowntrack")||eq(n,"unknownartist")||eq(n,"untitled"))return 1;
    p=n;if(starts(p,"track"))p+=5;else if(starts(p,"audio"))p+=5;
    if(!*p)return 0;while(*p>='0'&&*p<='9')p++;return !*p;
}
static int fingerprintcompatible(const Track*known,const Track*candidate){
    char a[N],b[N];
    if(!candidate->artist[0]||!candidate->title[0])return 0;
    if(known->artist[0]){
        creditnorm(known->artist,a,N);creditnorm(candidate->artist,b,N);
        return a[0]&&eq(a,b)&&matchname(known->title,candidate->title,0);
    }
    return placeholdertitle(known->title)||matchname(known->title,candidate->title,0)||combinedmatch(known->title,candidate->artist,candidate->title);
}
/* Retain a cover already selected for the same identity, rather than visibly
   replacing it with a different edition. Never keep art for a different identity. */
static int fingerprintkeepcover(const Track*known,const Track*candidate,const Settings*s,const char*url){
    return s->artwork&&known->artist[0]&&matchname(known->title,candidate->title,0)&&fingerprintcompatible(known,candidate)&&publicart(url)&&!eq(url,s->fallback);
}
static DWORD WINAPI artloop(void*unused){
    static Track t,original,candidate; static Settings s; static char result[1024],key[2800],recognizedArt[1024],candidateArt[1024];
    unsigned generation=0,g;DWORD failed=0,delay=0,began=0;int complete=0,identified=0,finished=0,checked=0;
    (void)unused;
    while(!done()){
        enter();g=__atomic_load_n(&artgeneration,__ATOMIC_ACQUIRE);
        if(g!=generation){t=original=artrequest;s=artsettings;}leave();
        if(!g){Sleep(100);continue;}
        if(g!=generation){generation=g;lookupgeneration=g;complete=identified=checked=0;failed=delay=0;began=GetTickCount();copy(result,sizeof(result),s.fallback);recognizedArt[0]=0;providerkey(&t,&s,key,sizeof(key));diag(s.provider==PROVIDER_MB?"Recognition: MusicBrainz only":s.provider==PROVIDER_SONGREC?"Recognition: SongRec only":s.provider==PROVIDER_BOTH?"Recognition: combined":usesfingerprint(&s)?"Recognition: legacy combined":"Recognition: MusicBrainz + Deezer");}
        {int got=0,fromdisk=0,hasid=0;FileIdentity id;
        enter();finished=fpcomplete==g;
        if(usesfingerprint(&s)&&!checked&&finished){
            checked=1;
            if(fpmatched==g){candidate=fpresult;copy(candidateArt,sizeof(candidateArt),fpcover);fromdisk=fpcached;hasid=fphasidentity;if(hasid)id=fpidentity;got=1;}
        }leave();
        if(got&&!cancelled()){
            if(s.provider!=PROVIDER_SONGREC&&s.provider!=PROVIDER_BOTH&&(!fingerprintcompatible(&original,&candidate)||!fingerprintcompatible(&t,&candidate))){
                diag("Fingerprint: conflicting identity rejected; keeping metadata and artwork");
            }else{
                int keep=s.provider!=PROVIDER_BOTH&&fingerprintkeepcover(&t,&candidate,&s,result);
                /* Keep a complete, agreeing tag/catalog identity; otherwise fill missing information. */
                if(s.provider==PROVIDER_SONGREC||s.provider==PROVIDER_BOTH||!t.artist[0]||!matchname(t.title,candidate.title,0))t=candidate;
                identified=1;complete=0;failed=delay=0;
                providerkey(&t,&s,key,sizeof(key));add(key,sizeof(key),"\nRecognized");
                copy(recognizedArt,sizeof(recognizedArt),keep?result:candidateArt);
                copy(result,sizeof(result),s.fallback);
                if(s.artwork&&recognizedArt[0]){copy(result,sizeof(result),recognizedArt);complete=1;}
                if(!s.artwork)complete=1;
                if(!cancelled())publishart(g,&t,result);
                diag(s.provider==PROVIDER_BOTH?"Fingerprint: Combined mode prefers SongRec identity and artwork":keep?"Fingerprint: accepted; keeping existing artwork":"Fingerprint: identity accepted");
                if(s.persistent&&!fromdisk&&hasid&&!cancelled()&&recognizedArt[0])diskput(&id,&t,recognizedArt,g,s.provider);
            }
        }}
        if((s.provider==PROVIDER_SONGREC||s.provider==PROVIDER_BOTH)&&!finished){Sleep(100);continue;}
        if(waitforfingerprint(usesfingerprint(&s),finished,(DWORD)(GetTickCount()-began))){Sleep(100);continue;}
        if(complete||(delay&&(DWORD)(GetTickCount()-failed)<delay)){Sleep(100);continue;}
        copy(result,sizeof(result),s.fallback);
        if(!s.artwork){complete=1;}
        else if(identified&&recognizedArt[0]){copy(result,sizeof(result),recognizedArt);complete=1;}
        else if(!usescatalog(&s)){complete=1;}
        else if(cacheget(key,GetTickCount(),result)){diag("Artwork: cache hit");if(!identified)cachemeta(key,&t,0);complete=1;}
        else {
            diag(identified?"Artwork: searching fingerprint identity":"Artwork: searching original metadata (independent of fingerprint)");
            artwork(&t,&s,result);
            if(!cancelled()&&!eq(result,s.fallback)&&publicart(result)){
                cacheput(key,result,GetTickCount());cachemeta(key,&t,1);complete=1;
            }else if(!cancelled()){failed=GetTickCount();delay=retrydelay(delay);diag("Artwork: retry scheduled");}
        }
        if(!cancelled())publishart(g,&t,result);
    }return 0;
}
static int trackchanged(const Track*a,const Track*b){return !weq(a->file,b->file)||a->rate!=b->rate||a->channels!=b->channels||a->bitrate!=b->bitrate||!eq(a->title,b->title)||!eq(a->artist,b->artist)||!eq(a->album,b->album);}
/* A paused seek changes the corrected progress bar, not the pause-age timer. */
static int presencemetadatachanged(const Track*t,const Track*prev,const Settings*s,const Settings*old){
    return trackchanged(t,prev)||t->status!=prev->status||t->duration!=prev->duration||s->progress!=old->progress||s->display!=old->display||s->hide_filedata!=old->hide_filedata||s->hide_format!=old->hide_format||s->hide_rate!=old->hide_rate||s->hide_bitrate!=old->hide_bitrate||s->hide_channels!=old->hide_channels||s->hide_pause_label!=old->hide_pause_label||!eq(s->separator,old->separator)||
        (t->status==3&&(s->pausemode!=old->pausemode||s->paused!=old->paused||
         (s->pausemode==PAUSE_PROGRESS&&t->position/1000!=prev->position/1000)));
}
static DWORD WINAPI loop(void*unused){
    PresenceTiming sent={-1,0,0,0},clear={0};
    DWORD lastconnect=0,lastsend=0;unsigned generation=0;static char key[10000];int dirty=1;
    (void)unused;
    while(!done()){
        DWORD now=GetTickCount();PresenceTiming timing;
        enter();cur=shared;settings=cfg;leave();
        if(!settings.enabled||(!eq(settings.id,DEFAULT_APP_SELECTOR)&&!validid(settings.id))){
            if(generation){enter();zero(&artrequest,sizeof(artrequest));zero(&artsettings,sizeof(artsettings));__atomic_add_fetch(&artgeneration,1,__ATOMIC_RELEASE);leave();generation=0;}
            if(pipeh!=INVALID_HANDLE_VALUE){
                if(ready){build(payload,sizeof(payload),&cur,&settings,"",clear);frame(1,payload,len(payload));}
                disconnect();
            }
            sent.active=-1;dirty=1;lastconnect=0;Sleep(250);continue;
        }
        if(!eq(settings.id,lastid)){disconnect();copy(lastid,sizeof(lastid),settings.id);dirty=1;lastconnect=0;sent.active=-1;}
        if(pipeh==INVALID_HANDLE_VALUE&&(!lastconnect||(DWORD)(now-lastconnect)>=2000)){
            lastconnect=now;connectpipe(settings.id);dirty=1;sent.active=-1;
        }
        pump();
        timing=presencetiming(&cur,&settings,now,unixms());
        /* Match legacy ShowPaused=0: hidden activity cancels outstanding lookup.
           Successful results already in the existing caches remain available. */
        if(timing.active){
            lookupkey(&cur,&settings,key,sizeof(key));
            if(!eq(key,artkey)||settings.artwork!=oldsettings.artwork||settings.provider!=oldsettings.provider||settings.fingerprint!=oldsettings.fingerprint||settings.persistent!=oldsettings.persistent||!weq(settings.songrec,oldsettings.songrec)||!eq(settings.fallback,oldsettings.fallback)||!generation){
                copy(artkey,sizeof(artkey),key);copy(art,sizeof(art),settings.fallback);
                enter();artrequest=cur;artsettings=settings;generation=__atomic_add_fetch(&artgeneration,1,__ATOMIC_RELEASE);leave();dirty=1;
            }
            enter();
            if(artcomplete==generation){
                if(!eq(art,resultart)){copy(art,sizeof(art),resultart);dirty=1;}
                if((settings.artwork||usesfingerprint(&settings))&&resultartist[0]&&resulttitle[0]){copy(cur.artist,N,resultartist);copy(cur.title,N,resulttitle);}
            }
            leave();
        }else if(generation){
            enter();zero(&artrequest,sizeof(artrequest));zero(&artsettings,sizeof(artsettings));__atomic_add_fetch(&artgeneration,1,__ATOMIC_RELEASE);leave();generation=0;
        }
        if(presencemetadatachanged(&cur,&previous,&settings,&oldsettings))dirty=1;
        if(presenceupdate(&timing,&sent,cur.status,dirty,(DWORD)(now-lastsend))&&presencecanwrite(ready,&sent,(DWORD)(now-lastsend))){
            build(payload,sizeof(payload),&cur,&settings,art,timing);
            if(payload[0]&&frame(1,payload,len(payload))){
                if(timing.active)diag(art[0]?"Discord sent activity with artwork":"Discord sent activity without artwork");
                else diag("Discord cleared activity");
                lastsend=now;sent=timing;dirty=0;
            }
        }
        previous=cur;oldsettings=settings;Sleep(200);
    }
    if(ready){build(payload,sizeof(payload),&cur,&settings,"",clear);frame(1,payload,len(payload));}
    disconnect();return 0;
}
static int init(void){if(!configpaths()){MessageBoxW(plugin.hwndParent,L"Unable to locate the Local AppData configuration folder.",L"Winamp Music Presence",0x10);return 1;}if(!prepareconfig())MessageBoxW(plugin.hwndParent,L"Unable to create or migrate the Local AppData INI. Check the configuration file in Preferences. The old INI has not been removed.",L"Winamp Music Presence",0x30);__atomic_store_n(&stopping,0,__ATOMIC_RELEASE);readsettings();diag("Winamp Music Presence 2.12 started");timer=SetTimer(0,0,500,sample);if(!timer)return 1;fpthread=CreateThread(0,0,fploop,0,0,0);artthread=CreateThread(0,0,artloop,0,0,0);worker=CreateThread(0,0,loop,0,0,0);if(!worker||!artthread||!fpthread){quit();return 1;}return 0;}
#include "settings_dialog.h"
static void quit(void){if(timer){KillTimer(0,timer);timer=0;}__atomic_store_n(&stopping,1,__ATOMIC_RELEASE);if(worker){WaitForSingleObject(worker,0xffffffff);CloseHandle(worker);worker=0;}if(artthread){WaitForSingleObject(artthread,0xffffffff);CloseHandle(artthread);artthread=0;}if(fpthread){WaitForSingleObject(fpthread,0xffffffff);CloseHandle(fpthread);fpthread=0;}}
__declspec(dllexport) Plugin* winampGetGeneralPurposePlugin(void){return &plugin;}
