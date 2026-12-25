#include "engine.h"
#include <omp.h>

struct Stats6Ex {
    uint64_t geom = 0, fail_static = 0, fail1 = 0, fail2 = 0, fail3 = 0, fail4 = 0, pass = 0;
};

Stats6Ex run6(const string &id) {
    const auto &tb = T();
    int p4[4];
    for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
    sort(p4, p4 + 4);
    int wcount = 0;
    for (int i = 0; i < 4; i++) if (!col(p4[i])) wcount++;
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
                    if (wcount == 1) cand &= ~tb.lineTo[f.s[2]][c];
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
    auto gen_ms = [&](const string &alph, int k) {
        vector<string> res; string cur;
        auto rec = [&](auto &&self, int start, int rem) -> void {
            if (rem == 0) { res.push_back(cur); return; }
            for (int i = start; i < (int)alph.size(); i++) {
                cur.push_back(alph[i]); self(self, i, rem - 1); cur.pop_back();
            }
        };
        rec(rec, 0, k); return res;
    };
    string b5 = "pnbrq";

    // Scan ALL 85 remaining Bishop-only-heavy multisets (K+B+{P,N,B}, w=2,3,4, NO R/Q)
    ofstream csv("/Users/computer/checkmate-work/tracks/t16_six_piece/bishop_all_upper.csv");
    csv << "inventory,geom,fail_static,fail1,fail2,fail3,fail4,pass4\n";
    uint64_t g_geom = 0, g_st = 0, g_f1 = 0, g_f2 = 0, g_f3 = 0, g_f4 = 0, g_pass = 0;
    double t_all = omp_get_wtime();
    for (int w = 1; w <= 4; w++) {
        double tw = omp_get_wtime();
        uint64_t w_geom = 0, w_st = 0, w_f1 = 0, w_f2 = 0, w_f3 = 0, w_f4 = 0, w_pass = 0;
        int cnt = 0;
        for (auto &wm : gen_ms("PNB", w)) {
            if (wm.find('B') == string::npos) continue;
            for (auto &bm : gen_ms(b5, 4 - w)) {
                string id = wm + bm;
                auto r = run6(id);
                csv << id << "," << r.geom << "," << r.fail_static << "," << r.fail1 << ","
                    << r.fail2 << "," << r.fail3 << "," << r.fail4 << "," << r.pass << "\n";
                w_geom += r.geom; w_st += r.fail_static; w_f1 += r.fail1; w_f2 += r.fail2;
                w_f3 += r.fail3; w_f4 += r.fail4; w_pass += r.pass;
                cnt++;
            }
        }
        cout << "Bishop-minor w=" << w << " (" << cnt << " multisets): geom=" << w_geom
             << " st=" << w_st << " f1..4=" << w_f1 << "," << w_f2 << "," << w_f3 << "," << w_f4
             << " pass4=" << w_pass << " (" << fixed << setprecision(2) << (omp_get_wtime() - tw) << "s)\n" << flush;
        g_geom += w_geom; g_st += w_st; g_f1 += w_f1; g_f2 += w_f2; g_f3 += w_f3; g_f4 += w_f4; g_pass += w_pass;
    }
    cout << "ALL 120 BISHOP-ONLY-HEAVY (K+B+{P,N,B} vs K+rest): geom=" << g_geom
         << " st=" << g_st << " f1..4=" << g_f1 << "," << g_f2 << "," << g_f3 << "," << g_f4
         << " pass4=" << g_pass << " (" << fixed << setprecision(2) << (omp_get_wtime() - t_all) << "s)\n" << flush;
    return 0;
}
