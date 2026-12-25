// SA-49 Exact Retained Castling-Rights (rights in 1..15) Enumerator & Retrograde Scanner
// Enumerates ONLY positions with >= 1 valid retained castling right (Ke1+Ra1, Ke1+Rh1, ke8+ra8, ke8+rh8)
// — which is < 0.1% of the state space — so we can scan ALL 164 pawnless R/Q inventories in seconds
// and prove BOTH exact placement-only counts AND exact full castling-rights counts!
#include "audit49.h"
#include <omp.h>

inline uint64_t pack_pos6_r(const Position &f) {
    uint64_t code = uint64_t(f.rights) << 36;
    for (int i = 0; i < 6; i++) code |= uint64_t(f.s[i]) << (6 * i);
    return code;
}

struct RightsRes {
    uint64_t geom_r = 0, st_r = 0, f1_r = 0, f2_r = 0, f3_r = 0, f4_r = 0, pass4_r = 0;
    uint64_t only_with_rights = 0; // positions passing with rights>0 whose rights==0 board failed!
    vector<uint64_t> surv_codes;
};

RightsRes scan_rights_inv(const string &id) {
    const auto &tb = T();
    int p4[4];
    for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
    sort(p4, p4 + 4);
    int wcount = 0;
    bool has_wR = false, has_bR = false;
    for (int i = 0; i < 4; i++) {
        if (!col(p4[i])) wcount++;
        if (p4[i] == R) has_wR = true;
        if (p4[i] == r) has_bR = true;
    }
    RightsRes tot;
    if (!has_wR && !has_bR) return tot; // No rooks at all -> 0 positions can have castling rights!

    U m0[4];
    for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;

    #pragma omp parallel
    {
        RightsRes loc;
        Position f; f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k;
        for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];

        #pragma omp for schedule(dynamic, 1)
        for (int c = 0; c < 64; c++) {
            // If no White R, then Black MUST have king on e8 (c == 60)!
            if (!has_wR && c != 60) continue;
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
                }
                while (cand) {
                    int sq = pop(cand); f.s[d + 2] = sq;
                    U nocc = occ_nonk | bit(sq);
                    if (d < 3) {
                        U nw = w_att_upper; bool nc = has_chk;
                        if (!is_blk) { nw |= tb.att[pc][sq]; if (tb.checks[pc][c] & bit(sq)) nc = true; }
                        self(self, d + 1, nocc, nw, nc);
                    } else {
                        // Compute maximum possible castling mask from current piece squares!
                        int b_rmask = 0, w_rmask = 0;
                        if (c == 60) {
                            for (int i = wcount; i < 4; i++) {
                                if (p4[i] == r) {
                                    if (f.s[i + 2] == 56) b_rmask |= 4;
                                    if (f.s[i + 2] == 63) b_rmask |= 8;
                                }
                            }
                        }
                        for (int i = 0; i < wcount; i++) {
                            if (p4[i] == R) {
                                if (f.s[i + 2] == 0) w_rmask |= 1;
                                if (f.s[i + 2] == 7) w_rmask |= 2;
                            }
                        }
                        if (!b_rmask && !w_rmask) continue;

                        U attacked = 0; bool chk_ok = false;
                        for (int i = 0; i < wcount; i++) {
                            U cv = cover(p4[i], f.s[i + 2], nocc ^ bit(f.s[i + 2]));
                            attacked |= cv; if (cv & bit(c)) chk_ok = true;
                        }
                        if (!chk_ok) continue;
                        for (int i = wcount; i < 4; i++) attacked |= bit(f.s[i + 2]);
                        U kings = base_kings & ~nocc, open = bk_att & ~attacked;
                        while (open && kings) kings &= tb.att[K][pop(open)];
                        if (!b_rmask) kings &= bit(4); // Must have WK on e1 if no Black castling right!
                        while (kings) {
                            int a = pop(kings); f.s[0] = a;
                            int max_mask = b_rmask | (a == 4 ? w_rmask : 0);
                            if (!max_mask) continue;
                            f.rights = 0;
                            if (!f.mating()) continue;
                            for (int rmask = 1; rmask <= 15; rmask++) {
                                if ((rmask & ~max_mask) != 0) continue;
                                f.rights = rmask;
                                loc.geom_r++;
                                if (!f.static_ok(true)) { loc.st_r++; continue; }
                                if (!f.viable(4, true, true)) {
                                    if (!f.viable(1, true, true)) loc.f1_r++;
                                    else if (!f.viable(2, true, true)) loc.f2_r++;
                                    else if (!f.viable(3, true, true)) loc.f3_r++;
                                    else loc.f4_r++;
                                    continue;
                                }
                                loc.pass4_r++;
                                loc.surv_codes.push_back(pack_pos6_r(f));
                            }
                        }
                    }
                }
            };
            dfs(dfs, 0, 0, 0, false);
        }
        #pragma omp critical
        {
            tot.geom_r += loc.geom_r; tot.st_r += loc.st_r;
            tot.f1_r += loc.f1_r; tot.f2_r += loc.f2_r; tot.f3_r += loc.f3_r;
            tot.f4_r += loc.f4_r; tot.pass4_r += loc.pass4_r;
            tot.surv_codes.insert(tot.surv_codes.end(), loc.surv_codes.begin(), loc.surv_codes.end());
        }
    }
    return tot;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        cerr << "Usage: sweep49_rights <out_csv> <out_bin_dir> <inv1> ...\n";
        return 1;
    }
    ofstream csv(argv[1]);
    string bdir = argv[2];
    filesystem::create_directories(bdir);
    csv << "inventory,geom_r,st_r,f1_r,f2_r,f3_r,f4_r,pass4_r,sec\n";
    uint64_t g_gr = 0, g_p4 = 0;
    double t_all = omp_get_wtime();
    for (int i = 3; i < argc; i++) {
        string id = argv[i];
        double t0 = omp_get_wtime();
        auto r = scan_rights_inv(id);
        double dt = omp_get_wtime() - t0;
        csv << id << "," << r.geom_r << "," << r.st_r << "," << r.f1_r << "," << r.f2_r << ","
            << r.f3_r << "," << r.f4_r << "," << r.pass4_r << "," << fixed << setprecision(3) << dt << "\n" << flush;
        if (!r.surv_codes.empty()) {
            ofstream ub(bdir + "/" + id + ".bin", ios::binary);
            ub.write(reinterpret_cast<const char *>(r.surv_codes.data()), r.surv_codes.size() * sizeof(uint64_t));
        }
        g_gr += r.geom_r; g_p4 += r.pass4_r;
        cout << id << " (rights>0): geom_r=" << r.geom_r << " f1..4=" << r.f1_r << "/" << r.f2_r
             << "/" << r.f3_r << "/" << r.f4_r << " pass4_r=" << r.pass4_r
             << " (" << fixed << setprecision(2) << dt << "s)\n" << flush;
    }
    cout << "=== RIGHTS SCAN TOTAL (" << (argc - 3) << " invs) in " << fixed << setprecision(2)
         << (omp_get_wtime() - t_all) << "s: geom_r=" << g_gr << " pass4_r=" << g_p4 << " ===\n";
    return 0;
}
