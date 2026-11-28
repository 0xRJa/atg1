# scripts

Tools for measuring how closely `src/game` matches the original executable. They
compile our C with the original compiler (MSVC 4.2), compare each function against
the original machine code with [objdiff](https://github.com/encounter/objdiff), and
publish the scores as an offline HTML dashboard in `matching/`.

None of this is needed to build or play the SDL port.

## Pipeline

```
 game.exe IDB ──(1) export_game_master.py──► target/game_master.obj
   (in IDA)                                  target/exported_symbols.json
                                                       │
 src/game/*.c ──(2) msvc42_build.bat───────► build/game/*.obj
      │                                                │
      └───────(3) gen_objdiff_config.py ◄──────────────┤
                         │                             │
                         ▼                             ▼
                    objdiff.json ──(4) matching_report.py──► matching/index.html
                                                             matching/report.json
```

Run them in this order. Steps 2 and 4 are the everyday loop.

| # | Script | When | Reads | Writes |
|---|---|---|---|---|
| 1 | `export_game_master.py` | Only when IDA's analysis changes (a function boundary or name is fixed). Run **inside IDA** (Alt+F7) on the analyzed `game.exe` database. | IDA database | `target/game_master.obj`, `target/exported_symbols.json` |
| 2 | `msvc42_build.bat` (root) | After any `src/game` change. | `src/game/*.c`, `*.cpp`, `msvc42_toolchain/` | `build/game/*.obj` |
| 3 | `gen_objdiff_config.py` | After adding, moving or renaming a reconstructed function. `--check` previews without writing. | `//----- (ADDR)` headers in `src/game`, `target/exported_symbols.json`, `build/game/*.obj` | `objdiff.json` (root) |
| 4 | `matching_report.py` | After a build. | `objdiff.json`, `target/`, `build/game/`, `matching_report.html` | `matching/index.html`, `matching/report.json` |

`build_matching_dashboard.bat` in the root runs steps 2 and 4 together. It does
**not** run step 3, so regenerate `objdiff.json` first when functions were added or
renamed:

```
py -3 scripts\gen_objdiff_config.py
build_matching_dashboard.bat                # build objects, then refresh the dashboard
build_matching_dashboard.bat --report-only  # skip the build, reuse build\game (~12 s)
```

## How it works

- **Target side (1).** `export_game_master.py` writes every function IDA recognizes
  in `game.exe` (minus FLIRT library code and thunks) into one COFF object,
  `game_master.obj`. Next to it goes a manifest of each function's address, name and
  size. It never looks at our source, so new C code needs no re-export.
- **Our side (2).** `msvc42_build.bat` compiles each direct `src/game` file with
  `cl /c /O2 /Oi /G5 /GX`. It calls `msvc42_build.ps1`, which
  takes a lock (`out/msvc42-build.lock`) so two builds can't collide. It compiles into
  a temporary `out/msvc42-stage-*` folder, then copies the objects into `build/game`.
- **Pairing (3).** Each function in `src/game` starts with a header comment holding
  its original address, `//----- (0048AEF0) ---`. `gen_objdiff_config.py` looks that
  address up in `exported_symbols.json` to find the original symbol. It pairs that with
  the name of the C function under the header, and writes the pairs into
  `objdiff.json` as each unit's `symbol_mappings`. `__stdcall` functions take their
  `@N` suffix from the compiled object, which is why step 2 comes first.
- **Scoring (4).** `matching_report.py` runs one `objdiff-cli diff` per unit in
  parallel and reads objdiff's own `match_percent` for each function. It weights the
  scores by function size and fills the data into the `matching_report.html` template.
  `objdiff-cli-windows-x86_64.exe` must be in the root or on `PATH`.

Only units directly under `src/game` count toward the total. `platform/`, `main/`,
`system.cpp` and the hand-written-assembly units (`asmutil.c`, `gfx.c`) are listed
separately and never affect the score. See [matching_report.md](matching_report.md)
for the score's meaning, the exclusion groups and all options.
