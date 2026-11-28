"""
Run this INSIDE IDA (File > Script file..., or Alt+F7) against the
already-analyzed game.exe IDB.

This script does NOT look at your C source at all. It exports every
function IDA's own analysis has already recognized - the whole database,
not just ones you've written a C implementation for - into a single COFF
object (target/game_master.obj) plus a manifest (address, name, size) of
what made it in. Functions IDA has flagged as library code (FLIRT-matched
CRT/STL/exception-handling functions, shown in blue in IDA's Functions
window) or thunks are excluded, since those aren't part of the game's own
code. That decoupling is deliberate: since IDA already knows about every
function in the whole EXE, a newly-written C header for an address IDA
already recognized needs zero re-export. You only need to re-run this
script when IDA's own analysis changes - a function boundary gets fixed,
something new gets identified, a name changes in IDA - never just because
you wrote or moved C code. See gen_objdiff_config.py for the half of this
that DOES care about your C source: it scans your headers and cross-
references them against this manifest by address.

For each function, it extracts the exact bytes IDA considers part of it
(including any contiguous tail chunks, e.g. inline jump tables), trims
trailing inter-function alignment padding, and packs everything tightly
into that one COFF object.

CRITICAL: this version also patches relative branches and adds relocations.
The bytes we extract were correct in the *original* EXE's layout, but a
call/jmp/jcc rel32 instruction encodes a *relative* displacement from the
next instruction. Once the target function is repacked next to completely
different neighbors, that baked displacement decodes to garbage (you'll see
nonsense addresses like "call ffff1550" in objdiff). To fix this, every
such instruction has its displacement zeroed and a proper COFF relocation
added instead, pointing at a symbol for the real target (reusing one of our
own exported function symbols if the target is also in this object, or a
synthesized absolute symbol using IDA's own name for it otherwise).
Absolute data references (e.g. "mov eax,[g_SomeGlobal]") aren't corrupted
the same way - their encoded value is already correct - so when the
target is one of our own exported functions we still add a symbol +
relocation for a clean name. But for references to anything else (the
common case - most global variables), we deliberately do NOT create a
relocation or symbol: giving them a name would mean an IMAGE_SYM_ABSOLUTE
symbol, which - confirmed by direct testing - displays as
"name+full_raw_address" rather than a clean name, actively more
misleading than no name at all. An attempt to fix that display problem by
giving reference symbols a real section instead caused a hard "size out
of section bounds" error and was reverted. Left as a plain, unlabeled raw
address instead: still correct, still useful for comparing bytes, just
not pretty. objdiff's own "Function relocation diffs: None" setting is
the intended way to stop the remaining REL32-side symbol names (call
targets, which still resolve cleanly) from affecting the diff score if
that's ever desired too.

Both REL32 and DIR32 relocations are only ever created after verifying
the raw extracted bytes actually already encode the target we computed:
these bytes came straight from the fully-linked original EXE, so that
must hold true if IDA's operand decode (op.offb/op.addr) was right for
this addressing form. When it doesn't hold, the relocation is skipped
rather than risk pointing at the wrong 4 bytes.

The manifest also lists anything that was skipped, looked suspicious, or
had a gap before the next function that couldn't be confidently resolved
(see "unresolved_gaps" - these are left un-extended rather than guessed
at, so check them in IDA).

This relocation-scanning step is best-effort: instruction decoding and
cross-reference resolution go through IDA's own APIs, but every edge case
can't be guaranteed without testing against your actual database. If a
particular instruction can't be confidently classified it's left alone
(same as before - the extracted byte stays as-is), and any scan failure
for a whole function is caught and logged rather than aborting the export.
Spot-check a few known-tricky functions after running this.
"""

import json
import struct
from pathlib import Path

import idaapi
import ida_funcs
import ida_bytes
import ida_segment
import ida_ua
import idautils
import idc

# ---------------------------------------------------------------------------
# Config - adjust to your project layout
# ---------------------------------------------------------------------------
PROJECT_ROOT = Path(__file__).resolve().parent.parent
TARGET_DIR = PROJECT_ROOT / "target"
OUTPUT_OBJ = TARGET_DIR / "game_master.obj"
MANIFEST_PATH = TARGET_DIR / "exported_symbols.json"

# Flag any exported function bigger than this so you can sanity-check it
# (it may have swallowed a neighboring, un-annotated function).
WARN_LARGE_FUNC_BYTES = 0x4000

