"""Regenerate objdiff.json from the //----- (ADDR) headers in src/ (no IDA needed).

    py -3 scripts/gen_objdiff_config.py           # rewrite objdiff.json
    py -3 scripts/gen_objdiff_config.py --check   # show what would change, write nothing

Run it after adding, moving or renaming reconstructed functions. Each header's
address is looked up in target/exported_symbols.json (the IDA export of
target/game_master.obj), which gives the original name; the function defined
after the header gives the current name.

symbol_mappings is {"_<name in game_master.obj>": "_<name in our object>"}, the
direction objdiff and the repo's matching tools read it.

Finding the function after a header skips blank lines, comments (including
commented-out old versions), preprocessor lines (#pragma, #ifdef), and static or
__inline helper definitions placed between the header and the real function.
__stdcall functions get their @N decoration from the compiled object in build/
when it exists.
"""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parent.parent
HEADER = re.compile(r"//-----\s*\(([0-9A-Fa-f]{8})\)[^\n]*")
SIGNATURE = re.compile(r"[\w\*\s]*?\b([A-Za-z_]\w*)\s*\(")
HELPER = re.compile(r"(static\s+)?(__inline|__forceinline|inline)\b")


def skip_braces(content, pos):
    """Position just past the {...} block (or ;) that ends the declaration at pos."""
    depth = 0
    n = len(content)
    while pos < n:
        c = content[pos]
        if content.startswith("//", pos):
            pos = content.find("\n", pos)
            pos = n if pos < 0 else pos
            continue
        if content.startswith("/*", pos):
            end = content.find("*/", pos + 2)
            pos = n if end < 0 else end + 2
            continue
        if c == ";" and depth == 0:
            return pos + 1
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return pos + 1
        pos += 1
    return n


def is_declaration(content, pos):
    """True for a prototype or variable (';' before any '{'), e.g. a forward declaration."""
    semicolon, brace = content.find(";", pos), content.find("{", pos)
    return semicolon >= 0 and (brace < 0 or semicolon < brace)


def function_after(content, pos):
    """Name of the function defined after a header, or None if another header comes first."""
    n = len(content)
    while pos < n:
        while pos < n and content[pos] in " \t\r\n":
            pos += 1
        line_end = content.find("\n", pos)
        line_end = n if line_end < 0 else line_end
        line = content[pos:line_end]
        if line.startswith("//"):
            if HEADER.match(line):
                return None
            pos = line_end + 1
        elif line.startswith("/*"):
            end = content.find("*/", pos + 2)
            pos = n if end < 0 else end + 2
        elif line.startswith("#"):
            pos = line_end + 1
        elif HELPER.match(line) or is_declaration(content, pos):
            pos = skip_braces(content, pos)
        else:
            m = SIGNATURE.match(content, pos)
            return m.group(1) if m else None
    return None


def scan_sources(src):
    """{address: (name, unit)} for every header under src/ (.c and .cpp)."""
    found, duplicates = {}, []
    for path in sorted(src.rglob("*.c")) + sorted(src.rglob("*.cpp")):
        unit = path.relative_to(src).as_posix()
        content = path.read_text(encoding="utf-8", errors="ignore")
        for match in HEADER.finditer(content):
            name = function_after(content, match.end())
            if name is None:
                continue
            address = int(match.group(1), 16)
            if address in found:
                duplicates.append((address, found[address], (name, unit)))
            found[address] = (name, unit)
    return found, duplicates


def object_symbols(path):
    """External symbol names in a COFF object, or an empty set if it doesn't exist."""
    try:
        data = path.read_bytes()
    except OSError:
        return set()
    table, count = struct.unpack_from("<II", data, 8)
    strings = table + count * 18
    names, i = set(), 0
    while i < count:
        raw, value, section, kind, storage, aux = struct.unpack_from("<8sIhHBB", data, table + i * 18)
        if raw[:4] == b"\0\0\0\0":
            offset = struct.unpack_from("<I", raw, 4)[0]
            raw = data[strings + offset:data.index(b"\0", strings + offset)]
        if storage == 2:
            names.add(raw.rstrip(b"\0").decode("ascii", "replace"))
        i += 1 + aux
    return names


