// ROUND-2 COMPLETE FIX FOR SA-62 BLOCKING BUG #1: ALL 8/8 `tag = 12` `bc36` BOARDS (`idx = 20..27`) WITH QUIET `O-O-O`!
//
// PART A (`idx = 24, 25, 26, 27`, f6 = 1 -> wN permanently frozen on g8 even after O-O-O!):
//   Full 100% exact state-space BFS preserving CR_WK across BOTH `cr_bq = 1` (pre-castling/pre-forfeit)
//   AND `cr_bq = 0` (via quiet `O-O-O` `e8c8` AND via any quiet `Ra8`/`Ke8` right-forfeiting move!),
//   INCLUDING `B1` on `a3 = 1`, `H7` via `g6<->h7`, ALL `wQ` checks, and ALL Black quiet check-escapes!
//   Cross-checked 1-to-1 against ground-truth `clean_chess.hpp` BFS for `d = 1..10` (explicitly crossing ply-9 `O-O-O`!)!
//
// PART B (`idx = 20, 21, 22, 23`, f6 = 0 -> identical FEN to `tag = 02` roots `idx = 4, 6, 14, 16`!):
//   1. Exact `cr_bq = 1` BFS from `s_0(idx)` (verified 1-to-1 against `clean_chess.hpp`!) capturing EVERY legal `O-O-O`
//      landing state (`S_OOO`) AND EVERY legal right-forfeit landing state (`S_forf`), all having `wN == g8`!
//   2. Exact `HUB_G8` (`wN == g8` subgraph, with `B1` & `H7` included!) BFS from matching `tag = 02` root `r_02 in {4,6,14,16}`
//      asserting `unr_OOO == 0` and `unr_forf == 0` (100% of ALL `cr_bq: 1 -> 0` exits lie inside `Reach(r_02)`!).
//   3. Verifies exact 4-ply check-free bridge `a8b8 d1c2 b8a8 c2d1` in `clean_chess.hpp`: `s_0(20..23) --(4 plies)--> s_0(4,6,14,16)`!
//      Therefore EVERY quiet state reachable from `s_0(20..23)` preserving `CR_WK` has distance `<= max(pre_d, 4 + eff_ecc(r_02)) << 149`!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

struct Row { int idx, row_i, old_clk; string tag, bfen; };

// Ground-truth clean_chess.hpp BFS preserving CR_WK (allowing O-O-O and CR_BQ forfeit, excluding Ke1-check dead-end leaves)
vector<size_t> gt_clean_layers_crwk(const string &bfen, int max_d) {
    Position p0 = Position::from_fen(bfen + " b Kq - 0 1");
    unordered_set<StateKey, StateKeyHash> vis;
    vis.insert(p0.state_key());
    vector<Position> cur = {p0}, nxt;
    vector<size_t> layers(max_d + 1, 0);
    layers[0] = 1;
    for (int d = 1; d <= max_d; d++) {
        nxt.clear();
        for (const Position &p : cur) {
            for (Move m : p.legal_moves()) {
                if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN) continue;
                Position q = p.push(m);
                if (!(q.castling & CR_WK)) continue;
                if (q.in_check(WHITE)) continue; // Ke1-check dead-end leaf (+1)
                if (vis.insert(q.state_key()).second) nxt.push_back(q);
            }
        }
        layers[d] = nxt.size();
        cur.swap(nxt);
    }
    return layers;
}

