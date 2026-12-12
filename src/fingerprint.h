/* Optional SongRec CLI recognition. No API credentials, no raw audio uploads by this plugin. */
#define FP_CAP 1048576
static unsigned fpgeneration;
static int fptransient, fpreportedmiss;
/* stderr may contain INFO timestamps, filenames and harmless warnings. Only
   recognizable error phrases affect retry policy; never veto a valid match. */
static void fpstderr(const char*err){
    fptransient=fpreportedmiss=0;
    if(find(err,"rate-limit")||find(err,"rate limited")||find(err,"rate limit exceeded")||find(err,"Too Many Requests")||find(err,"too many requests")||find(err,"HTTP 429")||find(err,"429 Too Many")||find(err,"status code: 429")||find(err,"status code 429")){fptransient=1;diag("Fingerprint: provider rate limited");}
    else if(find(err,"No match for this song")||find(err,"no match for this song")||find(err,"No match found")||find(err,"no match found")){fpreportedmiss=1;diag("Fingerprint: provider returned no match");}
    else if(find(err,"Network error")||find(err,"network error")||find(err,"Connection refused")||find(err,"connection refused")||find(err,"connection reset")||find(err,"connection timed out")||find(err,"failed to connect")||find(err,"error sending request")||find(err,"dns error")){fptransient=1;diag("Fingerprint: network error reported by SongRec");}
    else if(find(err,"unrecognized subcommand")||find(err,"unexpected argument"))diag("Fingerprint: unsupported CLI command");
    else if(*err)diag("Fingerprint: SongRec wrote stderr (contents withheld for privacy)");
}
static int fpcancelled(void){return done()||__atomic_load_n(&artgeneration,__ATOMIC_ACQUIRE)!=fpgeneration;}
static int fpwait(DWORD start,DWORD ms){while((DWORD)(GetTickCount()-start)<ms){if(fpcancelled())return 0;Sleep(50);}return !fpcancelled();}
static void fpdiagnum(const char*label,DWORD value){char b[160];Json j={b,sizeof(b),0,0};b[0]=0;raw(&j,label);num(&j,value);diag(b);}
static int shazammatch(const char*json,Track*t,char*art){const char*p=skipws(starts(json,"\xef\xbb\xbf")?json+3:json),*e,*m,*r,*re,*images;char a[N],title[N],clean[N],url[1024];art[0]=0;if(*p!='{')return 0;e=objectend(p);if(e==p||e[-1]!='}'||*skipws(e))return 0;m=field(p,e,"matches");if(!m||*m!='['||*skipws(m+1)!='{')return 0;r=field(p,e,"track");if(!r||*r!='{')return 0;re=objectend(r);if(!getstring(field(r,re,"title"),title,N)||!getstring(field(r,re,"subtitle"),a,N))return 0;cleantext(clean,N,title);copy(title,N,clean);cleantext(clean,N,a);copy(a,N,clean);if(!title[0]||!a[0])return 0;copy(t->title,N,title);copy(t->artist,N,a);t->album[0]=t->albumartist[0]=t->mbid[0]=t->arturl[0]=0;images=field(r,re,"images");if(images&&*images=='{'){const char*ie=objectend(images);if((getstring(field(images,ie,"coverart"),url,sizeof(url))&&starts(url,"https://"))||(getstring(field(images,ie,"coverarthq"),url,sizeof(url))&&starts(url,"https://")))copy(art,1024,url);}return 1;}
static void wappend(wchar_t*d,size_t cap,const wchar_t*s){size_t n=0;while(n<cap&&d[n])n++;if(n<cap)wcopy(d+n,cap-n,s);}
/* Only ordinary local drive files; no URL, network drive, device path or shell. */
static int localfilepath(const wchar_t*p){wchar_t root[4];const wchar_t*q;DWORD attr;if(!p[0]||p[1]!=L':'||p[2]!=L'\\')return 0;if(!((p[0]>=L'A'&&p[0]<=L'Z')||(p[0]>=L'a'&&p[0]<=L'z')))return 0;for(q=p+3;*q;q++)if(*q==L'"'||*q==L':'||*q<32)return 0;if(q==p+3||q[-1]==L'\\')return 0;root[0]=p[0];root[1]=L':';root[2]=L'\\';root[3]=0;{UINT d=GetDriveTypeW(root);if(d!=2&&d!=3&&d!=5)return 0;}attr=GetFileAttributesW(p);return attr!=0xffffffffu&&!(attr&(0x10|0x400));}
static int songrecexe(const Settings*s,wchar_t*exe){size_t n=0;DWORD k;const wchar_t*envs[]={L"ProgramW6432",L"ProgramFiles",L"LOCALAPPDATA",0};int i;if(s->songrec[0]){wcopy(exe,1024,s->songrec);return localfilepath(exe);}wcopy(exe,1024,plugininipath);while(exe[n])n++;while(n&&exe[n-1]!=L'\\')n--;if(n&&n+20<1024){exe[n]=0;wappend(exe,1024,L"SongRec\\songrec.exe");if(localfilepath(exe))return 1;}for(i=0;envs[i];i++){k=GetEnvironmentVariableW(envs[i],exe,1024);if(!k||k>=980)continue;wappend(exe,1024,i==2?L"\\Programs\\SongRec\\songrec.exe":L"\\SongRec\\songrec.exe");if(localfilepath(exe))return 1;}return 0;}
static int runsongrec(const wchar_t*file,const Settings*s,char*out,int modern){static wchar_t exe[1024],cmd[4200],dir[1024];static union {void*align;unsigned char bytes[1024];} attrs;STARTUPINFOEXW si;PROCESS_INFORMATION pi;SECURITY_ATTRIBUTES sa;HANDLE rd=0,wr=0,erd=0,ewr=0,nul=INVALID_HANDLE_VALUE,handles[3];static char err[8192],discard[1024];size_t en=0;size_t sz=0,n=0;DWORD start,avail,got,exitcode=1;int initialized=0,launched=0,ok=0;out[0]=0;fptransient=fpreportedmiss=0;if(!localfilepath(file)){diag("Fingerprint: not a supported local path");return 0;}if(!songrecexe(s,exe)){diag("Fingerprint: installed songrec.exe not found; check SongRecPath");return 0;}wcopy(dir,1024,exe);n=0;while(dir[n])n++;while(n&&dir[n-1]!=L'\\')n--;dir[n]=0;wcopy(cmd,4200,L"\"");wappend(cmd,4200,exe);wappend(cmd,4200,modern?L"\" recognize --json \"":L"\" audio-file-to-recognized-song \"");wappend(cmd,4200,file);wappend(cmd,4200,L"\"");zero(&si,sizeof(si));zero(&pi,sizeof(pi));sa.nLength=sizeof(sa);sa.lpSecurityDescriptor=0;sa.bInheritHandle=1;if(!CreatePipe(&rd,&wr,&sa,0)||!SetHandleInformation(rd,1,0)||!CreatePipe(&erd,&ewr,&sa,0)||!SetHandleInformation(erd,1,0)){fpdiagnum("Fingerprint: pipe setup error ",GetLastError());goto end;}nul=CreateFileW(L"NUL",GENERIC_READ|GENERIC_WRITE,3,&sa,OPEN_EXISTING,0,0);if(nul==INVALID_HANDLE_VALUE)goto end;InitializeProcThreadAttributeList(0,1,0,&sz);if(!sz||sz>sizeof(attrs.bytes)||!InitializeProcThreadAttributeList((void*)attrs.bytes,1,0,&sz))goto end;initialized=1;handles[0]=wr;handles[1]=nul;handles[2]=ewr;if(!UpdateProcThreadAttribute((void*)attrs.bytes,0,0x20002,handles,sizeof(handles),0,0))goto end;si.StartupInfo.cb=sizeof(si);si.StartupInfo.dwFlags=0x100;si.StartupInfo.hStdInput=nul;si.StartupInfo.hStdError=ewr;si.StartupInfo.hStdOutput=wr;
#ifdef MINI_WIN32
si.lpAttributeList=(void*)attrs.bytes;
#else
si.lpAttributeList=(LPPROC_THREAD_ATTRIBUTE_LIST)attrs.bytes;
#endif
if(!CreateProcessW(exe,cmd,0,0,1,0x08080000,0,dir,&si.StartupInfo,&pi)){fpdiagnum("Fingerprint: CreateProcess error ",GetLastError());goto end;}launched=1;diag(modern?"Fingerprint: started recognize --json":"Fingerprint: started legacy command");CloseHandle(wr);wr=0;CloseHandle(ewr);ewr=0;CloseHandle(pi.hThread);n=0;start=GetTickCount();while(!fpcancelled()&&(DWORD)(GetTickCount()-start)<30000){DWORD ea=0,eg=0;if(PeekNamedPipe(erd,0,0,0,&ea,0)&&ea){DWORD room=(DWORD)(sizeof(err)-1-en);DWORD take=ea<1024?ea:1024;if(room){if(take>room)take=room;if(ReadFile(erd,err+en,take,&eg,0))en+=eg;}else ReadFile(erd,discard,take,&eg,0);}avail=0;if(!PeekNamedPipe(rd,0,0,0,&avail,0)){if(GetLastError()==109&&WaitForSingleObject(pi.hProcess,1000)==0&&GetExitCodeProcess(pi.hProcess,&exitcode)&&exitcode==0)ok=1;break;}if(avail){if(avail>=FP_CAP-n||!ReadFile(rd,out+n,avail,&got,0)||!got)break;n+=got;continue;}if(WaitForSingleObject(pi.hProcess,50)==0){/* Check remaining bytes after exit. */if(PeekNamedPipe(rd,0,0,0,&avail,0)&&avail)continue;if(GetExitCodeProcess(pi.hProcess,&exitcode)&&exitcode==0)ok=1;break;}}/* Collect remaining stderr after child exit without logging its contents. */
{DWORD ea=0,eg=0;while(en+1<sizeof(err)&&PeekNamedPipe(erd,0,0,0,&ea,0)&&ea){DWORD room=(DWORD)(sizeof(err)-1-en);if(ea>room)ea=room;if(!ReadFile(erd,err+en,ea,&eg,0)||!eg)break;en+=eg;}err[en]=0;}
fpstderr(err);
out[n]=0;fpdiagnum("Fingerprint: stdout bytes ",(DWORD)n);fpdiagnum("Fingerprint: exit code ",exitcode);end:if(launched){if(WaitForSingleObject(pi.hProcess,0)!=0){TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,1000);}CloseHandle(pi.hProcess);}if(initialized)DeleteProcThreadAttributeList((void*)attrs.bytes);if(rd)CloseHandle(rd);if(wr)CloseHandle(wr);if(erd)CloseHandle(erd);if(ewr)CloseHandle(ewr);if(nul!=INVALID_HANDLE_VALUE)CloseHandle(nul);if(!ok)diag(fpcancelled()?"Fingerprint: cancelled due to track change":"Fingerprint: SongRec failed or timed out");return ok&&!fpcancelled();}

