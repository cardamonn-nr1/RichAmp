@echo off
setlocal
cd /d "%~dp0"
where clang-cl >nul 2>nul || (echo Install LLVM Clang and Visual Studio C++ Build Tools, then use an x86 Native Tools Command Prompt. & exit /b 1)
clang-cl /nologo /TC /O2 /MT /LD /clang:--target=i686-pc-windows-msvc src\plugin.c /link /MACHINE:X86 /OUT:Plugins\gen_WinampMusicPresence.dll kernel32.lib user32.lib shell32.lib winhttp.lib comdlg32.lib
if errorlevel 1 exit /b 1
echo Build complete.
