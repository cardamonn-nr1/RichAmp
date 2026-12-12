/* Native, modal Win32 preferences. Standard controls, no external UI libraries.
   Dialog coordinates are in dialog units, with the system dialog font. */
#define UI_ID 100
#define UI_ENABLED 101
#define UI_STATUS 102
#define UI_PROGRESS 103
#define UI_PAUSED 104
#define UI_PAUSEMODE 105
#define UI_ARTWORK 106
#define UI_FALLBACK 107
#define UI_PROVIDER 108
#define UI_CACHE 109
#define UI_PATH 110
#define UI_BROWSE 111
#define UI_LOG 112
#define UI_CONFIGPATH 113
#define UI_IMPORT 114
#define UI_CUSTOM 115
#define UI_FILEDETAILS 116
#define UI_FORMAT 117
#define UI_RATE 118
#define UI_BITRATE 119
#define UI_CHANNELS 120
#define UI_SEPARATOR 121
#define UI_PAUSELABEL 122
#define UI_OK 1
#define UI_CANCEL 2
#define UI_TAB 0x00010000u
#define UI_CHILD 0x50000000u
#define UI_GROUP 0x00020000u
#define UI_CHECK 0x00000003u
#define UI_EDIT 0x00800080u
#define UI_COMBO 0x00200003u
#define UI_BUTTON 0x0080u
#define UI_EDITCLASS 0x0081u
#define UI_STATIC 0x0082u
#define UI_COMBOCLASS 0x0085u
#define UI_COUNT 37
/* Standard (not extended) DLGTEMPLATE, aligned to DWORD boundaries. */
typedef struct { WORD words[4096]; size_t n; int count,bad; } DialogTemplate;
static void dtword(DialogTemplate*d,WORD w){if(d->n>=4096){d->bad=1;return;}d->words[d->n++]=w;}
static void dtdword(DialogTemplate*d,DWORD w){dtword(d,(WORD)w);dtword(d,(WORD)(w>>16));}
static void dttext(DialogTemplate*d,const wchar_t*s){while(*s)dtword(d,(WORD)*s++);dtword(d,0);}
static void dtitem(DialogTemplate*d,WORD id,WORD cls,DWORD style,WORD x,WORD y,WORD w,WORD h,const wchar_t*text){if(d->n&1)dtword(d,0);dtdword(d,UI_CHILD|style);dtdword(d,0);dtword(d,x);dtword(d,y);dtword(d,w);dtword(d,h);dtword(d,id);dtword(d,0xffff);dtword(d,cls);dttext(d,text);dtword(d,0);d->count++;}
static void dialogtemplate(DialogTemplate*d){zero(d,sizeof(*d));
    dtdword(d,0x90c808c0u); /* WS_POPUP|WS_VISIBLE|WS_CAPTION|WS_SYSMENU|DS_CENTER|DS_MODALFRAME|DS_SETFONT */
    dtdword(d,0);dtword(d,0);dtword(d,0);dtword(d,0);dtword(d,468);dtword(d,326);
    dtword(d,0);dtword(d,0);dttext(d,L"Winamp Music Presence");dtword(d,9);dttext(d,L"Segoe UI");
    dtitem(d,0xffff,UI_BUTTON,7|UI_GROUP,7,5,296,85,L"General");
    dtitem(d,UI_ENABLED,UI_BUTTON,UI_TAB|UI_CHECK,15,16,280,10,L"&Enable Rich Presence");
    dtitem(d,UI_CUSTOM,UI_BUTTON,UI_TAB|UI_CHECK,15,30,280,10,L"Use custom Discord Application ID");
    dtitem(d,0xffff,UI_STATIC,0,15,48,84,10,L"Application ID:");
    dtitem(d,UI_ID,UI_EDITCLASS,UI_TAB|UI_EDIT,103,45,192,14,L"");
    dtitem(d,0xffff,UI_STATIC,0,15,67,84,10,L"Status display:");
    dtitem(d,UI_STATUS,UI_COMBOCLASS,UI_TAB|UI_COMBO,103,64,192,65,L"");
    dtitem(d,0xffff,UI_BUTTON,7|UI_GROUP,7,94,296,50,L"Playback");
    dtitem(d,UI_PROGRESS,UI_BUTTON,UI_TAB|UI_CHECK,15,105,139,10,L"Show &timestamps");
    dtitem(d,UI_PAUSED,UI_BUTTON,UI_TAB|UI_CHECK,160,105,135,10,L"Show &paused activity");
    dtitem(d,0xffff,UI_STATIC,0,15,123,84,10,L"Pause mode:");
    dtitem(d,UI_PAUSEMODE,UI_COMBOCLASS,UI_TAB|UI_COMBO,103,120,192,75,L"");
    dtitem(d,0xffff,UI_BUTTON,7|UI_GROUP,7,148,296,108,L"Artwork and recognition");
    dtitem(d,UI_ARTWORK,UI_BUTTON,UI_TAB|UI_CHECK,15,159,280,10,L"Online &artwork lookup");
    dtitem(d,0xffff,UI_STATIC,0,15,174,84,10,L"Fallback image:");
    dtitem(d,UI_FALLBACK,UI_EDITCLASS,UI_TAB|UI_EDIT,103,171,192,14,L"");
    dtitem(d,0xffff,UI_STATIC,0,15,191,84,10,L"Recognition provider:");
    dtitem(d,UI_PROVIDER,UI_COMBOCLASS,UI_TAB|UI_COMBO,103,188,192,65,L"");
    dtitem(d,UI_CACHE,UI_BUTTON,UI_TAB|UI_CHECK,15,206,135,10,L"Persistent &cache");
    dtitem(d,0xffff,UI_STATIC,0,15,221,280,10,L"SongRec executable:");
    dtitem(d,UI_PATH,UI_EDITCLASS,UI_TAB|UI_EDIT,15,233,234,14,L"");
    dtitem(d,UI_BROWSE,UI_BUTTON,UI_TAB,253,233,42,14,L"&Browse...");
    dtitem(d,0xffff,UI_BUTTON,7|UI_GROUP,310,5,151,139,L"File details");
    dtitem(d,UI_FILEDETAILS,UI_BUTTON,UI_TAB|UI_CHECK,318,17,135,10,L"Show file details");
    dtitem(d,UI_FORMAT,UI_BUTTON,UI_TAB|UI_CHECK,326,33,127,10,L"File type");
    dtitem(d,UI_RATE,UI_BUTTON,UI_TAB|UI_CHECK,326,47,127,10,L"Sample rate");
    dtitem(d,UI_BITRATE,UI_BUTTON,UI_TAB|UI_CHECK,326,61,127,10,L"Bitrate");
    dtitem(d,UI_CHANNELS,UI_BUTTON,UI_TAB|UI_CHECK,326,75,127,10,L"Channels");
    dtitem(d,0xffff,UI_STATIC,0,318,93,135,10,L"Details separator:");
    dtitem(d,UI_SEPARATOR,UI_EDITCLASS,UI_TAB|UI_EDIT,318,105,135,14,L"");
    dtitem(d,UI_PAUSELABEL,UI_BUTTON,UI_TAB|UI_GROUP|UI_CHECK,318,126,135,10,L"Show \"Paused\" label");
    dtitem(d,UI_LOG,UI_BUTTON,UI_TAB|UI_GROUP|UI_CHECK,9,262,140,10,L"&Diagnostic logging");
    dtitem(d,0xffff,UI_STATIC,0,9,276,140,10,L"Configuration file:");
    dtitem(d,UI_CONFIGPATH,UI_EDITCLASS,UI_TAB|UI_EDIT|0x0800,9,288,452,14,L"");
    dtitem(d,UI_IMPORT,UI_BUTTON,UI_TAB|UI_GROUP,9,306,95,14,L"Import Plugins INI...");
    dtitem(d,UI_OK,UI_BUTTON,UI_TAB|UI_GROUP|1,355,306,50,14,L"Apply");
    dtitem(d,UI_CANCEL,UI_BUTTON,UI_TAB,411,306,50,14,L"Close");
    d->words[4]=(WORD)d->count;
}

