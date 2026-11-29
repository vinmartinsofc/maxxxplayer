# Feature: Panoramic monolith UI and MaXXX brand identity

Status: In progress

## Goal

Replace the generic stacked-card prototype layout with a distinctive, ultra-lightweight panoramic monolith UI ("Direction 2") and apply the official MaXXX diagonal visual identity (`MX` / `Player`) while preserving instant startup and low CPU/GPU overhead in C++ and Qt6.

## User experience

- The main window uses a custom frameless title bar (`FramelessWindowHint`) integrating the `MaXXXPlayer` wordmark, domain label (`MUSIC PLAYER`), and native-feeling window controls (minimize, maximize/restore, close).
- The stacked rounded boxes (`QFrame`/`GroupBox` cards) are replaced by a borderless panoramic two-tier layout:
  - **Top tier (Now-Playing Stage):** Unified obsidian surface (`#0A0B0D`) displaying the square album artwork on the left, bold track title and muted artist metadata in the center-left, compact telemetry pills (`BPM` and `KEY`), an edge-to-edge precision waveform with timeline timestamps (`elapsed / total`), and minimalist circular transport controls.
  - **Bottom tier (Playlist Queue):** Open, borderless tabular track list separated from the top stage by a single `1px` hairline divider (`rgba(255, 255, 255, 0.07)`).
- When album artwork is present, a pre-blurred, low-resolution ambient layer renders behind the Now-Playing stage under a dark contrast overlay (`rgba(10, 11, 13, 0.82)`), keeping foreground text and waveform sharp.
- Empty, pending, tag-backed, and calculated metadata states remain visually distinct:
  - Empty state displays a neutral geometric cover placeholder, `"No track selected"`, `BPM --`, `KEY --`, and a `1px` dotted baseline in the waveform area.
  - Calculated/estimated values use a tilde prefix (`~ 128 BPM`) to distinguish estimates from embedded tag values.
- Application icon follows the MaXXX diagonal system: compact `MX` signature in the top-left corner and bold `Player` domain label in the bottom-right corner over a matte obsidian background (`#0A0B0D`) with an ice-cyan (`#7DD3FC`) waveform accent.

## Visual tokens and typography

- **Surface tokens:** `bg.canvas` (`#0A0B0D`), `bg.artworkOverlay` (`rgba(10, 11, 13, 0.82)`), `bg.rowHover` (`rgba(255, 255, 255, 0.04)`), `border.hairline` (`rgba(255, 255, 255, 0.07)`).
- **Text & accent tokens:** `text.primary` (`#F4F5F7`), `text.muted` (`#7A808A`), `accent.playhead` (`#7DD3FC`).
- **Typography:** Clean geometric sans-serif for brand/track titles; monospace font for `BPM`, `KEY`, and timeline timestamps (`01:24 / 03:48`) to reinforce technical precision.

## Performance and quality requirements

- Window chrome, theme tokens, and empty-state layout must render on the first frame without waiting for disk I/O, image decoding, or audio analysis.
- Ambient album-art blur must be computed off the UI thread on a downscaled thumbnail (`<= 96x96 px`) once per track change and scaled smoothly by Qt, avoiding per-frame shader or Gaussian blur overhead.
- Custom waveform painting (`QPainter` / `QQuickPaintedItem`) must draw from cached peak arrays using solid `QPen` strokes, maintaining smooth 60+ FPS scrubbing without allocations inside `paintEvent`.
- Custom frameless window must preserve Windows native behaviors: Aero Snap, drag-to-move title bar, edge resize handles, and taskbar minimize/restore.

## Acceptance criteria

1. The application launches into the borderless panoramic monolith layout with zero visible stacked card containers.
2. Custom frameless title bar supports dragging, double-click maximize/restore, edge resizing, and Windows Snap.
3. Loading a track with embedded artwork displays the subdued blurred backdrop while maintaining WCAG-compliant contrast on title, telemetry pills, and waveform.
4. Empty (`BPM --`), analyzing (`BPM …`), tag-read (`128 BPM`), and estimated (`~ 128 BPM`) states are visually unambiguous.
5. Waveform scrubbing and playback cursor updates remain responsive with negligible CPU/GPU overhead.
6. Executable, window title bar, and Windows taskbar display the `MX` / `Player` diagonal icon cleanly at 16x16, 32x32, and 256x256 resolutions.

## Out of scope for this milestone

- Multiple user-selectable color themes (e.g., Synthwave or light mode).
- User-customizable layout docking or detachable panels.
- Real-time frequency spectrum analyzer (FFT bars) or animated shader visualizers.