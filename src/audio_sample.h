/* Optional local PCM extraction for SongRec retries. Windows Media Foundation
   is loaded only on demand from System32, not a new recognition provider.
   Source reader and COM ABI: Microsoft Learn, "Using the Source Reader to
   Process Media Data" and "Tutorial: Decoding Audio". No source file writes. */
#define SAMPLE_SECONDS 18u
static int samplewindow(int duration,int percent,unsigned *start){
    if(duration<45||duration>86400||(percent!=20&&percent!=80))return 0;
    unsigned center=(unsigned)duration*(unsigned)percent/100;
    *start=center>SAMPLE_SECONDS/2?center-SAMPLE_SECONDS/2:0;
    if(*start+SAMPLE_SECONDS>(unsigned)duration)*start=(unsigned)duration-SAMPLE_SECONDS;
    return 1;
}
static void wavheader(unsigned char *h,DWORD rate,DWORD bytes){
    zero(h,44);cp(h,"RIFF",4);put32(h+4,36+bytes);cp(h+8,"WAVEfmt ",8);put32(h+16,16);h[20]=1;h[22]=1;put32(h+24,rate);put32(h+28,rate*2);h[32]=2;h[34]=16;cp(h+36,"data",4);put32(h+40,bytes);
}
/* Downmix 16-bit interleaved frames in place to mono. No unaligned reads. */
static DWORD samplemono(unsigned char*b,DWORD n,DWORD channels,DWORD maxbytes){
    if(!channels||channels>8)return 0;
    DWORD frames=n/(channels*2);if(frames>maxbytes/2)frames=maxbytes/2;
    for(DWORD f=0;f<frames;f++){
        int sum=0;for(DWORD c=0;c<channels;c++){DWORD at=(f*channels+c)*2;unsigned x=b[at]|((unsigned)b[at+1]<<8);sum+=x>=32768?(int)x-65536:(int)x;}
        unsigned y=(unsigned)(sum/(int)channels);b[f*2]=(unsigned char)y;b[f*2+1]=(unsigned char)(y>>8);
    }return frames*2;
}
#if defined(HOST_TEST)
/* Portable tests exercise the retry scheduler via injected sample callbacks.
   Windows decoder itself is not executed in the host harness. */
