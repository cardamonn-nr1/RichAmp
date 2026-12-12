#!/usr/bin/env python3
from pathlib import Path
import hashlib, re, struct, subprocess
p=Path(__file__).resolve().parent
s=(p/'setup.nsi').read_text()
assert 'WriteUninstaller "${MAINTDIR}\\Uninstall.exe"' in s
assert 'WriteRegStr HKCU "${APPKEY}" "UninstallString"' in s
assert 'RMDir /r' not in s and 'RMDir /REBOOTOK' not in s
assert re.findall(r'^\s*Delete\s+([^\n]+)',s,re.M)==['"${MAINTDIR}\\Uninstall.exe"']
assert re.findall(r'^\s*RMDir\s+([^\n]+)',s,re.M)==['"${MAINTDIR}"']
assert re.findall(r'^\s*DeleteRegKey\s+([^\n]+)',s,re.M)==['HKCU "${APPKEY}"']
assert 'Section /o "Install SongRec' in s and 'Section /o "un.Also uninstall SongRec' in s
assert 'RequestExecutionLevel user' in s
print('PASS: NSIS exact-path deletion allowlist, current-user registration, optional SongRec sections')
b=(p/'plugin.dll').read_bytes();helper=(p/'Maintenance.exe').read_bytes()
assert b in helper
sha=hashlib.sha256(b).hexdigest()
assert sha=='4280d13a2c81c3f1334f2a9b10b7e6157a845feab102734218e4bb02d2f0198f'
print('PASS: exact v2.12 DLL is embedded in maintenance helper:',sha)
exe=p/'WinampMusicPresence-Setup-NSIS-v2.12.exe';data=exe.read_bytes();off=struct.unpack_from('<I',data,0x3c)[0]
assert data[:2]==b'MZ' and data[off:off+4]==b'PE\0\0' and struct.unpack_from('<H',data,off+4)[0]==0x14c
assert b'NullsoftInst' in data
print('PASS: x86 PE with NSIS first-header signature')
log=(p/'nsis-build-report.txt').read_text()
assert 'Generating uninstaller... Done!' in log and 'Uninstall: 5 pages' in log
assert 'Install: 6 pages' in log and 'Using lzma' in log
print('PASS: actual makensis build reports generated uninstaller, Modern UI pages and LZMA compression')
print('Installer SHA-256:',hashlib.sha256(data).hexdigest())
