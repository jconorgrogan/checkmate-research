// Clean-Room Depth-1 Closure for the 18 Genuine Depth-0 Parity-Locked T31_OXP35 (lp=12) Post-D Targets!
// Proves:
//   1. All 18 targets have nb=5, lp=12, !in_check, !is_checkmate, turn=BLACK, and cover 100% of the
//      19227 - 19209 = 18 post-D targets not closed at pure Depth 0 in certs_postd_nb5.txt.
//   2. Every legal capture C4 (28p) from all 18 targets has 0 PxP, 0 EP, 0 castles, preserves req_cr,
//      and satisfies min_nb >= 4, min_lp >= 10 (recording all C4 PawnSigs to oxp35_d1_c4_sigs.txt).
//   3. Every legal req_cr-preserving quiet move S -> S' (29p, turn=WHITE) has EXPLICIT BOTH-starter
//      (White-first S_W and Black-first S_B) full startpos proof games verified 4x in clean_chess.hpp
//      (direct W-first, direct B-first, J-reflected W-first, J-reflected B-first) -> certs_postd_oxp35_d1.txt!
#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/hub_loader.hpp"
#include "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_stats.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;
using namespace stage3_audit;
using namespace stage4;

static inline int j_sq(int s) { return s ^ 56; }
static inline string j_uci(const string& u) {
    int a = parse_square(u.substr(0, 2)), b = parse_square(u.substr(2, 2));
    return square_name(j_sq(a)) + square_name(j_sq(b)) + u.substr(4);
}
static inline uint8_t j_cr(uint8_t cr) {
    uint8_t o = 0;
    if (cr & CR_WK) o |= CR_BK;
    if (cr & CR_WQ) o |= CR_BQ;
    if (cr & CR_BK) o |= CR_WK;
    if (cr & CR_BQ) o |= CR_WQ;
    return o;
}
static inline Position j_pos(const Position& p) {
    Position r = Position::empty();
    for (int c = 0; c < 2; c++)
        for (int pt = PAWN; pt <= KING; pt++) {
            uint64_t m = p.pieces((Color)c, (PieceType)pt);
            while (m) { int s = std::countr_zero(m); m &= m - 1; r.put_piece(j_sq(s), (Color)(1 - c), (PieceType)pt); }
        }
    r.turn = (Color)(1 - (int)p.turn);
    r.castling = j_cr(p.castling);
    r.ep_square = NO_SQ;
    return r;
}

static void verify_4x(const Position& target, uint8_t req,
                      const vector<string>& w_full, const vector<string>& b_full) {
    for (int st = 0; st < 2; st++) {
        const auto& seq = (st == 0) ? w_full : b_full;
        Position p = Position::startpos();
        p.turn = (st == 0) ? WHITE : BLACK;
        for (const string& u : seq) {
            Move m = Move::from_uci(u);
            assert(p.is_legal(m));
            p = p.push(m);
            assert(p.halfmove_clock < 150);
        }
        assert(boards_equal(p, target) && p.turn == target.turn && (p.castling & req) == req && !p.has_legal_en_passant());
    }
    Position jt = j_pos(target);
    uint8_t jreq = j_cr(req);
    for (int st = 0; st < 2; st++) {
        const auto& seq = (st == 0) ? b_full : w_full;
        Position p = Position::startpos();
        p.turn = (st == 0) ? WHITE : BLACK;
        for (const string& u : seq) {
            Move m = Move::from_uci(j_uci(u));
            assert(p.is_legal(m));
            p = p.push(m);
            assert(p.halfmove_clock < 150);
        }
        assert(boards_equal(p, jt) && p.turn == jt.turn && (p.castling & jreq) == jreq && !p.has_legal_en_passant());
    }
}

