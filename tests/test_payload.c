/* Portable unit harness: compiles the real plugin logic, discards unneeded Win32 paths. */
#define HOST_TEST 1
#define MINI_WIN32 1
#define __declspec(x)
#define __stdcall
#include "../src/plugin.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int WideCharToMultiByte(UINT page,DWORD flags,LPCWSTR w,int count,char*out,int cap,const char*def,BOOL*used){int n=0;(void)page;(void)flags;(void)count;(void)def;(void)used;while(*w&&n+1<cap){unsigned x=*w++;if(x<128)out[n++]=(char)x;else if(x<2048&&n+2<cap){out[n++]=(char)(0xc0|(x>>6));out[n++]=(char)(0x80|(x&63));}else if(n+3<cap){out[n++]=(char)(0xe0|(x>>12));out[n++]=(char)(0x80|((x>>6)&63));out[n++]=(char)(0x80|(x&63));}else return 0;}out[n]=0;return n+1;}
DWORD GetCurrentProcessId(void){return 1234;}
void GetSystemTimeAsFileTime(FILETIME*f){uint64_t v=116444736000000000ULL+1700000000123ULL*10000ULL;f->dwLowDateTime=(DWORD)v;f->dwHighDateTime=(DWORD)(v>>32);}
int main(void){
 char b[4096],enc[128],id[64]; Track t={0};Settings s={0};
 assert(unixms()==1700000000123ULL);
 assert(validid("123456789012345678"));assert(!validid("0"));assert(!validid("123456789012345abc"));
 assert(validmbid("12345678-1234-1234-1234-123456789abc"));assert(!validmbid("12345678-1234-1234-1234-123456789abz"));
 t.status=1;t.position=83000;t.duration=369;copy(t.title,N,"Get \"Lucky\" \\ 夜");copy(t.artist,N,"Daft Punk");copy(t.album,N,"Random Access Memories");s.progress=1;s.display=2;t.rate=44100;t.bitrate=320;t.channels=2;copy(t.format,16,"MP3");
 build(b,sizeof(b),&t,&s,"https://example.com/art.jpg",(PresenceTiming){1,1700000000123ULL,t.duration>0?1700000000123ULL+(uint64_t)t.duration*1000:0,0});puts(b);
 t.status=3;t.tick=1000;assert(playbackstart(&t,1500,1700000083123ULL)==1700000000123ULL);assert(playbackstart(&t,9500,1700000091123ULL)==1700000008123ULL);build(b,sizeof(b),&t,&s,"",(PresenceTiming){1,1700000000123ULL,1700000369123ULL,1});puts(b);
 build(b,sizeof(b),&t,&s,"",(PresenceTiming){0});puts(b);
 t.status=1;t.duration=-1;build(b,sizeof(b),&t,&s,"",(PresenceTiming){1,1700000000123ULL,t.duration>0?1700000000123ULL+(uint64_t)t.duration*1000:0,0});puts(b);
 memset(t.title,'a',127);memcpy(t.title+127,"夜",4);build(b,sizeof(b),&t,&s,"",(PresenceTiming){1,0,0,0});puts(b);
 Json j={enc,sizeof(enc),0,0};enc[0]=0;urlenc(&j,"A & 夜");assert(!strcmp(enc,"A%20%26%20%E5%A4%9C"));
 const char *o="{\"id\":\"12345678-1234-1234-1234-123456789abc\",\"artist-credit\":[{\"id\":\"wrong\"}],\"score\":100}";
 assert(getstring(field(o,objectend(o),"id"),id,sizeof(id)));assert(validmbid(id));assert(starts(field(o,objectend(o),"score"),"100"));
 unsigned char bytes[4];put32(bytes,0xdeadbeefU);assert(get32(bytes)==0xdeadbeefU);
 assert(scoreok("85")&&scoreok("100")&&!scoreok("84")&&!scoreok("101"));
 const char *fixture="{\"images\":[{\"front\":true,\"thumbnails\":{\"500\":\"https://example.com/cover.jpg\"}}]}";
 const char *arr=field(fixture,objectend(fixture),"images");assert(arr&&*arr=='[');const char *obj=skipws(arr+1);const char *thumb=field(obj,objectend(obj),"thumbnails");char coverurl[128];assert(getstring(field(thumb,objectend(thumb),"500"),coverurl,sizeof(coverurl)));assert(publicart(coverurl));assert(!publicart("file:///local.jpg"));
 const char *dz="{\"data\":[{\"title\":\"Wrong\",\"artist\":{\"name\":\"Nicolae Guta\"},\"album\":{\"cover_big\":\"https://example.com/wrong.jpg\"}},{\"title\":\"Noi bem spargem\",\"artist\":{\"name\":\"Nicolae Gu\\u021b\\u0103\"},\"album\":{\"cover_big\":\"https://example.com/right.jpg\"}}]}";
 char artout[1024],artist[N],title[N];assert(deezerparse(dz,"Nicolae Guta","Noi bem spargem",artout));assert(!strcmp(artout,"https://example.com/right.jpg"));assert(!deezerparse(dz,"Unrelated","Noi bem spargem",artout));
 memset(&t,0,sizeof(t));copy(t.title,N,"Nicolae Guta - Noi bem spargem");searchtags(&t,artist,title);assert(!strcmp(artist,"Nicolae Guta")&&!strcmp(title,"Noi bem spargem"));
 assert(getstring("\"\\u021b\\u0103\\ud83d\\ude00\"",id,sizeof(id)));assert(!strcmp(id,"ță😀"));
 t.status=3;t.position=164000;t.duration=178;s.display=0;build(b,sizeof(b),&t,&s,"",(PresenceTiming){1,1700000000123ULL,1700000178123ULL,1});puts(b);t.duration=-1;assert(!playbackstart(&t,10000,1700000164123ULL));t.status=1;t.tick=1000;assert(playbackstart(&t,1500,1700000164623ULL)==1700000000123ULL);
 /* Metadata cleanup, keycap/ZWJ/flags, meaningful mix suffix, non-Latin titles. */
 memset(&t,0,sizeof(t));copy(t.title,N,"🔥 Nicolae Guță – Noi bem spargem 🍷 (Official Video) ✨");cleantrack(&t);assert(!strcmp(t.artist,"Nicolae Guță"));assert(!strcmp(t.title,"Noi bem spargem"));
 memset(&t,0,sizeof(t));copy(t.artist,N,"Daft Punk");copy(t.title,N,"Daft Punk — Get Lucky (Radio Edit) 🎧");cleantrack(&t);assert(!strcmp(t.title,"Get Lucky (Radio Edit)"));assert(!strcmp(t.artist,"Daft Punk"));
 cleantext(title,N,"🎵  夜の歌 👩‍🎤 🇷🇴 1️⃣  ");assert(!strcmp(title,"夜の歌"));assert(matchname("夜の歌","夜の歌",0));assert(!matchname("夜の歌","別の歌",0));
 memset(&t,0,sizeof(t));copy(t.title,N,"Lean On");wcopy(t.file,2048,L"C:\\Music\\Major Lazer - Lean On.mp3");cleantrack(&t);assert(!strcmp(t.artist,"Major Lazer"));assert(!strcmp(t.title,"Lean On"));
 memset(&t,0,sizeof(t));copy(t.title,N,"Major Lazer - Lean On.mp3");wcopy(t.file,2048,L"C:\\Music\\Major Lazer - Lean On.mp3");cleantrack(&t);assert(!strcmp(t.artist,"Major Lazer"));assert(!strcmp(t.title,"Lean On"));
 memset(&t,0,sizeof(t));copy(t.artist,N,"Different Artist");copy(t.title,N,"Title - Subtitle");cleantrack(&t);assert(!strcmp(t.title,"Title - Subtitle"));
 {char key[2700],key2[2700];makekey(&t,key,sizeof(key));copy(t.title,N,"Another Song");makekey(&t,key2,sizeof(key2));assert(!eq(key,key2));assert(!cacheget(key,100,artout));cacheput(key,"https://example.com/cover.jpg",100);assert(cacheget(key,200,artout));assert(!strcmp(artout,"https://example.com/cover.jpg"));assert(!cacheget(key2,200,artout));assert(!cacheget(key,100+CACHE_TTL,artout));cacheput(key2,"file:///local.jpg",300);assert(!cacheget(key2,300,artout));}
 {Provider p={0};assert(providerok(&p,100));providerresult(&p,100,429,0);assert(!providerok(&p,101));assert(providerok(&p,30100));providerresult(&p,30100,503,0);assert(!providerok(&p,60100));assert(providerok(&p,90100));providerresult(&p,90100,200,1);assert(providerok(&p,90101));assert(retrydelay(0)==30000&&retrydelay(30000)==60000&&retrydelay(240000)==300000);}
 /* YouTube-style titles: repeated prefixes, no separator, catalog credit resolution. */
 memset(&t,0,sizeof(t));copy(t.title,N,"5GANG - 5GANG - SINGURI ACASA(Official Video)");cleantrack(&t);assert(eq(t.artist,"5GANG")&&eq(t.title,"SINGURI ACASA"));
 memset(&t,0,sizeof(t));copy(t.title,N,"David Guetta - Hey Mama (Official Video) ft Nicki Minaj, Bebe Rexha");cleantrack(&t);assert(eq(t.artist,"David Guetta")&&eq(t.title,"Hey Mama ft Nicki Minaj, Bebe Rexha"));
 memset(&t,0,sizeof(t));copy(t.title,N,"Don Omar × Tego Calderon Bandolero");cleantrack(&t);assert(!t.artist[0]);
 {const char*mb="{\"recordings\":[{\"title\":\"Bandolero\",\"artist-credit\":[{\"name\":\"Wrong Artist\"}]},{\"title\":\"Bandolero\",\"artist-credit\":[{\"name\":\"Don Omar\",\"joinphrase\":\" feat. \"},{\"name\":\"Tego Calderón\",\"joinphrase\":\"\"}]}]}";char q[6500];assert(mbcombined(mb,t.title,artist,title));assert(eq(artist,"Don Omar feat. Tego Calderón")&&eq(title,"Bandolero"));assert(!mbcombined(mb,"Don Omar Unrelated Song",artist,title));assert(combinedmatch("Don Omar Tego Calderon Bandolero","Don Omar & Tego Calderón","Bandolero"));combinedquery(t.title,q,sizeof(q));assert(find(q,"(recording:\"Don\" OR artist:\"Don\")")&&find(q,"recording:\"Bandolero\"")&&!find(q,"×"));}
 memset(&t,0,sizeof(t));copy(t.title,N,"Nicolae Guta Noi bem spargem");assert(deezercombined(dz,&t,artout));assert(eq(t.artist,"Nicolae Guță")&&eq(t.title,"Noi bem spargem"));
 {char key[2700];Track orig={0};copy(orig.title,N,"Nicolae Guta Noi bem spargem");makekey(&orig,key,sizeof(key));cacheput(key,artout,1000);cachemeta(key,&t,1);assert(cacheget(key,1100,artout));cachemeta(key,&orig,0);assert(eq(orig.title,"Noi bem spargem")&&eq(orig.artist,"Nicolae Guță"));}
 /* Title-only guessing removed: exact title and duration do not establish an artist. */
 memset(&t,0,sizeof(t));copy(t.title,N,"Macho Man");t.duration=175;
 {char k1[2700],k2[2700];
 const char *mb="{\"recordings\":[{\"title\":\"Macho Man\",\"length\":175000,\"artist-credit\":[{\"name\":\"Fixture Artist\"}]},{\"title\":\"Man\",\"artist-credit\":[{\"name\":\"Macho\"}]}]}";
 const char *dzonly="{\"data\":[{\"title\":\"Man\",\"artist\":{\"name\":\"Macho\"},\"album\":{\"cover_big\":\"https://example.com/wrong.jpg\"}},{\"title\":\"Macho Man\",\"duration\":175,\"artist\":{\"name\":\"Fixture Artist\"}}]}";
 assert(!mbcombined(mb,t.title,artist,title));artout[0]=0;assert(!deezercombined(dzonly,&t,artout));assert(!t.artist[0]&&eq(t.title,"Macho Man")&&!artout[0]);
 assert(!combinedmatch("Macho Man","Fixture Artist","Macho Man"));
 makekey(&t,k1,sizeof(k1));t.duration=176;makekey(&t,k2,sizeof(k2));assert(!eq(k1,k2));
 t.duration=175;wcopy(t.file,2048,L"other.mp3");makekey(&t,k2,sizeof(k2));assert(!eq(k1,k2));}
 t.status=1;s.display=2;build(b,sizeof(b),&t,&s,"",(PresenceTiming){1,1700000000123ULL,t.duration>0?1700000000123ULL+(uint64_t)t.duration*1000:0,0});puts(b);
 /* Display settings must change the actual payload, independently of timing. */
 {Track a={0};Settings v={0},before={0};char info[512];a.status=3;a.duration=180;a.position=1000;a.rate=44100;a.bitrate=320;a.channels=2;copy(a.format,16,"MP3");copy(a.title,N,"Title");copy(a.artist,N,"Artist");v.paused=v.progress=1;copy(v.separator,sizeof(v.separator)," / ");tech(&a,&v,info,sizeof(info));assert(eq(info,"MP3 / 44.1 kHz / 320 kbps / Stereo"));
 v.hide_format=1;tech(&a,&v,info,sizeof(info));assert(eq(info,"44.1 kHz / 320 kbps / Stereo"));v.hide_rate=1;tech(&a,&v,info,sizeof(info));assert(eq(info,"320 kbps / Stereo"));v.hide_bitrate=1;tech(&a,&v,info,sizeof(info));assert(eq(info,"Stereo"));v.hide_channels=1;tech(&a,&v,info,sizeof(info));assert(!info[0]);v.hide_channels=0;v.hide_filedata=1;tech(&a,&v,info,sizeof(info));assert(!info[0]);v.hide_filedata=0;v.hide_pause_label=1;build(b,sizeof(b),&a,&v,"",(PresenceTiming){1,1700000000000ULL,1700000180000ULL,1});assert(find(b,"by Artist / Stereo")&&!find(b,"Paused")&&find(b,"timestamps"));assert(presencemetadatachanged(&a,&a,&v,&before));v.hide_filedata=1;build(b,sizeof(b),&a,&v,"",(PresenceTiming){1,0,0,0});assert(find(b,"by Artist")&&!find(b,"Stereo"));}
 /* SongRec raw JSON response fixtures. */
 {char art[1024],k1[2800],k2[2800];Settings f={0};
 const char *one="{\"matches\":[{\"id\":\"123\"}],\"track\":{\"title\":\"Macho Man\",\"subtitle\":\"Fixture Artist\",\"images\":{\"coverart\":\"https://example.com/cover.jpg\"}}}";
 assert(shazammatch(one,&t,art)&&eq(t.title,"Macho Man")&&eq(t.artist,"Fixture Artist")&&eq(art,"https://example.com/cover.jpg"));
 assert(!shazammatch("{\"matches\":[],\"track\":{\"title\":\"X\",\"subtitle\":\"Y\"}}",&t,art));
 assert(!shazammatch("{\"matches\":[{}],\"track\":{\"title\":\"X\"}}",&t,art));
 assert(shazammatch("{\"matches\":[{}],\"track\":{\"title\":\"X\",\"subtitle\":\"Y\"}}",&t,art)&&!art[0]);
 assert(shazammatch("{\"matches\":[{}],\"track\":{\"title\":\"X\",\"subtitle\":\"Y\",\"images\":{\"coverart\":\"file:///abc\"}}}",&t,art)&&!art[0]);
 {SavedRecognition rec={0};FileIdentity id={1,2,3,4,5,6};rec.magic=0x34504d57u;rec.id=id;rec.saved=1000;copy(rec.artist,N,"Artist");copy(rec.title,N,"Title");assert(validrecord(&rec,&id,2000));assert(validrecordmode(&rec,&id,2000,PROVIDER_SONGREC));assert(!validrecordmode(&rec,&id,2000,PROVIDER_BOTH));rec.magic=recordmagic(PROVIDER_BOTH);assert(validrecordmode(&rec,&id,2000,PROVIDER_BOTH));assert(!validrecordmode(&rec,&id,2000,PROVIDER_SONGREC));rec.magic=0x33504d57u;assert(!validrecord(&rec,&id,2000));rec.magic=0x34504d57u;assert(!validrecord(&rec,&id,2592001000ULL));id.timelo++;assert(!validrecord(&rec,&id,2000));}
 memset(&t,0,sizeof(t));copy(t.title,N,"Same title");copy(t.artist,N,"Same artist");t.duration=175;wcopy(t.file,2048,L"C:\\Music\\a.mp3");lookupkey(&t,&f,k1,sizeof(k1));f.fingerprint=1;lookupkey(&t,&f,k2,sizeof(k2));assert(!eq(k1,k2));lookupkey(&t,&f,k1,sizeof(k1));wcopy(t.file,2048,L"C:\\Music\\b.mp3");lookupkey(&t,&f,k2,sizeof(k2));assert(!eq(k1,k2));}
 /* The fallback worker never waits more than two seconds for recognition. */
 assert(waitforfingerprint(1,0,0));assert(waitforfingerprint(1,0,1999));assert(!waitforfingerprint(1,0,2000));assert(!waitforfingerprint(1,1,0));assert(!waitforfingerprint(0,0,0));
 {char art[1024];assert(shazammatch("\xef\xbb\xbf{\"matches\":[{}],\"track\":{\"title\":\"X\",\"subtitle\":\"Y\"}}",&t,art));}
 return 0;
}