#include "audio_sample.h"
/* Prefer the legacy CLI (raw recognition JSON). Try the newer CLI only when
   the legacy call fails, not for an ordinary no-match. All calls are spaced. */
static DWORD fplast;static int fpstarted;
static int fpquery(const wchar_t*file,const Settings*s,char*out,int modern){
    out[0]=0;fptransient=fpreportedmiss=0;
    if(fpstarted&&!fpwait(fplast,10000))return 0;if(fpcancelled())return 0;
    fplast=GetTickCount();fpstarted=1;return runsongrec(file,s,out,modern);
}
static int fpnomatch(const char*json){const char*p=skipws(starts(json,"\xef\xbb\xbf")?json+3:json),*e,*m;if(*p!='{')return 0;e=objectend(p);if(e==p||e[-1]!='}'||*skipws(e))return 0;m=field(p,e,"matches");return m&&*m=='['&&*skipws(m+1)==']';}
typedef int (*FpQuery)(const wchar_t*,const Settings*,char*,int);
typedef int (*FpSample)(const Track*,int,wchar_t*);
typedef void (*FpDelete)(const wchar_t*);
/* A valid complete response is authoritative even when stderr contains a
   warning or the subprocess reports an error on exit. Never use stale output
   from a cancelled request. An explicit no-match is distinct from bad JSON,
   CLI incompatibility and transport failure. */