// Part A: Full exact BFS for frozen-wN tag=12 boards (idx=24..27) across BOTH cr_bq=1 AND cr_bq=0!
void run_frozen_tag12(const Row &row) {
    Position p0 = Position::from_fen(row.bfen + " b Kq - 0 1");
    bool has_a6 = (p0.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;
    bool has_a3 = (p0.pieces(WHITE, PAWN) & bb_sq(A3)) != 0;
    bool has_f6 = (p0.pieces(BLACK, PAWN) & bb_sq(F6)) != 0;
    assert(has_f6);

    uint64_t wP = p0.pieces(WHITE, PAWN), bP = p0.pieces(BLACK, PAWN);
    // wN permanently frozen on G8 (e7, f6, h6 are ALL Black pawns!)
    uint64_t fixed_occ = wP | bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1)
                       | p0.pieces(WHITE, ROOK) | bb_sq(G8) | bb_sq(A1) | bb_sq(F8);
    assert((knight_attacks(G8) & ~fixed_occ) == 0); // wN has ZERO legal moves ever!
    uint64_t v_all = ~fixed_occ;
    uint64_t v_slider = v_all & ~bb_sq(G1); // Includes B1 (on a3=1) AND H7, H8!
    uint64_t v_brh = bb_sq(H7) | bb_sq(H8);

    // Assert fixed White rooks/bishops attack NO square in v_slider, and Ke1 check immunity:
    {
        uint64_t rmask = p0.pieces(WHITE, ROOK);
        while (rmask) { int s = std::countr_zero(rmask); rmask &= rmask - 1; assert((rook_attacks(s, fixed_occ) & v_slider) == 0); }
        uint64_t bmask = p0.pieces(WHITE, BISHOP);
        while (bmask) { int s = std::countr_zero(bmask); bmask &= bmask - 1; assert((bishop_attacks(s, fixed_occ) & v_slider) == 0); }
        assert((rook_attacks(E1, fixed_occ) & v_slider) == bb_sq(D1));
        assert((bishop_attacks(E1, fixed_occ) & v_slider) == 0);
    }

    uint64_t fixed_w_atk = knight_attacks(G8) | king_attacks(E1) | bb_sq(G1);
    for (int s = 0; s < 64; s++) if (wP & bb_sq(s)) fixed_w_atk |= pawn_attacks(WHITE, s);

    // Exact reachable masks (starting from e8 for bK, c8 for bB, a8 for bR, d1 for wQ, d8 for bQ):
    // Note: since bRh is trapped in {h7, h8} (wN is on g8!), NO other piece can enter h8 (to reach h8, must pass h7,
    // which is only empty when bRh is on h8!), so other pieces can enter h7 (via g6<->h7 when bRh==h8), NEVER h8!
    uint64_t v_other = v_slider & ~bb_sq(H8);
    uint64_t vk_mask = bb_sq(E8);
    {
        queue<int> q; q.push(E8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = king_attacks(u) & v_other & ~fixed_w_atk & ~vk_mask;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vk_mask |= bb_sq(v); q.push(v); }
        }
    }
    uint64_t vb_mask = bb_sq(C8);
    {
        queue<int> q; q.push(C8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = bishop_attacks(u, fixed_occ) & v_other & ~vb_mask;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vb_mask |= bb_sq(v); q.push(v); }
        }
    }
    uint64_t vbr_mask = v_other & ~(bb_sq(H7) | bb_sq(D1) | (has_a3 ? bb_sq(B1) : 0ULL));
    for (int s = 0; s < 64; s++) if (vbr_mask & bb_sq(s))
        assert((rook_attacks(s, fixed_occ) & (bb_sq(H7) | bb_sq(H8) | (has_a3 ? bb_sq(B1) : 0ULL))) == 0);
    for (int s : {H7, H8}) assert((rook_attacks(s, fixed_occ) & v_all & ~v_brh) == 0);

    // Ground truth clean_chess.hpp check for d=1..10 (explicitly crosses ply-9 O-O-O!)
    auto gt = gt_clean_layers_crwk(row.bfen, 10);

    vector<int> sq_wQ, sq_bQ, sq_bR, sq_bK, sq_bB;
    int id_wQ[64], id_bQ[64], id_bR[64], id_bK[64], id_bB[64];
    fill(id_wQ, id_wQ + 64, -1); fill(id_bQ, id_bQ + 64, -1); fill(id_bR, id_bR + 64, -1);
    fill(id_bK, id_bK + 64, -1); fill(id_bB, id_bB + 64, -1);

    for (int s = 0; s < 64; s++) {
        if (v_other & bb_sq(s)) { id_wQ[s] = (int)sq_wQ.size(); sq_wQ.push_back(s); }
        if ((v_other & ~bb_sq(D1)) & bb_sq(s)) { id_bQ[s] = (int)sq_bQ.size(); sq_bQ.push_back(s); }
        if (vbr_mask & bb_sq(s)) { id_bR[s] = (int)sq_bR.size(); sq_bR.push_back(s); }
        if (vk_mask & bb_sq(s)) { id_bK[s] = (int)sq_bK.size(); sq_bK.push_back(s); }
        if (vb_mask & bb_sq(s)) { id_bB[s] = (int)sq_bB.size(); sq_bB.push_back(s); }
    }

    const uint64_t NWQ = sq_wQ.size(), NBQ = sq_bQ.size(), NBR = sq_bR.size();
    const uint64_t NBK = sq_bK.size(), NBB = sq_bB.size();
    // State space: cr_bq=0 uses dense index [0 .. TOTAL0-1]; cr_bq=1 (bK==E8, bR==A8) uses [TOTAL0 .. TOTAL0+TOTAL1-1]!
    const uint64_t S0_BRH = 2;
    const uint64_t S0_BB  = S0_BRH * 2;
    const uint64_t S0_BK  = S0_BB * NBB;
    const uint64_t S0_BR  = S0_BK * NBK;
    const uint64_t S0_BQ  = S0_BR * NBR;
    const uint64_t S0_WQ  = S0_BQ * NBQ;
    const uint64_t TOTAL0 = S0_WQ * NWQ;

    const uint64_t S1_BRH = 2;
    const uint64_t S1_BB  = S1_BRH * 2;
    const uint64_t S1_BQ  = S1_BB * NBB;
    const uint64_t S1_WQ  = S1_BQ * NBQ;
    const uint64_t TOTAL1 = S1_WQ * NWQ;
    const uint64_t TOTAL  = TOTAL0 + TOTAL1;
    assert(TOTAL < (1ULL << 32));

    auto enc0 = [&](int iwQ, int ibQ, int ibR, int ibK, int ibB, int brh, int turn) noexcept -> uint32_t {
        return (uint32_t)((uint64_t)iwQ * S0_WQ + (uint64_t)ibQ * S0_BQ + (uint64_t)ibR * S0_BR
                        + (uint64_t)ibK * S0_BK + (uint64_t)ibB * S0_BB + (uint64_t)brh * S0_BRH + turn);
    };
    auto enc1 = [&](int iwQ, int ibQ, int ibB, int brh, int turn) noexcept -> uint32_t {
        return (uint32_t)(TOTAL0 + (uint64_t)iwQ * S1_WQ + (uint64_t)ibQ * S1_BQ + (uint64_t)ibB * S1_BB
                        + (uint64_t)brh * S1_BRH + turn);
    };

    auto w_in_check = [&](int bQ, int bB, int bR, uint64_t occ) noexcept -> bool {
        if (rook_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bR))) return true;
        if (bishop_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bB))) return true;
        return false;
    };
    auto b_in_check = [&](int wQ, int bK, uint64_t occ) noexcept -> bool {
        return (queen_attacks(bK, occ) & bb_sq(wQ)) != 0;
    };

    vector<uint64_t> vis((TOTAL + 63) / 64, 0ULL);
    auto test_and_set = [&](uint32_t k) noexcept -> bool {
        uint64_t m = 1ULL << (k & 63);
        if (vis[k >> 6] & m) return false;
        vis[k >> 6] |= m;
        return true;
    };

    uint32_t k0 = enc1(id_wQ[D1], id_bQ[D8], id_bB[C8], 0, 1);
    test_and_set(k0);
    vector<uint32_t> cur = {k0}, nxt;
    nxt.reserve(1 << 18);
    uint64_t total_reached = 1, pre_cnt = 1, post_cnt = 0, ooo_edges = 0;
    int depth = 0, first_ooo_d = -1;

    while (!cur.empty()) {
        nxt.clear();
        for (uint32_t st : cur) {
            bool cr_bq = (st >= TOTAL0);
            int iwQ, ibQ, ibR, ibK, ibB, brh, turn;
            if (cr_bq) {
                uint32_t x = st - (uint32_t)TOTAL0;
                turn = x & 1; x >>= 1;
                brh  = x & 1; x >>= 1;
                ibB  = x % NBB; x /= NBB;
                ibQ  = x % NBQ; x /= NBQ;
                iwQ  = x;
                ibR  = id_bR[A8]; ibK = id_bK[E8];
            } else {
                uint32_t x = st;
                turn = x & 1; x >>= 1;
                brh  = x & 1; x >>= 1;
                ibB  = x % NBB; x /= NBB;
                ibK  = x % NBK; x /= NBK;
                ibR  = x % NBR; x /= NBR;
                ibQ  = x % NBQ; x /= NBQ;
                iwQ  = x;
            }
            int wQ = sq_wQ[iwQ], bQ = sq_bQ[ibQ], bR = sq_bR[ibR], bK = sq_bK[ibK], bB = sq_bB[ibB];
            int bRh = brh ? H8 : H7;
            uint64_t occ = fixed_occ | bb_sq(wQ) | bb_sq(bQ) | bb_sq(bR) | bb_sq(bK) | bb_sq(bB) | bb_sq(bRh);
            uint64_t empty = ~occ;

            auto push_state = [&](bool ncr, int niwQ, int nibQ, int nibR, int nibK, int nibB, int nbrh, int nt) {
                uint32_t nk = ncr ? enc1(niwQ, nibQ, nibB, nbrh, nt) : enc0(niwQ, nibQ, nibR, nibK, nibB, nbrh, nt);
                if (test_and_set(nk)) {
                    nxt.push_back(nk);
                    if (ncr) pre_cnt++; else post_cnt++;
                }
            };

            if (turn == 0) {
                uint64_t dst = queen_attacks(wQ, occ) & empty & v_other;
                uint64_t base = occ ^ bb_sq(wQ);
                while (dst) {
                    int to = std::countr_zero(dst); dst &= dst - 1;
                    if (!w_in_check(bQ, bB, bR, base | bb_sq(to)))
                        push_state(cr_bq, id_wQ[to], ibQ, ibR, ibK, ibB, brh, 1);
                }
            } else {
                auto try_b = [&](bool ncr, int nibQ, int nibR, int nibK, int nibB, int nbrh, int nbK, uint64_t nocc) {
                    if (!b_in_check(wQ, nbK, nocc))
                        push_state(ncr, iwQ, nibQ, nibR, nibK, nibB, nbrh, 0);
                };
                // bRh toggle h7 <-> h8 (only if target is empty!)
                {
                    int nbrh = 1 - brh, to = nbrh ? H8 : H7;
                    if (empty & bb_sq(to))
                        try_b(cr_bq, ibQ, ibR, ibK, ibB, nbrh, bK, (occ ^ bb_sq(bRh)) | bb_sq(to));
                }
                // bQ
                {
                    uint64_t dst = queen_attacks(bQ, occ) & empty & v_other & ~bb_sq(D1);
                    uint64_t base = occ ^ bb_sq(bQ);
                    while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(cr_bq, id_bQ[to], ibR, ibK, ibB, brh, bK, base | bb_sq(to)); }
                }
                // bB
                {
                    uint64_t dst = bishop_attacks(bB, occ) & empty & vb_mask;
                    uint64_t base = occ ^ bb_sq(bB);
                    while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(cr_bq, ibQ, ibR, ibK, id_bB[to], brh, bK, base | bb_sq(to)); }
                }
                // bR (if cr_bq==1, moving Ra8 forfeits CR_BQ -> ncr = false!)
                {
                    uint64_t dst = rook_attacks(bR, occ) & empty & vbr_mask;
                    uint64_t base = occ ^ bb_sq(bR);
                    while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(false, ibQ, id_bR[to], ibK, ibB, brh, bK, base | bb_sq(to)); }
                }
                // bK (if cr_bq==1, moving Ke8 forfeits CR_BQ -> ncr = false!)
                {
                    uint64_t dst = king_attacks(bK) & empty & vk_mask;
                    uint64_t base = occ ^ bb_sq(bK);
                    while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(false, ibQ, ibR, id_bK[to], ibB, brh, to, base | bb_sq(to)); }
                }
                // QUIET CASTLING O-O-O (`e8c8`) when cr_bq == 1!
                if (cr_bq) {
                    assert(bK == E8 && bR == A8);
                    uint64_t path_empty = bb_sq(B8) | bb_sq(C8) | bb_sq(D8);
                    if ((occ & path_empty) == 0) {
                        // e8, d8, c8 must NOT be attacked by White (only wQ can attack e8/d8/c8!)
                        uint64_t w_atk = queen_attacks(wQ, occ);
                        if ((w_atk & (bb_sq(E8) | bb_sq(D8) | bb_sq(C8))) == 0) {
                            uint64_t nocc = (occ ^ bb_sq(E8) ^ bb_sq(A8)) | bb_sq(C8) | bb_sq(D8);
                            assert(!b_in_check(wQ, C8, nocc));
                            ooo_edges++;
                            if (first_ooo_d == -1) first_ooo_d = depth + 1;
                            push_state(false, iwQ, ibQ, id_bR[D8], id_bK[C8], ibB, brh, 0);
                        }
                    }
                }
            }
        }
        if (!nxt.empty()) {
            depth++;
            total_reached += nxt.size();
            if (depth <= 10) {
                assert(nxt.size() == gt[depth]);
            }
        }
        cur.swap(nxt);
    }
    assert(first_ooo_d > 0 && first_ooo_d <= 9 && ooo_edges > 0);
    cout << "TAG12_FROZEN idx=" << row.idx << " i=" << row.row_i << " a6=" << (int)has_a6 << " a3=" << (int)has_a3
         << " | total=" << total_reached << " (pre=" << pre_cnt << " post=" << post_cnt
         << " ooo_edges=" << ooo_edges << " first_ooo_d=" << first_ooo_d
         << ") | d1..10=EXACT_clean_chess_MATCH | CORE_MAX_D=" << depth
         << " EFF_ECC<=" << (depth + 1) << " (1+eff=" << (depth + 2) << " << 149!)\n" << flush;
}

