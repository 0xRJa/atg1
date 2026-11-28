# msvc42_toolchain

This folder is only needed to rebuild matching objects and compare them with the original game.

The compiler is not included. From a Visual C++ 4.2 install, open `MSDEV` and copy its `BIN`, `INCLUDE`, and `LIB` folders into this directory. `bin\cl.exe` has to be present before the build scripts will run.

From the repository root:

```
msvc42_build.bat
```

That compiles the direct `src\game` sources with MSVC 4.2 (`/c /O2 /Oi /G5 /GX`) and writes `.obj` files to `build\game`. It does not link an executable.

Compare those objects with [objdiff](https://github.com/encounter/objdiff) against `target\game_master.obj`. `gen_objdiff_config.py` regenerates `objdiff.json` from the source headers and `target\exported_symbols.json`.

`build_matching_dashboard.bat` runs the same object build, then refreshes the matching dashboard. The current snapshot is `matching\index.html`.