typedef struct {wchar_t id[32],fallback[256],songrec[1024],separator[25];int show_filedata,show_format,show_rate,show_bitrate,show_channels,show_pause_label;int enabled,artwork,paused,progress,display,fingerprint,persistent,log;ProviderMode provider;PauseMode pausemode;} DialogValues;
static const wchar_t*pausevalue(PauseMode p){return p==PAUSE_HIDE?L"hide":p==PAUSE_ELAPSED?L"elapsed":L"progress";}
static const wchar_t*providervalue(ProviderMode p){return p==PROVIDER_MB?L"musicbrainz":p==PROVIDER_SONGREC?L"songrec":p==PROVIDER_BOTH?L"combined":p==PROVIDER_CATALOG?L"catalog":L"";}
static const wchar_t*boolvalue(int v){return v?L"1":L"0";}
static int validatevalues(DialogValues*v){char id[32],fallback[256];size_t i=0,n=0;while(v->id[i]==L' '||v->id[i]==L'\t')i++;while(v->id[i])v->id[n++]=v->id[i++];while(n&&(v->id[n-1]==L' '||v->id[n-1]==L'\t'))n--;v->id[n]=0;if(!n)wcopy(v->id,32,L"0");
    utf8(id,sizeof(id),v->id);if(!eq(id,"0")&&!validid(id))return UI_ID;if(is_builtin_app(id))wcopy(v->id,32,L"0");
    if(v->fallback[0]&&!WideCharToMultiByte(CP_UTF8,0,v->fallback,-1,fallback,sizeof(fallback),0,0))return UI_FALLBACK;
    if(!v->separator[0])wcopy(v->separator,25,L"|");
    for(size_t k=0;v->separator[k];k++)if(v->separator[k]<32||v->separator[k]==L'"'||v->separator[k]==L'\'')return UI_SEPARATOR;
    return 0;
}
/* Preserve existing INI contents, including unknown settings. Convert the working
   copy to UTF-16LE so Windows profile APIs can save Unicode SongRec paths. */