# When there's a gap between one function and the next one, only auto-
# absorb it as an inline jump table/padding if genuine code (per IDA's own
# analysis) doesn't start somewhere within this many bytes. Real inline
# jump tables are small; anything needing more than this to resolve is far
# more likely a genuinely separate function or data block, not padding.
# Kept fairly generous since the safety here comes from the ownership
# check in probe_gap() finding a different function almost immediately in
# any genuine "different function" case, not from this cap - the cap only
# matters for a wall of pure data (a big jump table), which this needs to
# be large enough to cover.
MAX_AUTO_ABSORB_BYTES = 1024

IMAGE_REL_I386_DIR32 = 0x06
IMAGE_REL_I386_REL32 = 0x14
IMAGE_SYM_ABSOLUTE = -1
# Note: reference symbols (globals/functions pointed at but not exported
# with their own bytes) use IMAGE_SYM_ABSOLUTE here. An earlier attempt to
# fix a cosmetic display issue (see notes elsewhere in this file/commit
# history) by giving them a real section index instead caused a hard
# "size out of section bounds" error - worse than the cosmetic problem it
# was trying to solve, and that mechanism is shared with the REL32
# fallback path too, so it would have broken working call relocations,
# not just data reference display. Reverted. The remaining cosmetic issue
# (a data reference shows as "symbol+full_address" instead of a clean
# name) is best handled with objdiff's own "Function relocation diffs:
# None" setting rather than fighting COFF/object-crate edge cases further.


def is_valid_target(ea):
    """Guards against IDA's BADADDR sentinel (0xFFFFFFFFFFFFFFFF on modern
    64-bit-capable IDA builds) or anything else that isn't a real in-range
    32-bit address leaking into a relocation - packing that into a 32-bit
    COFF field would raise 'argument out of range' and abort the export."""
    return ea is not None and ea != idaapi.BADADDR and 0 <= ea <= 0xFFFFFFFF


def collect_ida_functions():
    """Every function IDA's own analysis has already recognized, across
    the whole database - not filtered by what you've written C for, but
    excluding anything IDA itself has flagged as library code (FLIRT-
    matched CRT/STL/exception-handling functions - the ones shown in blue
    in IDA's Functions window) or a thunk (a tiny jump-only stub). Neither
    is part of the game's own code, and including them just adds noise to
    the object and manifest. idautils.Functions() already yields function
    addresses in ascending order with no duplicates, so no sorting/dedup
    is needed here (unlike when this came from scanning C headers, which
    could disagree with itself)."""
    entries = []
    excluded = 0
    for addr in idautils.Functions():
        fn = ida_funcs.get_func(addr)
        if fn is not None and (fn.flags & (ida_funcs.FUNC_LIB | ida_funcs.FUNC_THUNK)):
            excluded += 1
            continue
        name = idc.get_func_name(addr) or f"sub_{addr:08X}"
        entries.append((addr, name))
    return entries, excluded


def get_owned_chunks_end(fn):
    """Extend fn's end address to cover any tail chunk that sits immediately
    after it with no gap (typically an inline jump table IDA split into its
    own chunk instead of keeping inside the main one)."""
    chunks = sorted(idautils.Chunks(fn.start_ea))
    end = fn.end_ea
    changed = True
    while changed:
        changed = False
        for c_start, c_end in chunks:
            if c_start == end and c_end > end:
                end = c_end
                changed = True
    return end


def trim_trailing_padding(fn_start, end):
    """Trim a trailing run of raw 0xCC/0x90 bytes from the end of a
    function's byte range. These are inter-function alignment filler that
    a base object freshly compiled from one translation unit will never
    include. This checks raw byte VALUES directly rather than walking
    IDA's defined-instruction heads: padding like this is frequently left
    as undefined bytes (never individually disassembled), in which case
    prev_head() jumps straight past the whole run to the real previous
    instruction and a head-based trim silently does nothing."""
    ea = end
    while ea > fn_start and ida_bytes.get_byte(ea - 1) in (0xCC, 0x90):
        ea -= 1
    return ea


