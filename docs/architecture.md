# Architecture

## Current direction

- Target Windows first; keep the application modular so a later platform port is possible.
- Use C++20, Qt 6 Widgets, and CMake.
- Keep the first process single and local. Do not introduce services or a plugin system in the MVP.
- Keep the initial window responsive and fast to show. Start scans and analysis only after the UI is interactive.

## Planned components

- **UI:** Main window, playlist, transport controls, artwork presentation, and waveform widget. A vertical splitter lets the user resize the now-playing area and playlist.
- **Windows taskbar:** Use the native taskbar thumbnail toolbar for Previous, Play/Pause, and Next; keep COM usage scoped to the UI window and retain Qt Multimedia as the playback owner.
- **Windows file associations:** The per-user installer registers supported audio extensions as an available MaXXXPlayer handler and exposes its file-type capabilities to Windows. It never overrides the user's selected default; a process lock enforces one instance, which receives subsequent launches over a local socket. Unsupported paths are filtered before playlist ingestion.
- **Playback service:** Implemented with Qt Multimedia behind `PlaybackService`; exposes play, pause, seek, duration, position, metadata, and errors.
- **Library/playlist:** Accept dropped files and folders, discover supported audio files, populate the queue asynchronously, allow rows to be reordered/removed/cleared, and save or restore ordered queues as UTF-8 M3U8 files.
- **Playback session:** Persist the current ordered queue, selected track, playback position, and playing/paused state in local application settings. Restore after the window is usable; optionally search a chosen folder asynchronously for missing tracks by filename.
- **Metadata/artwork:** Use decoder-provided title, artist, and embedded cover art. A worker-side reader extracts BPM/key from MP3 ID3v2, FLAC Vorbis comments, Ogg Vorbis, and Opus; other containers continue to use estimates.
- **Analysis:** Waveform peak generation, autocorrelation-based BPM estimation, and FFT chroma key estimation run during asynchronous Qt Multimedia decoding.
- **Cache:** Persist waveform peaks, tagged BPM/key, and optional BPM/key estimates keyed by file path, size, and modification time; results are invalidated when the source fingerprint changes.

## Threading and UI state

The UI thread owns widgets and presentation state. File scanning, metadata extraction, artwork decoding, and audio analysis run off the UI thread. Each asynchronous result must identify its track so a late result cannot overwrite the currently selected track's display.

Shuffle and repeat are presentation/navigation state over the existing ordered queue: shuffle history tracks stable file identities and never reorders playlist rows. The compact vertical player is a second presentation of the same queue and playback service; it reparents the existing waveform widget so seek and zoom state remain consistent across layouts. Windows taskbar controls dispatch through the main window to those same transport actions.

Missing, loading, and failed values are distinct states. Tagged BPM/key values take precedence independently and render without `~`; estimated values use `~`. Unsupported or unavailable values remain empty. The UI must not invent metadata or waveform data.

## Waveform representation

Decode audio to PCM off the UI thread and reduce it to min/max amplitude pairs in 10 ms buckets. Cache compact peak data, not decoded PCM, using path, size, and modification time. Playback position drives the playhead; seeking through the widget requests a seek from the playback service when the track is seekable.

## Dependencies and licensing

Qt Multimedia is the playback backend (see `docs/adr/0001-audio-playback-backend.md`). Codec support depends on the deployed Qt Multimedia plugins; record the actual supported formats and distribution/licensing details before release.