static int fpresponse(const char*out,Track*t,char*art,int ok){
    if(fpcancelled())return -1;
    if(shazammatch(out,t,art))return 1;
    if(fptransient)return -1;
    if((ok&&fpnomatch(out))||fpreportedmiss)return 0;
    return -2;
}
static int identifywith(Track*t,const Settings*s,char*art,FpQuery query,FpSample extract,FpDelete remove){
    static char output[FP_CAP];wchar_t clip[260];int modern=0,ok,state;art[0]=0;output[0]=0;fptransient=fpreportedmiss=0;
    ok=query(t->file,s,output,0);state=fpresponse(output,t,art,ok);
    if(state==1)goto matched;
    if(state==-1)return 0;
    if(state==-2){
        if(!songrecexe(s,(wchar_t[1024]){0}))return 0;
        diag("Fingerprint: trying alternate CLI");modern=1;output[0]=0;fptransient=fpreportedmiss=0;
        ok=query(t->file,s,output,modern);state=fpresponse(output,t,art,ok);
        if(state==1)goto matched;
        if(state!=0){diag("Fingerprint: no usable recognition response");return 0;}
    }
    /* Clip retries are strictly secondary to full-file recognition. Do not
       decode a clip while waiting for the global request interval; a new
       track can cancel the wait without spending time in the decoder. */
    for(int percent=20;percent<=80;percent+=60){
        unsigned start;if(fpcancelled()||!samplewindow(t->duration,percent,&start))break;
        if(query==fpquery&&fpstarted&&!fpwait(fplast,10000))break;
        if(fpcancelled())break;
        clip[0]=0;if(!extract(t,percent,clip)){diag("Fingerprint: local sample unavailable");continue;}
        if(fpcancelled()){remove(clip);break;}
        diag(percent==20?"Fingerprint: retrying early section":"Fingerprint: retrying late section");output[0]=0;fptransient=fpreportedmiss=0;
        ok=query(clip,s,output,modern);remove(clip);state=fpresponse(output,t,art,ok);
        if(state==1)goto matched;
        if(state!=0)break;
    }
    diag("Fingerprint: SongRec no match");return 0;
matched:diag(art[0]?"Fingerprint: SongRec matched with cover":"Fingerprint: SongRec matched without cover");return 1;
}
static void removesample(const wchar_t*p){
#ifndef HOST_TEST
    if(!DeleteFileW(p))diag("Fingerprint: temporary sample cleanup failed");
#else
    (void)p;
#endif
}
static int identifyaudio(Track*t,const Settings*s,char*art){art[0]=0;if(!localfilepath(t->file)){diag("Fingerprint: unsupported or missing local audio path");return 0;}return identifywith(t,s,art,fpquery,localsample,removesample);}

