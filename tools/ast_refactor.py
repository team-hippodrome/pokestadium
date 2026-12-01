#!/usr/bin/env python3
"""Type-aware source rewrites driven by clang's JSON AST.

Text search cannot tell which struct a member access belongs to: `->unk_00.` or `->unk_2C` occur
for hundreds of unrelated structs. This tool asks clang (with the repository's compile_flags.txt
and the version defines from the Makefile) which expressions really involve a given struct, and
edits exactly those tokens. Clang only needs to parse the files; IDO still decides whether the
result matches, so always rebuild every affected version afterwards.

Subcommands:

  members STRUCT FIELD[,FIELD...] [--prefix P | --rename OLD=NEW,...] FILE...
      Member accesses (`x.f` / `x->f`) whose field is declared in STRUCT.
      --prefix inserts P before each member token, e.g. `--prefix unk_00.` when STRUCT's fields
      move into an embedded struct at unk_00. --rename replaces the member token, e.g.
      `unk_24=level` when a padded view is replaced by the real struct.

  upcasts FILE...
      Call arguments implicitly converted from `S *` to `B *` where B is a struct reached from S
      through its first members (C-style inheritance). Rewrites `arg` as `&arg->unk_00[.unk_00...]`,
      the same address with the base named explicitly. Conversions to scalar pointers (u8*, s32*,
      ...) are left alone: those callees take the whole object as a buffer.

Common options:
  --versions us,jp,...  versions to parse (default: us,jp). Code under #if is only seen by the
                        versions that compile it; edits from all listed versions are combined.
  --write               apply the edits (default: list counts per file).

Notes when rebuilding after a rewrite:
  - With RUN_CC_CHECK=0, most objects have no dependency files, so header edits do not
    recompile them. Age the objects (e.g. `find build/src -name '*.o' -exec touch -t
    197001020000 {} +`) or run a full build before trusting the checksum.
  - A build that does not match lets tools/gen_fragment_relocs.py rewrite
    assets/<version>/fragments/*/fragment*_reloc.rodatabin.bin. Restore those files (re-extract,
    or keep a copy from a matching build) before the next build, or it fails even once the code
    is right.
"""

from __future__ import annotations

import argparse
import collections
import json
import re
import subprocess
import sys
from pathlib import Path

# BUILD_DEFINES from the Makefile, per VERSION.
VERSION_DEFINES = {
    "us": ["VERSION_US=1"],
    "us_rev1": ["VERSION_US=1", "VERSION_US_REV1=1"],
    "us_rev2": ["VERSION_US=1", "VERSION_US_REV2=1"],
    "jp": ["VERSION_JP=1"],
    "eu": ["VERSION_PAL=1", "VERSION_EU=1"],
    "eu_rev1": ["VERSION_PAL=1", "VERSION_PAL_LATE=1", "VERSION_EU=1", "VERSION_EU_REV1=1"],
    "fr": ["VERSION_PAL=1", "VERSION_PAL_LATE=1", "VERSION_FR=1"],
    "de": ["VERSION_PAL=1", "VERSION_PAL_LATE=1", "VERSION_DE=1"],
    "es": ["VERSION_PAL=1", "VERSION_PAL_LATE=1", "VERSION_ES=1"],
    "it": ["VERSION_PAL=1", "VERSION_PAL_LATE=1", "VERSION_IT=1"],
}


def clang_ast(path: str, version: str) -> dict | None:
    flags = [line.strip() for line in Path("compile_flags.txt").read_text().splitlines()
             if line.strip() and not line.startswith("#")]
    defines = ["-D" + d for d in VERSION_DEFINES[version]]
    res = subprocess.run(["clang", "-fsyntax-only", "-Xclang", "-ast-dump=json", *flags, *defines,
                          "-Wno-everything", path], capture_output=True, text=True)
    if not res.stdout.strip():
        print(f"{path} ({version}): clang produced no AST: {res.stderr.strip()[:200]}", file=sys.stderr)
        return None
    return json.loads(res.stdout)


class LocTracker:
    """Clang's JSON omits the file of a location when it equals the previous one; follow it."""

    def __init__(self) -> None:
        self.file = None

    def __call__(self, loc: dict | None):
        if not loc:
            return None
        for key in ("spellingLoc", "expansionLoc"):
            if key in loc:
                self(loc[key])
        if "file" in loc:
            self.file = loc["file"]
        if "spellingLoc" in loc:
            loc = loc["spellingLoc"]
        if loc.get("offset") is None:
            return None
        return (self.file, loc["offset"], loc.get("tokLen", 0))


def visit(node: dict, track: LocTracker):
    """Walk nodes in document order, yielding (node, begin, end) with resolved locations."""
    track(node.get("loc"))
    rng = node.get("range", {})
    begin = track(rng.get("begin"))
    end = track(rng.get("end"))
    yield node, begin, end
    for child in node.get("inner", []):
        yield from visit(child, track)


def strip_type(q: str) -> str:
    return re.sub(r"^(const |struct |union )+", "", q.strip())


def find_members(ast: dict, path: str, struct: str, fields: set[str]):
    owner = {}

    def collect(n, rec):
        if n.get("kind") == "RecordDecl":
            rec = n.get("name")
        if n.get("kind") == "FieldDecl":
            owner[n["id"]] = (rec, n.get("name"))
        for c in n.get("inner", []):
            collect(c, rec)

    collect(ast, None)
    hits = set()
    for node, _begin, end in visit(ast, LocTracker()):
        if node.get("kind") != "MemberExpr":
            continue
        rec, name = owner.get(node.get("referencedMemberDecl"), (None, None))
        # The member token is the last token of a MemberExpr.
        if rec == struct and name in fields and end and end[0] == path:
            hits.add((end[1], name))
    return hits


