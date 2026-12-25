#include "engine.h"
#include <omp.h>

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
    const auto &tb = T();
    string b5 = "pnbrq";
    ofstream csv("/Users/computer/checkmate-work/tracks/t16_six_piece/bishop_all_depth6.csv");
    csv << "inventory,geom,fail_static,fail1,fail2,fail3,fail4,fail5,fail6,pass6\n";
    ofstream f5out("/Users/computer/checkmate-work/tracks/t16_six_piece/bishop_fail5_fens.tsv");

    uint64_t t_geom=0, t_st=0, t_f1=0, t_f2=0, t_f3=0, t_f4=0, t_f5=0, t_f6=0, t_p6=0;
    double t0 = omp_get_wtime();

    for (int w = 1; w <= 4; w++) {
        for (auto &wm : gen_ms("PNB", w)) {
            if (wm.find('B') == string::npos) continue;
            for (auto &bm : gen_ms(b5, 4 - w)) {
                string id = wm + bm;
                int p4[4];
                for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
                sort(p4, p4 + 4);
                int wcount = 0;
                for (int i = 0; i < 4; i++) if (!col(p4[i])) wcount++;
                U m0[4];
                for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;

                uint64_t geom=0, st=0, f1=0, f2=0, f3=0, f4=0, f5=0, f6=0, p6=0;
                vector<string> f5s;
                #pragma omp parallel
                {
                    Position f; f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k;
                    for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];
                    uint64_t lg=0, ls=0, l1=0, l2=0, l3=0, l4=0, l5=0, l6=0, lp=0;
                    vector<string> lf5;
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
                                        lg++;
                                        if (!f.static_ok(true)) { ls++; continue; }
                                        if (!f.viable(6, true, true)) {
                                            if (!f.viable(1, true, true)) l1++;
                                            else if (!f.viable(2, true, true)) l2++;
                                            else if (!f.viable(3, true, true)) l3++;
                                            else if (!f.viable(4, true, true)) l4++;
                                            else if (!f.viable(5, true, true)) { l5++; lf5.push_back(f.fen()); }
                                            else l6++;
                                        } else lp++;
                                    }
                                }
                            }
                        };
                        dfs(dfs, 0, 0, 0, false);
                    }
                    #pragma omp critical
                    {
                        geom += lg; st += ls; f1 += l1; f2 += l2; f3 += l3; f4 += l4; f5 += l5; f6 += l6; p6 += lp;
                        for (auto &x : lf5) f5s.push_back(x);
                    }
                }
                csv << id << "," << geom << "," << st << "," << f1 << "," << f2 << "," << f3 << "," << f4 << "," << f5 << "," << f6 << "," << p6 << "\n";
                sort(f5s.begin(), f5s.end());
                for (auto &x : f5s) f5out << id << "\t" << x << "\n";
                if (f5 > 0 || f6 > 0) cout << "DEEP EXCLUSION " << id << ": f5=" << f5 << " f6=" << f6 << "\n" << flush;
                t_geom += geom; t_st += st; t_f1 += f1; t_f2 += f2; t_f3 += f3; t_f4 += f4; t_f5 += f5; t_f6 += f6; t_p6 += p6;
            }
        }
    }
    cout << "ALL 120 BISHOP-MINOR DEPTH-6 SCAN (" << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s):\n"
         << "geom=" << t_geom << " st=" << t_st << " f1..6=" << t_f1 << "," << t_f2 << "," << t_f3 << "," << t_f4 << "," << t_f5 << "," << t_f6 << " pass6=" << t_p6 << "\n" << flush;
    return 0;
}
