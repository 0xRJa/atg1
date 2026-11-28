# atg1

**A Topdown Game 1** — a decompilation of the original PC game running through a new SDL3 host.

`src/game` is reconstructed from the original Win32 binary. The goal is to match that executable's behavior, then keep the game playable on a modern toolchain.

You still need a copy of the game data. This repo does not ship those files. The intended source is the 2003 Classics freeware rerelease (data + `Music`); the original 1997 retail disc works too, minus bundled radio WAVs.

---

## Layout

| Path | What it is |
|---|---|
| `src/game` | Decompiled original game logic. Match the 1997 binary. |
| `src/sdl` | SDL3 host: window, input, frame pace, hardware present path, Miles/Redbook stubs. Freely modify. |
| `src/game/platform` | Audio, CD/Redbook, video, netlobby shims used by both hosts. |
| `src/game/main/main.c` | Original `WinMain` (registry, DirectPlay, intro movie). Not linked into `atg1_sdl`. |
| `msvc42_toolchain/` | Optional MSVC 4.2 tree for objdiff matching. Gitignored except `readme.md`. |

Functions in `src/game` are tagged with their virtual address:

```c
//----- (0048AEF0) --------------------------------------------------------
void Crane_Tick(int craneIdx)
```

That number is the VA in the original exe.

---

## Building

For a standalone HTML dashboard of objdiff matching progress, run
`py -3 scripts/matching_report.py` and open `matching/index.html`.
See [matching report usage and pipeline options](scripts/matching_report.md).

**x86 is the working build.** x64 configures with the same CMake flags so the pointer-width errors are visible; it is not expected to run yet.

Visual Studio (CMake):

- Configs from `CMakeSettings.json`: **x86-Debug** and **x86-Release** (`msvc_x86`), plus **x64-Debug** and **x64-Release** (`msvc_x64`). Ninja.
- First configure downloads the pinned SDL3 3.4.20 release tarball (SHA-256 checked, see `CMakeLists.txt`) and builds it static (`SDL_SHARED=OFF`). Needs network once.
- Target: `atg1_sdl`.

Debug vs Release (from `CMakeLists.txt`):

| | Debug | Release |
|---|---|---|
| ASan | `/fsanitize=address` | off (so it runs without `clang_rt.asan_*.dll`) |
| CRT debug map | `_CRTDBG_MAP_ALLOC` | off |
| `/analyze` | on | off |
| Optimize | default Debug | `/O2` plus `/Oi /Gy /Gw /GL`, link `/LTCG /OPT:REF /OPT:ICF` |
| Symbols | default | `/Zi` + `/DEBUG:FULL` (PDB, no codegen change) |

Shared MSVC flags: `/W4 /sdl`, extra conversion/truncation/sign-mismatch/uninit warnings, `/we4013` (undefined function is an error).

---

## Running

