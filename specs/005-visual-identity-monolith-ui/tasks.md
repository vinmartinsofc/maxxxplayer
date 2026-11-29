# Tasks: 005-visual-identity-monolith-ui

## Phase 1: Design Tokens & Theme Foundation
- [x] **T01** Create centralized theme token definitions (`ThemeTokens.h` / `Theme.qml`) with `bg.canvas` (`#0A0B0D`), `bg.artworkOverlay`, `bg.rowHover`, `border.hairline`, `text.primary` (`#F4F5F7`), `text.muted` (`#7A808A`), and `accent.playhead` (`#7DD3FC`).
- [x] **T02** Configure font loading and fallback hierarchy (geometric sans-serif for UI/titles; monospace for `BPM`, `KEY`, and timeline counters).
- [ ] **T03** Remove legacy stacked card containers (`QFrame` / `GroupBox` rounded borders) from the main window layout.

## Phase 2: Custom Frameless Window Chrome (Windows-First)
- [ ] **T04** Implement `FramelessWindow` shell with custom title bar (`MaXXXPlayer` wordmark, `MUSIC PLAYER` subtitle, and minimize/maximize/close buttons).
- [ ] **T05** Implement native Windows `WM_NCHITTEST` handling (or Qt6 `startSystemMove` / `startSystemResize`) so borderless window dragging, edge resizing, and Windows Aero Snap work natively.

## Phase 3: Panoramic Now-Playing Stage & Ambient Blur
- [ ] **T06** Build the top-tier Now-Playing layout: left square cover slot, center-left track title/artist stack, and compact `BPM` / `KEY` telemetry pills.
- [ ] **T07** Implement off-UI-thread downscaled thumbnail blur (`<= 96x96 px`) on track change and render the subdued ambient backdrop with the `#0A0B0D` contrast overlay.
- [ ] **T08** Implement distinct visual states for metadata pills: empty (`BPM --` / `KEY --`), pending analysis (`BPM …`), tag value (`128 BPM`), and estimated value (`~ 128 BPM`).
- [ ] **T09** Build minimalist circular transport controls (previous, solid `#F4F5F7` play/pause button, next) aligned beneath the waveform.

## Phase 4: Edge-to-Edge Waveform & Borderless Playlist
- [ ] **T10** Refactor waveform widget to render edge-to-edge without outer box borders, drawing cached peak bars in `#7DD3FC` (played) and muted white (unplayed) with a crisp vertical needle cursor and `1px` dotted empty-state baseline.
- [ ] **T11** Add monospace elapsed/total timeline labels (`01:24 / 03:48` and `--:-- / --:--` when empty) aligned below the waveform.
- [ ] **T12** Restyle playlist view into an open, borderless list separated from the top stage by a single `1px` hairline divider, with subtle row hover (`rgba(255, 255, 255, 0.04)`) and active-track indicator.

## Phase 5: Brand Icon & Verification
- [ ] **T13** Export `MX` (top-left) / `Player` (bottom-right) diagonal icon assets as crisp SVG and multi-resolution Windows `.ico` (`16px`, `32px`, `48px`, `256px`) and bind via Windows `.rc` resource file and `QGuiApplication::setWindowIcon`.
- [ ] **T14** Verify cold-start responsiveness, 60+ FPS waveform scrubbing, high-DPI scaling (100%–150%), and contrast legibility across bright and dark album covers.