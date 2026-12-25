#include "engine.h"
#include <omp.h>

void probe_inv(const string &id) {
    const auto &tb = T();
    int p4[4];
    for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
    sort(p4, p4 + 4);
    int wcount = 0;
    for (int i = 0; i < 4; i++) if (!col(p4[i])) wcount++;
    U m0[4];
    for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;

    uint64_t pass4 = 0, fail5 = 0, fail6 = 0;
    vector<string> f5_fens, f6_fens;
    double t0 = omp_get_wtime();

    #pragma omp parallel
    {
        Position f; f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k;
        for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];
        uint64_t lp4 = 0, lf5 = 0, lf6 = 0;
        vector<string> l5, l6;

        #pragma omp for schedule(dynamic, 1)
        for (int c = 0; c < 64; c++) {
            f.s[1] = c;
            U bk_att = tb.att[k][c], base_kings = ~(bit(c) | bk_att);
            auto dfs = [&](auto &&self, int d, U occ_nonk, U w_att_upper, bool has_chk) -> void {
                int pc = p4[d];
                bool is_blk = col(pc);
                U cand = m0[d] & ~(occ_nonk | bit(c));
                if (d > 0 && pc == p4[d - 1]) {
                    int prev = f.s[d + 1];
                    cand &= ~(bit(prev) | (bit(prev) - 1));
                }
                if (!is_blk && d == wcount - 1 && !has_chk) cand &= tb.checks[pc][c];
                if (is_blk) {
                    U e_uncov = bk_att & ~w_att_upper & ~occ_nonk;
                    int rem_blk = 4 - d;
                    if (__builtin_popcountll(e_uncov) > 3 + rem_blk) return;
                    if (rem_blk == 1) {
                        U ks = base_kings & ~occ_nonk, eu = e_uncov;
                        while (eu && ks) ks &= tb.att[K][pop(eu)];
                        if (!ks) cand &= e_uncov;
                    }
                }
                while (cand) {
                    int sq = pop(cand); f.s[d + 2] = sq;
                    U nocc = occ_nonk | bit(sq);
                    if (d < 3) {
                        U nw = w_att_upper; bool nc = has_chk;
                        if (!is_blk) { nw |= tb.att[pc][sq]; if (tb.checks[pc][c] & bit(sq)) nc = true; }
                        self(self, d + 1, nocc, nw, nc);
                    } else {
                        U attacked = 0; bool chk_ok = false;
                        for (int i = 0; i < wcount; i++) {
                            U cv = cover(p4[i], f.s[i + 2], nocc ^ bit(f.s[i + 2]));
                            attacked |= cv; if (cv & bit(c)) chk_ok = true;
                        }
                        if (!chk_ok) continue;
                        for (int i = wcount; i < 4; i++) attacked |= bit(f.s[i + 2]);
                        U kings = base_kings & ~nocc, open = bk_att & ~attacked;
                        while (open && kings) kings &= tb.att[K][pop(open)];
                        while (kings) {
                            int a = pop(kings); f.s[0] = a;
                            if (!f.mating()) continue;
                            if (!f.viable(4, true, true)) continue;
                            lp4++;
                            if (!f.viable(5, true, true)) {
                                lf5++;
                                if (l5.size() < 20) l5.push_back(f.fen());
                            } else if (!f.viable(6, true, true)) {
                                lf6++;
                                if (l6.size() < 20) l6.push_back(f.fen());
                            }
                        }
                    }
                }
            };
            dfs(dfs, 0, 0, 0, false);
        }
        #pragma omp critical
        {
            pass4 += lp4; fail5 += lf5; fail6 += lf6;
            for (auto &x : l5) if (f5_fens.size() < 20) f5_fens.push_back(x);
            for (auto &x : l6) if (f6_fens.size() < 20) f6_fens.push_back(x);
        }
    }
    cout << id << ": pass4=" << pass4 << " fail5=" << fail5 << " fail6=" << fail6
         << " (" << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s)\n" << flush;
    for (auto &x : f5_fens) cout << "  [F5] " << x << "\n";
    for (auto &x : f6_fens) cout << "  [F6] " << x << "\n";
}

int main() {
    for (string id : {"PBpp", "PPBp", "PNBp", "PBBp", "PPPB", "PPNB", "PPBB", "PNBB", "PBBB"}) {
        probe_inv(id);
    }
    return 0;
}