#define INI_CAP 262144u
static unsigned char inibytes[INI_CAP];static wchar_t iniwide[INI_CAP+1];
static int iniprepare(const wchar_t*src,const wchar_t*tmp){HANDLE h;DWORD got=0,n=0,written=0;int chars=0;unsigned offset=0,cpno=0;BOOL ok;
    h=CreateFileW(src,GENERIC_READ,7,0,OPEN_EXISTING,0,0);
    if(h==INVALID_HANDLE_VALUE){if(GetLastError()!=2)return 0;}
    else{ok=ReadFile(h,inibytes,INI_CAP,&got,0);CloseHandle(h);if(!ok||got>=INI_CAP)return 0;}
    iniwide[0]=0xfeff;
    if(got>=2&&inibytes[0]==0xff&&inibytes[1]==0xfe){if(got&1)return 0;n=got;}
    else {if(got>=2&&inibytes[0]==0xfe&&inibytes[1]==0xff)return 0;if(got>=3&&inibytes[0]==0xef&&inibytes[1]==0xbb&&inibytes[2]==0xbf){offset=3;cpno=CP_UTF8;}
        if(got>offset){chars=MultiByteToWideChar(cpno,0,(const char*)inibytes+offset,(int)(got-offset),iniwide+1,INI_CAP);if(!chars)return 0;}n=(DWORD)(chars+1)*2;}
    h=CreateFileW(tmp,GENERIC_WRITE,0,0,2,0,0);if(h==INVALID_HANDLE_VALUE)return 0;
    ok=WriteFile(h,got>=2&&inibytes[0]==0xff&&inibytes[1]==0xfe?(const void*)inibytes:(const void*)iniwide,n,&written,0);if(ok&&written==n)ok=FlushFileBuffers(h);else ok=0;CloseHandle(h);return ok!=0;
}
static int savevalues_to(const DialogValues*v,const wchar_t*source,const wchar_t*dest){wchar_t dir[1024],tmp[260];size_t n=0;int ok=0;const wchar_t*keys[]={L"ApplicationID",L"Enabled",L"OnlineArtwork",L"ShowPaused",L"PauseMode",L"ShowProgress",L"FallbackImage",L"StatusDisplayType",L"DiagnosticLog",L"AudioFingerprinting",L"SongRecPath",L"PersistentCache",L"RecognitionProvider",L"ShowFileDetails",L"ShowFileType",L"ShowSampleRate",L"ShowBitrate",L"ShowChannels",L"ShowPausedLabel",L"DetailSeparator"};
    const wchar_t*vals[]={v->id,boolvalue(v->enabled),boolvalue(v->artwork),boolvalue(v->paused),pausevalue(v->pausemode),boolvalue(v->progress),v->fallback,v->display==0?L"0":L"2",boolvalue(v->log),boolvalue(v->fingerprint),v->songrec,boolvalue(v->persistent),providervalue(v->provider),boolvalue(v->show_filedata),boolvalue(v->show_format),boolvalue(v->show_rate),boolvalue(v->show_bitrate),boolvalue(v->show_channels),boolvalue(v->show_pause_label),v->separator};
    wcopy(dir,1024,dest);while(dir[n])n++;while(n&&dir[n-1]!=L'\\')n--;if(!n||n>247)return 0;dir[n]=0;
    if(!GetTempFileNameW(dir,L"wmp",0,tmp))return 0;
    if(iniprepare(source,tmp)){ok=1;for(size_t i=0;i<sizeof(keys)/sizeof(keys[0]);i++){if(!WritePrivateProfileStringW(L"Presence",keys[i],vals[i],tmp)){ok=0;break;}}
        WritePrivateProfileStringW(0,0,0,tmp); /* flush the profile API cache */
        if(ok)ok=MoveFileExW(tmp,dest,0x9)!=0; /* REPLACE_EXISTING | WRITE_THROUGH */
    }
    if(!ok){DeleteFileW(tmp);return 0;}
    WritePrivateProfileStringW(0,0,0,dest);return 1;
}
/* Copy legacy INI once, preserving all keys. Never replace an existing AppData INI. */
static int prepareconfig(void){wchar_t dir[1024],tmp[260],old[1024];size_t n=0;DWORD a=GetFileAttributesW(settingsfile());int ok;
    if(a!=0xffffffffu)return !(a&0x10);
    if(GetLastError()!=2&&GetLastError()!=3)return 0;
    wcopy(dir,1024,settingsfile());while(dir[n])n++;while(n&&dir[n-1]!=L'\\')n--;if(!n||n>247)return 0;dir[n]=0;
    if(!GetTempFileNameW(dir,L"wmp",0,tmp))return 0;
    wcopy(old,1024,plugininipath);
    ok=iniprepare(old,tmp)&&MoveFileExW(tmp,settingsfile(),8); /* no overwrite */
    if(!ok)DeleteFileW(tmp);
    return ok;
}
static int savevalues(HWND h,const DialogValues*v){(void)h;
    if(!savevalues_to(v,settingsfile(),settingsfile()))return 0;
    readsettings();return 1;
}
static void uicheck(HWND h,int id,int value){CheckDlgButton(h,id,value?1:0);}
static int uigetcheck(HWND h,int id){return IsDlgButtonChecked(h,id)==1;}
static void uiadd(HWND h,int id,const wchar_t*text){SendDlgItemMessageW(h,id,0x0143,0,(LPARAM)text);}
static void uiselect(HWND h,int id,int i){SendDlgItemMessageW(h,id,0x014e,(WPARAM)i,0);}
static int uiselection(HWND h,int id){return (int)SendDlgItemMessageW(h,id,0x0147,0,0);}
static void uilimit(HWND h,int id,int cap){SendDlgItemMessageW(h,id,0x00c5,(WPARAM)cap,0);}
static void uidependencies(HWND h){int p=uiselection(h,UI_PROVIDER),fp=p==1||p==2;EnableWindow(GetDlgItem(h,UI_ID),uigetcheck(h,UI_CUSTOM));EnableWindow(GetDlgItem(h,UI_PAUSEMODE),uigetcheck(h,UI_PAUSED));EnableWindow(GetDlgItem(h,UI_PATH),fp);EnableWindow(GetDlgItem(h,UI_BROWSE),fp);EnableWindow(GetDlgItem(h,UI_CACHE),fp);int details=uigetcheck(h,UI_FILEDETAILS);for(int i=UI_FORMAT;i<=UI_SEPARATOR;i++)EnableWindow(GetDlgItem(h,i),details);EnableWindow(GetDlgItem(h,UI_PAUSELABEL),uigetcheck(h,UI_PAUSED));}
static void uifill(HWND h,const Settings*s,int log){wchar_t b[256];
    uicheck(h,UI_CUSTOM,!eq(s->id,DEFAULT_APP_SELECTOR));wide(b,256,eq(s->id,DEFAULT_APP_SELECTOR)?"":s->id);SetDlgItemTextW(h,UI_ID,b);wide(b,256,s->fallback);SetDlgItemTextW(h,UI_FALLBACK,b);SetDlgItemTextW(h,UI_PATH,s->songrec);
    uicheck(h,UI_ENABLED,s->enabled);uicheck(h,UI_ARTWORK,s->artwork);uicheck(h,UI_PAUSED,s->paused);uicheck(h,UI_PROGRESS,s->progress);uicheck(h,UI_CACHE,s->persistent);uicheck(h,UI_LOG,log);
    uicheck(h,UI_FILEDETAILS,!s->hide_filedata);uicheck(h,UI_FORMAT,!s->hide_format);uicheck(h,UI_RATE,!s->hide_rate);uicheck(h,UI_BITRATE,!s->hide_bitrate);uicheck(h,UI_CHANNELS,!s->hide_channels);uicheck(h,UI_PAUSELABEL,!s->hide_pause_label);wide(b,256,s->separator[0]?s->separator+1:"|");if(s->separator[0]){size_t k=0;while(b[k])k++;if(k&&b[k-1]==L' ')b[k-1]=0;}SetDlgItemTextW(h,UI_SEPARATOR,b);
    uiselect(h,UI_PROVIDER,s->provider==PROVIDER_MB?0:s->provider==PROVIDER_SONGREC?1:usesfingerprint(s)?2:3);
    uiselect(h,UI_STATUS,s->display==0?1:0);
    uiselect(h,UI_PAUSEMODE,s->pausemode==PAUSE_HIDE?0:s->pausemode==PAUSE_ELAPSED?1:2);uidependencies(h);
}
static void uiload(HWND h){Settings s;int log;wchar_t old[1024];readsettings();enter();s=cfg;leave();log=__atomic_load_n(&diagnostics,__ATOMIC_ACQUIRE)!=0;
    uilimit(h,UI_ID,31);uilimit(h,UI_FALLBACK,255);uilimit(h,UI_PATH,1023);uilimit(h,UI_SEPARATOR,24);
    SetDlgItemTextW(h,UI_CONFIGPATH,settingsfile());EnableWindow(GetDlgItem(h,UI_IMPORT),oldinipath(old));
    uiadd(h,UI_PROVIDER,L"MusicBrainz only");uiadd(h,UI_PROVIDER,L"SongRec only");uiadd(h,UI_PROVIDER,L"Combined");uiadd(h,UI_PROVIDER,L"MusicBrainz + Deezer");
    uiadd(h,UI_STATUS,L"Song title");uiadd(h,UI_STATUS,L"Winamp");
    uiadd(h,UI_PAUSEMODE,L"Hide activity");uiadd(h,UI_PAUSEMODE,L"Elapsed pause timer");uiadd(h,UI_PAUSEMODE,L"Playback progress bar");uifill(h,&s,log);
}
static void uiimport(HWND h){wchar_t old[1024];Settings s;int log;if(!oldinipath(old)){MessageBoxW(h,L"No previous Plugins INI found.",L"Winamp Music Presence",0x30);return;}loadsettings(old,&s,&log);uifill(h,&s,log);}
static void uicollect(HWND h,DialogValues*v){int p;zero(v,sizeof(*v));if(uigetcheck(h,UI_CUSTOM))GetDlgItemTextW(h,UI_ID,v->id,32);else wcopy(v->id,32,L"0");GetDlgItemTextW(h,UI_FALLBACK,v->fallback,256);GetDlgItemTextW(h,UI_PATH,v->songrec,1024);
    v->enabled=uigetcheck(h,UI_ENABLED);v->artwork=uigetcheck(h,UI_ARTWORK);v->paused=uigetcheck(h,UI_PAUSED);v->progress=uigetcheck(h,UI_PROGRESS);p=uiselection(h,UI_PROVIDER);v->provider=p==1?PROVIDER_SONGREC:p==2?PROVIDER_BOTH:p==3?PROVIDER_CATALOG:PROVIDER_MB;v->fingerprint=v->provider==PROVIDER_SONGREC||v->provider==PROVIDER_BOTH;v->persistent=uigetcheck(h,UI_CACHE);v->log=uigetcheck(h,UI_LOG);
    v->show_filedata=uigetcheck(h,UI_FILEDETAILS);v->show_format=uigetcheck(h,UI_FORMAT);v->show_rate=uigetcheck(h,UI_RATE);v->show_bitrate=uigetcheck(h,UI_BITRATE);v->show_channels=uigetcheck(h,UI_CHANNELS);v->show_pause_label=uigetcheck(h,UI_PAUSELABEL);GetDlgItemTextW(h,UI_SEPARATOR,v->separator,25);
    v->display=uiselection(h,UI_STATUS)==1?0:2;p=uiselection(h,UI_PAUSEMODE);v->pausemode=p==0?PAUSE_HIDE:p==1?PAUSE_ELAPSED:PAUSE_PROGRESS;
}
static void uibrowse(HWND h){OPENFILENAMEW of;wchar_t file[1024];zero(&of,sizeof(of));file[0]=0;GetDlgItemTextW(h,UI_PATH,file,1024);of.lStructSize=sizeof(of);of.hwndOwner=h;of.lpstrFilter=L"Applications (*.exe)\0*.exe\0All files (*.*)\0*.*\0";of.lpstrFile=file;of.nMaxFile=1024;of.lpstrTitle=L"Select SongRec executable";of.Flags=0x00081808u; /* EXPLORER | FILEMUSTEXIST | PATHMUSTEXIST | NOCHANGEDIR */
    if(GetOpenFileNameW(&of))SetDlgItemTextW(h,UI_PATH,file);
}
static INT_PTR CALLBACK settingsproc(HWND h,UINT message,WPARAM wp,LPARAM lp){(void)lp;if(message==0x0110){uiload(h);return 1;} /* WM_INITDIALOG */
    if(message==0x0010){EndDialog(h,UI_CANCEL);return 1;} /* WM_CLOSE */
    if(message==0x0111){int id=(int)(wp&0xffff);if(id==UI_CANCEL){EndDialog(h,UI_CANCEL);return 1;}if(id==UI_CUSTOM){if(!uigetcheck(h,UI_CUSTOM))SetDlgItemTextW(h,UI_ID,L"");uidependencies(h);return 1;}if(id==UI_PAUSED||id==UI_PROVIDER||id==UI_FILEDETAILS){uidependencies(h);return 1;}if(id==UI_BROWSE){uibrowse(h);return 1;}if(id==UI_IMPORT){uiimport(h);return 1;}if(id==UI_OK){DialogValues v;int bad;uicollect(h,&v);bad=validatevalues(&v);if(bad){MessageBoxW(h,bad==UI_ID?L"Enter a valid Discord Application ID, or 0.":bad==UI_SEPARATOR?L"Use a separator without quotes or control characters.":L"Fallback image is too long.",L"Winamp Music Presence",0x30);SetFocus(GetDlgItem(h,bad));return 1;}if(!savevalues(h,&v)){MessageBoxW(h,L"Unable to save the INI in Local AppData. Check file and folder permissions.",L"Winamp Music Presence",0x10);return 1;}return 1;}}
    return 0;
}
static void config(void){static int open;static DialogTemplate d;HWND owner;if(open)return;open=1;owner=GetActiveWindow();if(!owner)owner=plugin.hwndParent;dialogtemplate(&d);if(d.bad||d.count!=UI_COUNT||DialogBoxIndirectParamW(plugin.hDllInstance,(const DLGTEMPLATE*)d.words,owner,settingsproc,0)==-1)MessageBoxW(owner,L"Unable to open the configuration dialog.",L"Winamp Music Presence",0x10);open=0;}
