#include "engine.h"
#include <omp.h>

struct Stats5 {
    uint64_t geom = 0, fail1 = 0, fail2 = 0, fail3 = 0, fail4 = 0, trap0 = 0, trap1 = 0, pass_rights = 0, pass_boards = 0;
};

// Replicate Checkmate-Five exact classification on 5-piece multiset (3 chars)
Stats5 run5(const string &id) {
    const auto &tb = T();
    int x = TYPES.find(id[0]), y = TYPES.find(id[1]), z = TYPES.find(id[2]);
    U xs0 = (typ(x) == P) ? PAWN_MASK : ~0ULL;
    U ys0 = (typ(y) == P) ? PAWN_MASK : ~0ULL;
    U zs0 = (typ(z) == P) ? PAWN_MASK : ~0ULL;

    Stats5 total;
    #pragma omp parallel
    {
        Stats5 loc;
        Position f;
        f.n0 = 5; f.t = 1; f.h[0] = K; f.h[1] = k;
        f.h[2] = x; f.h[3] = y; f.h[4] = z;

        #pragma omp for schedule(dynamic, 1)
        for (int c = 0; c < 64; c++) {
            f.s[1] = c;
            U xs = xs0 & ~bit(c);
            if (col(y)) xs &= tb.checks[x][c];
            while (xs) {
                int i = pop(xs); f.s[2] = i;
                U ys = ys0 & ~(bit(c) | bit(i));
                if (x == y) ys &= ~(bit(i) | (bit(i) - 1));
                if (col(z) && !col(y) && !(tb.checks[x][c] & bit(i))) ys &= tb.checks[y][c];
                while (ys) {
                    int j = pop(ys); f.s[3] = j;
                    U zs = zs0 & ~(bit(c) | bit(i) | bit(j));
                    if (y == z) zs &= ~(bit(j) | (bit(j) - 1));
                    if (!col(z) && !(tb.checks[x][c] & bit(i)) && !(tb.checks[y][c] & bit(j))) zs &= tb.checks[z][c];
                    while (zs) {
                        int l = pop(zs); f.s[4] = l;
                        U trio = bit(i) | bit(j) | bit(l);
                        U attacked = cover(x, i, bit(j) | bit(l))
                                   | (col(y) ? bit(j) : cover(y, j, bit(i) | bit(l)))
                                   | (col(z) ? bit(l) : cover(z, l, bit(i) | bit(j)));
                        if (!(attacked & bit(c))) continue;
                        U kings = ~(trio | bit(c) | tb.att[k][c]);
                        U open = tb.att[k][c] & ~attacked;
                        while (open && kings) kings &= tb.att[K][pop(open)];
                        while (kings) {
                            int a = pop(kings); f.s[0] = a;
                            if (!f.mating()) continue;
                            int possible = 0;
                            for (int m = 2; m < 5; m++) possible |= piece_rights(a, c, f.h[m], f.s[m]);
                            for (int hmask = possible;; hmask = (hmask - 1) & possible) {
                                f.rights = hmask;
                                loc.geom++;
                                if (!f.chain(4, false)) {
                                    if (!f.chain(1, false)) loc.fail1++;
                                    else if (!f.chain(2, false)) loc.fail2++;
                                    else if (!f.chain(3, false)) loc.fail3++;
                                    else loc.fail4++;
                                } else {
                                    if (!f.static_ok(true)) loc.trap0++;
                                    else if (!f.viable(1, false, true)) loc.trap1++;
                                    else {
                                        loc.pass_rights++;
                                        if (hmask == 0) loc.pass_boards++;
                                    }
                                }
                                if (hmask == 0) break;
                            }
                        }
                    }
                }
            }
        }
        #pragma omp critical
        {
            total.geom += loc.geom; total.fail1 += loc.fail1; total.fail2 += loc.fail2;
            total.fail3 += loc.fail3; total.fail4 += loc.fail4; total.trap0 += loc.trap0;
            total.trap1 += loc.trap1; total.pass_rights += loc.pass_rights; total.pass_boards += loc.pass_boards;
        }
    }
    return total;
}

