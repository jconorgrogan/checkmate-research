"""Assemble self-describing canonical certificate files under tracks/t04_home_postD/certs/."""
import os
from pathlib import Path
import chess as c

WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
CERTS = WORK / 'certs'
CERTS.mkdir(exist_ok=True)
H = [56, 63, 0, 7]

def rebuild_from_remove(z_home, s_turn, moves):
    b = c.Board()
    b.remove_piece_at(z_home)
    b.turn = bool(s_turn)
    for u in moves:
        b.push_uci(u)
    return b

def rebuild_from_start(wt, moves):
    b = c.Board()
    b.turn = bool(wt)
    for u in moves:
        b.push_uci(u)
    return b

# 1. direct_remove.cert: key = (board_fen, turn, rights, z_home) -> s_turn, moves
# Format: board_fen turn rights z_home s_turn moves...
direct_rem = {}
for name in ('nonstat', 'stat'):
    in_l = (WORK / f'{name}.in').read_text().splitlines()
    ct_l = (WORK / f'{name}.cert').read_text().splitlines()
    assert len(in_l) == len(ct_l)
    for il, cl in zip(in_l, ct_l):
        ip = il.split(); cp = cl.split()
        assert cp[1] == 'OK'
        z_home = int(ip[1]); rmask = int(ip[4])
        rights = sum(1 << H[j] for j in range(4) if (rmask >> j) & 1)
        s_turn = int(cp[2]); moves = cp[4:]
        b = rebuild_from_remove(z_home, s_turn, moves)
        k = (b.board_fen(), int(b.turn), rights, z_home)
        assert k not in direct_rem
        direct_rem[k] = (s_turn, moves)

with open(CERTS / 'direct_remove.cert', 'w') as f:
    for (fen, turn, rights, z_home), (s_turn, moves) in sorted(direct_rem.items()):
        f.write(f"{fen} {turn} {rights} {z_home} {s_turn} {' '.join(moves)}\n")
print(f"Wrote direct_remove.cert: {len(direct_rem)} entries")

# 2. direct_nxp_fide.cert: combine direct_fide1267.cert + direct_fide70.cert + direct_fide16.cert
# Format: board_fen turn rights wt moves...
nxp_games = {} # (fen, turn, rights) -> {0: moves, 1: moves}
def ingest_nxp(in_file, cert_file, rmask_idx):
    in_l = (WORK / in_file).read_text().splitlines()
    ct_l = (WORK / cert_file).read_text().splitlines()
    for line in ct_l:
        p = line.split()
        if p[2] != 'OK': continue
        pid, wt = int(p[0]), int(p[1])
        moves = p[4:]
        rmask = int(in_l[pid].split()[rmask_idx])
        rights = sum(1 << H[j] for j in range(4) if (rmask >> j) & 1)
        b = rebuild_from_start(wt, moves)
        assert b.halfmove_clock == 0
        k = (b.board_fen(), int(b.turn), rights)
        nxp_games.setdefault(k, {})[wt] = moves

ingest_nxp('direct_fide1267.in', 'direct_fide1267.cert', 7)
ingest_nxp('direct_fide70.in', 'direct_fide70.cert', 7)
ingest_nxp('direct_fide16.in', 'direct_fide16.cert', 7)

# Keep only entries with BOTH starters 0 and 1!
nxp_both = {k: v for k, v in nxp_games.items() if 0 in v and 1 in v}
with open(CERTS / 'direct_nxp_fide.cert', 'w') as f:
    for (fen, turn, rights), d in sorted(nxp_both.items()):
        for wt in (0, 1):
            f.write(f"{fen} {turn} {rights} {wt} {' '.join(d[wt])}\n")
print(f"Wrote direct_nxp_fide.cert: {len(nxp_both)} targets ({len(nxp_both)*2} games)")

# 3. direct_kf2_fide.cert: all 626 Depth-1 Ke1-f2 targets
# Format: board_fen turn rights z_home s_turn moves...
kf2_rem = {}
in_k = (WORK / 'kf2_626.in').read_text().splitlines()
ct_k = (WORK / 'kf2_626.cert').read_text().splitlines()
assert len(in_k) == len(ct_k) == 626
for il, cl in zip(in_k, ct_k):
    ip = il.split(); cp = cl.split()
    assert cp[1] == 'OK'
    z_home = int(ip[1]); rmask = int(ip[4])
    rights = sum(1 << H[j] for j in range(4) if (rmask >> j) & 1)
    s_turn = int(cp[2]); moves = cp[4:]
    b = rebuild_from_remove(z_home, s_turn, moves)
    assert b.halfmove_clock <= 1
    k = (b.board_fen(), int(b.turn), rights, z_home)
    assert k not in kf2_rem
    kf2_rem[k] = (s_turn, moves)

with open(CERTS / 'direct_kf2_fide.cert', 'w') as f:
    for (fen, turn, rights, z_home), (s_turn, moves) in sorted(kf2_rem.items()):
        f.write(f"{fen} {turn} {rights} {z_home} {s_turn} {' '.join(moves)}\n")
print(f"Wrote direct_kf2_fide.cert: {len(kf2_rem)} entries")

# 4. forced13_2cap.cert: all 3,999 targets (7,998 games)
# Format: board_fen turn rights wt moves...
f2_games = {}
in_f = (WORK / 'forced13_2cap.in').read_text().splitlines()
ct_f = (WORK / 'forced13_2cap.cert').read_text().splitlines()
for line in ct_f:
    p = line.split()
    assert p[2] == 'OK'
    pid, wt = int(p[0]), int(p[1])
    moves = p[5:]
    rmask = int(in_f[pid].split()[5])
    rights = sum(1 << H[j] for j in range(4) if (rmask >> j) & 1)
    b = rebuild_from_start(wt, moves)
    k = (b.board_fen(), int(b.turn), rights)
    f2_games.setdefault(k, {})[wt] = moves
assert len(f2_games) == 3999 and all(0 in v and 1 in v for v in f2_games.values())

with open(CERTS / 'forced13_2cap.cert', 'w') as f:
    for (fen, turn, rights), d in sorted(f2_games.items()):
        for wt in (0, 1):
            f.write(f"{fen} {turn} {rights} {wt} {' '.join(d[wt])}\n")
print(f"Wrote forced13_2cap.cert: {len(f2_games)} targets ({len(f2_games)*2} games)")
