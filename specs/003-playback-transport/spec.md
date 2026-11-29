# Feature: Playback and transport

Status: Implemented

## Goal

Play queued local tracks with simple transport controls, visible playback time, and track information when available.

## Behavior

- Activating a playlist item selects and plays that track.
- The main control toggles play and pause for the active track.
- Previous and next controls navigate the playlist; reaching the end of a track advances to the next track when one exists.
- The waveform area reflects playback position and accepts seeking when the active media is seekable.
- Display elapsed time and duration.
- Read title, artist, and embedded cover image from decoder metadata when available. Use the filename as the title fallback and "Unknown artist" when artist metadata is absent.
- BPM and key remain unavailable until a real tag or analysis result exists; do not infer them in the playback layer.
- Surface playback errors in the player status rather than silently ignoring them.

## Acceptance criteria

1. Activating a supported local audio file starts playback and selects its playlist row.
2. Play/pause, previous, next, and end-of-track advancement operate on the playlist.
3. Position and duration labels update during playback; seeking requests the corresponding media position.
4. Track title and artist use metadata where present and honest fallbacks otherwise.
5. Unsupported or unreadable media produces a visible error.
6. Opening the application without a track does not start media decoding.

## Out of scope

- BPM and musical-key analysis.
- Waveform peak generation and caching.
- Audio effects, equalizer, and playlist persistence.
