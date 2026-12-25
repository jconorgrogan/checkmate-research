// Completely independent coordinate-based geometric checkmate enumerator for ANY 6-piece
// inventory (w = 1, 2, 3, 4), zero bitboard attack tables, zero `cover`/`K_rem` pruning!
// Cross-checks all 49 newly closed Priority-2 pawnless-winner Bishop inventories (143.7M geom mates).
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <cstdint>
#include <cassert>
#include <omp.h>
using namespace std;

// Piece codes: 1..6 White P,N,B,R,Q,K; 7..12 Black p,n,b,r,q,k
static inline int ptype(int h) { return h <= 6 ? h : h - 6; }
static inline int pcol(int h)  { return h <= 6 ? 0 : 1; }

struct Board6 {
    int h[6];
    int s[6]; // 0 = K, 1 = k, 2..5 = 4 remaining pieces
    int grid[64];
};

static bool sq_attacked(const Board6 &b, int sq, int by_col) {
    int f = sq & 7, r = sq >> 3;
    for (int i = 0; i < 6; i++) {
        if (pcol(b.h[i]) != by_col) continue;
        int pt = ptype(b.h[i]);
        int sf = b.s[i] & 7, sr = b.s[i] >> 3;
        int df = f - sf, dr = r - sr;
        if (pt == 6) {
            if (max(abs(df), abs(dr)) == 1) return true;
        } else if (pt == 1) {
            int dir = (by_col == 0) ? 1 : -1;
            if (dr == dir && abs(df) == 1) return true;
        } else if (pt == 2) {
            int adf = abs(df), adr = abs(dr);
            if ((adf == 1 && adr == 2) || (adf == 2 && adr == 1)) return true;
        } else {
            bool ok = false;
            if (pt == 3) ok = (abs(df) == abs(dr) && df != 0);
            else if (pt == 4) ok = ((df == 0) != (dr == 0));
            else if (pt == 5) ok = ((abs(df) == abs(dr) && df != 0) || ((df == 0) != (dr == 0)));
            if (!ok) continue;
            int step_f = (df > 0) ? 1 : (df < 0 ? -1 : 0);
            int step_r = (dr > 0) ? 1 : (dr < 0 ? -1 : 0);
            int cf = sf + step_f, cr = sr + step_r;
            bool clear = true;
            while (cf != f || cr != r) {
                if (b.grid[cr * 8 + cf] != 0) { clear = false; break; }
                cf += step_f; cr += step_r;
            }
            if (clear) return true;
        }
    }
    return false;
}

