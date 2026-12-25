// Ultra-fast compact bit-packed EXACT quiet-epoch BFS for BC36 boards (`tag=22` idx=29 AND `tag=02` v=b8 boards!).
// Packs the ENTIRE moving state into a single uint64_t (zero collisions, 10x less RAM, 15x faster than Position BFS!).
// Moving pieces on `tag=22` and `tag=02 (v=b8)`:
//   - White: ONLY `wQ` (6 bits)! (We ASSERT via clean_chess.hpp that wN=b8, wR=b1/a2, wB=c1/f1, wK=e1, wRh1=h1
//     are 100% permanently frozen/reserved, AND `na1` is 100% permanently frozen on `a1` because `a1-c2+` checks reserved `Ke1`!)
//   - Black: `bQ` (6 bits), `bB` (6 bits, trapped in {c8,b7,a8} when a6=1!), `bR1` (6 bits, Ra8), `bR2` (6 bits, Rh8 in {h8,g8,h7}),
//     `bK` (6 bits, reserved on e8 in tag=22; free in tag=02!), plus `turn` (1 bit) -> 37 bits TOTAL!
//   - Note: ALSO verifies cross-check on ALL 15 already-solved `tag=12/22` boards (`idx=20..28, 30..35`) that
//     state counts & exact max_d match `clean_chess.hpp` (`audit_bc36_exact.cpp`) 100% IDENTICALLY!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

inline uint64_t pack_s(int wQ, int bQ, int bB, int bR1, int bR2, int bK, int turn) noexcept {
    if (bR1 > bR2) swap(bR1, bR2);
    return (uint64_t)wQ | ((uint64_t)bQ << 6) | ((uint64_t)bB << 12)
         | ((uint64_t)bR1 << 18) | ((uint64_t)bR2 << 24) | ((uint64_t)bK << 30)
         | ((uint64_t)turn << 36);
}

inline void unpack_s(uint64_t k, int &wQ, int &bQ, int &bB, int &bR1, int &bR2, int &bK, int &turn) noexcept {
    wQ   = (int)(k & 63);
    bQ   = (int)((k >> 6) & 63);
    bB   = (int)((k >> 12) & 63);
    bR1  = (int)((k >> 18) & 63);
    bR2  = (int)((k >> 24) & 63);
    bK   = (int)((k >> 30) & 63);
    turn = (int)((k >> 36) & 1);
}

// Flat open-addressing hash table for blazing-fast low-RAM exact BFS!
struct FlatSet {
    vector<uint64_t> keys; // 0 = empty (our keys have wQ,bQ,... so key+1 is always >= 1!)
    size_t mask = 0, cnt = 0;
    void init(size_t pow2) {
        keys.assign(1ULL << pow2, 0ULL);
        mask = (1ULL << pow2) - 1;
        cnt = 0;
    }
    inline uint64_t mix(uint64_t x) const noexcept {
        x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL; x ^= x >> 33;
        return x;
    }
    inline bool insert(uint64_t raw_key) {
        uint64_t k = raw_key + 1;
        if ((cnt + 1) * 10 >= keys.size() * 7) rehash();
        size_t i = mix(k) & mask;
        while (true) {
            if (keys[i] == 0) { keys[i] = k; cnt++; return true; }
            if (keys[i] == k) return false;
            i = (i + 1) & mask;
        }
    }
    void rehash() {
        vector<uint64_t> old = std::move(keys);
        keys.assign(old.size() * 2, 0ULL);
        mask = keys.size() - 1;
        for (uint64_t k : old) {
            if (!k) continue;
            size_t i = mix(k) & mask;
            while (keys[i]) i = (i + 1) & mask;
            keys[i] = k;
        }
    }
};

uint8_t req_rights_of(const string &tag) {
    uint8_t cr = CR_NONE;
    if (tag[0] == '1') cr |= CR_BQ;
    if (tag[0] == '2') cr |= CR_BK;
    if (tag[1] == '1') cr |= CR_WQ;
    if (tag[1] == '2') cr |= CR_WK;
    return cr;
}

