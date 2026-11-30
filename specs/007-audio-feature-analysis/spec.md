# Feature: BPM and musical-key estimation

Status: Implemented

## Goal

Estimate tempo and musical key for tracks without embedded values, without blocking playback or the UI.

## Behavior

- Analyze decoded mono PCM asynchronously while waveform peaks are generated.
- Estimate BPM from periodic positive changes in a short-window energy envelope. Restrict results to a plausible 60-200 BPM range and return no estimate when the signal is too weak or ambiguous.
- Estimate pitch class from windowed FFT chroma, then compare rotated major/minor profiles. Return a key only when confidence is sufficient.
- Cache results with the existing waveform cache and invalidate them when file size or modification time changes.
- Keep provenance explicit: BPM/key estimates render with a `~` prefix; unavailable or uncertain values remain `--`.
- Late analysis results for a previous track must not replace the current track's metadata.

## Acceptance criteria

1. A fixture with regular synthetic beat pulses estimates its known tempo within 2 BPM.
2. A synthetic C-major tone fixture resolves to C or a closely related, explicitly confidence-gated result; silence produces no BPM/key.
3. Re-analysis of an unchanged file reuses cached estimates; changing the file fingerprint invalidates them.
4. Analysis does not block the UI or playback and cancellation continues to work.
5. BPM/key display does not present estimates as tagged facts.

## Limitations

- Tempo and key estimation are best-effort and may be absent on short, noisy, or harmonically ambiguous material.
- Embedded BPM/key tag reading is separate work; estimates must not be mislabeled as tag values.