def probe_gap(fn_start, owned_end, next_addr):
    """Look for where a genuinely *different* function starts between
    owned_end and next_addr (capped at MAX_AUTO_ABSORB_BYTES).

    Earlier versions of this check used IDA's is_code flag alone, which
    misclassifies dead-but-disassembled filler (e.g. an unreachable
    epilogue after a call to a function IDA treats as non-returning) as
    "belongs to someone else" and refuses to absorb it, even though it's
    really just part of this function's own tail. What actually matters is
    *ownership*: code is only a stop signal if it's claimed by a function
    with a different start address than ours. Unclaimed code (dead filler)
    and pure data (a jump table) are both safe to keep absorbing.

    Note: is_code is not reliable enough here to also locate where a jump
    table's data actually starts within the absorbed span - IDA sometimes
    marks the whole span, table included, as code. That's handled
    separately in find_jump_table_start(), independent of this function.

    Returns (absorb_to, confident):
      - confident=True, absorb_to > owned_end: safe to absorb up to
        absorb_to.
      - confident=True, absorb_to == owned_end: a different function
        starts immediately - nothing to absorb.
      - confident=False: didn't resolve within the safety window - do NOT
        guess; leave the gap alone and flag it for manual review instead.
    """
    limit = min(next_addr, owned_end + MAX_AUTO_ABSORB_BYTES)
    ea = owned_end
    while ea < limit:
        if ida_bytes.is_code(ida_bytes.get_full_flags(ea)):
            claimant = ida_funcs.get_func(ea)
            if claimant is not None and claimant.start_ea != fn_start:
                return ea, True  # a genuinely different function - stop
            # else: unclaimed or self-claimed dead code - keep going
        ea += 1
    if limit == next_addr:
        return next_addr, True  # scanned the entire gap
    return owned_end, False  # hit the safety cap without resolving


def find_jump_table_start(fn_start, region_start, region_end, code, min_entries=2):
    """Scan an absorbed tail region for where a run of jump-table dwords
    begins. Each entry's raw stored value is already the case handler's
    absolute address - these bytes were extracted straight from the
    fully-linked EXE, so no relative-offset math applies (confirmed by
    manually decoding a real table: the stored dword was exactly
    fn_start + the offset objdiff's base side displays, meaning the base
    side is showing it in a function-relative *display* convention while
    our raw bytes hold the plain absolute value directly).

    Independent of IDA's is_code flag on purpose: IDA sometimes marks the
    whole absorbed span, table included, as code, so is_code can't be used
    to locate where the table starts. Requires at least min_entries
    consecutive valid entries before accepting a candidate start, since a
    real-code dword coincidentally decoding to a plausible in-function
    address is astronomically unlikely (upper 3 bytes would all need to
    happen to be small/zero), and requiring more than one all but rules it
    out entirely."""
    s = region_start
    while s + 4 <= region_end:
        count = 0
        probe = s
        while probe + 4 <= region_end:
            value = struct.unpack_from("<I", code, probe - fn_start)[0]
            if fn_start <= value < s:
                count += 1
                probe += 4
            else:
                break
        if count >= min_entries:
            return s
        s += 1
    return None


def scan_inline_jump_table(fn_start, data_start, data_end, code):
    """From a confirmed start, extract the run of jump-table dwords as
    (local_offset, pointed_to_local_offset, 'DIR32_SELF') tuples. Each
    entry points somewhere *inside this same function* (that's exactly
    what find_jump_table_start already verified), so rather than treating
    it as a reference to some other symbol, it's encoded relative to the
    enclosing function's own start - build_object() relocates it against
    that function's own symbol (which is always valid, unlike the exact
    label address, which is a mid-function location with no symbol of its
    own). Stops at the first dword that doesn't resolve into this same
    function - what typically follows a table like this is a small
    byte-indexed case-lookup array, which isn't address data and is left
    alone (a known remaining gap: that trailing byte array may still not
    render cleanly, since fixing it would need a proper separate data
    section rather than a relocation, which this format doesn't have)."""
    relocs = []
    ea = data_start
    while ea + 4 <= data_end:
        local = ea - fn_start
        value = struct.unpack_from("<I", code, local)[0]
        if fn_start <= value < data_start:
            relocs.append((local, value - fn_start, "DIR32_SELF"))
            ea += 4
        else:
            break
    return relocs


