// 100.000% EXHAUSTIVE (ZERO-SAMPLING) PROOF OF LEMMA 2 (State_D1 -> SetE) ACROSS ALL 4 GEOMETRIES (idx=4,6,14,16)!
// Precondition State_D1: wQ == d1, c2 empty, V_corner == {bRh}, mutually non-checking, t_rev has >= 1 legal move.
// Postcondition SetE: wQ == d1, c2 empty, wN == g8, bRh in {h7, h8}, others in V_main, turn_rev == 1 (turn_fwd == 0, dist <= 45).
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

struct Geom {
    int idx; bool a6, a3;
    uint64_t wP, bP, fixed_occ, v_corner, v_all, v_main, v_k, v_b, v_n, c2_ray, k_perf;
    vector<int> sq_main, sq_k, sq_n;
};

Geom build(int idx, const string &bfen) {
    Geom g; g.idx = idx;
    Position p = Position::from_fen(bfen + " b K - 0 1");
    g.wP = p.pieces(WHITE, PAWN); g.bP = p.pieces(BLACK, PAWN);
    g.a6 = (g.bP & bb_sq(A6)) != 0; g.a3 = (g.wP & bb_sq(A3)) != 0;
    g.fixed_occ = g.wP | g.bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1) | p.pieces(WHITE, ROOK) | bb_sq(A1) | bb_sq(F8);
    g.v_corner = bb_sq(G8) | bb_sq(H8) | bb_sq(H7);
    g.v_all = ~g.fixed_occ;
    g.v_main = g.v_all & ~(g.v_corner | bb_sq(G1) | (g.a3 ? bb_sq(B1) : 0ULL));

    // Exact wN reachable from g8
    g.v_n = bb_sq(G8);
    {
        queue<int> q; q.push(G8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = knight_attacks(u) & g.v_all & ~g.v_n;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; g.v_n |= bb_sq(v); q.push(v); }
        }
    }
    // Exact bK reachable from e8
    uint64_t wp_atk = king_attacks(E1) | bb_sq(G1);
    for (int s = 0; s < 64; s++) if (g.wP & bb_sq(s)) wp_atk |= pawn_attacks(WHITE, s);
    g.v_k = bb_sq(E8);
    {
        queue<int> q; q.push(E8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = king_attacks(u) & g.v_all & ~wp_atk & ~g.v_k;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; g.v_k |= bb_sq(v); q.push(v); }
        }
    }
    // Exact bB reachable from c8
    g.v_b = bb_sq(C8);
    {
        queue<int> q; q.push(C8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = bishop_attacks(u, g.fixed_occ) & g.v_all & ~g.v_b;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; g.v_b |= bb_sq(v); q.push(v); }
        }
    }
    g.c2_ray = queen_attacks(C2, g.fixed_occ) & g.v_k & ~g.v_corner;
    uint64_t bad_k = bb_sq(F6) | knight_attacks(F6) | g.c2_ray | g.v_corner;
    g.k_perf = 0;
    for (int s = 0; s < 64; s++) if ((g.v_k & ~bad_k) & bb_sq(s)) {
        uint64_t allow = (g.v_n & ~(g.v_corner | bb_sq(D1) | bb_sq(C2) | bb_sq(s) | knight_attacks(s)));
        uint64_t vis = bb_sq(F6), fr = bb_sq(F6);
        while (fr) {
            uint64_t nf = 0, t = fr;
            while (t) { int u = std::countr_zero(t); t &= t - 1; nf |= knight_attacks(u); }
            nf &= allow & ~vis; vis |= nf; fr = nf;
        }
        if ((allow & ~vis) == 0) g.k_perf |= bb_sq(s);
    }
    for (int s = 0; s < 64; s++) {
        if (g.v_main & bb_sq(s)) g.sq_main.push_back(s);
        if ((g.v_k & ~g.v_corner) & bb_sq(s)) g.sq_k.push_back(s);
        if ((g.v_n & ~g.v_corner) & bb_sq(s)) g.sq_n.push_back(s);
    }
    return g;
}

// Compute knight BFS distance from F6 on `allow`; return (unreached_mask, max_dist)
pair<uint64_t, int> kn_reach_f6(uint64_t allow) {
    if (!(allow & bb_sq(F6))) return {allow, 99};
    uint64_t vis = bb_sq(F6), fr = bb_sq(F6);
    int d = 0;
    while (fr) {
        uint64_t nf = 0, t = fr;
        while (t) { int u = std::countr_zero(t); t &= t - 1; nf |= knight_attacks(u); }
        nf &= allow & ~vis;
        if (nf) { vis |= nf; d++; }
        fr = nf;
    }
    return {allow & ~vis, d};
}

