/* Version-aware maintenance. Only the exact known product files are removed. */
/* Search only setup-generated temporary filenames. */
typedef struct {DWORD dwFileAttributes;FILETIME ftCreationTime,ftLastAccessTime,ftLastWriteTime;DWORD nFileSizeHigh,nFileSizeLow,dwReserved0,dwReserved1;wchar_t cFileName[260],cAlternateFileName[14];} WMP_FIND_DATA;
IMP HANDLE WINAPI FindFirstFileW(LPCWSTR,WMP_FIND_DATA*);
IMP BOOL WINAPI FindNextFileW(HANDLE,WMP_FIND_DATA*);
IMP BOOL WINAPI FindClose(HANDLE);
IMP int WINAPI RegDeleteValueW(HKEY,LPCWSTR);
IMP int WINAPI RegDeleteKeyW(HKEY,LPCWSTR);

enum { MODE_INSTALL, MODE_UPDATE, MODE_REMOVE, MODE_BLOCK };
static int mode, shownversion;
static int removed, cleanup_failed;
static int missing_error(DWORD e){return e==2||e==3;}
static int ordinary(DWORD a){return a!=FILE_NOT_FOUND&&!(a&(0x10|0x400));}
/* Reject reparse points in directory chains before traversing them. */
static int safechain(LPCWSTR path){wchar_t p[CAP];if(!absolute(path)||!cp(p,CAP,path))return 0;size_t start=3;for(size_t i=3;;i++){if(p[i]==L':')return 0;if(p[i]==L'\\'||!p[i]){if(i==start||p[i-1]==L'.'||p[i-1]==L' ')return 0;start=i+1;wchar_t c=p[i];p[i]=0;DWORD a=GetFileAttributesW(p);p[i]=c;if(a!=FILE_NOT_FOUND&&(a&0x400))return 0;if(a==FILE_NOT_FOUND&&!missing_error(GetLastError()))return 0;if(!c)break;}}return 1;}
static int version_for(DWORD size,const unsigned char *sha){for(size_t i=0;i<sizeof(releases)/sizeof(releases[0]);i++){if(releases[i].size!=size)continue;int same=1;for(int j=0;j<32;j++)if(releases[i].sha[j]!=sha[j])same=0;if(same)return releases[i].version;}return -1;}
static int pluginversion(LPCWSTR path){DWORD a=GetFileAttributesW(path);if(a==FILE_NOT_FOUND)return missing_error(GetLastError())?0:-1;if(!ordinary(a)||!safechain(path))return -1;HANDLE f=CreateFileW(path,GENERIC_READ,1,0,OPEN_EXISTING,0,0),alg=0,hash=0;DWORD n=0,total=0,obj=0,z=0;unsigned char sha[32];int ver=-1;if(f==INVALID_HANDLE_VALUE)return -1;
 if(BCryptOpenAlgorithmProvider(&alg,L"SHA256",0,0)<0||BCryptGetProperty(alg,L"ObjectLength",(unsigned char*)&obj,4,&z,0)<0||!obj||obj>sizeof(hashObj)||BCryptCreateHash(alg,&hash,hashObj,obj,0,0,0)<0)goto out;
 for(;;){if(!ReadFile(f,chunk,sizeof(chunk),&n,0)||n>sizeof(chunk)||n>4*1024*1024u-total)goto out;if(!n)break;if(BCryptHashData(hash,chunk,n,0)<0)goto out;total+=n;}
 if(BCryptFinishHash(hash,sha,32,0)>=0)ver=version_for(total,sha);
 out:if(hash)BCryptDestroyHash(hash);if(alg)BCryptCloseAlgorithmProvider(alg,0);CloseHandle(f);return ver;
}
static int mode_for(int version){return version<0||version>BUNDLED_VERSION?MODE_BLOCK:version==BUNDLED_VERSION?MODE_REMOVE:version?MODE_UPDATE:MODE_INSTALL;}
static int installed_version(LPCWSTR r){wchar_t p[CAP];if(!join(p,r,L"Plugins\\gen_WinampMusicPresence.dll"))return -1;return pluginversion(p);}
static int virtualroot(LPCWSTR r,wchar_t *out){wchar_t a[CAP],b[CAP];if(!getenvw(L"LOCALAPPDATA",a)||!getenvw(L"SystemDrive",b)||len(b)!=2||low(r[0])!=low(b[0])||r[1]!=L':')return 0;return join(out,a,L"VirtualStore")&&cat(out,CAP,r+2);}
static int effective_version(LPCWSTR r){int v=installed_version(r);wchar_t p[CAP];if(v<0)return -1;if(virtualroot(r,p)){int w=installed_version(p);if(w<0)return -1;if(w>v)v=w;}return v;}
static DWORD removefile(LPCWSTR path){DWORD a=GetFileAttributesW(path);if(a==FILE_NOT_FOUND){DWORD e=GetLastError();return missing_error(e)?0:e;}if(!ordinary(a)||!safechain(path))return 5;if(DeleteFileW(path))return 0;DWORD e=GetLastError();return missing_error(e)?0:e;}
static DWORD delete_named(LPCWSTR base,LPCWSTR name){wchar_t p[CAP];return join(p,base,name)?removefile(p):1;}
static int wmp_named_temp(LPCWSTR n,LPCWSTR ext){size_t size=len(n);if(size<8||size>11||low(n[0])!=L'w'||low(n[1])!=L'm'||low(n[2])!=L'p'||!eq(n+size-4,ext))return 0;for(size_t i=3;i<size-4;i++){wchar_t c=low(n[i]);if(!((c>=L'0'&&c<=L'9')||(c>=L'a'&&c<=L'f')))return 0;}return 1;}
static int wmp_tempname(LPCWSTR n){return wmp_named_temp(n,L".tmp");}
static DWORD clean_temp_pattern(LPCWSTR base,int downloads,int wav){wchar_t pattern[CAP],p[CAP],exe[CAP];DWORD a=GetFileAttributesW(base);if(a==FILE_NOT_FOUND)return missing_error(GetLastError())?0:GetLastError();if(!(a&0x10)||(a&0x400)||!safechain(base)||!join(pattern,base,wav?L"wmp*.wav":L"wmp*.tmp"))return 5;WMP_FIND_DATA fd;HANDLE h=FindFirstFileW(pattern,&fd);if(h==INVALID_HANDLE_VALUE){DWORD e=GetLastError();return missing_error(e)?0:e;}DWORD err=0;do{if(!(wav?wmp_named_temp(fd.cFileName,L".wav"):wmp_tempname(fd.cFileName))||!join(p,base,fd.cFileName))continue;if(!downloads&&ordinary(fd.dwFileAttributes)){err=removefile(p);}else if(downloads&&(fd.dwFileAttributes&0x10)&&!(fd.dwFileAttributes&0x400)&&join(exe,p,L"SongRec-0.8.4-installer.exe")&&file(exe)){err=removefile(exe);if(!err&&!RemoveDirectoryW(p)&&!missing_error(GetLastError()))err=GetLastError();}if(err)break;}while(FindNextFileW(h,&fd));if(!err){DWORD e=GetLastError();if(e!=18&&!missing_error(e))err=e;}FindClose(h);return err;}
static DWORD clean_temps(LPCWSTR base,int downloads){DWORD e=clean_temp_pattern(base,downloads,0);return e||downloads?e:clean_temp_pattern(base,0,1);}
static DWORD remove_plugin_files(LPCWSTR r,int virtual_copy){wchar_t p[CAP];if(!join(p,r,L"Plugins"))return 1;int v=installed_version(r);if(v<0||v>BUNDLED_VERSION)return 1;if(!virtual_copy&&!validroot(r))return 1;DWORD e=delete_named(p,L"WinampMusicPresence.ini");if(e)return e;return v?delete_named(p,L"gen_WinampMusicPresence.dll"):0;}
/* Only delete files known to be created by this product. Leave unexpected user files in place. */
static DWORD clean_local(void){wchar_t a[CAP],p[CAP],t[CAP];if(!getenvw(L"LOCALAPPDATA",a)||!join(p,a,L"WinampMusicPresence"))return 1;DWORD e=delete_named(p,L"WinampMusicPresence.ini");if(e)return e;const wchar_t *prefix[]={L"",L"sr",L"both"};for(unsigned k=0;k<3;k++)for(unsigned i=0;i<128;i++){wchar_t name[16];cp(name,16,prefix[k]);size_t n=len(name);name[n++]=L"0123456789abcdef"[i>>4];name[n++]=L"0123456789abcdef"[i&15];name[n]=0;cat(name,16,L".bin");if((e=delete_named(p,name)))return e;}
 /* Directory removal is nonrecursive. Unknown contents or permissions are reported. */
 if((e=clean_temps(p,0)))return e;DWORD at=GetFileAttributesW(p);if(at!=FILE_NOT_FOUND){if(!safechain(p)||!(at&0x10)||(at&0x400))return 5;if(!RemoveDirectoryW(p)){e=GetLastError();if(!missing_error(e))return e;}}else if(!missing_error(GetLastError()))return GetLastError();
 DWORD n=GetTempPathW(CAP,t);if(!n||n>=CAP)return 1;while(n>3&&t[n-1]==L'\\')t[--n]=0;e=delete_named(t,L"WinampMusicPresence.log");if(e)return e;return clean_temps(t,1);
}
/* Elevation is scoped to the selected Winamp installation, not the user's AppData. */
static DWORD remove_physical(LPCWSTR r,int expected_version){if(!validroot(r))return 1;if(running())return 32;int v=installed_version(r);if(v<0||v>BUNDLED_VERSION||v!=expected_version)return 1;return remove_plugin_files(r,0);}
static DWORD remove_physical_elevated(int v){DWORD e=remove_physical(root,v);if(e==5){wchar_t args[CAP+40],num[4];num[0]=(wchar_t)(L'0'+v/100);num[1]=(wchar_t)(L'0'+v/10%10);num[2]=(wchar_t)(L'0'+v%10);num[3]=0;cp(args,CAP+40,L"--remove \"");cat(args,CAP+40,root);cat(args,CAP+40,L"\" ");cat(args,CAP+40,num);if(!launch(L"runas",self,args,&e))return 5;}return e;}
static DWORD remove_selected(void){wchar_t vroot[CAP];if(running())return 32;int v=installed_version(root),virtual=virtualroot(root,vroot)?installed_version(vroot):0;if(v<0||virtual<0||v>BUNDLED_VERSION||virtual>BUNDLED_VERSION||(v!=BUNDLED_VERSION&&virtual!=BUNDLED_VERSION))return 1;DWORD e=clean_local();if(e)return e;
 /* Remove older copies first, keeping the matching release available for retry on partial failure. */
 int virtual_exists=virtualroot(root,vroot);if(virtual==BUNDLED_VERSION&&v!=BUNDLED_VERSION){e=remove_physical_elevated(v);if(e)return e;if(installed_version(vroot)!=virtual)return 1;return remove_plugin_files(vroot,1);}if(virtual_exists){if(installed_version(vroot)!=virtual)return 1;e=remove_plugin_files(vroot,1);if(e)return e;}return remove_physical_elevated(v);}