def export_symbols(entries):
    exported = []
    skipped = []
    notes = []
    unresolved_gaps = []

    for idx, (addr, name) in enumerate(entries):
        fn = ida_funcs.get_func(addr)
        if fn is None or fn.start_ea != addr:
            skipped.append({"name": name, "address": f"0x{addr:08X}",
                             "reason": "no IDA function starts exactly at this address"})
            continue

        owned_end = get_owned_chunks_end(fn)
        pre_absorb_end = owned_end

        if idx + 1 < len(entries):
            next_addr = entries[idx + 1][0]
        else:
            seg = ida_segment.getseg(fn.start_ea)
            next_addr = seg.end_ea if seg else owned_end

        if owned_end < next_addr:
            absorb_to, confident = probe_gap(fn.start_ea, owned_end, next_addr)
            if confident and absorb_to > owned_end:
                gap = absorb_to - owned_end
                notes.append(f"{name}: absorbed {gap} extra byte(s) up to 0x{absorb_to:08X} "
                              f"(non-code region before next symbol - likely inline jump table/padding)")
                owned_end = absorb_to
            elif not confident:
                unresolved_gaps.append({
                    "name": name, "address": f"0x{addr:08X}",
                    "gap_start": f"0x{owned_end:08X}", "next_symbol_at": f"0x{next_addr:08X}",
                    "gap_bytes": next_addr - owned_end,
                    "reason": f"no code found within {MAX_AUTO_ABSORB_BYTES} bytes - "
                               "left un-extended, please inspect this range in IDA",
                })
            # else: confident and absorb_to == owned_end -> a different function starts immediately

        trimmed_end = trim_trailing_padding(fn.start_ea, owned_end)
        if trimmed_end < owned_end:
            notes.append(f"{name}: trimmed {owned_end - trimmed_end} trailing int3/nop "
                          f"padding byte(s) - inter-function filler, not part of the function")
        owned_end = trimmed_end
        if pre_absorb_end > owned_end:
            pre_absorb_end = owned_end  # trim ate into what we thought we'd absorbed

        size = owned_end - fn.start_ea
        if size <= 0:
            skipped.append({"name": name, "address": f"0x{addr:08X}",
                             "reason": f"non-positive computed size ({size})"})
            continue
        if size > WARN_LARGE_FUNC_BYTES:
            notes.append(f"{name}: unusually large ({size} bytes) - double check it isn't "
                          f"swallowing a neighboring function")

        code = ida_bytes.get_bytes(fn.start_ea, size)
        if code is None or len(code) != size:
            skipped.append({"name": name, "address": f"0x{addr:08X}",
                             "reason": "failed to read bytes (unmapped segment?)"})
            continue

        extra_relocs = []
        if owned_end > pre_absorb_end:
            try:
                # A function can have more than one switch statement, each
                # with its own inline jump table separated by a byte-indexed
                # case-lookup array. Keep searching past each table found
                # rather than stopping after the first - otherwise a second
                # table (and anything after it) is left undetected and gets
                # disassembled as garbage, same as before this fix existed.
                pos = pre_absorb_end
                while pos < owned_end:
                    jt_start = find_jump_table_start(fn.start_ea, pos, owned_end, code)
                    if jt_start is None:
                        break
                    table_relocs = scan_inline_jump_table(fn.start_ea, jt_start, owned_end, code)
                    if not table_relocs:
                        break
                    extra_relocs.extend(table_relocs)
                    pos = jt_start + len(table_relocs) * 4
                if extra_relocs:
                    notes.append(f"{name}: found {len(extra_relocs)} inline jump-table "
                                  f"entr{'y' if len(extra_relocs)==1 else 'ies'} across the "
                                  f"absorbed tail - relocated so they render as data")
            except Exception:
                pass

        exported.append({"name": name, "address": addr, "size": size,
                          "bytes": bytearray(code), "extra_relocs": extra_relocs})

    return exported, skipped, notes, unresolved_gaps


