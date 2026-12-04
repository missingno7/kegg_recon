#!/usr/bin/env python3
"""Read-only inventory of file-scope object/function declarations across src/*.c and src/*.h.

Usage: python tools/decls.py [--json OUT] [--conflicts] [--name NAME]

For every global name it lists each file's declaration(s), normalised (whitespace, parameter
names dropped, array bounds kept), and whether that file defines it (no `extern`, or has a
body/initialiser).  --conflicts prints only names whose normalised types differ between files.
Heuristic C reader (no preprocessor); it is an inspection aid, never a verifier.
"""
import argparse
import json
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KEYWORDS = {"if", "while", "for", "switch", "return", "sizeof", "do", "else", "case", "goto"}


def clean(text):
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
    text = re.sub(r"'(?:\\.|[^'\\])*'", "''", text)
    return re.sub(r"^\s*#[^\n]*(?:\\\n[^\n]*)*", "", text, flags=re.M)


def top_statements(text):
    """Yield (statement, line, has_body) for depth-0 statements; bodies are cut out."""
    i, n, depth, start, line = 0, len(text), 0, 0, 1
    buf = []
    stmt_line = 1
    while i < n:
        c = text[i]
        if c == "\n":
            line += 1
        if depth == 0:
            if c == "{":
                head = "".join(buf).strip()
                # aggregate type body or initialiser (= {...}) stays inline; function body ends statement
                if re.search(r"\)\s*$", head) and "=" not in head.split("(")[0]:
                    depth = 1
                    j = i + 1
                    while j < n and depth:
                        if text[j] == "{":
                            depth += 1
                        elif text[j] == "}":
                            depth -= 1
                        elif text[j] == "\n":
                            line += 1
                        j += 1
                    yield head, stmt_line, True
                    buf = []
                    i = j
                    stmt_line = line
                    continue
                depth = 1
                buf.append("{")
            elif c == ";":
                s = "".join(buf).strip()
                if s:
                    yield s, stmt_line, False
                buf = []
                stmt_line = line
            else:
                if not buf and c.isspace():
                    stmt_line = line + (0 if c != "\n" else 0)
                buf.append(c)
        else:
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
            buf.append(c)
        i += 1


def strip_aggregates(s):
    """Replace `{...}` bodies with `{}` (struct bodies, initialisers)."""
    out, depth = [], 0
    for c in s:
        if c == "{":
            if depth == 0:
                out.append("{}")
            depth += 1
        elif c == "}":
            depth -= 1
        elif depth == 0:
            out.append(c)
    return "".join(out)


def split_top(s, sep=","):
    parts, depth, cur = [], 0, []
    for c in s:
        if c in "([":
            depth += 1
        elif c in ")]":
            depth -= 1
        if c == sep and depth == 0:
            parts.append("".join(cur))
            cur = []
        else:
            cur.append(c)
    parts.append("".join(cur))
    return parts


def norm_params(p):
    p = p.strip()
    if p in ("", "void"):
        return "void" if p == "void" else ""
    out = []
    for prm in split_top(p):
        prm = re.sub(r"\s+", " ", prm.strip())
        if prm == "...":
            out.append(prm)
            continue
        # drop trailing parameter name (keep pointer stars / array suffix)
        m = re.match(r"^(.*?[\s*])(\w+)(\s*(?:\[[^\]]*\])*)$", prm)
        if m and m.group(1).strip() and not re.search(r"\b(?:struct|union|enum)\s*$", m.group(1)) and m.group(2) not in ("int", "char", "short", "long", "unsigned",
                                                          "signed", "float", "double", "void"):
            prm = m.group(1) + m.group(3)
        out.append(re.sub(r"\s*\*\s*", " *", prm).strip())
    return ", ".join(out)


