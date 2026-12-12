#!/usr/bin/env python3
import pathlib, re, struct, subprocess, tempfile
ROOT=pathlib.Path(__file__).resolve().parent
OUT=ROOT/'Maintenance.exe'
# Generate the embedded DLL and policy from their source files.
b=(ROOT/'plugin.dll').read_bytes()
(ROOT/'payload.h').write_text('static const unsigned char plugin_payload[]={\n'+',\n'.join(','.join(f'0x{x:02x}' for x in b[i:i+24]) for i in range(0,len(b),24))+'\n};\n')
s=(ROOT/'privacy.txt').read_text().replace('\\','\\\\').replace('"','\\"').replace('\n','\\r\\n')
(ROOT/'policy.h').write_text('static const wchar_t policy_text[]=L"'+s+'";\n')
def run(*a):return subprocess.check_output(a,text=True)
user={'MessageBoxW','DialogBoxIndirectParamW','EndDialog','FindWindowW','ShowWindow','PostMessageW','SetWindowTextW','SetDlgItemTextW','SendDlgItemMessageW','IsDlgButtonChecked','GetDlgItemTextW','GetDlgItem','EnableWindow'}
with tempfile.TemporaryDirectory() as td:
    tmp=pathlib.Path(td); obj=tmp/'setup.obj'
    run('clang','-target','i686-pc-windows-msvc','-fms-extensions','-fno-builtin','-mno-stack-arg-probe','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-c',str(ROOT/'setup.c'),'-o',str(obj))
    groups={}; expected=set()
    for sym in sorted(set(re.findall(r'__imp__([A-Za-z0-9_]+@\d+)',run('objdump','-t',str(obj))))):
        name=sym.split('@')[0];dll='ole32.dll' if name in ('CoInitializeEx','CoUninitialize') else 'winhttp.dll' if name.startswith('WinHttp') else 'bcrypt.dll' if name.startswith('BCrypt') else 'advapi32.dll' if name.startswith('Reg') else 'user32.dll' if name in user else 'shell32.dll' if name in ('ShellExecuteExW','CommandLineToArgvW') else 'comdlg32.dll' if name=='GetOpenFileNameW' else 'comctl32.dll' if name=='InitCommonControls' else 'kernel32.dll'
        groups.setdefault(dll,[]).append('_'+sym);expected.add((dll,name))
    libs=[]
    for dll,syms in groups.items():
        de=tmp/(dll+'.def');lib=tmp/(dll+'.lib');de.write_text('LIBRARY '+dll+'\nEXPORTS\n '+'\n '.join(syms)+'\n');run('lld-link','/lib','/machine:x86','/def:'+str(de),'/out:'+str(lib));libs.append(str(lib))
    run('lld-link','/entry:mainCRTStartup','/subsystem:windows,6.0','/nodefaultlib','/machine:x86','/dynamicbase','/nxcompat','/safeseh:no','/stack:2097152,262144','/manifest:embed',"/manifestuac:level='asInvoker' uiAccess='false'","/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'",'/out:'+str(OUT),str(obj),*libs)
    data=bytearray(OUT.read_bytes());u16=lambda o:struct.unpack_from('<H',data,o)[0];u32=lambda o:struct.unpack_from('<I',data,o)[0]
    pe=u32(0x3c);assert data[pe:pe+4]==b'PE\0\0' and u16(pe+4)==0x14c
    opt=pe+24;assert u16(opt)==0x10b and u16(opt+68)==2 and not u16(pe+22)&0x2000
    maps=[]
    for i in range(u16(pe+6)):
        o=opt+u16(pe+20)+i*40;vs,va,rs,rp=struct.unpack_from('<IIII',data,o+8);maps.append((va,max(vs,rs),rp))
    def off(rva):
        for va,sz,rp in maps:
            if va<=rva<va+sz:return rp+rva-va
        raise ValueError(rva)
    def cstr(o):return bytes(data[o:data.index(0,o)]).decode('ascii')
    imports=off(u32(opt+104));seen=set()
    while u32(imports) or u32(imports+12):
        at=off(u32(imports) or u32(imports+16));dll=cstr(off(u32(imports+12))).lower()
        while u32(at):
            v=u32(at);assert not v&0x80000000;o=off(v)+2;old=cstr(o);m=re.fullmatch(r'_(\w+)@\d+',old);assert m,old;name=m.group(1);assert (dll,name) in expected
            data[o:o+len(old)+1]=name.encode()+b'\0'*(len(old)+1-len(name));seen.add((dll,name));at+=4
        imports+=20
    assert seen==expected
    assert b'asInvoker' in data and b'Microsoft.Windows.Common-Controls' in data
    assert b in data, 'embedded plugin mismatch'
    OUT.write_bytes(data)
    print('PE32 GUI; embedded manifest asInvoker; exact DLL payload verified.')
    print('Imports:')
    for dll,name in sorted(seen):print(dll,name)
    print('Built',OUT.name,len(data),'bytes')
