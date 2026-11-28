# Matching dashboard

```
build_matching_dashboard.bat                # build objects, then refresh the dashboard
build_matching_dashboard.bat --report-only  # refresh from the existing objects (~12 s)
py -3 scripts/matching_report.py            # same as --report-only
```

Open `matching/index.html` (single offline file; `report.json` sits next to it).

## What it shows

- **Score**: objdiff's comparison-view `match_percent`, the number the objdiff UI shows,
  weighted by function size. It is a similarity score, not a retail byte check: functions
  that reference globals usually stay just under 100% because `game_master.obj` keeps data
  addresses as raw numbers.
- **Counted**: only units directly under `src/game` (not `system.cpp`, `platform/`, `main/`,
  or the hand-written assembly units `asmutil.c` and `gfx.c`; see `HAND_ASM_UNITS`).
- **Not counted** (listed at the bottom, never in the totals). Every other function in
  `target/game_master.obj` is placed in exactly one group, by address:
  - *Unmapped game code*: has a `//----- (ADDR)` header in a counted source but no
    `objdiff.json` mapping. This is a warning: add the mapping.
  - *Hand-written assembly*: `asmutil.c` and `gfx.c`, assembled from asm in retail.
  - *Platform & system*: mapped to another excluded unit.
  - *MGL library*: defined in `src/game/mgl/mgl.c.txt` (SciTech MGL reference text).
  - *Not reconstructed*: runtime, Mesa GL and unidentified functions.

## How it works

One `objdiff-cli diff` per counted unit, run in parallel (`-j`, default up to 8).
objdiff's one-shot diff always writes every instruction of every symbol (~50 MB per unit),
so the script reads only each symbol's header (name, size, `match_percent`) with a regex
instead of parsing the listings. `objdiff-cli report generate` is not used: its
`fuzzy_match_percent` is a different, more lenient score.

Options: `--strict` (exit 1 on warnings or missing counted objects), `--objdiff PATH`,
`-c key=value` (objdiff setting), `-j N`, `--output DIR`, `--build-failed`.