def scan_relocations_for_function(fn_start, fn_end, code_bytes):
    """Best-effort scan of one function's instructions for:
      - relative call/jmp/jcc targets that leave this function (REL32) -
        the baked displacement is zeroed in code_bytes since it's only
        valid at the original address. A branch that stays *within*
        [fn_start, fn_end) is left completely untouched: this function's
        bytes are copied as one contiguous, unmodified block, so an
        internal branch's displacement is never invalidated by repacking -
        relocating it anyway would incorrectly turn a plain in-function
        offset into a named symbol reference, breaking how objdiff
        displays and diffs internal control flow.
      - absolute memory references (DIR32) - value is already correct, we
        just want a symbol attached so it displays by name

    Returns a list of (local_offset, target_ea, kind) tuples. Never raises;
    anything it can't confidently classify is left untouched.
    """
    relocs = []
    ea = fn_start
    while ea < fn_end:
        insn = ida_ua.insn_t()
        try:
            ilen = ida_ua.decode_insn(insn, ea)
        except Exception:
            ilen = 0
        if ilen <= 0:
            ea += 1
            continue

        try:
            for op in insn.ops:
                if op.type == ida_ua.o_void:
                    break
                if op.type in (ida_ua.o_near, ida_ua.o_far):
                    disp_width = ilen - op.offb
                    is_internal = fn_start <= op.addr < fn_end
                    if disp_width == 4 and is_valid_target(op.addr) and not is_internal:
                        local_off = (ea - fn_start) + op.offb
                        if 0 <= local_off and local_off + 4 <= len(code_bytes):
                            # Sanity-check op.offb/op.addr against the raw
                            # bytes before trusting them: these bytes came
                            # straight from the fully-linked original EXE,
                            # so the stored rel32 MUST already resolve to
                            # op.addr from here. If it doesn't, IDA's
                            # operand decode disagreed with reality for
                            # this addressing form - safer to leave the
                            # instruction untouched than risk zeroing the
                            # wrong 4 bytes.
                            stored_rel = struct.unpack_from("<i", code_bytes, local_off)[0]
                            expected_target = (ea + ilen) + stored_rel
                            if expected_target == op.addr:
                                for i in range(4):
                                    code_bytes[local_off + i] = 0
                                relocs.append((local_off, op.addr, "REL32"))
                    # else: short (rel8) branch, a near branch that stays
                    # within this same function (its displacement is still
                    # correct - we copy this function's bytes as one
                    # contiguous, unmodified block, so internal control flow
                    # is never invalidated by repacking - only branches
                    # leaving the function actually need a relocation), or
                    # an unresolved target - stays untouched either way

            data_targets = list(idautils.DataRefsFrom(ea))
            target_set = set(data_targets)
            for op in insn.ops:
                if op.type == ida_ua.o_void:
                    break
                if op.type in (ida_ua.o_mem, ida_ua.o_displ, ida_ua.o_imm):
                    disp_width = ilen - op.offb
                    if disp_width != 4:
                        continue
                    op_value = op.value if op.type == ida_ua.o_imm else op.addr
                    # Prefer an exact match against IDA's own cross-reference
                    # target when it has one. But don't *require* it - IDA
                    # doesn't always generate a formal data xref for every
                    # addressing form (e.g. base+index+disp32 word-sized
                    # accesses), even though it still resolves the symbol
                    # name in its own disassembly text. Falling back to the
                    # decoded operand value, gated on it actually landing
                    # inside a real loaded segment (a struct-offset constant
                    # relative to a register would essentially never
                    # coincidentally fall in that range), catches those.
                    if op_value in target_set:
                        target = op_value
                    elif len(data_targets) == 1:
                        target = data_targets[0]
                    elif is_valid_target(op_value) and ida_segment.getseg(op_value) is not None:
                        target = op_value
                    else:
                        continue
                    if not is_valid_target(target):
                        continue
                    local_off = (ea - fn_start) + op.offb
                    if 0 <= local_off and local_off + 4 <= len(code_bytes):
                        # Same sanity check as REL32 above: the raw bytes
                        # at this offset must already literally equal
                        # target, since they came straight from the linked
                        # EXE. Catches op.offb being wrong for whichever
                        # addressing form triggers it.
                        stored_value = struct.unpack_from("<I", code_bytes, local_off)[0]
                        if stored_value == target:
                            relocs.append((local_off, target, "DIR32"))
        except Exception:
            pass  # leave this instruction's bytes/refs untouched

        ea += ilen
    return relocs


def resolve_reference_name(ea):
    name = idc.get_name(ea)
    if not name:
        name = f"loc_{ea:08X}"
    return name if name.startswith(("_", "?")) else f"_{name}"


