# Feature: Playlist queue management

Status: Implemented

## Goal

Let users organize the current playback queue without reopening files or restarting the player.

## Behavior

- Reorder tracks by dragging rows within the playlist; previous/next follows the visible order.
- Remove one or more selected tracks with Delete or the context menu.
- Clear the complete queue from the playlist context menu, including while a folder scan is running.
- Removing the active track stops playback and clears now-playing presentation; removing other tracks does not interrupt playback.
- Removing tracks frees their paths for adding again.
- Keep playlist count and transport controls synchronized after every edit.

## Acceptance criteria

1. Reordering is enabled and transport navigation follows the new row order.
2. Delete removes the selected rows, updates the count, and permits removed paths to be added again.
3. Clearing stops active playback, empties the queue, and ignores results from scans that were already running.
4. Removing a non-active track leaves the active media playing.

## Out of scope

- Saving/loading playlist files.
- Automatic playback of the next row after manually removing the active track.
