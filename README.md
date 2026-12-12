# RichAmp

[![GitHub stars](https://img.shields.io/github/stars/cardamonn-nr1/RichAmp?style=flat&logo=github&label=Stars&cacheSeconds=300&v=2)](https://github.com/cardamonn-nr1/RichAmp/stargazers) ![Discord server: WIP](https://img.shields.io/badge/Discord-WIP-5865F2?style=flat&logo=discord&logoColor=white) ![Platform: Windows](https://img.shields.io/badge/Platform-Windows-0078D4?style=flat) [![Latest release](https://img.shields.io/github/v/release/cardamonn-nr1/RichAmp?style=flat&label=Release&cacheSeconds=300&v=2)](https://github.com/cardamonn-nr1/RichAmp/releases/latest) [![Downloads](https://img.shields.io/github/downloads/cardamonn-nr1/RichAmp/total?style=flat&label=Downloads&cacheSeconds=300&v=2)](https://github.com/cardamonn-nr1/RichAmp/releases)

**Discord Rich Presence for Winamp**

RichAmp is an unofficial native Windows plug-in that adds Discord RPC to Winamp. It supports album artwork, optional audio fingerprinting, playback timers and customizable file details.

[Download the latest release](https://github.com/cardamonn-nr1/RichAmp/releases/latest) · [Report an issue](https://github.com/cardamonn-nr1/RichAmp/issues) · [Privacy notice](installer/privacy.txt)

## Screenshots

<p align="center">
  <img src="screenshots/presence.png" width="454" alt="Winamp playing Get Lucky with Discord listening activity, album artwork, FLAC, 88.2 kHz, 2934 kbps and stereo information">
</p>

<p align="center"><em>Listening activity with artwork, playback progress and technical audio details.</em></p>

| Minimal playback display | Paused playback |
| :---: | :---: |
| <img src="screenshots/minimal-presence.png" width="400" alt="Minimal playback display with sample rate and bitrate"> | <img src="screenshots/paused-presence.png" width="400" alt="Paused playback with an elapsed pause timer and custom separators"> |
| Select which file details appear in Discord. | Display a paused label, elapsed pause timer and custom separators. |

## Features

- Discord listening activity with track title, artist, artwork and playback progress.
- Metadata and artwork retrieval through MusicBrainz, Cover Art Archive and Deezer.
- Optional audio fingerprinting through SongRec, with additional recognition attempts using different sections of a track.
- Configurable playback and pause behavior.
- Individual controls for audio format, sample rate, bitrate and channels.
- Custom Discord application identity and fallback artwork.
- Persistent recognition caching.

## Requirements

- Classic Winamp desktop player on 64-bit Windows.
- Discord desktop with activity sharing enabled.
- Internet access for online recognition and artwork lookup.
- [SongRec](https://github.com/marin-m/SongRec) (optional).

## Installation

1. Close Winamp and download the installer from [Releases](https://github.com/cardamonn-nr1/RichAmp/releases).
2. Run the installer and select your Winamp directory. SongRec can be installed optionally during setup.
3. Start Winamp and Discord.
4. Open **Preferences (Ctrl+P) → Plug-ins → General Purpose → Winamp Music Presence → Configure selected plug-in**.

For manual installation, close Winamp and copy the standalone DLL into its `Plugins` directory under the filename `gen_WinampMusicPresence.dll`. Restart Winamp afterwards.

The installer is unsigned.

## Configuration

<p align="center">
  <img src="screenshots/settings.png" width="821" alt="RichAmp configuration dialog showing all settings">
</p>

### General

| Setting | Description |
| --- | --- |
| Enable Rich Presence | Enables or disables the Discord activity. |
| Use custom Discord Application ID | Uses a custom Discord application instead of the built-in identity. |
| Application ID | Public application ID from the Discord Developer Portal. Do not enter a bot token or client secret. |
| Status display | Selects whether the activity is displayed as the current song title or Winamp in Discord's member list, where supported. |

### Playback

| Setting | Description |
| --- | --- |
| Show timestamps | Enables playback and pause timestamps. |
| Show paused activity | Keeps the listening activity visible during paused playback, subject to the selected pause mode. Disable to clear the activity whenever playback is paused. |
| Pause mode | Controls how paused playback is represented. |

Available pause modes:

- **Hide activity** — clears the listening activity while paused.
- **Elapsed pause timer** — displays the time elapsed since playback was paused.
- **Playback progress bar** — retains playback position using periodic timestamp corrections. Discord continues to advance its own timers between corrections, so the progress bar is not perfectly static.

### Artwork and recognition

| Setting | Description |
| --- | --- |
| Online artwork lookup | Enables artwork retrieval and catalogue lookup. Audio fingerprinting can still identify a track when this option is disabled. |
| Fallback image | Discord application asset key or public HTTPS image URL to use when track artwork is unavailable. Leave empty to omit fallback artwork. |
| Recognition provider | Selects the metadata and fingerprinting strategy described below. |
| Persistent cache | Stores successful fingerprint recognition results locally for up to 30 days, allowing previously identified tracks to be recognized without repeating the lookup. |
| SongRec executable | Path to the installed `songrec.exe`. Required for SongRec-based recognition unless automatically detected. |
| Browse... | Opens a file picker to select the SongRec executable. |

#### Recognition providers

| Mode | Behavior |
| --- | --- |
| MusicBrainz only | Searches MusicBrainz using track metadata and retrieves artwork from Cover Art Archive. |
| SongRec only | Identifies tracks by audio fingerprinting and uses the returned artwork when enabled. Does not use catalogue fallback. |
| Combined | Prioritizes SongRec recognition and artwork. Uses MusicBrainz and Deezer when recognition fails or artwork is unavailable. |
| MusicBrainz + Deezer | Uses catalogue-based metadata and artwork lookup without audio fingerprinting. |

Recognition accuracy and artwork availability depend on the selected providers and their catalogues.

**Audio fingerprinting is not infallible.** SongRec will occasionally misidentify tracks or fail to recognize them, even when the audio is correctly tagged. Incorrect matches can result in the wrong title, artist or artwork appearing in Discord. Remixes, samples, covers and less common recordings are particularly susceptible. If incorrect matches persist, select MusicBrainz only or MusicBrainz + Deezer to use metadata-based recognition instead.

### File details

| Setting | Description |
| --- | --- |
| Show file details | Master switch for technical audio information. Individual preferences are retained when disabled. |
| File type | Displays the audio file format. |
| Sample rate | Displays the sample rate in kHz. |
| Bitrate | Displays the bitrate in kbps. |
| Channels | Displays the channel configuration, such as Mono or Stereo. |
| Details separator | Sets the separator between displayed details. Defaults to `|`; surrounding spaces are added automatically. |
| Show "Paused" label | Controls the Paused label independently of file details and pause timer behavior. |

For example, with all file details enabled and `/` as the separator:

```text
FLAC / 44.1 kHz / 1411 kbps / Stereo
```

Unavailable file details are omitted.

### Configuration and diagnostics

| Setting | Description |
| --- | --- |
| Diagnostic logging | Enables a local diagnostic log at `%TEMP%\WinampMusicPresence.log`. Track names, file paths and application IDs are excluded by design. |
| Configuration file | Displays the location of the active INI file. |
| Import Plugins INI... | Loads settings from an older INI in the Winamp Plugins directory, if present. Click Apply to save them. |
| Apply | Saves and applies changes without closing the configuration dialog. |
| Close | Closes the dialog and discards changes made since the last Apply. |

The active configuration is stored at:

```text
%LOCALAPPDATA%\WinampMusicPresence\WinampMusicPresence.ini
```

## Updates and uninstallation

Run a newer release installer to upgrade an existing recognized version. Settings and cached recognition results are preserved.

To uninstall, run the installer for the currently installed version or remove **Winamp Music Presence (Unofficial)** through Windows Installed Apps. The uninstaller removes the plug-in and its associated local data. SongRec removal is optional.

Manually installed copies can be removed by closing Winamp and deleting `gen_WinampMusicPresence.dll` from its Plugins directory.

## Privacy

RichAmp communicates with the local Discord client through IPC. Online catalogue lookups submit relevant track metadata to MusicBrainz and Deezer, and request artwork from Cover Art Archive and other applicable image hosts. Optional SongRec recognition sends audio-derived fingerprints to its underlying recognition service.

RichAmp does not implement telemetry or upload audio files or embedded cover images. Additional recognition attempts may generate temporary audio clips locally; these are deleted after use. Settings, recognition cache and diagnostic logs are stored locally.

See the [privacy notice](installer/privacy.txt) for further details.

## Development

RichAmp is written in native C and uses the Winamp general-purpose plug-in interface and Discord IPC. The Windows configuration dialog uses native Win32 controls.

Build the x86 DLL with `build-windows.cmd` from an x86 Visual Studio developer command prompt with LLVM installed, or run `python3 tools/build-cross.py` on Linux with Clang, LLD and GNU binutils.

Run the portable regression tests with `python3 tests/run.py`. These cover metadata handling, provider selection, playback state, configuration and recognition retry logic; live Windows behavior is tested separately.

## Issues

When reporting a bug, include the RichAmp and Winamp versions, Windows version, relevant settings and steps to reproduce it. Attach diagnostic logs when relevant, after reviewing them for sensitive information.

## Disclaimer

RichAmp is an independent, unofficial project developed with assistance from ChatGPT. It is not affiliated with Winamp, Discord or the third-party services it uses. The software is provided as is, without warranties. Third-party components retain their respective licenses.

## About the project

This entire project has been programmed with chatgpt. the code is 100% chatpgt, however im the one that cam up with every single idea. if you dont like vibe coded apps, please, skip this one. but if you dont really care about what codes and just need a plugin that actually works, is easy to use and adds lots of customizability, please download and star this project. it WILL bw maintained and updated for as long as ideas come to me/you suggest new features to add. hope this helped at least someone as much as it helped me, and hope it will be used as much as i use it