/* Optional bounded per-user cache. Key uses local path hashes and file size/mtime;
   no file paths, fingerprints or credentials are written. 128 slots, 30-day expiry. */
typedef struct {DWORD a,b,sizehi,sizelo,timehi,timelo;} FileIdentity;
typedef struct {DWORD magic;FileIdentity id;uint64_t saved;char artist[N],title[N],url[1024];} SavedRecognition;
static int sameidentity(const FileIdentity*a,const FileIdentity*b){return a->a==b->a&&a->b==b->b&&a->sizehi==b->sizehi&&a->sizelo==b->sizelo&&a->timehi==b->timehi&&a->timelo==b->timelo;}
static int fileidentity(const wchar_t*file,FileIdentity*id){WIN32_FILE_ATTRIBUTE_DATA d;const wchar_t*p=file;uint32_t a=2166136261u,b=0x9e3779b9u;if(!localfilepath(file)||!GetFileAttributesExW(file,0,&d))return 0;while(*p){a=(a^(unsigned)*p)*16777619u;b=(b^(unsigned)*p++)*2246822519u+(b>>13);}id->a=a;id->b=b;id->sizehi=d.nFileSizeHigh;id->sizelo=d.nFileSizeLow;id->timehi=d.ftLastWriteTime.dwHighDateTime;id->timelo=d.ftLastWriteTime.dwLowDateTime;return 1;}
static int cachepath(const FileIdentity*id,wchar_t*path,ProviderMode mode){DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,1024);unsigned i,slot=id->a%128;wchar_t tail[]=L"\\00.bin";if(!n||n>=980)return 0;wappend(path,1024,L"\\WinampMusicPresence");CreateDirectoryW(path,0);for(i=0;i<2;i++){tail[2-i]=L"0123456789abcdef"[slot&15];slot>>=4;}if(mode==PROVIDER_SONGREC)wappend(path,1024,L"\\sr");else if(mode==PROVIDER_BOTH)wappend(path,1024,L"\\both");else {wappend(path,1024,tail);return 1;}wappend(path,1024,tail+1);return 1;}
static int validrecord(const SavedRecognition*r,const FileIdentity*id,uint64_t now){return (r->magic==0x34504d57u||r->magic==0x35504d57u)&&sameidentity(&r->id,id)&&r->saved<=now&&now-r->saved<2592000000ULL&&!r->artist[N-1]&&!r->title[N-1]&&!r->url[1023]&&r->artist[0]&&r->title[0]&&(!r->url[0]||starts(r->url,"https://"));}
/* Old Combined records may contain catalog art. Keep the same bounded files,
   but only accept records written with the new SongRec-first policy. */
