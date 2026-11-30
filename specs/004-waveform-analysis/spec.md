# Feature: Waveform analysis and display

Status: Implemented

## Goal

Generate and show a real audio waveform without blocking startup, playback, or the UI.

## Behavior

- Analyze a track asynchronously when it becomes active.
- Decode PCM through Qt Multimedia; do not generate or display synthetic peaks.
- Reduce audio to min/max amplitude pairs in 10 ms buckets.
- Cache the compact peak data using a fingerprint of the file path, size, and modification time.
- Draw peaks at the available widget resolution and overlay playback progress.
- Cache the static played/unplayed waveform layers for the current viewport so playback updates do not rescan all audio peaks.
- Allow seek interaction only when the player reports the active track is seekable.
- Distinguish loading, unavailable, and ready waveform states.

## Acceptance criteria

1. A valid local WAV fixture produces non-empty waveform peaks.
2. The UI displays decoded peaks and playback progress without blocking the window.
3. Clicking or dragging the waveform requests the corresponding seek position only for seekable media.
4. An unchanged file reuses its cached peaks; changing file size or modification time triggers fresh analysis.
5. Unsupported or corrupt media results in an explicit unavailable state, not fabricated peaks.

## Out of scope

- BPM and musical-key estimation.
- Online analysis or shared cache.
- Spectrogram rendering.
