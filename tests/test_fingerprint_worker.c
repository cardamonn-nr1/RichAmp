/* Exercise production fploop -> identifyaudio -> runsongrec -> parser with
   simulated process handles and stdout, not a real SongRec binary. */
#define main unit_payload_main
#include "test_payload.c"
#undef main
static DWORD ticks=1000;
static int launches,pipes,consumed,mode,missing,closed[16],autodetect,errconsumed;
static const char*stderr_message="";
static const char* response="{\"matches\":[{}],\"track\":{\"title\":\"Real Song\",\"subtitle\":\"Real Artist\",\"images\":{\"coverart\":\"https://example.com/cover.jpg\"}}}";
static const wchar_t* exe=L"C:\\Program Files\\SongRec\\songrec.exe";
static const wchar_t* song=L"C:\\Music\\Țară 01.mp3";
DWORD GetTickCount(void){return ticks;}
DWORD GetLastError(void){return 0;}
DWORD GetTempPathW(DWORD n,wchar_t*out){(void)n;(void)out;assert(0);return 0;}
void Sleep(DWORD n){ticks+=n;if(fpcomplete==artgeneration)stopping=1;assert(ticks<200000);}
DWORD GetFileAttributesW(LPCWSTR p){if(autodetect&&weq(p,L"C:\\Winamp\\Plugins\\SongRec\\songrec.exe"))return 0;if(weq(p,exe))return missing?0xffffffffu:0;return weq(p,song)?0:0xffffffffu;}
UINT GetDriveTypeW(LPCWSTR p){assert(weq(p,L"C:\\"));return 3;}
BOOL GetFileAttributesExW(LPCWSTR p,int n,void*d){(void)p;(void)n;(void)d;assert(0);return 0;}
DWORD GetEnvironmentVariableW(LPCWSTR p,wchar_t*out,DWORD n){(void)p;(void)out;(void)n;return 0;}
BOOL CreateDirectoryW(LPCWSTR p,void*a){(void)p;(void)a;assert(0);return 0;}
HANDLE CreateFileW(LPCWSTR p,DWORD a,DWORD b,void*c,DWORD d,DWORD e,HANDLE f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;assert(weq(p,L"NUL"));return (HANDLE)5;}
BOOL CreatePipe(HANDLE*r,HANDLE*w,SECURITY_ATTRIBUTES*a,DWORD n){(void)n;assert(a->bInheritHandle);*r=(HANDLE)(uintptr_t)(1+pipes*2);*w=(HANDLE)(uintptr_t)(2+pipes*2);pipes++;return 1;}
BOOL SetHandleInformation(HANDLE h,DWORD a,DWORD b){assert((h==(HANDLE)1||h==(HANDLE)3)&&a==1&&b==0);return 1;}
BOOL InitializeProcThreadAttributeList(void*p,DWORD n,DWORD f,size_t*z){(void)f;assert(n==1);*z=128;return p!=0;}
BOOL UpdateProcThreadAttribute(void*p,DWORD f,ULONG_PTR id,void*v,size_t n,void*a,size_t*b){HANDLE*h=v;(void)p;(void)f;(void)a;(void)b;assert(id==0x20002&&n==3*sizeof(HANDLE)&&h[0]==(HANDLE)2&&h[1]==(HANDLE)5&&h[2]==(HANDLE)4);return 1;}
void DeleteProcThreadAttributeList(void*p){assert(p);}
BOOL CreateProcessW(LPCWSTR p,wchar_t*c,void*a,void*b,BOOL inherit,DWORD flags,void*e,LPCWSTR d,STARTUPINFOW*s,PROCESS_INFORMATION*i){(void)a;(void)b;(void)e;assert(weq(p,exe)&&weq(d,L"C:\\Program Files\\SongRec\\")&&inherit&&flags==0x08080000&&s->hStdOutput==(HANDLE)2);assert(weq(c,L"\"C:\\Program Files\\SongRec\\songrec.exe\" audio-file-to-recognized-song \"C:\\Music\\Țară 01.mp3\""));i->hProcess=(HANDLE)6;i->hThread=(HANDLE)7;launches++;return 1;}
BOOL PeekNamedPipe(HANDLE h,void*b,DWORD n,DWORD*r,DWORD*a,DWORD*l){(void)b;(void)n;(void)r;(void)l;assert(h==(HANDLE)1||h==(HANDLE)3);*a=h==(HANDLE)1&&!consumed?(DWORD)len(response):h==(HANDLE)3&&!errconsumed?(DWORD)len(stderr_message):0;return 1;}
BOOL ReadFile(HANDLE h,void*b,DWORD n,DWORD*g,void*o){(void)o;if(h==(HANDLE)3){assert(!errconsumed&&n==len(stderr_message));cp(b,stderr_message,n);*g=n;errconsumed=1;return 1;}assert(h==(HANDLE)1&&!consumed&&n==len(response));cp(b,response,n);*g=n;consumed=1;return 1;}
BOOL WriteFile(HANDLE h,const void*p,DWORD n,DWORD*g,void*o){(void)h;(void)p;(void)n;(void)g;(void)o;assert(0);return 0;}
BOOL CloseHandle(HANDLE h){assert((uintptr_t)h<16);closed[(uintptr_t)h]++;return 1;}
DWORD WaitForSingleObject(HANDLE h,DWORD n){(void)n;assert(h==(HANDLE)6);return 0;}
BOOL GetExitCodeProcess(HANDLE h,DWORD*d){assert(h==(HANDLE)6);*d=0;return 1;}
BOOL TerminateProcess(HANDLE h,UINT n){(void)h;(void)n;assert(0);return 0;}
static void run(ProviderMode p,int absent){mode=p;missing=absent;launches=pipes=consumed=errconsumed=0;zero(closed,sizeof(closed));stopping=0;fpcomplete=fpmatched=0;artgeneration++;zero(&artrequest,sizeof(artrequest));zero(&artsettings,sizeof(artsettings));artrequest.status=1;wcopy(artrequest.file,2048,song);copy(artrequest.title,N,"Filename Title");artsettings.enabled=artsettings.artwork=1;artsettings.provider=p;wcopy(artsettings.songrec,1024,exe);assert(fploop(0)==0&&fpcomplete==artgeneration);if((p==PROVIDER_SONGREC||p==PROVIDER_BOTH)&&!absent){assert(launches==1&&fpmatched==artgeneration&&eq(fpresult.artist,"Real Artist")&&eq(fpresult.title,"Real Song")&&eq(fpcover,"https://example.com/cover.jpg"));for(int i=1;i<=7;i++)assert(closed[i]==1);}else assert(!launches&&!fpmatched&&!fpcover[0]);}
/* Retry state machine with fake queries and extract/delete callbacks. */
static int attempt,extracted,deleted,scenario;
static const wchar_t* clipname=L"C:\\Test\\wmp1234.wav";
static int fakequery(const wchar_t*file,const Settings*s,char*out,int modern){(void)s;attempt++;fptransient=fpreportedmiss=0;
 if(scenario==4){assert(weq(file,song));assert(modern==(attempt==2));if(attempt==1){copy(out,FP_CAP,"{}");return 1;}copy(out,FP_CAP,response);return 1;}
 assert(!modern);assert(weq(file,attempt==1?song:clipname));
 if(scenario==3&&attempt==1){fptransient=1;return 0;}
 if(scenario==5&&attempt==2){artgeneration++;return 0;}
 if(scenario==6&&attempt==2){fptransient=1;return 0;}
 if(scenario==9&&attempt==1){fpstderr("[INFO 2026-12-11T10:42:29.429Z] connected to audio device");assert(!fptransient);copy(out,FP_CAP,response);return 1;}
 if(scenario==10&&attempt==1){fptransient=1;copy(out,FP_CAP,response);return 0;}
 if(scenario==11&&attempt==1){fpstderr("No match for this song");return 0;}
 if((scenario==0&&attempt==1)||(scenario==1&&attempt==2)||(scenario==2&&attempt==3)||(scenario==11&&attempt==2))copy(out,FP_CAP,response);
 else copy(out,FP_CAP,"{\"matches\":[]}");return 1;
}
static int fakeextract(const Track*t,int percent,wchar_t*out){assert(t->duration>=45);assert(percent==(extracted==0?20:80));extracted++;if(scenario==7)return 0;wcopy(out,260,clipname);return 1;}
static void fakedelete(const wchar_t*p){assert(weq(p,clipname));deleted++;}
static void retrytests(void){Track t;Settings s={0};char art[1024];unsigned pos;wcopy(s.songrec,1024,exe);missing=0;unsigned char hdr[44],pcm[]={0xe8,3,0x18,0xfc,0,0x80,0xff,0x7f};
 assert(samplewindow(180,20,&pos)&&pos==27);assert(samplewindow(180,80,&pos)&&pos==135);assert(!samplewindow(44,20,&pos));assert(!samplewindow(180,50,&pos));
 wavheader(hdr,44100,352800);assert(!memcmp(hdr,"RIFF",4)&&!memcmp(hdr+8,"WAVEfmt ",8)&&get32(hdr+4)==352836&&get32(hdr+24)==44100&&get32(hdr+28)==88200&&get32(hdr+40)==352800&&hdr[22]==1&&hdr[34]==16);assert(samplemono(pcm,8,2,4)==4&&pcm[0]==0&&pcm[1]==0&&pcm[2]==0&&pcm[3]==0);
 for(scenario=0;scenario<12;scenario++){zero(&t,sizeof(t));t.duration=180;wcopy(t.file,2048,song);copy(t.title,N,"Unmatched");attempt=extracted=deleted=0;stopping=0;fpgeneration=artgeneration;fptransient=0;int matched=identifywith(&t,&s,art,fakequery,fakeextract,fakedelete);
   assert(matched==(scenario<3||scenario==4||scenario>=9));if(scenario<3){assert(attempt==scenario+1&&extracted==scenario&&deleted==scenario&&eq(t.title,"Real Song"));}else if(scenario==3||scenario==9||scenario==10){assert(attempt==1&&!extracted&&!deleted);}else if(scenario==4){assert(attempt==2&&!extracted&&!deleted&&eq(t.title,"Real Song"));}else if(scenario==11){assert(attempt==2&&extracted==1&&deleted==1);}else if(scenario==5||scenario==6){assert(attempt==2&&extracted==1&&deleted==1);}else if(scenario==7)assert(attempt==1&&extracted==2&&!deleted);else assert(attempt==3&&extracted==2&&deleted==2);
 }
 /* All three attempts miss, and short tracks don't trigger redundant retries. */
 scenario=8;attempt=extracted=deleted=0;fpgeneration=artgeneration;assert(!identifywith(&t,&s,art,fakequery,fakeextract,fakedelete)&&attempt==3&&extracted==2&&deleted==2);
 t.duration=30;attempt=extracted=deleted=0;assert(!identifywith(&t,&s,art,fakequery,fakeextract,fakedelete)&&attempt==1&&!extracted&&!deleted);
 fpstderr("HTTP 429 Too Many Requests");assert(fptransient&&!fpreportedmiss);fpstderr("[INFO 12:00:00.429] connecting to audio device");assert(!fptransient&&!fpreportedmiss);fpstderr("network error: connection refused");assert(fptransient);puts("PASS: SongRec full-file/early/late recognition, valid result despite stderr or nonzero exit, fallback on invalid JSON, explicit stderr miss, rate-limit classification without timestamp false positives, cancel, bounded retries, cleanup, WAV header and PCM downmix.");
}
int main(void){Settings s={0};wchar_t found[1024];autodetect=1;wcopy(configpath,1024,L"C:\\Users\\Test\\AppData\\Local\\WinampMusicPresence\\WinampMusicPresence.ini");wcopy(plugininipath,1024,L"C:\\Winamp\\Plugins\\WinampMusicPresence.ini");assert(songrecexe(&s,found)&&weq(found,L"C:\\Winamp\\Plugins\\SongRec\\songrec.exe"));autodetect=0;run(PROVIDER_MB,0);run(PROVIDER_SONGREC,0);run(PROVIDER_CATALOG,0);run(PROVIDER_BOTH,0);run(PROVIDER_SONGREC,1);stderr_message="[INFO 2026-12-11T09:30:25.429Z] connected to audio device";run(PROVIDER_SONGREC,0);assert(errconsumed);stderr_message="warning: connection reset after response";run(PROVIDER_SONGREC,0);assert(errconsumed);stderr_message="";retrytests();puts("PASS: production fingerprint worker and helper command/stdout parser with mocked Windows process APIs; provider routing, Unicode path quoting, cover extraction, missing executable, helper detection relative to plugin rather than AppData, stderr warnings alongside a valid stdout match, and handle cleanup.");return 0;}