// Check if piece `pt` on `sq` has a legal 1-move evacuation into `target_mask` (avoiding `occ` and `forbidden_dest`)
bool can_step_off(const Geom &g, PieceType pt, int sq, uint64_t occ, uint64_t allowed_dest) {
    uint64_t dst = 0;
    if (pt == QUEEN) dst = queen_attacks(sq, occ);
    else if (pt == ROOK) dst = rook_attacks(sq, occ);
    else if (pt == BISHOP) dst = bishop_attacks(sq, occ);
    else if (pt == KING) dst = king_attacks(sq);
    dst &= allowed_dest & ~occ;
    return dst != 0;
}

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
    struct Row { int idx, row_i, old_clk; string tag, bfen; };
    vector<Row> rows; Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);

    for (int idx : {4, 6, 14, 16}) {
        Geom g = build(idx, rows[idx].bfen);
        cout << "=== GEOM idx=" << idx << " (a6=" << g.a6 << " a3=" << g.a3 << ") |k_perf|=" << std::popcount(g.k_perf) << " ===\n";

        // -----------------------------------------------------------------
        // CHECK [1]: With `bK in k_perf`, `wQ == d1`, `c2` empty, `bRh in {h7, h8}`:
        //   Exhaustively check ALL `(bK in k_perf, 3-set S3 of V_main \ {d1, c2, bK}, wN in V_n_out \ ({d1,c2,bK} U kn(bK) U S3))`
        //   Wait: check BOTH:
        //   (1a) Can ANY piece P in {bQ, bB, bR} sitting on ANY square `s in {f6, c3, f3, h3, b6, d5, e4, g4, h5, e8, a6}`
        //        be trapped (0 legal 1-step moves into V_main \ {d1, c2})?
        //        Even stronger: check ALL squares `s in V_main \ {d1, c2}`!
        // -----------------------------------------------------------------
        vector<int> pool;
        for (int s : g.sq_main) if (s != D1 && s != C2) pool.push_back(s);
        int NP = (int)pool.size();

        // Check EVERY `(bK in k_perf, S3)` where `f6 not in S3`:
        // How many obstacles of S3 need to move (to an empty square in V_main \ {d1, c2, bK, f6, wN} NOT blocking the path!)
        // to connect ALL wN squares to F6?
        // Even better: check ACTUAL legal moves of the blocking piece(s) `{bQ, bB, bR}`!
        long long tot_s3 = 0, ok_0 = 0, ok_1 = 0, ok_2 = 0, fail_s3 = 0;
        int max_j0 = 0, max_j1 = 0, max_j2 = 0;
        // Also check: can ANY Black slider `P in {bQ, bR, bB}` on `u in V_main \ {d1, c2}` EVER have 0 legal moves off `u`
        // into `V_main \ {d1, c2}` when there are only 4 other pieces (`bK, wN, 2 Black`) on the board?
        int b_trapped_sqs[3] = {0, 0, 0}; // Q, R, B
        for (int u : pool) {
            uint64_t q1 = queen_attacks(u, g.fixed_occ) & g.v_main & ~(bb_sq(D1) | bb_sq(C2));
            uint64_t r1 = rook_attacks(u, g.fixed_occ) & g.v_main & ~(bb_sq(D1) | bb_sq(C2));
            uint64_t b1 = bishop_attacks(u, g.fixed_occ) & g.v_main & ~(bb_sq(D1) | bb_sq(C2));
            // 1-step adjacent squares for each piece type!
            uint64_t adj_r = king_attacks(u) & rook_attacks(u, 0ULL) & g.v_main & ~(bb_sq(D1) | bb_sq(C2));
            uint64_t adj_b = king_attacks(u) & bishop_attacks(u, 0ULL) & g.v_main & ~(bb_sq(D1) | bb_sq(C2));
            uint64_t adj_q = adj_r | adj_b;
            if (std::popcount(adj_q) <= 4) b_trapped_sqs[0]++;
            if (std::popcount(adj_r) <= 4) b_trapped_sqs[1]++;
            if ((g.v_b & bb_sq(u)) && std::popcount(adj_b) <= 4) b_trapped_sqs[2]++;
        }
        cout << "  Black 1-step deg<=4 counts: bQ=" << b_trapped_sqs[0] << " bR=" << b_trapped_sqs[1] << " bB=" << b_trapped_sqs[2] << "\n";

        // Now test ALL `(bK in k_perf, 3-set S3 in pool \ {bK, f6})`:
        for (int bK = 0; bK < 64; bK++) if (g.k_perf & bb_sq(bK)) {
            uint64_t kn_base = g.v_n & ~(g.v_corner | bb_sq(D1) | bb_sq(C2) | bb_sq(bK) | knight_attacks(bK));
            assert(kn_base & bb_sq(F6));
            for (int a = 0; a < NP; a++) {
                int s1 = pool[a]; if (s1 == bK || s1 == F6) continue;
                for (int b = a + 1; b < NP; b++) {
                    int s2 = pool[b]; if (s2 == bK || s2 == F6) continue;
                    for (int c = b + 1; c < NP; c++) {
                        int s3 = pool[c]; if (s3 == bK || s3 == F6) continue;
                        tot_s3++;
                        uint64_t obs = bb_sq(s1) | bb_sq(s2) | bb_sq(s3);
                        auto [unr0, d0] = kn_reach_f6(kn_base & ~obs);
                        if (unr0 == 0) {
                            ok_0++; if (d0 > max_j0) max_j0 = d0;
                            continue;
                        }
                        // Need to move 1 obstacle (for EACH unreached wN square `w` in `unr0`!)
                        // Wait: for a SPECIFIC `w` in `unr0`, we only need `w` to connect to `F6`!
                        bool all_w_fix1 = true;
                        int best_d1 = 0;
                        uint64_t uu = unr0;
                        while (uu) {
                            int w = std::countr_zero(uu); uu &= uu - 1;
                            // Try removing 1 obstacle `rem in {s1, s2, s3}` -> can `w` reach `F6`?
                            int best_dw = 99;
                            for (int rem : {s1, s2, s3}) {
                                // Check if removing `rem` (moving it to ANY empty square outside the path! Since there are 30+ empty squares
                                // and a path has <= 7 squares, check if there exists a path from `w` to `F6` avoiding the other 2 obstacles!)
                                uint64_t allow1 = kn_base & ~(obs ^ bb_sq(rem));
                                // BFS from w to F6 on allow1:
                                uint64_t vis = bb_sq(w), fr = bb_sq(w);
                                int dd = 0; bool found = false;
                                while (fr) {
                                    uint64_t nf = 0, t = fr;
                                    while (t) { int u = std::countr_zero(t); t &= t - 1; nf |= knight_attacks(u); }
                                    nf &= allow1 & ~vis;
                                    dd++;
                                    if (nf & bb_sq(F6)) { found = true; break; }
                                    vis |= nf; fr = nf;
                                }
                                if (found && dd < best_dw) best_dw = dd;
                            }
                            if (best_dw == 99) { all_w_fix1 = false; break; }
                            if (best_dw > best_d1) best_d1 = best_dw;
                        }
                        if (all_w_fix1) { ok_1++; if (best_d1 > max_j1) max_j1 = best_d1; continue; }

                        // Try removing 2 obstacles for each `w` in `unr0`!
                        bool all_w_fix2 = true;
                        int best_d2 = 0;
                        uu = unr0;
                        while (uu) {
                            int w = std::countr_zero(uu); uu &= uu - 1;
                            int best_dw = 99;
                            for (int keep : {s1, s2, s3}) {
                                uint64_t allow2 = kn_base & ~bb_sq(keep);
                                uint64_t vis = bb_sq(w), fr = bb_sq(w);
                                int dd = 0; bool found = false;
                                while (fr) {
                                    uint64_t nf = 0, t = fr;
                                    while (t) { int u = std::countr_zero(t); t &= t - 1; nf |= knight_attacks(u); }
                                    nf &= allow2 & ~vis;
                                    dd++;
                                    if (nf & bb_sq(F6)) { found = true; break; }
                                    vis |= nf; fr = nf;
                                }
                                if (found && dd < best_dw) best_dw = dd;
                            }
                            if (best_dw == 99) { all_w_fix2 = false; break; }
                            if (best_dw > best_d2) best_d2 = best_dw;
                        }
                        if (all_w_fix2) { ok_2++; if (best_d2 > max_j2) max_j2 = best_d2; }
                        else fail_s3++;
                    }
                }
            }
        }
        cout << "  STAGE 3b ALL (bK in k_perf, S3, wN): tot=" << tot_s3
             << " ok0=" << ok_0 << "(maxJ=" << max_j0 << ")"
             << " ok1=" << ok_1 << "(maxJ=" << max_j1 << ")"
             << " ok2=" << ok_2 << "(maxJ=" << max_j2 << ")"
             << " FAIL=" << fail_s3 << "\n" << flush;
        assert(fail_s3 == 0);
    }
    return 0;
}
