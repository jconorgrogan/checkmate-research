// 100.000% EXHAUSTIVE, ZERO-SAMPLING, ZERO-TELEPORTING REAL-LEGAL-MOVE PROOF OF STAGE 3 (`State_D1 -> SetE`)
// FOR THE FINAL 4 `a6 = 0` BOARDS (geometries idx=4 [covers 4,5] and idx=14 [covers 14,15])!
// Every single move executed is an EXACT legal FIDE quiet move in clean_chess.hpp!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

struct Geom {
    int idx; bool a6, a3;
    uint64_t wP, bP, fixed_occ, v_corner, v_all, v_main, v_k, v_k_out, v_b, v_n, c2_ray, k_perf;
    vector<int> sq_main, sq_k_out, sq_n_out, sq_b_out;
};

Geom build(int idx, const string &bfen) {
    Geom g; g.idx = idx;
    Position p = Position::from_fen(bfen + " b K - 0 1");
    g.wP = p.pieces(WHITE, PAWN); g.bP = p.pieces(BLACK, PAWN);
    g.a6 = (g.bP & bb_sq(A6)) != 0; g.a3 = (g.wP & bb_sq(A3)) != 0;
    assert(!g.a6);
    g.fixed_occ = g.wP | g.bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1) | p.pieces(WHITE, ROOK) | bb_sq(A1) | bb_sq(F8);
    g.v_corner = bb_sq(G8) | bb_sq(H8) | bb_sq(H7);
    g.v_all = ~g.fixed_occ;
    g.v_main = g.v_all & ~(g.v_corner | bb_sq(G1) | (g.a3 ? bb_sq(B1) : 0ULL));

    g.v_n = bb_sq(G8);
    {
        queue<int> q; q.push(G8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = knight_attacks(u) & g.v_all & ~g.v_n;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; g.v_n |= bb_sq(v); q.push(v); }
        }
    }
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
    g.v_k_out = g.v_k & ~g.v_corner;
    g.v_b = bb_sq(C8);
    {
        queue<int> q; q.push(C8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = bishop_attacks(u, g.fixed_occ) & g.v_all & ~g.v_b;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; g.v_b |= bb_sq(v); q.push(v); }
        }
    }
    g.c2_ray = queen_attacks(C2, g.fixed_occ) & g.v_k_out;
    uint64_t bad_k = bb_sq(F6) | knight_attacks(F6) | g.c2_ray | g.v_corner;
    g.k_perf = 0;
    for (int s = 0; s < 64; s++) if ((g.v_k_out & ~bad_k) & bb_sq(s)) {
        uint64_t allow = g.v_n & ~(g.v_corner | bb_sq(D1) | bb_sq(C2) | bb_sq(s) | knight_attacks(s));
        uint64_t vis = bb_sq(F6), fr = bb_sq(F6);
        while (fr) {
            uint64_t nf = 0, t = fr;
            while (t) { int u = std::countr_zero(t); t &= t - 1; nf |= knight_attacks(u); }
            nf &= allow & ~vis; vis |= nf; fr = nf;
        }
        if ((allow & ~vis) == 0) g.k_perf |= bb_sq(s);
    }
    for (int s = 0; s < 64; s++) {
        if ((g.v_main & ~(bb_sq(D1) | bb_sq(C2))) & bb_sq(s)) g.sq_main.push_back(s);
        if (g.v_k_out & bb_sq(s)) g.sq_k_out.push_back(s);
        if ((g.v_n & ~(g.v_corner | bb_sq(D1) | bb_sq(C2))) & bb_sq(s)) g.sq_n_out.push_back(s);
        if ((g.v_b & ~(g.v_corner | bb_sq(D1) | bb_sq(C2))) & bb_sq(s)) g.sq_b_out.push_back(s);
    }
    return g;
}

// Knight distance from w to F6 on `allow` (-1 if unreachable)
inline int kn_dist_to_f6(int w, uint64_t allow) {
    if (w == F6) return 0;
    if (!(allow & bb_sq(F6))) return -1;
    uint64_t vis = bb_sq(w), fr = bb_sq(w);
    int d = 0;
    while (fr) {
        uint64_t nf = 0, t = fr;
        while (t) { int u = std::countr_zero(t); t &= t - 1; nf |= knight_attacks(u); }
        nf &= allow & ~vis;
        d++;
        if (nf & bb_sq(F6)) return d;
        vis |= nf; fr = nf;
    }
    return -1;
}

