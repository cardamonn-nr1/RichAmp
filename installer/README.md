# Winamp Music Presence — NSIS Setup 2.12

Unofficial Windows plug-in. This is a genuine Unicode NSIS 3.11 / Modern UI 2 installer, built from the Debian packages supplied for this project. The installed plug-in is the new v2.12 DLL. It retains the v2.9 display customization and SongRec retry behavior, with revised preferences layout.

## Use

Run Setup as the normal Windows user. Close Winamp first. Select its existing 32-bit installation folder if automatic registry/default-location detection does not find it. Review the privacy notice and choose components. An administrator prompt may appear only for the protected Winamp folder operation or the separate upstream SongRec setup/uninstall.

- No plug-in: install.
- Older known plug-in: update and keep settings/cache.
- Same v2.12 plug-in: switch the component page to uninstall mode; no new privacy acceptance required.
- Unknown, modified or newer DLL: refuse automatic modification.
- Registered uninstall: Windows Settings > Apps > Installed apps > Winamp Music Presence (Unofficial). It creates a separate NSIS uninstaller in `%LOCALAPPDATA%\WinampMusicPresenceSetup`, not inside the Winamp directory. Registration is per Windows user. This uninstaller validates the matching installed plug-in version. If you manually remove or replace the DLL, use the matching setup instead of this uninstaller. One registered Winamp installation per Windows user is supported.

SongRec is unchecked by default. Existing installations are reused where detected. Otherwise setup downloads the official pinned Windows x64 0.8.4 release, verifies its published SHA-256 twice, and launches its official installer. Use SongRec's own dedicated installation directory, never Winamp's. Setup then finds `songrec.exe` and updates the AppData INI atomically, retaining unrelated settings. If discovery fails, it offers manual executable selection. The optional helper runs synchronously, so the standard NSIS progress page shows operation stages rather than continuous byte-level download progress.

## Removal and safety

Our NSIS script deletes only its dedicated uninstaller file and its own per-user registration; it never recursively deletes a directory. The maintenance helper checks the exact plug-in hash and Winamp root before removing the exact plug-in files, legacy INI, VirtualStore copies, current user's AppData settings/cache, known temporary files (including local retry WAV clips), and diagnostic log. It does not remove Winamp, music, playlists, skins or unrelated plug-ins. Unknown files, other accounts, and reparse points are not recursively erased. If permissions or unknown contents prevent complete cleanup, an error is reported. Partial failure or cancelled UAC after confirmation may already have removed some plug-in data. Manually downloaded setup EXEs are not deleted.

Optional SongRec removal uses its separate registered upstream uninstaller, only after validating the exact registration, executable, dedicated standard installation directory, long paths, lack of Winamp in the directory chain and a bounded read-only scan of its tree for nested winamp.exe and reparse points. It refuses overlapping, nonstandard, linked or unverified locations. The upstream uninstaller itself recursively removes its SongRec installation directory, so choose this option only if you intend to remove the separate SongRec application and its installed files. Separately created preferences/history, portable copies and unexpected remnants may remain. If it cannot safely remove SongRec, the plug-in removal may still succeed and setup reports the optional failure. Use the verified SongRec entry in Windows Installed Apps for manual removal.

The installer is unsigned. Windows may show a publisher warning. Real Windows UI, permissions, live network, third-party installer/uninstaller and end-to-end testing were not performed. This project has not established why a previous user's Winamp installation was removed. Use a disposable VM or a backed-up test installation for the first live uninstall test. No silent-install interface is supported.

## Build

- `setup.nsi`: Modern UI 2 installer, version-aware routing, generated uninstaller, registry registration.
- `Maintenance.exe`: precompiled x86 helper containing the v2.12 DLL. The helper is extracted into the private NSIS temporary directory; it is not installed persistently.
- `setup.c`, `maintenance.h`, `versions.h`, `winmini.h`: maintenance helper source. The historical UI code remains in source for regression testing; the NSIS helper's entry point does not launch it.
- `plugin.dll`: v2.12 plug-in payload.
- `build.py`: Linux cross-build helper with clang, lld-link and objdump. Regenerates payload/policy headers.
- `test.sh`: normal and ASan/UBSan test harnesses with simulated Windows APIs. 43 groups passed in each run, including bridge modes and upstream uninstall safeguards; not live Windows tests.
- `build-nsis.cmd`: rebuild NSIS setup on Windows using the supplied prebuilt helper and NSIS 3.11 or newer.
- Linux NSIS build: `makensis -WX -V4 setup.nsi`. For extracted Debian packages, set NSISDIR to the extracted `usr/share/nsis` directory.
- `verify-package.py`: static script/payload/build checks; logs and SHA256SUMS included.

Upstream SongRec assets: https://github.com/marin-m/SongRec/releases/expanded_assets/0.8.4
SHA-256: 3c5ae9d744f31960474a36862b075f5779ac5bc754b55105d916a71e38448f39
Upstream uninstall script: https://github.com/marin-m/SongRec/blob/0.8.4/packaging/windows/songrec.nsi
NSIS: https://nsis.sourceforge.io/
