# Wicked Ultimate Development Roadmap

This document tracks the engineering work planned on the `wicked-ultimate/dev` branch.
The upstream Wicked Engine code remains intact until each change is reviewed and tested.

## Baseline confirmed

- The editor is already a native part of the application.
- Existing editor tools include scene/entity editing, transform gizmos, component inspectors, animation, armature, materials, texture painting, terrain tools, profiling, and project/content browsing.
- `PaintToolWindow` already contains vertex sculpting modes (add/subtract), brush radius, power, smoothness, spacing, stabilizer, backface and axis-lock controls.
- The build uses CMake and C++17; the Editor target is built from the Editor sources.
- Jolt Physics and Lua are already included in the engine tree.
- The current branch is `wicked-ultimate/dev`.

## Main gaps to investigate before implementation

1. **Dedicated mesh-editing workflow**: vertex/edge/face selection, extrude, inset, bevel, loop tools, mesh validation and non-destructive operation history.
2. **Production sculpting**: brush falloff and symmetry, mask workflow, smoothing/flatten/crease/inflate brushes, topology-aware deformation, remeshing and multiresolution. Existing add/subtract sculpting is a starting point, not a complete sculpt suite.
3. **Retopology and mesh processing**: quad remesh evaluation, decimation/LOD generation, normals/tangents repair and mesh cleanup.
4. **UV and baking**: unwrap and packing, bake orchestration, normal/AO/curvature outputs and validation.
5. **Material authoring**: node-based material graph, layered PBR authoring and improved viewport feedback.
6. **Unified asset pipeline**: import/export coverage, metadata, thumbnails, dependency tracking and safe project migration.
7. **Editor integration**: coherent tool panels, selection context, undo/redo integration, keyboard shortcuts and accessibility.
8. **Reliability and performance**: automated tests, profiling baselines, large-mesh stress tests and Windows build validation.

## Implementation rules

- Keep all workflows inside the Wicked Ultimate editor; do not require launching Blender.
- Prefer small, reviewable changes that preserve upstream functionality.
- Evaluate each third-party dependency for license, maintenance, platform support, ABI/API compatibility and build impact before adoption.
- Do not copy GPL Blender implementation code into this codebase. Reimplement independent functionality or use compatible libraries after license review.
- Keep project files and user assets stable; destructive mesh operations must have undo support.
- Measure performance and correctness instead of claiming parity with another engine without benchmarks.

## Milestones

### M0 — Baseline and architecture
- [x] Confirm editor and build structure.
- [x] Identify existing paint/sculpt implementation.
- [ ] Inventory mesh data structures, mesh component editing paths and editor undo serialization.
- [ ] Establish a reproducible Windows build and test baseline.

### M1 — Sculpting foundation
- [ ] Separate sculpt state and brush settings from the general paint tool.
- [ ] Add deterministic brush falloff and reusable brush evaluation.
- [ ] Add symmetry and non-destructive preview.
- [ ] Add smooth, flatten, inflate and crease operations with undo/redo.
- [ ] Add automated tests for brush influence and mesh bounds.

### M2 — Mesh editing
- [ ] Add component selection modes and safe topology operations.
- [ ] Add extrude, inset and bevel with undo/redo.
- [ ] Add mesh validation and repair reporting.

### M3 — Pipeline
- [ ] UV tools and packing.
- [ ] Baking workflow.
- [ ] Retopology/remesh and LOD evaluation.
- [ ] Material graph and layered PBR workflow.

## Current status

Only repository inspection and this roadmap have been committed so far. No Windows executable has been built in this environment yet. Each milestone must be compiled and tested before it is marked complete.
