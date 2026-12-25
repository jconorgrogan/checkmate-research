#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

struct Row { int idx, row_i, old_clk; string tag, bfen; };

static string pos_str_key(const Position &p) {
    return p.board_fen() + (p.turn == WHITE ? " w " : " b ") + to_string((int)p.castling);
}

static vector<string> clean_next_keys(const Position &p, uint8_t req_cr, bool filter_wn_g8,
                                      long long &ke1_leaves, long long &bad_ke1_leaves) {
    vector<string> res;
    for (Move m : p.legal_moves()) {
        if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN) continue;
        Position q = p.push(m);
        if ((q.castling & req_cr) != req_cr) continue;
        if (filter_wn_g8 && q.pieces(WHITE, KNIGHT) != bb_sq(G8)) continue;
        if (q.in_check(WHITE)) {
            ke1_leaves++;
            // Verify ZERO quiet req_cr-preserving White replies exist!
            int replies = 0;
            for (Move rm : q.legal_moves()) {
                if (q.is_capture(rm) || q.piece_type_at(rm.from) == PAWN) continue;
                Position r = q.push(rm);
                if ((r.castling & req_cr) != req_cr) continue;
                replies++;
            }
            if (replies > 0) bad_ke1_leaves++;
            continue;
        }
        res.push_back(pos_str_key(q));
    }
    sort(res.begin(), res.end());
    res.erase(unique(res.begin(), res.end()), res.end());
    return res;
}

