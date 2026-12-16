#!/usr/bin/env python3
"""
Procedural generator of INVALID Brainfuck programs (bracket errors only).

How it works
------------
1. Build a random VALID program (random commands, randomly nested loops).
2. Optionally sprinkle comment text between the commands.
3. Apply 1..N random bracket mutations (drop/insert/reverse a bracket, ...).
4. Run a reference checker on the result. It is the oracle: a mutation that
   happened to produce a valid program is thrown away and retried, and the
   expected error (kind + offset/line/col) comes from the checker, not from
   the mutation that was applied.

Expected error, matching a recursive-descent parser:
  stray_close    first ']' seen with no open '[' (offset of that ']')
  unmatched_open a '[' never closed; reported at the INNERMOST one, because a
                 recursive-descent parser hits EOF in the deepest loop first
                 ("all_open_offsets" in the manifest lists every unmatched '[')

Line/col are 1-based, col +1 per character, a '\n' starts a new line at col 1.
Adjust Positions below if your lexer counts differently.

Usage
-----
  gen_invalid_bf.py --out tests/invalid --count 200 --seed 1
  gen_invalid_bf.py --out tests/invalid --count 200 --run ./build/bf
  gen_invalid_bf.py --out tests/invalid --comments --max-len 80 --max-depth 5
"""
import argparse
import json
import random
import subprocess
import sys
from pathlib import Path

CMDS = "+-<>,."
COMMENT_CHARS = "abcdefghijklmnopqrstuvwxyz0123456789 \n"  # none of these are BF commands


# ---------- reference checker (the oracle) ----------

def positions(prog):
    """(line, col) of every character, 1-based."""
    line = col = 1
    out = []
    for c in prog:
        out.append((line, col))
        if c == "\n":
            line, col = line + 1, 1
        else:
            col += 1
    return out


def check(prog):
    """None if the brackets are balanced and well ordered, else an error dict."""
    pos = positions(prog)
    stack = []
    for i, c in enumerate(prog):
        if c == "[":
            stack.append(i)
        elif c == "]":
            if not stack:
                return {"kind": "stray_close", "offset": i,
                        "line": pos[i][0], "col": pos[i][1]}
            stack.pop()
    if stack:
        i = stack[-1]  # innermost unmatched '['
        return {"kind": "unmatched_open", "offset": i,
                "line": pos[i][0], "col": pos[i][1], "all_open_offsets": stack[:]}
    return None


def match_pairs(prog):
    """List of (open_offset, close_offset) for every matched pair. Unmatched brackets
    are skipped, so this is safe on programs an earlier mutation already broke."""
    stack, pairs = [], []
    for i, c in enumerate(prog):
        if c == "[":
            stack.append(i)
        elif c == "]" and stack:
            pairs.append((stack.pop(), i))
    return pairs


# ---------- valid program generator ----------

def gen_valid(rng, target_len, max_depth):
    out = []

    def block(depth):
        # top level runs to the length budget; inner blocks stop at random
        while len(out) < target_len and (depth == 0 or rng.random() < 0.85):
            if depth < max_depth and rng.random() < 0.3:
                out.append("[")
                block(depth + 1)
                out.append("]")
            else:
                out.append(rng.choice(CMDS))

    block(0)
    if "[" not in out:  # guarantee at least one loop to mutate
        out = ["["] + out + ["]"]
    prog = "".join(out)
    assert check(prog) is None
    return prog


def add_comments(rng, prog, prob):
    out = []
    for c in prog:
        if rng.random() < prob:
            out.append("".join(rng.choice(COMMENT_CHARS) for _ in range(rng.randint(1, 8))))
        out.append(c)
    return "".join(out)


# ---------- mutations (each returns a new string, or None if not applicable) ----------

def drop_char(ch):
    def mut(rng, s):
        idx = [i for i, c in enumerate(s) if c == ch]
        if not idx:
            return None
        i = rng.choice(idx)
        return s[:i] + s[i + 1:]
    return mut


def insert_char(ch):
    def mut(rng, s):
        i = rng.randint(0, len(s))
        return s[:i] + ch + s[i:]
    return mut


def reverse_pair(rng, s):
    """Turn one matched '[ ... ]' into '] ... ['. Can still be valid; the oracle decides."""
    pairs = match_pairs(s)
    if not pairs:
        return None
    o, c = rng.choice(pairs)
    chars = list(s)
    chars[o], chars[c] = "]", "["
    return "".join(chars)


def append_close(rng, s):
    return s + "]"


def prepend_close(rng, s):
    return "]" + s


MUTATIONS = {
    "drop_close": drop_char("]"),
    "drop_open": drop_char("["),
    "add_close": insert_char("]"),
    "add_open": insert_char("["),
    "reverse_pair": reverse_pair,
    "append_close": append_close,
    "prepend_close": prepend_close,
}


def make_invalid(rng, args):
    for _ in range(200):
        prog = gen_valid(rng, rng.randint(args.min_len, args.max_len), args.max_depth)
        if args.comments:
            prog = add_comments(rng, prog, args.comment_prob)
        applied = []
        for _ in range(rng.randint(1, args.max_mutations)):
            name = rng.choice(sorted(MUTATIONS))
            mutated = MUTATIONS[name](rng, prog)
            if mutated is not None:
                prog = mutated
                applied.append(name)
        err = check(prog)
        if err is not None:
            return prog, err, applied
    raise RuntimeError("could not generate an invalid program; loosen the arguments")


# ---------- main ----------

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", required=True, type=Path, help="output directory")
    ap.add_argument("--count", type=int, default=100)
    ap.add_argument("--seed", type=int, default=0, help="same seed -> same files")
    ap.add_argument("--min-len", type=int, default=3, help="minimum valid-program length before mutating")
    ap.add_argument("--max-len", type=int, default=40)
    ap.add_argument("--max-depth", type=int, default=4)
    ap.add_argument("--max-mutations", type=int, default=1)
    ap.add_argument("--comments", action="store_true", help="sprinkle comment text between commands")
    ap.add_argument("--comment-prob", type=float, default=0.15)
    ap.add_argument("--run", metavar="CMD", help="run CMD <file> on each program; it must exit nonzero")
    args = ap.parse_args()

    rng = random.Random(args.seed)
    args.out.mkdir(parents=True, exist_ok=True)
    for old in args.out.glob("[0-9][0-9][0-9]_*.bf"):  # only files this tool names; nothing else is touched
        old.unlink()

    seen, manifest = set(), []
    while len(manifest) < args.count:
        prog, err, applied = make_invalid(rng, args)
        if prog in seen:
            continue
        seen.add(prog)
        name = f"{len(manifest):03d}_{err['kind']}.bf"
        (args.out / name).write_bytes(prog.encode())  # no trailing newline: offsets stay exact
        manifest.append({"file": name, "length": len(prog), "mutations": applied, **err})

    (args.out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"wrote {len(manifest)} programs + manifest.json to {args.out}")

    if args.run:
        accepted = 0
        for m in manifest:
            try:
                r = subprocess.run([args.run, str(args.out / m["file"])],
                                   capture_output=True, timeout=10)
                bad = r.returncode == 0
            except subprocess.TimeoutExpired:
                bad = True  # hanging is also a bug
            if bad:
                accepted += 1
                print(f"ACCEPTED (bug): {m['file']}  expected {m['kind']} at offset {m['offset']}")
        print(f"{len(manifest) - accepted}/{len(manifest)} rejected")
        sys.exit(1 if accepted else 0)


if __name__ == "__main__":
    main()