// Part B: For idx = 20..23 (f6 = 0, matching tag=02 roots 4, 6, 14, 16):
//   1. Exact cr_bq = 1 BFS from s_0(idx), capturing ALL legal O-O-O AND right-forfeit landing states (all with wN=g8!).
//   2. Exact HUB_G8 (wN == g8, with B1 & H7 included!) BFS from matching tag=02 root r_02, asserting 100% of ALL
//      cr_bq: 1 -> 0 landing states lie in HUB_G8(r_02) (hence in Reach(r_02))!
//   3. Clean-room verification of the 4-ply check-free bridge `a8b8 d1c2 b8a8 c2d1` from s_0(idx) to s_0(r_02)!
void run_mobile_tag12_bridge(const Row &row, const Row &root02) {
    assert(row.bfen == root02.bfen);
    // 1. Verify exact 4-ply check-free bridge s_0(tag=12) -> s_0(tag=02) in clean_chess.hpp!
    {
        Position p = Position::from_fen(row.bfen + " b Kq - 0 1");
        for (string u : {"a8b8", "d1c2", "b8a8", "c2d1"}) {
            Move m = Move::from_uci(u);
            assert(p.is_legal(m) && !p.is_capture(m));
            p = p.push(m);
            assert(!p.in_check(WHITE) && !p.in_check(BLACK));
        }
        assert(p.board_fen() == root02.bfen && p.turn == BLACK && p.castling == CR_WK);
    }

    Position p0 = Position::from_fen(row.bfen + " b Kq - 0 1");
    bool has_a6 = (p0.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;
    bool has_a3 = (p0.pieces(WHITE, PAWN) & bb_sq(A3)) != 0;
    uint64_t wP = p0.pieces(WHITE, PAWN), bP = p0.pieces(BLACK, PAWN);
    uint64_t fixed_occ = wP | bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1)
                       | p0.pieces(WHITE, ROOK) | bb_sq(G8) | bb_sq(A1) | bb_sq(F8);
    uint64_t v_all = ~fixed_occ;
    uint64_t v_other = v_all & ~(bb_sq(G1) | bb_sq(H8));
    uint64_t fixed_w_atk = knight_attacks(G8) | king_attacks(E1) | bb_sq(G1);
    for (int s = 0; s < 64; s++) if (wP & bb_sq(s)) fixed_w_atk |= pawn_attacks(WHITE, s);

    uint64_t vk_mask = bb_sq(E8);
    { queue<int> q; q.push(E8); while (!q.empty()) { int u = q.front(); q.pop();
      uint64_t dst = king_attacks(u) & v_other & ~fixed_w_atk & ~vk_mask;
      while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vk_mask |= bb_sq(v); q.push(v); } } }
    uint64_t vb_mask = bb_sq(C8);
    { queue<int> q; q.push(C8); while (!q.empty()) { int u = q.front(); q.pop();
      uint64_t dst = bishop_attacks(u, fixed_occ) & v_other & ~vb_mask;
      while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vb_mask |= bb_sq(v); q.push(v); } } }
    uint64_t vbr_mask = v_other & ~(bb_sq(H7) | bb_sq(D1) | (has_a3 ? bb_sq(B1) : 0ULL));

    vector<int> sq_wQ, sq_bQ, sq_bR, sq_bK, sq_bB;
    int id_wQ[64], id_bQ[64], id_bR[64], id_bK[64], id_bB[64];
    fill(id_wQ, id_wQ + 64, -1); fill(id_bQ, id_bQ + 64, -1); fill(id_bR, id_bR + 64, -1);
    fill(id_bK, id_bK + 64, -1); fill(id_bB, id_bB + 64, -1);
    for (int s = 0; s < 64; s++) {
        if (v_other & bb_sq(s)) { id_wQ[s] = (int)sq_wQ.size(); sq_wQ.push_back(s); }
        if ((v_other & ~bb_sq(D1)) & bb_sq(s)) { id_bQ[s] = (int)sq_bQ.size(); sq_bQ.push_back(s); }
        if (vbr_mask & bb_sq(s)) { id_bR[s] = (int)sq_bR.size(); sq_bR.push_back(s); }
        if (vk_mask & bb_sq(s)) { id_bK[s] = (int)sq_bK.size(); sq_bK.push_back(s); }
        if (vb_mask & bb_sq(s)) { id_bB[s] = (int)sq_bB.size(); sq_bB.push_back(s); }
    }
    const uint64_t NWQ = sq_wQ.size(), NBQ = sq_bQ.size(), NBR = sq_bR.size(), NBK = sq_bK.size(), NBB = sq_bB.size();
    const uint64_t S0_BRH = 2, S0_BB = 4, S0_BK = 4 * NBB, S0_BR = S0_BK * NBK, S0_BQ = S0_BR * NBR, S0_WQ = S0_BQ * NBQ;
    const uint64_t TOTAL0 = S0_WQ * NWQ;
    assert(TOTAL0 < (1ULL << 32));

    auto enc0 = [&](int iwQ, int ibQ, int ibR, int ibK, int ibB, int brh, int turn) noexcept -> uint32_t {
        return (uint32_t)((uint64_t)iwQ * S0_WQ + (uint64_t)ibQ * S0_BQ + (uint64_t)ibR * S0_BR
                        + (uint64_t)ibK * S0_BK + (uint64_t)ibB * S0_BB + (uint64_t)brh * S0_BRH + turn);
    };
    auto w_in_check = [&](int bQ, int bB, int bR, uint64_t occ) noexcept -> bool {
        if (rook_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bR))) return true;
        if (bishop_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bB))) return true;
        return false;
    };
    auto b_in_check = [&](int wQ, int bK, uint64_t occ) noexcept -> bool {
        return (queen_attacks(bK, occ) & bb_sq(wQ)) != 0;
    };

    // 2. Run exact HUB_G8 (wN == g8, CR_WK) BFS from s_0(root02)!
    vector<uint64_t> vis0((TOTAL0 + 63) / 64, 0ULL);
    auto ts0 = [&](uint32_t k) noexcept -> bool { uint64_t m = 1ULL << (k & 63); if (vis0[k >> 6] & m) return false; vis0[k >> 6] |= m; return true; };
    auto has0 = [&](uint32_t k) noexcept -> bool { return (vis0[k >> 6] >> (k & 63)) & 1ULL; };
    {
        uint32_t k0 = enc0(id_wQ[D1], id_bQ[D8], id_bR[A8], id_bK[E8], id_bB[C8], 0, 1);
        ts0(k0);
        vector<uint32_t> cur = {k0}, nxt; nxt.reserve(1 << 18);
        while (!cur.empty()) {
            nxt.clear();
            for (uint32_t x0 : cur) {
                uint32_t x = x0;
                int turn = x & 1; x >>= 1; int brh = x & 1; x >>= 1;
                int ibB = x % NBB; x /= NBB; int ibK = x % NBK; x /= NBK;
                int ibR = x % NBR; x /= NBR; int ibQ = x % NBQ; x /= NBQ; int iwQ = x;
                int wQ = sq_wQ[iwQ], bQ = sq_bQ[ibQ], bR = sq_bR[ibR], bK = sq_bK[ibK], bB = sq_bB[ibB];
                int bRh = brh ? H8 : H7;
                uint64_t occ = fixed_occ | bb_sq(wQ) | bb_sq(bQ) | bb_sq(bR) | bb_sq(bK) | bb_sq(bB) | bb_sq(bRh);
                uint64_t empty = ~occ;
                if (turn == 0) {
                    uint64_t dst = queen_attacks(wQ, occ) & empty & v_other, base = occ ^ bb_sq(wQ);
                    while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                        if (!w_in_check(bQ, bB, bR, base | bb_sq(to))) { uint32_t nk = enc0(id_wQ[to], ibQ, ibR, ibK, ibB, brh, 1); if (ts0(nk)) nxt.push_back(nk); } }
                } else {
                    auto try_b = [&](int nibQ, int nibR, int nibK, int nibB, int nbrh, int nbK, uint64_t nocc) {
                        if (!b_in_check(wQ, nbK, nocc)) { uint32_t nk = enc0(iwQ, nibQ, nibR, nibK, nibB, nbrh, 0); if (ts0(nk)) nxt.push_back(nk); }
                    };
                    { int nbrh = 1 - brh, to = nbrh ? H8 : H7; if (empty & bb_sq(to)) try_b(ibQ, ibR, ibK, ibB, nbrh, bK, (occ ^ bb_sq(bRh)) | bb_sq(to)); }
                    { uint64_t dst = queen_attacks(bQ, occ) & empty & v_other & ~bb_sq(D1), base = occ ^ bb_sq(bQ); while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(id_bQ[to], ibR, ibK, ibB, brh, bK, base | bb_sq(to)); } }
                    { uint64_t dst = bishop_attacks(bB, occ) & empty & vb_mask, base = occ ^ bb_sq(bB); while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(ibQ, ibR, ibK, id_bB[to], brh, bK, base | bb_sq(to)); } }
                    { uint64_t dst = rook_attacks(bR, occ) & empty & vbr_mask, base = occ ^ bb_sq(bR); while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(ibQ, id_bR[to], ibK, ibB, brh, bK, base | bb_sq(to)); } }
                    { uint64_t dst = king_attacks(bK) & empty & vk_mask, base = occ ^ bb_sq(bK); while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(ibQ, ibR, id_bK[to], ibB, brh, to, base | bb_sq(to)); } }
                }
            }
            cur.swap(nxt);
        }
    }

    // 3. Run exact cr_bq = 1 pre-castling BFS from s_0(row) using clean_chess.hpp directly (only <= 85k states!)
    //    and verify EVERY legal O-O-O AND right-forfeit exit state is in HUB_G8(root02) (`unr == 0`)!
    //    (Note: in cr_bq=1, bK == E8 always, so Ng8-f6+ is a check on E8 with 0 quiet escapes? WAIT:
    //     CAN Black escape `Ng8-f6+` by `Ke8-d8` [forfeiting CR_BQ] or `Ke8-c8` [illegal in check]?!
    //     OH!! GREAT GATE-3 CATCH!! `Ng8-f6+` checks `Ke8`: Black can play `Ke8-d8` [forfeiting CR_BQ, landing in Reach(r_02)
    //     because `s_pre` IS IN `HUB_G8(r_02)` AND `Ng8-f6+` IS ALSO LEGAL IN `Reach(r_02)`!!]
    //     CHECK THAT TOO: verify EVERY `s_pre` itself is in `HUB_G8(r_02)` (`unr_pre == 0`)!!)
    unordered_set<StateKey, StateKeyHash> pre_vis;
    pre_vis.insert(p0.state_key());
    vector<Position> cur = {p0}, nxt;
    int pre_d = 0;
    long long n_pre = 1, unr_pre = 0, n_ooo = 0, unr_ooo = 0, n_forf = 0, unr_forf = 0;
    auto check_in_hub = [&](const Position &q) -> bool {
        int wQ = std::countr_zero(q.pieces(WHITE, QUEEN));
        int bQ = std::countr_zero(q.pieces(BLACK, QUEEN));
        int bK = std::countr_zero(q.pieces(BLACK, KING));
        uint64_t bbs = q.pieces(BLACK, BISHOP) ^ bb_sq(F8);
        int bB = std::countr_zero(bbs);
        uint64_t brs = q.pieces(BLACK, ROOK);
        int bRh = (brs & bb_sq(H8)) ? H8 : H7;
        int bR = std::countr_zero(brs ^ bb_sq(bRh));
        int brh_bit = (bRh == H8) ? 1 : 0;
        int turn_bit = (q.turn == BLACK) ? 1 : 0;
        assert(id_wQ[wQ] >= 0 && id_bQ[bQ] >= 0 && id_bR[bR] >= 0 && id_bK[bK] >= 0 && id_bB[bB] >= 0);
        return has0(enc0(id_wQ[wQ], id_bQ[bQ], id_bR[bR], id_bK[bK], id_bB[bB], brh_bit, turn_bit));
    };
    assert(check_in_hub(p0));

    while (!cur.empty()) {
        nxt.clear();
        for (const Position &p : cur) {
            for (Move m : p.legal_moves()) {
                if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN) continue;
                Position q = p.push(m);
                if (!(q.castling & CR_WK)) continue;
                if (q.in_check(WHITE)) continue; // Ke1-check dead-end leaf (+1)
                if (q.castling & CR_BQ) {
                    // Still in cr_bq = 1! (Includes Ng8-f6+ if wN moved — wait: check if wN moved!)
                    if (q.pieces(WHITE, KNIGHT) != bb_sq(G8)) {
                        // Ng8-f6+ checks Ke8: any legal quiet reply (Ke8-d8) forfeits CR_BQ -> since p is in HUB_G8(r_02),
                        // both Ng8-f6+ AND its Ke8-d8 reply are directly in Reach(r_02)! Already covered by unr_pre == 0!
                        continue;
                    }
                    if (pre_vis.insert(q.state_key()).second) {
                        n_pre++;
                        if (!check_in_hub(q)) unr_pre++;
                        nxt.push_back(q);
                    }
                } else {
                    // Transition cr_bq: 1 -> 0 (either O-O-O or Ra8/Ke8 forfeit)!
                    assert(q.pieces(WHITE, KNIGHT) == bb_sq(G8));
                    if (p.is_castling(m)) {
                        n_ooo++;
                        if (!check_in_hub(q)) unr_ooo++;
                    } else {
                        n_forf++;
                        if (!check_in_hub(q)) unr_forf++;
                    }
                }
            }
        }
        if (!nxt.empty()) pre_d++;
        cur.swap(nxt);
    }
    assert(n_ooo > 0 && unr_pre == 0 && unr_ooo == 0 && unr_forf == 0);
    cout << "TAG12_MOBILE_BRIDGE idx=" << row.idx << " -> root02=" << root02.idx
         << " (a6=" << (int)has_a6 << " a3=" << (int)has_a3 << ") | pre_states=" << n_pre
         << " pre_d=" << pre_d << " | unr_pre=" << unr_pre << " | ooo_exits=" << n_ooo
         << " (unr=" << unr_ooo << ") | forf_exits=" << n_forf << " (unr=" << unr_forf
         << ") | 4-ply bridge PASS => EFF_ECC <= 4 + eff_ecc(root02) << 149!\n" << flush;
}

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
    assert(in.good());
    vector<Row> rows; Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);
    assert(rows.size() == 36);

    cout << "=== PART A: FULL EXACT BFS (PRE + O-O-O + POST) FOR FROZEN-wN tag=12 (idx=24..27) ===\n" << flush;
    #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
    for (int i = 24; i <= 27; i++) {
        run_frozen_tag12(rows[i]);
    }

    cout << "=== PART B: EXACT PRE-BFS + 100% O-O-O/FORFEIT INCLUSION + 4-PLY BRIDGE FOR MOBILE-wN tag=12 (idx=20..23) ===\n" << flush;
    int map02[4] = {4, 6, 14, 16};
    #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
    for (int k = 0; k < 4; k++) {
        run_mobile_tag12_bridge(rows[20 + k], rows[map02[k]]);
    }
    cout << "ALL 8/8 tag=12 BOARDS (idx=20..27) PASSED 100% CLEAN WITH FULL QUIET O-O-O CLOSURE!\n";
    return 0;
}
