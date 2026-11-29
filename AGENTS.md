# MaXXXPlayer contributor guide

## Source of truth

- Product behavior and acceptance criteria live in `specs/`.
- Read `specs/001-player-foundation/spec.md` before changing the first milestone.
- Update the relevant spec before implementing behavior that changes user-visible requirements.
- Keep technical decisions in `docs/architecture.md`; add an ADR for decisions that materially change the architecture or dependencies.

## Engineering rules

- Keep startup and the UI thread free of library scans, audio decoding, and waveform analysis.
- Keep audio, metadata, library, and waveform work behind small interfaces so implementations can be replaced without rewriting the UI.
- Do not display fabricated metadata or waveform data. Represent missing, loading, and unavailable values distinctly.
- Add focused tests for behavior introduced or fixed; use the existing CMake/CTest setup.
- Prefer small, dependency-light changes and preserve the Windows-first target unless a spec explicitly changes it.

## Handoff workflow

1. Read the product and architecture docs plus the feature spec being worked on.
2. Select an uncompleted task from that feature's `tasks.md`.
3. Implement and verify the acceptance criteria.
4. Update task status and record any changed decisions in the spec or an ADR.
