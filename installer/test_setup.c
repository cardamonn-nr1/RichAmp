/* Exercise production installer logic with simulated Windows services.
   These are not live Windows, network or third-party installer tests. */
#define SETUP_TEST 1
#include "setup.c"
extern int puts(const char*);
extern void exit(int);
#define CHECK(x) do{if(!(x)){puts("FAIL: " #x);exit(1);}}while(0)
static int deny,open_winamp,pe64,movefail,has_song,has_ini,bad_hash,http_error,read_error,launch_fail,profile_fail,provider_songrec,no_detect,child_exit,download_calls,launches,moves,profiles,payload_writes,delete_calls,write_ini,read_count,hash_count,reg_calls;
static DWORD last_error;
static wchar_t control_text[128][CAP], window_caption[CAP];static int control_check[128], control_enabled[128], confirm_answer, threads_started;
static int mock_version, virtual_version, active_version, version_offset, version_hash, lock_delete, has_cache, has_legacy, has_log, has_virtual_ini, has_appdir, song_registered, song_uninstall_calls, song_cancel, reg_cleanup, cleaned_cache, cleaned_ini, cleaned_log, cleaned_legacy, cleaned_virtual, cleaned_dll, reparse_appdir, has_temp, has_sample, has_download_temp, temp_enum, temp_kind, cleaned_temp, cleaned_download, reg_leftover;
static wchar_t saved_path[CAP],saved_provider[64],moved_to[CAP];
static unsigned char ini_copy[256];static DWORD ini_size;
static const wchar_t* root_value=L"C:\\Program Files (x86)\\Winamp";
static const wchar_t* song_value=L"C:\\Program Files\\SongRec\\songrec.exe";
static LPCWSTR registered_dir, alias_dir, alias_long, extra_winamp;
static int strict_removal;
#define H(n) ((HANDLE)(ULONG_PTR)(n))
static int nested_winamp,tree_link;
static void reset(void){nested_winamp=tree_link=0;strict_removal=0;registered_dir=L"C:\\Program Files\\SongRec";alias_dir=alias_long=extra_winamp=0;deny=open_winamp=pe64=movefail=has_song=has_ini=bad_hash=http_error=read_error=launch_fail=profile_fail=provider_songrec=no_detect=child_exit=download_calls=launches=moves=profiles=payload_writes=delete_calls=write_ini=read_count=hash_count=reg_calls=0;mock_version=virtual_version=active_version=version_offset=version_hash=lock_delete=has_cache=has_legacy=has_log=has_virtual_ini=has_appdir=song_registered=song_uninstall_calls=song_cancel=reg_cleanup=cleaned_cache=cleaned_ini=cleaned_log=cleaned_legacy=cleaned_virtual=cleaned_dll=reparse_appdir=has_temp=has_sample=has_download_temp=temp_enum=temp_kind=cleaned_temp=cleaned_download=reg_leftover=0;mode=MODE_INSTALL;shownversion=removed=cleanup_failed=0;page=busy=0;confirm_answer=6;threads_started=0;zero(control_text,sizeof(control_text));zero(control_check,sizeof(control_check));zero(control_enabled,sizeof(control_enabled));window_caption[0]=0;last_error=2;saved_path[0]=saved_provider[0]=moved_to[0]=0;ini_size=0;result=want_song=need_browse=installed=optional_failed=0;cp(root,CAP,root_value);cp(song,CAP,song_value);cp(self,CAP,L"C:\\Downloads\\WinampMusicPresence-Setup.exe");}
DWORD GetDriveTypeW_unused;
UINT WINAPI GetDriveTypeW(LPCWSTR p){return p[0]==L'C'?3:4;}
DWORD WINAPI GetFileAttributesW(LPCWSTR p){last_error=2;
 if(eq(p,L"C:\\Temp"))return 0x10;
 if(contains(p,L"SongRec-0.8.4-installer.exe"))return has_download_temp?0:FILE_NOT_FOUND;
 if(contains(p,L"wmp1234.tmp"))return has_temp?0:FILE_NOT_FOUND;
 if(contains(p,L"wmpabcd.wav"))return has_sample?0:FILE_NOT_FOUND;
 if(contains(p,L"wmpabcd.tmp"))return has_download_temp?0x10:FILE_NOT_FOUND;
 if(contains(p,L"gen_WinampMusicPresence.dll"))return (contains(p,L"VirtualStore")?virtual_version:mock_version)?0:FILE_NOT_FOUND;
 if(contains(p,L"\\winamp.exe")){wchar_t w[CAP];join(w,root_value,L"winamp.exe");return eq(p,w)||(extra_winamp&&eq(p,extra_winamp))?0:FILE_NOT_FOUND;}
 if(contains(p,L"\\songrec.exe")){wchar_t w[CAP];join(w,registered_dir,L"songrec.exe");return has_song&&(eq(p,song_value)||eq(p,w))?0:FILE_NOT_FOUND;}
 if(contains(p,L"\\Uninstall.exe"))return has_song&&song_registered?0:FILE_NOT_FOUND;
 if(contains(p,L"WinampMusicPresence.ini"))return (contains(p,L"VirtualStore")?has_virtual_ini:contains(p,L"AppData")?has_ini:has_legacy)?0:FILE_NOT_FOUND;
 if(contains(p,L"WinampMusicPresence.log"))return has_log?0:FILE_NOT_FOUND;
 if(contains(p,L".bin"))return has_cache&&contains(p,L"both00.bin")?0:FILE_NOT_FOUND;
 if(contains(p,L"AppData\\Local\\WinampMusicPresence"))return reparse_appdir?0x410:has_appdir||has_ini||has_cache?0x10:FILE_NOT_FOUND;
 if(contains(p,L"Plugins"))return 0x10;
 return FILE_NOT_FOUND;}