// =========================================================================
// BREAK-TEST A: 1-to-1 differential fuzzer for audit_bc36_a3_1_fixed.cpp
// Tests ALL 5 `a3=1` mobile-wN boards: idx = 14, 15, 16, 17, 19
// =========================================================================
void breaktest_a3_1(const Row &row) {
    Position p0 = Position::from_fen(row.bfen + " b K - 0 1");
    bool has_a6 = (p0.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;
    bool has_a3 = (p0.pieces(WHITE, PAWN) & bb_sq(A3)) != 0;
    assert(has_a3);

    uint64_t wP = p0.pieces(WHITE, PAWN), bP = p0.pieces(BLACK, PAWN);
    uint64_t fixed_occ = wP | bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1)
                       | p0.pieces(WHITE, ROOK) | bb_sq(A1) | bb_sq(F8);
    uint64_t v_corner = bb_sq(G8) | bb_sq(H8) | bb_sq(H7);
    uint64_t v_all = ~fixed_occ;
    uint64_t v_slider = v_all & ~bb_sq(G1);

    uint64_t fixed_w_atk = king_attacks(E1) | bb_sq(G1);
    for (int s = 0; s < 64; s++) if (wP & bb_sq(s)) fixed_w_atk |= pawn_attacks(WHITE, s);

    uint64_t vk_mask = bb_sq(E8);
    { queue<int> q; q.push(E8); while (!q.empty()) { int u = q.front(); q.pop();
      uint64_t d = king_attacks(u) & v_slider & ~fixed_w_atk & ~vk_mask;
      while (d) { int v = std::countr_zero(d); d &= d - 1; vk_mask |= bb_sq(v); q.push(v); } } }

    uint64_t vn_mask = bb_sq(G8);
    { queue<int> q; q.push(G8); while (!q.empty()) { int u = q.front(); q.pop();
      uint64_t d = knight_attacks(u) & v_all & ~vn_mask;
      while (d) { int v = std::countr_zero(d); d &= d - 1; vn_mask |= bb_sq(v); q.push(v); } } }

    uint64_t vb_mask = bb_sq(C8);
    { queue<int> q; q.push(C8); while (!q.empty()) { int u = q.front(); q.pop();
      uint64_t d = bishop_attacks(u, fixed_occ) & v_slider & ~vb_mask;
      while (d) { int v = std::countr_zero(d); d &= d - 1; vb_mask |= bb_sq(v); q.push(v); } } }

    uint64_t vbr_mask = v_slider & ~(v_corner | bb_sq(D1) | bb_sq(B1));

    auto w_in_check = [&](int bQ, int bB, int bR, uint64_t occ) -> bool {
        if (rook_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bR))) return true;
        if (bishop_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bB))) return true;
        return false;
    };
    auto b_in_check = [&](int wQ, int wN, int bK, uint64_t occ) -> bool {
        if (knight_attacks(wN) & bb_sq(bK)) return true;
        if (queen_attacks(bK, occ) & bb_sq(wQ)) return true;
        return false;
    };

    // Replicate EXACTLY the move generator of audit_bc36_a3_1_fixed.cpp
    auto model_next_keys = [&](const Position &p) -> vector<string> {
        int wQ = std::countr_zero(p.pieces(WHITE, QUEEN));
        int bQ = std::countr_zero(p.pieces(BLACK, QUEEN));
        int bK = std::countr_zero(p.pieces(BLACK, KING));
        int wN = std::countr_zero(p.pieces(WHITE, KNIGHT));
        uint64_t bbs = p.pieces(BLACK, BISHOP) ^ bb_sq(F8);
        int bB = std::countr_zero(bbs);
        uint64_t brs = p.pieces(BLACK, ROOK);
        uint64_t brh_bb = brs & v_corner;
        assert(std::popcount(brh_bb) == 1);
        int bRh = std::countr_zero(brh_bb);
        int bR = std::countr_zero(brs ^ bb_sq(bRh));
        assert(v_slider & bb_sq(wQ));
        assert((v_slider & ~bb_sq(D1)) & bb_sq(bQ));
        assert(vbr_mask & bb_sq(bR));
        assert(vk_mask & bb_sq(bK));
        assert(vn_mask & bb_sq(wN));
        assert(vb_mask & bb_sq(bB));

        uint64_t occ = fixed_occ | bb_sq(wQ) | bb_sq(bQ) | bb_sq(bR) | bb_sq(bK)
                     | bb_sq(wN) | bb_sq(bB) | bb_sq(bRh);
        assert(occ == p.occ_all);
        uint64_t empty = ~occ;
        vector<string> res;
        auto push_m = [&](int from, int to) {
            Move m{uint8_t(from), uint8_t(to), NONE};
            Position np = p.push(m);
            res.push_back(pos_str_key(np));
        };
        if (p.turn == WHITE) {
            { uint64_t dst = queen_attacks(wQ, occ) & empty & v_slider, base = occ ^ bb_sq(wQ);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!w_in_check(bQ, bB, bR, base | bb_sq(to))) push_m(wQ, to); } }
            { uint64_t dst = knight_attacks(wN) & empty & vn_mask, base = occ ^ bb_sq(wN);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!w_in_check(bQ, bB, bR, base | bb_sq(to))) push_m(wN, to); } }
        } else {
            { uint64_t dst = rook_attacks(bRh, occ) & empty & v_corner, base = occ ^ bb_sq(bRh);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!b_in_check(wQ, wN, bK, base | bb_sq(to))) push_m(bRh, to); } }
            { uint64_t dst = queen_attacks(bQ, occ) & empty & v_slider & ~bb_sq(D1), base = occ ^ bb_sq(bQ);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!b_in_check(wQ, wN, bK, base | bb_sq(to))) push_m(bQ, to); } }
            { uint64_t dst = rook_attacks(bR, occ) & empty & vbr_mask, base = occ ^ bb_sq(bR);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!b_in_check(wQ, wN, bK, base | bb_sq(to))) push_m(bR, to); } }
            { uint64_t dst = bishop_attacks(bB, occ) & empty & vb_mask, base = occ ^ bb_sq(bB);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!b_in_check(wQ, wN, bK, base | bb_sq(to))) push_m(bB, to); } }
            { uint64_t dst = king_attacks(bK) & empty & vk_mask, base = occ ^ bb_sq(bK);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!b_in_check(wQ, wN, to, base | bb_sq(to))) push_m(bK, to); } }
        }
        sort(res.begin(), res.end());
        res.erase(unique(res.begin(), res.end()), res.end());
        return res;
    };

    // Explore 1) exact BFS up to 5000 states + 2) 1500 deep random walks of 60 plies (hunting B1, G1, H7, H8, G8, checks)
    unordered_set<StateKey, StateKeyHash> checked;
    long long ke1_leaves = 0, bad_ke1 = 0;
    int hit_wq_b1 = 0, hit_bq_b1 = 0, hit_bb_b1 = 0, hit_wn_b1 = 0, hit_wn_g1 = 0;
    int hit_wn_off_g8 = 0, hit_brh_g8 = 0, hit_h7_other = 0, hit_h8_other = 0, hit_bk_chk = 0;

    auto audit_state = [&](const Position &p) {
        if (!checked.insert(p.state_key()).second) return;
        auto gt = clean_next_keys(p, CR_WK, false, ke1_leaves, bad_ke1);
        auto md = model_next_keys(p);
        if (gt != md) {
            cerr << "MISMATCH on a3=1 idx=" << row.idx << " FEN=" << pos_str_key(p)
                 << " gt=" << gt.size() << " md=" << md.size() << "\n";
            exit(1);
        }
        if (p.pieces(WHITE, QUEEN) & bb_sq(B1)) hit_wq_b1++;
        if (p.pieces(BLACK, QUEEN) & bb_sq(B1)) hit_bq_b1++;
        if (p.pieces(BLACK, BISHOP) & bb_sq(B1)) hit_bb_b1++;
        if (p.pieces(WHITE, KNIGHT) & bb_sq(B1)) hit_wn_b1++;
        if (p.pieces(WHITE, KNIGHT) & bb_sq(G1)) hit_wn_g1++;
        if (!(p.pieces(WHITE, KNIGHT) & bb_sq(G8))) hit_wn_off_g8++;
        if (p.pieces(BLACK, ROOK) & bb_sq(G8)) hit_brh_g8++;
        if ((p.pieces(WHITE, QUEEN) | p.pieces(BLACK, QUEEN) | p.pieces(BLACK, BISHOP) | p.pieces(BLACK, KING)) & bb_sq(H7)) hit_h7_other++;
        if ((p.pieces(WHITE, QUEEN) | p.pieces(BLACK, QUEEN) | p.pieces(BLACK, BISHOP) | p.pieces(BLACK, KING)) & bb_sq(H8)) hit_h8_other++;
        if (p.in_check(BLACK)) hit_bk_chk++;
    };

    // Phase 1: BFS 5000 states
    vector<Position> q = {p0};
    audit_state(p0);
    for (size_t qi = 0; qi < q.size() && checked.size() < 5000; qi++) {
        Position p = q[qi];
        for (Move m : p.legal_moves()) {
            if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN) continue;
            Position np = p.push(m);
            if (np.castling != CR_WK || np.in_check(WHITE)) continue;
            if (!checked.count(np.state_key())) {
                audit_state(np);
                if (q.size() < 5000) q.push_back(np);
            }
        }
    }

    // Phase 2: 2000 random walks of 60 plies starting from p0 (biasing towards wN moves, B1, corner!)
    mt19937_64 rng(1234567 + row.idx);
    for (int w = 0; w < 2000; w++) {
        Position p = q[rng() % q.size()];
        for (int step = 0; step < 60; step++) {
            vector<Position> cands;
            for (Move m : p.legal_moves()) {
                if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN) continue;
                Position np = p.push(m);
                if (np.castling != CR_WK || np.in_check(WHITE)) continue;
                cands.push_back(np);
            }
            if (cands.empty()) break;
            p = cands[rng() % cands.size()];
            audit_state(p);
        }
    }
    assert(bad_ke1 == 0);
    cout << "[BREAK-TEST A] a3=1 idx=" << row.idx << " (a6=" << (int)has_a6 << ") checked=" << checked.size()
         << " MISMATCH=0 ke1_leaves=" << ke1_leaves << " (bad=" << bad_ke1 << ")"
         << " | hits: wQ@b1=" << hit_wq_b1 << " bQ@b1=" << hit_bq_b1 << " bB@b1=" << hit_bb_b1
         << " wN@b1=" << hit_wn_b1 << " wN@g1=" << hit_wn_g1 << " wN!=g8=" << hit_wn_off_g8
         << " bRh@g8=" << hit_brh_g8 << " h7=" << hit_h7_other << " h8=" << hit_h8_other
         << " bK_chk=" << hit_bk_chk << "\n" << flush;
}

