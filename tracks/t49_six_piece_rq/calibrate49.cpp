// Zero-bug calibration check for engine49.h against Guard-Proof (140 invs = 16,817,042)
// and t16 benchmarks (Bppb=210,192, Rppp pass4=2,766,220, Rppr=5,191,546, NBpp=702,414).
#include "engine49.h"
#include <omp.h>

static void gen_ms(const string &alph, int k, int start, string &cur, vector<string> &out) {
    if ((int)cur.size() == k) { out.push_back(cur); return; }
    for (int i = start; i < (int)alph.size(); i++) {
        cur.push_back(alph[i]);
        gen_ms(alph, k, i, cur, out);
        cur.pop_back();
    }
}

struct ScanRes { uint64_t geom=0, st=0, f1=0, f2=0, f3=0, f4=0, pass4=0; };

ScanRes scan_inv(const string &id) {
    const auto &tb = T();
    int p4[4];
    for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
    sort(p4, p4 + 4);
    int wcount = 0;
    for (int i = 0; i < 4; i++) if (!col(p4[i])) wcount++;
    U m0[4];
    for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;

    ScanRes tot;
    #pragma omp parallel
    {
        ScanRes loc;
        Position f; f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k;
        for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];
        #pragma omp for schedule(dynamic, 1)
        for (int c = 0; c < 64; c++) {
            f.s[1] = c;
            U bk_att = tb.att[k][c], base_kings = ~(bit(c) | bk_att);
            auto dfs = [&](auto &&self, int d, U occ_nonk, U w_att_upper, bool has_chk) -> void {
                int pc = p4[d]; bool is_blk = col(pc);
                U cand = m0[d] & ~(occ_nonk | bit(c));
                if (d > 0 && pc == p4[d - 1]) { int prev = f.s[d + 1]; cand &= ~(bit(prev) | (bit(prev) - 1)); }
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
                    if (wcount == 1) cand &= ~tb.lineTo[f.s[2]][c];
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
                            loc.geom++;
                            if (!f.static_ok(true)) { loc.st++; continue; }
                            if (!f.viable(4, true, true)) {
                                if (!f.viable(1, true, true)) loc.f1++;
                                else if (!f.viable(2, true, true)) loc.f2++;
                                else if (!f.viable(3, true, true)) loc.f3++;
                                else loc.f4++;
                                continue;
                            }
                            loc.pass4++;
                        }
                    }
                }
            };
            dfs(dfs, 0, 0, 0, false);
        }
        #pragma omp critical
        {
            tot.geom += loc.geom; tot.st += loc.st; tot.f1 += loc.f1;
            tot.f2 += loc.f2; tot.f3 += loc.f3; tot.f4 += loc.f4; tot.pass4 += loc.pass4;
        }
    }
    return tot;
}

int main() {
    double t0 = omp_get_wtime();
    // 1. All 140 Guard-Proof inventories
    uint64_t g_geom = 0, g_pass = 0;
    int n_guard = 0;
    for (int w = 1; w <= 4; w++) {
        vector<string> ws, bs; string cur;
        gen_ms("PN", w, 0, cur, ws); cur.clear();
        gen_ms("pnbrq", 4 - w, 0, cur, bs);
        for (auto &wm : ws) for (auto &bm : bs) {
            auto r = scan_inv(wm + bm);
            g_geom += r.geom; g_pass += r.pass4; n_guard++;
        }
    }
    cout << "Guard-Proof (" << n_guard << " invs): geom=" << g_geom << " pass4=" << g_pass
         << " (expected 16817042) diff=" << (int64_t(g_pass) - 16817042)
         << " in " << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s\n";
    assert(n_guard == 140 && g_pass == 16817042);

    // 2. Spot-check t16 benchmarks
    pair<string, uint64_t> tests[] = {
        {"Bppb", 210192}, {"Rppp", 2766220}, {"Rppr", 5191546}, {"NBpp", 702414}
    };
    for (auto &[id, exp] : tests) {
        auto r = scan_inv(id);
        cout << id << ": geom=" << r.geom << " st=" << r.st << " f1=" << r.f1
             << " f2=" << r.f2 << " f3=" << r.f3 << " pass4=" << r.pass4
             << " (exp " << exp << ") diff=" << (int64_t(r.pass4) - int64_t(exp)) << "\n";
        assert(r.pass4 == exp);
    }
    cout << "CALIBRATION 100% PASSED (ZERO DIFF)!\n";
    return 0;
}