/* SongRec's uninstaller is a separate program. Do not allow it to act on a
   shared directory, a Winamp tree, or an ancestor of that tree. Resolve
   existing directory names to their long forms before comparing paths. */
IMP DWORD WINAPI GetLongPathNameW(LPCWSTR,wchar_t*,DWORD);
static int inside_or_equal(LPCWSTR base,LPCWSTR path){size_t i=0;while(base[i]&&path[i]&&low(base[i])==low(path[i]))i++;return !base[i]&&(!path[i]||path[i]==L'\\');}
static int no_winamp_marker(LPCWSTR base){wchar_t p[CAP];if(!join(p,base,L"winamp.exe"))return 0;DWORD a=GetFileAttributesW(p);return a==FILE_NOT_FOUND&&missing_error(GetLastError());}
static int safe_song_uninstall_dir(LPCWSTR base){wchar_t sd[CAP],wd[CAP],p[CAP];if(!safechain(base)||!safechain(root))return 0;DWORD n=GetLongPathNameW(base,sd,CAP),m=GetLongPathNameW(root,wd,CAP);if(!n||n>=CAP||!m||m>=CAP||!safechain(sd)||!safechain(wd))return 0;
 /* Only the dedicated upstream SongRec directory, never a custom shared folder. */
 if(n<=8||!eq(sd+n-8,L"\\SongRec")||inside_or_equal(wd,sd)||inside_or_equal(sd,wd))return 0;
 if(!cp(p,CAP,sd))return 0;for(;;){if(!no_winamp_marker(p))return 0;dirname(p);if(len(p)<=3)break;}return 1;
}
/* Only launch SongRec's own registered uninstaller. Never recursively erase its install directory. */
static int song_registration_seen;
static int song_uninstaller(wchar_t *exe,wchar_t *installed_exe){song_registration_seen=0;const DWORD views[]={0x100,0x200,0};const HKEY hives[]={HKLM,HKCU};HKEY h;wchar_t p[CAP],d[CAP],display[CAP];for(int i=0;i<2;i++)for(int j=0;j<3;j++){if(RegOpenKeyExW(hives[i],L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\SongRec",0,KEY_READ|views[j],&h))continue;int ok=registrystr(h,L"DisplayName",display)&&(eq(display,L"SongRec")||eq(display,L"SongRec (uninstall)"))&&registrystr(h,L"UninstallString",p);RegCloseKey(h);if(!ok)continue;song_registration_seen=1;size_t n=len(p);if(n>=2&&p[0]==L'"'&&p[n-1]==L'"'){p[n-1]=0;cp(d,CAP,p+1);}else cp(d,CAP,p);n=len(d);if(n<=14||!eq(d+n-14,L"\\Uninstall.exe")||!absolute(d)||!ordinary(GetFileAttributesW(d))||!safechain(d))continue;cp(p,CAP,d);dirname(p);if(!join(installed_exe,p,L"songrec.exe")||!songexe(installed_exe)||!safe_song_uninstall_dir(p))continue;/* Reuse the official package's installed executable, not an arbitrary INI command. */return cp(exe,CAP,d);}return 0;}
static int clean_song_registry(LPCWSTR old){wchar_t parent[CAP],p[CAP];if(!cp(parent,CAP,old))return 0;dirname(parent);HKEY h;int rc=RegOpenKeyExW(HKCU,L"Software\\SongRec",0,KEY_READ|2,&h);if(rc==2)return 1;if(rc)return 0;int matched=registrystr(h,0,p)&&eq(p,parent);if(!matched){RegCloseKey(h);return 1;}rc=RegDeleteValueW(h,0);RegCloseKey(h);if(rc&&rc!=2)return 0;/* The upstream installer creates this key solely for the install path. */rc=RegDeleteKeyW(HKCU,L"Software\\SongRec");return rc==0||rc==2;}
/* Upstream SongRec 0.8.4 recursively deletes its own installation directory.
   Refuse nonstandard/shared roots, links, or ANY nested Winamp executable.
   This is a read-only bounded inspection, never recursive deletion by us. */
static int standard_song_root(LPCWSTR base){wchar_t a[CAP],p[CAP],q[CAP],b[CAP];DWORD n=GetLongPathNameW(base,b,CAP);if(!n||n>=CAP)return 0;const wchar_t *env[]={L"ProgramW6432",L"ProgramFiles",L"ProgramFiles(x86)",L"LOCALAPPDATA"};for(int i=0;i<4;i++){if(!getenvw(env[i],a)||!join(p,a,i==3?L"Programs\\SongRec":L"SongRec"))continue;n=GetLongPathNameW(p,q,CAP);if(n&&n<CAP&&eq(q,b))return 1;}return 0;}
static int inspect_song_tree(LPCWSTR base,unsigned depth,unsigned *count){wchar_t pattern[CAP],p[CAP];WMP_FIND_DATA fd;if(depth>40||!safechain(base)||!join(pattern,base,L"*"))return 0;HANDLE h=FindFirstFileW(pattern,&fd);if(h==INVALID_HANDLE_VALUE){DWORD e=GetLastError();return e==2;}
 int ok=1;do{LPCWSTR name=fd.cFileName;if(eq(name,L".")||eq(name,L".."))continue;if(++*count>100000||eq(name,L"winamp.exe")||(fd.dwFileAttributes&0x400)||contains(name,L"\\")||contains(name,L"/")||contains(name,L":")){ok=0;break;}if((fd.dwFileAttributes&0x10)&&(!join(p,base,name)||!inspect_song_tree(p,depth+1,count))){ok=0;break;}}while(FindNextFileW(h,&fd));if(ok&&GetLastError()!=18)ok=0;FindClose(h);return ok;}
static int remove_song(void){wchar_t exe[CAP],old[CAP];DWORD ec=1;if(!song_uninstaller(exe,old)){/* Portable or absent; do not guess a deletion path. */return (song_registration_seen||songexe(song)||findsong())?0:2;}if(songexe(song)&&!eq(song,old))return 0;wchar_t parent[CAP];if(!cp(parent,CAP,exe))return 0;dirname(parent);unsigned count=0;if(!safe_song_uninstall_dir(parent)||!standard_song_root(parent)||!inspect_song_tree(parent,0,&count))return 0;if(!launch(0,exe,0,&ec)||ec)return 0;/* NSIS can spawn a child and return before uninstall completes. */for(int i=0;i<120;i++){DWORD a=GetFileAttributesW(old);if(a==FILE_NOT_FOUND&&missing_error(GetLastError())){DWORD b=GetFileAttributesW(exe);if(b==FILE_NOT_FOUND&&missing_error(GetLastError()))return clean_song_registry(old);}Sleep(500);}return 0;}
