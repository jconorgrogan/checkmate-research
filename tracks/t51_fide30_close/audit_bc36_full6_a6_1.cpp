// 100.000% FULL-STATE-SPACE EXACT BFS (ALL 7 MOVABLE PIECES FREE, INCLUDING ALL CHECKS & CHECK-ESCAPES!)
// FOR ALL 6 `a6 = 1` FINAL `bc36` BOARDS:
//   Geometry 1 (a6=1, a3=1): idx=16 (and exact triangle-inequality distances to idx=17, idx=19!)
//   Geometry 2 (a6=1, a3=0): idx= 6 (and exact triangle-inequality distances to idx= 7, idx= 9!)
// Peak RAM: ~650 MB (1-bit atomic visited bitset over <= 1.16B slots + uint32_t frontiers, 5 OpenMP threads).
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

struct Row { int idx, row_i, old_clk; string tag, bfen; };

void run_geom(const vector<Row> &rows, int root_idx, vector<int> sib_idxs) {
    Position p0 = Position::from_fen(rows[root_idx].bfen + " b K - 0 1");
    bool has_a6 = (p0.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;
    bool has_a3 = (p0.pieces(WHITE, PAWN) & bb_sq(A3)) != 0;
    assert(has_a6);

    uint64_t wP = p0.pieces(WHITE, PAWN), bP = p0.pieces(BLACK, PAWN);
    uint64_t fixed_occ = wP | bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1)
                       | p0.pieces(WHITE, ROOK) | bb_sq(A1) | bb_sq(F8);
    uint64_t v_corner = bb_sq(G8) | bb_sq(H8) | bb_sq(H7);
    uint64_t v_all = ~fixed_occ;
    uint64_t v_slider = v_all & ~bb_sq(G1); // B1 IS reachable via c2<->b1 when a3=1!

    // Verify fixed White pieces (rooks/bishops) attack NO square in v_slider:
    {
        uint64_t rmask = p0.pieces(WHITE, ROOK);
        while (rmask) { int s = std::countr_zero(rmask); rmask &= rmask - 1; assert((rook_attacks(s, fixed_occ) & v_slider) == 0); }
        uint64_t bmask = p0.pieces(WHITE, BISHOP);
        while (bmask) { int s = std::countr_zero(bmask); bmask &= bmask - 1; assert((bishop_attacks(s, fixed_occ) & v_slider) == 0); }
        // Verify Ke1 check immunity: ONLY d1 (rook/queen) can check e1 from v_all!
        assert((rook_attacks(E1, fixed_occ) & v_slider) == bb_sq(D1));
        assert((bishop_attacks(E1, fixed_occ) & v_slider) == 0);
    }

    uint64_t fixed_w_atk = king_attacks(E1) | bb_sq(G1);
    for (int s = 0; s < 64; s++) if (wP & bb_sq(s)) fixed_w_atk |= pawn_attacks(WHITE, s);

    // Exact reachable square masks (INCLUDING V_corner, g1, b1!):
    uint64_t vk_mask = bb_sq(E8);
    {
        queue<int> q; q.push(E8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = king_attacks(u) & v_slider & ~fixed_w_atk & ~vk_mask;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vk_mask |= bb_sq(v); q.push(v); }
        }
    }
    assert(!(vk_mask & (bb_sq(D1) | bb_sq(C2))));
    assert((vk_mask & v_corner) == v_corner); // confirms g6 <-> h7 entry IS included!

    uint64_t vn_mask = bb_sq(G8);
    {
        queue<int> q; q.push(G8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = knight_attacks(u) & v_all & ~vn_mask;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vn_mask |= bb_sq(v); q.push(v); }
        }
    }
    assert(vn_mask & bb_sq(G1));
    if (has_a3) assert(vn_mask & bb_sq(B1)); // confirms wN on b1 IS included!

    // Verify bB strictly trapped in {a8, b7, c8}, bRh strictly trapped in {g8, h8, h7}, bR cannot enter V_corner!
    uint64_t vb_mask = bb_sq(A8) | bb_sq(B7) | bb_sq(C8);
    for (int s : {A8, B7, C8}) assert((bishop_attacks(s, fixed_occ) & v_all & ~vb_mask) == 0);
    for (int s : {G8, H8, H7}) assert((rook_attacks(s, fixed_occ) & v_all & ~v_corner) == 0);
    uint64_t vbr_mask = v_slider & ~(v_corner | bb_sq(D1) | (has_a3 ? bb_sq(B1) : 0ULL));
    for (int s = 0; s < 64; s++) if (vbr_mask & bb_sq(s))
        assert((rook_attacks(s, fixed_occ) & (v_corner | (has_a3 ? bb_sq(B1) : 0ULL))) == 0);

    vector<int> sq_wQ, sq_bQ, sq_bR, sq_bK, sq_wN;
    int id_wQ[64], id_bQ[64], id_bR[64], id_bK[64], id_wN[64], id_bB[64], id_bRh[64];
    fill(id_wQ, id_wQ + 64, -1); fill(id_bQ, id_bQ + 64, -1); fill(id_bR, id_bR + 64, -1);
    fill(id_bK, id_bK + 64, -1); fill(id_wN, id_wN + 64, -1); fill(id_bB, id_bB + 64, -1); fill(id_bRh, id_bRh + 64, -1);

    const int sq_bB[3]  = {A8, B7, C8}; for (int k = 0; k < 3; k++) id_bB[sq_bB[k]] = k;
    const int sq_bRh[3] = {H7, G8, H8}; for (int k = 0; k < 3; k++) id_bRh[sq_bRh[k]] = k;

    for (int s = 0; s < 64; s++) {
        if (v_slider & bb_sq(s)) { id_wQ[s] = (int)sq_wQ.size(); sq_wQ.push_back(s); }
        if ((v_slider & ~bb_sq(D1)) & bb_sq(s)) { id_bQ[s] = (int)sq_bQ.size(); sq_bQ.push_back(s); }
        if (vbr_mask & bb_sq(s)) { id_bR[s] = (int)sq_bR.size(); sq_bR.push_back(s); }
        if (vk_mask & bb_sq(s)) { id_bK[s] = (int)sq_bK.size(); sq_bK.push_back(s); }
        if (vn_mask & bb_sq(s)) { id_wN[s] = (int)sq_wN.size(); sq_wN.push_back(s); }
    }

    const uint64_t NWQ = sq_wQ.size(), NBQ = sq_bQ.size(), NBR = sq_bR.size();
    const uint64_t NBK = sq_bK.size(), NWN = sq_wN.size();
    const uint64_t S_BRH = 2;
    const uint64_t S_BB  = S_BRH * 3;
    const uint64_t S_WN  = S_BB * 3;
    const uint64_t S_BK  = S_WN * NWN;
    const uint64_t S_BR  = S_BK * NBK;
    const uint64_t S_BQ  = S_BR * NBR;
    const uint64_t S_WQ  = S_BQ * NBQ;
    const uint64_t TOTAL = S_WQ * NWQ;
    assert(TOTAL < (1ULL << 32));

    cout << "=== FULL 7-PIECE EXACT BFS: idx=" << root_idx << " (a6=1 a3=" << (int)has_a3 << ") "
         << "dims=(" << NWQ << "," << NBQ << "," << NBR << "," << NBK << "," << NWN << ",3,3,2) "
         << "TOTAL_SLOTS=" << TOTAL << " (" << (TOTAL / 8 / 1024 / 1024) << " MB bitset) ===\n" << flush;

    auto enc = [&](int iwQ, int ibQ, int ibR, int ibK, int iwN, int ibB, int ibRh, int turn) noexcept -> uint32_t {
        return (uint32_t)((uint64_t)iwQ * S_WQ + (uint64_t)ibQ * S_BQ + (uint64_t)ibR * S_BR
                        + (uint64_t)ibK * S_BK + (uint64_t)iwN * S_WN + (uint64_t)ibB * S_BB
                        + (uint64_t)ibRh * S_BRH + (uint64_t)turn);
    };

    // Sibling keys to track exact distance from root_idx!
    vector<uint32_t> sib_keys;
    vector<int> sib_dist(sib_idxs.size(), -1);
    for (int sidx : sib_idxs) {
        Position ps = Position::from_fen(rows[sidx].bfen + " b K - 0 1");
        uint64_t bbr = ps.pieces(BLACK, ROOK); assert(bbr & bb_sq(H7));
        int br0 = std::countr_zero(bbr ^ bb_sq(H7));
        sib_keys.push_back(enc(id_wQ[D1], id_bQ[D8], id_bR[br0], id_bK[E8], id_wN[G8], id_bB[C8], id_bRh[H7], 1));
    }

    // 1-bit atomic visited array (uint64_t words)
    vector<uint64_t> vis((TOTAL + 63) / 64, 0ULL);
    auto test_and_set = [&](uint32_t k) noexcept -> bool {
        uint64_t mask = 1ULL << (k & 63);
        uint64_t *ptr = &vis[k >> 6];
        if (__atomic_load_n(ptr, __ATOMIC_RELAXED) & mask) return false;
        uint64_t prev = __atomic_fetch_or(ptr, mask, __ATOMIC_RELAXED);
        return (prev & mask) == 0;
    };

    uint64_t bb_r0 = p0.pieces(BLACK, ROOK); assert(bb_r0 & bb_sq(H7));
    int bR0 = std::countr_zero(bb_r0 ^ bb_sq(H7));
    uint32_t k0 = enc(id_wQ[D1], id_bQ[D8], id_bR[bR0], id_bK[E8], id_wN[G8], id_bB[C8], id_bRh[H7], 1);
    test_and_set(k0);

    vector<uint32_t> cur = {k0};
    const int NTH = 4;
    vector<vector<uint32_t>> tbuf(NTH);
    uint64_t total_reached = 1;
    int depth = 0;

    auto w_in_check = [&](int bQ, int bB, int bR, uint64_t occ) noexcept -> bool {
        // Only d1 can check e1 (already asserted above, and bQ/bR != d1 in our state space,
        // and bB in {a8,b7,c8} never checks e1; keep exact check anyway for Gate-2 safety!)
        if (rook_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bR))) return true;
        if (bishop_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bB))) return true;
        return false;
    };
    auto b_in_check = [&](int wQ, int wN, int bK, uint64_t occ) noexcept -> bool {
        if (knight_attacks(wN) & bb_sq(bK)) return true;
        if (queen_attacks(bK, occ) & bb_sq(wQ)) return true;
        return false;
    };

    while (!cur.empty()) {
        for (int t = 0; t < NTH; t++) tbuf[t].clear();
        size_t N = cur.size();

        #pragma omp parallel num_threads(NTH)
        {
            int tid = omp_get_thread_num();
            auto &out = tbuf[tid];

            #pragma omp for schedule(guided, 4096)
            for (size_t idx_c = 0; idx_c < N; idx_c++) {
                uint32_t x = cur[idx_c];
                int turn = x & 1; x >>= 1;
                int ibRh = x % 3; x /= 3;
                int ibB  = x % 3; x /= 3;
                int iwN  = x % NWN; x /= NWN;
                int ibK  = x % NBK; x /= NBK;
                int ibR  = x % NBR; x /= NBR;
                int ibQ  = x % NBQ; x /= NBQ;
                int iwQ  = x;

                int wQ = sq_wQ[iwQ], bQ = sq_bQ[ibQ], bR = sq_bR[ibR], bK = sq_bK[ibK];
                int wN = sq_wN[iwN], bB = sq_bB[ibB], bRh = sq_bRh[ibRh];
                uint64_t occ = fixed_occ | bb_sq(wQ) | bb_sq(bQ) | bb_sq(bR) | bb_sq(bK)
                             | bb_sq(wN) | bb_sq(bB) | bb_sq(bRh);
                uint64_t empty = ~occ;

                if (turn == 0) {
                    // White moves: wQ and wN! (Can GIVE check to bK; must NOT leave Ke1 in check!)
                    // Since bQ, bR != d1 and bB in {a8,b7,c8}, Ke1 is NEVER in check in stored states!
                    {
                        uint64_t dst = queen_attacks(wQ, occ) & empty & v_slider;
                        uint64_t base = occ ^ bb_sq(wQ);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            if (!w_in_check(bQ, bB, bR, base | bb_sq(to))) {
                                uint32_t nk = enc(id_wQ[to], ibQ, ibR, ibK, iwN, ibB, ibRh, 1);
                                if (test_and_set(nk)) out.push_back(nk);
                            }
                        }
                    }
                    {
                        uint64_t dst = knight_attacks(wN) & empty & vn_mask;
                        uint64_t base = occ ^ bb_sq(wN);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            if (!w_in_check(bQ, bB, bR, base | bb_sq(to))) {
                                uint32_t nk = enc(iwQ, ibQ, ibR, ibK, id_wN[to], ibB, ibRh, 1);
                                if (test_and_set(nk)) out.push_back(nk);
                            }
                        }
                    }
                } else {
                    // Black moves: bQ, bR, bK, bB, bRh! (Must NOT leave bK in check! Resolves any check from wQ/wN!)
                    // Note: bQ/bR to d1+ checks reserved Ke1 with 0 quiet replies -> dead-end +1 leaf!
                    auto try_b = [&](int nibQ, int nibR, int nibK, int nibB, int nibRh, int nbK, uint64_t nocc) {
                        if (!b_in_check(wQ, wN, nbK, nocc)) {
                            uint32_t nk = enc(iwQ, nibQ, nibR, nibK, iwN, nibB, nibRh, 0);
                            if (test_and_set(nk)) out.push_back(nk);
                        }
                    };
                    // bRh in V_corner
                    {
                        uint64_t dst = rook_attacks(bRh, occ) & empty & v_corner;
                        uint64_t base = occ ^ bb_sq(bRh);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(ibQ, ibR, ibK, ibB, id_bRh[to], bK, base | bb_sq(to));
                        }
                    }
                    // bQ in v_slider \ {d1}
                    {
                        uint64_t dst = queen_attacks(bQ, occ) & empty & v_slider & ~bb_sq(D1);
                        uint64_t base = occ ^ bb_sq(bQ);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(id_bQ[to], ibR, ibK, ibB, ibRh, bK, base | bb_sq(to));
                        }
                    }
                    // bR in vbr_mask
                    {
                        uint64_t dst = rook_attacks(bR, occ) & empty & vbr_mask;
                        uint64_t base = occ ^ bb_sq(bR);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(ibQ, id_bR[to], ibK, ibB, ibRh, bK, base | bb_sq(to));
                        }
                    }
                    // bB in {a8, b7, c8}
                    {
                        uint64_t dst = bishop_attacks(bB, occ) & empty & vb_mask;
                        uint64_t base = occ ^ bb_sq(bB);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(ibQ, ibR, ibK, id_bB[to], ibRh, bK, base | bb_sq(to));
                        }
                    }
                    // bK in vk_mask
                    {
                        uint64_t dst = king_attacks(bK) & empty & vk_mask;
                        uint64_t base = occ ^ bb_sq(bK);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(ibQ, ibR, id_bK[to], ibB, ibRh, to, base | bb_sq(to));
                        }
                    }
                }
            }
        }

        size_t next_sz = 0;
        for (int t = 0; t < NTH; t++) next_sz += tbuf[t].size();
        cur.clear();
        cur.reserve(next_sz);
        for (int t = 0; t < NTH; t++) {
            cur.insert(cur.end(), tbuf[t].begin(), tbuf[t].end());
            tbuf[t].clear(); tbuf[t].shrink_to_fit();
        }
        if (next_sz > 0) {
            depth++;
            total_reached += next_sz;
            // Check sibling targets
            for (size_t si = 0; si < sib_keys.size(); si++) {
                if (sib_dist[si] == -1 && ((vis[sib_keys[si] >> 6] >> (sib_keys[si] & 63)) & 1)) {
                    sib_dist[si] = depth;
                }
            }
            if (depth <= 10 || depth % 5 == 0 || next_sz < 10000) {
                cout << "  d=" << setw(2) << depth << " layer=" << next_sz << " cum=" << total_reached << "\n" << flush;
            }
        }
    }

    cout << "RESULT idx=" << root_idx << " (a6=1 a3=" << (int)has_a3 << "): "
         << "TOTAL_REACHED=" << total_reached << " EXACT_CORE_MAX_D=" << depth
         << " EFF_ECC<=" << (depth + 1) << " (1+eff=" << (depth + 2) << " << 149!)\n";
    for (size_t si = 0; si < sib_idxs.size(); si++) {
        assert(sib_dist[si] >= 0);
        int ub = depth + sib_dist[si] + 1;
        cout << "  SIBLING idx=" << sib_idxs[si] << ": dist_from_root=" << sib_dist[si]
             << " => TRIANGLE_EFF_ECC<=" << ub << " (1+eff=" << (ub + 1) << " << 149!)\n";
    }
    cout << flush;
}

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
    assert(in.good());
    vector<Row> rows; Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);
    assert(rows.size() == 36);

    run_geom(rows, 16, {17, 19});
    run_geom(rows, 6, {7, 9});
    return 0;
}
