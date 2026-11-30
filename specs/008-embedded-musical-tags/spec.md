# Feature: Embedded BPM and musical-key tags

Status: Implemented

## Goal

Prefer BPM and musical key values embedded in local audio files, falling back to best-effort audio estimates only when tags are absent.

## Initial format scope

- ID3v2 text tags in MP3 files: `TBPM` and `TKEY`.
- FLAC Vorbis comments: `BPM`/`TBPM` and `KEY`/`INITIALKEY`/`MUSICAL_KEY`.
- Vorbis comments in Ogg Vorbis and Opus files using `BPM`/`TBPM` and the same key field names.
- Other containers/codecs keep using the existing estimates until their metadata format has dedicated tests.

## Behavior

- Parse tags in the existing worker-side analysis path, never on the UI thread.
- Accept only valid BPM values from 1 through 300; reject malformed and out-of-range values.
- Normalize unambiguous musical key names to the player notation (`C`, `F#m`, `A#`, etc.).
- Tag values take precedence over estimates and render without `~`; fallback estimates retain `~`.
- Missing/invalid tags fall back independently: a tagged BPM may coexist with an estimated key.
- Cache tag and estimate values with the existing file fingerprint.

## Acceptance criteria

1. Synthetic ID3v2, FLAC, Vorbis, and Opus metadata fixtures produce expected BPM/key values.
2. Invalid, missing, and out-of-range values are rejected and use estimates instead.
3. Cached tag data is invalidated when the source fingerprint changes.
4. Tag parsing does not block the UI and stale results cannot update another track.

## Limitations

- MP4 `ilst`, WMA/ASF, and arbitrary user-defined ID3 frames are not supported in this increment.
- Camelot/Open Key values are not interpreted unless an unambiguous mapping is implemented and tested.
