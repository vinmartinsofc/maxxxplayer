# Tasks: Player foundation

- [x] Create the CMake/Qt application skeleton.
- [x] Build the initial modern now-playing layout and explicit empty waveform state.
- [ ] Select the audio backend and supported formats; record licensing in an ADR.
- [x] Add file/folder drag-and-drop and an ordered playlist model.
- [x] Implement playback, pause, next/previous, duration, and seek (spec: `003-playback-transport`).
- [ ] Read artist/title/BPM/key tags and embedded cover art.
- [x] Generate and cache waveform peaks asynchronously (spec: `004-waveform-analysis`).
- [x] Estimate BPM and key asynchronously (spec: `007-audio-feature-analysis`).
- [ ] Add focused tests for playlist ingestion, analysis states, and cache invalidation.