// =========================================================================
// BREAK-TEST B1: 1-to-1 differential fuzzer for audit_bc36_tag12_ooo.cpp Part A (idx=24..27)
// =========================================================================
void breaktest_tag12_frozen(const Row &row) {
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
      uint64_t d = king_attacks(u) & v_other & ~fixed_w_atk & ~vk_mask;
      while (d) { int v = std::countr_zero(d); d &= d - 1; vk_mask |= bb_sq(v); q.push(v); } } }
    uint64_t vb_mask = bb_sq(C8);
    { queue<int> q; q.push(C8); while (!q.empty()) { int u = q.front(); q.pop();
      uint64_t d = bishop_attacks(u, fixed_occ) & v_other & ~vb_mask;
      while (d) { int v = std::countr_zero(d); d &= d - 1; vb_mask |= bb_sq(v); q.push(v); } } }
    uint64_t vbr_mask = v_other & ~(bb_sq(H7) | bb_sq(D1) | (has_a3 ? bb_sq(B1) : 0ULL));

    auto w_in_check = [&](int bQ, int bB, int bR, uint64_t occ) -> bool {
        if (rook_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bR))) return true;
        if (bishop_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bB))) return true;
        return false;
    };
    auto b_in_check = [&](int wQ, int bK, uint64_t occ) -> bool {
        return (queen_attacks(bK, occ) & bb_sq(wQ)) != 0;
    };

    auto model_next_keys = [&](const Position &p) -> vector<string> {
        bool cr_bq = (p.castling & CR_BQ) != 0;
        int wQ = std::countr_zero(p.pieces(WHITE, QUEEN));
        int bQ = std::countr_zero(p.pieces(BLACK, QUEEN));
        int bK = std::countr_zero(p.pieces(BLACK, KING));
        uint64_t bbs = p.pieces(BLACK, BISHOP) ^ bb_sq(F8);
        int bB = std::countr_zero(bbs);
        uint64_t brs = p.pieces(BLACK, ROOK);
        int bRh = (brs & bb_sq(H8)) ? H8 : H7;
        assert(brs & bb_sq(bRh));
        int bR = std::countr_zero(brs ^ bb_sq(bRh));
        assert(v_other & bb_sq(wQ));
        assert((v_other & ~bb_sq(D1)) & bb_sq(bQ));
        assert(vbr_mask & bb_sq(bR));
        assert(vk_mask & bb_sq(bK));
        assert(vb_mask & bb_sq(bB));

        uint64_t occ = fixed_occ | bb_sq(wQ) | bb_sq(bQ) | bb_sq(bR) | bb_sq(bK) | bb_sq(bB) | bb_sq(bRh);
        assert(occ == p.occ_all);
        uint64_t empty = ~occ;
        vector<string> res;
        auto push_m = [&](int from, int to) {
            Move m{uint8_t(from), uint8_t(to), NONE};
            res.push_back(pos_str_key(p.push(m)));
        };
        if (p.turn == WHITE) {
            uint64_t dst = queen_attacks(wQ, occ) & empty & v_other, base = occ ^ bb_sq(wQ);
            while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!w_in_check(bQ, bB, bR, base | bb_sq(to))) push_m(wQ, to); }
        } else {
            int to_h = (bRh == H8) ? H7 : H8;
            if ((empty & bb_sq(to_h)) && !b_in_check(wQ, bK, (occ ^ bb_sq(bRh)) | bb_sq(to_h))) push_m(bRh, to_h);
            { uint64_t dst = queen_attacks(bQ, occ) & empty & v_other & ~bb_sq(D1), base = occ ^ bb_sq(bQ);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!b_in_check(wQ, bK, base | bb_sq(to))) push_m(bQ, to); } }
            { uint64_t dst = bishop_attacks(bB, occ) & empty & vb_mask, base = occ ^ bb_sq(bB);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!b_in_check(wQ, bK, base | bb_sq(to))) push_m(bB, to); } }
            { uint64_t dst = rook_attacks(bR, occ) & empty & vbr_mask, base = occ ^ bb_sq(bR);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!b_in_check(wQ, bK, base | bb_sq(to))) push_m(bR, to); } }
            { uint64_t dst = king_attacks(bK) & empty & vk_mask, base = occ ^ bb_sq(bK);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1;
                if (!b_in_check(wQ, to, base | bb_sq(to))) push_m(bK, to); } }
            if (cr_bq) {
                uint64_t path_empty = bb_sq(B8) | bb_sq(C8) | bb_sq(D8);
                if ((occ & path_empty) == 0 && (queen_attacks(wQ, occ) & (bb_sq(E8) | bb_sq(D8) | bb_sq(C8))) == 0)
                    push_m(E8, C8);
            }
        }
        sort(res.begin(), res.end());
        res.erase(unique(res.begin(), res.end()), res.end());
        return res;
    };

    unordered_set<StateKey, StateKeyHash> checked;
    long long ke1_leaves = 0, bad_ke1 = 0;
    int cnt_cr1 = 0, cnt_cr0 = 0, cnt_ooo = 0, cnt_b1 = 0, cnt_h7 = 0;

    auto audit_state = [&](const Position &p) {
        if (!checked.insert(p.state_key()).second) return;
        auto gt = clean_next_keys(p, CR_WK, false, ke1_leaves, bad_ke1);
        auto md = model_next_keys(p);
        if (gt != md) {
            cerr << "MISMATCH on tag12 frozen idx=" << row.idx << " FEN=" << pos_str_key(p)
                 << " gt=" << gt.size() << " md=" << md.size() << "\n";
            exit(1);
        }
        if (p.castling & CR_BQ) cnt_cr1++; else cnt_cr0++;
        if ((p.pieces(WHITE, QUEEN) | p.pieces(BLACK, QUEEN) | p.pieces(BLACK, BISHOP)) & bb_sq(B1)) cnt_b1++;
        if ((p.pieces(WHITE, QUEEN) | p.pieces(BLACK, QUEEN) | p.pieces(BLACK, BISHOP) | p.pieces(BLACK, KING)) & bb_sq(H7)) cnt_h7++;
    };

    // BFS 6000 states (crosses O-O-O at d=7!) + 1500 random walks of 40 plies
    vector<Position> q = {p0};
    audit_state(p0);
    for (size_t qi = 0; qi < q.size() && checked.size() < 6000; qi++) {
        Position p = q[qi];
        for (Move m : p.legal_moves()) {
            if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN) continue;
            Position np = p.push(m);
            if (!(np.castling & CR_WK) || np.in_check(WHITE)) continue;
            if (p.is_castling(m)) cnt_ooo++;
            if (!checked.count(np.state_key())) {
                audit_state(np);
                if (q.size() < 6000) q.push_back(np);
            }
        }
    }
    mt19937_64 rng(7654321 + row.idx);
    for (int w = 0; w < 1500; w++) {
        Position p = q[rng() % q.size()];
        for (int step = 0; step < 40; step++) {
            vector<Position> cands;
            for (Move m : p.legal_moves()) {
                if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN) continue;
                Position np = p.push(m);
                if (!(np.castling & CR_WK) || np.in_check(WHITE)) continue;
                if (p.is_castling(m)) cnt_ooo++;
                cands.push_back(np);
            }
            if (cands.empty()) break;
            p = cands[rng() % cands.size()];
            audit_state(p);
        }
    }
    assert(bad_ke1 == 0 && cnt_ooo > 0);
    cout << "[BREAK-TEST B1] tag12 frozen idx=" << row.idx << " (a6=" << (int)has_a6 << " a3=" << (int)has_a3
         << ") checked=" << checked.size() << " (cr1=" << cnt_cr1 << " cr0=" << cnt_cr0 << " ooo_seen=" << cnt_ooo
         << " b1=" << cnt_b1 << " h7=" << cnt_h7 << ") MISMATCH=0 ke1_leaves=" << ke1_leaves << " (bad=" << bad_ke1 << ")\n" << flush;
}

