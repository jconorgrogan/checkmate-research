// Exhaustive quiet-closed C++ BFS for `Rook falls after C` (Checkmate-30-Proof/README.md L70-81).
// Covers ALL 12 oriented cases:
//   C in {a8 (J=0), h8 (J=1)}
//   x captured rook j_miss in {0, 1, 2, 3}
//   x trapped knight color z in {0=U, 1=L} (note: when j_miss == J, z MUST be 0=U since L took Rb8/Rg8;
//     when j_miss == 1-J (other Upper rook), z MUST be 0=U since L took the Upper rook;
//     when j_miss in {2, 3} (Lower rook), U took the Lower rook, so z can be 0=U [free: 1U+1L] or 1=L [free: 2U]!).
// Wait: let's also double-check whether in `j_miss in {2, 3}` L could take a Lower rook? Impossible (same color!).
// Could U take an Upper rook? Impossible (same color!).
// Could L take `j_miss in {0, 1}` when z == 1 (L knight trapped on C)? Impossible: 1 L died in C, 1 L trapped on C => 0 free L knights!
// So the EXACT 12 cases (6 for C=a8, 6 for C=h8) exhaust 100% of all `Rook falls after C` positions!
//
// Entry clock seeds (exact from Checkmate-30-Proof/README.md L72-81, Bullets 1-4):
//   A position immediately after `N x R` has the capturing knight standing on a valid captured-rook landing square
//   (`h_miss`, `h_miss^1`, or `h_miss^8` if missing-rook edge pawn pushed, or `h_miss^1` ONLY for `j_miss == J`)
//   with at least one empty nonchecking knight origin (witnessing `N x R` was legal) AND turn = victim's color (`j_miss / 2`).
//   Exact clock after README L76-79 restoration (all upstream 31p front.cpp clocks <= 37 << 146, reset at `U cap Y`):
//     - Bullet 1 (X empty, U took [j_miss in {2,3}]): ends at `U cap Y` -> seed clock = 0!
//     - Bullet 2 (X empty, L took [j_miss in {0,1}]): ends at `U cap Y, L rook back` -> seed clock = 1!
//     - Bullet 3 (U knight on X): U took -> seed clock = 2; L took -> seed clock = 3!
//     - Bullet 4 (L knight on X, U took): ends at `L staged->Z, U cap Y, L NZ-X, U rook return` -> seed clock = 2!
//   Note: Wait — verify exact seed legality (free witness origin, free rook switch, free staging square) directly in the seed generator!
//   Even better: let's ONLY seed a state when EVERY precondition of Bullets 1-4 is explicitly verified on that exact board!
//   Then run exact 0-1/bucketed BFS across ALL quiet moves (free knight jumps + corner rook switches) and resetting edge-pawn pushes!
//   Since all 16-1=15 pawns stay home (except X->Y and at most 1-step edge pushes on the other 3 wings),
//   BOTH kings (Ke8, Ke1), BOTH queens (Qd8, Qd1), ALL 4 bishops (Bc8, Bf8, Bc1, Bf1), the trapped knight on C,
//   and the C-wing rook (if alive) are 100% SEALED/FROZEN (zero quiet moves, zero check-escapes)!
//   Therefore, if MAX_CLOCK <= 75 and unreached == 0 (or every unreached state is proved unreachable/isolated),
//   Theorem 2 closes `Rook falls after C` 100% UNCONDITIONALLY FOR ALL L <= 150!

#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
inline B bit(int s) { return 1ULL << s; }
inline int pop(B &x) { int i = __builtin_ctzll(x); x &= x - 1; return i; }

int H[4] = {56, 63, 0, 7};
int MULT[4] = {1, 5, 25, 125};
B jump[64];

inline int dig(int r, int j) { return r / MULT[j] % 5; }
inline int rook_sq_of(int j, int v) {
    return H[j] ^ (v == 4 ? 8 : (v == 1 || v == 3) ? 1 : 0);
}