def build_object(exported):
    raw_code = bytearray()
    str_table = bytearray(b"\x00\x00\x00\x00")

    # Pass 1: lay out each exported function's bytes, remembering its
    # offset/size so relocation scanning and the symbol table both have
    # stable offsets to work with.
    func_offsets = {}  # address -> (offset, size)
    for entry in exported:
        func_offsets[entry["address"]] = (len(raw_code), entry["size"])
        raw_code.extend(entry["bytes"])

    # Pass 2: scan every exported function's instructions for relative
    # branches and absolute data references that need a relocation once
    # moved to a new address. Operates through a memoryview so REL32
    # zeroing lands directly in the packed buffer.
    pending_relocs = []  # (section_offset, target_ea, kind)
    reloc_notes = []
    for entry in exported:
        offset, size = func_offsets[entry["address"]]
        view = memoryview(raw_code)[offset:offset + size]
        try:
            local_relocs = scan_relocations_for_function(
                entry["address"], entry["address"] + size, view)
        except Exception as exc:
            reloc_notes.append(f"{entry['name']}: relocation scan failed ({exc}) - "
                                "references in this function were left as raw addresses")
            local_relocs = []
        for local_off, target_ea, kind in local_relocs:
            pending_relocs.append((offset + local_off, target_ea, kind))
        for local_off, table_value, kind in entry.get("extra_relocs", []):
            if kind == "DIR32_SELF":
                # Jump-table entry pointing inside this same function.
                # Overwrite the stored absolute address with the local
                # offset from this function's own start, and relocate
                # against this function's own symbol (entry["address"],
                # guaranteed to be a valid row below) - a plain function-
                # relative addend, rather than needing a symbol for the
                # exact mid-function label, which doesn't have one.
                struct.pack_into("<I", view, local_off, table_value)
                pending_relocs.append((offset + local_off, entry["address"], "DIR32"))
            else:
                pending_relocs.append((offset + local_off, table_value, kind))

    # Pass 3: combined symbol table - real function symbols first, then one
    # absolute reference symbol per unique external target from pass 2.
    sym_table = bytearray()
    name_to_row = {}
    addr_to_row = {}
    row = 0

    for entry in exported:
        offset, size = func_offsets[entry["address"]]
        mangled = f"_{entry['name']}"
        name_bytes = mangled.encode("ascii")
        if len(name_bytes) <= 8:
            short_name = name_bytes.ljust(8, b"\x00")
        else:
            str_offset = len(str_table)
            str_table.extend(name_bytes + b"\x00")
            short_name = struct.pack("<II", 0, str_offset)
        sym_table.extend(short_name + struct.pack("<IHHBB", offset, 1, 0x20, 2, 1))
        sym_table.extend(struct.pack("<IIIIH", 0, size, 0, 0, 0))  # aux: real size
        name_to_row[mangled] = row
        addr_to_row[entry["address"]] = row
        row += 2

    ref_addr_to_row = {}
    for _, target_ea, kind in pending_relocs:
        if not is_valid_target(target_ea):
            continue
        if target_ea in addr_to_row or target_ea in ref_addr_to_row:
            continue
        if kind == "DIR32":
            # A data reference to something outside our own exported
            # functions would need an IMAGE_SYM_ABSOLUTE symbol here,
            # which displays as "name+full_raw_address" instead of a
            # clean name (confirmed cosmetic limitation of the tooling,
            # not worth the structural risk of trying to work around
            # again). A plain, unlabeled raw address is more useful and
            # less misleading than that, so skip the symbol entirely -
            # Pass 4 below then also skips the relocation for this
            # target, leaving the correct raw bytes exactly as extracted
            # (DIR32 bytes are never modified in the first place, so this
            # is a strictly safe no-op, not a loss of information).
            continue
        name = resolve_reference_name(target_ea)
        base_name, n = name, 1
        while name in name_to_row:
            name = f"{base_name}_{n}"
            n += 1
        name_bytes = name.encode("ascii", errors="replace")
        if len(name_bytes) <= 8:
            short_name = name_bytes.ljust(8, b"\x00")
        else:
            str_offset = len(str_table)
            str_table.extend(name_bytes + b"\x00")
            short_name = struct.pack("<II", 0, str_offset)
        # Reference symbol lives in IMAGE_SYM_ABSOLUTE, value is the
        # symbol's true address (not a section-relative offset). This
        # displays with a cosmetic "+address" suffix for data references
        # rather than a clean name - see IMAGE_SYM_ABSOLUTE's comment for
        # why that's the accepted tradeoff here.
        sym_table.extend(short_name + struct.pack("<IhHBB", target_ea, IMAGE_SYM_ABSOLUTE, 0, 2, 0))
        name_to_row[name] = row
        ref_addr_to_row[target_ea] = row
        row += 1

    # Pass 4: emit relocation records now that every target has a symbol row.
    reloc_table = bytearray()
    emitted_rel32 = 0
    emitted_dir32 = 0
    skipped_dir32 = 0
    for section_offset, target_ea, kind in pending_relocs:
        sym_row = addr_to_row.get(target_ea, ref_addr_to_row.get(target_ea))
        if sym_row is None:
            if kind == "DIR32":
                skipped_dir32 += 1  # intentional - see the loop above
            continue
        reloc_type = IMAGE_REL_I386_REL32 if kind == "REL32" else IMAGE_REL_I386_DIR32
        reloc_table.extend(struct.pack("<IIH", section_offset, sym_row, reloc_type))
        if kind == "REL32":
            emitted_rel32 += 1
        else:
            emitted_dir32 += 1

    struct.pack_into("<I", str_table, 0, len(str_table))

    hdr_len = 20
    sec_hdr_len = 40
    raw_data_ptr = hdr_len + sec_hdr_len
    reloc_ptr = raw_data_ptr + len(raw_code)
    sym_ptr = reloc_ptr + len(reloc_table)
    num_relocs = len(reloc_table) // 10
    total_coff_symbols = row

    coff_hdr = struct.pack("<HHIIIHH", 0x014C, 1, 0, sym_ptr, total_coff_symbols, 0, 0)
    sec_hdr = struct.pack("<8sIIIIIIHHI", b".text\x00\x00\x00", 0, 0,
                           len(raw_code), raw_data_ptr, reloc_ptr, 0,
                           num_relocs, 0, 0x60000020)

    TARGET_DIR.mkdir(parents=True, exist_ok=True)
    with open(OUTPUT_OBJ, "wb") as f:
        f.write(coff_hdr)
        f.write(sec_hdr)
        f.write(raw_code)
        f.write(reloc_table)
        f.write(sym_table)
        f.write(str_table)

    manifest_symbols = [{"name": entry["name"], "address": f"0x{entry['address']:08X}",
                          "size": entry["size"]}
                         for entry in exported]

    reloc_summary = {
        "rel32_count": emitted_rel32,
        "dir32_count": emitted_dir32,
        "dir32_left_as_raw_address": skipped_dir32,
        "reference_symbols": len(ref_addr_to_row),
    }
    return manifest_symbols, reloc_summary, reloc_notes


