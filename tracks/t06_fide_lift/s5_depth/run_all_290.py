#!/usr/bin/env python3
"""
Run instrumented exact-BFS quiet-depth measurement (plus_depth) across ALL 290 groups
of Checkmate-31-Equality (39,912,246,850 targets!), verifying exact match against targets.log.
Cleans up temporary pre.bin files after each tag completes.
"""
import concurrent.futures
import pathlib
import shutil
import subprocess
import time

S5_DIR = pathlib.Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/s5"
)
QLEFT = pathlib.Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/queen-left.txt"
)
EXCL = pathlib.Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late/excludes"
)
WORK = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift/s5_depth")
RIGHTS5 = WORK / "rights5"
PLUS_DEPTH = WORK / "plus_depth"
BASE = WORK / "base"


def run_group(args):
    grp, d, exp_frames, exp_tot, exp_left = args
    cmd = [
        str(PLUS_DEPTH),
        grp,
        str(d),
        str(BASE),
        str(S5_DIR),
        str(QLEFT),
        str(EXCL),
    ]
    res = subprocess.run(cmd, capture_output=True, text=True, check=True)
    parts = res.stdout.strip().split()
    assert len(parts) == 9, res.stdout
    g, dd, fr, tot, left, m0, mt0, mnz, mtnz = (
        parts[0],
        int(parts[1]),
        int(parts[2]),
        int(parts[3]),
        int(parts[4]),
        int(parts[5]),
        int(parts[6]),
        int(parts[7]),
        int(parts[8]),
    )
    assert (g, dd, fr, tot, left) == (grp, d, exp_frames, exp_tot, exp_left), (
        f"MISMATCH {grp}.{d}: got {(fr,tot,left)} vs expected {(exp_frames,exp_tot,exp_left)}"
    )
    return (g, dd, fr, tot, left, m0, mt0, mnz, mtnz)


def main():
    t0 = time.time()
    targets = []
    for line in (S5_DIR / "targets.log").read_text().splitlines():
        grp, d, fr, tot, left = line.split()
        targets.append((grp, int(d), int(fr), int(tot), int(left)))
    assert len(targets) == 290

    by_tag = {}
    for row in targets:
        tag = row[0][1:]
        by_tag.setdefault(tag, []).append(row)

    all_results = []
    for tag in sorted(by_tag):
        t_tag = time.time()
        tag_dir = BASE / tag
        tag_dir.mkdir(parents=True, exist_ok=True)
        pre_bin = tag_dir / "pre.bin"
        if not pre_bin.exists():
            subprocess.run([str(RIGHTS5), "0", tag], cwd=str(tag_dir), check=True, capture_output=True)
        with concurrent.futures.ThreadPoolExecutor(max_workers=8) as ex:
            res = list(ex.map(run_group, by_tag[tag]))
        all_results.extend(res)
        # Clean up pre.bin immediately to keep disk tidy!
        pre_bin.unlink()
        m0_max = max(r[5] for r in res)
        mt0_max = max(r[6] for r in res)
        mnz_max = max(r[7] for r in res)
        mtnz_max = max(r[8] for r in res)
        print(
            f"Tag {tag} ({len(res):2d} groups) verified OK in {time.time()-t_tag:5.1f}s | "
            f"max_ply(mask=0)={m0_max} (target={mt0_max}), max_ply(mask>0)={mnz_max} (target={mtnz_max})",
            flush=True,
        )

    assert len(all_results) == 290
    out_path = WORK / "s5_all_290_depths.tsv"
    with open(out_path, "w") as f:
        f.write("group\tdest\tframes\ttargets\tleft\tmax_ply_m0\tmax_target_ply_m0\tmax_ply_nz\tmax_target_ply_nz\n")
        for r in sorted(all_results):
            f.write("\t".join(map(str, r)) + "\n")

    print("=" * 72)
    print(f"ALL 290 GROUPS VERIFIED (39,912,246,850 targets, 60,683 misses) in {time.time()-t0:.1f}s!")
    print(f"  Global max_ply (mask == 0):        {max(r[5] for r in all_results)} (max target ply: {max(r[6] for r in all_results)})")
    print(f"  Global max_ply (mask > 0, reset!): {max(r[7] for r in all_results)} (max target ply: {max(r[8] for r in all_results)})")
    worst_m0 = max(all_results, key=lambda r: (r[6], r[5]))
    worst_nz = max(all_results, key=lambda r: (r[8], r[7]))
    print(f"  Worst mask=0 group:  {worst_m0}")
    print(f"  Worst mask>0 group:  {worst_nz}")
    print(f"  Saved full table to {out_path}")


if __name__ == "__main__":
    main()