static int localsample(const Track*t,int percent,wchar_t*out){(void)t;(void)percent;out[0]=0;return 0;}
#else
typedef struct {uint32_t a;uint16_t b,c;unsigned char d[8];} MfGuid;
typedef struct {uint16_t vt,r1,r2,r3;int64_t value;} MfVariant;
static const MfGuid mfnull={0},mfmajor={0x48eba18e,0xf8c9,0x4687,{0xbf,0x11,0x0a,0x74,0xc9,0xf9,0x6a,0x8f}},mfsub={0xf7e34c9a,0x42e8,0x4714,{0xb7,0x4b,0xcb,0x29,0xd7,0x2c,0x35,0xe5}},mfaudio={0x73647561,0,0x0010,{0x80,0,0,0xaa,0,0x38,0x9b,0x71}},mfpcm={1,0,0x0010,{0x80,0,0,0xaa,0,0x38,0x9b,0x71}},mfrate={0x5faeeae7,0x0290,0x4c31,{0x9e,0x8a,0xc5,0x34,0xf6,0x8d,0x9d,0xba}},mfchannels={0x37e48bf5,0x645e,0x4c5b,{0x89,0xde,0xad,0xa9,0xe2,0x9b,0x69,0x6a}},mfbits={0xf2deb57f,0x40fa,0x4764,{0xaa,0x33,0xed,0x4f,0x2d,0x1f,0xf6,0x69}};
#define MF_AUDIO 0xfffffffdu
#define MF_ALL 0xfffffffeu
#define MF_FN(o,i,type) ((type)(*(void***)(o))[i])
typedef int32_t (WINAPI *MfStart)(DWORD,DWORD);
typedef int32_t (WINAPI *MfStop)(void);
typedef int32_t (WINAPI *MfCoInit)(void*,DWORD);
typedef void (WINAPI *MfCoEnd)(void);
typedef int32_t (WINAPI *MfOpen)(LPCWSTR,void*,void**);
typedef int32_t (WINAPI *MfMake)(void**);
typedef uint32_t (WINAPI *MfRelease)(void*);
typedef int32_t (WINAPI *MfSelect)(void*,DWORD,BOOL);
typedef int32_t (WINAPI *MfSetGuid)(void*,const MfGuid*,const MfGuid*);
typedef int32_t (WINAPI *MfSetUInt)(void*,const MfGuid*,DWORD);
typedef int32_t (WINAPI *MfGetUInt)(void*,const MfGuid*,DWORD*);
typedef int32_t (WINAPI *MfGetGuid)(void*,const MfGuid*,MfGuid*);
typedef int32_t (WINAPI *MfSetType)(void*,DWORD,DWORD*,void*);
typedef int32_t (WINAPI *MfGetType)(void*,DWORD,void**);
typedef int32_t (WINAPI *MfSeek)(void*,const MfGuid*,const MfVariant*);
typedef int32_t (WINAPI *MfRead)(void*,DWORD,DWORD,DWORD*,DWORD*,int64_t*,void**);
typedef int32_t (WINAPI *MfBuffer)(void*,void**);
typedef int32_t (WINAPI *MfLock)(void*,unsigned char**,DWORD*,DWORD*);
typedef int32_t (WINAPI *MfUnlock)(void*);
static void mfrelease(void**o){if(*o){MF_FN(*o,2,MfRelease)(*o);*o=0;}}
static int mfguidsame(const MfGuid*a,const MfGuid*b){const unsigned char*x=(const unsigned char*)a,*y=(const unsigned char*)b;for(unsigned i=0;i<16;i++)if(x[i]!=y[i])return 0;return 1;}
static int samplewrite(HANDLE f,const void*b,DWORD n){DWORD w=0;return WriteFile(f,b,n,&w,0)&&w==n;}
static int localsample(const Track*t,int percent,wchar_t*out){
    unsigned start;DWORD rate=0,channels=0,bits=0,total=0,target=0,clock=GetTickCount();int ok=0,co=0,mf=0;HANDLE file=INVALID_HANDLE_VALUE;HINSTANCE ole=0,plat=0,readerlib=0;
    void *reader=0,*type=0,*actual=0,*sample=0,*buffer=0;MfCoEnd coend=0;MfStop mfstop=0;MfGuid subtype;MfVariant pos={0};unsigned char header[44];wchar_t dir[1024],tmp[260];size_t n=0;
    out[0]=0;if(!samplewindow(t->duration,percent,&start)||fpcancelled()||!localfilepath(t->file))return 0;
    ole=LoadLibraryExW(L"ole32.dll",0,0x800);plat=LoadLibraryExW(L"mfplat.dll",0,0x800);readerlib=LoadLibraryExW(L"mfreadwrite.dll",0,0x800);
    if(!ole||!plat||!readerlib)goto end;
    MfCoInit coinit=(MfCoInit)GetProcAddress(ole,"CoInitializeEx");coend=(MfCoEnd)GetProcAddress(ole,"CoUninitialize");MfStart mfstart=(MfStart)GetProcAddress(plat,"MFStartup");mfstop=(MfStop)GetProcAddress(plat,"MFShutdown");MfMake make=(MfMake)GetProcAddress(plat,"MFCreateMediaType");MfOpen open=(MfOpen)GetProcAddress(readerlib,"MFCreateSourceReaderFromURL");
    if(!coinit||!coend||!mfstart||!mfstop||!make||!open||coinit(0,0)<0)goto end;co=1;
    if(mfstart(0x00020070,0)<0)goto end;mf=1;
    if(open(t->file,0,&reader)<0||!reader||MF_FN(reader,4,MfSelect)(reader,MF_ALL,0)<0||MF_FN(reader,4,MfSelect)(reader,MF_AUDIO,1)<0||make(&type)<0||!type)goto end;
    if(MF_FN(type,24,MfSetGuid)(type,&mfmajor,&mfaudio)<0||MF_FN(type,24,MfSetGuid)(type,&mfsub,&mfpcm)<0||MF_FN(type,21,MfSetUInt)(type,&mfbits,16)<0||MF_FN(reader,7,MfSetType)(reader,MF_AUDIO,0,type)<0||MF_FN(reader,6,MfGetType)(reader,MF_AUDIO,&actual)<0||!actual)goto end;
    if(MF_FN(actual,10,MfGetGuid)(actual,&mfsub,&subtype)<0||!mfguidsame(&subtype,&mfpcm)||MF_FN(actual,7,MfGetUInt)(actual,&mfrate,&rate)<0||MF_FN(actual,7,MfGetUInt)(actual,&mfchannels,&channels)<0||MF_FN(actual,7,MfGetUInt)(actual,&mfbits,&bits)<0||bits!=16||rate<8000||rate>192000||!channels||channels>8)goto end;
    pos.vt=20;pos.value=(int64_t)start*10000000LL;if(MF_FN(reader,8,MfSeek)(reader,&mfnull,&pos)<0)goto end;
    wcopy(dir,1024,settingsfile());while(dir[n])n++;while(n&&dir[n-1]!=L'\\')n--;if(!n||n>247)goto end;dir[n]=0;
    if(!GetTempFileNameW(dir,L"wmp",0,tmp))goto end;
    wcopy(out,260,tmp);n=0;while(out[n])n++;if(n<4){DeleteFileW(tmp);out[0]=0;goto end;}wcopy(out+n-4,4+1,L".wav");
    if(!MoveFileExW(tmp,out,0)){DeleteFileW(tmp);out[0]=0;goto end;} /* do not replace an existing WAV */
    file=CreateFileW(out,GENERIC_WRITE,0,0,OPEN_EXISTING,0x100,0);if(file==INVALID_HANDLE_VALUE)goto end;
    wavheader(header,rate,0);if(!samplewrite(file,header,44))goto end;
    target=rate*2*SAMPLE_SECONDS;
    for(unsigned tries=0;total<target&&tries<8192&&!fpcancelled()&&(DWORD)(GetTickCount()-clock)<12000;tries++){
        DWORD flags=0,nbytes=0;int64_t stamp=0;unsigned char *pcm=0;
        if(MF_FN(reader,9,MfRead)(reader,MF_AUDIO,0,0,&flags,&stamp,&sample)<0||(flags&(1|0x20)))goto end;
        if(sample){if(MF_FN(sample,41,MfBuffer)(sample,&buffer)<0||!buffer||MF_FN(buffer,3,MfLock)(buffer,&pcm,0,&nbytes)<0)goto end;
            /* Skip samples preceding the requested seek position. */
            if(stamp>=pos.value-10000000LL&&pcm){DWORD bytes=samplemono(pcm,nbytes,channels,target-total);if(bytes&&!samplewrite(file,pcm,bytes)){MF_FN(buffer,4,MfUnlock)(buffer);goto end;}total+=bytes;}
            MF_FN(buffer,4,MfUnlock)(buffer);mfrelease(&buffer);mfrelease(&sample);
        }
        if(flags&2)break;
    }
    if(total<rate*2*12||fpcancelled())goto end;
    wavheader(header,rate,total);if(SetFilePointer(file,0,0,0)==0xffffffffu||!samplewrite(file,header,44)||!FlushFileBuffers(file))goto end;
    ok=1;
end:
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);mfrelease(&buffer);mfrelease(&sample);mfrelease(&actual);mfrelease(&type);mfrelease(&reader);
    if(mf)mfstop();if(co)coend();if(readerlib)FreeLibrary(readerlib);if(plat)FreeLibrary(plat);if(ole)FreeLibrary(ole);
    if(!ok&&out[0]){DeleteFileW(out);out[0]=0;}return ok;
}
#endif