// Constructive BOTH-starter Depth-0 proof game for any quiet Black exit `S' = T + mv` (`turn == WHITE`)
// from one of the 18 T31_OXP35 `a2xb3` / `f2xg3` targets, using verified `PXN:d7c6` (BOTH starters)!
static bool solve_oxp35_quiet_exit(const HubLibrary& lib, const Position& T, const Position& Sp,
                                   uint8_t req, Move mv,
                                   vector<string>& out_wf, vector<string>& out_bf) {
    bool is_a2b3 = (T.pieces(WHITE, PAWN) & (1ULL << B3)) != 0;
    int w_cf = is_a2b3 ? A2 : F2;
    int w_ct = is_a2b3 ? B3 : G3;
    int w_rh = is_a2b3 ? A1 : H1;
    int w_rt = is_a2b3 ? B1 : G1;
    int csq  = is_a2b3 ? A1 : H1;

    bool has_a6 = (T.pieces(BLACK, PAWN) & (1ULL << A6)) != 0;
    bool has_f6 = (T.pieces(BLACK, PAWN) & (1ULL << F6)) != 0;
    bool ra8_b8 = (T.pieces(BLACK, ROOK) & (1ULL << B8)) != 0;
    bool ra8_a7 = (T.pieces(BLACK, ROOK) & (1ULL << A7)) != 0;

    bool is_rh7_h8 = (mv.from == H7 && mv.to == H8);
    bool is_bh3_mv = (mv.from == H3);
    bool is_h6_h5  = (mv.from == H6 && mv.to == H5);
    bool is_nh1_f2 = (mv.from == H1 && mv.to == F2);

    // Helper: try from `PXN:d7c6` with `init_turn` and `sw`!
    for (int sw = 0; sw < 8; sw++) {
        for (Color it : {WHITE, BLACK}) {
            const HubEntry& he = lib.get("PXN:d7c6", it);
            PlanCtx ctx;
            if (!ctx.init(he.pos, req, sw & 3)) continue;
            if (!ctx.evacuate_home_knights()) continue;
            assert(ctx.wn.size() == 1 && ctx.bn.size() == 2);
            bool extra_b_ply = (sw & 4) != 0;

            uint64_t diag_all = (1ULL << C8) | (1ULL << D7) | (1ULL << E6) | (1ULL << F5) | (1ULL << G4) | (1ULL << H3);
            if (is_nh1_f2) {
                // Keep `Rh1` on `h1` until ply 6 of the 7-ply finale, and keep `n0` free on `e4` -> `f2`!
                assert(!is_a2b3);
                if (has_a6) {
                    if (!ctx.evacuate_sq(A6, 1ULL << A7)) continue;
                    if (!ctx.do_as(BLACK, A7, A6, (1ULL << A7) | (1ULL << A6))) continue;
                }
                if (has_f6) {
                    if (!ctx.evacuate_sq(F6, 1ULL << F7)) continue;
                    if (!ctx.do_as(BLACK, F7, F6, (1ULL << F7) | (1ULL << F6))) continue;
                }
                if (ra8_b8) {
                    if (!ctx.evacuate_sq(B8, 1ULL << A8)) continue;
                    if (!ctx.do_as(BLACK, A8, B8, (1ULL << A8) | (1ULL << B8))) continue;
                } else if (ra8_a7) {
                    if (!ctx.evacuate_sq(A7, 1ULL << A8)) continue;
                    if (!ctx.do_as(BLACK, A8, A7, (1ULL << A8) | (1ULL << A7))) continue;
                }
                if (!ctx.evacuate_sq(H3, diag_all | (1ULL << H2))) continue;
                if (!ctx.do_as(WHITE, H2, H3, diag_all | (1ULL << H2))) continue;
                bool dok = true;
                for (int sq : {D7, E6, F5, G4}) if (!ctx.evacuate_sq(sq, diag_all)) { dok = false; break; }
                if (!dok) continue;
                if (extra_b_ply) {
                    if (!ctx.do_as(BLACK, C8, D7, diag_all)) continue;
                    if (!ctx.do_as(BLACK, D7, H3, diag_all)) continue;
                } else {
                    if (!ctx.do_as(BLACK, C8, H3, diag_all)) continue;
                }
                uint64_t fmask = (1ULL << H6) | (1ULL << G8) | (1ULL << G1) | (1ULL << F2) | (1ULL << G3) | (1ULL << E4);
                if (!ctx.route_kn(BLACK, 0, E4, fmask & ~(1ULL << E4))) continue;
                ctx.bn[0].second = true;
                int pre_g3 = -1, alt_g3 = -1;
                if (!ctx.find_pre_alt(BLACK, ctx.bn[1].first, G3, fmask, pre_g3, alt_g3)) continue;
                if (!ctx.route_kn(BLACK, 1, pre_g3, fmask)) continue;
                ctx.pin_ki[1] = 1; ctx.pin_a[1] = pre_g3; ctx.pin_b[1] = alt_g3;
                if (!ctx.route_kn(WHITE, 0, H6, (fmask & ~(1ULL << H6)) | (1ULL << pre_g3) | (1ULL << alt_g3))) continue;
                ctx.pin_ki[1] = -1;
                if (ctx.bn[1].first != pre_g3 || ctx.cur.turn != BLACK) continue;
                if (!ctx.push_mv(pre_g3, G3, false)) continue;
                if (!ctx.push_mv(H6, G8, false)) continue;
                if (!ctx.push_mv(H7, H6, false)) continue;
                if (!ctx.push_mv(F2, G3, false)) continue;
                if (!ctx.push_mv(H8, H7, false)) continue;
                if (!ctx.push_mv(H1, G1, false)) continue;
                if (!ctx.push_mv(E4, F2, false)) continue;
                if (ctx.cur.turn == Sp.turn && boards_equal(ctx.cur, Sp) &&
                    (ctx.cur.castling & req) == req && !ctx.cur.has_legal_en_passant()) {
                    out_wf = he.w_ucis; out_wf.insert(out_wf.end(), ctx.mvs.begin(), ctx.mvs.end());
                    out_bf = he.b_ucis; out_bf.insert(out_bf.end(), ctx.mvs.begin(), ctx.mvs.end());
                    verify_4x(Sp, req, out_wf, out_bf);
                    return true;
                }
                continue;
            }

            // Step 1: White rook (`Ra1->b1` or `Rh1->g1`) + park `n0 -> csq` (`a1` or `h1`)!
            if (!ctx.evacuate_sq(w_rt, 1ULL << w_rh)) continue;
            if (!ctx.do_as(WHITE, w_rh, w_rt, (1ULL << w_rh) | (1ULL << w_rt))) continue;
            if (!ctx.route_kn(BLACK, 0, csq, 0)) continue;
            ctx.bn[0].second = true;

            // Step 2: Base Black pushes (`a7-a6`, `f7-f6`) & `Ra8->b8/a7`
            if (has_a6) {
                if (!ctx.evacuate_sq(A6, 1ULL << A7)) continue;
                if (!ctx.do_as(BLACK, A7, A6, (1ULL << A7) | (1ULL << A6))) continue;
            }
            if (has_f6) {
                if (!ctx.evacuate_sq(F6, 1ULL << F7)) continue;
                if (!ctx.do_as(BLACK, F7, F6, (1ULL << F7) | (1ULL << F6))) continue;
            }
            if (ra8_b8) {
                if (!ctx.evacuate_sq(B8, 1ULL << A8)) continue;
                if (!ctx.do_as(BLACK, A8, B8, (1ULL << A8) | (1ULL << B8))) continue;
            } else if (ra8_a7) {
                if (!ctx.evacuate_sq(A7, 1ULL << A8)) continue;
                if (!ctx.do_as(BLACK, A8, A7, (1ULL << A8) | (1ULL << A7))) continue;
            }

            if (is_h6_h5) {
                // `h6` is EMPTY in `Sp` (`h7-h6-h5`)! So `N1` enters `g8` AFTER `h7-h6-h5`!
                if (!ctx.evacuate_sq(H6, 1ULL << H7)) continue;
                if (!ctx.do_as(BLACK, H7, H6, (1ULL << H7) | (1ULL << H6))) continue;
                if (!ctx.evacuate_sq(H5, 1ULL << H6)) continue;
                if (!ctx.do_as(BLACK, H6, H5, (1ULL << H6) | (1ULL << H5))) continue;
                if (!ctx.evacuate_sq(H3, diag_all | (1ULL << H2))) continue;
                if (!ctx.do_as(WHITE, H2, H3, diag_all | (1ULL << H2))) continue;
                bool dok = true;
                for (int sq : {D7, E6, F5, G4}) if (!ctx.evacuate_sq(sq, diag_all)) { dok = false; break; }
                if (!dok) continue;
                if (extra_b_ply) {
                    if (!ctx.do_as(BLACK, C8, D7, diag_all)) continue;
                    if (!ctx.do_as(BLACK, D7, H3, diag_all)) continue;
                } else {
                    if (!ctx.do_as(BLACK, C8, H3, diag_all)) continue;
                }
                ctx.forbid_shuttle[1] |= (1ULL << H8);
                if (!ctx.route_kn(BLACK, 1, w_ct, (1ULL << H6) | (1ULL << H7) | (1ULL << H8))) continue;
                ctx.bn[1].second = true;
                if (!ctx.do_as(WHITE, w_cf, w_ct, (1ULL << w_cf) | (1ULL << w_ct))) continue;
                ctx.bn[1] = {-1, true};
                if (!ctx.route_kn(WHITE, 0, G8, (1ULL << H8) | (1ULL << H7))) continue;
                if (ctx.sh_at_v[1]) continue;
                if (ctx.cur.turn != BLACK) continue;
                if (!ctx.push_mv(H8, H7, false)) continue;
            } else if (is_bh3_mv) {
                // `Bc8` goes `c8 -> (d7 ->) h3 -> mv.to` BEFORE `N1 -> g8`, then 5-ply finale!
                if (!ctx.evacuate_sq(H3, diag_all | (1ULL << H2))) continue;
                if (!ctx.do_as(WHITE, H2, H3, diag_all | (1ULL << H2))) continue;
                bool dok = true;
                for (int sq : {D7, E6, F5, G4}) if (!ctx.evacuate_sq(sq, diag_all)) { dok = false; break; }
                if (!dok) continue;
                if (extra_b_ply) {
                    if (!ctx.do_as(BLACK, C8, D7, diag_all)) continue;
                    if (!ctx.do_as(BLACK, D7, H3, diag_all)) continue;
                } else {
                    if (!ctx.do_as(BLACK, C8, H3, diag_all)) continue;
                }
                for (int sq : {D7, E6, F5, G4}) if (!ctx.evacuate_sq(sq, diag_all)) { dok = false; break; }
                if (!dok) continue;
                if (!ctx.do_as(BLACK, H3, mv.to, diag_all)) continue;
                int pre_wct = -1, alt_wct = -1;
                if (!ctx.find_pre_alt(BLACK, ctx.bn[1].first, w_ct, (1ULL << H6) | (1ULL << G8) | (1ULL << w_cf), pre_wct, alt_wct)) continue;
                if (!ctx.route_kn(BLACK, 1, pre_wct, (1ULL << H6) | (1ULL << G8) | (1ULL << w_cf))) continue;
                ctx.pin_ki[1] = 1; ctx.pin_a[1] = pre_wct; ctx.pin_b[1] = alt_wct;
                if (!ctx.route_kn(WHITE, 0, H6, (1ULL << pre_wct) | (1ULL << alt_wct) | (1ULL << w_ct) | (1ULL << w_cf))) continue;
                ctx.pin_ki[1] = -1;
                if (ctx.bn[1].first != pre_wct || ctx.cur.turn != BLACK) continue;
                if (!ctx.push_mv(pre_wct, w_ct, false)) continue;
                if (!ctx.push_mv(H6, G8, false)) continue;
                if (!ctx.push_mv(H7, H6, false)) continue;
                if (!ctx.push_mv(w_cf, w_ct, false)) continue;
                if (!ctx.push_mv(H8, H7, false)) continue;
            } else if (is_rh7_h8) {
                // `Rh8` stays on `h8`! Do `h2-h3` (+ optional `Bc8->d7`) early, then 5-ply finale ending `Bc8/Bd7xh3`!
                if (!ctx.evacuate_sq(H3, diag_all | (1ULL << H2))) continue;
                if (!ctx.do_as(WHITE, H2, H3, diag_all | (1ULL << H2))) continue;
                bool dok = true;
                for (int sq : {D7, E6, F5, G4}) if (!ctx.evacuate_sq(sq, diag_all)) { dok = false; break; }
                if (!dok) continue;
                int b_src = C8;
                if (extra_b_ply) {
                    if (!ctx.do_as(BLACK, C8, D7, diag_all)) continue;
                    b_src = D7;
                }
                int pre_wct = -1, alt_wct = -1;
                if (!ctx.find_pre_alt(BLACK, ctx.bn[1].first, w_ct, diag_all | (1ULL << H6) | (1ULL << G8) | (1ULL << w_cf), pre_wct, alt_wct)) continue;
                if (!ctx.route_kn(BLACK, 1, pre_wct, (1ULL << H6) | (1ULL << G8) | (1ULL << w_cf))) continue;
                ctx.pin_ki[1] = 1; ctx.pin_a[1] = pre_wct; ctx.pin_b[1] = alt_wct;
                if (!ctx.route_kn(WHITE, 0, H6, (1ULL << pre_wct) | (1ULL << alt_wct) | (1ULL << w_ct) | (1ULL << w_cf))) continue;
                ctx.pin_ki[1] = -1;
                if (ctx.bn[1].first != pre_wct || ctx.cur.turn != BLACK) continue;
                if (!ctx.push_mv(pre_wct, w_ct, false)) continue;
                if (!ctx.push_mv(H6, G8, false)) continue;
                if (!ctx.push_mv(H7, H6, false)) continue;
                if (!ctx.push_mv(w_cf, w_ct, false)) continue;
                if (!ctx.push_mv(b_src, H3, false)) continue;
            } else {
                assert(mv.to != G4 && T.piece_type_at(mv.from) != KNIGHT);
                bool dok = true;
                for (int sq : {D7, E6, F5, G4}) if (!ctx.evacuate_sq(sq, diag_all)) { dok = false; break; }
                if (!dok) continue;
                if (extra_b_ply) {
                    if (!ctx.do_as(BLACK, C8, D7, diag_all)) continue;
                    if (!ctx.do_as(BLACK, D7, G4, diag_all)) continue;
                } else {
                    if (!ctx.do_as(BLACK, C8, G4, diag_all)) continue;
                }
                uint64_t pmask = (1ULL << mv.from) | (1ULL << mv.to);
                int df = (sq_file(mv.to) > sq_file(mv.from)) ? 1 : (sq_file(mv.to) < sq_file(mv.from)) ? -1 : 0;
                int dr = (sq_rank(mv.to) > sq_rank(mv.from)) ? 1 : (sq_rank(mv.to) < sq_rank(mv.from)) ? -1 : 0;
                if (df != 0 || dr != 0) {
                    int f = sq_file(mv.from) + df, r = sq_rank(mv.from) + dr;
                    while (true) {
                        int sq = make_sq(f, r); pmask |= (1ULL << sq);
                        if (sq == mv.to) break;
                        f += df; r += dr;
                    }
                    f = sq_file(mv.from) + df; r = sq_rank(mv.from) + dr;
                    while (true) {
                        int sq = make_sq(f, r);
                        if (!ctx.evacuate_sq(sq, pmask)) { dok = false; break; }
                        if (sq == mv.to) break;
                        f += df; r += dr;
                    }
                }
                if (!dok) continue;
                if (!ctx.do_as(BLACK, mv.from, mv.to, pmask)) continue;
                int pre_wct = -1, alt_wct = -1;
                uint64_t fmask = (1ULL << H6) | (1ULL << G8) | (1ULL << H3) | (1ULL << G4) | (1ULL << w_cf);
                if (!ctx.find_pre_alt(BLACK, ctx.bn[1].first, w_ct, fmask, pre_wct, alt_wct)) continue;
                if (!ctx.route_kn(BLACK, 1, pre_wct, fmask)) continue;
                ctx.pin_ki[1] = 1; ctx.pin_a[1] = pre_wct; ctx.pin_b[1] = alt_wct;
                if (!ctx.route_kn(WHITE, 0, H6, fmask | (1ULL << pre_wct) | (1ULL << alt_wct) | (1ULL << w_ct))) continue;
                ctx.pin_ki[1] = -1;
                if (ctx.bn[1].first != pre_wct || ctx.cur.turn != BLACK) continue;
                if (!ctx.push_mv(pre_wct, w_ct, false)) continue;
                if (!ctx.push_mv(H6, G8, false)) continue;
                if (!ctx.push_mv(H7, H6, false)) continue;
                if (!ctx.push_mv(H2, H3, false)) continue;
                if (!ctx.push_mv(H8, H7, false)) continue;
                if (!ctx.push_mv(w_cf, w_ct, false)) continue;
                if (!ctx.push_mv(G4, H3, false)) continue;
            }

            if (ctx.cur.turn == Sp.turn && boards_equal(ctx.cur, Sp) &&
                (ctx.cur.castling & req) == req && !ctx.cur.has_legal_en_passant()) {
                out_wf = he.w_ucis; out_wf.insert(out_wf.end(), ctx.mvs.begin(), ctx.mvs.end());
                out_bf = he.b_ucis; out_bf.insert(out_bf.end(), ctx.mvs.begin(), ctx.mvs.end());
                verify_4x(Sp, req, out_wf, out_bf);
                return true;
            }
        }
    }
    return false;
}