def parse_decl(stmt, has_body):
    s = re.sub(r"\s+", " ", strip_aggregates(stmt)).strip()
    if s.startswith("typedef") or re.match(r"^(struct|union|enum) \w+ ?\{\}$", s):
        return []
    init = False
    storage = set()
    for kw in ("extern", "static"):
        if re.match(rf"^(?:\w+ )*?{kw}\b", s):
            storage.add(kw)
            s = re.sub(rf"\b{kw}\b ?", "", s, count=1)
    # function?
    m = re.match(r"^(.*?)\b(\w+)\s*\((.*)\)$", s)
    if m and "=" not in s and not re.search(r"\(\s*\*", s):
        ret, name, params = m.group(1).strip(), m.group(2), m.group(3)
        if name in KEYWORDS:
            return []
        ret = re.sub(r"\s*\*\s*", " *", ret).strip()
        return [dict(name=name, kind="func", type=f"{ret} ({norm_params(params)})",
                     define=has_body, storage=sorted(storage))]
    # objects: base type + declarators
    parts = split_top(s)
    first = parts[0].strip()
    head = re.sub(r"(\s*\[[^\]]*\])*\s*$", "", first.split("=", 1)[0]).rstrip(") ")
    mname = re.search(r"(\w+)$", head)
    if not mname:
        return []
    pre = head[:mname.start()]
    base = re.sub(r"[\s(*]+$", "", pre).strip()
    if not base or base in ("return", "else", "goto"):
        return []
    decls = [first[len(base):]] + parts[1:]
    out = []
    for d in decls:
        d = d.strip()
        this_init = "=" in d
        if this_init:
            d = d.split("=", 1)[0].strip()
        mm = re.match(r"^([*\s]*)(\(\s*\*\s*)?(\w+)\s*(\))?\s*(.*)$", d)
        if not mm:
            continue
        stars = mm.group(1).replace(" ", "")
        name = mm.group(3)
        suffix = re.sub(r"\s+", "", mm.group(5))
        if mm.group(2):
            typ = f"{base} {stars}(*){suffix}"
        else:
            typ = (f"{base} {stars}".strip() if stars else base) + suffix
        if name in KEYWORDS or not re.match(r"^[A-Za-z_]", name):
            continue
        out.append(dict(name=name, kind="obj", type=re.sub(r"\s+", " ", typ),
                        define=("extern" not in storage) or this_init, storage=sorted(storage),
                        init=this_init))
    return out


def inventory(root=ROOT):
    rows = defaultdict(list)
    for path in sorted((root / "src").glob("*.[ch]")):
        text = clean(path.read_text(encoding="latin-1"))
        for stmt, line, body in top_statements(text):
            for d in parse_decl(stmt, body):
                d.update(file=path.name, line=line)
                rows[d["name"]].append(d)
    return rows


def canon(t):
    """Spelling-neutral form: array bounds, qualifiers, `unsigned` = `unsigned int`, typedef'd tags."""
    t = re.sub(r"\[\d*\]", "[]", t)
    t = re.sub(r"\b(?:const|volatile|signed) ", "", t)
    t = re.sub(r"\bunsigned\b(?! (?:char|short|int|long)\b)", "unsigned int", t)
    t = re.sub(r"\b(short|long) int\b", r"\1", t)
    t = re.sub(r"(?<!struct )\b(GameBall|Racket|SpriteFrame|SpriteDrawCommand)\b", r"struct \1", t)
    return t


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json")
    ap.add_argument("--conflicts", action="store_true")
    ap.add_argument("--name")
    ap.add_argument("--strict", action="store_true", help="array bounds and qualifiers count as differences")
    a = ap.parse_args()
    rows = inventory()
    if a.json:
        Path(a.json).write_text(json.dumps(rows, indent=1, sort_keys=True) + "\n", encoding="utf-8")
    key = (lambda t: t) if a.strict else canon
    names = [a.name] if a.name else sorted(rows)
    nconf = 0
    for name in names:
        ds = rows.get(name, [])
        types = {key(d["type"]) for d in ds if not d["storage"] or "static" not in d["storage"]}
        files = {d["file"] for d in ds}
        conflict = len(types) > 1 and len(files) > 1
        nconf += conflict
        if a.conflicts and not conflict:
            continue
        if not a.conflicts and not a.name:
            continue
        by_type = defaultdict(list)
        for d in ds:
            by_type[d["type"]].append(d["file"] + ("*" if d["define"] else "") + f":{d['line']}")
        print(f"{name}{'  CONFLICT' if conflict else ''}")
        for t, fs in sorted(by_type.items(), key=lambda kv: -len(kv[1])):
            print(f"    {t:50s} {' '.join(fs)}")
    shared = sum(1 for ds in rows.values() if len({d['file'] for d in ds}) > 1)
    print(f"# {len(rows)} names, {shared} declared in >1 file, {nconf} with differing types "
          f"({'strict' if a.strict else 'bounds/qualifiers ignored'}); * = defining file", file=sys.stderr)


if __name__ == "__main__":
    main()
