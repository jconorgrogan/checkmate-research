#include "engine.h"
#include <omp.h>

struct Stats6Ex {
    uint64_t geom = 0, fail_static = 0, fail1 = 0, fail2 = 0, fail3 = 0, fail4 = 0, pass = 0;
    uint64_t retained_rights_geom = 0;
};

Stats6Ex run6(const string &id) {
    const auto &tb = T();
    int p4[4];
    for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
    sort(p4, p4 + 4);
    int wcount = 0;
    for (int i = 0; i < 4; i++) if (!col(p4[i])) wcount++;
    assert(wcount >= 1);

    U m0[4];
    for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;

    Stats6Ex total;
    #pragma omp parallel
    {
        Stats6Ex loc;
        Position f;
        f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k;
        for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];

        #pragma omp for schedule(dynamic, 1)
        for (int c = 0; c < 64; c++) {
            f.s[1] = c;
            U bk_att = tb.att[k][c];
            U base_kings = ~(bit(c) | bk_att);

            auto dfs = [&](auto &&self, int d, U occ_nonk, U w_att_upper, bool has_chk) -> void {
                int pc = p4[d];
                bool is_blk = col(pc);
                U cand = m0[d] & ~(occ_nonk | bit(c));
                if (d > 0 && pc == p4[d - 1]) {
                    int prev = f.s[d + 1];
                    cand &= ~(bit(prev) | (bit(prev) - 1));
                }
                if (!is_blk && d == wcount - 1 && !has_chk) {
                    cand &= tb.checks[pc][c];
                }
                if (is_blk) {
                    U e_uncov = bk_att & ~w_att_upper & ~occ_nonk;
                    int rem_blk = 4 - d;
                    int n_unc = __builtin_popcountll(e_uncov);
                    if (n_unc > 3 + rem_blk) return;
                    if (rem_blk == 1) {
                        U ks = base_kings & ~occ_nonk;
                        U eu = e_uncov;
                        while (eu && ks) ks &= tb.att[K][pop(eu)];
                        if (!ks) cand &= e_uncov;
                    }
                    if (wcount == 1) {
                        cand &= ~tb.lineTo[f.s[2]][c];
                    }
                }

                while (cand) {
                    int sq = pop(cand);
                    f.s[d + 2] = sq;
                    U nocc = occ_nonk | bit(sq);
                    if (d < 3) {
                        U nw_att = w_att_upper;
                        bool nchk = has_chk;
                        if (!is_blk) {
                            nw_att |= tb.att[pc][sq];
                            if (tb.checks[pc][c] & bit(sq)) nchk = true;
                        }
                        self(self, d + 1, nocc, nw_att, nchk);
                    } else {
                        U attacked = 0;
                        bool chk_ok = false;
                        for (int i = 0; i < wcount; i++) {
                            U cv = cover(p4[i], f.s[i + 2], nocc ^ bit(f.s[i + 2]));
                            attacked |= cv;
                            if (cv & bit(c)) chk_ok = true;
                        }
                        if (!chk_ok) continue;
                        for (int i = wcount; i < 4; i++) attacked |= bit(f.s[i + 2]);
                        U kings = base_kings & ~nocc;
                        U open = bk_att & ~attacked;
                        while (open && kings) kings &= tb.att[K][pop(open)];
                        while (kings) {
                            int a = pop(kings);
                            f.s[0] = a;
                            if (!f.mating()) continue;
                            loc.geom++;
                            if (!f.static_ok(true)) { loc.fail_static++; continue; }
                            if (!f.viable(4, true, true)) {
                                if (!f.viable(1, true, true)) loc.fail1++;
                                else if (!f.viable(2, true, true)) loc.fail2++;
                                else if (!f.viable(3, true, true)) loc.fail3++;
                                else loc.fail4++;
                            } else {
                                loc.pass++;
                            }
                        }
                    }
                }
            };
            dfs(dfs, 0, 0, 0, false);
        }

        #pragma omp critical
        {
            total.geom += loc.geom; total.fail_static += loc.fail_static;
            total.fail1 += loc.fail1; total.fail2 += loc.fail2;
            total.fail3 += loc.fail3; total.fail4 += loc.fail4;
            total.pass += loc.pass;
        }
    }
    return total;
}

int main() {
    // 1. Full 140-multiset Guard-Proof calibration!
    double t0 = omp_get_wtime();
    string wnp = "PN", b5 = "pnbrq";
    uint64_t guard_sum = 0, guard_geom = 0;
    int guard_cnt = 0;
    // Generate all 140 multisets with >=1 piece in {P,N} and rest in {p,n,b,r,q}
    auto gen_ms = [&](const string &alph, int k) {
        vector<string> res;
        string cur;
        auto rec = [&](auto &&self, int start, int rem) -> void {
            if (rem == 0) { res.push_back(cur); return; }
            for (int i = start; i < (int)alph.size(); i++) {
                cur.push_back(alph[i]);
                self(self, i, rem - 1);
                cur.pop_back();
            }
        };
        rec(rec, 0, k);
        return res;
    };
    for (int w = 1; w <= 4; w++) {
        auto ws = gen_ms(wnp, w);
        auto bs = gen_ms(b5, 4 - w);
        for (auto &wm : ws) for (auto &bm : bs) {
            auto r = run6(wm + bm);
            guard_sum += r.pass;
            guard_geom += r.geom;
            guard_cnt++;
        }
    }
    double dt_guard = omp_get_wtime() - t0;
    cout << "FULL GUARD-PROOF CALIBRATION (" << guard_cnt << " multisets): geom=" << guard_geom
         << " pass=" << guard_sum << " (expected 16817042) [" << (guard_sum == 16817042 ? "EXACT MATCH" : "MISMATCH")
         << "] in " << fixed << setprecision(2) << dt_guard << "s\n" << flush;
    assert(guard_sum == 16817042);

    // 2. Priority 1: KB vs K+3, KR vs K+3, KQ vs K+3 (105 disjoint multisets!)
    auto b3 = gen_ms(b5, 3);
    ofstream csv("/Users/computer/checkmate-work/tracks/t16_six_piece/p1_upper.csv");
    csv << "inventory,geom,fail_static,fail1,fail2,fail3,fail4,pass4\n";
    for (char w : {'B', 'R', 'Q'}) {
        double tw0 = omp_get_wtime();
        uint64_t s_geom = 0, s_st = 0, s_f1 = 0, s_f2 = 0, s_f3 = 0, s_f4 = 0, s_pass = 0;
        for (auto &bm : b3) {
            string id = string(1, w) + bm;
            auto r = run6(id);
            csv << id << "," << r.geom << "," << r.fail_static << "," << r.fail1 << ","
                << r.fail2 << "," << r.fail3 << "," << r.fail4 << "," << r.pass << "\n";
            s_geom += r.geom; s_st += r.fail_static; s_f1 += r.fail1; s_f2 += r.fail2;
            s_f3 += r.fail3; s_f4 += r.fail4; s_pass += r.pass;
        }
        double dtw = omp_get_wtime() - tw0;
        cout << "K" << w << " vs K+3 (35 multisets): geom=" << s_geom << " st=" << s_st
             << " f1..4=" << s_f1 << "," << s_f2 << "," << s_f3 << "," << s_f4
             << " pass4=" << s_pass << " (" << fixed << setprecision(2) << dtw << "s)\n" << flush;
    }
    return 0;
}
