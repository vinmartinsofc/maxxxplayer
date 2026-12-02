# ADR 0002: Package Windows releases with Inno Setup

Status: Accepted

## Context

The Windows CMake build deploys Qt and compiler runtime files beside the executable, but that output directory is not an end-user installer and contains build artifacts.

## Decision

Use Inno Setup to create a versioned Windows setup executable. A PowerShell script stages the release executable and its runtime dependencies in a temporary directory, then invokes Inno Setup to create a per-user installer.

## Consequences

- Users can install without administrator privileges or a separate Qt installation.
- Inno Setup 6 is required on the machine that builds the installer; it is not a runtime dependency.
- The packaging stage is isolated from build and test outputs.
- MSI/MSIX packages and automatic update functionality are not part of this installer.