struct WingCfg {
    int raw = -1;
    int mask = 0; // bitmask of pushed edge pawns on the non-J wings (3 bits -> 0..7)
    B occ_fixed = 0; // kings, queens, bishops, pawns, trapped knight C, living rooks
    B room = 0;      // empty squares available for the 2 free knights
    B safe[2] = {0, 0}; // safe[0] = not attacking Ke1(4); safe[1] = not attacking Ke8(60)
    B land = 0;      // legal squares where the missing rook could have been captured
    struct Edge { int to; int block_sq; bool is_pawn; };
    vector<Edge> edges[2]; // edges[0] = Upper(Black) wing moves; edges[1] = Lower(White) wing moves
};

struct CaseResult {
    int J, j_miss, z;
    long long valid_all = 0;
    long long seeds = 0;
    long long reached = 0;
    long long unreached = 0;
    long long unreached_dead_traps = 0;
    long long unreached_legal_entry = 0;
    long long legal_entries = 0;
    int max_clock = 0;
};

CaseResult run_case(int J, int j_miss, int z) {
    // J in {0 (a8), 1 (h8)}, C = H[J], X = C^8 (a7/h7), Y = C^17 (b6/g6), Z = C^25 (b5/g5)
    // Capturer color: cap_col = 1 - (j_miss / 2)  (0=U, 1=L)
    // Victim color:   vic_col = j_miss / 2        (0=U, 1=L)
    // Free knight colors:
    //   Originally: 2 U, 2 L. 1 L died in C. 1 knight (color z) trapped on C.
    //   Remaining 2 free knights have colors:
    //     if z == 0 (trapped U): 1 U + 1 L  -> labeled pair (u_sq, l_sq), col0 = 0 (U), col1 = 1 (L)
    //     if z == 1 (trapped L): 2 U        -> unordered pair (u1 < u2),  col0 = 0 (U), col1 = 0 (U)
    int C = H[J], X = C ^ 8, Y = C ^ 17, Z = C ^ 25;
    int vic_col = j_miss / 2;
    int cap_col = 1 - vic_col;
    assert(!(z == 1 && cap_col == 1)); // impossible: 0 free L knights

    // Enumerate valid wing raw states r in 0..624 (base-5 across 4 wings):
    //   - Wing J: fixed!
    //       if j_miss == J: C-wing rook is GONE -> fix dig(r, J) == 0 as canonical placeholder.
    //       if j_miss != J: C-wing rook is trapped on H[J]^1 (b8/g8) -> fix dig(r, J) == 3.
    //   - Wing j_miss (when j_miss != J): missing rook! Only edge-pawn state matters:
    //       dig(r, j_miss) in {0 (pawn home), 2 (pawn pushed 1 step)}.
    //   - Other intact wings: dig(r, j) in {0, 1, 2, 3, 4}.
    int idx[625];
    fill(idx, idx + 625, -1);
    vector<WingCfg> W;
    for (int r = 0; r < 625; r++) {
        bool ok = true;
        for (int j = 0; j < 4; j++) {
            int d = dig(r, j);
            if (j == J) {
                if (j_miss == J) { if (d != 0) ok = false; }
                else { if (d != 3) ok = false; }
            } else if (j == j_miss) {
                if (d != 0 && d != 2) ok = false;
            }
        }
        if (ok) {
            idx[r] = (int)W.size();
            WingCfg cfg;
            cfg.raw = r;
            W.push_back(cfg);
        }
    }
    int M = (int)W.size();

    // Base fixed pieces: Ke1(4), Qd1(3), Bc1(2), Bf1(5), Ke8(60), Qd8(59), Bc8(58), Bf8(61), trapped knight C
    B base_fixed = bit(4) | bit(3) | bit(2) | bit(5) | bit(60) | bit(59) | bit(58) | bit(61) | bit(C);
    // Base pawns: rank 2 + rank 7, minus X, plus Y
    B base_pawns = (0x00FF00000000FF00ULL ^ bit(X)) | bit(Y);

    for (int m = 0; m < M; m++) {
        auto &o = W[m];
        int r = o.raw;
        B fixed = base_fixed;
        B pawns = base_pawns;
        o.mask = 0;
        for (int j = 0; j < 4; j++) {
            int d = dig(r, j);
            int h = H[j], p_home = h ^ 8, p_push = h ^ 16;
            int col = j / 2;
            if (j == J) {
                if (j_miss != J) {
                    // C-wing rook trapped on h^1 (b8 or g8)
                    fixed |= bit(h ^ 1);
                } else {
                    // C-wing rook was captured on h^1 (b8 or g8)! (a8 has trapped knight C)
                    o.land = bit(h ^ 1);
                }
                continue;
            }
            if (d >= 2) {
                pawns ^= bit(p_home);
                pawns |= bit(p_push);
                o.mask |= (1 << j);
            } else {
                // Edge pawn push: p_home -> p_push, requires p_push empty!
                int nr = r + 2 * MULT[j];
                assert(idx[nr] >= 0);
                o.edges[col].push_back({idx[nr], p_push, true});
            }
            if (j == j_miss) {
                // Missing rook could have been captured on h, h^1, or (if pawn pushed) p_home!
                o.land = bit(h) | bit(h ^ 1) | (d >= 2 ? bit(p_home) : 0ULL);
                continue;
            }
            // Living intact wing rook
            int rsq = rook_sq_of(j, d);
            assert(!((fixed | pawns) & bit(rsq)));
            fixed |= bit(rsq);
            auto add_rmove = [&](int nd) {
                int nr = r + (nd - d) * MULT[j];
                assert(idx[nr] >= 0);
                o.edges[col].push_back({idx[nr], rook_sq_of(j, nd), false});
            };
            if (d == 0 || d == 2) add_rmove(d + 1);
            if (d == 1 || d == 3) add_rmove(d - 1);
            if (d == 2) add_rmove(4);
            if (d == 4) add_rmove(2);
        }
        assert((fixed & pawns) == 0);
        o.occ_fixed = fixed | pawns;
        o.room = ~o.occ_fixed;
        // Knight safety: neither king can be in check in nonchecking graph
        // Note: safe[0] = squares for an Upper(Black) knight not checking Ke1(4)
        //       safe[1] = squares for a Lower(White) knight not checking Ke8(60)
        o.safe[0] = o.room & ~jump[4];
        o.safe[1] = o.room & ~jump[60];
        // Verify trapped knight on C does NOT check enemy king
        assert(!(jump[z ? 60 : 4] & bit(C)));
    }

    // Encode state: (m, t, x, y) where:
    //   t in {0=U to move, 1=L to move}
    //   if z == 0 (1U + 1L): x = U knight sq (0..63), y = L knight sq (0..63)
    //   if z == 1 (2U):      x = min(u1, u2),       y = max(u1, u2)
    const size_t V = 2ULL * 64 * 64;
    auto enc = [&](int m, int t, int x, int y) -> size_t {
        if (z == 1 && x > y) swap(x, y);
        return ((size_t)m * 2 + t) * 4096 + x * 64 + y;
    };
    vector<uint8_t> dist((size_t)M * V, 255);

    // Seed exact Bullets 1-4 from Checkmate-30-Proof/README.md L72-81!
    // Check EVERY precondition strictly:
    //   1. Turn is vic_col (victim of N x R moves next).
    //   2. One knight of cap_col stands on `cap_sq` in `o.land`, AND there exists a legal empty nonchecking
    //      incoming origin `orig` in `jump[cap_sq] & o.safe[cap_col]` distinct from the other free knight!
    //      (Note: for front.cpp witness, orig must also NOT be Y and NOT be X when pawn is restored on X!
    //       Wait: README L74 proves X attacks no available rook, Y attacks only corner C [occupied!], so
    //       any empty knight neighbor of cap_sq is automatically disjoint from X and Y! We still assert it!)
    //   3. Exact Bullet 1-4 staging & turn-restoration check:
    //      - Case A: X is empty (neither free knight is on X).
    //        * If U took (cap_col == 0): Bullet 1! Stage extra L knight on a4/c4/d5 (J=0) or h4/f4/e5 (J=1),
    //          avoiding `orig` and the other free knight. If at least one such staging square is free -> seed clk = 0!
    //        * If L took (cap_col == 1): Bullet 2! Stage a Lower rook on its alternate (not blocked by free knights or orig).
    //          If at least one Lower wing rook has a free alternate (not occupied by either free knight; README L74 notes
    //          rook alternate of capturing army on its own back rank cannot be orig) -> seed clk = 1!
    //      - Case B: An Upper knight is on X (and NOT the capturer, since X is not in o.land!).
    //        * Stage it on Z (check Z is empty and not occupied by the other free knight!).
    //        * Need a free Lower rook switch (alternate not blocked by the capturer knight or orig!).
    //          Wait: check explicitly that at least one Lower rook (j in {2,3}, j != j_miss) has its alternate empty & != orig!
    //        * If U took -> seed clk = 2! If L took -> seed clk = 3!
    //      - Case C: A Lower knight is on X (only possible when z == 0 and cap_col == 0, i.e., U took!).
    //        * Stage it on d4 (27) or e4 (28) (not occupied by capturer or orig; check Z empty too!).
    //        * Need a free Upper rook switch on the opposite Upper wing (1-J) (alternate not blocked by capturer or orig!).
    //        * Seed clk = 2!
    B stage_b1 = (J == 0) ? (bit(24) | bit(26) | bit(35)) : (bit(31) | bit(29) | bit(36)); // a4,c4,d5 or h4,f4,e5
    B stage_b4 = (J == 0) ? bit(27) : bit(28); // d4 for J=0 (b5->d4), e4 for J=1 (g5->e4)

    auto has_free_rook_alt = [&](const WingCfg &o, int r_col, B forbid_sqs) -> bool {
        int r = o.raw;
        for (int j = 2 * r_col; j < 2 * r_col + 2; j++) {
            if (j == J || j == j_miss) continue;
            int d = dig(r, j);
            int alt_d = (d == 0 ? 1 : d == 1 ? 0 : d == 2 ? 3 : d == 3 ? 2 : 2);
            // Note: README L31 defines alternate rook square: corner when off corner, adjacent knight sq otherwise.
            // When d==4 (rook on pawn home), corner H[j] is its alternate (one move back)!
            int alt_sq = (d == 4) ? H[j] : rook_sq_of(j, alt_d);
            if ((o.room & bit(alt_sq)) && !(forbid_sqs & bit(alt_sq))) return true;
        }
        return false;
    };

    CaseResult res{J, j_miss, z};

    for (int m = 0; m < M; m++) {
        auto &o = W[m];
        B x_set = o.safe[0];
        B y_set = (z == 0) ? o.safe[1] : o.safe[0];
        for (B xs = x_set; xs; ) {
            int x = pop(xs);
            for (B ys = y_set; ys; ) {
                int y = pop(ys);
                if (x == y) continue;
                if (z == 1 && x > y) continue;
                // Check if this (m, vic_col, x, y) is a valid Bullet 1-4 seed!
                // Enumerate which knight (x or y) is the capturer of color cap_col standing on o.land
                int cands[2][2]; int nc = 0;
                if (cap_col == 0) {
                    if (o.land & bit(x)) { cands[nc][0] = x; cands[nc][1] = y; nc++; }
                    if (z == 1 && (o.land & bit(y))) { cands[nc][0] = y; cands[nc][1] = x; nc++; }
                } else {
                    if (o.land & bit(y)) { cands[nc][0] = y; cands[nc][1] = x; nc++; }
                }
                int best_seed_clk = 255;
                for (int ci = 0; ci < nc; ci++) {
                    int cap_sq = cands[ci][0], oth_sq = cands[ci][1];
                    int oth_col = (z == 1) ? 0 : (1 - cap_col);
                    // Wait: verify `cap_sq` can be legally reached from some empty nonchecking `orig`!
                    B origs = jump[cap_sq] & o.safe[cap_col] & ~bit(oth_sq) & ~bit(X) & ~bit(Y);
                    // Note: in front.cpp, the restored pawn on X and knight on Y also occupy X and Y;
                    // README L74 already proves X and Y don't attack cap_sq (we mask ~bit(X) & ~bit(Y) explicitly too!).
                    while (origs) {
                        int orig = pop(origs);
                        B occ_pre = bit(cap_sq) | bit(oth_sq) | bit(orig);
                        if (oth_sq != X && cap_sq != X) {
                            // X is empty!
                            if (cap_col == 0) {
                                // Bullet 1: U took, stage L knight on stage_b1 avoiding occ_pre
                                if (stage_b1 & o.safe[1] & ~occ_pre) {
                                    best_seed_clk = min(best_seed_clk, 0);
                                }
                            } else {
                                // Bullet 2: L took, stage Lower rook on alternate avoiding occ_pre
                                if (has_free_rook_alt(o, 1, occ_pre)) {
                                    best_seed_clk = min(best_seed_clk, 1);
                                }
                            }
                        } else if (oth_sq == X && oth_col == 0) {
                            // Bullet 3: Upper knight on X, stage on Z
                            if ((o.safe[0] & bit(Z)) && !(occ_pre & bit(Z))) {
                                if (has_free_rook_alt(o, 1, occ_pre | bit(Z))) {
                                    best_seed_clk = min(best_seed_clk, cap_col == 0 ? 2 : 3);
                                }
                            }
                        } else if (oth_sq == X && oth_col == 1) {
                            // Bullet 4: Lower knight on X (only when U took, cap_col == 0)
                            assert(cap_col == 0);
                            if ((o.safe[1] & bit(Z)) && !(occ_pre & bit(Z))) {
                                B s4 = stage_b4 & o.safe[1] & ~(occ_pre | bit(Z));
                                if (s4) {
                                    // Check opposite Upper rook has a free alternate avoiding cap_sq, orig, Z, and staged sq
                                    while (s4) {
                                        int st = pop(s4);
                                        if (has_free_rook_alt(o, 0, occ_pre | bit(Z) | bit(st))) {
                                            best_seed_clk = min(best_seed_clk, 2);
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                bool is_legal_entry = false;
                for (int ci = 0; ci < nc; ci++) {
                    int cap_sq = cands[ci][0], oth_sq = cands[ci][1];
                    if (jump[cap_sq] & o.safe[cap_col] & ~bit(oth_sq)) is_legal_entry = true;
                }
                if (is_legal_entry) res.legal_entries++;
                if (best_seed_clk < 255) {
                    size_t k = enc(m, vic_col, x, y);
                    if (best_seed_clk < dist[k]) {
                        if (dist[k] == 255) res.seeds++;
                        dist[k] = (uint8_t)best_seed_clk;
                    }
                }
            }
        }
    }

    // Run mask-stratified bucketed Dijkstra (exact quiet clock: pawn push resets clock to 0!)
    for (int mask = 0; mask < 16; mask++) {
        vector<vector<size_t>> buckets(128);
        int cur = 128;
        for (int m = 0; m < M; m++) if (W[m].mask == mask) {
            size_t base = (size_t)m * V;
            for (size_t j = 0; j < V; j++) {
                uint8_t d = dist[base + j];
                if (d != 255) {
                    buckets[d].push_back(base + j);
                    cur = min(cur, (int)d);
                }
            }
        }
        for (; cur < 128; cur++) {
            for (size_t qi = 0; qi < buckets[cur].size(); qi++) {
                size_t p = buckets[cur][qi];
                if (dist[p] != cur) continue;
                res.reached++;
                res.max_clock = max(res.max_clock, cur);

                int y = (int)(p & 63);
                int x = (int)((p >> 6) & 63);
                int t = (int)((p >> 12) & 1);
                int m = (int)(p >> 13);
                auto &o = W[m];
                B occ = bit(x) | bit(y);

                auto relax = [&](size_t nk, int nd, bool same_mask) {
                    if (nd < dist[nk]) {
                        dist[nk] = (uint8_t)nd;
                        if (same_mask) {
                            assert(nd < 128);
                            buckets[nd].push_back(nk);
                        }
                    }
                };

                // Knight moves for side t
                if (z == 0) {
                    if (t == 0) {
                        B dst = jump[x] & o.safe[0] & ~occ;
                        while (dst) relax(enc(m, 1, pop(dst), y), cur + 1, true);
                    } else {
                        B dst = jump[y] & o.safe[1] & ~occ;
                        while (dst) relax(enc(m, 0, x, pop(dst)), cur + 1, true);
                    }
                } else {
                    // z == 1: both free knights are Upper (t == 0)
                    if (t == 0) {
                        B dx = jump[x] & o.safe[0] & ~occ;
                        while (dx) relax(enc(m, 1, pop(dx), y), cur + 1, true);
                        B dy = jump[y] & o.safe[0] & ~occ;
                        while (dy) relax(enc(m, 1, x, pop(dy)), cur + 1, true);
                    }
                }

                // Wing moves (rooks and edge-pawn pushes) for side t
                for (const auto &e : o.edges[t]) {
                    if (occ & bit(e.block_sq)) continue;
                    int nd = e.is_pawn ? 0 : (cur + 1);
                    relax(enc(e.to, 1 - t, x, y), nd, !e.is_pawn);
                }
            }
            buckets[cur].clear();
        }
    }

    // Audit ALL valid nonchecking states in this component!
    // Check whether EVERY unreached state (if any!) is a dead-end / zero-quiet-predecessor trap!
    for (int m = 0; m < M; m++) {
        auto &o = W[m];
        B x_set = o.safe[0];
        B y_set = (z == 0) ? o.safe[1] : o.safe[0];
        for (B xs = x_set; xs; ) {
            int x = pop(xs);
            for (B ys = y_set; ys; ) {
                int y = pop(ys);
                if (x == y) continue;
                if (z == 1 && x > y) continue;
                for (int t : {0, 1}) {
                    res.valid_all++;
                    size_t k = enc(m, t, x, y);
                    if (dist[k] == 255) {
                        res.unreached++;
                        // Check if this unreached state has ANY quiet edge to/from ANY reached state!
                        // (Since quiet moves are reversible, a reached state can never step into an unreached state;
                        // check if ANY quiet move exists at all, or if the previous mover `1-t` had ZERO quiet moves!)
                        bool prev_has_quiet = false;
                        int pt = 1 - t;
                        B occ = bit(x) | bit(y);
                        if (z == 0) {
                            if (pt == 0 && (jump[x] & o.safe[0] & ~occ)) prev_has_quiet = true;
                            if (pt == 1 && (jump[y] & o.safe[1] & ~occ)) prev_has_quiet = true;
                        } else if (pt == 0) {
                            if ((jump[x] & o.safe[0] & ~occ) || (jump[y] & o.safe[0] & ~occ)) prev_has_quiet = true;
                        }
                        for (const auto &e : o.edges[pt]) if (!e.is_pawn && !(occ & bit(e.block_sq))) prev_has_quiet = true;
                        if (!prev_has_quiet) res.unreached_dead_traps++;
                        if (t == vic_col) {
                            bool is_le = false;
                            if (cap_col == 0) {
                                if ((o.land & bit(x)) && (jump[x] & o.safe[0] & ~bit(y))) is_le = true;
                                if (z == 1 && (o.land & bit(y)) && (jump[y] & o.safe[0] & ~bit(x))) is_le = true;
                            } else {
                                if ((o.land & bit(y)) && (jump[y] & o.safe[1] & ~bit(x))) is_le = true;
                            }
                            if (is_le) res.unreached_legal_entry++;
                        }
                    }
                }
            }
        }
    }
    return res;
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);

    int global_max_clk = 0;
    long long total_valid = 0, total_reached = 0, total_unreached = 0, total_traps = 0;

    cout << "=== EXHAUSTIVE QUIET-CLOSED BFS: ROOK FALLS AFTER C (ALL 12 CASES) ===\n";
    for (int J : {0, 1}) {
        for (int j_miss = 0; j_miss < 4; j_miss++) {
            for (int z : {0, 1}) {
                if (z == 1 && j_miss < 2) continue; // impossible: L cannot capture Upper rook with 0 free L knights
                auto r = run_case(J, j_miss, z);
                global_max_clk = max(global_max_clk, r.max_clock);
                total_valid += r.valid_all;
                total_reached += r.reached;
                total_unreached += r.unreached;
                total_traps += r.unreached_dead_traps;
                cout << "  J=" << J << " j_miss=" << j_miss << " z=" << z
                     << " | seeds=" << r.seeds << "/" << r.legal_entries << " unr_entry=" << r.unreached_legal_entry
                     << " reached=" << r.reached << "/" << r.valid_all
                     << " unreached=" << r.unreached << " (zero_prev_quiet=" << r.unreached_dead_traps << ")"
                     << " MAX_CLOCK=" << r.max_clock << "\n";
                assert(r.unreached_legal_entry == 0);
            }
        }
    }
    cout << "SUMMARY: total_reached=" << total_reached << "/" << total_valid
         << " total_unreached=" << total_unreached << " (zero_prev_quiet=" << total_traps << ")"
         << " GLOBAL_MAX_CLOCK=" << global_max_clk << " (Theorem 2 limit <= 75!)\n";
    return 0;
}