// =========================================================================
// BREAK-TEST B2: Exhaustive cr_bq=1 + Ng8-f6+ + HUB_G8 soundness check for idx=20..23
// =========================================================================
void breaktest_tag12_mobile(const Row &row, const Row &root02) {
    Position p0 = Position::from_fen(row.bfen + " b Kq - 0 1");
    unordered_set<StateKey, StateKeyHash> pre_vis;
    pre_vis.insert(p0.state_key());
    vector<Position> q = {p0};

    long long wn_moves = 0, wn_non_f6 = 0, wn_no_chk = 0, wn_cr1_reply = 0, wn_cr0_reply = 0;
    long long ke1_leaves = 0, bad_ke1 = 0;
    for (size_t qi = 0; qi < q.size(); qi++) {
        Position p = q[qi];
        for (Move m : p.legal_moves()) {
            if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN) continue;
            Position np = p.push(m);
            if (!(np.castling & CR_WK)) continue;
            if (np.in_check(WHITE)) {
                ke1_leaves++;
                for (Move rm : np.legal_moves()) {
                    if (np.is_capture(rm) || np.piece_type_at(rm.from) == PAWN) continue;
                    Position r = np.push(rm);
                    if (r.castling & CR_WK) bad_ke1++;
                }
                continue;
            }
            if (np.castling & CR_BQ) {
                if (np.pieces(WHITE, KNIGHT) != bb_sq(G8)) {
                    wn_moves++;
                    if (m.from != G8 || m.to != F6) wn_non_f6++;
                    if (!np.in_check(BLACK)) wn_no_chk++;
                    // Exhaustively check EVERY legal quiet CR_WK-preserving Black reply to Ng8-f6+!
                    for (Move rm : np.legal_moves()) {
                        if (np.is_capture(rm) || np.piece_type_at(rm.from) == PAWN) continue;
                        Position r = np.push(rm);
                        if (!(r.castling & CR_WK)) continue;
                        if (r.castling & CR_BQ) wn_cr1_reply++;
                        else wn_cr0_reply++;
                    }
                    continue;
                }
                if (pre_vis.insert(np.state_key()).second) q.push_back(np);
            }
        }
    }
    assert(wn_moves > 0 && wn_non_f6 == 0 && wn_no_chk == 0 && wn_cr1_reply == 0 && bad_ke1 == 0);

    // Also verify HUB_G8 move generator (wN == G8, cr_bq == 0) has ZERO spurious illegal moves vs clean_chess.hpp!
    Position r0 = Position::from_fen(root02.bfen + " b K - 0 1");
    bool has_a3 = (r0.pieces(WHITE, PAWN) & bb_sq(A3)) != 0;
    uint64_t wP = r0.pieces(WHITE, PAWN), bP = r0.pieces(BLACK, PAWN);
    uint64_t fixed_occ = wP | bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1)
                       | r0.pieces(WHITE, ROOK) | bb_sq(G8) | bb_sq(A1) | bb_sq(F8);
    uint64_t v_other = (~fixed_occ) & ~(bb_sq(G1) | bb_sq(H8));
    uint64_t fixed_w_atk = knight_attacks(G8) | king_attacks(E1) | bb_sq(G1);
    for (int s = 0; s < 64; s++) if (wP & bb_sq(s)) fixed_w_atk |= pawn_attacks(WHITE, s);
    uint64_t vk_mask = bb_sq(E8);
    { queue<int> qq; qq.push(E8); while (!qq.empty()) { int u = qq.front(); qq.pop();
      uint64_t d = king_attacks(u) & v_other & ~fixed_w_atk & ~vk_mask;
      while (d) { int v = std::countr_zero(d); d &= d - 1; vk_mask |= bb_sq(v); qq.push(v); } } }
    uint64_t vb_mask = bb_sq(C8);
    { queue<int> qq; qq.push(C8); while (!qq.empty()) { int u = qq.front(); qq.pop();
      uint64_t d = bishop_attacks(u, fixed_occ) & v_other & ~vb_mask;
      while (d) { int v = std::countr_zero(d); d &= d - 1; vb_mask |= bb_sq(v); qq.push(v); } } }
    uint64_t vbr_mask = v_other & ~(bb_sq(H7) | bb_sq(D1) | (has_a3 ? bb_sq(B1) : 0ULL));

    unordered_set<StateKey, StateKeyHash> hchk;
    vector<Position> hq = {r0};
    hchk.insert(r0.state_key());
    long long h_ke1 = 0, h_bad = 0;
    auto check_hub_state = [&](const Position &p) {
        auto gt = clean_next_keys(p, CR_WK, true, h_ke1, h_bad);
        int wQ = std::countr_zero(p.pieces(WHITE, QUEEN));
        int bQ = std::countr_zero(p.pieces(BLACK, QUEEN));
        int bK = std::countr_zero(p.pieces(BLACK, KING));
        int bB = std::countr_zero(p.pieces(BLACK, BISHOP) ^ bb_sq(F8));
        uint64_t brs = p.pieces(BLACK, ROOK);
        int bRh = (brs & bb_sq(H8)) ? H8 : H7;
        int bR = std::countr_zero(brs ^ bb_sq(bRh));
        uint64_t occ = p.occ_all, empty = ~occ;
        auto wchk = [&](uint64_t o) { return (rook_attacks(E1, o) & (bb_sq(bQ) | bb_sq(bR))) || (bishop_attacks(E1, o) & (bb_sq(bQ) | bb_sq(bB))); };
        auto bchk = [&](int nk, uint64_t o) { return (queen_attacks(nk, o) & bb_sq(wQ)) != 0; };
        vector<string> md;
        auto pm = [&](int f, int t) { md.push_back(pos_str_key(p.push(Move{uint8_t(f), uint8_t(t), NONE}))); };
        if (p.turn == WHITE) {
            uint64_t dst = queen_attacks(wQ, occ) & empty & v_other, base = occ ^ bb_sq(wQ);
            while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; if (!wchk(base | bb_sq(to))) pm(wQ, to); }
        } else {
            int th = (bRh == H8) ? H7 : H8;
            if ((empty & bb_sq(th)) && !bchk(bK, (occ ^ bb_sq(bRh)) | bb_sq(th))) pm(bRh, th);
            { uint64_t dst = queen_attacks(bQ, occ) & empty & v_other & ~bb_sq(D1), base = occ ^ bb_sq(bQ);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; if (!bchk(bK, base | bb_sq(to))) pm(bQ, to); } }
            { uint64_t dst = bishop_attacks(bB, occ) & empty & vb_mask, base = occ ^ bb_sq(bB);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; if (!bchk(bK, base | bb_sq(to))) pm(bB, to); } }
            { uint64_t dst = rook_attacks(bR, occ) & empty & vbr_mask, base = occ ^ bb_sq(bR);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; if (!bchk(bK, base | bb_sq(to))) pm(bR, to); } }
            { uint64_t dst = king_attacks(bK) & empty & vk_mask, base = occ ^ bb_sq(bK);
              while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; if (!bchk(to, base | bb_sq(to))) pm(bK, to); } }
        }
        sort(md.begin(), md.end()); md.erase(unique(md.begin(), md.end()), md.end());
        if (gt != md) {
            cerr << "HUB_G8 MISMATCH on idx=" << row.idx << " FEN=" << pos_str_key(p) << " gt=" << gt.size() << " md=" << md.size() << "\n";
            exit(1);
        }
    };
    check_hub_state(r0);
    for (size_t qi = 0; qi < hq.size() && hq.size() < 4000; qi++) {
        Position p = hq[qi];
        for (Move m : p.legal_moves()) {
            if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN) continue;
            Position np = p.push(m);
            if (np.castling != CR_WK || np.in_check(WHITE) || np.pieces(WHITE, KNIGHT) != bb_sq(G8)) continue;
            if (hchk.insert(np.state_key()).second) {
                check_hub_state(np);
                if (hq.size() < 4000) hq.push_back(np);
            }
        }
    }
    mt19937_64 rng(99999 + row.idx);
    for (int w = 0; w < 500; w++) {
        Position p = hq[rng() % hq.size()];
        for (int s = 0; s < 30; s++) {
            vector<Position> cands;
            for (Move m : p.legal_moves()) {
                if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN) continue;
                Position np = p.push(m);
                if (np.castling != CR_WK || np.in_check(WHITE) || np.pieces(WHITE, KNIGHT) != bb_sq(G8)) continue;
                cands.push_back(np);
            }
            if (cands.empty()) break;
            p = cands[rng() % cands.size()];
            if (hchk.insert(p.state_key()).second) check_hub_state(p);
        }
    }
    assert(h_bad == 0);
    cout << "[BREAK-TEST B2] tag12 mobile idx=" << row.idx << " -> root02=" << root02.idx
         << " | pre_states=" << pre_vis.size() << " wn_moves=" << wn_moves
         << " (non_f6=" << wn_non_f6 << " no_chk=" << wn_no_chk << " cr1_reply=" << wn_cr1_reply
         << " cr0_reply=" << wn_cr0_reply << ") | HUB_G8_fuzzed=" << hchk.size() << " MISMATCH=0\n" << flush;
}

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
    assert(in.good());
    vector<Row> rows; Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);
    assert(rows.size() == 36);

    cout << "=== BREAK-TEST A: ALL 5 `a3=1` MOBILE-wN BOARDS (1-to-1 clean_chess.hpp) ===\n" << flush;
    for (int idx : {14, 15, 16, 17, 19}) breaktest_a3_1(rows[idx]);

    cout << "=== BREAK-TEST B1: ALL 4 FROZEN-wN `tag=12` BOARDS (1-to-1 clean_chess.hpp) ===\n" << flush;
    for (int idx : {24, 25, 26, 27}) breaktest_tag12_frozen(rows[idx]);

    cout << "=== BREAK-TEST B2: ALL 4 MOBILE-wN `tag=12` BOARDS (Ng8-f6+ & HUB_G8) ===\n" << flush;
    int map02[4] = {4, 6, 14, 16};
    for (int k = 0; k < 4; k++) breaktest_tag12_mobile(rows[20 + k], rows[map02[k]]);

    cout << "ALL BREAK-TESTS A, B1, B2 PASSED 100.000% (ZERO MISMATCHES)!\n";
    return 0;
}