def base_symbol(name, symbols):
    """_name, or the compiled _name@N for __stdcall functions."""
    plain = "_" + name
    if plain in symbols or not symbols:
        return plain
    decorated = [s for s in symbols if re.fullmatch(re.escape(plain) + r"@\d+", s)]
    return decorated[0] if len(decorated) == 1 else plain


def generate(root):
    manifest = json.loads((root / "target/exported_symbols.json").read_text(encoding="utf-8"))
    exported = {int(s["address"], 16): s["name"] for s in manifest["symbols"]}
    headers, duplicates = scan_sources(root / "src")
    by_unit = defaultdict(dict)
    unknown = []
    for address, (name, unit) in headers.items():
        if address not in exported:
            unknown.append((address, name, unit))
            continue
        by_unit[unit][address] = (exported[address], name)
    units = []
    for unit in sorted(by_unit):
        base = Path("build") / Path(unit).with_suffix(".obj")
        symbols = object_symbols(root / base)
        mappings = {"_" + original: base_symbol(name, symbols)
                    for original, name in sorted(by_unit[unit].values())}
        units.append({"name": unit, "target_path": manifest["target_obj"],
                      "base_path": base.as_posix(), "symbol_mappings": mappings})
    config = {"min_version": "0.4.0", "custom_make": "build.bat", "build_base": False,
              "build_target": False, "units": units}
    unmapped = sorted(set(exported) - set(headers))
    return config, unknown, duplicates, unmapped


def describe_changes(old, new):
    old_units = {u["name"]: u.get("symbol_mappings", {}) for u in old.get("units", [])}
    new_units = {u["name"]: u.get("symbol_mappings", {}) for u in new["units"]}
    lines = []
    for unit in sorted(set(old_units) | set(new_units)):
        a, b = old_units.get(unit), new_units.get(unit)
        if a is None:
            lines.append(f"  + unit {unit} ({len(b)} functions)")
        elif b is None:
            lines.append(f"  - unit {unit} ({len(a)} functions)")
        else:
            for key in sorted(set(a) | set(b)):
                if a.get(key) != b.get(key):
                    lines.append(f"  {unit}: {key}: {a.get(key)} -> {b.get(key)}")
    return lines


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check", action="store_true", help="report differences from objdiff.json; write nothing")
    parser.add_argument("--project", type=Path, default=ROOT)
    args = parser.parse_args()
    root = args.project.resolve()
    output = root / "objdiff.json"
    config, unknown, duplicates, unmapped = generate(root)
    old = json.loads(output.read_text(encoding="utf-8")) if output.exists() else {}
    changes = describe_changes(old, config)

    total = sum(len(u["symbol_mappings"]) for u in config["units"])
    print(f"{len(config['units'])} units, {total} functions mapped; "
          f"{len(unmapped)} exported functions have no header in src/ (library, platform reference, unknown).")
    thunks = [name for _, name, _ in unknown if name.startswith("j_")]
    if thunks:
        print(f"{len(thunks)} thunk header(s) skipped (the IDA export leaves out thunks): {', '.join(thunks)}")
    for address, name, unit in unknown:
        if name.startswith("j_"):
            continue
        print(f"Warning: {unit}: header 0x{address:08X} ({name}) is not a function start in "
              f"exported_symbols.json; check the address or re-export from IDA.", file=sys.stderr)
    for address, first, second in duplicates:
        print(f"Warning: header 0x{address:08X} appears twice: {first[0]} ({first[1]}) and "
              f"{second[0]} ({second[1]}); the second wins.", file=sys.stderr)
    if not changes:
        print("objdiff.json is up to date.")
        return 0
    print(f"{len(changes)} change(s):" if args.check else f"Writing objdiff.json, {len(changes)} change(s):")
    print("\n".join(changes))
    if args.check:
        return 1
    newline = "\r\n" if b"\r\n" in (output.read_bytes() if output.exists() else b"") else "\n"
    with open(output, "w", encoding="utf-8", newline=newline) as stream:
        json.dump(config, stream, indent=2)
        stream.write("\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