def main():
    idaapi.auto_wait()

    entries, excluded = collect_ida_functions()
    print(f"[*] Found {len(entries)} function(s) in IDA's own analysis "
          f"({excluded} library/thunk function(s) excluded).")

    exported, skipped, notes, unresolved_gaps = export_symbols(entries)
    manifest_symbols, reloc_summary, reloc_notes = build_object(exported)
    notes.extend(reloc_notes)

    manifest = {
        "target_obj": str(OUTPUT_OBJ.relative_to(PROJECT_ROOT)).replace("\\", "/"),
        "symbols": manifest_symbols,
        "skipped": skipped,
        "notes": notes,
        "unresolved_gaps": unresolved_gaps,
        "relocations": reloc_summary,
    }
    with open(MANIFEST_PATH, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)

    print(f"[+] Wrote '{OUTPUT_OBJ}' with {len(exported)} function(s).")
    print(f"[+] Added {reloc_summary['rel32_count']} REL32 and {reloc_summary['dir32_count']} "
          f"DIR32 relocation(s) across {reloc_summary['reference_symbols']} reference symbol(s).")
    print(f"[*] {reloc_summary['dir32_left_as_raw_address']} data reference(s) left as plain raw "
          f"addresses (would have needed a cosmetically-misleading symbol - see notes in the script).")
    if skipped:
        print(f"[!] {len(skipped)} function(s) could not be exported - see '{MANIFEST_PATH}'")
    if notes:
        print(f"[!] {len(notes)} note(s)/warning(s) worth reviewing - see '{MANIFEST_PATH}'")
    if unresolved_gaps:
        print(f"[!] {len(unresolved_gaps)} gap(s) could not be auto-resolved and were left "
              f"un-extended - see 'unresolved_gaps' in '{MANIFEST_PATH}'")
    print(f"[+] Wrote manifest '{MANIFEST_PATH}'.")


if __name__ == "__main__":
    main()
