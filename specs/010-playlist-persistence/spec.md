# Feature: M3U8 playlist persistence

Status: Implemented

## Goal

Save and reopen the current queue as a portable UTF-8 M3U8 playlist.

## Behavior

- Save the current row order to an `.m3u8` file using an atomic write.
- Write paths relative to the playlist location when possible; use absolute paths when necessary.
- Load absolute and playlist-relative local paths, ignoring blank lines and M3U comments such as `#EXTM3U` and `#EXTINF`.
- Skip missing and unsupported files and report how many entries were skipped.
- Opening a playlist replaces the current queue, uses the existing asynchronous file scan, and starts the first playable entry.
- Provide Open/Save actions in the Options and playlist context menus, with `Ctrl+Shift+O` and `Ctrl+S` shortcuts.
- This feature only persists playlists when the user explicitly saves an M3U8 file; automatic playback-session restoration is specified separately.

## Acceptance criteria

1. Saving and reopening a playlist preserves order and Unicode paths.
2. Relative references resolve from the playlist's directory; absolute references remain usable.
3. Missing and unsupported entries are skipped with a visible status message.
4. Open replaces the queue, while a failed playlist read leaves the current queue unchanged.
5. Saving uses a temporary file and does not leave a partial playlist on write failure.

## Out of scope

- Extended M3U metadata (`#EXTINF`) writing.
- Network streams and remote URLs.
- Automatically exporting the queue to an M3U8 file on exit; local playback-session state is handled separately.