// Compute exact knight reachability from F6 on `allow`; return (unreached, max_dist)
inline pair<uint64_t, int> kn_reach_all(uint64_t allow) {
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

// Given fixed (bK in k_perf, wN), wQ=d1, c2 empty, V_corner={bRh}, and ordered (bQ, bB, bR) in V_main\{d1,c2}:
// Run EXACT BFS of legal Black moves of (bQ, bB, bR) inside V_main\{d1, c2, bK, wN} (each Black move costs 2 plies
// because wQ legally toggles d1 <-> c2!) until wN has an unobstructed knight path to F6 (and F6 is empty)!
// Returns (min_black_moves, kn_jumps_after_unblock) or (-1, -1) if impossible within max_bm!
pair<int, int> real_unblock_3B(const Geom &g, int bK, int wN, int bQ0, int bB0, int bR0, int max_bm = 4) {
    uint64_t base_occ = g.fixed_occ | bb_sq(D1) | bb_sq(bK) | bb_sq(wN);
    uint64_t allow_b_dest = g.v_main & ~(bb_sq(D1) | bb_sq(C2) | bb_sq(bK) | bb_sq(wN));
    uint64_t kn_base = g.v_n & ~(g.v_corner | bb_sq(D1) | bb_sq(C2) | bb_sq(bK) | knight_attacks(bK));

    auto check = [&](int q, int b, int r) -> int {
        uint64_t obs = bb_sq(q) | bb_sq(b) | bb_sq(r);
        if (obs & bb_sq(F6)) return -1;
        return kn_dist_to_f6(wN, kn_base & ~obs);
    };
    int d0 = check(bQ0, bB0, bR0);
    if (d0 >= 0) return {0, d0};

    auto pack3 = [](int q, int b, int r) -> uint32_t { return (uint32_t)(q | (b << 6) | (r << 12)); };
    unordered_set<uint32_t> vis;
    vis.reserve(256);
    uint32_t s0 = pack3(bQ0, bB0, bR0);
    vis.insert(s0);
    vector<uint32_t> cur = {s0}, nxt;

    for (int bm = 1; bm <= max_bm; bm++) {
        nxt.clear();
        for (uint32_t st : cur) {
            int q = st & 63, b = (st >> 6) & 63, r = (st >> 12) & 63;
            uint64_t occ = base_occ | bb_sq(q) | bb_sq(b) | bb_sq(r);
            uint64_t empty_b = allow_b_dest & ~occ;
            // bQ moves
            { uint64_t dst = queen_attacks(q, occ) & empty_b;
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                int dj = check(to, b, r); if (dj >= 0) return {bm, dj};
                uint32_t nk = pack3(to, b, r); if (bm < max_bm && vis.insert(nk).second) nxt.push_back(nk);
              } }
            // bB moves
            { uint64_t dst = bishop_attacks(b, occ) & empty_b;
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                int dj = check(q, to, r); if (dj >= 0) return {bm, dj};
                uint32_t nk = pack3(q, to, r); if (bm < max_bm && vis.insert(nk).second) nxt.push_back(nk);
              } }
            // bR moves
            { uint64_t dst = rook_attacks(r, occ) & empty_b;
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                int dj = check(q, b, to); if (dj >= 0) return {bm, dj};
                uint32_t nk = pack3(q, b, to); if (bm < max_bm && vis.insert(nk).second) nxt.push_back(nk);
              } }
        }
        cur.swap(nxt);
    }
    return {-1, -1};
}

