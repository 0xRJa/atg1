"""Matching dashboard: objdiff scores for every counted src/game unit (stdlib only).

Run after building objects (msvc42_build.bat). Writes matching/report.json and
matching/index.html (offline, single file) in the project root.

Scores are objdiff's own comparison-view match_percent (the number the objdiff UI
shows), from one `objdiff-cli diff` per counted unit. objdiff's one-shot diff always
writes every instruction of every symbol (tens of MB per unit), so the scores are
read from each symbol header with a regex instead of parsing the listings, and the
units run in parallel.

Only units directly under src/game count (system.cpp, platform/, main/ excluded, and
the hand-written assembly units in HAND_ASM_UNITS).
Every function in the master object is placed in exactly one group, by address:
  counted unit        mapped in objdiff.json to a counted unit
  Hand-written asm    mapped to a HAND_ASM_UNITS file
  Platform & system   mapped to another excluded unit
  Unmapped game code  has a //----- (ADDR) header in a counted source but no mapping
                      (fix objdiff.json; reported as a warning)
  MGL library         defined in src/game/mgl/mgl.c.txt (reference text, not built)
  Not reconstructed   everything else (runtime, Mesa GL, unidentified)
Nothing outside the counted units affects the totals.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parent.parent
MGL_REFERENCE = 'src/game/mgl/mgl.c.txt'
# Retail assembled these from hand-written asm (unaligned addresses MSVC 4.2 never emits);
# the C versions stay portable and are not expected to match. gfx.c's one compiled
# function, Gfx_Vram_LoadTileAnimationFrames, is excluded with the rest of the file.
HAND_ASM_UNITS = {'asmutil.c', 'gfx.c'}
HEADER = re.compile(r'^//-----\s*\(([0-9A-Fa-f]{8})\)', re.M)
# Header of one function symbol in objdiff's diff JSON. The score, when the symbol
# was paired, comes before the (huge) instruction list.
SYMBOL = re.compile(
    rb'\{"name":"([^"]*)"(?:,"address":"\d+")?,"size":"(\d+)","flags":\{[^}]*\},'
    rb'"kind":"SYMBOL_FUNCTION"(?:,"target_symbol":\d+)?(?:,"match_percent":([-0-9.eE+]+))?,"instructions"')


def unit_path(name):
    parts = name.replace('\\', '/').split('/')
    if parts[0].lower() == 'src':
        parts = parts[1:]
    if parts and parts[0].lower() == 'game':
        parts = parts[1:]
    return parts


def counted_unit(name):
    parts = unit_path(name)
    return len(parts) == 1 and parts[0].lower() != 'system.cpp' and not hand_asm_unit(name)


def hand_asm_unit(name):
    parts = unit_path(name)
    return len(parts) == 1 and parts[0].lower() in HAND_ASM_UNITS


def source_path(project, name):
    return project / 'src' / 'game' / Path(*unit_path(name))


def header_addresses(path):
    try:
        text = path.read_text(encoding='utf-8', errors='replace')
    except OSError:
        return set()
    return {int(a, 16) for a in HEADER.findall(text)}


def display_name(symbol):
    name = symbol[1:] if symbol.startswith('_') else symbol
    return re.sub(r'@\d+$', '', name)


def summarize(rows):
    size = sum(r['size'] for r in rows)
    return {'functions': len(rows), 'bytes': size,
            'percent': sum(r['size'] * r['percent'] for r in rows) / size if size else 0.0,
            'exact': sum(r['percent'] >= 100 for r in rows),
            'over99': sum(r['percent'] >= 99 for r in rows)}


def parse_scores(payload):
    """Target-side function scores from `objdiff-cli diff` JSON: {name: (size, percent|None)}."""
    end = payload.find(b'},"right":{')
    end = len(payload) if end < 0 else end
    return {m.group(1).decode(): (int(m.group(2)), float(m.group(3)) if m.group(3) else None)
            for m in SYMBOL.finditer(payload, 0, end)}


def find_cli(project, requested):
    candidates = [requested] if requested else ['objdiff-cli', 'objdiff-cli-windows-x86_64.exe']
    for name in candidates:
        found = shutil.which(name) or (str(project / name) if (project / name).is_file() else None)
        if found is None and requested and Path(requested).is_file():
            found = str(Path(requested).resolve())
        if found:
            return found
    raise ValueError(f'Cannot find objdiff CLI{": " + requested if requested else ""}. Use --objdiff PATH.')


def diff_unit(cli, project_dir, unit, overrides):
    command = [cli, 'diff', '-p', str(project_dir), '-u', unit, '-o', '-']
    for override in overrides:
        command += ['-c', override]
    result = subprocess.run(command, capture_output=True)
    if result.returncode != 0:
        raise ValueError(f'objdiff diff failed for {unit}: {result.stderr.decode(errors="replace").strip()}')
    return parse_scores(result.stdout)


def build_report(project, config, manifest, scores, missing_objects):
    """Pure grouping step (tested without objdiff). scores: {unit: {target: (size, pct|None)}}."""
    sizes = {'_' + s['name']: int(s['size']) for s in manifest}
    addresses = {'_' + s['name']: int(s['address'], 16) for s in manifest}
    owner = {}
    for unit in config['units']:
        for target, current in unit.get('symbol_mappings', {}).items():
            if target in owner:
                raise ValueError(f'Duplicate symbol ownership: {target} ({owner[target][0]}, {unit["name"]})')
            owner[target] = (unit['name'], current)
    warnings = []
    units, platform, hand_asm = [], [], []
    for unit in config['units']:
        name = unit['name']
        counted = counted_unit(name) and source_path(project, name).is_file()
        rows = []
        for target, current in unit.get('symbol_mappings', {}).items():
            if target not in sizes:
                warnings.append(f'{name}: {display_name(target)} is mapped but not in the reference object')
                continue
            row = {'name': display_name(current), 'address': f'{addresses[target]:08X}', 'size': sizes[target]}
            if counted:
                size, percent = scores.get(name, {}).get(target, (sizes[target], None))
                row.update(size=size, percent=percent or 0.0)
                if name not in missing_objects and percent is None:
                    warnings.append(f'{name}: objdiff did not pair {display_name(target)} (check the symbol name)')
            else:
                row['unit'] = name
            rows.append(row)
        if counted:
            rows.sort(key=lambda r: r['address'])
            units.append({'name': name, 'built': name not in missing_objects, 'rows': rows, **summarize(rows)})
        elif hand_asm_unit(name):
            hand_asm.extend(rows)
        else:
            platform.extend(rows)
    for name in sorted(missing_objects):
        if counted_unit(name):
            warnings.append(f'{name}: no compiled object (build failed?); its functions count as 0%')

    game_headers = set()
    for unit in config['units']:
        if counted_unit(unit['name']) or hand_asm_unit(unit['name']):
            game_headers |= header_addresses(source_path(project, unit['name']))
    mgl_headers = header_addresses(project / MGL_REFERENCE)
    unmapped, mgl, other = [], [], []
    for target, size in sizes.items():
        if target in owner:
            continue
        row = {'name': display_name(target), 'address': f'{addresses[target]:08X}', 'size': size}
        if addresses[target] in game_headers:
            unmapped.append(row)
        elif addresses[target] in mgl_headers:
            mgl.append(row)
        else:
            other.append(row)
    if unmapped:
        warnings.append(f'{len(unmapped)} reconstructed function(s) are missing from objdiff.json: '
                        + ', '.join(r['name'] for r in unmapped[:10]) + (' ...' if len(unmapped) > 10 else ''))
    excluded = [
        {'key': 'unmapped', 'title': 'Unmapped game code',
         'note': 'Has a //----- header in a counted source file but no objdiff.json mapping. Fix the mapping.',
         'rows': unmapped},
        {'key': 'asm', 'title': 'Hand-written assembly',
         'note': 'asmutil.c and gfx.c: assembled from hand-written asm in retail, kept as portable C. Not counted.',
         'rows': hand_asm},
        {'key': 'platform', 'title': 'Platform & system',
         'note': 'Mapped to platform/, main/ or system.cpp. Not compiled by msvc42_build.bat, not counted.',
         'rows': platform},
        {'key': 'mgl', 'title': 'MGL library',
         'note': 'Third-party SciTech MGL, kept as reference text in src/game/mgl/mgl.c.txt. Not counted.',
         'rows': mgl},
        {'key': 'other', 'title': 'Not reconstructed',
         'note': 'Runtime, Mesa GL and unidentified functions with no source. Not counted.',
         'rows': other},
    ]
    for group in excluded:
        group['rows'].sort(key=lambda r: r['address'])
        group.update(functions=len(group['rows']), bytes=sum(r['size'] for r in group['rows']))
    counted_rows = [r for u in units for r in u['rows']]
    return {'summary': summarize(counted_rows), 'units': units, 'excluded': excluded,
            'warnings': warnings, 'missing_objects': sorted(m for m in missing_objects if counted_unit(m))}


def capture(project, cli, overrides, jobs):
    config = json.loads((project / 'objdiff.json').read_text(encoding='utf-8'))
    manifest = json.loads((project / 'target/exported_symbols.json').read_text(encoding='utf-8'))['symbols']
    missing, work = set(), []
    for unit in config['units']:
        unit['target_path'] = str((project / unit['target_path']).resolve())
        base = (project / unit['base_path']).resolve() if unit.get('base_path') else None
        if base is None or not base.is_file():
            missing.add(unit['name'])
            unit.pop('base_path', None)
        else:
            unit['base_path'] = str(base)
            if counted_unit(unit['name']) and source_path(project, unit['name']).is_file():
                work.append(unit['name'])
    (project / 'out').mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='matching-', dir=project / 'out') as temporary:
        # A private copy with absolute paths; the project's objdiff.json is never edited.
        (Path(temporary) / 'objdiff.json').write_text(json.dumps(config), encoding='utf-8')
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            results = pool.map(lambda name: diff_unit(cli, temporary, name, overrides), work)
            scores = dict(zip(work, results))
    return build_report(project, config, manifest, scores, missing)


def render(report):
    template = Path(__file__).with_name('matching_report.html').read_text(encoding='utf-8')
    # The data sits in an inert JSON script block; symbol text cannot close it.
    data = json.dumps(report, ensure_ascii=True, separators=(',', ':')).replace('<', '\\u003c')
    return template.replace('/*REPORT_DATA*/', data)


def read_revision(project):
    git = shutil.which('git')
    if git is None:
        return ''
    try:
        result = subprocess.run([git, 'rev-parse', '--short', 'HEAD'], cwd=project, capture_output=True, text=True)
    except OSError:
        return ''
    return result.stdout.strip() if result.returncode == 0 else ''


def publish(path, content):
    """Write via copy (Windows viewers may deny rename over an open file), then verify."""
    payload = content.encode('utf-8')
    with tempfile.NamedTemporaryFile(dir=path.parent, prefix=path.name + '.', suffix='.tmp', delete=False) as stream:
        stream.write(payload)
        temporary = Path(stream.name)
    try:
        for attempt in range(10):
            try:
                shutil.copyfile(temporary, path)
                if path.read_bytes() != payload:
                    raise OSError(f'Output changed while publishing {path}')
                return
            except OSError:
                if attempt == 9:
                    raise
                time.sleep(0.1)
    finally:
        temporary.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--project', type=Path, default=ROOT)
    parser.add_argument('--output', type=Path, help='output directory (default: PROJECT/matching)')
    parser.add_argument('--objdiff', help='objdiff-cli executable path or name')
    parser.add_argument('--title', default='atg1')
    parser.add_argument('-c', '--config', action='append', default=[], help='objdiff setting key=value')
    parser.add_argument('-j', '--jobs', type=int, default=min(8, os.cpu_count() or 4),
                        help='parallel objdiff runs (default: up to 8)')
    parser.add_argument('--strict', action='store_true', help='exit 1 if there are warnings or missing objects')
    parser.add_argument('--build-failed', action='store_true', help='mark the snapshot as from a failed build')
    args = parser.parse_args()
    project = args.project.resolve()
    output = args.output.resolve() if args.output else project / 'matching'
    started = time.time()
    try:
        cli = find_cli(project, args.objdiff)
        version = subprocess.check_output([cli, '--version'], text=True).strip()
        report = capture(project, cli, args.config, max(1, args.jobs))
        report.update(title=args.title, generated=datetime.now(timezone.utc).isoformat(timespec='seconds'),
                      revision=read_revision(project), settings=args.config, build_failed=args.build_failed,
                      objdiff=version)
        output.mkdir(parents=True, exist_ok=True)
        publish(output / 'report.json', json.dumps(report, indent=1))
        publish(output / 'index.html', render(report))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f'Report failed: {error}', file=sys.stderr)
        return 1
    s = report['summary']
    print(f'{s["percent"]:.2f}% match, {s["over99"]:,} of {s["functions"]:,} functions over 99% '
          f'({s["exact"]:,} at 100%) '
          f'({time.time() - started:.1f}s)')
    print(f'HTML: {output / "index.html"}')
    for warning in report['warnings']:
        print(f'Warning: {warning}', file=sys.stderr)
    return 1 if args.strict and (report['warnings'] or report['missing_objects']) else 0


if __name__ == '__main__':
    raise SystemExit(main())
