# Feature: Shuffle and repeat playback

Status: Implemented

## Goal

Provide predictable sequential, shuffled, and repeat playback without changing the editable queue order.

## Behavior

- Shuffle can be toggled independently from repeat mode; both preferences persist across launches.
- Shuffle selects a different track and avoids repeating tracks until the current queue has been visited.
- Previous follows the shuffle history; next replays forward history before choosing a new random track.
- Repeat cycles through Off, All, and One.
- Repeat All wraps sequential navigation and begins a new shuffle pass after all tracks have played.
- Repeat One restarts the current track at end-of-media; manually selecting Previous or Next still navigates.
- With Repeat Off, end-of-media does not wrap or repeat; a completed shuffle pass stops.
- Reordering the queue preserves navigation by track identity, and removed entries are skipped in history.

## Acceptance criteria

1. Shuffle and repeat controls are available and report their active state accessibly.
2. Shuffle next never immediately selects the current track, and Previous returns to the preceding shuffled track.
3. Repeat All wraps at the queue boundary; Repeat One restarts the current track at end-of-media.
4. Repeat Off stops at the end of the queue, including after a complete shuffle pass.
5. Queue order remains unchanged by shuffle, and both settings persist across application restarts.

## Out of scope

- Crossfading, gapless transitions, and weighted/randomized playlists.
- Persisting shuffle history between application sessions.
