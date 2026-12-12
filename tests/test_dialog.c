/* Exercise production dialog commands, template and settings storage with
   mocked Win32 controls/profile APIs. No real window is created. */
#define HOST_TEST 1
#define MINI_WIN32 1
#define __declspec(x)
#define __stdcall
#include "../src/plugin.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static const wchar_t*names[]={L"ApplicationID",L"Enabled",L"OnlineArtwork",L"ShowPaused",L"PauseMode",L"ShowProgress",L"FallbackImage",L"StatusDisplayType",L"DiagnosticLog",L"AudioFingerprinting",L"SongRecPath",L"PersistentCache",L"UnknownSetting",L"RecognitionProvider",L"ShowFileDetails",L"ShowFileType",L"ShowSampleRate",L"ShowBitrate",L"ShowChannels",L"ShowPausedLabel",L"DetailSeparator"};
static wchar_t stored[21][1024],oldstored[21][1024],stage[21][1024],controls[123][1024];
static int checks[123],selections[123],limits[123],combocount[123],enabled[123];
static wchar_t choices[123][4][64];
static int failkey=-1,failmove,failtemp,moveCount,writeCount,deleteCount,endCode,focusId,messages,acceptUser,privateExists,staged;static int activeExists=1;static DWORD err;static int filemissing;static unsigned char rawsource[256],rawtemp[1024];static DWORD rawsize,tempsize;
static const wchar_t*privatepath=L"C:\\Winamp\\Plugins\\WinampMusicPresence.ini";
static const wchar_t*normal=L"C:\\Users\\Test\\AppData\\Local\\WinampMusicPresence\\WinampMusicPresence.ini";
static const wchar_t*tempname=L"C:\\temp.ini";
static int keyindex(LPCWSTR key){for(int i=0;i<21;i++)if(weq(key,names[i]))return i;return -1;}
static void assign(int i,const wchar_t*s){wcopy(stored[i],1024,s);}
int WideCharToMultiByte(UINT p,DWORD f,LPCWSTR w,int count,char*out,int cap,const char*d,BOOL*u){int n=0;(void)p;(void)f;(void)d;(void)u;for(int i=0;count<0||i<count;i++){unsigned x=w[i];if(n+(x<128?1:x<2048?2:3)>cap)return 0;if(x<128)out[n++]=(char)x;else if(x<2048){out[n++]=(char)(0xc0|(x>>6));out[n++]=(char)(0x80|(x&63));}else{out[n++]=(char)(0xe0|(x>>12));out[n++]=(char)(0x80|((x>>6)&63));out[n++]=(char)(0x80|(x&63));}if(!x&&count<0)break;}return n;}
int MultiByteToWideChar(UINT p,DWORD f,const char*s,int count,wchar_t*out,int cap){int n=0;(void)f;for(int i=0;count<0||i<count;i++){unsigned c=(unsigned char)s[i];if(n>=cap)return 0;if(p==CP_UTF8&&c>=0xc0&&c<0xe0){c=((c&31)<<6)|((unsigned char)s[++i]&63);}out[n++]=(wchar_t)c;if(!c&&count<0)break;}return n;}
void Sleep(DWORD n){(void)n;assert(!"unexpected lock wait");}
DWORD GetPrivateProfileStringW(LPCWSTR sec,LPCWSTR key,LPCWSTR def,wchar_t*out,DWORD cap,LPCWSTR path){int i=keyindex(key);DWORD n=0;assert(weq(sec,L"Presence"));assert(weq(path,normal)||weq(path,privatepath));wcopy(out,cap,i<0?def:weq(path,privatepath)?oldstored[i]:stored[i]);while(out[n])n++;return n;}
UINT GetPrivateProfileIntW(LPCWSTR sec,LPCWSTR key,int def,LPCWSTR path){wchar_t b[32];UINT n=0;GetPrivateProfileStringW(sec,key,L"",b,32,path);if(!b[0])return def;for(int i=0;b[i]>='0'&&b[i]<='9';i++)n=n*10+b[i]-'0';return n;}
BOOL WritePrivateProfileStringW(LPCWSTR sec,LPCWSTR key,LPCWSTR val,LPCWSTR path){int i;if(!sec)return 0;assert(weq(sec,L"Presence")&&weq(path,tempname));i=keyindex(key);assert(i>=0&&i<21&&i!=12);writeCount++;if(i==failkey)return 0;wcopy(stage[i],1024,val);return 1;}
UINT GetTempFileNameW(LPCWSTR path,LPCWSTR prefix,UINT unique,wchar_t*out){(void)prefix;(void)unique;assert(path[0]);assert(weq(path,L"C:\\Users\\Test\\AppData\\Local\\WinampMusicPresence\\"));if(failtemp)return 0;wcopy(out,260,tempname);staged=1;cp(stage,stored,sizeof(stage));return 1;}
HANDLE CreateFileW(LPCWSTR path,DWORD access,DWORD share,void*sa,DWORD disposition,DWORD flags,HANDLE tmpl){(void)share;(void)sa;(void)flags;(void)tmpl;if(access==GENERIC_READ){assert(disposition==OPEN_EXISTING&&(weq(path,normal)||weq(path,privatepath)));if(filemissing||(weq(path,privatepath)&&!privateExists)){err=2;return INVALID_HANDLE_VALUE;}if(weq(path,privatepath))cp(stage,oldstored,sizeof(stage));return (HANDLE)1;}assert(access==GENERIC_WRITE&&disposition==2&&weq(path,tempname)&&staged);return (HANDLE)2;}
BOOL ReadFile(HANDLE h,void*out,DWORD cap,DWORD*n,void*ov){(void)ov;assert(h==(HANDLE)1&&rawsize<=cap);cp(out,rawsource,rawsize);*n=rawsize;return 1;}
BOOL WriteFile(HANDLE h,const void*in,DWORD n,DWORD*w,void*ov){(void)ov;assert(h==(HANDLE)2&&n<=sizeof(rawtemp));cp(rawtemp,in,n);tempsize=n;*w=n;return 1;}
BOOL FlushFileBuffers(HANDLE h){assert(h==(HANDLE)2);return 1;}
BOOL CloseHandle(HANDLE h){assert(h==(HANDLE)1||h==(HANDLE)2);return 1;}
DWORD GetLastError(void){return err;}
BOOL DeleteFileW(LPCWSTR path){assert(weq(path,tempname)&&staged);deleteCount++;staged=0;return 1;}
BOOL MoveFileExW(LPCWSTR from,LPCWSTR to,DWORD flags){assert(weq(from,tempname)&&(flags==9||flags==8)&&staged);if(failmove||(flags==8&&activeExists))return 0;assert(weq(to,normal)||weq(to,privatepath));assert(weq(to,normal));moveCount++;activeExists=1;cp(stored,stage,sizeof(stored));staged=0;return 1;}
DWORD GetEnvironmentVariableW(LPCWSTR name,wchar_t*out,DWORD cap){const wchar_t*p=L"C:\\Users\\Test\\AppData\\Local";DWORD n=0;assert(weq(name,L"LOCALAPPDATA"));wcopy(out,cap,p);while(out[n])n++;return n;}
BOOL CreateDirectoryW(LPCWSTR path,void*sa){(void)sa;assert(weq(path,L"C:\\Users\\Test\\AppData\\Local\\WinampMusicPresence"));return 1;}
DWORD GetFileAttributesW(LPCWSTR path){if(weq(path,privatepath))return privateExists?0x80:0xffffffffu;if(weq(path,normal)){if(activeExists)return 0x80;err=2;return 0xffffffffu;}return 0x10;}
DWORD GetModuleFileNameW(HINSTANCE h,wchar_t*out,DWORD cap){const wchar_t*p=L"C:\\Winamp\\Plugins\\gen_WinampMusicPresence.dll";DWORD n=0;(void)h;wcopy(out,cap,p);while(out[n])n++;return n;}
BOOL CheckDlgButton(HWND h,int id,UINT v){(void)h;checks[id]=v;return 1;}
UINT IsDlgButtonChecked(HWND h,int id){(void)h;return checks[id];}
LRESULT SendDlgItemMessageW(HWND h,int id,UINT m,WPARAM wp,LPARAM lp){(void)h;switch(m){case 0xc5:limits[id]=wp;return 0;case 0x143:assert(combocount[id]<4);wcopy(choices[id][combocount[id]],64,(const wchar_t*)lp);return combocount[id]++;case 0x14e:selections[id]=wp;return wp;case 0x147:return selections[id];default:assert(0);return -1;}}
BOOL SetDlgItemTextW(HWND h,int id,LPCWSTR text){(void)h;wcopy(controls[id],1024,text);return 1;}
UINT GetDlgItemTextW(HWND h,int id,wchar_t*out,int cap){UINT n=0;(void)h;wcopy(out,cap,controls[id]);while(out[n])n++;return n;}
HWND GetDlgItem(HWND h,int id){(void)h;return (HWND)(uintptr_t)id;}
BOOL EnableWindow(HWND h,BOOL e){enabled[(uintptr_t)h]=e;return 1;}
HWND GetActiveWindow(void){return (HWND)3;}
HWND SetFocus(HWND h){focusId=(int)(uintptr_t)h;return h;}
BOOL GetOpenFileNameW(OPENFILENAMEW*of){assert(of->lStructSize==sizeof(*of)&&of->nMaxFile==1024&&of->Flags==0x81808);wcopy(of->lpstrFile,of->nMaxFile,L"C:\\Music\\ȘongRec\\songrec.exe");return 1;}
int MessageBoxW(HWND h,LPCWSTR text,LPCWSTR caption,UINT flags){(void)h;(void)text;(void)caption;messages++;return flags==0x34?(acceptUser?6:7):1;}
BOOL EndDialog(HWND h,INT_PTR r){(void)h;endCode=(int)r;return 1;}
INT_PTR DialogBoxIndirectParamW(HINSTANCE inst,const DLGTEMPLATE*dt,HWND parent,INT_PTR(CALLBACK*proc)(HWND,UINT,WPARAM,LPARAM),LPARAM p){(void)inst;(void)p;assert(parent==(HWND)3);assert(((uintptr_t)dt&3)==0&&proc==settingsproc);assert(proc(0,0x110,0,0));assert(proc(0,0x111,UI_CANCEL,0));return UI_CANCEL;}
static void reopen(void){zero(combocount,sizeof(combocount));endCode=0;assert(settingsproc(0,0x110,0,0));}
static void click(int id){assert(settingsproc(0,0x111,(WPARAM)id,0));}
static void skiptext(const DialogTemplate*d,size_t*i){while(*i<d->n&&d->words[*i])(*i)++;assert(*i<d->n);(*i)++;}
static void templatecheck(void){DialogTemplate d;size_t i;int seen[123]={0};dialogtemplate(&d);assert(!d.bad&&d.count==UI_COUNT&&d.words[4]==UI_COUNT&&d.words[7]==468&&d.words[8]==326&&((uintptr_t)d.words&3)==0);i=11;skiptext(&d,&i);assert(d.words[i++]==9);skiptext(&d,&i);for(int c=0;c<UI_COUNT;c++){WORD id,cls,x,y,w,h;DWORD style;if(i&1)i++;assert(i+11<d.n);style=d.words[i]|((DWORD)d.words[i+1]<<16);x=d.words[i+4];y=d.words[i+5];w=d.words[i+6];h=d.words[i+7];id=d.words[i+8];assert(d.words[i+9]==0xffff);cls=d.words[i+10];assert(x+w<=468&&y+(cls==UI_COMBOCLASS?14:h)<=326);assert(cls==UI_BUTTON||cls==UI_STATIC||cls==UI_EDITCLASS||cls==UI_COMBOCLASS);if(id!=0xffff){assert(id<123&&!seen[id]++&&(style&UI_TAB));}i+=11;const wchar_t *label=(const wchar_t*)&d.words[i];
if(id==UI_FORMAT)assert(weq(label,L"File type"));
if(id==UI_RATE)assert(weq(label,L"Sample rate"));
if(id==UI_BITRATE)assert(weq(label,L"Bitrate"));
if(id==UI_CHANNELS)assert(weq(label,L"Channels"));
if(id==UI_PAUSELABEL)assert(weq(label,L"Show \"Paused\" label")&&x>=310&&x+w<=461&&y>=119&&y+h<=144);
skiptext(&d,&i);assert(d.words[i++]==0);}assert(i==d.n);for(int k=100;k<=122;k++)assert(seen[k]==1);assert(seen[1]==1&&seen[2]==1);}
int main(void){int writes;templatecheck();assert(configpaths()&&weq(configpath,normal)&&weq(plugininipath,privatepath));assign(0,L"123456789012345678");assign(1,L"1");assign(2,L"1");assign(3,L"1");assign(4,L"progress");assign(5,L"1");assign(6,L"winamp-logo");assign(7,L"2");assign(8,L"0");assign(9,L"0");assign(10,L"");assign(11,L"0");assign(12,L"keep me");{const char*raw="[Presence]\r\n; comment\r\nUnknownSetting=keep me\r\n";rawsize=(DWORD)strlen(raw);cp(rawsource,raw,rawsize);}
    config();assert(endCode==UI_CANCEL&&!writeCount&&!moveCount);
    reopen();assert(weq(controls[UI_ID],stored[0])&&checks[UI_ENABLED]&&checks[UI_ARTWORK]&&checks[UI_PROGRESS]&&checks[UI_PAUSED]&&!checks[UI_CACHE]&&selections[UI_STATUS]==0&&selections[UI_PAUSEMODE]==2&&enabled[UI_PAUSEMODE]);assert(limits[UI_ID]==31&&limits[UI_FALLBACK]==255&&limits[UI_PATH]==1023);assert(combocount[UI_STATUS]==2&&combocount[UI_PAUSEMODE]==3&&combocount[UI_PROVIDER]==4);assert(selections[UI_PROVIDER]==3&&!enabled[UI_PATH]&&!enabled[UI_CACHE]);selections[UI_PROVIDER]=2;click(UI_PROVIDER);assert(enabled[UI_PATH]&&enabled[UI_CACHE]);
    checks[UI_PAUSED]=0;click(UI_PAUSED);assert(!enabled[UI_PAUSEMODE]);checks[UI_ENABLED]=0;SetDlgItemTextW(0,UI_ID,L"changed");click(UI_CANCEL);assert(endCode==UI_CANCEL&&!moveCount&&!writeCount&&weq(stored[1],L"1"));
    reopen();SetDlgItemTextW(0,UI_ID,L"bad-token");click(UI_OK);assert(!endCode&&!writeCount&&focusId==UI_ID);SetDlgItemTextW(0,UI_ID,L" 123456789012345678 ");click(UI_BROWSE);assert(weq(controls[UI_PATH],L"C:\\Music\\ȘongRec\\songrec.exe"));checks[UI_ENABLED]=0;checks[UI_ARTWORK]=0;checks[UI_PAUSED]=0;checks[UI_PROGRESS]=0;selections[UI_PROVIDER]=1;click(UI_PROVIDER);assert(enabled[UI_PATH]&&enabled[UI_BROWSE]&&enabled[UI_CACHE]);checks[UI_CACHE]=1;checks[UI_LOG]=1;selections[UI_STATUS]=1;selections[UI_PAUSEMODE]=1;SetDlgItemTextW(0,UI_FALLBACK,L"https://example.com/cover.jpg");click(UI_OK);
    assert(!endCode&&writeCount==20&&moveCount==1&&tempsize==(rawsize+1)*2&&rawtemp[0]==0xff&&rawtemp[1]==0xfe);assert(weq(stored[12],L"keep me")&&weq(stored[0],L"123456789012345678")&&weq(stored[4],L"elapsed")&&weq(stored[10],L"C:\\Music\\ȘongRec\\songrec.exe"));assert(!cfg.enabled&&!cfg.artwork&&!cfg.paused&&!cfg.progress&&cfg.fingerprint&&cfg.provider==PROVIDER_SONGREC&&cfg.persistent&&cfg.display==0&&cfg.pausemode==PAUSE_ELAPSED&&diagnostics);assert(eq(cfg.fallback,"https://example.com/cover.jpg"));
    reopen();assert(selections[UI_PAUSEMODE]==1&&selections[UI_STATUS]==1&&selections[UI_PROVIDER]==1&&checks[UI_CACHE]&&checks[UI_LOG]&&!checks[UI_ARTWORK]&&!enabled[UI_PAUSEMODE]);SetDlgItemTextW(0,UI_ID,L"");checks[UI_ENABLED]=1;selections[UI_PAUSEMODE]=0;failkey=6;click(UI_OK);assert(!endCode&&moveCount==1&&deleteCount==1&&!cfg.enabled&&weq(stored[0],L"123456789012345678"));failkey=-1;failmove=1;click(UI_OK);assert(!endCode&&moveCount==1&&deleteCount==2&&!cfg.enabled);failmove=0;
    /* Failed AppData write: no alternate settings file. */
    failtemp=1;acceptUser=1;click(UI_OK);assert(!endCode&&!privateExists&&moveCount==1&&weq(stored[0],L"123456789012345678")&&!cfg.enabled);failtemp=0;acceptUser=0;
    cp(oldstored,stored,sizeof(stored));wcopy(oldstored[0],1024,L"987654321098765432");wcopy(oldstored[2],1024,L"1");wcopy(oldstored[13],1024,L"combined");privateExists=1;
    readsettings();assert(eq(cfg.id,"123456789012345678")&&weq(settingsfile(),normal));
    reopen();assert(weq(controls[UI_CONFIGPATH],normal)&&enabled[UI_IMPORT]&&weq(controls[UI_ID],stored[0]));click(UI_IMPORT);assert(weq(controls[UI_ID],oldstored[0])&&checks[UI_ARTWORK]&&selections[UI_PROVIDER]==2&&!cfg.artwork&&eq(cfg.id,"123456789012345678"));click(UI_CANCEL);assert(eq(cfg.id,"123456789012345678"));
    reopen();click(UI_IMPORT);click(UI_OK);assert(!endCode&&eq(cfg.id,"987654321098765432")&&cfg.artwork&&cfg.provider==PROVIDER_BOTH&&weq(stored[0],oldstored[0]));
    /* AppData is the active file; 0 selects the built-in ID. */
    assign(0,L"0");readsettings();assert(eq(cfg.id,DEFAULT_APP_SELECTOR));reopen();assert(weq(controls[UI_ID],L"")&&!checks[UI_CUSTOM]&&!enabled[UI_ID]);
    reopen();selections[UI_PROVIDER]=0;click(UI_PROVIDER);assert(!enabled[UI_PATH]&&!enabled[UI_CACHE]);click(UI_OK);assert(cfg.provider==PROVIDER_MB&&!cfg.fingerprint&&weq(stored[13],L"musicbrainz"));reopen();selections[UI_PROVIDER]=2;click(UI_PROVIDER);click(UI_OK);assert(cfg.provider==PROVIDER_BOTH&&cfg.fingerprint&&weq(stored[13],L"combined"));reopen();selections[UI_PROVIDER]=3;click(UI_PROVIDER);click(UI_OK);assert(cfg.provider==PROVIDER_CATALOG&&!cfg.fingerprint&&weq(stored[13],L"catalog"));reopen();writes=writeCount;assert(settingsproc(0,0x10,0,0)&&endCode==UI_CANCEL&&writeCount==writes);DialogValues v={0};for(int i=0;i<255;i++)v.fallback[i]=0x0219;assert(validatevalues(&v)==UI_FALLBACK);
    rawsize=4;rawsource[0]=0xff;rawsource[1]=0xfe;rawsource[2]='X';rawsource[3]=0;staged=1;assert(iniprepare(normal,tempname)&&tempsize==4&&!memcmp(rawsource,rawtemp,4));rawsize=3;assert(!iniprepare(normal,tempname));filemissing=1;assert(iniprepare(normal,tempname)&&tempsize==2&&rawtemp[0]==0xff&&rawtemp[1]==0xfe);staged=0;
    /* Existing AppData is never replaced by a legacy INI. */
    filemissing=0;rawsize=4;rawsource[0]=0xff;rawsource[1]=0xfe;rawsource[2]='X';rawsource[3]=0;writes=moveCount;assert(prepareconfig()&&moveCount==writes);activeExists=0;privateExists=1;assert(prepareconfig()&&activeExists&&moveCount==writes+1&&weq(stored[0],oldstored[0]));readsettings();assert(eq(cfg.id,"987654321098765432"));
    /* Migration uses a no-overwrite rename and can fail without damaging a source. */
    activeExists=0;failmove=1;assert(!prepareconfig()&&!activeExists);failmove=0;privateExists=0;zero(stored,sizeof(stored));assert(prepareconfig()&&activeExists);readsettings();assert(eq(cfg.id,DEFAULT_APP_SELECTOR)&&cfg.enabled&&cfg.artwork&&!cfg.fingerprint);reopen();assert(!checks[UI_CUSTOM]&&!enabled[UI_ID]&&!enabled[UI_IMPORT]&&!controls[UI_ID][0]);checks[UI_CUSTOM]=1;click(UI_CUSTOM);assert(enabled[UI_ID]&&!controls[UI_ID][0]);SetDlgItemTextW(0,UI_ID,L"987654321098765432");click(UI_OK);assert(eq(cfg.id,"987654321098765432"));reopen();checks[UI_CUSTOM]=0;click(UI_CUSTOM);assert(!enabled[UI_ID]&&!controls[UI_ID][0]);click(UI_OK);assert(eq(cfg.id,DEFAULT_APP_SELECTOR)&&weq(stored[0],L"0"));
    /* An explicit copy of the built-in ID is treated as the default too. */
    {char decoded[32];wchar_t wdecoded[32];DialogValues v={0};decode_default_app(decoded);wide(wdecoded,32,decoded);assign(0,wdecoded);readsettings();assert(eq(cfg.id,DEFAULT_APP_SELECTOR));reopen();assert(!checks[UI_CUSTOM]&&!controls[UI_ID][0]);checks[UI_CUSTOM]=1;click(UI_CUSTOM);SetDlgItemTextW(0,UI_ID,wdecoded);click(UI_OK);assert(!endCode&&weq(stored[0],L"0"));}
    reopen();assert(checks[UI_FILEDETAILS]&&checks[UI_FORMAT]&&checks[UI_RATE]&&checks[UI_BITRATE]&&checks[UI_CHANNELS]&&checks[UI_PAUSELABEL]&&weq(controls[UI_SEPARATOR],L"|"));
    checks[UI_FILEDETAILS]=0;click(UI_FILEDETAILS);assert(!enabled[UI_FORMAT]&&!enabled[UI_RATE]&&!enabled[UI_BITRATE]&&!enabled[UI_CHANNELS]&&!enabled[UI_SEPARATOR]&&enabled[UI_PAUSELABEL]);checks[UI_BITRATE]=0;checks[UI_PAUSELABEL]=0;SetDlgItemTextW(0,UI_SEPARATOR,L"/");click(UI_OK);assert(!endCode&&cfg.hide_filedata&&cfg.hide_bitrate&&cfg.hide_pause_label&&eq(cfg.separator," / ")&&weq(stored[14],L"0"));
    checks[UI_FILEDETAILS]=1;click(UI_FILEDETAILS);assert(enabled[UI_FORMAT]&&enabled[UI_RATE]&&enabled[UI_BITRATE]&&enabled[UI_CHANNELS]&&enabled[UI_SEPARATOR]&&!checks[UI_BITRATE]);click(UI_OK);assert(!endCode&&!cfg.hide_filedata&&cfg.hide_bitrate);checks[UI_RATE]=0;click(UI_CANCEL);assert(endCode==UI_CANCEL&&!cfg.hide_rate);reopen();assert(!checks[UI_BITRATE]&&checks[UI_RATE]&&!checks[UI_PAUSELABEL]&&weq(controls[UI_SEPARATOR],L"/"));
    puts("PASS: Apply remains open, master switch preserves individual choices, independent paused label, custom separator persists; Close discards only unapplied changes.");
    puts("PASS: native dialog template (37 controls), all 20 INI settings, validation, browse, Cancel/close, save/reload, failed key/replace, Unicode INI, AppData-only writes, default/custom ID, one-time migration, import, existing AppData precedence, fresh installation and failure safety.");
    return 0;
}