static DWORD recordmagic(ProviderMode mode){return mode==PROVIDER_BOTH?0x35504d57u:0x34504d57u;}
static int validrecordmode(const SavedRecognition*r,const FileIdentity*id,uint64_t now,ProviderMode mode){return r->magic==recordmagic(mode)&&validrecord(r,id,now);}
static int diskget(const FileIdentity*id,Track*t,char*art,ProviderMode mode){wchar_t path[1024];SavedRecognition r;DWORD got;HANDLE f;int ok;if(!cachepath(id,path,mode))return 0;f=CreateFileW(path,GENERIC_READ,1,0,OPEN_EXISTING,0,0);if(f==INVALID_HANDLE_VALUE)return 0;ok=ReadFile(f,&r,sizeof(r),&got,0)&&got==sizeof(r)&&validrecordmode(&r,id,unixms(),mode);CloseHandle(f);if(!ok)return 0;copy(t->artist,N,r.artist);copy(t->title,N,r.title);t->album[0]=t->albumartist[0]=t->mbid[0]=t->arturl[0]=0;copy(art,1024,r.url);return 1;}
static void diskput(const FileIdentity*id,const Track*t,const char*art,unsigned generation,ProviderMode mode){wchar_t path[1024];SavedRecognition r;FileIdentity actual;DWORD got;HANDLE f;if(done()||__atomic_load_n(&artgeneration,__ATOMIC_ACQUIRE)!=generation||!fileidentity(t->file,&actual)||!sameidentity(id,&actual)||!cachepath(id,path,mode))return;zero(&r,sizeof(r));r.magic=recordmagic(mode);r.id=*id;r.saved=unixms();copy(r.artist,N,t->artist);copy(r.title,N,t->title);if(starts(art,"https://"))copy(r.url,1024,art);f=CreateFileW(path,GENERIC_WRITE,0,0,2,0,0);if(f==INVALID_HANDLE_VALUE)return;WriteFile(f,&r,sizeof(r),&got,0);CloseHandle(f);}