def find_upcasts(ast: dict, path: str):
    first, typedefs = {}, {}

    def collect(n):
        kind = n.get("kind")
        if kind == "RecordDecl" and n.get("completeDefinition") and n.get("name"):
            fields = [c for c in n.get("inner", []) if c.get("kind") == "FieldDecl"]
            if fields:
                first[n["name"]] = (fields[0].get("name"), strip_type(fields[0]["type"]["qualType"]))
        if kind == "TypedefDecl":
            typedefs[n["name"]] = strip_type(n["type"]["qualType"])
        for c in n.get("inner", []):
            collect(c)

    collect(ast)

    def resolve(t):
        t = strip_type(t)
        for _ in range(5):
            if typedefs.get(t, t) == t:
                break
            t = strip_type(typedefs[t])
        return t

    def base_path(src, dst):
        src, dst, chain = resolve(src), resolve(dst), []
        if dst not in first:
            # A scalar target (u8*, s32*, ...) is a raw buffer: the callee takes the whole object, not its first field.
            return None
        for _ in range(8):
            if src == dst:
                return chain
            if src not in first:
                return None
            name, ftype = first[src]
            if ftype.endswith("*") or "[" in ftype:
                return None
            chain.append(name)
            src = resolve(ftype)
        return None

    hits = {}
    track = LocTracker()

    def walk(n):
        track(n.get("loc"))
        rng = n.get("range", {})
        track(rng.get("begin"))
        track(rng.get("end"))
        if n.get("kind") == "CallExpr" and n.get("inner"):
            walk(n["inner"][0])
            for arg in n["inner"][1:]:
                if arg.get("kind") == "ImplicitCastExpr" and arg.get("castKind") == "BitCast":
                    src = arg["inner"][0]
                    st, dt = src["type"]["qualType"], arg["type"]["qualType"]
                    if st.count("*") == 1 and dt.count("*") == 1 and st.endswith("*") and dt.endswith("*"):
                        chain = base_path(st[:-1], dt[:-1])
                        if chain:
                            track(arg.get("loc"))
                            begin = track(src.get("range", {}).get("begin"))
                            for c in src.get("inner", []):
                                walk(c)
                            end = track(src.get("range", {}).get("end"))
                            if begin and end and begin[0] == path == end[0]:
                                hits[(begin[1], end[1] + end[2])] = chain
                            continue
                walk(arg)
            return
        for c in n.get("inner", []):
            walk(c)

    walk(ast)
    return hits


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="cmd", required=True)
    pm = sub.add_parser("members")
    pm.add_argument("struct")
    pm.add_argument("fields")
    edit = pm.add_mutually_exclusive_group()
    edit.add_argument("--prefix")
    edit.add_argument("--rename")
    pu = sub.add_parser("upcasts")
    for p in (pm, pu):
        p.add_argument("--versions", default="us,jp")
        p.add_argument("--write", action="store_true")
        p.add_argument("files", nargs="+")
    args = parser.parse_args()
    versions = args.versions.split(",")
    for v in versions:
        if v not in VERSION_DEFINES:
            parser.error(f"unknown version {v}")
    if args.cmd == "members" and args.write and not (args.prefix or args.rename):
        parser.error("members --write needs --prefix or --rename")

    total = 0
    for path in args.files:
        if args.cmd == "members":
            fields = set(args.fields.split(","))
            hits = set()
            for v in versions:
                ast = clang_ast(path, v)
                if ast:
                    hits |= find_members(ast, path, args.struct, fields)
            counts = collections.Counter(name for _, name in hits)
            print(f"{path}: {len(hits)} {dict(sorted(counts.items()))}")
            if args.write and hits:
                rename = dict(x.split("=", 1) for x in args.rename.split(",")) if args.rename else {}
                data = Path(path).read_bytes()
                for off, name in sorted(hits, reverse=True):
                    assert data[off:off + len(name)].decode() == name, (path, off)
                    if args.prefix:
                        data = data[:off] + args.prefix.encode() + data[off:]
                    elif name in rename:
                        data = data[:off] + rename[name].encode() + data[off + len(name):]
                Path(path).write_bytes(data)
        else:
            hits = {}
            for v in versions:
                ast = clang_ast(path, v)
                if ast:
                    hits.update(find_upcasts(ast, path))
            print(f"{path}: {len(hits)}")
            if args.write and hits:
                data = Path(path).read_bytes()
                for (start, end), chain in sorted(hits.items(), reverse=True):
                    expr = data[start:end].decode()
                    simple = r"[A-Za-z_]\w*(\s*(->|\.)\s*\w+|\[[^\[\]]*\])*"
                    if re.fullmatch(simple, expr):
                        new = "&" + expr + "->" + ".".join(chain)
                    elif re.fullmatch("&" + simple, expr):  # &x: name the member as &x.m, not &(&x)->m
                        new = expr + "." + ".".join(chain)
                    else:
                        new = "&(" + expr + ")->" + ".".join(chain)
                    data = data[:start] + new.encode() + data[end:]
                Path(path).write_bytes(data)
        total += len(hits)
    print(f"total: {total}")


if __name__ == "__main__":
    main()
