# RichAmp

**Discord Rich Presence for Winamp**

RichAmp is an unofficial native Windows plug-in that displays the music you are listening to in Winamp on your Discord profile. It supports album artwork, optional audio fingerprinting, playback timers and customizable file details.

[**Download the latest release**](../../releases/latest) · [Documentation](DOCUMENTATION.md) · [Privacy notice](installer/privacy.txt)

## Features

- Song title, artist, album artwork and playback progress in Discord.
- Optional SongRec audio fingerprinting, including local sample retries when recognition fails.
- MusicBrainz, Cover Art Archive and Deezer catalogue lookups. Combined mode gives SongRec priority and uses catalogue data as a fallback.
- Configurable file type, bitrate, sample rate, channels and separator, with a master file-details switch.
- Three pause modes and a separate toggle for the Paused label.
- Native Winamp settings panel with an Apply button and local recognition caching.
- NSIS installer with optional SongRec setup, version-aware updates and a plugin-only uninstaller.
- No API keys required for default use.

## Requirements

- Windows with 32-bit Winamp (the plug-in DLL is x86).
- Discord desktop application with activity sharing enabled.
- Internet access for optional online recognition and artwork lookup.
- SongRec is optional; the setup can download its upstream x64 Windows installer. Windows Media Foundation is used for supported local audio retry clips.

## Installation

1. Close Winamp.
2. Open the [latest release](../../releases/latest) and download `WinampMusicPresence-Setup-v2.12.exe`.
3. Run the setup, select your Winamp directory, read the privacy notice and choose whether to install SongRec.
4. Open Discord desktop and Winamp.
5. In Winamp, go to **Ctrl+P → Plug-ins → General Purpose → Winamp Music Presence 2.12 → Configure selected plug-in**.
6. Configure your preferences and click **Apply**.

The existing installer, DLL, settings paths and in-app labels retain the original Winamp Music Presence name for compatibility. RichAmp is the public project name.

The installer is unsigned, so Windows may display a publisher warning. Only download releases from this repository.

## Updates and removal

Run a newer RichAmp installer to update a recognized older version while keeping settings and cache. Running the same version opens uninstall mode. Unknown, modified or newer plug-in DLLs are not automatically replaced or removed.

You can also uninstall through **Windows Settings → Apps → Installed apps → Winamp Music Presence (Unofficial)**. The uninstaller targets this plug-in and its known local data, not Winamp itself. SongRec removal is optional and is subject to additional safety checks. Back up your Winamp installation before testing removal; live installer/uninstaller coverage is limited.

## Privacy

RichAmp sends playback information to Discord and, when enabled, relevant metadata to online music services. SongRec generates audio fingerprints for recognition using its underlying Shazam service. Short local retry clips may be generated, but RichAmp does not upload music files or embedded cover images and has no telemetry. External providers may receive your IP address. See the [complete privacy notice](installer/privacy.txt) for details.

## Source and development

The plug-in is written in native C. The repository includes the NSIS installer project, build scripts, regression tests and third-party notices.

- [`src/`](src/) — plug-in code
- [`installer/`](installer/) — NSIS setup and maintenance helper
- [`tests/`](tests/) — portable regression tests
- [`tools/`](tools/) — cross-compilation tools
- [`DOCUMENTATION.md`](DOCUMENTATION.md) — technical details, build instructions and test limitations

The v2.12 binaries were cross-compiled and tested with mocked Windows APIs. Full end-to-end Windows testing and recognition accuracy benchmarking were not performed as part of the automated build. The maintainer has reported successful playback/recognition behavior in v2.12.

## Issues

Use the repository's Issues tab to report bugs or suggest features. Include the Winamp version, RichAmp version, Windows version, selected recognition mode and steps to reproduce. Do not post personal paths, account tokens or sensitive information.

## Disclaimer and licensing

RichAmp is an **unofficial** project built with ChatGPT. It is not affiliated with or endorsed by Winamp, Discord or the third-party recognition and music services. It is provided as is, without warranties. See the [privacy notice](installer/privacy.txt) and [NSIS third-party notices](installer/NSIS-third-party-notices.txt).

A project license has not yet been selected. Third-party components retain their own licenses.