Copy `atg1_sdl.exe` into a folder **next to** `GTADATA` (retail used `gtawin\`; Classics has `WINO\`; `gtaexe\` is fine too) and run it from there. Asset paths are still `..\gtadata\...`.

**Classics (2003 freeware)** is the easy path: that install already has `GTADATA\` and a sibling `Music\` with the radio WAVs. Drop the exe in a folder beside those two.

**1997 retail** is the same layout without `Music\` (`gtadata\` + `gtawin\`). Radio is silent unless a `Music\` folder is present (Classics WAVs, or a CD rip of `Track1.wav` … `Track10.wav` — not required).

Classics `GTADATA\player_a.dat` is **1044 bytes** (`0x414`); 1997 retail is **1009** (`0x3F1`). The 2003 rebuild widened a couple of bytes to DWORDs and padded names 15→16 (see [Daniel Marschall’s layout](https://misc.daniel-marschall.de/spiele/gta1/savegame.html)). On load we convert Classics→1997 and overwrite the file so the next boot is native. A 1009-byte file loads as-is. Anything else is ignored and defaults are rewritten.

The SDL host does **not** parse `argv`. There is no `-window` / `-nosound` command line. Flags below are compile-time defines, env vars, `atg.ini`, or F-keys.

CD check is forced off in the SDL host. Registry is not read. Language comes from `atg.ini` (default English). Controls are hardcoded (see [Controls](#controls)). The main menu has an **ATG1** row for port settings.

---

## Playing London 1969

1. Set up the port with the base GTA1 data as described above. Copy your **London 1969** data into `GTADATA\uk`, preserving its files and subfolders. That directory should directly contain `missuk.ini`, `Style001.g24`, `uk.cmp`, `enguk.fxt`, and the London fonts and other assets.
2. In `atg.ini` beside the executable, set:

   ```ini
   campaign=london
   ```

   If both campaigns are installed, you can also switch through **ATG1 → Campaign** in the main menu. Switching restarts the port. Set `campaign=retail` to return to GTA1.
3. For London music, rip your CD's audio tracks as **16-bit stereo PCM WAV** and put them in `Music\UK`. Use the original CD track numbers **2–16**; track 1 is data. Filenames are flexible: `02 - Title.wav`, `Track 02.wav`, `audio2.wav`, and `London-song12.wav` all work. MP3 and FLAC are not supported. Missing London tracks fall back individually to GTA1 music when available.
4. Run `atg1_sdl.exe` from its executable folder as usual, then select a character and play.

Example layout:

```text
GTA/
├── GTAWIN/
│   ├── atg1_sdl.exe
│   └── atg.ini
├── GTADATA/
│   ├── ...base GTA1 data...
│   └── uk/
│       ├── missuk.ini
│       ├── Style001.g24
│       ├── uk.cmp
│       └── ...other London data and subfolders...
└── Music/
    ├── Track1.wav ... Track10.wav   (Classics music, if installed)
    └── UK/
        ├── 02 - Title.wav
        ├── 03 - Music.wav
        └── ...through CD track 16...
```

London imports its original `GTADATA\uk\player_a.dat` into a separate `player_sdl.dat` for the port; the original London player file is preserved.

## Playing London 1961

Install GTA1 and London 1969 as above, then copy the 1961 pack into the same
`GTADATA\uk` directory, preserving its filenames and `audio` subfolder. In
particular, keep **both** `Style001.g24` (1969) and `Sty001.g24` (1961).
The pack supplies `missuke.ini`, `uke.cmp`, `enguke.fxt`, `f_logoe0.raw` through
`f_logoe7.raw`, `cut0e.raw`, `cut00e.fon` through `cut04e.fon`, and `audio\0e.wav`.
Keep `MC.CMP` for the multiplayer map.

In `atg.ini` beside the executable, set:

```ini
campaign=london61
```

Alternatively, cycle **ATG1 → Campaign** to **London 1961**; switching restarts
the port. Run `atg1_sdl.exe` from its executable folder as usual. Use
`campaign=london` for 1969 or `campaign=retail` for GTA1.

1961 runs as a separate campaign and uses the London music folder described
above. Progress is stored separately in `GTADATA\uk\player_61_sdl.dat`;
an original 404-byte `player_e.dat` is imported if present. Original profile
files and 1969 progress are preserved. The supplied 1961 pack uses English text.

Support includes the 1961 mission script commands, its five-layer animated
cutscene and subtitles, and London menu/results layouts. Script-enabled
drive-bys use the selected weapon: pistol, machine gun, rocket launcher or
flamethrower. Holding fire repeats shots at the selected weapon's cadence;
releasing stops firing. Drive-by firing state and cooldowns are tracked separately
from the driver pedestrian so stale on-foot state cannot block a car shot.

A complete mission playthrough and the latest drive-by fix still need live
verification. Multiplayer is mapped but has not been playtested.

---

## Compile-time flags

Set from CMake on `atg1_sdl`:

| Define | Where | Meaning |
|---|---|---|
| `ATG_ENHANCEMENTS` | CMake, always `1` | Optional **host** features that the 1997 binary did not have. Today: GPU present path (`Hw_*` in `hw_render.c`) hooked from `gfx.c` / `game.c`, and F7 input traces gated on `g_DebugInfoLog`. Software raster still runs if hardware is off. |
| `ATG_FIXES` | CMake, always `1` | Narrow safety patches where the original is genuinely wrong or the reconstruction cannot keep the original memory layout. See below. |
| `_CRT_SECURE_NO_WARNINGS` / `_CRT_NONSTDC_NO_WARNINGS` | CMake MSVC | `fopen` / POSIX names. |
| `ATG_COMP_ALL` | unset | Original Miles, Smacker, and DirectPlay path in `src/game/platform`. Left off for `atg1_sdl` and `msvc42_build.bat`. |

`ATG_FIXES` currently covers:

- **Collision** — `MacroCell_SafeGet`: 128×128 occupancy neighbors off the map edge read as empty instead of OOB.
- **Cheats** — name compare is case-insensitive (original compared bytes including case; menu font looks uppercase anyway).
- **CD radio** — Liberty bikes used playback mode 9, past a 9-row track matrix, and smashed following BSS. Index is clamped / wrapped.
- **Frame wait** — Miles 70 Hz timer is replaced with `Platform_WaitFrameTicks` (SDL). Same 3-tick cadence; see F8.

`SCANLINE_TABLE_SIZE` is **5000** in this tree (original 1700) so off-screen wall interpolators at higher window sizes do not walk off the scanline table. `Gfx_GetScanline` also clamps.

Do not use `ATG_FIXES` / `ATG_ENHANCEMENTS` as a dumping ground for gameplay tweaks. If the listing already does the weird thing, keep the weird thing.

---

## Runtime options

### `atg.ini`

The working directory is searched for `atg.ini`. If the file is missing, the port creates it. Renderer and language are read from that file only (no `ATG_RENDERER` env var). The **ATG1** main-menu page writes the file as soon as a value changes. Unknown keys are kept. Controls are the ten gameplay actions. The values are the scancodes stored in `g_ControlKeyMappings` (extended keys such as arrows are the pre-adjust value, so Left is `203`). F7–F11 are host keys and never arrive as a bind.

| Key | Values | Default |
|---|---|---|
| `campaign` | `retail`, `london`, or `london61` | Auto-detected; prefers GTA1 when multiple data sets are installed |
| `renderer` | `software` or `hardware` (also accepts `hw` / `3dfx` / `gpu` / `1`) | hardware |
| `widescreen` | `off` or `on` | off. Fixed 4:3 or 16:9 gameplay; applies on entering a city |
| `tiles` | `linear` or `nearest` (`bilinear` is accepted as `linear`) | linear. Hardware opaque building tiles only; sprites, HUD, and the world-target scale stay as they are |
| `steadier_cam` | `off`, `half`, or `full` | off. Half uses 90 and full uses 20 in place of the camera extent 160 |
| `language` | `english` / `french` / `german` / `italian` / `japanese` / `special` (or ids `0`–`4`, `99`) | english |
| `bind_steer_left` | scancode `1`–`255` | `203` (Left) |
| `bind_steer_right` | scancode `1`–`255` | `205` (Right) |
| `bind_accelerate` | scancode `1`–`255` | `200` (Up) |
| `bind_brake` | scancode `1`–`255` | `208` (Down) |
| `bind_handbrake` | scancode `1`–`255` | `57` (Space) |
| `bind_enter_exit` | scancode `1`–`255` | `28` (Enter) |
| `bind_attack` | scancode `1`–`255` | `29` (Ctrl) |
| `bind_next_weapon` | scancode `1`–`255` | `44` (Z) |
| `bind_prev_weapon` | scancode `1`–`255` | `45` (X) |
| `bind_horn` | scancode `1`–`255` | `56` (Alt) |
| `ATG_FRAME_STATS` | `1` / `on` / `true` / `yes` | off (also toggleable with F9). Environment variable, not an ini key. |

```ini
renderer=hardware
widescreen=off
tiles=linear
steadier_cam=off
language=english
```

Japanese needs files the North American / Classics data set does not ship. Copy `japanese.fxt`, `kanji.idx`, and `kanji.bit` into `GTADATA` and set `language=japanese`. In-game text then uses the kanji font. Menus still have a few problems from this executable (a later Japanese publisher build may have changed the code): city names are drawn through `UI_RenderText`, which stays on the Latin font, so they come out as exclamation marks; mission titles in `japanese.fxt` are still the English names; and two menu labels in that file (`Public Enemies Ranking`, `%s Best Level Points`) are longer than their boxes and spill across the screen. `japlogo.rat` is present in that data set and is not loaded.

Hardware path (`ATG_ENHANCEMENTS`): world primitives go through SDL textures; HUD is still a software overlay composited on top. Opaque building tiles sample with linear filtering unless `tiles=nearest`. Color-key sprites stay nearest so index 0 does not smear, and the world-target and HUD filters do not follow this setting. `Hw_TryPresent` skips the CPU texture upload when a hardware frame was submitted. The menu stays on the software framebuffer; a renderer change applies the next time a city starts. Uploaded tiles are dropped when the level frees its graphics banks, so a tile-filter change applies to the next city.

The ATG1 menu's **Widescreen** row selects fixed 4:3 (Off, the default) or fixed 16:9 (On) for both renderers. Resizing, maximizing and F11 fullscreen retain the selected aspect, with centered black bars wherever required. Widescreen preserves the vertical world view, reveals more at the sides, and moves width-relative HUD elements to the wider edges. Menus and movies remain 4:3. The 640x480 startup/minimum window size is unchanged; small windows scale down the minimum 864x486 widescreen canvas. The original 65x65 tile projection cache and its safety clamps remain in place, so extreme zoom-out can still limit terrain coverage.

### F-keys

`SDLToPS2Scancode` sends F1–F6 and F12 into `Player_DispatchCommand`. F7–F11 are eaten by the SDL host and never become game scancodes, so they also cannot be bound in the controls menu. Original per-player chat (F1–F3), the frame-rate governor (F8), and the in-game video menu (F11) are left unbound.

Printed at startup for the host keys:

```
F7 input log  F8 23.3/24  F9 stats  F10 vsync  F11 fullscreen
```

| Key | Where | Action |
|---|---|---|
| **F1** | Game (original F4) | Everyone chat prompt (`->:`) on the pager. Opens in a DirectPlay session, including a solo host. Does nothing in single-player. |
| **F2** | Game (original F7) | Replay the pager line last marked finished, from the left edge. No effect while a chat prompt is open. |
| **F3** | Game (original F9) | Force the location banner to redraw. |
| **F4** | Game (original F10) | Replay the current radio-dispatch banner. |
| **F5** | Game + host | Pause / unpause in single-player. Shows a generated city map, player/respray/bomb-shop markers, and mission statistics; suspends or resumes audio. |
| **F6** | Game | Advance / restart the music track. Ignored while paused. |
| **F7** | Host | Toggle `g_DebugInfoLog` (verbose input / player traces). |
| **F8** | Host | Toggle frame pace: original **70 Hz × 3 = 23.333 fps** vs **72 Hz × 3 = 24 fps** (~2.9% fast, 5:1 on a 120 Hz panel). Default is original. |
| **F9** | Host | Toggle present stats on stdout (dt, wait, blit, vsync wait, miss count, hw vs sw path). |
| **F10** | Host | Toggle vsync (`SDL_SetRenderVSync`). Default **on**. Mixer wait still caps the tick; vsync only changes speed if draw+present overshoots the 3-tick budget. |
| **F11** | Host | Borderless desktop fullscreen. Letterboxing is preserved. |
| **F12** | Game | Restart the current level. Only while developer mode is on (off in the SDL `SetDebugOptions` blob; the name cheat can turn it on). |

Esc still opens the quit confirm, or closes the video-options overlay if that is already up. Other developer-mode keys (numpad camera nudge, frame-skip, freeze, vehicle overlay) stay in `Player_DispatchCommand` (`0042F070`) and are not on F-keys.

On the pause map, **left-click** to place or move a waypoint and **right-click**
to clear it. A separate blue arrow using the original game's sprite and positioning
code points towards the waypoint during gameplay;
mission arrows keep their own targets. Waypoints reset on level changes/restarts.
The schematic is generated from the loaded map: blue water, pale roads, grey
pavements, green ground and dark building footprints. Cranes are marked **C**.
No external map images are required. The map and waypoint arrow work with both renderers.

Window is 640×480, resizable, nearest-neighbor, letterboxed. Minimum size 640×480.

---

## Controls

Original read 10 scancodes from the registry. The SDL host hardcodes them (then `Input_RemapKeysToActions` applies `g_InputTranslationTable = {0,1,2,3,4,6,5,8,9,7}`, which swaps fire ↔ enter and next-weapon ↔ horn to match the 1997 action indices):

| Key | Action |
|---|---|
| Left / Right | Steer |
| Up / Down | Accelerate / brake |
| Space | Handbrake |
| Enter | Enter / exit vehicle |
| Left Ctrl | Attack / fire |
| Z / X | Next / previous weapon |
| Left Alt | Horn / fart / burp |

Menu: arrows, Enter, Esc, Backspace, typing for the name field.

---

## Debug options blob

`Game_Init` / original `WinMain` both call `SetDebugOptions` with the same 43 integers. SDL currently uses:

```
1, 0, 1, 1, 0, 1, 1, 1, 1, 1,
0, 0, 1, 0, 1, 0, 0, 0, 1, 0,
0, 0, 1, 1, 0, 0, 0, 0, 0, 0,
0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0
```

Mapped fields that actually store (others were unreferenced BSS in the listing and are commented out in `SetDebugOptions`):

| Arg | Value | Global |
|---|---|---|
| 0 | 1 | `g_CinematicMovieMode` |
| 2 | 1 | `g_MultiplayerSplitScreen` |
| 3 | 1 | `g_bIsAudioEnabled` |
| 5 | 1 | `g_LevelPursuitEngineEnabled` |
| 6 | 1 | `g_RenderDynamicEntitiesFx` |
| 7 | 1 | `g_RenderSpritesEnabled` |
| 8 | 1 | `g_DebugOptionTogglePolice` |
| 12 | 1 | `g_RenderMapEnabled` |
| 13 | **0** | `g_bMultiplayerOrCmdMode` (0 → load `player_a.dat` / menus, not skip-to-game) |
| 15 | 0 | `g_bReplayPlaybackRequested` |
| 19 | 0 | `g_TrafficDebugLoggingEnabled` |
| 20 | 0 | `g_IsDemoAttractModeActive` |
| 22 | 1 | `g_TickGameObjectsEnabled` |
| 23 | 1 | `g_DirectPlayEnabled` (network is stubbed) |
| 24 | **0** | `g_IsDeveloperGameModeActive` |
| 32 | 1 | `g_RenderOverlayToggle` |
| 33–42 | 0 | vehicle overlay, police-off, infinite lives, wanted debug, max points, item bundle, demo timer |

Flip these in `src/sdl/game_bridge.c` if you need a debug boot (developer keys, overlays, skip menus via `g_bMultiplayerOrCmdMode`).

Language IDs (`InitLanguageSettings`): `0` English, `1` French, `2` German, `3` Italian, `4` Japanese (`kanji.bit` / `.idx`), `99` `special.fxt`.

---

## Matching the original binary

### Day-to-day (listing)

When changing `src/game`:

1. Read the function’s `//----- (00xxxxxx) -----` address.
2. Compare with ASM at that VA (`0048AEF0` style).
3. If C already matches the ASM, do not “fix” odd original behavior.
4. If C diverges, treat it as a transposition error and make C match the listing.
5. Logic / OOB fixes only when the original is genuinely wrong (buffer overrun, use of uninitialized memory that crashes, …), not to modernize gameplay.

Do not refactor `src/game` for style, rename away from known names without cause, or add features the 1997 binary did not have. New behavior belongs in `src/sdl` or behind `ATG_ENHANCEMENTS`.

### objdiff (MSVC 4.2)

To compare compiled `.obj` bytes against `target/game_master.obj`:

0. `target/game_master.obj` holds the original game's code, so it is not in the repo. Generate it once by running `scripts/export_game_master.py` inside IDA on your own analyzed `game.exe` database. `target/exported_symbols.json` is included. See [scripts/README.md](scripts/README.md) for the full pipeline and order.
1. Copy MSVC 4.2 `MSDEV` `BIN`, `INCLUDE`, and `LIB` into `msvc42_toolchain/` (see that folder’s readme).
2. Run `msvc42_build.bat` (`cl /c /O2 /Oi /G5 /GX`). Objects land in `build/game/`. This script sets up the toolchain itself and compiles every direct `src/game/*.c` and `*.cpp` file. It returns a nonzero exit code if any file fails; it does not link an executable.
3. Diff with [objdiff](https://github.com/encounter/objdiff) using `objdiff.json`.

`compat_stdint.h` exists so the same `.c` can compile as C99 (SDL host) and as MSVC 4.2 C/C++ (`bool` as 4-byte `int`, etc.).

---

## Common decompilation bugs

Most crashes in this port are reconstruction artifacts, not original-game bugs. The listing is packed MSVC 4.2; decompiler and humans both guess wrong.

### 1. Loop bound = “pointer &lt; next BSS symbol” (most common)

The 1997 linker packed globals back-to-back. Compilers emitted:

```asm
mov  ecx, offset g_CranePool.grabbedVehicleId
add  ecx, 3Ch          ; sizeof(LevelCrane)
cmp  ecx, offset g_AnimatedBarrierPool.triggerId
jb   short loop
```

That is “iterate `g_CranePool[4]`”. Decompiler identifies it as `p += 15; while (p < &g_AnimatedBarrierPool[0].triggerId)`.

In this C translation those arrays are **not** adjacent (`g_TexturePassableTable` and others sit in between), and ASan poisons the gaps. The loop walks off the pool and ASan reports a global-buffer-overflow “N bytes after” some unrelated global.

**Fix:** index `for (i = 0; i < N; ++i)` where `N` and `sizeof` match the original walk (count how many strides fit between the two BSS labels in the listing). Same pattern already rewritten in crane init, `Crane_ValidateYardIntegrity`, and `Crane_Tick`. Remaining `while (p < &nextGlobal)` / `TODO: < g_Foo[N]` comments are the hunt list (`sound.c`, `vehicle.c`, `renderstate.c`, HUD widgets, …).

Sanity check: `end - start` in the listing divided by the `add` immediate must equal the array length.

### 2. Integer width / signedness

`mov ax, …` is 16-bit; decompiler often types the local as `int`. High bytes then leak into comparisons, array indices, and `Vehicle_GetFromId`. Watch `HIBYTE` / `SLOWORD` / `SHIWORD` / `__int16` vs `int`.

### 3. Pointer reconstruction (`physics[-1]`, `HIBYTE(p->field)`)

A displacement that decompiler attached to the wrong struct field. Classic: `*(int*)((char*)&g_CranePool[0].targetGridX + v7)` is a byte offset into the pool, not a new field. Confirm against the listing’s `[esi+nn]` and `#pragma pack(1)` structs.

### 4. Missed branches / swapped locals

MSVC 4.2 reuses `eax` aggressively. A `jge` vs `jg` or two locals swapped in the C is enough to desync a crane, a mission, or a collision query. If gameplay feels “almost right,” diff the listing, don’t invent a design tweak.

### 5. Struct packing

`#pragma pack(push, 1)` is load-bearing (`AnimatedBarrierNode.triggerId` at +24 is why the crane walk compared to `.triggerId` rather than the barrier array base). Player weapon ammo TODOs (`wantedLevel + slot + 3`) and script object stride `0x1D` are the same class: if the struct is wrong, every indexed store is wrong.

### What not to “fix”

Odd original behavior that the listing actually does (unreachable `sys_FatalEngineError` defaults, `jmp Audio_StopAll` vs a cluster of audio wrappers, FAQ cheat punctuation, 23.333 fps) stays. `ATG_FIXES` is for original overruns and host-imposed layout (ASan, no Miles timer), not for making 1997 nicer.

---

## What the SDL host stubs

Linked from `src/sdl/stubs.c` / `ail_stubs.c` / `redbook_bridge.c`:

- DirectPlay is a UDP lobby in `src/sdl/net_bridge.c` (LAN browse, 4 players). `g_DirectPlayEnabled` stays 1.
- Intro movie (`GTADATA\movie.smk`, or `GTADATA\uk\movie.smk` for London) plays before the menu. Any key except Left Alt, or a mouse button, skips it. A missing file is skipped.
- Real Miles Sound System; audio is SDL streams + WAV, Redbook is WAV-in-`Music`.
- Joystick calibration UI; keyboard path is live.

`src/game/main/main.c` remains as the original startup reference. It is not part of `atg1_sdl`.

---

## Known listing mismatches (audit)

Not a complete bug list:

- `UI_DrawVideoOptionsMenu` (`00470400`) never calls `Font_GetLineHeight` for glyph blit height; Kanji path can be the wrong height. This is retail behavior (the reconstruction matches the listing), not a transposition error.