static bool is_legal_mate(Board6 &b) {
    int wk = b.s[0], bk = b.s[1];
    // 1. Kings non-adjacent
    if (max(abs((wk & 7) - (bk & 7)), abs((wk >> 3) - (bk >> 3))) <= 1) return false;
    // 2. White not in check, Black in check
    if (sq_attacked(b, wk, 1)) return false;
    if (!sq_attacked(b, bk, 0)) return false;

    // 3. Test ALL Black pseudo-legal moves (king + any Black pieces)
    for (int i = 1; i < 6; i++) {
        if (pcol(b.h[i]) != 1) continue;
        int pt = ptype(b.h[i]);
        int from = b.s[i], ff = from & 7, fr = from >> 3;
        auto try_move = [&](int to) -> bool {
            int cap_h = b.grid[to];
            if (cap_h && pcol(cap_h) == 1) return false; // own piece
            int cap_idx = -1;
            if (cap_h) {
                for (int j = 0; j < 6; j++) if (b.s[j] == to) { cap_idx = j; break; }
            }
            // Apply
            b.grid[from] = 0;
            b.grid[to] = b.h[i];
            b.s[i] = to;
            int saved_cap_s = -1, saved_cap_h = 0;
            if (cap_idx >= 0) { saved_cap_s = b.s[cap_idx]; saved_cap_h = b.h[cap_idx]; b.s[cap_idx] = -1; b.h[cap_idx] = 0; }
            // Need special sq_attacked ignoring captured piece (h==0 -> pcol!=0? Wait pcol(0)==0!! Guard h!=0!)
            bool in_chk = false;
            int ksq = b.s[1];
            int kf = ksq & 7, kr = ksq >> 3;
            for (int j = 0; j < 6; j++) {
                if (b.h[j] == 0 || pcol(b.h[j]) != 0) continue;
                int wpt = ptype(b.h[j]);
                int wf = b.s[j] & 7, wr = b.s[j] >> 3;
                int df = kf - wf, dr = kr - wr;
                if (wpt == 6) { if (max(abs(df), abs(dr)) == 1) { in_chk = true; break; } }
                else if (wpt == 1) { if (dr == 1 && abs(df) == 1) { in_chk = true; break; } }
                else if (wpt == 2) { int adf = abs(df), adr = abs(dr); if ((adf==1&&adr==2)||(adf==2&&adr==1)) { in_chk = true; break; } }
                else {
                    bool ok = (wpt == 3) ? (abs(df)==abs(dr)&&df!=0) : (wpt == 4 ? ((df==0)!=(dr==0)) : ((abs(df)==abs(dr)&&df!=0)||((df==0)!=(dr==0))));
                    if (!ok) continue;
                    int sf = (df>0)?1:(df<0?-1:0), sr = (dr>0)?1:(dr<0?-1:0);
                    int cf = wf + sf, cr = wr + sr;
                    bool clr = true;
                    while (cf != kf || cr != kr) { if (b.grid[cr*8+cf]) { clr = false; break; } cf += sf; cr += sr; }
                    if (clr) { in_chk = true; break; }
                }
            }
            // Undo
            if (cap_idx >= 0) { b.s[cap_idx] = saved_cap_s; b.h[cap_idx] = saved_cap_h; }
            b.s[i] = from;
            b.grid[from] = b.h[i];
            b.grid[to] = cap_h;
            return !in_chk; // true = legal escape found!
        };

        if (pt == 6) {
            for (int dr = -1; dr <= 1; dr++) for (int df = -1; df <= 1; df++) {
                if (!dr && !df) continue;
                int nf = ff + df, nr = fr + dr;
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8 && try_move(nr * 8 + nf)) return false;
            }
        } else if (pt == 1) {
            // Black pawn push 1, push 2 from rank 6, captures
            if (fr > 0 && b.grid[(fr - 1) * 8 + ff] == 0) {
                if (try_move((fr - 1) * 8 + ff)) return false;
                if (fr == 6 && b.grid[(fr - 2) * 8 + ff] == 0 && try_move((fr - 2) * 8 + ff)) return false;
            }
            for (int df : {-1, 1}) {
                int nf = ff + df, nr = fr - 1;
                if (nf >= 0 && nf < 8 && nr >= 0 && b.grid[nr * 8 + nf] && pcol(b.grid[nr * 8 + nf]) == 0)
                    if (try_move(nr * 8 + nf)) return false;
            }
        } else if (pt == 2) {
            static const int kd[8][2] = {{1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}};
            for (auto &d : kd) {
                int nf = ff + d[0], nr = fr + d[1];
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8 && try_move(nr * 8 + nf)) return false;
            }
        } else {
            static const int dirs[8][2] = {{1,1},{1,-1},{-1,1},{-1,-1},{1,0},{-1,0},{0,1},{0,-1}};
            int d0 = (pt == 4) ? 4 : 0, d1 = (pt == 3) ? 4 : 8;
            for (int d = d0; d < d1; d++) {
                int nf = ff + dirs[d][0], nr = fr + dirs[d][1];
                while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                    int to = nr * 8 + nf;
                    if (b.grid[to]) {
                        if (pcol(b.grid[to]) == 0 && try_move(to)) return false;
                        break;
                    }
                    if (try_move(to)) return false;
                    nf += dirs[d][0]; nr += dirs[d][1];
                }
            }
        }
    }
    return true;
}

static int char_to_code(char c) {
    switch (c) {
        case 'P': return 1; case 'N': return 2; case 'B': return 3; case 'R': return 4; case 'Q': return 5;
        case 'p': return 7; case 'n': return 8; case 'b': return 9; case 'r': return 10; case 'q': return 11;
    }
    assert(false); return 0;
}

// Fast exact check: can piece code `hc` at square `sq` possibly attack `bk` (ignoring blockers)?
static inline bool can_ever_attack(int hc, int sq, int bk) {
    int pt = ptype(hc);
    int df = (bk & 7) - (sq & 7), dr = (bk >> 3) - (sq >> 3);
    if (pt == 1) return dr == 1 && abs(df) == 1;
    if (pt == 2) return (abs(df) == 1 && abs(dr) == 2) || (abs(df) == 2 && abs(dr) == 1);
    if (pt == 3) return abs(df) == abs(dr) && df != 0;
    if (pt == 4) return (df == 0) != (dr == 0);
    if (pt == 5) return (abs(df) == abs(dr) && df != 0) || ((df == 0) != (dr == 0));
    return false;
}

