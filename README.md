# 32Blit C Examples (Atlas OS Suite)

A concise, self-contained **8-example showcase suite** covering 100% of the **32Blit / Atlas OS C SDK** — consolidated from the original 33 ports (which remain preserved at git tag **`v-legacy-33-examples`**).

All examples share a single `common/syscalls.c` and `common/example_ui.h` and build cleanly against **`My32Blit_AtlasOs/kernel/src`** with zero external asset bloat.

---

## The 8 Examples (Learning Order)

| # | Example | Replaces (Legacy 33) | SDK Features Covered |
| --- | --- | --- | --- |
| **01** | `01_graphics_lab/` | `sprite-test`, `text`, `palette-cycle`, `palette-swap`, `matrix-test`, `jpeg` | Primitives, alpha blending, clipping, sprite transforms, `3×3` matrices, dynamic palette cycling/swapping, bitmap fonts & alignment |
| **02** | `02_tilemap_worlds/` | `tilemap-test`, `scrolly-tile`, `flight` | `blit_tilemap_t` scrolling, scanline wave transform callbacks, and Mode-7 pseudo-3D perspective flight |
| **03** | `03_effects_3d/` | `doom-fire`, `rotozoom`, `fizzlefade`, `particle`, `logo`, `tunnel`, `voxel`, `raycaster` | 3D particle projection, Doom fire, LFSR fizzlefade, rotozoom, polar tunnel, particle physics, voxel terrain, and DDA 3D raycaster |
| **04** | `04_audio_studio/` | `audio-test`, `waveform-demo`, `piano`, `audio-wave`, `mp3` | All 5 synth waveforms, ADSR, LPF, playable mini piano, 4-track step sequencer, and custom PCM `wave_buffer_callback` |
| **05** | `05_motion_and_input/` | `timer-test`, `tween-test`, `tween-demo`, `tilt` | `blit_timer_t` callbacks, all 5 `blit_tween_t` easing curves, D-pad/joystick, accelerometer tilt sand physics, and haptics |
| **06** | `06_system_and_storage/` | `saves`, `metadata-test`, `profiler-test`, `serial-debug` | Persistent SD saves (`blit_save_data`/`load_data`/`remove_save`), FPS & heap diagnostics, and serial logging |
| **07** | `07_arcade_action/` | `geometry`, `shmup` | Playable Vector Asteroids & Side-Scrolling Shmup with polygon/circle collisions, synth SFX, and saved high scores |
| **08** | `08_platformer_game/` | `platformer` | Complete 2D platformer game template with tilemap physics, coyote-time jumping, patrolling enemies, dynamic torch glow, coins & saves |

Use **`X` / `Y`** inside any multi-mode lab to switch between scenes.

---

## Building All 8 Examples

```powershell
# Build all 8 .blit packages against ../My32Blit_AtlasOs/kernel/src
python scripts/build_examples.py

# Or build a single example
python scripts/build_examples.py --only 03_effects_3d
```

Compiled `.blit` packages are written to `build/<example>/<example>.blit`. Copy any `.blit` to `/games/` on your 32Blit microSD card to run it from the Atlas OS Launcher.
