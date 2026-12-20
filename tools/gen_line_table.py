#!/usr/bin/env python3
"""Build a source line table for the matching ROM, for pj64-dap.py.

The matching build compiles with IDO -O2 and no -g, so its objects carry no
line numbers. IDO's -g3 keeps -O2 but changes instruction scheduling (for
example src/3D140_2.c: BitArray_SetBit moves `sw a1,4(sp)` and `move v0,a1`),
so a -g3 ROM would not match and every later address would shift.

Instead this script compiles every linked src/**/*.c a second time with -g3
into build/linemap/, reads the -g3 object's line numbers with
`objdump -d -l` (binutils decodes IDO's .mdebug), and transfers them to the
matching object's instructions:

- Functions are paired by name between build/src/X.o and build/linemap/src/X.o.
- Their instruction sequences are aligned with difflib (branch targets and
  addresses stripped). An aligned -O2 instruction takes its -g3 partner's
  line; an unaligned one takes the line of the nearest aligned instruction
  before it.

Output (default build/pokestadium-us.lines.json):
  {"functions": {name: {"file": "src/....c", "size": bytes,
                        "lines": [[offset, line, file_index], ...]}},
   "files": ["src/....c", "include/....h", ...]}
"lines" lists only the offsets where the line changes. Offsets are from the
function's start, so a fragment function's runtime address is its
symbols.lookup runtime address plus the offset.

Each compile command comes from `make -n -B`, so per-file flags and
preprocessors match the real build. Run after `make`:
  python3 tools/gen_line_table.py [-j N] [-o build/pokestadium-us.lines.json]
"""

import argparse
import difflib
import json
import os
import re
import shlex
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OBJDUMP = "mips64-elf-objdump"

FUNC_RE = re.compile(r"^[0-9a-f]+ <([^>]+)>:$")
INSN_RE = re.compile(r"^\s*([0-9a-f]+):\t(.*)$")
LINE_RE = re.compile(r"^(/.*|[^\s].*):(\d+)( \(discriminator \d+\))?$")


def compile_commands(version):
    """Map build/src/X.o -> its IDO compile command, from a dry run of make."""
    out = subprocess.run(["make", "-n", "-B", "RUN_CC_CHECK=0", f"VERSION={version}"], cwd=ROOT,
                         capture_output=True, encoding="utf-8", errors="replace").stdout
    commands = {}
    for line in out.splitlines():
        if "tools/ido" not in line:
            continue
        match = re.search(r" -o (build/src/\S+\.o) ", line)
        if match:
            commands[match.group(1)] = line
    return commands


def linked_objects(version):
    with open(os.path.join(ROOT, "linker_scripts", version, "pokestadium.ld")) as f:
        return set(re.findall(r"build/src/[\w/]+\.o", f.read()))


def build_g3(obj, command):
    out_obj = obj.replace("build/src/", "build/linemap/src/", 1)
    os.makedirs(os.path.join(ROOT, os.path.dirname(out_obj)), exist_ok=True)
    command = command.replace(f" -o {obj} ", f" -g3 -o {out_obj} ", 1)
    result = subprocess.run(command, shell=True, cwd=ROOT, capture_output=True, encoding="utf-8", errors="replace")
    if result.returncode != 0:
        return obj, None, result.stderr.strip().splitlines()[-1:] or ["failed"]
    return obj, out_obj, None


def normalize(text):
    text = re.sub(r"\s*<[^>]*>", "", text)
    # Branch/jump targets are object offsets, which differ once scheduling differs.
    parts = text.split("\t", 1)
    if len(parts) == 2 and re.match(r"^(b\w*|j|jal)$", parts[0]):
        parts[1] = re.sub(r"(^|,)[0-9a-f]+$", r"\1T", parts[1])
    return "\t".join(parts)


def disassemble(obj, with_lines):
    """name -> list of (offset, normalized insn, (path, line) or None)."""
    args = [OBJDUMP, "-d", "--no-show-raw-insn", "-Mreg-names=32", "-Mno-aliases", obj]
    if with_lines:
        args.insert(2, "-l")
    out = subprocess.run(args, capture_output=True, encoding="utf-8", errors="replace").stdout
    functions = {}
    current = None
    base = None
    where = None
    for line in out.splitlines():
        match = FUNC_RE.match(line)
        if match:
            current = functions.setdefault(match.group(1), [])
            base = None
            continue
        if current is None:
            continue
        match = INSN_RE.match(line)
        if match:
            address = int(match.group(1), 16)
            if base is None:
                base = address
            current.append((address - base, normalize(match.group(2)), where))
            continue
        match = LINE_RE.match(line)
        if match and with_lines:
            where = (match.group(1), int(match.group(2)))
    return functions


def source_path(path, source):
    """The repo path a -g3 filename refers to. preprocess.sh compiles a temp copy."""
    if "/tmp." in path or path.startswith("/var/folders/") or path.startswith("/tmp/"):
        if os.path.basename(path) == os.path.basename(source):
            return source
    absolute = path if os.path.isabs(path) else os.path.join(ROOT, path)
    if os.path.exists(absolute):
        return os.path.relpath(os.path.realpath(absolute), ROOT)
    return path