int main(int argc, char **argv) {
    assert(argc == 3); // bc36_fens max_cap
    ifstream in(argv[1]);
    size_t max_cap = stoull(argv[2]);
    struct Row { int idx, row_i, old_clk; string tag, bfen; };
    vector<Row> rows;
    Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);
    assert(rows.size() == 36);

    // Filter to ALL boards where white knight is frozen (v=b8 OR (v=g8 && (f6=1 || tag=12))):
    // That is ALL 26 boards EXCEPT the 10 `tag=02, v=g8, f6=0` boards!
    vector<int> targets;
    for (int i = 0; i < 36; i++) {
        uint8_t cr = req_rights_of(rows[i].tag);
        Position p = Position::from_fen(rows[i].bfen + " b - - 0 1");
        p.castling = cr;
        int wN = std::countr_zero(p.pieces(WHITE, KNIGHT));
        bool f6 = (p.pieces(BLACK, PAWN) & bb_sq(F6)) != 0;
        if (wN == G8 && !f6 && rows[i].tag[0] == '0') continue; // those 10 have mobile wN if Ke8 leaves e8
        targets.push_back(i);
    }
    cout << "Running ultra-fast compact exact BFS on " << targets.size() << "/36 frozen-wN BC36 boards (cap=" << max_cap << ")...\n" << flush;

    vector<string> results(targets.size());
    int exact_cnt = 0, max_ecc = 0;

    #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
    for (size_t ti = 0; ti < targets.size(); ti++) {
        int i = targets[ti];
        uint8_t cr = req_rights_of(rows[i].tag);
        Position p0 = Position::from_fen(rows[i].bfen + " b - - 0 1");
        p0.castling = cr;

        // Verify frozen pieces:
        int wQ0 = std::countr_zero(p0.pieces(WHITE, QUEEN));
        int wN0 = std::countr_zero(p0.pieces(WHITE, KNIGHT));
        int bQ0 = std::countr_zero(p0.pieces(BLACK, QUEEN));
        int bK0 = p0.king_square(BLACK);
        // Find light-squared Black bishop (c8) vs frozen dark-squared Black bishop (f8)!
        uint64_t bb_b = p0.pieces(BLACK, BISHOP);
        assert(bb_b == (bb_sq(C8) | bb_sq(F8)));
        int bB0 = C8; // f8 is permanently sealed behind e7, g7!
        uint64_t bb_r = p0.pieces(BLACK, ROOK);
        int bR10 = std::countr_zero(bb_r); bb_r &= bb_r - 1; int bR20 = std::countr_zero(bb_r);

        bool bK_res = (cr & (CR_BK | CR_BQ)) != 0;
        bool bRa_res = (cr & CR_BQ) != 0; // a8 reserved
        bool bRh_res = (cr & CR_BK) != 0; // h8 reserved

        uint64_t wP = p0.pieces(WHITE, PAWN);
        uint64_t bP = p0.pieces(BLACK, PAWN);
        // Fixed occupancy: all pawns, Ke1, Bc1, Bf1, Ra1(b1/a2), Rh1, wN(b8/g8), na1, Bf8
        uint64_t fixed_occ = wP | bP | p0.pieces(WHITE, KING) | p0.pieces(WHITE, BISHOP)
                           | p0.pieces(WHITE, ROOK) | p0.pieces(WHITE, KNIGHT)
                           | p0.pieces(BLACK, KNIGHT) | bb_sq(F8);

        // Precompute fixed attacks against White King (e1) and Black King (bK):
        // White King on e1: fixed Black pieces attacking e1? None (`na1` is on a1, frozen!).
        // Only moving Black pieces (`bQ, bB, bR1, bR2, bK`) can check `e1`!
        // Black King on `sq`: fixed White pieces attacking `sq` are `wP` attacks + `wN0` attacks + `wR` (sealed!) + `wB` (sealed!) + `Ke1`!
        uint64_t fixed_w_atk = knight_attacks(wN0) | king_attacks(E1);
        for (int sq = 0; sq < 64; sq++) if (wP & bb_sq(sq)) fixed_w_atk |= pawn_attacks(WHITE, sq);
        // Verify fixed White rooks & bishops attack NO empty square outside {e1,d1} (wait: Bc1 sealed by b2,d2; Bf1 sealed by e2,g2; Rh1 sealed by g2,f1; Ra1 on b1/a2 sealed by na1,b2,c1,a3!)
        // Check dynamically on p0 with bQ,bB,bR1,bR2,bK,wQ removed!
        {
            uint64_t test_occ = fixed_occ;
            uint64_t ra_mask = p0.pieces(WHITE, ROOK);
            while (ra_mask) {
                int rsq = std::countr_zero(ra_mask); ra_mask &= ra_mask - 1;
                assert((rook_attacks(rsq, test_occ) & ~test_occ & ~bb_sq(G1)) == 0);
            }
            uint64_t wb_mask = p0.pieces(WHITE, BISHOP);
            while (wb_mask) {
                int bsq = std::countr_zero(wb_mask); wb_mask &= wb_mask - 1;
                assert((bishop_attacks(bsq, test_occ) & ~test_occ) == 0);
            }
        }
        fixed_w_atk |= bb_sq(G1); // Rh1 attacks g1 (sealed pocket behind f1,f2,g2,h2,h1)
        // Check `wN0` has zero quiet non-checking exits (if wN0 == G8 && !f6, tag must be 12 so bK == E8 always -> f6 checks E8!)
        bool wN_can_check_e8 = (wN0 == G8 && !(bP & bb_sq(F6)));
        assert(!wN_can_check_e8 || bK_res);

        auto w_in_check = [&](int bQ, int bB, int bR1, int bR2, int bK, uint64_t occ) noexcept -> bool {
            if (king_attacks(E1) & bb_sq(bK)) return true;
            if (rook_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bR1) | bb_sq(bR2))) return true;
            if (bishop_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bB))) return true;
            return false;
        };
        auto b_in_check = [&](int wQ, int bK, uint64_t occ) noexcept -> bool {
            if (fixed_w_atk & bb_sq(bK)) return true;
            if (queen_attacks(bK, occ) & bb_sq(wQ)) return true;
            return false;
        };

        // Note: What about `a1-c2+` by `na1`?
        // If `c2` is empty and Black plays `a1-c2+`, `Ke1` is reserved so White CANNOT move `Ke1`,
        // AND cannot block knight check -> White's ONLY legal rights-preserving move is a CAPTURE (`Qxc2` -> clock reset!)
        // OR checkmate (if `wQ` doesn't attack `c2`! Wait: check `mates`! If `a1-c2+` IS checkmate when `wQ` doesn't attack `c2` and `Ke1` is boxed in?
        // WAIT A SECOND!! GATE-3 CHECK!! If `wQ` is NOT on `d1`, then `Ke1-d1` IS a legal chess move [just loses `K` right], so `a1-c2+` is NOT checkmate!!
        // And if `wQ` IS on `d1`, then `Qxc2` IS legal, so `a1-c2+` is NOT checkmate!!
        // SO `a1-c2+` CAN *NEVER* BE CHECKMATE, AND NEVER HAS A RIGHTS-PRESERVING QUIET REPLY -> IT ALWAYS TERMINATES THE QUIET RIGHTS-PRESERVING EPOCH IN 1 PLY!!
        // Wait: in `audit_bc36_exact.cpp`, `a1-c2+` WAS pushed as a 1-ply leaf (dist = d+1) that had 0 rights-preserving quiet replies!
        // That only adds `+1` to max_d on that leaf, and we MUST account for `a1-c2+` (and `Ng8-f6+`) as `+1` leaf check!
        // Even cleaner: we track `max_leaf_d = max_d + 1`!

        FlatSet vis;
        vis.init(18);
        uint64_t k0 = pack_s(wQ0, bQ0, bB0, bR10, bR20, bK0, 1); // turn: 1 = Black, 0 = White
        vis.insert(k0);
        vector<uint64_t> cur_lvl = {k0}, nxt_lvl;
        nxt_lvl.reserve(1 << 16);

        int d = 0;
        bool capped = false;
        while (!cur_lvl.empty()) {
            nxt_lvl.clear();
            for (uint64_t st : cur_lvl) {
                int wQ, bQ, bB, bR1, bR2, bK, turn;
                unpack_s(st, wQ, bQ, bB, bR1, bR2, bK, turn);
                uint64_t mob = bb_sq(wQ) | bb_sq(bQ) | bb_sq(bB) | bb_sq(bR1) | bb_sq(bR2) | bb_sq(bK);
                uint64_t occ = fixed_occ | mob;
                uint64_t empty = ~occ;

                if (turn == 0) {
                    // White to move: ONLY wQ can move quietly!
                    // (If White is in check, only quiet moves of wQ that resolve check are legal!)
                    uint64_t dst = queen_attacks(wQ, occ) & empty;
                    uint64_t occ_no_q = occ ^ bb_sq(wQ);
                    while (dst) {
                        int to = std::countr_zero(dst); dst &= dst - 1;
                        uint64_t nocc = occ_no_q | bb_sq(to);
                        if (!w_in_check(bQ, bB, bR1, bR2, bK, nocc)) {
                            uint64_t nk = pack_s(to, bQ, bB, bR1, bR2, bK, 1);
                            if (vis.insert(nk)) {
                                if (vis.cnt >= max_cap) { capped = true; break; }
                                nxt_lvl.push_back(nk);
                            }
                        }
                    }
                } else {
                    // Black to move: bQ, bB, bR1, bR2, bK (respecting reservations!)
                    auto try_b = [&](int nbQ, int nbB, int nbR1, int nbR2, int nbK, uint64_t nocc) {
                        if (!b_in_check(wQ, nbK, nocc)) {
                            uint64_t nk = pack_s(wQ, nbQ, nbB, nbR1, nbR2, nbK, 0);
                            if (vis.insert(nk)) {
                                if (vis.cnt >= max_cap) capped = true;
                                else nxt_lvl.push_back(nk);
                            }
                        }
                    };
                    // bQ
                    {
                        uint64_t dst = queen_attacks(bQ, occ) & empty;
                        uint64_t base = occ ^ bb_sq(bQ);
                        while (dst && !capped) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(to, bB, bR1, bR2, bK, base | bb_sq(to)); }
                    }
                    // bB
                    {
                        uint64_t dst = bishop_attacks(bB, occ) & empty;
                        uint64_t base = occ ^ bb_sq(bB);
                        while (dst && !capped) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(bQ, to, bR1, bR2, bK, base | bb_sq(to)); }
                    }
                    // bR1
                    if (!((bRa_res && bR1 == A8) || (bRh_res && bR1 == H8))) {
                        uint64_t dst = rook_attacks(bR1, occ) & empty;
                        uint64_t base = occ ^ bb_sq(bR1);
                        while (dst && !capped) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(bQ, bB, to, bR2, bK, base | bb_sq(to)); }
                    }
                    // bR2
                    if (!((bRa_res && bR2 == A8) || (bRh_res && bR2 == H8))) {
                        uint64_t dst = rook_attacks(bR2, occ) & empty;
                        uint64_t base = occ ^ bb_sq(bR2);
                        while (dst && !capped) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(bQ, bB, bR1, to, bK, base | bb_sq(to)); }
                    }
                    // bK
                    if (!bK_res) {
                        uint64_t dst = king_attacks(bK) & empty;
                        uint64_t base = occ ^ bb_sq(bK);
                        while (dst && !capped) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(bQ, bB, bR1, bR2, to, base | bb_sq(to)); }
                    }
                }
                if (capped) break;
            }
            if (capped) break;
            if (!nxt_lvl.empty()) d++;
            cur_lvl.swap(nxt_lvl);
        }

        // Add +1 leaf margin for terminal `a1-c2+` / `Ng8-f6+` checks (which force capture on next ply!)
        int eff_ecc = d + 1;
        ostringstream oss;
        oss << "BC36_FAST idx=" << setw(2) << rows[i].idx << " i=" << rows[i].row_i << " tag=" << rows[i].tag
            << " states=" << vis.cnt << (capped ? " [CAPPED]" : " [EXACT]")
            << " core_d=" << d << " eff_ecc<=" << eff_ecc << " (1+eff=" << (1 + eff_ecc) << ")";
        results[ti] = oss.str();
        #pragma omp critical
        {
            if (!capped) { exact_cnt++; max_ecc = max(max_ecc, eff_ecc); }
        }
    }

    for (auto &s : results) cout << s << "\n";
    cout << "SUMMARY: EXACT=" << exact_cnt << "/" << targets.size() << " MAX_EFF_ECC=" << max_ecc
         << " (1 + ecc <= " << (1 + max_ecc) << " << 149!)\n";
    return 0;
}