// General 6-piece enumerator (placement-only, rights=0) with exact K_rem pruning!
struct Stats6 {
    uint64_t geom = 0, fail_static = 0, fail1 = 0, fail2 = 0, fail3 = 0, fail4 = 0, pass = 0;
};

// Order piece types canonically: White first (ordered P,N,B,R,Q), then Black (p,n,b,r,q)
Stats6 run6(const string &id) {
    const auto &tb = T();
    int p4[4];
    for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
    // Sort so White pieces come first and identical types are adjacent
    sort(p4, p4 + 4);
    int wcount = 0;
    for (int i = 0; i < 4; i++) if (!col(p4[i])) wcount++;
    assert(wcount >= 1);

    U m0[4];
    for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;

    Stats6 total;
    #pragma omp parallel
    {
        Stats6 loc;
        Position f;
        f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k;
        for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];

        #pragma omp for schedule(dynamic, 1)
        for (int c = 0; c < 64; c++) {
            f.s[1] = c;
            U bk_att = tb.att[k][c];
            U base_kings = ~(bit(c) | bk_att);

            // Recursive placement of 4 non-kings (index d = 0..3)
            auto dfs = [&](auto &&self, int d, U occ_nonk, U w_att_upper, bool has_chk) -> void {
                int pc = p4[d];
                bool is_blk = col(pc);
                U cand = m0[d] & ~(occ_nonk | bit(c));
                if (d > 0 && pc == p4[d - 1]) {
                    int prev = f.s[d + 1];
                    cand &= ~(bit(prev) | (bit(prev) - 1));
                }
                // If this is the last White piece and nobody checks k yet, it MUST check k
                if (!is_blk && d == wcount - 1 && !has_chk) {
                    cand &= tb.checks[pc][c];
                }
                // If all White pieces are already placed (is_blk), prune using E_uncovered!
                if (is_blk) {
                    U e_uncov = bk_att & ~w_att_upper & ~occ_nonk;
                    int rem_blk = 4 - d; // including this piece
                    int n_unc = __builtin_popcountll(e_uncov);
                    if (n_unc > 3 + rem_blk) return;
                    if (rem_blk == 1) {
                        // Compute kings covering all of e_uncov
                        U ks = base_kings & ~occ_nonk;
                        U eu = e_uncov;
                        while (eu && ks) ks &= tb.att[K][pop(eu)];
                        if (!ks) {
                            // wK alone cannot cover e_uncov -> last Black piece MUST sit on e_uncov!
                            cand &= e_uncov;
                        }
                    }
                    // For wcount == 1, NO piece may block lineTo[s[2]][c]!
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
                        // All 4 non-kings placed! Compute exact White non-king coverage (ignoring wK)
                        U attacked = 0;
                        bool chk_ok = false;
                        for (int i = 0; i < wcount; i++) {
                            U cv = cover(p4[i], f.s[i + 2], nocc ^ bit(f.s[i + 2]));
                            attacked |= cv;
                            if (cv & bit(c)) chk_ok = true;
                        }
                        if (!chk_ok) continue;
                        // Black non-kings block escapes too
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
    cout << "Threads: " << omp_get_max_threads() << "\n";

    // Part 1: Calibrate against Checkmate-Five exact integers!
    struct Exp5 { string id; uint64_t geom, f1, f2, f3, f4, t0, t1, pr, pb; };
    vector<Exp5> tests5 = {
        {"PBp", 13406, 424, 8, 0, 2, 0, 2, 12970, 12970},
        {"Bpb", 7722, 264, 2, 0, 0, 0, 0, 7456, 7456},
        {"Qpb", 617464, 194, 0, 0, 0, 604, 0, 616666, 616666},
        {"Rpr", 228099, 394, 0, 0, 0, 0, 0, 227705, 227470},
        {"BRr", 493457, 64457, 0, 0, 0, 0, 0, 429000, 428624},
        {"PBQ", 3429222, 229550, 34, 4, 0, 676, 464, 3198494, 3198494},
    };
    cout << "\n=== 5-PIECE CALIBRATION ===\n";
    for (auto &e : tests5) {
        double t0 = omp_get_wtime();
        auto r = run5(e.id);
        double dt = omp_get_wtime() - t0;
        bool ok = (r.geom == e.geom && r.fail1 == e.f1 && r.fail2 == e.f2 && r.fail3 == e.f3 &&
                   r.fail4 == e.f4 && r.trap0 == e.t0 && r.trap1 == e.t1 && r.pass_rights == e.pr &&
                   r.pass_boards == e.pb);
        cout << e.id << " [" << (ok ? "EXACT MATCH" : "MISMATCH") << "] (" << fixed << setprecision(3) << dt << "s)"
             << " geom=" << r.geom << " f1..4=" << r.fail1 << "," << r.fail2 << "," << r.fail3 << "," << r.fail4
             << " trap=" << r.trap0 << "," << r.trap1 << " rights=" << r.pass_rights << " boards=" << r.pass_boards << "\n";
        assert(ok);
    }

    // Part 2: Calibrate 6-piece against Four-Pawn-Proof (118,590), Jump-Proof K+4N (1,661,176),
    // and Guard-Proof lone-piece winner K+{N,P} vs K+3 (1,235,482)!
    cout << "\n=== 6-PIECE CALIBRATION ===\n";
    // 2a. Four pawns: PPPP, PPPp, PPpp, Pppp -> must sum to 118,590
    {
        double t0 = omp_get_wtime();
        uint64_t sum = 0;
        for (string m : {"PPPP", "PPPp", "PPpp", "Pppp"}) {
            auto r = run6(m);
            cout << "  " << m << ": geom=" << r.geom << " st=" << r.fail_static << " f1..4=" << r.fail1 << "," << r.fail2 << "," << r.fail3 << "," << r.fail4 << " pass=" << r.pass << "\n";
            sum += r.pass;
        }
        cout << "6-piece 4-pawn sum = " << sum << " (expected 118590) [" << (sum == 118590 ? "EXACT MATCH" : "MISMATCH") << "] in " << (omp_get_wtime() - t0) << "s\n";
        assert(sum == 118590);
    }
    // 2b. Four knights: NNNN, NNNn, NNnn, Nnnn -> must sum to 1,661,176
    {
        double t0 = omp_get_wtime();
        uint64_t sum = 0;
        for (string m : {"NNNN", "NNNn", "NNnn", "Nnnn"}) {
            auto r = run6(m);
            cout << "  " << m << ": geom=" << r.geom << " f1..4=" << r.fail1 << "," << r.fail2 << "," << r.fail3 << "," << r.fail4 << " pass=" << r.pass << "\n";
            sum += r.pass;
        }
        cout << "6-piece 4-knight sum = " << sum << " (expected 1661176) [" << (sum == 1661176 ? "EXACT MATCH" : "MISMATCH") << "] in " << (omp_get_wtime() - t0) << "s\n";
        assert(sum == 1661176);
    }
    // 2c. Guard-Proof lone-piece winner: K+{N,P} vs K+{p,n,b,r,q}^3 (70 multisets) -> must sum to 1,235,482!
    {
        double t0 = omp_get_wtime();
        string btypes = "pnbrq";
        uint64_t sum = 0;
        for (char w : {'P', 'N'}) {
            for (int a = 0; a < 5; a++)
            for (int b = a; b < 5; b++)
            for (int c = b; c < 5; c++) {
                string m; m += w; m += btypes[a]; m += btypes[b]; m += btypes[c];
                auto r = run6(m);
                sum += r.pass;
            }
        }
        cout << "6-piece Guard lone-winner (70 multisets) sum = " << sum << " (expected 1235482) [" << (sum == 1235482 ? "EXACT MATCH" : "MISMATCH") << "] in " << (omp_get_wtime() - t0) << "s\n";
        assert(sum == 1235482);
    }
    return 0;
}
