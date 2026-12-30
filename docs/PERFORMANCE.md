# N64 performance and polygon budget

These are authoring targets, not measured guarantees. Actual limits depend on material changes, RSP transform cost, RDP fill rate, overdraw, texture bandwidth, and memory use.

| System | Initial target |
|---|---:|
| Output | 320x240 |
| Framebuffer | 16-bit |
| Frame rate | stable 20 FPS baseline |
| Visible world geometry | 500-900 triangles in ordinary areas |
| Hero model | 150-350 triangles |
| Common prop | 20-80 triangles |
| Large landmark | 100-250 triangles |

## Modeling rules

- Silhouette-first meshes; remove hidden faces and internal geometry.
- Triangulate deliberately; avoid unnecessary subdivisions.
- Share meshes between instances; position with transforms.
- Use vertex colors and flat shading for broad surfaces.
- Keep UV seams and material splits low.
- Use fog and visibility boundaries to avoid drawing the entire world.
- Enable back-face culling for closed opaque meshes.
- Avoid large transparent foliage cards and expensive blended layers.
- Profile on real hardware and accurate emulators before raising budgets.

Ares is recommended by libdragon for accurate hardware-focused development. Performance on a PC emulator is not a substitute for testing the N64 RSP/RDP limits.
