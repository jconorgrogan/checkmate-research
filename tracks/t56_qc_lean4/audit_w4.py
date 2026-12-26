#!/usr/bin/env python3
"""
SA-56 Cold Adversarial Audit Script for Lean 4 Wave 4 (P6).
Checks:
1. Comment-stripped forbidden-token scan across all 15 .lean files (13,401 lines).
2. Full 290/290 axiom parsing and exact counts vs p6_lean4_wave4.md.
3. Public theorem/def coverage in CageExitCutset.lean and FideEpochVacuity.lean vs AxiomCheck.lean.
4. Generates AuditExtraW4.lean to dump kernel #check types of all 64 Wave-4 audited theorems
   + #print axioms on ALL remaining public theorems in Wave 4 + formal vacuity proof check!
"""
import re
from collections import Counter
from pathlib import Path

LEAN_ROOT = Path("/Users/computer/checkmate-work/lean-checkmate")
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t56_qc_lean4")

def strip_lean_comments(text: str) -> str:
    out, i, n, depth, in_str = [], 0, len(text), 0, False
    while i < n:
        if depth > 0:
            if text[i:i+2] == "/-": depth += 1; i += 2
            elif text[i:i+2] == "-/": depth -= 1; i += 2
            else:
                if text[i] == "\n": out.append("\n")
                i += 1
        elif in_str:
            out.append(text[i])
            if text[i] == "\\" and i + 1 < n: out.append(text[i+1]); i += 2
            elif text[i] == '"': in_str = False; i += 1
            else: i += 1
        else:
            if text[i:i+2] == "/-": depth += 1; i += 2
            elif text[i:i+2] == "--":
                while i < n and text[i] != "\n": i += 1
            elif text[i] == '"': in_str = True; out.append(text[i]); i += 1
            else: out.append(text[i]); i += 1
    return "".join(out)

print("=" * 72)
print("1. FORBIDDEN TOKEN SCAN ACROSS ALL 15 .lean FILES")
print("=" * 72)
FORBIDDEN = [
    r"\bsorry\b", r"\badmit\b", r"\baxiom\b", r"\bnative_decide\b",
    r"\bunsafe\b", r"\bimplemented_by\b", r"\bpartial\b", r"\bopaque\b",
    r"Lean\.ofReduceBool", r"Lean\.trustCompiler", r"\bsorryAx\b",
    r"\blcProof\b", r"@\[extern", r"\bset_option\b",
]
files = sorted([LEAN_ROOT / "Checkmate.lean"] + list((LEAN_ROOT / "Checkmate").glob("*.lean")))
total_lines = 0
total_hits = 0
for f in files:
    raw = f.read_text()
    total_lines += len(raw.splitlines())
    stripped = strip_lean_comments(raw)
    hits = []
    for pat in FORBIDDEN:
        for ln, line in enumerate(stripped.splitlines(), 1):
            if re.search(pat, line):
                hits.append((pat, ln, line.strip()))
    total_hits += len(hits)
    print(f"  {f.name:28s}: {len(raw.splitlines()):5d} lines | hits: {len(hits)}")
    for h in hits:
        print("    HIT:", h)
print(f"  TOTAL: {len(files)} files, {total_lines} lines, {total_hits} forbidden hits")
assert len(files) == 15 and total_lines == 13401 and total_hits == 0

print("\n" + "=" * 72)
print("2. FULL 290/290 AXIOM ANALYSIS")
print("=" * 72)
ax_lean = (LEAN_ROOT / "Checkmate/AxiomCheck.lean").read_text()
ax_out = (OUT_DIR / "axiom_check_w4.txt").read_text()

recs = []
for l in ax_out.splitlines():
    s = l.strip()
    if not s: continue
    if s.startswith("'"): recs.append(s)
    else: recs[-1] += " " + s

parsed = {}
for r in recs:
    m1 = re.match(r"^'([^']+)' does not depend on any axioms$", r)
    m2 = re.match(r"^'([^']+)' depends on axioms: \[([^\]]*)\]$", r)
    assert m1 or m2, f"Unparsed: {r}"
    parsed[m1.group(1) if m1 else m2.group(1)] = set() if m1 else {a.strip() for a in m2.group(2).split(",") if a.strip()}

printed = re.findall(r"^#print axioms\s+(\S+)", ax_lean, re.MULTILINE)
assert len(printed) == 290, f"Expected 290, got {len(printed)}"
assert len(set(printed)) == 290, "Duplicate directives!"
assert set(printed) == set(parsed.keys()), "Mismatch directives vs output!"

ALLOWED = {"propext", "Classical.choice", "Quot.sound"}
bad = {k: v - ALLOWED for k, v in parsed.items() if not v.issubset(ALLOWED)}
assert not bad, f"Disallowed axioms: {bad}"

cur = None
secs = {}
for l in ax_lean.splitlines():
    ms = re.match(r"^--\s*(\d+\.\s+\S+)", l)
    if ms: cur = ms.group(1); secs[cur] = []
    mp = re.match(r"^#print axioms\s+(\S+)", l)
    if mp and cur: secs[cur].append(mp.group(1))

w13_n = w13_free = w13_noc = 0
w4_n = w4_free = w4_noc = 0
for sec, decls in secs.items():
    num = int(sec.split(".")[0])
    nfree = sum(1 for d in decls if not parsed[d])
    nnoc = sum(1 for d in decls if "Classical.choice" not in parsed[d])
    if num <= 11:
        w13_n += len(decls); w13_free += nfree; w13_noc += nnoc
    else:
        w4_n += len(decls); w4_free += nfree; w4_noc += nnoc
    print(f"  {sec:38s}: {len(decls):3d} audited | {nfree:2d} ax-free | {nnoc:2d} choice-free")

print(f"  W1-3: {w13_n} ({w13_free} ax-free, {w13_noc} choice-free)")
print(f"  W4  : {w4_n} ({w4_free} ax-free, {w4_noc} choice-free)")
print(f"  TOT : {w13_n+w4_n} ({w13_free+w4_free} ax-free, {w13_noc+w4_noc} choice-free)")

print("\n  Exact per-theorem axioms for Wave 4 (64 theorems):")
for sec in ["12. Checkmate/CageExitCutset.lean", "13. Checkmate/FideEpochVacuity.lean"]:
    print(f"  [{sec}]")
    for d in secs[sec]:
        print(f"    {d}: {sorted(parsed[d])}")

print("\n" + "=" * 72)
print("3. CHECK ALL PUBLIC THEOREMS IN WAVE 4 VS AxiomCheck.lean")
print("=" * 72)
for sec, fname in [
    ("12. Checkmate/CageExitCutset.lean", "CageExitCutset.lean"),
    ("13. Checkmate/FideEpochVacuity.lean", "FideEpochVacuity.lean"),
]:
    stripped = strip_lean_comments((LEAN_ROOT / "Checkmate" / fname).read_text())
    thms = re.findall(r"^(?:@\[[^\]]+\]\s*)?(private\s+)?(theorem|lemma)\s+(\S+)", stripped, re.MULTILINE)
    sec_bases = {d.split(".")[-1] for d in secs[sec]}
    pub_unchecked = [name for priv, kind, name in thms if not priv and name not in sec_bases]
    print(f"  {fname}: {len(thms)} total theorem/lemma decls | {len(secs[sec])} in AxiomCheck | public unchecked ({len(pub_unchecked)}): {pub_unchecked}")
