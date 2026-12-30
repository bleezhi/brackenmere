# THE LANTERNS OF BRACKENMERE

An original third-person 3D adventure for Nintendo 64, designed around real hardware constraints and the look of a lost 1999 game.

## Build and ROM downloads

The GitHub Actions workflow builds a .z64 ROM on every push and pull request. Download it from the workflow run's Artifacts section. Pushing a version tag such as v0.1.0 also creates a GitHub Release containing the ROM.

For local builds, install the libdragon preview toolchain and SDK, set N64_INST, then run make. Output: build/brackenmere.z64.

## Current prototype

- 320x240, 16-bit framebuffer
- libdragon preview OpenGL path
- Depth-tested triangle meshes
- Low-poly evergreen trees, tapered cottages, beacon tower and player model
- Shared mesh data for repeated props; no block-prop placeholders
- Third-person follow camera
- Analog-stick movement
- C buttons orbit and zoom
- Distance fog and back-face culling

## Hardware-first rules

- Prefer low-poly meshes with shared geometry over piles of primitives.
- Remove hidden faces and internal geometry.
- Keep visible triangle counts modest; prototype aims for a few hundred.
- Use vertex colors and flat shading for large surfaces.
- Keep textures small and selective.
- Use fog and area boundaries to control view distance.
- Avoid expensive per-pixel effects and unnecessary translucent layers.
- Profile on real hardware and accurate emulators; PC emulator speed is not a hardware performance guarantee.

## Controls

| Input | Action |
|---|---|
| Control Stick | Move relative to camera |
| C-left / C-right | Orbit camera |
| C-up / C-down | Zoom camera |

## Story

Tavi, a young courier, returns to Brackenmere on the night its ancient beacon goes dark. Five ember-lanterns have vanished, and a strange mist is spreading from the surrounding woods.

Chapters: The Last Light, Mossbell Woods, The Sunken Mill, Candlefen, The Hollow Root, The Beacon Above, A Warmer Morning.
