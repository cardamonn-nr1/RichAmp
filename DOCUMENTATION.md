# RichAmp 2.12 — technical documentation

An **unofficial** native Windows plug-in that publishes Winamp playback as Discord Rich Presence. Built with ChatGPT. Not affiliated with Winamp, Discord or the recognition and music services it uses.

RichAmp is the public project name; existing binaries and in-app names are unchanged.

## Install

1. Close Winamp. Run `WinampMusicPresence-Setup-v2.12.exe` from the release as your normal Windows user.
2. Select your existing 32-bit Winamp directory, review the privacy notice and select components. SongRec is optional; setup downloads the pinned upstream installer and verifies its SHA-256 if necessary.
3. Start Discord desktop and Winamp. In Winamp, open **Ctrl+P > Plug-ins > General Purpose > Winamp Music Presence 2.12 > Configure selected plug-in**.
4. Select your preferences and click **Apply**. The window stays open. **Close** discards only changes since the last Apply.

The default Discord application identity is built in; no API key or account is required for default use. You may set a custom public Application ID in preferences. Never enter a bot token or a client secret. The built-in public ID is obfuscated, not a secret; anyone with the code or IPC traffic can recover it.

The plug-in DLL is 32-bit, for 32-bit Winamp on Windows. The optional official SongRec Windows installer is x64. Recent Windows versions with Media Foundation are recommended for the local audio retry feature.

## Features

- Listening activity with song title, artist, optional album art and playback timestamps.
- Cleaned title/artist metadata, MusicBrainz and Deezer catalogue lookup, Cover Art Archive support, conservative matching and local caching.
- Optional SongRec audio fingerprinting (the only fingerprint provider). No AcoustID, AudD, ACRCloud or other recognition provider was added.
- Native preferences, automatic INI reload, custom Discord application identity and fallback artwork.
- Pause modes: hide activity, elapsed time since pause, or approximate playback progress. Discord's own timestamp rendering prevents a truly frozen progress bar; the progress mode periodically corrects the position.

### New in 2.12

- Explicit Combined mode now waits for SongRec and prefers its recognized identity and cover, even if tags differ. Only missing recognition or missing SongRec artwork triggers catalogue fallback; when recognition succeeds without a cover, the lookup uses its recognized identity. A false fingerprint match can still display incorrect metadata. Legacy INI-only mode retains the old conflict policy.
- Old Combined-mode disk records are ignored and repopulated on successful recognition; existing settings and SongRec-only cache remain intact.
- MusicBrainz artwork searches try more release candidates within a bounded request budget, and try the corresponding release-group covers when release art is unavailable. Some releases have no art; network and Discord rendering failures remain possible.
- SongRec CLI and local sample retry code, UI, pause logic and installer removal safeguards are unchanged.

### Previous recognition fixes (2.11)

- Fixed recognition responses being discarded when SongRec logs a warning or unrelated numeric text.
- Distinguish explicit misses from transport errors and malformed CLI output; try the alternate CLI when the original response is unusable.
- Wait for request spacing before decoding retry clips, allowing track changes to cancel without unnecessary decoding.
- Retain the v2.10 settings layout and all display controls.

### Previous UI changes (2.10)

- Moved the independent Paused label checkbox into File details and shortened the four file-detail labels.
- Version-aware upgrade from v2.9 preserves settings.

### New in 2.9

- **Apply** saves without closing the preferences window. **Close** leaves applied settings intact and discards unapplied changes.
- A master **Show file details** checkbox and individual controls for file type, sample rate (kHz), bitrate (kbps) and channel count (Mono/Stereo/etc.). The master switch preserves individual choices while disabled. Unavailable details are omitted, not invented.
- **Details separator**: a visible token up to 24 UTF-16 code units, with spaces added around it. The default is `|`. For example, `/` produces `MP3 / 44.1 kHz / 320 kbps / Stereo`. Blank restores the default. Quotes and control characters are not accepted in this field. Discord limits the displayed state to 128 UTF-8 bytes, so long text can be truncated.
- **Show "Paused" label** is separate from **Show paused activity**. Turning off the label does not hide the song or change the selected pause timer. The older `ShowPaused` preference retains its original meaning.
- SongRec retries after an explicit no-match, described below. No new API credentials or third-party decoder installation.
- Updated genuine NSIS 3.11 Modern UI 2 setup, with v2.8 recognized as an upgrade and plugin-only cleanup for temporary local WAV clips.

## Song recognition

Select **SongRec only** to recognize using audio and accept the returned identity; no catalogue fallback runs in this mode. **Combined** uses SongRec first, waits for its bounded recognition attempts, and falls back to MusicBrainz/Deezer only if recognition or its artwork is missing. **MusicBrainz only** and **MusicBrainz + Deezer** use catalogue metadata, not audio fingerprints. Existing provider modes remain compatible. Old Combined-mode cache records are ignored and refreshed as needed. SongRec is optional; set its installed executable path in preferences if setup has not configured it.

For each new recognition generation:

