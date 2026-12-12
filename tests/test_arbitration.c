/* Exercise the real artwork worker with a scripted clock and provider results.
   No actual network, Windows filesystem, or SongRec subprocess is involved. */
#define main unit_payload_main
#include "test_payload.c"
#undef main
static DWORD ticks;
static int stage,scenario,writes,netcalls,allowNetwork;
static char key[2800];
static const char*correct="https://example.com/correct.jpg";
static const char*wrong="https://example.com/wrong.jpg";
static const char*json="{\"data\":[{\"title\":\"Real Song\",\"artist\":{\"name\":\"Real Artist\"},\"album\":{\"cover_big\":\"https://example.com/correct.jpg\"}}]}";
static int jsonread,mbcalls,deezercalls,caacalls,groupcalls,httpstatus;
static const char* response;
static const char* mbjson="{\"recordings\":[{\"score\":100,\"title\":\"Real Song\",\"releases\":[{\"id\":\"12345678-1234-1234-1234-123456789abc\"}]}]}";
static const char* mbgroupjson="{\"recordings\":[{\"score\":100,\"title\":\"Real Song\",\"releases\":[{\"id\":\"12345678-1234-1234-1234-123456789abc\",\"release-group\":{\"id\":\"22345678-1234-1234-1234-123456789abc\"}}]}]}";
static const char* caajson="{\"images\":[{\"front\":true,\"thumbnails\":{\"500\":\"https://example.com/correct.jpg\"}}]}";
static FileIdentity identity;
DWORD GetTickCount(void){return ticks;}
DWORD GetLastError(void){return 0;}
DWORD GetTempPathW(DWORD n,wchar_t*out){(void)n;(void)out;assert(0);return 0;}
int MultiByteToWideChar(UINT page,DWORD flags,const char*in,int count,wchar_t*out,int cap){int n=0;(void)page;(void)flags;(void)count;while(*in&&n+1<cap)out[n++]=(unsigned char)*in++;out[n]=0;return n+1;}
DWORD GetFileAttributesW(LPCWSTR p){(void)p;return 0;}
UINT GetDriveTypeW(LPCWSTR p){(void)p;return 3;}
BOOL GetFileAttributesExW(LPCWSTR p,int level,void*v){WIN32_FILE_ATTRIBUTE_DATA*d=v;(void)p;(void)level;zero(d,sizeof(*d));d->nFileSizeLow=100;d->ftLastWriteTime.dwLowDateTime=123;return 1;}
DWORD GetEnvironmentVariableW(LPCWSTR p,wchar_t*out,DWORD n){(void)p;wcopy(out,n,L"C:\\User");return 7;}
BOOL CreateDirectoryW(LPCWSTR p,void*a){(void)p;(void)a;return 1;}
HANDLE CreateFileW(LPCWSTR p,DWORD access,DWORD share,void*sa,DWORD disposition,DWORD flags,HANDLE template){(void)p;(void)share;(void)sa;(void)flags;(void)template;assert(access==GENERIC_WRITE&&disposition==2);return (HANDLE)(uintptr_t)1;}
BOOL WriteFile(HANDLE h,const void*p,DWORD n,DWORD*got,void*a){const SavedRecognition*r=p;(void)h;(void)a;assert(n==sizeof(*r));assert(r->magic==(artsettings.provider==PROVIDER_BOTH?0x35504d57u:0x34504d57u));assert(validrecord(r,&identity,unixms()));assert(!eq(r->url,wrong));writes++;*got=n;return 1;}
BOOL CloseHandle(HANDLE h){(void)h;return 1;}
HINTERNET WinHttpOpen(LPCWSTR a,DWORD b,LPCWSTR c,LPCWSTR d,DWORD e){(void)a;(void)b;(void)c;(void)d;(void)e;netcalls++;return allowNetwork?(HINTERNET)(uintptr_t)1:0;}
BOOL WinHttpSetTimeouts(HINTERNET h,int a,int b,int c,int d){(void)h;(void)a;(void)b;(void)c;(void)d;return 1;}
HINTERNET WinHttpConnect(HINTERNET h,LPCWSTR host,WORD port,DWORD x){(void)h;(void)port;(void)x;if(weq(host,L"api.deezer.com")){deezercalls++;response=json;}else if(weq(host,L"musicbrainz.org")){mbcalls++;response=scenario==22?mbgroupjson:mbjson;}else{assert(weq(host,L"coverartarchive.org"));caacalls++;response=caajson;}return (HINTERNET)(uintptr_t)2;}
HINTERNET WinHttpOpenRequest(HINTERNET h,LPCWSTR a,LPCWSTR b,LPCWSTR c,LPCWSTR d,LPCWSTR*e,DWORD f){(void)h;(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;jsonread=0;httpstatus=200;if(scenario==22&&response==caajson){if(b[8]==L'-')groupcalls++;else httpstatus=404;}return (HINTERNET)(uintptr_t)3;}
BOOL WinHttpSetOption(HINTERNET h,DWORD a,void*b,DWORD c){(void)h;(void)a;(void)b;(void)c;return 1;}
BOOL WinHttpSendRequest(HINTERNET h,LPCWSTR a,DWORD b,void*c,DWORD d,DWORD e,ULONG_PTR f){(void)h;(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return 1;}
BOOL WinHttpReceiveResponse(HINTERNET h,void*a){(void)h;(void)a;return 1;}
BOOL WinHttpQueryHeaders(HINTERNET h,DWORD a,LPCWSTR b,void*c,DWORD*d,DWORD*e){(void)h;(void)a;(void)b;(void)d;(void)e;*(DWORD*)c=httpstatus;return 1;}
BOOL WinHttpReadData(HINTERNET h,void*b,DWORD n,DWORD*got){(void)h;if(jsonread){*got=0;return 1;}assert(n>=len(response));cp(b,response,len(response));*got=(DWORD)len(response);jsonread=1;return 1;}
BOOL WinHttpCloseHandle(HINTERNET h){(void)h;return 1;}
static void recognition(const char*artist,const char*title,const char*art,unsigned gen,int cached){fpresult=artrequest;copy(fpresult.artist,N,artist);copy(fpresult.title,N,title);copy(fpcover,sizeof(fpcover),art);fpcomplete=fpmatched=gen;fpcached=cached;fphasidentity=1;fpidentity=identity;}
static void expect(const char*a,const char*t,const char*url){assert(artcomplete==artgeneration);assert(eq(resultartist,a));assert(eq(resulttitle,t));assert(eq(resultart,url));}
void Sleep(DWORD n){ticks+=n;
    switch(scenario){
    case 0: /* live-like metadata result, then late contradictory fingerprint */
    case 1: /* agreeing late fingerprint must not replace good art */
    case 2: /* combined title resolved by catalog/cache, then conflict */
        if(ticks>=2200&&!stage){expect("Real Artist","Real Song",correct);stage=1;recognition(scenario==1?"Real Artist":"Wrong Artist",scenario==1?"Real Song":"Wrong Song",wrong,artgeneration,0);}
        else if(stage&&ticks>=2500){expect("Real Artist","Real Song",correct);assert(writes==(scenario==1));stopping=1;}break;
    case 3: /* early contradiction: metadata provider still runs */
        if(ticks>=2200){expect("Real Artist","Real Song",correct);assert(!writes);stopping=1;}break;
    case 4: /* title-only, compatible fingerprint supplies artist/art */
        if(ticks>=300){expect("Real Artist","Real Song",correct);assert(writes==1);stopping=1;}break;
    case 5: /* older generation result ignored even if it matches title */
        if(ticks>=2200){expect("Real Artist","Real Song",correct);assert(!writes);stopping=1;}break;
    case 6: /* disabled artwork, fingerprint still fills artist, no cover published */
        if(ticks>=300){expect("Real Artist","Real Song","");assert(writes==1);stopping=1;}break;
    case 7: /* recognition failure cannot block fallback */
        if(ticks>=300){expect("Real Artist","Real Song",correct);assert(!writes);stopping=1;}break;
    case 9: /* SongRec only: missing cover must never call catalog */
        if(ticks>=300){expect("Real Artist","Real Song", "");assert(!netcalls);stopping=1;}break;
    case 10: /* SongRec only: unsuccessful recognition must never use catalog cache */
        if(ticks>=300){expect("Real Artist","Real Song", "");assert(!netcalls);stopping=1;}break;
    case 11: /* MusicBrainz only ignores even a completed fingerprint result */
        if(ticks>=300){expect("Real Artist","Real Song",correct);assert(!netcalls&&!writes);stopping=1;}break;
    case 12: /* MusicBrainz-only makes real catalog calls, never Deezer. */
        if(ticks>=300){expect("Real Artist","Real Song",correct);assert(mbcalls==1&&caacalls==1&&!deezercalls);stopping=1;}break;
    case 13: /* Switch from catalog to SongRec while playing, rejecting old result. */
        if(!stage&&ticks>=300){expect("Real Artist","Real Song",correct);stage=1;artsettings.provider=PROVIDER_SONGREC;artgeneration++;fpcomplete=artgeneration;fpmatched=0;}
        else if(stage&&ticks>=600){expect("Real Artist","Real Song", "");assert(mbcalls==1&&caacalls==1&&!deezercalls);stopping=1;}break;
    case 14: /* Explicit Combined retains catalog fallback. */
        if(ticks>=300){expect("Real Artist","Real Song",correct);assert(deezercalls==1&&!mbcalls&&!caacalls);stopping=1;}break;
    case 15: /* SongRec-only waits beyond combined's grace period, then publishes cover. */
        if(!stage&&ticks>=2500){assert(!netcalls&&!artcomplete);stage=1;recognition("Real Artist","Real Song",correct,artgeneration,0);}
        else if(stage&&ticks>=2800){expect("Real Artist","Real Song",correct);assert(!netcalls);stopping=1;}break;
    case 16: /* Catalog mode restores Deezer even without fingerprint. */
        if(ticks>=300){expect("Real Artist","Real Song",correct);assert(deezercalls==1&&!mbcalls&&!caacalls);stopping=1;}break;
    case 17: /* Explicit SongRec-only trusts the recognized identity over tags. */
        if(ticks>=300){expect("Other Artist","Other Song",correct);assert(!netcalls);stopping=1;}break;
    case 18: /* Combined trusts SongRec even with differing file tags. */
        if(ticks>=300){expect("Other Artist","Other Song",correct);assert(!netcalls);stopping=1;}break;
    case 20: /* Combined waits for a slow SongRec and ignores cached catalog cover. */
        if(!stage&&ticks>=2500){assert(!netcalls&&!artcomplete);stage=1;recognition("Real Artist","Real Song",correct,artgeneration,0);}
        else if(stage&&ticks>=2800){expect("Real Artist","Real Song",correct);assert(!netcalls&&writes==1);stopping=1;}break;
    case 21: /* SongRec identity without artwork: catalog fallback uses corrected tags. */
        if(ticks>=300){expect("Real Artist","Real Song",correct);assert(deezercalls==1&&!writes);stopping=1;}break;
    case 22: /* A missing release cover can fall back to its release group. */
        if(ticks>=600){expect("Real Artist","Real Song",correct);assert(mbcalls==1&&caacalls==2&&groupcalls==1&&!deezercalls);stopping=1;}break;
    case 19: /* Missing artwork is never saved as a persistent successful cover. */
        if(ticks>=300){expect("Real Artist","Real Song","");assert(!netcalls&&!writes);stopping=1;}break;
    case 8: /* cached conflicting match also rejected */
        if(ticks>=300){expect("Real Artist","Real Song",correct);assert(!writes);stopping=1;}break;
    }
    assert(ticks<5000);
}
static void runscenario(int which){Track resolved;
    scenario=which;stage=writes=netcalls=mbcalls=deezercalls=caacalls=groupcalls=0;ticks=0;allowNetwork=which==0||which>=12;stopping=0;zero(cache,sizeof(cache));zero(providers,sizeof(providers));zero(&artrequest,sizeof(artrequest));zero(&artsettings,sizeof(artsettings));artcomplete=0;fpcomplete=fpmatched=0;fphasidentity=fpcached=0;resultart[0]=resultartist[0]=resulttitle[0]=0;
    artgeneration=(unsigned)which+1;artrequest.status=1;artrequest.duration=175;wcopy(artrequest.file,2048,L"C:\\Music\\test.mp3");copy(artrequest.title,N,which==2?"Real Artist Real Song":"Real Song");if(which!=2&&which!=4&&which!=6)copy(artrequest.artist,N,"Real Artist");artsettings.enabled=artsettings.fingerprint=artsettings.persistent=1;artsettings.artwork=which!=6;assert(fileidentity(artrequest.file,&identity));
    if(which>=9){artsettings.provider=(which==14||which==18||which==20||which==21)?PROVIDER_BOTH:which==16?PROVIDER_CATALOG:(which>=11&&which<=13)||which==22?PROVIDER_MB:PROVIDER_SONGREC;artsettings.persistent=0;}
    if(which!=0&&which!=4&&which!=6&&which<12){makekey(&artrequest,key,sizeof(key));resolved=artrequest;copy(resolved.artist,N,"Real Artist");copy(resolved.title,N,"Real Song");cacheput(key,correct,0);cachemeta(key,&resolved,1);}
    if(which==3||which==8)recognition("Wrong Artist","Wrong Song",wrong,artgeneration,which==8);
    if(which==4||which==6)recognition("Real Artist","Real Song",correct,artgeneration,0);
    if(which==5)recognition("Real Artist","Real Song",wrong,artgeneration-1,0);
    if(which==7||which==10||which==14)fpcomplete=artgeneration;
    if(which==19){artsettings.persistent=1;recognition("Real Artist","Real Song","",artgeneration,0);}
    if(which==17||which==18)recognition("Other Artist","Other Song",correct,artgeneration,0);
    if(which==20){artsettings.persistent=1;providerkey(&artrequest,&artsettings,key,sizeof(key));cacheput(key,wrong,0);}
    if(which==21){artsettings.persistent=1;copy(artrequest.artist,N,"Incorrect Artist");copy(artrequest.title,N,"Incorrect Title");recognition("Real Artist","Real Song","",artgeneration,0);}
    if(which==9)recognition("Real Artist","Real Song","",artgeneration,0);
    if(which==11){recognition("Wrong Artist","Wrong Song",wrong,artgeneration,0);providerkey(&artrequest,&artsettings,key,sizeof(key));cacheput(key,correct,0);}
    assert(artloop(0)==0&&stopping);assert(netcalls==(which==22?3:which==12||which==13?2:which==0||which==14||which==16||which==21?1:0));
}
int main(void){Track known={0},candidate={0};Settings s={0};int i;
    copy(known.artist,N,"Nicolae Guta");copy(known.title,N,"Real Song");copy(candidate.artist,N,"Nicolae Guță");copy(candidate.title,N,"Real Song");assert(fingerprintcompatible(&known,&candidate));s.artwork=1;assert(fingerprintkeepcover(&known,&candidate,&s,correct));assert(!fingerprintkeepcover(&known,&candidate,&s,""));copy(s.fallback,sizeof(s.fallback),correct);assert(!fingerprintkeepcover(&known,&candidate,&s,correct));
    copy(candidate.title,N,"Other Song");assert(!fingerprintcompatible(&known,&candidate));copy(candidate.title,N,"Real Song");copy(candidate.artist,N,"Wrong Artist");assert(!fingerprintcompatible(&known,&candidate));
    known.artist[0]=0;copy(known.title,N,"Real Song");assert(fingerprintcompatible(&known,&candidate));copy(candidate.title,N,"Other Song");assert(!fingerprintcompatible(&known,&candidate));copy(known.title,N,"123456");assert(fingerprintcompatible(&known,&candidate));copy(known.title,N,"Wrong Artist Other Song");assert(fingerprintcompatible(&known,&candidate));
    copy(known.artist,N,"Wrong Artist");copy(known.title,N,"1979");assert(!fingerprintcompatible(&known,&candidate));
    assert(parseprovider(L"MUSICBRAINZ")==PROVIDER_MB&&parseprovider(L"songrec")==PROVIDER_SONGREC&&parseprovider(L"combined")==PROVIDER_BOTH&&parseprovider(L"bad")==PROVIDER_LEGACY);
    s.provider=PROVIDER_MB;assert(!usesfingerprint(&s)&&usescatalog(&s));s.provider=PROVIDER_SONGREC;assert(usesfingerprint(&s)&&!usescatalog(&s));s.provider=PROVIDER_BOTH;assert(usesfingerprint(&s)&&usescatalog(&s));
    {wchar_t a[1024],b[1024],c[1024];FileIdentity id={0};char ka[2800],kb[2800];assert(cachepath(&id,a,PROVIDER_SONGREC)&&cachepath(&id,b,PROVIDER_BOTH)&&cachepath(&id,c,PROVIDER_LEGACY));assert(!weq(a,b)&&!weq(a,c)&&!weq(b,c));s.provider=PROVIDER_MB;providerkey(&known,&s,ka,sizeof(ka));s.provider=PROVIDER_BOTH;providerkey(&known,&s,kb,sizeof(kb));assert(!eq(ka,kb));}
    assert(parseprovider(L"catalog")==PROVIDER_CATALOG);s.provider=PROVIDER_CATALOG;assert(!usesfingerprint(&s)&&usescatalog(&s));
    for(i=0;i<23;i++)runscenario(i);
    puts("PASS: real artwork worker, 23 scripted provider/cache sequences; legacy conflict handling retained; explicit Combined prioritizes SongRec even with differing tags or stale artwork, waits for slow recognition, falls back on missing art; MusicBrainz release-group fallback; combined metadata, title-only recognition, obsolete generation, disabled artwork, failed recognition and cached conflict; cache writes only after acceptance; provider isolation and no catalog calls in SongRec-only mode.");return 0;
}