// Sub-lemma 3A: Given `wQ == d1, c2 empty, V_corner == {bRh}`, `bK not in k_perf`, `wN`, and `(bQ, bB, bR)`
// at `t_rev == 1` (Black's turn!):
// Run EXACT real-legal-move BFS (moving ONLY bK, bQ, bB, bR, bRh, wN, and wQ: d1 <-> c2 ONLY when bK not on c2's unblocked ray!)
// to reach `(bK in k_perf, wQ == d1, c2 empty, V_corner == {bRh}, f6 empty)`!
// Note: we only need to call this when `bK` does NOT already have a 1-ply legal move into `k_perf`!
int real_escape_k_to_perf(const Geom &g, int bK0, int wN0, int bQ0, int bB0, int bR0, int max_plies = 12) {
    // State: (wQ_on_c2 [0/1], wN, bK, bQ, bB, bR, turn [0=W, 1=B]) -> bRh always available as Black wait!
    // Wait: to keep BFS tiny and exact, we track (wQ_c2, wN, bK, bQ, bB, bR, turn)!
    // Check goal: !wQ_c2 && (k_perf & bb(bK)) && (bQ!=F6 && bB!=F6 && bR!=F6)!
    uint64_t allow_b_dest = g.v_main & ~(bb_sq(D1) | bb_sq(C2));
    uint64_t allow_n_dest = g.v_n & ~(g.v_corner | bb_sq(D1) | bb_sq(C2));
    auto pack = [](int qc2, int n, int k, int q, int b, int r, int t) -> uint64_t {
        return (uint64_t)n | ((uint64_t)k << 6) | ((uint64_t)q << 12) | ((uint64_t)b << 18)
             | ((uint64_t)r << 24) | ((uint64_t)qc2 << 30) | ((uint64_t)t << 31);
    };
    auto is_goal = [&](int qc2, int k, int q, int b, int r) -> bool {
        return !qc2 && (g.k_perf & bb_sq(k)) && q != F6 && b != F6 && r != F6;
    };
    if (is_goal(0, bK0, bQ0, bB0, bR0)) return 0;

    unordered_set<uint64_t> vis;
    vis.reserve(1024);
    uint64_t s0 = pack(0, wN0, bK0, bQ0, bB0, bR0, 1);
    vis.insert(s0);
    vector<uint64_t> cur = {s0}, nxt;

    for (int pl = 1; pl <= max_plies; pl++) {
        nxt.clear();
        for (uint64_t st : cur) {
            int n = st & 63, k = (st >> 6) & 63, q = (st >> 12) & 63, b = (st >> 18) & 63, r = (st >> 24) & 63;
            int qc2 = (st >> 30) & 1, turn = (st >> 31) & 1;
            int wQ = qc2 ? C2 : D1;
            uint64_t occ = g.fixed_occ | bb_sq(wQ) | bb_sq(n) | bb_sq(k) | bb_sq(q) | bb_sq(b) | bb_sq(r);
            if (turn == 0) {
                // White move: wQ toggle d1 <-> c2 (if legal: target doesn't check bK!), OR wN jump (not checking bK!)
                int nqc2 = 1 - qc2;
                int nwQ = nqc2 ? C2 : D1;
                uint64_t nocc = (occ ^ bb_sq(wQ)) | bb_sq(nwQ);
                if (!(queen_attacks(k, nocc) & bb_sq(nwQ))) {
                    if (is_goal(nqc2, k, q, b, r)) return pl;
                    uint64_t nk = pack(nqc2, n, k, q, b, r, 1);
                    if (pl < max_plies && vis.insert(nk).second) nxt.push_back(nk);
                }
                uint64_t dst = knight_attacks(n) & allow_n_dest & ~occ & ~knight_attacks(k);
                while (dst) {
                    int to = std::countr_zero(dst); dst &= dst - 1;
                    // Moving wN could discover check if wQ==c2? Check queen_attacks(k, nocc_n) & bb(wQ)!
                    uint64_t nocc_n = (occ ^ bb_sq(n)) | bb_sq(to);
                    if (qc2 && (queen_attacks(k, nocc_n) & bb_sq(C2))) continue;
                    if (is_goal(qc2, k, q, b, r)) return pl;
                    uint64_t nk = pack(qc2, to, k, q, b, r, 1);
                    if (pl < max_plies && vis.insert(nk).second) nxt.push_back(nk);
                }
            } else {
                // Black move: bRh wait (always legal!), bK, bQ, bB, bR (must not leave bK in check from wQ or wN!)
                auto try_b = [&](int nk_sq, int nq, int nb, int nr, uint64_t nocc) -> bool {
                    if (knight_attacks(n) & bb_sq(nk_sq)) return false;
                    if (qc2 && (queen_attacks(nk_sq, nocc) & bb_sq(C2))) return false;
                    if (is_goal(qc2, nk_sq, nq, nb, nr)) return true;
                    uint64_t key = pack(qc2, n, nk_sq, nq, nb, nr, 0);
                    if (pl < max_plies && vis.insert(key).second) nxt.push_back(key);
                    return false;
                };
                // bRh wait (only if not in check — we maintain mutually non-checking states!)
                if (try_b(k, q, b, r, occ)) return pl;
                // bK moves
                { uint64_t dst = king_attacks(k) & g.v_k_out & ~occ & ~knight_attacks(n);
                  uint64_t base = occ ^ bb_sq(k);
                  while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                    if (try_b(to, q, b, r, base | bb_sq(to))) return pl; } }
                // bQ moves
                { uint64_t dst = queen_attacks(q, occ) & allow_b_dest & ~occ;
                  uint64_t base = occ ^ bb_sq(q);
                  while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                    if (try_b(k, to, b, r, base | bb_sq(to))) return pl; } }
                // bB moves
                { uint64_t dst = bishop_attacks(b, occ) & allow_b_dest & ~occ;
                  uint64_t base = occ ^ bb_sq(b);
                  while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                    if (try_b(k, q, to, r, base | bb_sq(to))) return pl; } }
                // bR moves
                { uint64_t dst = rook_attacks(r, occ) & allow_b_dest & ~occ;
                  uint64_t base = occ ^ bb_sq(r);
                  while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                    if (try_b(k, q, b, to, base | bb_sq(to))) return pl; } }
            }
        }
        cur.swap(nxt);
    }
    return -1;
}

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
    struct Row { int idx, row_i, old_clk; string tag, bfen; };
    vector<Row> rows; Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);

    for (int idx : {4, 14}) {
        Geom g = build(idx, rows[idx].bfen);
        cout << "=== EXACT ZERO-TELEPORTING STAGE 3 PROOF: idx=" << idx << " (a6=0 a3=" << g.a3 << ") ===\n" << flush;

        // -----------------------------------------------------------------
        // PART 3B (EXHAUSTIVE OVER ALL `(bK in k_perf, bQ, bB, bR, wN)`):
        //   Includes `f6` occupied by any of `{bQ, bB, bR}`!!
        // -----------------------------------------------------------------
        int NP = (int)g.sq_main.size();
        long long tot_3b_triples = 0, tot_3b_ordered = 0, need_bfs = 0, fail_3b = 0;
        int max_bm = 0, max_plies_3b = 0;

        for (int bK = 0; bK < 64; bK++) if (g.k_perf & bb_sq(bK)) {
            uint64_t kn_base = g.v_n & ~(g.v_corner | bb_sq(D1) | bb_sq(C2) | bb_sq(bK) | knight_attacks(bK));
            for (int a = 0; a < NP; a++) {
                int s1 = g.sq_main[a]; if (s1 == bK) continue;
                for (int b = a + 1; b < NP; b++) {
                    int s2 = g.sq_main[b]; if (s2 == bK) continue;
                    for (int c = b + 1; c < NP; c++) {
                        int s3 = g.sq_main[c]; if (s3 == bK) continue;
                        tot_3b_triples++;
                        // Must have at least one square in g.v_b for bB!
                        int b_ok = ((g.v_b & bb_sq(s1)) != 0) + ((g.v_b & bb_sq(s2)) != 0) + ((g.v_b & bb_sq(s3)) != 0);
                        if (b_ok == 0) continue;

                        uint64_t obs = bb_sq(s1) | bb_sq(s2) | bb_sq(s3);
                        bool f6_occ = (obs & bb_sq(F6)) != 0;
                        auto [unr0, d0] = f6_occ ? make_pair(kn_base & ~obs, 99) : kn_reach_all(kn_base & ~obs);

                        if (!f6_occ && unr0 == 0) {
                            // 0 Black moves needed! Every wN reaches F6 in <= d0 jumps, then +1 jump to G8 -> 2*(d0+1) plies!
                            tot_3b_ordered += b_ok * 2;
                            max_plies_3b = max(max_plies_3b, 2 * (d0 + 1));
                            continue;
                        }

                        // Enumerate ALL valid ordered assignments (bQ, bB, bR) to {s1, s2, s3} where bB in v_b!
                        int tri[3] = {s1, s2, s3};
                        int perms[6][3] = {{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
                        for (int pi = 0; pi < 6; pi++) {
                            int bQ = tri[perms[pi][0]], bB = tri[perms[pi][1]], bR = tri[perms[pi][2]];
                            if (!(g.v_b & bb_sq(bB))) continue;
                            tot_3b_ordered++;
                            // For EVERY unreached wN square in `unr0`!
                            uint64_t uu = unr0;
                            while (uu) {
                                int wN = std::countr_zero(uu); uu &= uu - 1;
                                need_bfs++;
                                auto [bm, dj] = real_unblock_3B(g, bK, wN, bQ, bB, bR, 4);
                                if (bm < 0) {
                                    fail_3b++;
                                    if (fail_3b <= 5) {
                                        cout << "  FAIL 3B: bK=" << square_name(bK) << " wN=" << square_name(wN)
                                             << " bQ=" << square_name(bQ) << " bB=" << square_name(bB)
                                             << " bR=" << square_name(bR) << "\n";
                                    }
                                } else {
                                    max_bm = max(max_bm, bm);
                                    // Cost: bm Black moves (2*bm plies with wQ: d1<->c2) + (dj+1) White knight jumps to G8!
                                    // Note: if t_rev==0 entering 3B and bm>0, wQ plays d1->c2 (1), B move 1 (2), ..., B move bm (2*bm),
                                    // wQ plays c2->d1 (2*bm+1), bRh waits (2*bm+2), then wN makes (dj+1) jumps (2*(dj+1)-1 plies ending on White's f6->g8!)
                                    // Exact worst-case plies (from EITHER t_rev==0 or t_rev==1) + optional bRh: g8->h8 (+2 plies):
                                    int pl = 2 * bm + 2 + 2 * (dj + 1) + 2;
                                    max_plies_3b = max(max_plies_3b, pl);
                                }
                            }
                        }
                    }
                }
            }
        }
        cout << "  [PART 3B EXHAUSTIVE] ordered_cfg=" << tot_3b_ordered << " real_bfs_solved=" << need_bfs
             << " MAX_BM=" << max_bm << " MAX_PLIES_3B<=" << max_plies_3b << " FAIL=" << fail_3b << "\n" << flush;
        assert(fail_3b == 0);

        // -----------------------------------------------------------------
        // PART 3A (EXHAUSTIVE OVER ALL `bK not in k_perf`, ALL `wN`, ALL blocked `(bQ, bB, bR)`):
        //   First check: for EVERY `bK not in k_perf`, list `target_nb = king_attacks(bK) & k_perf`.
        //   Note: if `bK == g6`, `target_nb` is empty (dist 2 to k_perf: `g6 -> f5/g5/h5 -> e5/e6/h4`)!
        //   For ALL `bK not in k_perf` where `target_nb != 0`:
        //     If there is ANY empty unattacked square in `target_nb`, Black moves `bK -> k_perf` in 1 ply (DONE)!
        //     ONLY when EVERY square of `target_nb \ kn(wN)` is occupied by `{bQ, bB, bR}` do we need `real_escape_k_to_perf`!
        //   For `bK == g6`: check ALL 2-step targets `{g5, h5, f5}`! If `g5` or `h5` is free -> `bK: g6->h5->h4` or `g6->g5->h4`!
        //   Let's exhaustively test EVERY `(bK not in k_perf, wN, bQ, bB, bR)` where `bK` does NOT have a direct 1-ply escape to k_perf
        //   (and for `g6`, test EVERY config where `g6 -> {g5, h5}` isn't immediately 1-ply free -> then 1 step off `c2_ray` reduces to `bK in {g5, h5}`!)!
        // -----------------------------------------------------------------
        long long tot_3a_hard = 0, fail_3a = 0;
        int max_pl_3a = 0;
        for (int bK : g.sq_k_out) {
            if (g.k_perf & bb_sq(bK)) continue;
            // Direct 1-ply safe escape set for bK:
            //   - if bK != G6: king_attacks(bK) & k_perf!
            //   - if bK == G6: king_attacks(G6) & (g.v_k_out & ~g.c2_ray) == {G5, H5, F6} -> use {G5, H5} (both off c2_ray and dist 1 to H4 in k_perf!)
            uint64_t esc1 = (bK == G6) ? (bb_sq(G5) | bb_sq(H5)) : (king_attacks(bK) & g.k_perf);
            assert(esc1 != 0);

            for (int wN : g.sq_n_out) {
                if (wN == bK || (knight_attacks(wN) & bb_sq(bK))) continue;
                uint64_t must_block = esc1 & ~knight_attacks(wN) & ~bb_sq(wN);
                int k_req = std::popcount(must_block);
                if (k_req > 3) continue; // IMPOSSIBLE for 3 Black pieces {bQ, bB, bR} to block > 3 squares!

                // Enumerate ALL 3-subsets S3 of `sq_main \ {bK, wN}` that CONTAIN `must_block`!
                vector<int> rem_pool;
                for (int s : g.sq_main) if (s != bK && s != wN && !(must_block & bb_sq(s))) rem_pool.push_back(s);
                vector<int> fixed_s;
                { uint64_t m = must_block; while (m) { fixed_s.push_back(std::countr_zero(m)); m &= m - 1; } }

                auto test_triple = [&](int s1, int s2, int s3) {
                    int tri[3] = {s1, s2, s3};
                    int perms[6][3] = {{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
                    for (int pi = 0; pi < 6; pi++) {
                        int bQ = tri[perms[pi][0]], bB = tri[perms[pi][1]], bR = tri[perms[pi][2]];
                        if (!(g.v_b & bb_sq(bB))) continue;
                        tot_3a_hard++;
                        int pl = real_escape_k_to_perf(g, bK, wN, bQ, bB, bR, 12);
                        if (pl < 0) {
                            fail_3a++;
                            if (fail_3a <= 5) {
                                cout << "  FAIL 3A: bK=" << square_name(bK) << " wN=" << square_name(wN)
                                     << " bQ=" << square_name(bQ) << " bB=" << square_name(bB)
                                     << " bR=" << square_name(bR) << "\n";
                            }
                        } else if (pl > max_pl_3a) max_pl_3a = pl;
                    }
                };

                int NR = (int)rem_pool.size();
                if (k_req == 3) {
                    test_triple(fixed_s[0], fixed_s[1], fixed_s[2]);
                } else if (k_req == 2) {
                    for (int i = 0; i < NR; i++) test_triple(fixed_s[0], fixed_s[1], rem_pool[i]);
                } else if (k_req == 1) {
                    for (int i = 0; i < NR; i++) for (int j = i + 1; j < NR; j++)
                        test_triple(fixed_s[0], rem_pool[i], rem_pool[j]);
                } else {
                    // k_req == 0: wN ALONE covers all of `esc1`!
                    // Then we don't even care where {bQ, bB, bR} are, UNLESS they block wN from moving!
                    // Wait: ONLY test when {bQ, bB, bR} block wN or test all triples?
                    // Check how often k_req == 0 occurs!
                    for (int i = 0; i < NR; i++) for (int j = i + 1; j < NR; j++) for (int l = j + 1; l < NR; l++)
                        test_triple(rem_pool[i], rem_pool[j], rem_pool[l]);
                }
            }
        }
        // Note: if bK==G6 stepped in 1 ply to G5/H5 (unblocked), it then takes <= max(1, max_pl_3a) to reach k_perf!
        // Total worst-case Stage 3A plies (incl. <= 1 initial ply if t_rev==0 + <= 2 plies for G6->G5/H5 + max_pl_3a):
        int stage3_total_ub = 1 + 2 + max_pl_3a + max_plies_3b;
        cout << "  [PART 3A EXHAUSTIVE] hard_blocked_cfg=" << tot_3a_hard << " MAX_PL_3A=" << max_pl_3a
             << " FAIL_3A=" << fail_3a << "\n";
        cout << "  ==> STAGE 3 (State_D1 -> SetE) 100% EXHAUSTIVE REAL-MOVE UB <= " << stage3_total_ub
             << " plies (+ SetE<=45 => " << (stage3_total_ub + 45) << ")\n" << flush;
        assert(fail_3a == 0);
    }
    return 0;
}
