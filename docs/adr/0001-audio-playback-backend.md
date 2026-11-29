# ADR 0001: Use Qt Multimedia for audio playback

Status: Accepted

## Context

MaXXXPlayer already uses Qt 6. The player needs local-file playback, transport controls, position/duration, and metadata exposed by the decoder without making startup scan or decode the library.

## Decision

Use Qt Multimedia's `QMediaPlayer` and `QAudioOutput` behind a small `PlaybackService` interface. Create the playback service with the main window, but only set a media source when the user starts a track. Surface backend errors to the UI.

## Consequences

- Playback integrates with the existing Qt event loop and can be replaced behind `PlaybackService`.
- Supported codecs depend on the Qt Multimedia backend and deployed plugins; candidate file extensions are not a promise that every file is decodable.
- Windows builds must deploy the Qt Multimedia backend and its runtime dependencies.
- Recheck distribution size and codec licensing before release; the selected Qt package and its bundled backend define the shipped runtime.