REGISTER_RE = re.compile(r"\b(zero|at|v[01]|a[0-3]|t[0-9]|s[0-8]|k[01]|gp|fp|ra|f[a-z]*[0-9]+)\b")


def mask_registers(insn):
    """`lwc1 ft5,40(sp)` -> `lwc1 R,40(sp)`: -g3 can allocate other registers."""
    return REGISTER_RE.sub("R", insn)


def transfer(matching, debug):
    """Give each matching instruction a line; returns (per-insn lines, aligned fraction).

    Pass 1 aligns exact instruction text. Pass 2 aligns each unmatched gap
    with registers masked. Pass 3 pairs instructions whose exact text occurs
    once among the remaining instructions of each version (moved by the
    scheduler). Anything left takes the previous instruction's line.
    """
    a = [insn for _, insn, _ in matching]
    b = [insn for _, insn, _ in debug]
    pair = [None] * len(a)
    blocks = difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks()
    for block in blocks:
        for k in range(block.size):
            pair[block.a + k] = block.b + k
    a_end = b_end = 0
    for block in blocks:
        gap_a = list(range(a_end, block.a))
        gap_b = list(range(b_end, block.b))
        if gap_a and gap_b:
            masked = difflib.SequenceMatcher(None, [mask_registers(a[i]) for i in gap_a],
                                             [mask_registers(b[j]) for j in gap_b], autojunk=False)
            for sub in masked.get_matching_blocks():
                for k in range(sub.size):
                    pair[gap_a[sub.a + k]] = gap_b[sub.b + k]
        a_end, b_end = block.a + block.size, block.b + block.size
    used = set(p for p in pair if p is not None)
    rest_a = [i for i, p in enumerate(pair) if p is None]
    rest_b = [j for j in range(len(b)) if j not in used]
    for i in rest_a:
        same_a = [k for k in rest_a if a[k] == a[i]]
        same_b = [j for j in rest_b if b[j] == a[i]]
        if len(same_a) == 1 and len(same_b) == 1:
            pair[i] = same_b[0]
    lines = [debug[p][2] if p is not None else None for p in pair]
    matched = sum(p is not None for p in pair)
    first = next((w for _, _, w in debug if w), None)
    previous = first
    for i, where in enumerate(lines):
        if where is None:
            lines[i] = previous
        previous = lines[i]
    return lines, (matched / len(a) if a else 1.0)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("-j", type=int, default=os.cpu_count())
    parser.add_argument("-o", help="default build/pokestadium-<version>.lines.json")
    parser.add_argument("--version", default="us")
    args = parser.parse_args()

    args.o = args.o or f"build/pokestadium-{args.version}.lines.json"
    commands = compile_commands(args.version)
    objects = sorted(o for o in linked_objects(args.version) if o in commands)
    print(f"Compiling {len(objects)} objects with -g3 into build/linemap/", file=sys.stderr)
    with ThreadPoolExecutor(args.j) as pool:
        built = list(pool.map(lambda o: build_g3(o, commands[o]), objects))

    files, file_index = [], {}
    functions = {}
    stats = {"objects": 0, "failed": [], "functions": 0, "identical": 0, "insns": 0, "paired": 0.0}

    def index_of(path):
        if path not in file_index:
            file_index[path] = len(files)
            files.append(path)
        return file_index[path]

    def process(item):
        obj, debug_obj, error = item
        if debug_obj is None:
            return obj, None, error
        return obj, (disassemble(os.path.join(ROOT, obj), False), disassemble(os.path.join(ROOT, debug_obj), True)), None

    with ThreadPoolExecutor(args.j) as pool:
        results = list(pool.map(process, built))

    for obj, pair, error in results:
        if pair is None:
            stats["failed"].append((obj, error))
            continue
        stats["objects"] += 1
        source = re.sub(r"^build/(.*)\.o$", r"\1.c", obj)
        matching, debug = pair
        for name, insns in matching.items():
            if name not in debug or not insns:
                continue
            lines, ratio = transfer(insns, debug[name])
            stats["functions"] += 1
            stats["insns"] += len(insns)
            stats["paired"] += ratio * len(insns)
            if [i for _, i, _ in insns] == [i for _, i, _ in debug[name]]:
                stats["identical"] += 1
            runs = []
            for (offset, _, _), where in zip(insns, lines):
                if where is None:
                    continue
                entry = [offset, where[1], index_of(source_path(where[0], source))]
                if not runs or runs[-1][1:] != entry[1:]:
                    runs.append(entry)
            size = insns[-1][0] + 4
            functions[name] = {"file": source, "size": size, "lines": runs}

    out_path = os.path.join(ROOT, args.o)
    with open(out_path, "w") as f:
        json.dump({"version": 1, "files": files, "functions": functions}, f, separators=(",", ":"))

    print(f"{stats['objects']} objects, {stats['functions']} functions ({stats['identical']} with identical -O2/-g3 code); "
          f"{stats['paired'] / max(stats['insns'], 1):.1%} of instructions paired with a -g3 instruction", file=sys.stderr)
    for obj, error in stats["failed"]:
        print(f"  -g3 compile failed: {obj}: {' '.join(error)}", file=sys.stderr)
    print(f"Wrote {args.o}", file=sys.stderr)


if __name__ == "__main__":
    main()
