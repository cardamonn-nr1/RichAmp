/* Native Windows setup wizard. No CRT, no shell scripts, no bundled third-party executable. */
#include "winmini.h"
typedef __SIZE_TYPE__ size_t;
typedef HANDLE HKEY;
#define HKCU ((HKEY)(ULONG_PTR)0x80000001u)
#define HKLM ((HKEY)(ULONG_PTR)0x80000002u)
#define KEY_READ 0x20019u
#define FILE_NOT_FOUND 0xffffffffu
#define CAP 1024
#define BUF 262144u
#define WM_INITDIALOG 0x110
#define WM_COMMAND 0x111
#define WM_CLOSE 0x10
#define WM_APP 0x8000
#define IDBACK 100
#define IDNEXT 101
#define IDCANCEL 2
#define IDHEAD 110
#define IDBODY 111
#define IDPOLICY 112
#define IDACCEPT 113
#define IDPATH 114
#define IDBROWSE 115
#define IDSONG 116
#define IDSONGDESC 117
#define IDPROG 118
#define IDSTAGE 119
#define IDPERCENT 120
#define IDFINISH 121
#define IDSTATUS 122
IMP void WINAPI ExitProcess(UINT);
IMP LPCWSTR WINAPI GetCommandLineW(void);
IMP wchar_t** WINAPI CommandLineToArgvW(LPCWSTR,int*);
IMP HANDLE WINAPI LocalFree(HANDLE);
IMP DWORD WINAPI GetFullPathNameW(LPCWSTR,DWORD,wchar_t*,wchar_t**);
IMP BOOL WINAPI CopyFileW(LPCWSTR,LPCWSTR,BOOL);
IMP HWND WINAPI FindWindowW(LPCWSTR,LPCWSTR);
IMP BOOL WINAPI ShowWindow(HWND,int);
IMP BOOL WINAPI PostMessageW(HWND,UINT,WPARAM,LPARAM);
IMP BOOL WINAPI SetWindowTextW(HWND,LPCWSTR);
IMP BOOL WINAPI RemoveDirectoryW(LPCWSTR);
IMP DWORD WINAPI GetCurrentThreadId(void);
IMP HANDLE WINAPI GetCurrentProcess(void);
typedef struct {DWORD dwSize,cntUsage,th32ProcessID;ULONG_PTR th32DefaultHeapID;DWORD th32ModuleID,cntThreads,th32ParentProcessID;int pcPriClassBase;DWORD dwFlags;wchar_t szExeFile[260];} PROCESSENTRY32W;
IMP HANDLE WINAPI CreateToolhelp32Snapshot(DWORD,DWORD);
IMP BOOL WINAPI Process32FirstW(HANDLE,PROCESSENTRY32W*);
IMP BOOL WINAPI Process32NextW(HANDLE,PROCESSENTRY32W*);
IMP BOOL WINAPI IsWow64Process(HANDLE,BOOL*);
typedef struct {DWORD cbSize,fMask;HWND hwnd;LPCWSTR lpVerb,lpFile,lpParameters,lpDirectory;int nShow;HINSTANCE hInstApp;void *lpIDList;LPCWSTR lpClass;HKEY hkeyClass;DWORD dwHotKey;HANDLE hIcon,hProcess;} SHELLEXECUTEINFOW;
IMP BOOL WINAPI ShellExecuteExW(SHELLEXECUTEINFOW*);
IMP int WINAPI CoInitializeEx(void*,DWORD);
IMP void WINAPI CoUninitialize(void);
IMP int WINAPI RegOpenKeyExW(HKEY,LPCWSTR,DWORD,DWORD,HKEY*);
IMP int WINAPI RegQueryValueExW(HKEY,LPCWSTR,DWORD*,DWORD*,unsigned char*,DWORD*);
IMP int WINAPI RegEnumKeyExW(HKEY,DWORD,wchar_t*,DWORD*,DWORD*,wchar_t*,DWORD*,FILETIME*);
IMP int WINAPI RegCloseKey(HKEY);
IMP int WINAPI BCryptOpenAlgorithmProvider(HANDLE*,LPCWSTR,LPCWSTR,DWORD);
IMP int WINAPI BCryptGetProperty(HANDLE,LPCWSTR,unsigned char*,DWORD,DWORD*,DWORD);
IMP int WINAPI BCryptCreateHash(HANDLE,HANDLE*,unsigned char*,DWORD,unsigned char*,DWORD,DWORD);
IMP int WINAPI BCryptHashData(HANDLE,unsigned char*,DWORD,DWORD);
IMP int WINAPI BCryptFinishHash(HANDLE,unsigned char*,DWORD,DWORD);
IMP int WINAPI BCryptDestroyHash(HANDLE);
IMP int WINAPI BCryptCloseAlgorithmProvider(HANDLE,DWORD);
IMP void WINAPI InitCommonControls(void);
#include "payload.h"
#include "policy.h"
#include "versions.h"
static wchar_t root[CAP], self[CAP], song[CAP], ini[CAP], legacy[CAP], finishtext[CAP];
static HWND dlg; static int page, busy, want_song, result, need_browse, installed, optional_failed;
static unsigned char chunk[65536], iniBytes[BUF], hashObj[4096]; static wchar_t iniWide[BUF+1];
void *memset(void*p,int v,size_t n){volatile unsigned char*q=p;while(n--)*q++=(unsigned char)v;return p;}
static size_t len(LPCWSTR s){size_t n=0;while(s[n])n++;return n;}
static void zero(void *p,size_t n){unsigned char *q=p;while(n--)*q++=0;}
static int cat(wchar_t*d,size_t c,LPCWSTR s){size_t n=len(d),m=len(s);if(n+m>=c)return 0;for(size_t i=0;i<=m;i++)d[n+i]=s[i];return 1;}
static int cp(wchar_t*d,size_t c,LPCWSTR s){d[0]=0;return cat(d,c,s);}
static wchar_t low(wchar_t c){return c>=L'A'&&c<=L'Z'?c+32:c;}
static int eq(LPCWSTR a,LPCWSTR b){while(*a&&low(*a)==low(*b)){a++;b++;}return low(*a)==low(*b);}
static int contains(LPCWSTR a,LPCWSTR b){for(;*a;a++){size_t i=0;while(b[i]&&low(a[i])==low(b[i]))i++;if(!b[i])return 1;}return 0;}
static int file(LPCWSTR p){DWORD a=GetFileAttributesW(p);return a!=FILE_NOT_FOUND&&!(a&0x10);}
static int dir(LPCWSTR p){DWORD a=GetFileAttributesW(p);return a!=FILE_NOT_FOUND&&(a&0x10);}
static int join(wchar_t*out,LPCWSTR a,LPCWSTR b){return cp(out,CAP,a)&&cat(out,CAP,L"\\")&&cat(out,CAP,b);}
static int absolute(LPCWSTR p){return len(p)>3&&((low(p[0])>=L'a'&&low(p[0])<=L'z'))&&p[1]==L':'&&p[2]==L'\\'&&!contains(p,L"\"")&&GetDriveTypeW((wchar_t[]){p[0],L':',L'\\',0})==3;}
static int pe32(LPCWSTR p){HANDLE h=CreateFileW(p,GENERIC_READ,7,0,OPEN_EXISTING,0,0);DWORD n;unsigned char b[4096];int ok=0;if(h!=INVALID_HANDLE_VALUE){if(ReadFile(h,b,sizeof(b),&n,0)&&n>=64&&b[0]=='M'&&b[1]=='Z'){DWORD off=(DWORD)b[60]|((DWORD)b[61]<<8)|((DWORD)b[62]<<16)|((DWORD)b[63]<<24);if(off<=n-6&&b[off]=='P'&&b[off+1]=='E'&&!b[off+2]&&!b[off+3]&&b[off+4]==0x4c&&b[off+5]==1)ok=1;}CloseHandle(h);}return ok;}
static int validroot(LPCWSTR p){wchar_t a[CAP],b[CAP];return absolute(p)&&join(a,p,L"winamp.exe")&&file(a)&&pe32(a)&&join(b,p,L"Plugins")&&dir(b);}
static int songexe(LPCWSTR p){size_t n=len(p);return absolute(p)&&n>12&&eq(p+n-12,L"\\songrec.exe")&&file(p);}
static void dirname(wchar_t*p){size_t n=len(p);while(n&&p[n-1]!=L'\\')n--;if(n)p[n-1]=0;}
static int getenvw(LPCWSTR name,wchar_t*p){DWORD n=GetEnvironmentVariableW(name,p,CAP);return n&&n<CAP;}
static int registrystr(HKEY h,LPCWSTR name,wchar_t*out){DWORD t=0,n=CAP*2;zero(out,CAP*2);return !RegQueryValueExW(h,name,0,&t,(unsigned char*)out,&n)&&t==1&&n>=2&&n<=CAP*2&&out[CAP-1]==0&&out[0];}
static int tryroot(LPCWSTR p){if(validroot(p))return cp(root,CAP,p);return 0;}
static int trysong(LPCWSTR p){if(songexe(p))return cp(song,CAP,p);return 0;}
static int discover_registry(int s){const DWORD views[]={0x100,0x200,0};const HKEY hives[]={HKCU,HKLM};wchar_t key[CAP],display[CAP],p[CAP],q[CAP];HKEY h,k;for(int a=0;a<2;a++)for(int b=0;b<3;b++){if(RegOpenKeyExW(hives[a],L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall",0,KEY_READ|views[b],&h))continue;for(DWORD i=0;i<4096;i++){DWORD n=CAP;int rc=RegEnumKeyExW(h,i,key,&n,0,0,0,0);if(rc==259)break;if(rc)continue;if(RegOpenKeyExW(h,key,0,KEY_READ|views[b],&k))continue;int match=registrystr(k,L"DisplayName",display)&&contains(display,s?L"SongRec":L"Winamp");int ok=match&&registrystr(k,L"InstallLocation",p);if(ok){if(s)ok=join(q,p,L"songrec.exe")&&trysong(q);else ok=tryroot(p);}if(!ok&&match&&registrystr(k,L"DisplayIcon",p)){size_t n=len(p);q[0]=0;if(p[0]==L'"'){for(size_t j=1;j<n;j++)if(p[j]==L'"'){p[j]=0;cp(q,CAP,p+1);break;}}else{for(size_t j=0;j<n;j++)if(p[j]==L','){p[j]=0;break;}cp(q,CAP,p);}if(s)ok=trysong(q);else{dirname(q);ok=tryroot(q);}}RegCloseKey(k);if(ok){RegCloseKey(h);return 1;}}RegCloseKey(h);}return 0;}
static int apppath(int s){const DWORD views[]={0x100,0x200,0};const HKEY hives[]={HKCU,HKLM};HKEY h;wchar_t p[CAP];for(int i=0;i<2;i++)for(int j=0;j<3;j++){if(RegOpenKeyExW(hives[i],s?L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\songrec.exe":L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\winamp.exe",0,KEY_READ|views[j],&h))continue;int ok=registrystr(h,0,p);RegCloseKey(h);if(ok){if(s){if(trysong(p))return 1;}else{dirname(p);if(tryroot(p))return 1;}}}return 0;}
static int findwinamp(void){wchar_t p[CAP],q[CAP];const wchar_t*env[]={L"ProgramFiles(x86)",L"ProgramFiles",L"LOCALAPPDATA"};if(apppath(0)||discover_registry(0))return 1;for(int i=0;i<3;i++)if(getenvw(env[i],p)&&join(q,p,i==2?L"Programs\\Winamp":L"Winamp")&&tryroot(q))return 1;return 0;}
static int configpaths(void){wchar_t p[CAP];return getenvw(L"LOCALAPPDATA",p)&&join(ini,p,L"WinampMusicPresence\\WinampMusicPresence.ini")&&join(legacy,root,L"Plugins\\WinampMusicPresence.ini");}
static int song_uninstaller(wchar_t *exe,wchar_t *installed_exe);
static int findsong(void){wchar_t p[CAP],q[CAP];const wchar_t*env[]={L"ProgramW6432",L"ProgramFiles",L"ProgramFiles(x86)",L"LOCALAPPDATA"};if(configpaths()){GetPrivateProfileStringW(L"Presence",L"SongRecPath",L"",p,CAP,file(ini)?ini:legacy);if(trysong(p))return 1;}if(apppath(1)||discover_registry(1))return 1;{wchar_t exe[CAP],installed_exe[CAP];if(song_uninstaller(exe,installed_exe)&&trysong(installed_exe))return 1;}for(int i=0;i<4;i++)if(getenvw(env[i],p)&&join(q,p,i==3?L"Programs\\SongRec\\songrec.exe":L"SongRec\\songrec.exe")&&trysong(q))return 1;for(int i=0;i<4;i++)if(getenvw(env[i],p)&&join(q,p,i==3?L"Programs\\SongRec\\bin\\songrec.exe":L"SongRec\\bin\\songrec.exe")&&trysong(q))return 1;if(getenvw(L"LOCALAPPDATA",p)&&join(q,p,L"SongRec\\songrec.exe")&&trysong(q))return 1;if(join(q,root,L"Plugins\\SongRec\\songrec.exe")&&trysong(q))return 1;return 0;}
static int writeall(HANDLE h,const void*p,DWORD n){DWORD got;return WriteFile(h,p,n,&got,0)&&got==n;}
/* Return 0 on success; 5 on access denied; 32 if Winamp is open; 1 otherwise. */
static int running(void){if(FindWindowW(L"Winamp v1.x",0))return 1;HANDLE h=CreateToolhelp32Snapshot(2,0);if(h==INVALID_HANDLE_VALUE)return 0;PROCESSENTRY32W p;zero(&p,sizeof(p));p.dwSize=sizeof(p);int yes=0;if(Process32FirstW(h,&p)){do{if(eq(p.szExeFile,L"winamp.exe")){yes=1;break;}}while(Process32NextW(h,&p));}CloseHandle(h);return yes;}
static int installed_version(LPCWSTR r);
static int safechain(LPCWSTR path);
static int effective_version(LPCWSTR r);
static DWORD copyplugin(LPCWSTR r){wchar_t p[CAP],dest[CAP],tmp[260];DWORD err=1;HANDLE h;if(!validroot(r))return 1;if(running())return 32;int ver=installed_version(r);if(ver<0||ver>=BUNDLED_VERSION)return 1;if(!join(p,r,L"Plugins")||!safechain(p)||len(p)>247||!join(dest,p,L"gen_WinampMusicPresence.dll"))return 1;if(!GetTempFileNameW(p,L"wmp",0,tmp))return GetLastError()==5?5:1;h=CreateFileW(tmp,GENERIC_WRITE,0,0,2,0,0);if(h!=INVALID_HANDLE_VALUE){int ok=writeall(h,plugin_payload,(DWORD)sizeof(plugin_payload))&&FlushFileBuffers(h);CloseHandle(h);if(ok){if(MoveFileExW(tmp,dest,9))return 0;err=GetLastError();}}else err=GetLastError();DeleteFileW(tmp);return err==5?5:err==32?32:1;}
static int launch(LPCWSTR verb,LPCWSTR exe,LPCWSTR args,DWORD*exitcode){SHELLEXECUTEINFOW si;zero(&si,sizeof(si));si.cbSize=sizeof(si);si.fMask=0x140; /* NOCLOSEPROCESS | NOASYNC */ si.hwnd=dlg;si.lpVerb=verb;si.lpFile=exe;si.lpParameters=args;si.nShow=1;int co=CoInitializeEx(0,6);int ok=0;if(ShellExecuteExW(&si)&&si.hProcess){DWORD wait=WaitForSingleObject(si.hProcess,0xffffffffu);ok=wait==0&&GetExitCodeProcess(si.hProcess,exitcode);CloseHandle(si.hProcess);}if(co>=0)CoUninitialize();return ok;}
static DWORD installplugin(void){DWORD e=copyplugin(root);if(e==5){wchar_t args[CAP+32];cp(args,CAP+32,L"--copy \"");cat(args,CAP+32,root);cat(args,CAP+32,L"\"");if(!launch(L"runas",self,args,&e))return 5;}return e;}
#include "maintenance.h"
/* Use the official pinned release, verify SHA-256 before launching. */
static const unsigned char expected[32]={0x3c,0x5a,0xe9,0xd7,0x44,0xf3,0x19,0x60,0x47,0x4a,0x36,0x86,0x2b,0x07,0x5f,0x57,0x79,0xac,0x5b,0xc7,0x54,0xb5,0x51,0x05,0xd9,0x16,0xa7,0x1e,0x38,0x44,0x8f,0x39};
static void stage(int s){PostMessageW(dlg,WM_APP+1,s,0);}
static int get_songrec(void){wchar_t td[260],tmp[260];HANDLE f=INVALID_HANDLE_VALUE,alg=0,hash=0;HINTERNET session=0,conn=0,req=0;unsigned char gotHash[32];DWORD got,n,obj=0,status=0,total=0,ec=1;int ok=0;DWORD z=GetTempPathW(260,td);if(!z||z>247||!GetTempFileNameW(td,L"wmp",0,tmp))return 0;if(!DeleteFileW(tmp)||!CreateDirectoryW(tmp,0))return 0;wchar_t exe[CAP]={0};if(!join(exe,tmp,L"SongRec-0.8.4-installer.exe"))goto done;f=CreateFileW(exe,GENERIC_WRITE,0,0,1,0,0);if(f==INVALID_HANDLE_VALUE)goto done;stage(2);
    if(BCryptOpenAlgorithmProvider(&alg,L"SHA256",0,0)<0||BCryptGetProperty(alg,L"ObjectLength",(unsigned char*)&obj,4,&n,0)<0||!obj||obj>sizeof(hashObj)||BCryptCreateHash(alg,&hash,hashObj,obj,0,0,0)<0)goto done;
    session=WinHttpOpen(L"Winamp Music Presence Setup/1.0",0,0,0,0);if(!session)goto done;WinHttpSetTimeouts(session,15000,20000,20000,30000);conn=WinHttpConnect(session,L"github.com",443,0);if(!conn)goto done;req=WinHttpOpenRequest(conn,L"GET",L"/marin-m/SongRec/releases/download/0.8.4/SongRec-0.8.4-installer.exe",0,0,0,WINHTTP_FLAG_SECURE);if(!req)goto done;DWORD redirect=1; /* WINHTTP_OPTION_REDIRECT_POLICY_NEVER_DOWNGRADE */ if(!WinHttpSetOption(req,88,&redirect,4)||!WinHttpSendRequest(req,0,0,0,0,0,0)||!WinHttpReceiveResponse(req,0))goto done;n=4;if(!WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&status,&n,0)||status!=200)goto done;
    for(;;){if(!WinHttpReadData(req,chunk,sizeof(chunk),&got))goto done;if(!got)break;if(got>256u*1024u*1024u-total||!writeall(f,chunk,got)||BCryptHashData(hash,chunk,got,0)<0)goto done;total+=got;PostMessageW(dlg,WM_APP+2,total,0);}
    if(!total||BCryptFinishHash(hash,gotHash,32,0)<0||!FlushFileBuffers(f))goto done;for(int i=0;i<32;i++)if(gotHash[i]!=expected[i])goto done;CloseHandle(f);f=CreateFileW(exe,GENERIC_READ,1,0,OPEN_EXISTING,0,0);if(f==INVALID_HANDLE_VALUE)goto done;
    BCryptDestroyHash(hash);hash=0;if(BCryptCreateHash(alg,&hash,hashObj,obj,0,0,0)<0)goto done;DWORD reread=0;for(;;){if(!ReadFile(f,chunk,sizeof(chunk),&got,0))goto done;if(!got)break;if(got>total-reread||BCryptHashData(hash,chunk,got,0)<0)goto done;reread+=got;}if(reread!=total||BCryptFinishHash(hash,gotHash,32,0)<0)goto done;for(int i=0;i<32;i++)if(gotHash[i]!=expected[i])goto done;stage(3);if(!launch(0,exe,0,&ec)||ec!=0)goto done;ok=1;
done:if(req)WinHttpCloseHandle(req);if(conn)WinHttpCloseHandle(conn);if(session)WinHttpCloseHandle(session);if(hash)BCryptDestroyHash(hash);if(alg)BCryptCloseAlgorithmProvider(alg,0);if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);DeleteFileW(exe);RemoveDirectoryW(tmp);return ok;}
/* Edit a temporary Unicode INI, then atomically replace; preserve every unrelated key. */
static int save_song(void){wchar_t p[CAP],tmp[260];DWORD n=0;HANDLE h;int ok=0;if(!configpaths()||!songexe(song)||!cp(p,CAP,ini))return 0;dirname(p);if(!dir(p)&&!CreateDirectoryW(p,0))return 0;if(len(p)>247||!GetTempFileNameW(p,L"wmp",0,tmp))return 0;LPCWSTR source=file(ini)?ini:legacy;h=CreateFileW(source,GENERIC_READ,7,0,OPEN_EXISTING,0,0);if(h!=INVALID_HANDLE_VALUE){ok=ReadFile(h,iniBytes,BUF,&n,0)&&n<BUF;CloseHandle(h);if(!ok)goto end;}else if(GetLastError()!=2&&GetLastError()!=3)goto end;
    const void*bytes=iniWide;DWORD size=2;iniWide[0]=0xfeff;if(n>=2&&iniBytes[0]==0xff&&iniBytes[1]==0xfe){if(n&1)goto end;bytes=iniBytes;size=n;}else{DWORD off=0,code=0;if(n>=2&&iniBytes[0]==0xfe&&iniBytes[1]==0xff)goto end;if(n>=3&&iniBytes[0]==0xef&&iniBytes[1]==0xbb&&iniBytes[2]==0xbf){off=3;code=CP_UTF8;}if(n>off){int c=MultiByteToWideChar(code,0,(const char*)iniBytes+off,(int)(n-off),iniWide+1,BUF);if(!c)goto end;size=(DWORD)(c+1)*2;}}
    h=CreateFileW(tmp,GENERIC_WRITE,0,0,2,0,0);if(h==INVALID_HANDLE_VALUE)goto end;ok=writeall(h,bytes,size)&&FlushFileBuffers(h);CloseHandle(h);if(!ok)goto end;ok=WritePrivateProfileStringW(L"Presence",L"SongRecPath",song,tmp)!=0;if(ok){wchar_t provider[64];GetPrivateProfileStringW(L"Presence",L"RecognitionProvider",L"",provider,64,tmp);if(!eq(provider,L"songrec")&&!eq(provider,L"combined"))ok=WritePrivateProfileStringW(L"Presence",L"RecognitionProvider",L"combined",tmp)!=0;}
    if(ok)ok=WritePrivateProfileStringW(L"Presence",L"AudioFingerprinting",L"1",tmp)!=0;WritePrivateProfileStringW(0,0,0,tmp);if(ok)ok=MoveFileExW(tmp,ini,9)!=0;if(ok){WritePrivateProfileStringW(0,0,0,ini);return 1;}
end:DeleteFileW(tmp);return 0;}
static DWORD WINAPI work(void*unused){(void)unused;stage(1);int v=effective_version(root);if(v!=shownversion||mode_for(v)!=mode){result=4;PostMessageW(dlg,WM_APP+3,0,0);return 0;}if(mode==MODE_REMOVE){/* Resolve optional SongRec before deleting its configured path. */if(want_song){song[0]=0;findsong();}DWORD e=remove_selected();if(e){result=e==32?2:e==5?3:1;}else{removed=1;if(want_song){stage(5);optional_failed=remove_song()==0;}}PostMessageW(dlg,WM_APP+3,0,0);return 0;}DWORD e=installplugin();if(e){result=e==32?2:e==5?3:1;PostMessageW(dlg,WM_APP+3,0,0);return 0;}installed=1;/* A previous virtualized plug-in could shadow a real update. */{wchar_t vp[CAP],dll[CAP];if(virtualroot(root,vp)&&join(dll,vp,L"Plugins\\gen_WinampMusicPresence.dll")&&pluginversion(dll)>0&&removefile(dll))cleanup_failed=1;}if(want_song){if(!findsong()){BOOL x64=0;if(!IsWow64Process(GetCurrentProcess(),&x64)||!x64||!get_songrec())optional_failed=1;else if(!findsong())need_browse=1;}if(!optional_failed&&!need_browse){stage(4);if(!save_song())optional_failed=2;}}PostMessageW(dlg,WM_APP+3,0,0);return 0;}
/* Standard Win32 dialog template. All text is native, no custom artwork. */
typedef struct{WORD w[4096];size_t n;int count,bad;} Template;
static void tw(Template*t,WORD v){if(t->n>=4096){t->bad=1;return;}t->w[t->n++]=v;}
static void td(Template*t,DWORD v){tw(t,(WORD)v);tw(t,(WORD)(v>>16));}
static void ts(Template*t,LPCWSTR s){while(*s)tw(t,*s++);tw(t,0);}
static void item(Template*t,WORD id,WORD cls,LPCWSTR classstr,DWORD style,WORD x,WORD y,WORD w,WORD h,LPCWSTR text){if(t->n&1)tw(t,0);td(t,0x50000000u|style);td(t,0);tw(t,x);tw(t,y);tw(t,w);tw(t,h);tw(t,id);if(classstr)ts(t,classstr);else{tw(t,0xffff);tw(t,cls);}ts(t,text);tw(t,0);t->count++;}
#define TAB 0x10000u
#define ST 0x82
#define BT 0x80
#define ED 0x81
/* A read-only multiline EDIT wraps only when horizontal scrolling is absent. */
#define POLICY_EDIT_STYLE (TAB | 0x00800000u /* WS_BORDER */ | 0x00200000u /* WS_VSCROLL */ | 0x0004u /* ES_MULTILINE */ | 0x0040u /* ES_AUTOVSCROLL */ | 0x0800u /* ES_READONLY */)
static void template(Template*t){zero(t,sizeof(*t));td(t,0x90c808c0);td(t,0);tw(t,0);tw(t,0);tw(t,0);tw(t,326);tw(t,226);tw(t,0);tw(t,0);ts(t,L"Winamp Music Presence Setup");tw(t,9);ts(t,L"Segoe UI");
    item(t,IDHEAD,ST,0,0,12,10,302,18,L"");
    item(t,IDBODY,ST,0,0,12,34,302,32,L"");
    item(t,IDPOLICY,ED,0,POLICY_EDIT_STYLE,12,32,302,142,policy_text);
    item(t,IDACCEPT,BT,0,TAB|3,12,179,302,12,L"I have read and accept the privacy notice and disclaimer.");
    item(t,IDPATH,ED,0,TAB|0x00800080,12,77,247,15,L"");
    item(t,IDBROWSE,BT,0,TAB,265,77,49,15,L"Browse...");
    item(t,IDSONG,BT,0,TAB|3,12,68,302,12,L"Install SongRec (optional)");
    item(t,IDSONGDESC,ST,0,0,24,85,290,38,L"Identifies songs using audio fingerprinting. Downloads approximately 124 MB if not already installed.");
    item(t,IDSTAGE,ST,0,0,12,62,302,22,L"");
    item(t,IDPROG,0,L"msctls_progress32",0,12,90,302,13,L"");
    item(t,IDPERCENT,ST,0,0,12,110,302,15,L"");
    item(t,IDFINISH,ST,0,0,12,34,302,130,L"");
    item(t,IDSTATUS,ST,0,0,12,193,110,14,L"Version 2.12");
    item(t,IDBACK,BT,0,TAB,148,204,50,15,L"< Back");
    item(t,IDNEXT,BT,0,TAB|1,204,204,50,15,L"Next >");
    item(t,IDCANCEL,BT,0,TAB,260,204,54,15,L"Cancel");t->w[4]=(WORD)t->count;}
static void show(int id,int yes){ShowWindow(GetDlgItem(dlg,id),yes?5:0);}
static void enable(int id,int yes){EnableWindow(GetDlgItem(dlg,id),yes);}
static void text(int id,LPCWSTR s){SetDlgItemTextW(dlg,id,s);}
static void detect_mode(void){shownversion=validroot(root)?effective_version(root):0;mode=mode_for(shownversion);}
static void versiontext(wchar_t *b,int v){b[0]=(wchar_t)(L'0'+v/100);b[1]=L'.';int n=2;if(v%100>=10)b[n++]=(wchar_t)(L'0'+v%100/10);b[n++]=(wchar_t)(L'0'+v%10);b[n]=0;}
static void render(void){const int ids[]={IDBODY,IDPOLICY,IDACCEPT,IDPATH,IDBROWSE,IDSONG,IDSONGDESC,IDPROG,IDSTAGE,IDPERCENT,IDFINISH};for(size_t i=0;i<sizeof(ids)/sizeof(ids[0]);i++)show(ids[i],0);enable(IDBACK,page>0&&page<4);enable(IDCANCEL,page<4);enable(IDNEXT,page!=4);text(IDNEXT,page==3?(mode==MODE_REMOVE?L"Uninstall":mode==MODE_UPDATE?L"Update":L"Install"):page==5?L"Finish":L"Next >");SetWindowTextW(dlg,mode==MODE_REMOVE?L"Winamp Music Presence Uninstall":mode==MODE_UPDATE?L"Winamp Music Presence Update":L"Winamp Music Presence Setup");
    switch(page){case 0:text(IDHEAD,mode==MODE_REMOVE?L"Welcome to Winamp Music Presence Uninstall":mode==MODE_UPDATE?L"Welcome to Winamp Music Presence Update":L"Welcome to Winamp Music Presence Setup");text(IDBODY,mode==MODE_REMOVE?L"Version 2.12 is already installed. This removes ONLY the plug-in and its settings. Winamp stays installed. Close Winamp before continuing.":mode==MODE_UPDATE?L"An older version is installed. This wizard will update it to 2.12 and keep your settings. Close Winamp before continuing.":L"Installs Winamp Music Presence 2.12, an unofficial Discord music status plug-in.\r\nClose Winamp before continuing.");show(IDBODY,1);break;
    case 1:text(IDHEAD,L"Privacy and disclaimer");show(IDPOLICY,1);show(IDACCEPT,1);enable(IDNEXT,IsDlgButtonChecked(dlg,IDACCEPT)==1);break;
    case 2:text(IDHEAD,L"Select Winamp location");text(IDBODY,L"Choose the folder containing winamp.exe (32-bit).\r\n\r\n");show(IDBODY,1);show(IDPATH,1);show(IDBROWSE,1);text(IDPATH,root);break;
    case 3:{wchar_t b[CAP],v[8];versiontext(v,shownversion>0?shownversion:0);text(IDHEAD,mode==MODE_REMOVE?L"Select components to uninstall":mode==MODE_UPDATE?L"Ready to update":L"Select components");if(mode==MODE_REMOVE)text(IDBODY,L"Remove the Winamp Music Presence plug-in and its data. Winamp itself will NOT be uninstalled.");else if(mode==MODE_UPDATE){cp(b,CAP,L"Installed version: ");cat(b,CAP,v);cat(b,CAP,L"\r\nNew version: 2.12 (settings will be kept)");text(IDBODY,b);}else text(IDBODY,L"Winamp Music Presence (required)");text(IDSONG,mode==MODE_REMOVE?L"Also uninstall SongRec (optional)":L"Install SongRec (optional)");text(IDSONGDESC,mode==MODE_REMOVE?L"Removes SongRec separately, if its installation can be safely verified.":L"Identifies songs using audio fingerprinting. Downloads approximately 124 MB if not already installed.");show(IDBODY,1);show(IDSONG,1);show(IDSONGDESC,1);break;}
    case 4:text(IDHEAD,mode==MODE_REMOVE?L"Uninstalling Winamp Music Presence":mode==MODE_UPDATE?L"Updating Winamp Music Presence":L"Installing Winamp Music Presence");show(IDSTAGE,1);show(IDPROG,1);show(IDPERCENT,1);text(IDSTAGE,L"Preparing installation...");text(IDPERCENT,L"");SendDlgItemMessageW(dlg,IDPROG,0x406,0,100);SendDlgItemMessageW(dlg,IDPROG,0x402,0,0);break;
    case 5:text(IDHEAD,mode==MODE_REMOVE?(result||optional_failed?L"Uninstall incomplete":L"Uninstall complete"):(result||cleanup_failed?L"Installation incomplete":L"Installation complete"));text(IDFINISH,finishtext);show(IDFINISH,1);break;}}
static int browse(int s){wchar_t p[CAP];OPENFILENAMEW of;zero(&of,sizeof(of));p[0]=0;of.lStructSize=sizeof(of);of.hwndOwner=dlg;of.lpstrFilter=s?L"SongRec executable\0songrec.exe\0\0":L"Winamp executable\0winamp.exe\0\0";of.lpstrFile=p;of.nMaxFile=CAP;of.lpstrTitle=s?L"Locate installed songrec.exe":L"Locate winamp.exe";of.Flags=0x1000|0x800|0x8|0x80000;if(!GetOpenFileNameW(&of))return 0;if(s){if(!trysong(p)){MessageBoxW(dlg,L"Select the installed songrec.exe, not its setup or standalone launcher.",L"Setup",0x30);return 0;}}else{dirname(p);if(!tryroot(p)){MessageBoxW(dlg,L"Select a valid 32-bit Winamp installation.",L"Setup",0x30);return 0;}text(IDPATH,root);}return 1;}
static void finish(void){busy=0;if(mode==MODE_REMOVE){if(result==2)cp(finishtext,CAP,L"Close Winamp and run Setup again.");else if(result==4)cp(finishtext,CAP,L"The installed version changed. No uninstall was started. Run Setup again.");else if(result)cp(finishtext,CAP,L"Uninstall could not finish. Some settings may already have been removed. Close Winamp, check permissions and run Setup again. Unexpected AppData files are not deleted automatically.");else{cp(finishtext,CAP,L"Winamp Music Presence and its known settings, caches and logs have been removed. Winamp itself has not been removed.");if(want_song)cat(finishtext,CAP,optional_failed?L"\r\n\r\nSongRec removal was cancelled or could not be verified. Use Windows Installed apps to remove it.":L"\r\n\r\nSongRec is no longer detected.");}page=5;render();return;}if(!result&&need_browse){if(MessageBoxW(dlg,L"SongRec Setup finished, but its executable could not be located automatically. Locate songrec.exe now?",L"Setup",0x24)==6&&browse(1)){if(!save_song())optional_failed=2;}else optional_failed=1;}
    if(result==2)cp(finishtext,CAP,L"Winamp is still running. Close it and run Setup again. Your existing plug-in was not replaced.");else if(result==3)cp(finishtext,CAP,L"Setup could not write to the Plugins folder. Permission was denied or the administrator prompt was cancelled. Your existing plug-in was not replaced.");else if(result==4)cp(finishtext,CAP,L"The installed version changed. No installation was started. Run Setup again.");else if(result)cp(finishtext,CAP,L"Setup could not install the plug-in. Check the Winamp location and folder permissions.");else{cp(finishtext,CAP,L"Winamp Music Presence has been installed.\r\n\r\nOpen Winamp and Discord to get started.");if(want_song){if(optional_failed==2)cat(finishtext,CAP,L"\r\n\r\nSongRec was found, but its path could not be saved. Set it in the plug-in preferences.");else if(optional_failed)cat(finishtext,CAP,L"\r\n\r\nSongRec was not configured (download, installation or detection failed). You can install or select it later in the plug-in preferences.");else cat(finishtext,CAP,L"\r\n\r\nSongRec is ready and its path has been saved.");}}if(cleanup_failed)cat(finishtext,CAP,L"\r\n\r\nAn older virtualized DLL could not be removed. Check your VirtualStore folder before starting Winamp.");page=5;render();}
static INT_PTR CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){(void)lp;if(msg==WM_INITDIALOG){dlg=h;/* EM_SETMARGINS: set both side margins, in pixels. */
    SendDlgItemMessageW(h,IDPOLICY,0x00d3,3,(LPARAM)(8u|(8u<<16)));findwinamp();detect_mode();render();return 1;}if(msg==WM_CLOSE){if(!busy)EndDialog(h,(installed||removed)&&!result&&!(mode==MODE_REMOVE&&optional_failed)&&!cleanup_failed?1:0);return 1;}if(msg==WM_APP+1){const wchar_t*t=wp==5?L"Waiting for SongRec Uninstall...":wp==1?(mode==MODE_REMOVE?L"Removing Music Presence plug-in and its data...":L"Installing Winamp plug-in..."):wp==2?L"Downloading SongRec...":wp==3?L"Waiting for SongRec Setup to finish...":L"Saving SongRec settings...";text(IDSTAGE,t);if(wp!=2){SendDlgItemMessageW(h,IDPROG,0x402,wp==1?10:wp==3?90:98,0);text(IDPERCENT,L"");}return 1;}if(msg==WM_APP+2){DWORD mb=(DWORD)wp/(1024*1024);wchar_t b[32];int n=0;DWORD x=mb;do{b[n++]=L'0'+x%10;x/=10;}while(x);for(int i=0;i<n/2;i++){wchar_t c=b[i];b[i]=b[n-1-i];b[n-1-i]=c;}b[n]=0;cat(b,32,L" MB downloaded");text(IDPERCENT,b);SendDlgItemMessageW(h,IDPROG,0x402,mb>=124?88:10+mb*78/124,0);return 1;}if(msg==WM_APP+3){finish();return 1;}
    if(msg!=WM_COMMAND)return 0;int id=(int)(wp&0xffff);if(id==IDCANCEL){if(!busy)EndDialog(h,(installed||removed)&&!result&&!(mode==MODE_REMOVE&&optional_failed)&&!cleanup_failed?1:0);return 1;}if(busy)return 1;if(id==IDACCEPT){enable(IDNEXT,IsDlgButtonChecked(h,IDACCEPT)==1);return 1;}if(id==IDBROWSE&&page==2){browse(0);return 1;}if(id==IDBACK&&page>0&&page<4){if(page==2){GetDlgItemTextW(h,IDPATH,root,CAP);detect_mode();}if(page==3&&mode==MODE_REMOVE){page=2;}else if(page==2&&mode==MODE_REMOVE){page=0;}else page--;render();return 1;}if(id!=IDNEXT&&id!=1)return 0;if(page==5){EndDialog(h,(installed||removed)&&!result&&!(mode==MODE_REMOVE&&optional_failed)&&!cleanup_failed?1:0);return 1;}if(page==1&&IsDlgButtonChecked(h,IDACCEPT)!=1)return 1;if(page==2){wchar_t p[CAP];GetDlgItemTextW(h,IDPATH,p,CAP);DWORD n=absolute(p)?GetFullPathNameW(p,CAP,root,0):0;if(!n||n>=CAP){MessageBoxW(h,L"Invalid folder.",L"Setup",0x30);return 1;}while(n>3&&root[n-1]==L'\\')root[--n]=0;if(!validroot(root)){MessageBoxW(h,L"Select a folder containing a 32-bit winamp.exe and its Plugins folder.",L"Setup",0x30);return 1;}detect_mode();if(mode==MODE_BLOCK){MessageBoxW(h,L"An unknown or newer plug-in is installed. Setup will not overwrite or remove it. Use the matching or newer Setup.",L"Setup",0x30);return 1;}if(mode!=MODE_REMOVE&&IsDlgButtonChecked(h,IDACCEPT)!=1){page=1;render();return 1;}SendDlgItemMessageW(h,IDSONG,0xf1,0,0);}
    if(page==0&&mode==MODE_REMOVE){page=2;render();return 1;}if(page==3){if(running()){MessageBoxW(h,L"Close Winamp before continuing.",L"Setup",0x30);return 1;}want_song=IsDlgButtonChecked(h,IDSONG)==1;if(mode==MODE_REMOVE&&MessageBoxW(h,want_song?L"Remove only the plug-in, its local data, and SongRec? Winamp will remain installed.":L"Remove only the plug-in and its local data? Winamp will remain installed.",L"Confirm uninstall",0x124)!=6)return 1;page=4;busy=1;render();HANDLE t=CreateThread(0,262144,work,0,0,0);if(!t){result=1;finish();}else CloseHandle(t);return 1;}page++;render();return 1;}
IMP HINSTANCE WINAPI GetModuleHandleW(LPCWSTR);
#ifndef SETUP_TEST
_Static_assert(sizeof(void*)==4,"x86 only");
_Static_assert(sizeof(SHELLEXECUTEINFOW)==60,"shell ABI");
_Static_assert(sizeof(PROCESSENTRY32W)==556,"process ABI");
_Static_assert(sizeof(OPENFILENAMEW)==88,"dialog ABI");
#endif
static Template ui;
/* NSIS bridge: version codes are actual DLL hashes, not INI values. */
static int parseversion(LPCWSTR a){int v=0;if(len(a)!=3)return -1;for(int i=0;i<3;i++){if(a[i]<L'0'||a[i]>L'9')return -1;v=v*10+a[i]-L'0';}return v;}
static int maintenance_root(LPCWSTR p){wchar_t q[CAP];return validroot(p)&&safechain(p)&&join(q,p,L"Plugins")&&safechain(q);}
static int registration_safe(void){wchar_t a[CAP],d[CAP],p[CAP];if(!getenvw(L"LOCALAPPDATA",a)||!join(d,a,L"WinampMusicPresenceSetup")||!join(p,d,L"Uninstall.exe")||!safechain(d)||!safechain(p))return 0;DWORD x=GetFileAttributesW(d),y=GetFileAttributesW(p);return (x==FILE_NOT_FOUND||(x&0x10))&&(y==FILE_NOT_FOUND||ordinary(y));}
static int nsis_operation(LPCWSTR target,int version,int optional,int uninstall){if(!maintenance_root(target)||!cp(root,CAP,target))return 1;shownversion=version;mode=mode_for(version);if(mode==MODE_BLOCK||(uninstall!=(mode==MODE_REMOVE))||effective_version(root)!=version)return 4;want_song=optional;work(0);if(result)return result;if(cleanup_failed)return 22;if(optional_failed)return 20;if(need_browse)return 21;return 0;}
void mainCRTStartup(void){int argc=0;wchar_t **argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(argc>=2&&eq(argv[1],L"--reg-safe")){ExitProcess(registration_safe()?0:1);}if(argc==3&&eq(argv[1],L"--probe")){int v=maintenance_root(argv[2])?effective_version(argv[2]):-2;ExitProcess(v==-2?254:v<0?255:v);}if(argc==4&&eq(argv[1],L"--song-path")){ExitProcess(maintenance_root(argv[2])&&cp(root,CAP,argv[2])&&trysong(argv[3])&&save_song()?0:1);}if(argc==5&&(eq(argv[1],L"--install")||eq(argv[1],L"--uninstall"))){DWORD n=GetModuleFileNameW(0,self,CAP);int v=parseversion(argv[3]);if(!n||n>=CAP||v<0||(!eq(argv[4],L"0")&&!eq(argv[4],L"1")))ExitProcess(1);ExitProcess(nsis_operation(argv[2],v,eq(argv[4],L"1"),eq(argv[1],L"--uninstall")));}if(argc==3&&eq(argv[1],L"--copy")){DWORD e=copyplugin(argv[2]);LocalFree(argv);ExitProcess(e);}if(argc==4&&eq(argv[1],L"--remove")){int v=0,ok=len(argv[3])==3;for(int i=0;ok&&i<3;i++){wchar_t c=argv[3][i];if(c<L'0'||c>L'9')ok=0;else v=v*10+c-L'0';}DWORD e=ok?remove_physical(argv[2],v):1;LocalFree(argv);ExitProcess(e);}if(argv)LocalFree(argv);ExitProcess(1);}