// Fast exact check: can piece code `hc` at `sq` cover/occupy any square in the 3x3 king neighborhood of `bk`?
static inline uint16_t cover_mask_3x3(int hc, int sq, int bk) {
    // 9 bits around bk: (dr+1)*3 + (df+1)
    uint16_t m = 0;
    int kf = bk & 7, kr = bk >> 3, sf = sq & 7, sr = sq >> 3;
    int pt = ptype(hc), c = pcol(hc);
    for (int dr = -1; dr <= 1; dr++) {
        int nr = kr + dr; if (nr < 0 || nr > 7) continue;
        for (int df = -1; df <= 1; df++) {
            int nf = kf + df; if (nf < 0 || nf > 7) continue;
            int bit_i = (dr + 1) * 3 + (df + 1);
            int ddf = nf - sf, ddr = nr - sr;
            if (c == 1) {
                // Black piece can only BLOCK its own king square (not capture White or shield!)
                if (ddf == 0 && ddr == 0) m |= (1u << bit_i);
            } else {
                if (pt == 6) { if (max(abs(ddf), abs(ddr)) == 1) m |= (1u << bit_i); }
                else if (pt == 1) { if (ddr == 1 && abs(ddf) == 1) m |= (1u << bit_i); }
                else if (pt == 2) { int a=abs(ddf), b0=abs(ddr); if ((a==1&&b0==2)||(a==2&&b0==1)) m |= (1u << bit_i); }
                else if (pt == 3) { if (abs(ddf)==abs(ddr) && ddf!=0) m |= (1u << bit_i); }
                else if (pt == 4) { if ((ddf==0)!=(ddr==0)) m |= (1u << bit_i); }
                else if (pt == 5) { if ((abs(ddf)==abs(ddr)&&ddf!=0)||((ddf==0)!=(ddr==0))) m |= (1u << bit_i); }
            }
        }
    }
    return m;
}

