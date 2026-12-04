# Feature: Playback session restoration

Status: In progress

## Goal

Restore the last playback session when MaXXXPlayer is reopened.

## Behavior

- On a normal application close, save the ordered playlist paths, selected track, playback position, and whether playback was active.
- On the next launch, restore the queue and selected track without delaying the initial window.
- Resume at the saved position and restore the prior playing or paused state once the media is ready.
- If saved files are missing, offer to search a user-selected folder recursively for files with matching names. Keep the queue order and substitute matches; skip files that remain unavailable.
- Report skipped files in the playlist status.
- Keep automatic session state separate from user-managed M3U8 playlists.

## Acceptance criteria

1. Closing and reopening preserves the playlist order and current track.
2. The current track resumes at its saved position and prior playing/paused state.
3. Missing files prompt the user with an option to select a folder to search; matches are restored in their original queue positions.
4. Declining/canceling the search restores available tracks and reports unavailable entries without blocking window startup.

## Out of scope

- Recovering a session after a crash or power loss.
- Searching network locations or matching files by metadata/content.
