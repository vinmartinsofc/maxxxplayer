# Feature: Drag-and-drop playlist ingestion

Status: Implemented

## Goal

Let the user add a set of audio files or a music folder by dragging it into the player, with deterministic ordering and no UI stalls.

## Behavior

- Accept local audio files and folders dropped anywhere in the main window.
- Traverse dropped folders recursively.
- For each folder, sort discovered audio files by path, case-insensitively; preserve the order of the dropped inputs.
- Ignore unsupported files and non-local URLs.
- Ignore duplicate paths using case-insensitive path identity.
- Scan in a background task; append completed results to the playlist on the UI thread.
- Show track count and a clear status when scanning, when no supported files are found, or when all tracks were already present.

## Candidate audio extensions

The scanner currently recognizes AAC, AIFF, FLAC, M4A, MP3, OGG, OPUS, WAV, and WMA. Final playable-format support depends on the selected audio backend and must be confirmed in a later spec.

## Acceptance criteria

1. Dropping one supported file adds it once.
2. Dropping a folder adds supported files from nested folders in deterministic order.
3. Unsupported files and remote URLs are ignored.
4. Re-dropping the same file does not create a duplicate.
5. Multiple drops are processed in drop order and do not freeze the window.
6. The playlist count and scan status reflect the resulting queue.