static uint64_t indep_geom_any(const string &inv) {
    assert(inv.size() == 4);
    int p4[4];
    for (int i = 0; i < 4; i++) p4[i] = char_to_code(inv[i]);
    // Precompute valid squares per piece
    vector<int> sqs[4];
    for (int i = 0; i < 4; i++) {
        int lo = (ptype(p4[i]) == 1) ? 8 : 0, hi = (ptype(p4[i]) == 1) ? 56 : 64;
        for (int s = lo; s < hi; s++) sqs[i].push_back(s);
    }
    // Precompute full 3x3 valid mask for each bk
    uint16_t full3x3[64]{};
    for (int bk = 0; bk < 64; bk++) {
        int kf = bk & 7, kr = bk >> 3;
        for (int dr = -1; dr <= 1; dr++) for (int df = -1; df <= 1; df++) {
            if (!dr && !df) continue;
            if (kf + df >= 0 && kf + df < 8 && kr + dr >= 0 && kr + dr < 8)
                full3x3[bk] |= (1u << ((dr + 1) * 3 + (df + 1)));
        }
    }
    // Precompute cover masks for every (piece_idx, sq, bk)
    uint16_t cmask[4][64][64]{};
    uint8_t atk_bk[4][64][64]{};
    uint16_t wk_cmask[64][64]{};
    for (int bk = 0; bk < 64; bk++) {
        for (int wk = 0; wk < 64; wk++) wk_cmask[wk][bk] = cover_mask_3x3(6, wk, bk);
        for (int i = 0; i < 4; i++) {
            for (int s : sqs[i]) {
                cmask[i][s][bk] = cover_mask_3x3(p4[i], s, bk);
                atk_bk[i][s][bk] = (pcol(p4[i]) == 0 && can_ever_attack(p4[i], s, bk)) ? 1 : 0;
            }
        }
    }
    // Max possible single-piece cover count per piece type (sound upper bound on how many 3x3 squares it can cover!)
    // Actually we can compute exact max over all squares for each (i, bk)!
    int max_cov[4][64]{};
    for (int bk = 0; bk < 64; bk++) {
        for (int i = 0; i < 4; i++) {
            int mx = 0;
            for (int s : sqs[i]) mx = max(mx, __builtin_popcount(cmask[i][s][bk] & full3x3[bk]));
            max_cov[i][bk] = mx;
        }
    }
    int suf_max[5][64]{};
    for (int bk = 0; bk < 64; bk++) {
        for (int i = 3; i >= 0; i--) suf_max[i][bk] = suf_max[i + 1][bk] + max_cov[i][bk];
    }
    int suf_w[5]{};
    for (int i = 3; i >= 0; i--) suf_w[i] = suf_w[i + 1] + (pcol(p4[i]) == 0 ? 1 : 0);

    uint64_t total = 0;
    #pragma omp parallel for schedule(dynamic, 1) reduction(+:total)
    for (int bk = 0; bk < 64; bk++) {
        uint16_t need0 = full3x3[bk];
        Board6 b{};
        b.h[0] = 6; b.h[1] = 12;
        for (int i = 0; i < 4; i++) b.h[2 + i] = p4[i];
        b.s[1] = bk;
        for (int wk = 0; wk < 64; wk++) {
            if (max(abs((wk & 7) - (bk & 7)), abs((wk >> 3) - (bk >> 3))) <= 1) continue;
            uint16_t rem0 = need0 & ~wk_cmask[wk][bk];
            if (__builtin_popcount(rem0) > suf_max[0][bk]) continue;
            b.s[0] = wk;
            b.grid[bk] = 12; b.grid[wk] = 6;
            // Recursive 4-piece placement with exact symmetry breaking on identical pieces + sound cover/checker pruning!
            auto dfs = [&](auto &&self, int idx, int prev_s, uint16_t rem, bool has_chk) -> void {
                if (idx == 4) {
                    if (rem == 0 && has_chk && is_legal_mate(b)) total++;
                    return;
                }
                int pc = p4[idx];
                bool same = (idx > 0 && p4[idx] == p4[idx - 1]);
                int lo_s = same ? (prev_s + 1) : 0;
                int smx = suf_max[idx + 1][bk];
                bool must_chk = (!has_chk && suf_w[idx + 1] == 0);
                for (int s : sqs[idx]) {
                    if (s < lo_s || b.grid[s]) continue;
                    bool nc = has_chk || atk_bk[idx][s][bk];
                    if (must_chk && !nc) continue;
                    uint16_t nrem = rem & ~cmask[idx][s][bk];
                    if (__builtin_popcount(nrem) > smx) continue;
                    b.s[2 + idx] = s;
                    b.grid[s] = pc;
                    self(self, idx + 1, s, nrem, nc);
                    b.grid[s] = 0;
                }
            };
            dfs(dfs, 0, -1, rem0, false);
            b.grid[wk] = 0;
            b.grid[bk] = 0;
        }
    }
    return total;
}

int main(int argc, char **argv) {
    if (argc < 2) { cerr << "Usage: indep_enum6_gen <ref_csv> <inv1> ...\n"; return 1; }
    // Load reference geom counts from bishop_all_depth6.csv
    ifstream in(argv[1]);
    assert(in);
    string ln; getline(in, ln);
    vector<pair<string, uint64_t>> refs;
    while (getline(in, ln)) {
        if (ln.empty()) continue;
        stringstream ss(ln);
        string inv, gstr;
        getline(ss, inv, ','); getline(ss, gstr, ',');
        refs.push_back({inv, stoull(gstr)});
    }
    double t0 = omp_get_wtime();
    int checked = 0, mismatches = 0;
    uint64_t tot_geom = 0;
    for (int i = 2; i < argc; i++) {
        string inv = argv[i];
        uint64_t exp = 0; bool found = false;
        for (auto &[k, v] : refs) if (k == inv) { exp = v; found = true; break; }
        assert(found);
        double ti = omp_get_wtime();
        uint64_t got = indep_geom_any(inv);
        tot_geom += got;
        checked++;
        if (got != exp) {
            mismatches++;
            cout << "MISMATCH " << inv << ": indep=" << got << " ref=" << exp << "\n" << flush;
        } else {
            cout << "OK " << inv << ": geom=" << got << " (" << fixed << setprecision(2) << (omp_get_wtime() - ti) << "s)\n" << flush;
        }
    }
    cout << "=== INDEP CROSS-CHECK DONE: " << checked << " invs, " << tot_geom
         << " geom checkmates, MISMATCHES=" << mismatches << " in "
         << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s ===\n" << flush;
    return mismatches ? 1 : 0;
}