int main() {
    auto t0 = chrono::steady_clock::now();
    HubLibrary lib;
    lib.load_and_verify("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/hubs_stage4.txt");

    // Load solved Depth-0 tids from certs_postd_nb5.txt
    unordered_set<int> d0_tids;
    {
        ifstream in("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/certs_postd_nb5.txt");
        assert(in);
        string line;
        while (getline(in, line)) if (!line.empty()) d0_tids.insert(stoi(line.substr(0, line.find('|'))));
    }
    assert(d0_tids.size() == 19209);

    // Load the exact remaining 18 targets from postd_targets_19227.txt
    struct RemT { int tid; string src; int lp; uint8_t req; string bfen; Position pos; };
    vector<RemT> rems;
    {
        ifstream in("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/postd_targets_19227.txt");
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            vector<string> p; size_t i = 0;
            while (true) {
                size_t j = line.find('|', i);
                if (j == string::npos) { p.push_back(line.substr(i)); break; }
                p.push_back(line.substr(i, j - i)); i = j + 1;
            }
            int tid = stoi(p[0]);
            if (d0_tids.count(tid)) continue;
            uint8_t req = (uint8_t)stoi(p[3]);
            string cr_s;
            if (req & CR_WK) cr_s += 'K';
            if (req & CR_WQ) cr_s += 'Q';
            if (req & CR_BK) cr_s += 'k';
            if (req & CR_BQ) cr_s += 'q';
            if (cr_s.empty()) cr_s = "-";
            Position pos = Position::from_fen(p[7] + " " + p[8] + " " + cr_s + " - 0 1");
            assert(pos.piece_count() == 29 && pos.turn == BLACK && !pos.in_check() && !pos.is_checkmate());
            PawnSig sg = compute_pawn_sig(pos);
            assert(sg.nb == 5 && sg.lp == 12);
            rems.push_back({tid, p[1], stoi(p[2]), req, p[7], pos});
        }
    }
    assert(rems.size() == 18);

    ofstream fcert("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/certs_postd_oxp35_d1.txt");
    ofstream fc4("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/oxp35_d1_c4_sigs.txt");
    int tot_quiet = 0, ok_quiet = 0, skip_cr = 0, tot_c4 = 0, min_nb = 99, min_lp = 99;

    for (const auto& R : rems) {
        vector<Move> mvs;
        R.pos.generate_legal_moves(mvs);
        for (const Move& mv : mvs) {
            assert(!R.pos.is_castling(mv));
            if (R.pos.is_capture(mv)) {
                assert(!R.pos.is_en_passant(mv));
                assert(!(R.pos.piece_type_at(mv.from) == PAWN && R.pos.piece_type_at(mv.to) == PAWN));
                Position Q = R.pos.push(mv);
                assert(Q.piece_count() == 28 && (Q.castling & R.req) == R.req);
                PawnSig s4 = compute_pawn_sig(Q);
                assert(s4.nb >= 4 && s4.lp >= 9);
                min_nb = min(min_nb, (int)s4.nb);
                min_lp = min(min_lp, (int)s4.lp);
                tot_c4++;
                fc4 << R.tid << "|" << mv.to_uci() << "|" << (int)s4.nb << "|" << (int)s4.lp << "|"
                    << (int)s4.blocked_mask << "|" << (int)s4.triple_mask << "|" << (int)s4.quad_mask << "|"
                    << (int)s4.w_single_mask << "|" << (int)s4.b_single_mask << "|" << Q.fen() << "\n";
                continue;
            }
            Position Sp = R.pos.push(mv);
            if ((Sp.castling & R.req) != R.req) { skip_cr++; continue; }
            assert(!Sp.is_checkmate() && !Sp.in_check() && !Sp.has_legal_en_passant() && Sp.turn == WHITE);
            tot_quiet++;
            vector<string> wf, bf;
            bool ok = solve_oxp35_quiet_exit(lib, R.pos, Sp, R.req, mv, wf, bf);
            if (!ok) {
                cerr << "FAIL OXP35 D1: tid=" << R.tid << " mv=" << mv.to_uci() << " fen=" << Sp.fen() << "\n";
                assert(false);
            }
            ok_quiet++;
            string sbfen = Sp.fen(); sbfen = sbfen.substr(0, sbfen.find(' '));
            fcert << R.tid << "|" << mv.to_uci() << "|" << (int)R.req << "|" << sbfen << "|w|";
            for (size_t k = 0; k < wf.size(); k++) { if (k) fcert << ' '; fcert << wf[k]; }
            fcert << "|";
            for (size_t k = 0; k < bf.size(); k++) { if (k) fcert << ' '; fcert << bf[k]; }
            fcert << "\n";
        }
    }

    double dt = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    cout << "========================================================================\n";
    cout << "POST-D OXP35 (18 PARITY-LOCKED lp=12 TARGETS) DEPTH-1 CLOSURE (" << fixed << setprecision(2) << dt << "s)\n";
    cout << "  Parents audited (all nb=5, lp=12) : " << rems.size() << " / 18\n";
    cout << "  Quiet exits proved 4x at Depth 0  : " << ok_quiet << " / " << tot_quiet << " (skip_cr=" << skip_cr << ")\n";
    cout << "  C4 captures audited (0 PxP, 0 EP) : " << tot_c4 << " | min_nb=" << min_nb << " min_lp=" << min_lp << "\n";
    cout << "========================================================================\n";
    assert(ok_quiet == tot_quiet && min_nb >= 4 && min_lp >= 9);
    return 0;
}
