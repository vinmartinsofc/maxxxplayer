# Tasks: File navigation, waveform interaction, and player preferences

## Phase 1: File access and shortcuts
- [x] **T01** Add a multi-select Open Music dialog, `Ctrl+O`, deterministic ordering, and autoplay of the first selected track.
- [x] **T02** Add a playlist context action to reveal the selected file in Windows Explorer using the native shell selection API.
- [x] **T03** Bind Space to play/pause/resume from the window and its child widgets.

## Phase 2: Waveform and window behavior
- [x] **T04** Reconcile seekability when a new track loads and verify seeking on successive tracks.
- [x] **T05** Add bounded pointer-anchored waveform zoom and tests.
- [x] **T06** Reduce the default/minimum window dimensions and preserve edge/corner resize behavior.

## Phase 3: Persistent presentation options
- [x] **T07** Add persistent light/dark themes across the player, waveform, and ambient stage.
- [x] **T08** Add persistent configurable artwork blur strengths with background recomputation.
- [x] **T09** Add a playlist visibility toggle that preserves playback and queue state.
- [x] **T10** Add volume control and an `M` mute/unmute button with synchronized state.
- [x] **T11** Clear stale loading status and compact metadata pills; strengthen waveform contrast in light mode.

## Phase 4: Navigation and playlist sizing
- [x] **T12** Add F2 next-track and F1 previous-track shortcuts using existing playback-mode navigation.
- [x] **T13** Replace the fixed playlist divider with a draggable vertical splitter and test resizing.
- [x] **T14** Constrain waveform height in both layouts and prevent overlap with cover artwork during playlist resizing.
