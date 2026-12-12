#!/usr/bin/env python3
"""Build a 32-bit Windows DLL using Clang/LLD and GNU objdump, no Windows SDK.
The minimal Win32 declarations live in src/winmini.h. LLD's generated import
libraries retain x86 stdcall decorations in the PE import names; normalize only
those import-name records to the real Windows API names and verify the result.
"""
import pathlib, re, struct, subprocess, tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
DLL=ROOT/'Plugins'/'gen_WinampMusicPresence.dll'
def run(*args): return subprocess.check_output(args, text=True)
def fix_imports(path, expected):
    b=bytearray(path.read_bytes()); u16=lambda o:struct.unpack_from('<H',b,o)[0]; u32=lambda o:struct.unpack_from('<I',b,o)[0]
    pe=u32(0x3c); assert b[pe:pe+4]==b'PE\0\0' and u16(pe+4)==0x14c
    opt=pe+24; assert u16(opt)==0x10b
    sections=opt+u16(pe+20); maps=[]
    for i in range(u16(pe+6)):
        o=sections+i*40; vs,va,rs,rp=struct.unpack_from('<IIII',b,o+8); maps.append((va,max(vs,rs),rp))
    def off(rva):
        for va,sz,rp in maps:
            if va<=rva<va+sz:return rp+rva-va
        raise ValueError(f'Unmapped RVA {rva:x}')
    def cstr(o):return bytes(b[o:b.index(0,o)]).decode('ascii')
    imports=off(u32(opt+104)); seen=set()
    while u32(imports) or u32(imports+12):
        ilt=u32(imports) or u32(imports+16); dll=cstr(off(u32(imports+12))).lower(); at=off(ilt)
        while u32(at):
            v=u32(at); assert not v&0x80000000
            o=off(v)+2; old=cstr(o); m=re.fullmatch(r'_(\w+)@\d+',old)
            if not m:raise ValueError(old)
            name=m.group(1); assert (dll,name) in expected
            b[o:o+len(old)+1]=name.encode()+b'\0'*(len(old)+1-len(name)); seen.add((dll,name)); at+=4
        imports+=20
    assert seen==expected,(seen,expected)
    path.write_bytes(b)
    return sorted(seen)
with tempfile.TemporaryDirectory() as td:
    tmp=pathlib.Path(td); obj=tmp/'plugin.obj'
    run('clang','-target','i686-pc-windows-msvc','-DMINI_WIN32','-fms-extensions','-fno-builtin','-mno-stack-arg-probe','-O2','-Wall','-Wextra','-Werror','-c',str(ROOT/'src/plugin.c'),'-o',str(obj))
    symbols=re.findall(r'__imp__([A-Za-z0-9_]+@\d+)',run('objdump','-t',str(obj)))
    user={'SetTimer','KillTimer','SendMessageW','MessageBoxW','DialogBoxIndirectParamW','EndDialog','CheckDlgButton','IsDlgButtonChecked','SendDlgItemMessageW','SetDlgItemTextW','GetDlgItemTextW','GetDlgItem','EnableWindow','SetFocus','GetActiveWindow'}; groups={}; expected=set()
    for sym in sorted(set(symbols)):
        name=sym.split('@')[0]; dll='winhttp.dll' if name.startswith('WinHttp') else 'user32.dll' if name in user else 'comdlg32.dll' if name=='GetOpenFileNameW' else 'shell32.dll' if name=='ShellExecuteW' else 'kernel32.dll'
        groups.setdefault(dll,[]).append('_'+sym);expected.add((dll,name))
    libs=[]
    for dll,syms in groups.items():
        de=tmp/(dll+'.def'); lib=tmp/(dll+'.lib');de.write_text('LIBRARY '+dll+'\nEXPORTS\n '+'\n '.join(syms)+'\n');run('lld-link','/lib','/machine:x86','/def:'+str(de),'/out:'+str(lib));libs.append(str(lib))
    DLL.parent.mkdir(exist_ok=True)
    run('lld-link','/dll','/noentry','/nodefaultlib','/machine:x86','/dynamicbase','/nxcompat','/safeseh:no','/out:'+str(DLL),'/implib:'+str(tmp/'plugin.lib'),str(obj),*libs)
    for dll,name in fix_imports(DLL,expected):print(dll,name)
    print('Built',DLL, DLL.stat().st_size,'bytes')