1. Check the optional persistent recognition cache.
2. Run SongRec's file recognition CLI on the original local audio file. SongRec normally chooses a middle section. A valid complete match takes precedence over stderr warnings. Try the alternate CLI if the original response is unusable and there is no explicit no-match or identified transport error.
3. On explicit no-match JSON or a recognized no-match message, try a short local WAV clip near 20% of the track, then near 80%, stopping as soon as a match is accepted by the parser. Track duration must be at least 45 seconds. Each clip targets 18 seconds of PCM (at least 12 seconds required). Windows Media Foundation decodes supported local files, converts 16-bit PCM to mono, and writes the clip to the plug-in's AppData folder. It is not a recognition service. No FFmpeg dependency is required.
4. Skip a retry if the decoder or format is unavailable. Stop on cancellation, reported network or rate-limit errors, invalid JSON or a failed retry call. Wait for the request interval before decoding a retry sample so obsolete tracks do not unnecessarily occupy the decoder. Calls are spaced at least ten seconds apart; SongRec subprocesses have a 30-second timeout. The decoding loop is bounded between synchronous source-reader operations, but Windows decoder calls themselves are not forcibly interrupted. Results from obsolete track generations cannot publish. Temporary clips are deleted after use; the uninstaller also targets known abandoned clips.

The retry algorithm and PCM conversion have portable regression coverage. Live Windows Media Foundation, real SongRec responses, recognition-rate improvements and Discord rendering have **not** been verified here. A match can still be incorrect, especially for remixes or samples. The plugin does not promise universal audio format support or a higher match rate for every track.

## Settings and privacy

The active configuration is `%LOCALAPPDATA%\WinampMusicPresence\WinampMusicPresence.ini`. Existing v2.8 settings are kept. Missing display options default to the old appearance. The optional legacy Plugins-folder INI is imported only if necessary, or through **Import Plugins INI...**. The included `WinampMusicPresence.example.ini` lists the available settings. Settings saves preserve unknown keys and use atomic replacement; the previous configuration remains if a write fails.

Playback information is sent to Discord. Catalogue lookup sends relevant metadata to music services. Optional SongRec sends audio-derived fingerprints to its underlying recognition service (Shazam); SongRec is separate software with its own terms. The plug-in does not upload music files, local clips or embedded artwork, and has no telemetry. External services can receive your IP address. Local temporary audio clips may remain after a crash or file lock; uninstall removes known generated clips. Optional diagnostic logs omit song titles and paths by design. See `installer/privacy.txt` for the privacy notice and disclaimer.

## Update and uninstall

The NSIS setup checks the actual installed DLL against its release hash table. Missing plug-in = install; older recognized release = update, preserving configuration/cache; same release = uninstall; unknown, modified or newer DLL = refuse automatic modification.

Windows Settings > Apps > Installed apps > **Winamp Music Presence (Unofficial)** opens its own generated uninstaller. It removes the recognized plug-in and its known local data, never the Winamp application, other plug-ins, music, skins or playlists. Optional SongRec removal is unchecked by default and is permitted only for verified dedicated installations. The separate upstream uninstaller may leave independent user-created SongRec data; see `installer/README.md` for boundaries and safeguards. Before publishing, test installation and removal on a backed-up or disposable Windows installation.

Manual install: close Winamp, copy `Plugins/gen_WinampMusicPresence.dll` into its `Plugins` directory, then restart. This does not register an Installed Apps entry. The installer is unsigned.

## Build and source layout

- `src/`: C plugin source, native dialog, SongRec integration, local audio extraction and minimal Windows declarations.
- `tests/`: portable regression harnesses (`python3 tests/run.py`, then `python3 tests/run.py --sanitize`).
- `tools/build-cross.py`: build a native PE32 DLL on Linux with Clang, LLD and GNU objdump.
- `build-windows.cmd`: alternative Windows SDK/clang-cl build (not run in this environment).
- `Plugins/`: exact distributed plug-in DLL.
- `installer/`: NSIS source, maintenance helper source, prebuilt helper and pinned payload, privacy text, installer regression tests, instructions and third-party notices.
- `build-report.txt`, `test-report.txt`, `pe-verification.txt`, `SHA256SUMS.txt`: evidence for the distributed build.

To rebuild the **existing release installer** using its canonical DLL, run `python3 installer/build.py`, then from `installer/` run `makensis -WX -V4 setup.nsi`, or `build-nsis.cmd` on Windows with the prebuilt helper. Run `python3 installer/verify-package.py` to check the release payload and generated NSIS executable. The release's exact DLL hash is in `installer/versions.h`; a locally rebuilt/modified DLL may differ, so a new release must update the version table, payload and package verification together. Do not silently overwrite the canonical published hash for an existing release. The installer README has more details.

## Test status

Cross-compiled with Clang/LLD, NSIS 3.11. The portable plugin tests (including display controls, Apply, timing, metadata, arbitration and retry scheduling) and 43 installer maintenance groups pass normally and with ASan/UBSan. They use mocked Windows APIs rather than running Winamp/Discord. No real Windows UI, live install/uninstall, Media Foundation decoding, upstream download/recognition, or measured accuracy/performance test was performed. The source and release are ready for a Windows smoke test before publication, not a guarantee of production correctness.

## Technical references

- SongRec upstream: https://github.com/marin-m/SongRec
- Windows Media Foundation source reader: https://learn.microsoft.com/en-us/windows/win32/medfound/processing-media-data-with-the-source-reader
- NSIS: https://nsis.sourceforge.io/
- MusicBrainz: https://musicbrainz.org/doc/MusicBrainz_API
- Cover Art Archive: https://musicbrainz.org/doc/Cover_Art_Archive/API
- Discord developer documentation: https://discord.com/developers/docs/

No third-party source code or SongRec binary is bundled in the plugin itself. The installer includes the NSIS runtime; its notices are in `installer/NSIS-third-party-notices.txt`. A project license has not been selected by the distributor; choose one before representing the project as open-source.