DWORD WINAPI GetLastError(void){return last_error;}
HANDLE WINAPI CreateFileW(LPCWSTR p,DWORD access,DWORD share,void*sa,DWORD disposition,DWORD flags,HANDLE templatefile){(void)share;(void)sa;(void)disposition;(void)flags;(void)templatefile;if(contains(p,L"gen_WinampMusicPresence.dll")){active_version=contains(p,L"VirtualStore")?virtual_version:mock_version;version_offset=0;version_hash=1;return H(18);}if(contains(p,L"\\winamp.exe"))return H(1);if(contains(p,L"SongRec-0.8.4-installer.exe")){read_count=0;return access==GENERIC_READ?H(3):H(2);}if(contains(p,L"WinampMusicPresence.ini")){if(has_ini&&contains(p,L"AppData"))return H(4);last_error=2;return INVALID_HANDLE_VALUE;}if(contains(p,L"AppData"))return H(5);return H(6);}
BOOL WINAPI ReadFile(HANDLE h,void *b,DWORD n,DWORD *got,void*unused){(void)unused;(void)n;unsigned char *p=b;if(h==H(18)){DWORD size=0;for(size_t i=0;i<sizeof(releases)/sizeof(releases[0]);i++)if(releases[i].version==active_version)size=releases[i].size;if(!size)size=100;if((DWORD)version_offset>=size){*got=0;return 1;}DWORD count=size-version_offset;if(count>n)count=n;zero(b,count);version_offset+=count;*got=count;return 1;}if(h==H(1)){zero(p,80);p[0]='M';p[1]='Z';p[60]=64;p[64]='P';p[65]='E';p[68]=pe64?0x64:0x4c;p[69]=pe64?0x86:1;*got=80;return 1;}if(h==H(3)){if(read_count++==0){p[0]='M';p[1]='Z';*got=2;}else *got=0;return 1;}if(h==H(4)){const wchar_t existing[]=L"\xfeff[Presence]\r\nEnabled=0\r\nUnknownKey=hello\r\n";for(size_t i=0;i<sizeof(existing);i++)p[i]=((const unsigned char*)existing)[i];*got=sizeof(existing)-2;return 1;}return 0;}
BOOL WINAPI WriteFile(HANDLE h,const void*b,DWORD n,DWORD*got,void*unused){(void)unused;*got=n;if(h==H(6)){CHECK(n==sizeof(plugin_payload));CHECK(((const unsigned char*)b)[0]=='M');payload_writes++;}if(h==H(5)){CHECK(n<=sizeof(ini_copy));for(DWORD i=0;i<n;i++)ini_copy[i]=((const unsigned char*)b)[i];ini_size=n;write_ini++;}return 1;}
BOOL WINAPI CloseHandle(HANDLE h){(void)h;return 1;}BOOL WINAPI FlushFileBuffers(HANDLE h){(void)h;return 1;}
BOOL WINAPI MoveFileExW(LPCWSTR a,LPCWSTR b,DWORD flags){(void)a;CHECK(flags==9);moves++;cp(moved_to,CAP,b);if(movefail){last_error=5;return 0;}return 1;}
BOOL WINAPI DeleteFileW(LPCWSTR p){if(strict_removal){wchar_t w[CAP],v[CAP],t[CAP];int ok=0;const wchar_t *names[]={L"gen_WinampMusicPresence.dll",L"WinampMusicPresence.ini"};for(int i=0;i<2;i++){join(w,root_value,L"Plugins");join(t,w,names[i]);if(eq(p,t))ok=1;virtualroot(root_value,v);join(w,v,L"Plugins");join(t,w,names[i]);if(eq(p,t))ok=1;}if(eq(p,L"C:\\Users\\Test\\AppData\\Local\\WinampMusicPresence\\WinampMusicPresence.ini")||eq(p,L"C:\\Users\\Test\\AppData\\Local\\WinampMusicPresence\\both00.bin")||eq(p,L"C:\\Temp\\WinampMusicPresence.log")||eq(p,L"C:\\Users\\Test\\AppData\\Local\\WinampMusicPresence\\wmp1234.tmp")||eq(p,L"C:\\Users\\Test\\AppData\\Local\\WinampMusicPresence\\wmpabcd.wav")||eq(p,L"C:\\Temp\\wmpabcd.tmp\\SongRec-0.8.4-installer.exe"))ok=1;CHECK(ok);}delete_calls++;if(contains(p,L"wmpabcd.wav")){has_sample=0;cleaned_temp++;}if(contains(p,L"wmp1234.tmp")){has_temp=0;cleaned_temp++;}if(contains(p,L"SongRec-0.8.4-installer.exe")&&has_download_temp){has_download_temp=0;cleaned_download++;}if(lock_delete&&contains(p,L"gen_WinampMusicPresence.dll")){last_error=5;return 0;}if(contains(p,L"gen_WinampMusicPresence.dll")){if(contains(p,L"VirtualStore")){virtual_version=0;cleaned_virtual++;}else{mock_version=0;cleaned_dll++;}}else if(contains(p,L"WinampMusicPresence.ini")){if(contains(p,L"VirtualStore")){has_virtual_ini=0;cleaned_virtual++;}else if(contains(p,L"AppData")){has_ini=0;cleaned_ini++;}else{has_legacy=0;cleaned_legacy++;}}else if(contains(p,L"both00.bin")){has_cache=0;cleaned_cache++;}else if(contains(p,L"WinampMusicPresence.log")){has_log=0;cleaned_log++;}return 1;}BOOL WINAPI CreateDirectoryW(LPCWSTR p,void*a){(void)p;(void)a;return 1;}BOOL WINAPI RemoveDirectoryW(LPCWSTR p){if(strict_removal)CHECK(eq(p,L"C:\\Users\\Test\\AppData\\Local\\WinampMusicPresence")||eq(p,L"C:\\Temp\\wmpabcd.tmp"));if(contains(p,L"WinampMusicPresence"))has_appdir=0;return 1;}
UINT WINAPI GetTempFileNameW(LPCWSTR d,LPCWSTR p,UINT u,wchar_t*out){(void)p;(void)u;if(deny&&contains(d,L"Plugins")){last_error=5;return 0;}cp(out,260,d);cat(out,260,L"\\wmp.tmp");return 1;}
DWORD WINAPI GetTempPathW(DWORD n,wchar_t*out){cp(out,n,L"C:\\Temp");return 7;}
HWND WINAPI FindWindowW(LPCWSTR a,LPCWSTR b){(void)a;(void)b;return open_winamp?H(8):0;}
HANDLE WINAPI CreateToolhelp32Snapshot(DWORD a,DWORD b){(void)a;(void)b;return H(9);}BOOL WINAPI Process32FirstW(HANDLE h,PROCESSENTRY32W*p){(void)h;(void)p;return 0;}BOOL WINAPI Process32NextW(HANDLE h,PROCESSENTRY32W*p){(void)h;(void)p;return 0;}
DWORD WINAPI GetEnvironmentVariableW(LPCWSTR name,wchar_t*out,DWORD n){LPCWSTR v=eq(name,L"LOCALAPPDATA")?L"C:\\Users\\Test\\AppData\\Local":eq(name,L"SystemDrive")?L"C:":eq(name,L"ProgramW6432")?L"C:\\Program Files":eq(name,L"ProgramFiles")?L"C:\\Program Files (x86)":L"";cp(out,n,v);return (DWORD)len(v);}
int WINAPI RegOpenKeyExW(HKEY h,LPCWSTR p,DWORD a,DWORD b,HKEY*out){(void)h;(void)p;(void)a;(void)b;(void)out;reg_calls++;if(reg_leftover&&eq(p,L"Software\\SongRec")){*out=H(21);return 0;}if(song_registered&&has_song&&contains(p,L"Uninstall\\SongRec")){*out=H(19);return 0;}return 2;}int WINAPI RegQueryValueExW(HKEY h,LPCWSTR p,DWORD*a,DWORD*b,unsigned char*c,DWORD*d){(void)h;(void)p;(void)a;(void)b;(void)c;(void)d;if(h==H(21)&&!p){LPCWSTR v=L"C:\\Program Files\\SongRec";*b=1;cp((wchar_t*)c,*d/2,v);*d=(DWORD)(len(v)+1)*2;return 0;}if(h==H(19)){wchar_t un[CAP];join(un,registered_dir,L"Uninstall.exe");LPCWSTR v=eq(p,L"DisplayName")?L"SongRec (uninstall)":eq(p,L"UninstallString")?un:L"";if(!v[0])return 2;*b=1;DWORD n=(DWORD)((len(v)+1)*2);if(*d<n)return 1;cp((wchar_t*)c,*d/2,v);*d=n;return 0;}return 2;}int WINAPI RegCloseKey(HKEY h){(void)h;return 0;}int WINAPI RegEnumKeyExW(HKEY h,DWORD i,wchar_t*k,DWORD*n,DWORD*a,wchar_t*b,DWORD*c,FILETIME*d){(void)h;(void)i;(void)k;(void)n;(void)a;(void)b;(void)c;(void)d;return 259;}
DWORD WINAPI GetPrivateProfileStringW(LPCWSTR sec,LPCWSTR key,LPCWSTR def,wchar_t*out,DWORD n,LPCWSTR filep){(void)sec;(void)filep;if(eq(key,L"RecognitionProvider")&&provider_songrec)cp(out,n,L"songrec");else cp(out,n,def);return (DWORD)len(out);}
BOOL WINAPI WritePrivateProfileStringW(LPCWSTR sec,LPCWSTR key,LPCWSTR value,LPCWSTR path){(void)sec;CHECK(contains(path,L"AppData"));if(!key)return 1;profiles++;if(profile_fail)return 0;if(eq(key,L"SongRecPath"))cp(saved_path,CAP,value);else if(eq(key,L"RecognitionProvider"))cp(saved_provider,64,value);else CHECK(eq(key,L"AudioFingerprinting"));return 1;}
int WINAPI MultiByteToWideChar(UINT cpno,DWORD f,const char*s,int n,wchar_t*d,int cap){(void)cpno;(void)f;CHECK(n<=cap);for(int i=0;i<n;i++)d[i]=(unsigned char)s[i];return n;}
BOOL WINAPI PostMessageW(HWND h,UINT a,WPARAM b,LPARAM c){(void)h;(void)a;(void)b;(void)c;return 1;}
BOOL WINAPI IsWow64Process(HANDLE h,BOOL*b){(void)h;*b=1;return 1;}HANDLE WINAPI GetCurrentProcess(void){return H(10);}
int WINAPI CoInitializeEx(void*p,DWORD x){(void)p;CHECK(x==6);return 0;}void WINAPI CoUninitialize(void){}
BOOL WINAPI ShellExecuteExW(SHELLEXECUTEINFOW*si){CHECK(si->fMask==0x140);launches++;if(launch_fail)return 0;if(si->lpVerb&&eq(si->lpVerb,L"runas")){CHECK(contains(si->lpParameters,L"--copy")||contains(si->lpParameters,L"--remove"));if(contains(si->lpParameters,L"--remove")){mock_version=0;cleaned_dll++;}si->hProcess=H(11);}else if(contains(si->lpFile,L"Uninstall.exe")){CHECK(eq(si->lpFile,L"C:\\Program Files\\SongRec\\Uninstall.exe"));song_uninstall_calls++;si->hProcess=H(20);if(!song_cancel)has_song=0;}else{CHECK(contains(si->lpFile,L"SongRec-0.8.4-installer.exe"));si->hProcess=H(12);if(!no_detect&&!child_exit)has_song=1;}return 1;}
DWORD WINAPI WaitForSingleObject(HANDLE h,DWORD t){(void)h;(void)t;return 0;}BOOL WINAPI GetExitCodeProcess(HANDLE h,DWORD*p){*p=h==H(12)?(DWORD)child_exit:h==H(20)?(DWORD)song_cancel:0;return 1;}
HINTERNET WINAPI WinHttpOpen(LPCWSTR a,DWORD b,LPCWSTR c,LPCWSTR d,DWORD e){(void)a;(void)b;(void)c;(void)d;(void)e;download_calls++;read_count=0;return H(13);}BOOL WINAPI WinHttpSetTimeouts(HINTERNET h,int a,int b,int c,int d){(void)h;(void)a;(void)b;(void)c;(void)d;return 1;}HINTERNET WINAPI WinHttpConnect(HINTERNET h,LPCWSTR host,WORD p,DWORD a){(void)h;(void)a;CHECK(eq(host,L"github.com")&&p==443);return H(14);}HINTERNET WINAPI WinHttpOpenRequest(HINTERNET h,LPCWSTR verb,LPCWSTR path,LPCWSTR a,LPCWSTR b,LPCWSTR*c,DWORD flags){(void)h;(void)a;(void)b;(void)c;CHECK(eq(verb,L"GET")&&contains(path,L"0.8.4-installer.exe")&&(flags&WINHTTP_FLAG_SECURE));return H(15);}BOOL WINAPI WinHttpSetOption(HINTERNET h,DWORD o,void*p,DWORD n){(void)h;CHECK(o==88&&n==4&&*(DWORD*)p==1);return 1;}BOOL WINAPI WinHttpSendRequest(HINTERNET h,LPCWSTR a,DWORD b,void*c,DWORD d,DWORD e,ULONG_PTR f){(void)h;(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return 1;}BOOL WINAPI WinHttpReceiveResponse(HINTERNET h,void*p){(void)h;(void)p;return 1;}BOOL WINAPI WinHttpQueryHeaders(HINTERNET h,DWORD a,LPCWSTR b,void*p,DWORD*n,DWORD*i){(void)h;(void)a;(void)b;(void)n;(void)i;*(DWORD*)p=http_error?404:200;return 1;}BOOL WINAPI WinHttpReadData(HINTERNET h,void*p,DWORD n,DWORD*got){(void)h;(void)n;if(read_error)return 0;if(read_count++==0){((unsigned char*)p)[0]='M';((unsigned char*)p)[1]='Z';*got=2;}else *got=0;return 1;}BOOL WINAPI WinHttpCloseHandle(HINTERNET h){(void)h;return 1;}
int WINAPI BCryptOpenAlgorithmProvider(HANDLE*h,LPCWSTR a,LPCWSTR b,DWORD c){(void)b;(void)c;CHECK(eq(a,L"SHA256"));*h=H(16);return 0;}int WINAPI BCryptGetProperty(HANDLE h,LPCWSTR n,unsigned char*p,DWORD a,DWORD*b,DWORD c){(void)h;(void)n;(void)a;(void)c;*(DWORD*)p=64;*b=4;return 0;}int WINAPI BCryptCreateHash(HANDLE h,HANDLE*out,unsigned char*p,DWORD n,unsigned char*q,DWORD z,DWORD f){(void)h;(void)p;(void)n;(void)q;(void)z;(void)f;*out=H(17);return 0;}int WINAPI BCryptHashData(HANDLE h,unsigned char*p,DWORD n,DWORD f){(void)h;(void)f;if(!version_hash)CHECK(n==2&&p[0]=='M'&&p[1]=='Z');return 0;}int WINAPI BCryptFinishHash(HANDLE h,unsigned char*p,DWORD n,DWORD f){(void)h;(void)f;CHECK(n==32);if(version_hash){version_hash=0;zero(p,32);for(size_t j=0;j<sizeof(releases)/sizeof(releases[0]);j++)if(releases[j].version==active_version)for(int i=0;i<32;i++)p[i]=releases[j].sha[i];return 0;}hash_count++;for(int i=0;i<32;i++)p[i]=expected[i];if(bad_hash==hash_count)p[0]^=1;return 0;}int WINAPI BCryptDestroyHash(HANDLE h){(void)h;return 0;}int WINAPI BCryptCloseAlgorithmProvider(HANDLE h,DWORD n){(void)h;(void)n;return 0;}
/* Walk the serialized dialog template, rather than testing only a style constant. */
static void test_policy_template(const Template *t){
 size_t i=13; /* standard dialog header plus empty menu and class */
 while(t->w[i])i++;i++;i++; /* caption and point size */
 while(t->w[i])i++;i++; /* font */
 int found=0,desc=0;
 for(int j=0;j<t->count;j++){
  if(i&1)i++;
  CHECK(i+9<t->n);
  DWORD style=(DWORD)t->w[i]|((DWORD)t->w[i+1]<<16);
  WORD x=t->w[i+4],y=t->w[i+5],w=t->w[i+6],h=t->w[i+7],id=t->w[i+8];
  i+=9;WORD cls=0;
  if(t->w[i]==0xffff){cls=t->w[i+1];i+=2;}else{while(t->w[i])i++;i++;}
  LPCWSTR content=t->w+i;
  while(i<t->n&&t->w[i])i++;CHECK(i+1<t->n);i++;CHECK(t->w[i]==0);i++;
  if(id==IDPOLICY){
   found++;CHECK(cls==ED);
   CHECK((style&0x00200844u)==0x00200844u); /* vertical scrollbar, readonly, multiline, auto vertical scrolling */
   CHECK(!(style&0x00100080u)); /* no horizontal scrollbar or auto horizontal scrolling */
   CHECK(style&0x00800000u); /* visible border */
   CHECK(x>=12&&x+w<=314&&y+h<179);
   CHECK(eq(content,policy_text)&&contains(content,L"UNOFFICIAL")&&contains(content,L"stored locally."));
  }
  if(id==IDSONGDESC){desc++;CHECK(contains(content,L"audio fingerprinting")&&!contains(content,L"Shazam"));}
 }
 CHECK(found==1&&desc==1&&i==t->n);
}
void WINAPI Sleep(DWORD n){(void)n;}
BOOL WINAPI SetWindowTextW(HWND h,LPCWSTR t){(void)h;return cp(window_caption,CAP,t);}
BOOL WINAPI SetDlgItemTextW(HWND h,int id,LPCWSTR t){(void)h;CHECK(id>=0&&id<128);return cp(control_text[id],CAP,t);}
UINT WINAPI GetDlgItemTextW(HWND h,int id,wchar_t *t,int n){(void)h;cp(t,n,control_text[id]);return (UINT)len(t);}
HWND WINAPI GetDlgItem(HWND h,int id){(void)h;return H(id);}
BOOL WINAPI ShowWindow(HWND h,int c){(void)h;(void)c;return 1;}
BOOL WINAPI EnableWindow(HWND h,BOOL e){int id=(int)(ULONG_PTR)h;CHECK(id>=0&&id<128);control_enabled[id]=e;return 1;}
UINT WINAPI IsDlgButtonChecked(HWND h,int id){(void)h;return control_check[id];}
LRESULT WINAPI SendDlgItemMessageW(HWND h,int id,UINT msg,WPARAM wp,LPARAM lp){(void)h;(void)lp;if(msg==0xf1)control_check[id]=(int)wp;return 0;}
BOOL WINAPI EndDialog(HWND h,INT_PTR r){(void)h;(void)r;return 1;}
int WINAPI MessageBoxW(HWND h,LPCWSTR text,LPCWSTR title,UINT flags){(void)h;(void)text;(void)title;return (flags&0xf)==4?confirm_answer:1;}
DWORD WINAPI GetLongPathNameW(LPCWSTR p,wchar_t*out,DWORD n){return cp(out,n,alias_dir&&eq(p,alias_dir)?alias_long:p)?(DWORD)len(out):0;}
DWORD WINAPI GetFullPathNameW(LPCWSTR p,DWORD n,wchar_t*out,wchar_t**part){(void)part;return cp(out,n,p)?(DWORD)len(out):0;}
BOOL WINAPI GetOpenFileNameW(OPENFILENAMEW*p){(void)p;return 0;}
HANDLE WINAPI CreateThread(void*a,DWORD n,DWORD(WINAPI *fn)(void*),void*p,DWORD f,DWORD*t){(void)a;(void)n;(void)f;(void)t;threads_started++;fn(p);return H(23);}

HANDLE WINAPI FindFirstFileW(LPCWSTR path,WMP_FIND_DATA *fd){if(contains(path,L"SongRec\\*")){if(nested_winamp||tree_link){zero(fd,sizeof(*fd));fd->dwFileAttributes=tree_link?0x410:0;cp(fd->cFileName,260,nested_winamp?L"winamp.exe":L"linked");return H(23);}last_error=2;return INVALID_HANDLE_VALUE;}temp_enum=0;temp_kind=contains(path,L"AppData")?(contains(path,L"*.wav")?3:1):2;if((temp_kind==1&&has_temp)||(temp_kind==2&&has_download_temp)||(temp_kind==3&&has_sample)){zero(fd,sizeof(*fd));fd->dwFileAttributes=temp_kind==2?0x10:0;cp(fd->cFileName,260,temp_kind==1?L"wmp1234.tmp":temp_kind==3?L"wmpabcd.wav":L"wmpabcd.tmp");return H(22);}last_error=2;return INVALID_HANDLE_VALUE;}
BOOL WINAPI FindNextFileW(HANDLE h,WMP_FIND_DATA*fd){(void)h;(void)fd;last_error=18;return 0;}
BOOL WINAPI FindClose(HANDLE h){(void)h;return 1;}
int WINAPI RegDeleteValueW(HKEY h,LPCWSTR v){CHECK(h==H(21)&&!v);reg_cleanup++;reg_leftover=0;return 0;}
int WINAPI RegDeleteKeyW(HKEY h,LPCWSTR v){CHECK(h==HKCU&&eq(v,L"Software\\SongRec"));return 0;}

int main(void){
 reset();Template t;template(&t);CHECK(!t.bad&&t.count==16&&t.w[4]==16);CHECK(t.n<4096);puts("PASS: native dialog template (16 controls)");test_policy_template(&t);puts("PASS: serialized privacy control wraps horizontally, scrolls vertically, retains full policy; SongRec wording");
 reset();CHECK(validroot(root)&&!validroot(L"relative")&&!validroot(L"\\\\network\\Winamp"));pe64=1;CHECK(!validroot(root));puts("PASS: local Winamp folder and x86 validation");
 reset();CHECK(copyplugin(root)==0&&payload_writes==1&&moves==1&&contains(moved_to,L"gen_WinampMusicPresence.dll"));open_winamp=1;CHECK(copyplugin(root)==32&&payload_writes==1);puts("PASS: exact payload copy and running-Winamp protection");
 reset();movefail=1;CHECK(copyplugin(root)==5&&delete_calls==1);puts("PASS: failed atomic replacement cleans temporary file");
 reset();deny=1;CHECK(installplugin()==0&&launches==1);puts("PASS: access-denied elevation path (simulated)");
 reset();want_song=0;work(0);CHECK(installed&&download_calls==0&&profiles==0);puts("PASS: unchecked SongRec option does not download or alter INI");
 reset();want_song=1;has_song=1;has_ini=1;work(0);CHECK(installed&&!optional_failed&&!need_browse&&download_calls==0&&profiles==3&&eq(saved_path,song_value)&&eq(saved_provider,L"combined"));CHECK(ini_size>2&&contains((wchar_t*)ini_copy+1,L"UnknownKey=hello"));puts("PASS: existing SongRec detection, path saved, original INI contents preserved");
 reset();has_song=1;has_ini=1;provider_songrec=1;CHECK(save_song()&&profiles==2&&!saved_provider[0]);puts("PASS: existing SongRec-only preference preserved");
 reset();has_song=1;profile_fail=1;CHECK(!save_song()&&moves==0&&delete_calls==1);puts("PASS: failed profile write does not replace existing INI");
 reset();want_song=1;work(0);CHECK(installed&&!optional_failed&&download_calls==1&&hash_count==2&&launches==1&&eq(saved_path,song_value));puts("PASS: optional download, two checksum checks, launch, detection, path configuration");
 reset();bad_hash=1;CHECK(!get_songrec()&&launches==0);reset();bad_hash=2;CHECK(!get_songrec()&&launches==0);puts("PASS: bad checksum before or after reopening blocks launch");
 reset();http_error=1;want_song=1;work(0);CHECK(installed&&optional_failed&&launches==0&&profiles==0);reset();read_error=1;CHECK(!get_songrec()&&launches==0);puts("PASS: HTTP/download failure leaves installed plug-in usable");
 reset();launch_fail=1;CHECK(!get_songrec()&&launches==1);reset();child_exit=1;CHECK(!get_songrec()&&launches==1);puts("PASS: unsuccessful or cancelled SongRec setup is not reported as success");
 reset();want_song=1;no_detect=1;work(0);CHECK(installed&&need_browse&&!optional_failed&&profiles==0);puts("PASS: missing post-install executable requires user selection instead of inventing path");
 reset();CHECK(mode_for(0)==MODE_INSTALL&&mode_for(207)==MODE_UPDATE&&mode_for(208)==MODE_UPDATE&&mode_for(209)==MODE_UPDATE&&mode_for(210)==MODE_UPDATE&&mode_for(211)==MODE_UPDATE&&mode_for(212)==MODE_REMOVE&&mode_for(213)==MODE_BLOCK&&mode_for(-1)==MODE_BLOCK);for(size_t i=0;i<sizeof(releases)/sizeof(releases[0]);i++){mock_version=releases[i].version;CHECK(effective_version(root)==mock_version);}mock_version=999;CHECK(effective_version(root)==-1&&copyplugin(root)!=0&&payload_writes==0);puts("PASS: all 23 known release fingerprints; unknown and newer versions blocked");
 reset();mock_version=208;shownversion=208;mode=MODE_UPDATE;has_ini=1;work(0);CHECK(installed&&payload_writes==1&&has_ini&&cleaned_ini==0&&song_uninstall_calls==0);puts("PASS: older version updates without removing settings or SongRec");
 reset();mock_version=212;shownversion=212;mode=MODE_REMOVE;has_ini=has_appdir=has_cache=has_log=has_legacy=has_virtual_ini=has_song=song_registered=1;virtual_version=208;work(0);CHECK(removed&&!result&&cleaned_dll==1&&cleaned_ini==1&&cleaned_cache==1&&cleaned_log==1&&cleaned_legacy==1&&cleaned_virtual==2&&has_song&&song_uninstall_calls==0&&payload_writes==0);puts("PASS: same-version uninstall removes plugin, cache, both INIs, log and VirtualStore copies; leaves SongRec unchecked");
 reset();mock_version=212;shownversion=212;mode=MODE_REMOVE;want_song=has_song=song_registered=reg_leftover=1;work(0);CHECK(removed&&!optional_failed&&!has_song&&song_uninstall_calls==1&&reg_cleanup==1);puts("PASS: optional official SongRec uninstaller runs and removal is checked");
 reset();mock_version=212;shownversion=212;mode=MODE_REMOVE;want_song=has_song=song_registered=song_cancel=1;work(0);CHECK(removed&&optional_failed&&has_song&&song_uninstall_calls==1);puts("PASS: cancelled SongRec removal is reported, not silently deleted");
 reset();mock_version=212;shownversion=212;mode=MODE_REMOVE;open_winamp=1;work(0);CHECK(result==2&&!removed&&!delete_calls);puts("PASS: active Winamp blocks destructive operations");
 reset();mock_version=208;shownversion=212;mode=MODE_REMOVE;work(0);CHECK(result==4&&!removed&&!delete_calls&&!payload_writes);puts("PASS: version changed after confirmation blocks operation");
 reset();mock_version=212;shownversion=212;mode=MODE_REMOVE;lock_delete=1;work(0);CHECK(removed&&!result&&launches==1&&cleaned_dll==1);puts("PASS: protected plugin removal prompts elevation only for physical files");
 reset();mock_version=212;shownversion=212;mode=MODE_REMOVE;has_ini=1;reparse_appdir=1;work(0);CHECK(result&&!removed&&cleaned_ini==0&&cleaned_dll==0);puts("PASS: AppData junction is not traversed or deleted");
 reset();mock_version=212;shownversion=212;mode=MODE_REMOVE;has_appdir=has_temp=has_sample=has_download_temp=1;work(0);CHECK(removed&&!result&&cleaned_temp==2&&cleaned_download==1);CHECK(wmp_tempname(L"WMPABCD.tmp")&&!wmp_tempname(L"wmpbackup.tmp")&&!wmp_tempname(L"wmp12xx.tmp")&&wmp_named_temp(L"wmpabcd.wav",L".wav")&&!wmp_named_temp(L"unrelated.wav",L".wav"));puts("PASS: known abandoned setup temporary files are cleaned without wildcard deletion");
 reset();mock_version=212;proc(H(100),WM_INITDIALOG,0,0);CHECK(mode==MODE_REMOVE&&contains(window_caption,L"Uninstall"));proc(H(100),WM_COMMAND,IDNEXT,0);CHECK(page==2);proc(H(100),WM_COMMAND,IDNEXT,0);CHECK(page==3&&eq(control_text[IDNEXT],L"Uninstall")&&!control_check[IDSONG]);confirm_answer=7;proc(H(100),WM_COMMAND,IDNEXT,0);CHECK(page==3&&!threads_started&&!delete_calls);confirm_answer=6;proc(H(100),WM_COMMAND,IDNEXT,0);CHECK(page==4&&removed&&threads_started==1);proc(H(100),WM_APP+3,0,0);CHECK(page==5&&contains(control_text[IDHEAD],L"Uninstall complete"));puts("PASS: actual wizard navigation, uninstall label, confirmation cancellation and unchecked default");
 reset();mock_version=208;proc(H(100),WM_INITDIALOG,0,0);CHECK(mode==MODE_UPDATE);proc(H(100),WM_COMMAND,IDNEXT,0);CHECK(page==1&&!control_enabled[IDNEXT]);proc(H(100),WM_COMMAND,IDNEXT,0);CHECK(page==1);control_check[IDACCEPT]=1;proc(H(100),WM_COMMAND,IDNEXT,0);CHECK(page==2);proc(H(100),WM_COMMAND,IDNEXT,0);CHECK(page==3&&eq(control_text[IDNEXT],L"Update"));proc(H(100),WM_COMMAND,IDNEXT,0);CHECK(installed&&!removed&&payload_writes==1);puts("PASS: actual update wizard requires notice and never routes older version into uninstall");
 reset();strict_removal=1;mock_version=212;shownversion=212;mode=MODE_REMOVE;has_ini=has_appdir=has_cache=has_log=has_legacy=has_virtual_ini=has_temp=has_sample=has_download_temp=has_song=song_registered=1;virtual_version=208;work(0);CHECK(removed&&!result&&cleaned_dll==1&&song_uninstall_calls==0&&launches==0);CHECK(validroot(root_value));puts("PASS: full removal only targets explicitly allowed plugin files and directories, never Winamp or its uninstaller");
 reset();mock_version=212;shownversion=212;mode=MODE_REMOVE;want_song=has_song=song_registered=1;registered_dir=root_value;work(0);CHECK(removed&&optional_failed&&!song_uninstall_calls&&!launches&&has_song);puts("PASS: mistaken SongRec registration pointing at Winamp uninstall.exe is rejected");
 reset();mock_version=212;shownversion=212;mode=MODE_REMOVE;want_song=has_song=song_registered=1;registered_dir=L"C:\\Program Files (x86)\\Winamp\\SongRec";work(0);CHECK(removed&&optional_failed&&!song_uninstall_calls&&!launches);puts("PASS: SongRec folder nested in Winamp is refused");
 reset();cp(root,CAP,L"C:\\Program Files\\SongRec\\Winamp");CHECK(!safe_song_uninstall_dir(L"C:\\Program Files\\SongRec"));puts("PASS: SongRec directory containing the selected Winamp installation is refused");
 reset();alias_dir=L"C:\\PROGRA~2\\Winamp\\SongRec";alias_long=L"C:\\Program Files (x86)\\Winamp\\SongRec";CHECK(!safe_song_uninstall_dir(alias_dir));extra_winamp=L"C:\\Other\\winamp.exe";CHECK(!safe_song_uninstall_dir(L"C:\\Other\\SongRec"));puts("PASS: aliases and other Winamp installation ancestors are refused");
 reset();CHECK(parseversion(L"000")==0&&parseversion(L"212")==212&&parseversion(L"2.9")==-1&&parseversion(L"2099")==-1);CHECK(maintenance_root(root_value)&&!maintenance_root(L"C:\\Other"));puts("PASS: NSIS bridge version parsing and selected-root validation");
 reset();CHECK(nsis_operation(root_value,0,0,0)==0&&installed&&payload_writes==1&&!download_calls);puts("PASS: NSIS fresh install bridge");
 reset();mock_version=211;has_ini=1;CHECK(nsis_operation(root_value,211,0,0)==0&&installed&&has_ini&&!delete_calls);puts("PASS: NSIS update bridge preserves configuration");
 reset();mock_version=208;CHECK(nsis_operation(root_value,208,0,1)==4&&!delete_calls&&!payload_writes);reset();mock_version=212;CHECK(nsis_operation(root_value,212,0,0)==4&&!delete_calls&&!payload_writes);puts("PASS: NSIS update/removal mode mismatch blocked");
 reset();mock_version=212;strict_removal=1;has_ini=has_appdir=has_cache=has_log=has_legacy=1;CHECK(nsis_operation(root_value,212,0,1)==0&&removed&&cleaned_dll==1&&!song_uninstall_calls);puts("PASS: NSIS plug-in-only removal bridge with exact deletion allowlist");
 reset();mock_version=212;want_song=has_song=song_registered=1;registered_dir=root_value;CHECK(nsis_operation(root_value,212,1,1)==20&&removed&&!song_uninstall_calls);puts("PASS: NSIS refuses misregistered Winamp uninstaller and reports incomplete optional removal");
 reset();mock_version=212;CHECK(nsis_operation(root_value,208,0,0)==4&&!payload_writes&&!delete_calls);puts("PASS: NSIS rechecks installed version immediately before operation");
 reset();CHECK(registration_safe());reparse_appdir=1;CHECK(!registration_safe());puts("PASS: NSIS registration path rejects reparse points");
 reset();mock_version=212;has_song=song_registered=nested_winamp=1;CHECK(nsis_operation(root_value,212,1,1)==20&&removed&&!song_uninstall_calls);puts("PASS: upstream recursive SongRec uninstall refused when Winamp executable is found in its tree");
 reset();mock_version=212;has_song=song_registered=tree_link=1;CHECK(nsis_operation(root_value,212,1,1)==20&&removed&&!song_uninstall_calls);puts("PASS: SongRec tree containing a reparse point is refused");
 reset();mock_version=212;has_song=song_registered=1;registered_dir=L"C:\\Custom\\SongRec";CHECK(nsis_operation(root_value,212,1,1)==20&&removed&&!song_uninstall_calls);puts("PASS: nonstandard SongRec removal is refused for manual handling");
 return 0;
}
