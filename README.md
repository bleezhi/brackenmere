# THE LANTERNS OF BRACKENMERE

An original third-person 3D adventure for Nintendo 64, designed around real hardware constraints and the look of a lost 1999 game.

## Build and ROM downloads

GitHub Actions builds a `.z64` ROM on every push and pull request. Download it from the workflow run's **Artifacts** section. Pushing a version tag such as `v0.1.0` also creates a GitHub Release containing the ROM.

For local builds, install the libdragon preview toolchain and SDK, set `N64_INST`, then run `make`. The Makefile emits `brackenmere.z64` in the repository root.

## Playable adventure prototype

The project now has the first complete gameplay loop rather than just a walk-around scene:

- Title screen, exploration, dialogue, pause, and ending states
- Five collectible ember-lanterns placed around the village/forest
- Quest progression: meet the elder, find the five lights, return to the beacon
- Elder NPC with context-sensitive dialogue
- Mist-wraith enemies that pursue Tavi and deal damage
- Three-heart health system, brief damage immunity, and respawn
- Basic world collision for cottages, trees, and the world boundary
- On-screen quest counter, health, prompts, and status messages
- Third-person camera, analog movement, camera orbit and zoom
- Low-poly mesh scenery, flat vertex colors, depth testing, and distance fog

This is the foundation of the adventure, not the finished seven-chapter game. The current playable space is a compact village/forest test area; chapter-specific maps, puzzles, inventory, save data, animation, audio, and expanded NPC/story content remain future work.

## Controls

| Input | Action |
|---|---|
| Control Stick | Move relative to camera |
| A | Talk, collect a lantern, activate the beacon, advance dialogue |
| B | Close dialogue / unpause |
| Start | Begin, pause, or resume |
| C-left / C-right | Orbit camera |
| C-up / C-down | Zoom camera |

## Hardware-first rules

- Prefer low-poly meshes with shared geometry over piles of primitives.
- Remove hidden faces and internal geometry.
- Keep visible triangle counts modest; prototype aims for a few hundred.
- Use vertex colors and flat shading for large surfaces.
- Keep textures small and selective.
- Use fog and area boundaries to control view distance.
- Avoid expensive per-pixel effects and unnecessary translucent layers.
- Profile on real hardware and accurate emulators; PC emulator speed is not a hardware performance guarantee.

## Story

Tavi, a young courier, returns to Brackenmere on the night its ancient beacon goes dark. Five ember-lanterns have vanished, and a strange mist is spreading from the surrounding woods.

Planned chapters: The Last Light, Mossbell Woods, The Sunken Mill, Candlefen, The Hollow Root, The Beacon Above, A Warmer Morning.
