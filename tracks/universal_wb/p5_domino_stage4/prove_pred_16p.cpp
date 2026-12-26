// Module 2A (Fast Integer-Indexed BFS): Exhaustive Clean-Room Prover for ALL 16-Pawn Pre-D nb=5 Exits!
// Covers 100.000% of:
//   - Class P2: C3 in R u S (all 20 home-rank 3-/5-cycle releasers, incl. M4's 5-cycles!) -> DEPTH 0
//   - Class P3: Stepped P x N (all 8 Lemma-3.1 parity-swap captures!)                      -> DEPTH 0
//   - Class P4-unres: H x H x H with >=1 unreserved rook/king                              -> DEPTH 0
//   - Class P4-locked: ALL 750 Kq/Qk H x H x H frames (lp=13, empty=afh, isolated g>=3)    -> DEPTH 1
//     (closing 100% of quiet D exits at Depth 0 from verified PUSH1/PUSH2/STEP hubs,
//      and auditing EVERY pre-D C4 capture & forced knight-check reply: asserting 0 PxP,
//      0 EP, 0 castles, 0 mates, and min_nb_after(C4) >= 4, min_lp_after(C4) >= 10!)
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

static const int HOME[4] = {56, 63, 0, 7};
static inline int rook_sq(int j, int v) {
    return HOME[j] ^ (v == 4 ? 8 : (v == 1 || v == 3) ? 1 : 0);
}
static inline uint8_t req_cr(int tu, int tl) {
    uint8_t cr = CR_NONE;
    if (tu == 1) cr |= CR_BQ;
    if (tu == 2) cr |= CR_BK;
    if (tl == 1) cr |= CR_WQ;
    if (tl == 2) cr |= CR_WK;
    return cr;
}
static bool is_home_excluded(int X, int Y, int tu, int tl, int& corner_needed) {
    corner_needed = -1;
    if (X == 48 && Y == 41) { if (tu == 1) return true; corner_needed = 56; return true; }
    if (X == 55 && Y == 46) { if (tu == 2) return true; corner_needed = 63; return true; }
    if (X == 53 && (Y == 44 || Y == 46)) return (tu != 0);
    if (X == 8 && Y == 17)  { if (tl == 1) return true; corner_needed = 0;  return true; }
    if (X == 15 && Y == 22) { if (tl == 2) return true; corner_needed = 7;  return true; }
    if (X == 13 && (Y == 20 || Y == 22)) return (tl != 0);
    return false;
}
static bool is_H_cap(int fr, int to) {
    return (fr == 8 && to == 17) || (fr == 13 && (to == 20 || to == 22)) || (fr == 15 && to == 22) ||
           (fr == 48 && to == 41) || (fr == 53 && (to == 44 || to == 46)) || (fr == 55 && to == 46);
}
static bool is_stepped_cap(int fr) { int r = sq_rank(fr); return (r == 2 || r == 5); }
static string frame_board_key(const Position& p) { string f = p.fen(); return f.substr(0, f.find(' ')); }

static void verify_full_from_startpos(const HubLibrary& lib, const string& hub_name, Color init_turn,
                                      const vector<string>& suf, const Position& target, uint8_t req) {
    const HubEntry& he = lib.get(hub_name, init_turn);
    for (int st = 0; st < 2; st++) {
        Color starter = (st == 0) ? WHITE : BLACK;
        const auto& pref = (st == 0) ? he.w_ucis : he.b_ucis;
        Position p = Position::startpos();
        p.turn = starter;
        for (const string& u : pref) { Move m = Move::from_uci(u); assert(p.is_legal(m)); p = p.push(m); }
        for (const string& u : suf)  { Move m = Move::from_uci(u); assert(p.is_legal(m)); p = p.push(m); }
        assert(p.turn == target.turn);
        assert((p.castling & req) == req);
        assert(!p.has_legal_en_passant());
        assert(boards_equal(p, target));
    }
}

static SimplePlanTask build_16p_task(const string& hub_name, const Position& T, uint8_t req,
                                     const vector<tuple<int,int,Color>>& all_caps, int hub_cap_idx,
                                     const vector<tuple<int,int,Color>>& extra_pushes,
                                     const vector<pair<int,Color>>& corners) {
    SimplePlanTask task;
    task.hub_name = hub_name;
    task.target = T;
    task.req_cr = req;
    task.corner_kns = corners;

    for (int i = 0; i < (int)all_caps.size(); i++) {
        if (i == hub_cap_idx) continue;
        task.pxn_caps.push_back(all_caps[i]);
    }
    const pair<int,int> OSTEPS[6] = {{8,16},{13,21},{15,23},{48,40},{53,45},{55,47}};
    uint64_t t_wp = T.pieces(WHITE, PAWN), t_bp = T.pieces(BLACK, PAWN);
    uint64_t skip_step = 0;
    for (auto [ef, et, ec] : extra_pushes) skip_step |= (1ULL << ef) | (1ULL << et);
    uint64_t cap_ft = 0;
    for (auto [cf, ct, cc] : all_caps) cap_ft |= (1ULL << cf) | (1ULL << ct);
    for (int j = 0; j < 6; j++) {
        int fr = OSTEPS[j].first, to = OSTEPS[j].second;
        Color pc = (j < 3) ? WHITE : BLACK;
        uint64_t tp = (pc == WHITE) ? t_wp : t_bp;
        if ((cap_ft & (1ULL << fr)) || (cap_ft & (1ULL << to))) continue;
        if (skip_step & (1ULL << fr)) continue;
        if (!(tp & (1ULL << fr)) && (tp & (1ULL << to))) task.pawn_pushes.push_back({fr, to, pc});
    }
    const int R_HOME[4] = {A8, H8, A1, H1};
    const Color R_COL[4] = {BLACK, BLACK, WHITE, WHITE};
    for (int j = 0; j < 4; j++) {
        uint64_t tr = T.pieces(R_COL[j], ROOK);
        if (tr & (1ULL << R_HOME[j])) continue;
        int cand1 = R_HOME[j] ^ 1, cand2 = R_HOME[j] ^ 8;
        if (tr & (1ULL << cand1)) task.rook_moves.push_back({R_HOME[j], cand1, R_COL[j]});
        else if (tr & (1ULL << cand2)) task.rook_moves.push_back({R_HOME[j], cand2, R_COL[j]});
        else assert(false);
    }
    return task;
}

struct Job16p {
    int kind; // 2=P2(R+S), 3=P3(Step), 4=P4-unres, 5=P4-locked
    bool is_3c;
    int tu, tl;
    vector<tuple<int,int,Color>> caps;
    int c1, c2, z1, z2;
    Color surv_col;
    bool has_free_kn;
    string hub_name;
    int hub_cap_idx;
    vector<Position> frames;
};

struct FEdge { int nf, from, to; };

static vector<array<vector<FEdge>, 2>> build_frame_edges(const vector<Position>& frames, uint8_t req) {
    int F = (int)frames.size();
    unordered_map<string, int> f_idx;
    for (int i = 0; i < F; i++) f_idx[frame_board_key(frames[i])] = i;
    vector<array<vector<FEdge>, 2>> fedges(F);
    vector<Move> mvs;
    for (int i = 0; i < F; i++) {
        for (int c = 0; c < 2; c++) {
            Position p = frames[i];
            p.turn = (Color)c; p.castling = req; p.ep_square = NO_SQ;
            p.generate_legal_moves(mvs);
            for (const Move& mv : mvs) {
                if (p.is_capture(mv)) continue;
                PieceType pt = p.piece_type_at(mv.from);
                if (pt != ROOK && pt != PAWN) continue;
                Position q = p.make_move_unchecked(mv);
                if ((q.castling & req) != req) continue;
                if (q.in_check() || q.has_legal_en_passant()) continue;
                auto it = f_idx.find(frame_board_key(q));
                if (it != f_idx.end()) fedges[i][c].push_back({it->second, mv.from, mv.to});
            }
        }
    }
    return fedges;
}

// Direct-from-startpos BOTH-starter (`S_W` and `S_B`) pocket-first solver for sealed pockets whose sole doorway
// is plugged by the hub's own capture or push (`PXN:c2b3/g2h3/b2a3`, `STEP:a3b4/h3g4/f3e4/f3g4`, `PUSH1:b3..g3`, `PUSH2:a4..h4`, and J-mirrors!).
// Verifies BOTH White-first and Black-first startpos games in clean_chess::Position (-UNDEBUG)!
static bool solve_pocket_from_startpos(
    const Position& target, uint8_t req, const string& hub_name,
    const vector<tuple<int,int,Color>>& all_caps, int hub_cap_idx,
    const vector<tuple<int,int,Color>>& extra_pushes,
    const vector<pair<int,Color>>& base_corners,
    int pocket_sq, Color pocket_col
) {
    // Parse hub family!
    bool is_pxn   = hub_name.rfind("PXN:", 0) == 0;
    bool is_step  = hub_name.rfind("STEP:", 0) == 0;
    bool is_push1 = hub_name.rfind("PUSH1:", 0) == 0;
    bool is_push2 = hub_name.rfind("PUSH2:", 0) == 0;
    if (!is_pxn && !is_step && !is_push1 && !is_push2) return false;

    // Collect non-hub opening pushes and rook moves from `target`
    vector<tuple<int,int,Color>> rem_caps;
    for (int i = 0; i < (int)all_caps.size(); i++) if (i != hub_cap_idx) rem_caps.push_back(all_caps[i]);

    const pair<int,int> OSTEPS[6] = {{8,16},{13,21},{15,23},{48,40},{53,45},{55,47}};
    uint64_t t_wp = target.pieces(WHITE, PAWN), t_bp = target.pieces(BLACK, PAWN);
    uint64_t skip_step = 0;
    for (auto [ef, et, ec] : extra_pushes) skip_step |= (1ULL << ef) | (1ULL << et);
    uint64_t cap_ft = 0;
    for (auto [cf, ct, cc] : all_caps) cap_ft |= (1ULL << cf) | (1ULL << ct);
    vector<tuple<int,int,Color>> open_pushes;
    for (int j = 0; j < 6; j++) {
        int fr = OSTEPS[j].first, to = OSTEPS[j].second;
        Color pc = (j < 3) ? WHITE : BLACK;
        uint64_t tp = (pc == WHITE) ? t_wp : t_bp;
        if ((cap_ft & (1ULL << fr)) || (cap_ft & (1ULL << to)) || (skip_step & (1ULL << fr))) continue;
        if (!(tp & (1ULL << fr)) && (tp & (1ULL << to))) open_pushes.push_back({fr, to, pc});
    }
    vector<tuple<int,int,Color>> rook_mvs;
    const int R_HOME[4] = {A8, H8, A1, H1};
    const Color R_COL[4] = {BLACK, BLACK, WHITE, WHITE};
    for (int j = 0; j < 4; j++) {
        uint64_t tr = target.pieces(R_COL[j], ROOK);
        if (tr & (1ULL << R_HOME[j])) continue;
        int c1 = R_HOME[j] ^ 1, c2 = R_HOME[j] ^ 8;
        if (tr & (1ULL << c1)) rook_mvs.push_back({R_HOME[j], c1, R_COL[j]});
        else if (tr & (1ULL << c2)) rook_mvs.push_back({R_HOME[j], c2, R_COL[j]});
    }

    // M4 5-cycles (KQkq-safe!) for vacated home squares:
    auto get_odd_cycle = [&](int vac_sq) -> pair<Color, vector<pair<int,int>>> {
        switch (vac_sq) {
            case B2: return {WHITE, {{C1,B2},{B2,C3},{C3,D4},{D4,B2},{B2,C1}}};
            case C2: return {WHITE, {{D1,C2},{C2,C3},{C3,C4},{C4,C2},{C2,D1}}};
            case D2: return {WHITE, {{D1,D2},{D2,C3},{C3,B4},{B4,D2},{D2,D1}}};
            case E2: return {WHITE, {{F1,E2},{E2,D3},{D3,C4},{C4,E2},{E2,F1}}};
            case G2: return {WHITE, {{F1,G2},{G2,F3},{F3,E4},{E4,G2},{G2,F1}}};
            case B7: return {BLACK, {{C8,B7},{B7,C6},{C6,D5},{D5,B7},{B7,C8}}};
            case C7: return {BLACK, {{D8,C7},{C7,C6},{C6,C5},{C5,C7},{C7,D8}}};
            case D7: return {BLACK, {{D8,D7},{D7,C6},{C6,B5},{B5,D7},{D7,D8}}};
            case E7: return {BLACK, {{F8,E7},{E7,D6},{D6,C5},{C5,E7},{E7,F8}}};
            case G7: return {BLACK, {{F8,G7},{G7,F6},{F6,E5},{E5,G7},{G7,F8}}};
            default: return {WHITE, {}};
        }
    };

    auto verify_game = [&](Color starter, const vector<string>& mvs) -> bool {
        Position p = Position::startpos();
        p.turn = starter;
        for (const string& u : mvs) {
            Move m = Move::from_uci(u);
            if (!p.is_legal(m)) return false;
            p = p.push(m);
            if (p.halfmove_clock >= 150) return false;
        }
        return p.turn == target.turn && (p.castling & req) == req &&
               !p.has_legal_en_passant() && boards_equal(p, target);
    };

    // Build ONE game for a given `starter` (WHITE or BLACK) with `variant in {0, 1}` (parity flip!), `kn_swap in 0..3`, `cap_ord`, `defer_mode`!
    auto build_for_starter = [&](Color starter, vector<string>& out_mvs) -> bool {
        vector<vector<int>> cap_ords;
        if (rem_caps.size() <= 1) { vector<int> o(rem_caps.size()); iota(o.begin(), o.end(), 0); cap_ords.push_back(o); }
        else if (rem_caps.size() == 2) cap_ords = {{0,1},{1,0}};
        else cap_ords = {{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};

        for (int variant = 0; variant < 2; variant++) {
            for (const auto& co : cap_ords) {
                for (int sw = 0; sw < 4; sw++) {
                    for (int defer_last = 0; defer_last < 3; defer_last++) {
                        // defer_last: 0 = hub first, then pushes/rooks, then rem_caps
                        //             1 = hub first, then rem_caps, then pushes/rooks
                        //             2 = pushes/rooks + rem_caps FIRST (after parking pocket!), then hub cap/step (+ odd cycle) LAST!
                        Position sp = Position::startpos(); sp.turn = starter;
                        PlanCtx ctx;
                        if (!ctx.init(sp, req, sw)) continue;
                        if (!ctx.evacuate_home_knights()) continue;

                        vector<bool> rdone(rook_mvs.size(), false);
                        vector<bool> pdone(open_pushes.size(), false);

                        auto vacate_corner_rook = [&](int csq) -> bool {
                            for (size_t ri = 0; ri < rook_mvs.size(); ri++) {
                                if (rdone[ri]) continue;
                                auto [rf, rt, rc] = rook_mvs[ri];
                                if (rf == csq) {
                                    if (abs(rt - rf) == 8 && ctx.cur.has_piece(rt) && ctx.cur.piece_type_at(rt) == PAWN) {
                                        for (size_t pi = 0; pi < open_pushes.size(); pi++) {
                                            if (!pdone[pi] && get<0>(open_pushes[pi]) == rt) {
                                                auto [pf, pt, pc] = open_pushes[pi];
                                                if (!ctx.evacuate_sq(pt, 1ULL << pf)) return false;
                                                if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) return false;
                                                pdone[pi] = true; break;
                                            }
                                        }
                                    }
                                    if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                                    if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                                    rdone[ri] = true;
                                }
                            }
                            return true;
                        };

                        bool ok = true;
                        for (auto [csq, ccol] : base_corners) {
                            if (!vacate_corner_rook(csq)) { ok = false; break; }
                            auto& kv = (ccol == WHITE) ? ctx.wn : ctx.bn;
                            int pk = -1; for (int j = 0; j < (int)kv.size(); j++) if (!kv[j].second) { pk = j; break; }
                            if (pk < 0 || !ctx.route_kn(ccol, pk, csq, 0)) { ok = false; break; }
                            kv[pk].second = true;
                        }
                        if (!ok) continue;

                        auto do_pxn_cap = [&](int cf, int ct, Color pc, uint64_t av = 0) -> bool {
                            Color vc = (pc == WHITE) ? BLACK : WHITE;
                            auto& kv = (vc == WHITE) ? ctx.wn : ctx.bn;
                            int vi = -1; for (int j = (int)kv.size() - 1; j >= 0; j--) if (!kv[j].second && kv[j].first >= 0) { vi = j; break; }
                            if (vi < 0) return false;
                            if (!ctx.route_kn(vc, vi, ct, av, true)) return false;
                            if (ctx.cur.turn != pc) {
                                if (ctx.cur.in_check()) return false;
                                if (!ctx.shuttle_color(ctx.cur.turn, av | (1ULL << cf) | (1ULL << ct))) return false;
                            }
                            if (!ctx.push_mv(cf, ct)) return false;
                            kv[vi] = {-1, true};
                            return true;
                        };

                        auto park_pocket = [&]() -> bool {
                            if (!vacate_corner_rook(pocket_sq)) return false;
                            if (ctx.cur.has_piece(pocket_sq)) return false;
                            auto& kv = (pocket_col == WHITE) ? ctx.wn : ctx.bn;
                            int pk = -1; for (int j = 0; j < (int)kv.size(); j++) if (!kv[j].second && kv[j].first >= 0) { pk = j; break; }
                            if (pk < 0 || !ctx.route_kn(pocket_col, pk, pocket_sq, 0)) return false;
                            kv[pk].second = true;
                            return true;
                        };

                        auto flush_pushes_rooks = [&]() -> bool {
                            for (size_t pi = 0; pi < open_pushes.size(); pi++) {
                                if (pdone[pi]) continue;
                                auto [pf, pt, pc] = open_pushes[pi];
                                if (!ctx.evacuate_sq(pt, 1ULL << pf)) return false;
                                if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) return false;
                                pdone[pi] = true;
                            }
                            for (size_t ri = 0; ri < rook_mvs.size(); ri++) {
                                if (rdone[ri]) continue;
                                auto [rf, rt, rc] = rook_mvs[ri];
                                if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                                if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                                rdone[ri] = true;
                            }
                            return true;
                        };

                        // Special: `PUSH1:f3` / `PUSH1:f6` with unreserved `Rh1` / `Rh8` 3-cycle (`h1-h3-h2-h1` / `h8-h6-h7-h8`) when `N@h1` / `n@h8`!
                        if (is_push1 && (hub_name == "PUSH1:f3" || hub_name == "PUSH1:f6")) {
                            bool is_w_p = (hub_name == "PUSH1:f3");
                            int pf = is_w_p ? F2 : F7, pt = is_w_p ? F3 : F6;
                            Color hcol = is_w_p ? WHITE : BLACK;
                            int r_h = is_w_p ? H1 : H8, r_m1 = is_w_p ? H3 : H6, r_m2 = is_w_p ? H2 : H7;
                            uint8_t r_cr = is_w_p ? CR_WK : CR_BK;
                            if (!(req & r_cr)) {
                                // Execute `f2-f3` (or `f7-f6`), then execute all `rem_caps` (vacating `h2` / `h7`!), then optional rook 3-cycle `h1-h3-h2-h1`, then rooks + pushes + park pocket (via `f2`/`f7`!)
                                if (!ctx.evacuate_sq(pt, 1ULL << pf)) continue;
                                if (!ctx.do_as(hcol, pf, pt, (1ULL << pf) | (1ULL << pt))) continue;
                                for (int idx : co) {
                                    auto [cf, ct, cc] = rem_caps[idx];
                                    if (!do_pxn_cap(cf, ct, cc)) { ok = false; break; }
                                }
                                if (!ok) continue;
                                if (variant == 1 && !ctx.cur.has_piece(r_m1) && !ctx.cur.has_piece(r_m2)) {
                                    if (!ctx.do_as(hcol, r_h, r_m1, (1ULL << r_h) | (1ULL << r_m1))) continue;
                                    if (!ctx.do_as(hcol, r_m1, r_m2, (1ULL << r_m1) | (1ULL << r_m2))) continue;
                                    if (!ctx.do_as(hcol, r_m2, r_h, (1ULL << r_m2) | (1ULL << r_h))) continue;
                                }
                                if (!flush_pushes_rooks()) continue;
                                if (!park_pocket()) continue;
                                if (ctx.sh_at_v[(int)ctx.cur.turn] && !ctx.sh_at_v[1 - (int)ctx.cur.turn] && ctx.cur.turn != target.turn) {
                                    int ci = (int)ctx.cur.turn;
                                    if (!ctx.cur.has_piece(ctx.sh_u[ci]) && ctx.push_mv(ctx.sh_v[ci], ctx.sh_u[ci])) ctx.sh_at_v[ci] = false;
                                }
                                if (ctx.cur.turn == target.turn && boards_equal(ctx.cur, target) &&
                                    (ctx.cur.castling & req) == req && !ctx.cur.has_legal_en_passant()) {
                                    if (verify_game(starter, ctx.mvs)) { out_mvs = std::move(ctx.mvs); return true; }
                                }
                                continue;
                            }
                        }

                        // `defer_last == 2`: park pocket (when possible BEFORE hub), run pushes/rooks + rem_caps FIRST (keeping last rem_cap's victim alive if needed!), then hub cap/step (+ odd cycle) LAST!
                        if (defer_last == 2) {
                            // Helper: run all rem_caps except the last one (when last rem_cap is enemy color of `hcol`, stage hub victim BEFORE last rem_cap so `hcol` still has a knight shuttle!)
                            if (is_pxn) {
                                int cf = parse_square(hub_name.substr(4, 2)), ct = parse_square(hub_name.substr(6, 2));
                                Color hcol = (sq_rank(ct) > sq_rank(cf)) ? WHITE : BLACK;
                                Color hvic = (hcol == WHITE) ? BLACK : WHITE;
                                if (!park_pocket()) continue;
                                if (!flush_pushes_rooks()) continue;
                                if (!co.empty() && get<2>(rem_caps[co.back()]) != hcol) {
                                    // 3-ply interleaved finale: run earlier rem_caps, stage hub victim on `ct` while last rem_cap's victim (`hcol`) is STILL ALIVE,
                                    // then `last_rem_vic -> last_ct`, `last_rem_cap`, `cf x ct` (`hcol` LAST!)
                                    for (size_t ci = 0; ci + 1 < co.size(); ci++) {
                                        auto [rcf, rct, rcc] = rem_caps[co[ci]];
                                        if (!do_pxn_cap(rcf, rct, rcc)) { ok = false; break; }
                                    }
                                    if (!ok) continue;
                                    auto& kv_h = (hvic == WHITE) ? ctx.wn : ctx.bn;
                                    int hvi = -1; for (int j = (int)kv_h.size() - 1; j >= 0; j--) if (!kv_h[j].second && kv_h[j].first >= 0) { hvi = j; break; }
                                    if (hvi < 0 || !ctx.route_kn(hvic, hvi, ct, (1ULL << get<0>(rem_caps[co.back()])) | (1ULL << get<1>(rem_caps[co.back()])), true)) continue;
                                    kv_h[hvi].second = true;
                                    auto [lcf, lct, lcc] = rem_caps[co.back()];
                                    if (!do_pxn_cap(lcf, lct, lcc, (1ULL << cf) | (1ULL << ct))) continue;
                                    if (ctx.cur.turn != hcol) continue;
                                    if (!ctx.push_mv(cf, ct)) continue;
                                    kv_h[hvi] = {-1, true};
                                } else {
                                    for (int idx : co) {
                                        auto [rcf, rct, rcc] = rem_caps[idx];
                                        if (!do_pxn_cap(rcf, rct, rcc)) { ok = false; break; }
                                    }
                                    if (!ok) continue;
                                    if (!do_pxn_cap(cf, ct, hcol)) continue;
                                }
                                if (variant == 1) {
                                    auto [ccol, cyc] = get_odd_cycle(cf);
                                    if (cyc.empty()) continue;
                                    for (auto [u, v] : cyc) {
                                        if (!ctx.evacuate_sq(v, 1ULL << u)) { ok = false; break; }
                                        if (!ctx.do_as(ccol, u, v, (1ULL << u) | (1ULL << v))) { ok = false; break; }
                                    }
                                    if (!ok) continue;
                                }
                            } else if (is_step) {
                                int sf = parse_square(hub_name.substr(5, 2)), dt = parse_square(hub_name.substr(7, 2));
                                Color hcol = (sq_rank(dt) > sq_rank(sf)) ? WHITE : BLACK;
                                Color hvic = (hcol == WHITE) ? BLACK : WHITE;
                                int dir = (hcol == WHITE) ? 1 : -1;
                                int p_home = sf - 8 * dir, mid_cap = dt - 8 * dir;
                                if (variant == 0) {
                                    // Path A: push `p_home -> sf`, park pocket, flush pushes/rooks, stage hub victim on `dt` BEFORE last rem_cap, then `last_rem_cap`, `sf x dt` LAST!
                                    if (!ctx.evacuate_sq(sf, 1ULL << p_home)) continue;
                                    if (!ctx.do_as(hcol, p_home, sf, (1ULL << p_home) | (1ULL << sf))) continue;
                                    if (!park_pocket()) continue;
                                    if (!flush_pushes_rooks()) continue;
                                    if (!co.empty() && get<2>(rem_caps[co.back()]) != hcol) {
                                        for (size_t ci = 0; ci + 1 < co.size(); ci++) {
                                            auto [rcf, rct, rcc] = rem_caps[co[ci]];
                                            if (!do_pxn_cap(rcf, rct, rcc)) { ok = false; break; }
                                        }
                                        if (!ok) continue;
                                        auto& kv_h = (hvic == WHITE) ? ctx.wn : ctx.bn;
                                        int hvi = -1; for (int j = (int)kv_h.size() - 1; j >= 0; j--) if (!kv_h[j].second && kv_h[j].first >= 0) { hvi = j; break; }
                                        if (hvi < 0 || !ctx.route_kn(hvic, hvi, dt, (1ULL << get<0>(rem_caps[co.back()])) | (1ULL << get<1>(rem_caps[co.back()])), true)) continue;
                                        kv_h[hvi].second = true;
                                        auto [lcf, lct, lcc] = rem_caps[co.back()];
                                        if (!do_pxn_cap(lcf, lct, lcc, (1ULL << sf) | (1ULL << dt))) continue;
                                        if (ctx.cur.turn != hcol) continue;
                                        if (!ctx.push_mv(sf, dt)) continue;
                                        kv_h[hvi] = {-1, true};
                                    } else {
                                        for (int idx : co) {
                                            auto [rcf, rct, rcc] = rem_caps[idx];
                                            if (!do_pxn_cap(rcf, rct, rcc)) { ok = false; break; }
                                        }
                                        if (!ok) continue;
                                        if (!do_pxn_cap(sf, dt, hcol)) continue;
                                    }
                                } else {
                                    // Path B (Lemma 3.1 opposite parity!):
                                    // If `pocket_sq == p_home` (e.g. h2/a2/h7/a7): capture `p_home x mid_cap` FIRST, THEN park pocket!
                                    // Otherwise (e.g. corner `h1/a1/h8/a8` sealed by `mid_cap`!): park pocket FIRST, THEN capture `p_home x mid_cap`!
                                    if (pocket_sq == p_home) {
                                        if (!do_pxn_cap(p_home, mid_cap, hcol)) continue;
                                        if (!park_pocket()) continue;
                                    } else {
                                        if (!park_pocket()) continue;
                                        if (!do_pxn_cap(p_home, mid_cap, hcol)) continue;
                                    }
                                    if (!flush_pushes_rooks()) continue;
                                    for (int idx : co) {
                                        auto [rcf, rct, rcc] = rem_caps[idx];
                                        if (!do_pxn_cap(rcf, rct, rcc, (1ULL << mid_cap) | (1ULL << dt))) { ok = false; break; }
                                    }
                                    if (!ok) continue;
                                    if (!ctx.evacuate_sq(dt, 1ULL << mid_cap)) continue;
                                    if (!ctx.do_as(hcol, mid_cap, dt, (1ULL << mid_cap) | (1ULL << dt))) continue;
                                }
                            } else if (is_push1) {
                                int pt = parse_square(hub_name.substr(6, 2));
                                Color hcol = (sq_rank(pt) == 2) ? WHITE : BLACK;
                                int pf = (hcol == WHITE) ? (pt - 8) : (pt + 8);
                                if (!park_pocket()) continue;
                                if (!flush_pushes_rooks()) continue;
                                for (int idx : co) {
                                    auto [rcf, rct, rcc] = rem_caps[idx];
                                    if (!do_pxn_cap(rcf, rct, rcc)) { ok = false; break; }
                                }
                                if (!ok) continue;
                                if (!ctx.evacuate_sq(pt, 1ULL << pf)) continue;
                                if (!ctx.do_as(hcol, pf, pt, (1ULL << pf) | (1ULL << pt))) continue;
                                if (variant == 1) {
                                    auto [ccol, cyc] = get_odd_cycle(pf);
                                    if (cyc.empty()) continue;
                                    for (auto [u, v] : cyc) {
                                        if (!ctx.evacuate_sq(v, 1ULL << u)) { ok = false; break; }
                                        if (!ctx.do_as(ccol, u, v, (1ULL << u) | (1ULL << v))) { ok = false; break; }
                                    }
                                    if (!ok) continue;
                                }
                            } else {
                                continue;
                            }
                            if (ctx.sh_at_v[(int)ctx.cur.turn] && !ctx.sh_at_v[1 - (int)ctx.cur.turn] && ctx.cur.turn != target.turn) {
                                int ci = (int)ctx.cur.turn;
                                if (!ctx.cur.has_piece(ctx.sh_u[ci]) && ctx.push_mv(ctx.sh_v[ci], ctx.sh_u[ci])) ctx.sh_at_v[ci] = false;
                            }
                            if (ctx.cur.turn == target.turn && boards_equal(ctx.cur, target) &&
                                (ctx.cur.castling & req) == req && !ctx.cur.has_legal_en_passant()) {
                                if (verify_game(starter, ctx.mvs)) { out_mvs = std::move(ctx.mvs); return true; }
                            }
                            continue;
                        }

                        // 2) Execute hub-specific pocket-first + parity-flip gadget!
                        if (is_step) {
                            // `STEP:<sf><dt>` (e.g. a3b4, h3g4, f3e4, f3g4 + J)
                            int sf = parse_square(hub_name.substr(5, 2)), dt = parse_square(hub_name.substr(7, 2));
                            Color hcol = (sq_rank(dt) > sq_rank(sf)) ? WHITE : BLACK;
                            int dir = (hcol == WHITE) ? 1 : -1;
                            int p_home = sf - 8 * dir;
                            int mid_cap = dt - 8 * dir;
                            if (variant == 0) {
                                // Path A: push `p_home -> sf`, park pocket, capture `sf x dt`!
                                if (!ctx.evacuate_sq(sf, 1ULL << p_home)) continue;
                                if (!ctx.do_as(hcol, p_home, sf, (1ULL << p_home) | (1ULL << sf))) continue;
                                if (!park_pocket()) continue;
                                if (!do_pxn_cap(sf, dt, hcol)) continue;
                            } else {
                                // Path B (Lemma 3.1 opposite parity!): capture `p_home x mid_cap`, park pocket, push `mid_cap -> dt`!
                                if (!do_pxn_cap(p_home, mid_cap, hcol)) continue;
                                if (!park_pocket()) continue;
                                if (!ctx.evacuate_sq(dt, 1ULL << mid_cap)) continue;
                                if (!ctx.do_as(hcol, mid_cap, dt, (1ULL << mid_cap) | (1ULL << dt))) continue;
                            }
                        } else if (is_push2) {
                            // `PUSH2:<dt>` (e.g. g5 sealing h7!)
                            int dt = parse_square(hub_name.substr(6, 2));
                            Color hcol = (sq_rank(dt) == 3) ? WHITE : BLACK;
                            int dir = (hcol == WHITE) ? 1 : -1;
                            int p_home = dt - 16 * dir, p_mid = dt - 8 * dir;
                            // If `pocket_sq` is currently occupied by a home pawn (e.g. `h7` vacated by `h7-h6` or `h7xg6`), vacate it FIRST!
                            if (ctx.cur.has_piece(pocket_sq) && ctx.cur.piece_type_at(pocket_sq) == PAWN) {
                                bool vac = false;
                                for (size_t pi = 0; pi < open_pushes.size(); pi++) {
                                    if (!pdone[pi] && get<0>(open_pushes[pi]) == pocket_sq) {
                                        auto [pf, pt, pc] = open_pushes[pi];
                                        if (!ctx.evacuate_sq(pt, 1ULL << pf)) { ok = false; break; }
                                        if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) { ok = false; break; }
                                        pdone[pi] = true; vac = true; break;
                                    }
                                }
                                if (!ok) continue;
                                if (!vac) {
                                    for (size_t ci = 0; ci < rem_caps.size(); ci++) {
                                        auto [cf, ct, cc] = rem_caps[ci];
                                        if (cf == pocket_sq) {
                                            if (!do_pxn_cap(cf, ct, cc)) { ok = false; break; }
                                            // mark this cap done by erasing from a local cap list below
                                            vac = true; break;
                                        }
                                    }
                                }
                                if (!ok || !vac) continue;
                            }
                            if (!park_pocket()) continue;
                            if (variant == 0) {
                                if (!ctx.evacuate_sq(p_mid, 1ULL << p_home) || !ctx.evacuate_sq(dt, 1ULL << p_home)) continue;
                                if (!ctx.do_as(hcol, p_home, dt, (1ULL << p_home) | (1ULL << dt))) continue;
                            } else {
                                if (!ctx.evacuate_sq(p_mid, 1ULL << p_home)) continue;
                                if (!ctx.do_as(hcol, p_home, p_mid, (1ULL << p_home) | (1ULL << p_mid))) continue;
                                if (!ctx.evacuate_sq(dt, 1ULL << p_mid)) continue;
                                if (!ctx.do_as(hcol, p_mid, dt, (1ULL << p_mid) | (1ULL << dt))) continue;
                            }
                        } else if (is_pxn || is_push1) {
                            int vac_sq = -1;
                            if (is_pxn) {
                                int cf = parse_square(hub_name.substr(4, 2)), ct = parse_square(hub_name.substr(6, 2));
                                Color hcol = (sq_rank(ct) > sq_rank(cf)) ? WHITE : BLACK;
                                vac_sq = cf;
                                if (!park_pocket()) continue;
                                if (!do_pxn_cap(cf, ct, hcol)) continue;
                            } else {
                                int pt = parse_square(hub_name.substr(6, 2));
                                Color hcol = (sq_rank(pt) == 2) ? WHITE : BLACK;
                                int pf = (hcol == WHITE) ? (pt - 8) : (pt + 8);
                                vac_sq = pf;
                                if (!park_pocket()) continue;
                                if (!ctx.evacuate_sq(pt, 1ULL << pf)) continue;
                                if (!ctx.do_as(hcol, pf, pt, (1ULL << pf) | (1ULL << pt))) continue;
                            }
                            if (variant == 1) {
                                auto [ccol, cyc] = get_odd_cycle(vac_sq);
                                if (cyc.empty()) continue;
                                for (auto [u, v] : cyc) {
                                    if (!ctx.evacuate_sq(v, 1ULL << u)) { ok = false; break; }
                                    if (!ctx.do_as(ccol, u, v, (1ULL << u) | (1ULL << v))) { ok = false; break; }
                                }
                                if (!ok) continue;
                            }
                        }

                        // 3) Execute remaining open_pushes, rook_moves, and remaining P x N captures!
                        // Filter out any cap already executed above (for `PUSH2` vacating `pocket_sq`)
                        vector<tuple<int,int,Color>> left_caps;
                        for (int idx : co) {
                            auto [cf, ct, cc] = rem_caps[idx];
                            if (ctx.cur.pieces(cc, PAWN) & (1ULL << cf)) left_caps.push_back({cf, ct, cc});
                        }
                        if (defer_last == 0) {
                            for (size_t pi = 0; pi < open_pushes.size(); pi++) {
                                if (pdone[pi]) continue;
                                auto [pf, pt, pc] = open_pushes[pi];
                                if (!ctx.evacuate_sq(pt, 1ULL << pf)) { ok = false; break; }
                                if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) { ok = false; break; }
                                pdone[pi] = true;
                            }
                            if (!ok) continue;
                            for (size_t ri = 0; ri < rook_mvs.size(); ri++) {
                                if (rdone[ri]) continue;
                                auto [rf, rt, rc] = rook_mvs[ri];
                                if (!ctx.evacuate_sq(rt, 1ULL << rf)) { ok = false; break; }
                                if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) { ok = false; break; }
                                rdone[ri] = true;
                            }
                            if (!ok) continue;
                            for (auto [cf, ct, cc] : left_caps) {
                                if (!do_pxn_cap(cf, ct, cc)) { ok = false; break; }
                            }
                            if (!ok) continue;
                        } else {
                            // Execute all caps FIRST, then pushes & rooks!
                            for (auto [cf, ct, cc] : left_caps) {
                                if (!do_pxn_cap(cf, ct, cc)) { ok = false; break; }
                            }
                            if (!ok) continue;
                            for (size_t pi = 0; pi < open_pushes.size(); pi++) {
                                if (pdone[pi]) continue;
                                auto [pf, pt, pc] = open_pushes[pi];
                                if (!ctx.evacuate_sq(pt, 1ULL << pf)) { ok = false; break; }
                                if (!ctx.do_as(pc, pf, pt, (1ULL << pf) | (1ULL << pt))) { ok = false; break; }
                                pdone[pi] = true;
                            }
                            if (!ok) continue;
                            for (size_t ri = 0; ri < rook_mvs.size(); ri++) {
                                if (rdone[ri]) continue;
                                auto [rf, rt, rc] = rook_mvs[ri];
                                if (!ctx.evacuate_sq(rt, 1ULL << rf)) { ok = false; break; }
                                if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) { ok = false; break; }
                                rdone[ri] = true;
                            }
                            if (!ok) continue;
                        }
                        if (ctx.sh_at_v[(int)ctx.cur.turn] && !ctx.sh_at_v[1 - (int)ctx.cur.turn] && ctx.cur.turn != target.turn) {
                            int ci = (int)ctx.cur.turn;
                            if (!ctx.cur.has_piece(ctx.sh_u[ci]) && ctx.push_mv(ctx.sh_v[ci], ctx.sh_u[ci]))
                                ctx.sh_at_v[ci] = false;
                        }
                        if (ctx.cur.turn == target.turn && boards_equal(ctx.cur, target) &&
                            (ctx.cur.castling & req) == req && !ctx.cur.has_legal_en_passant()) {
                            if (verify_game(starter, ctx.mvs)) { out_mvs = std::move(ctx.mvs); return true; }
                        }
                    }
                }
            }
        }
        return false;
    };

    vector<string> wm, bm;
    return build_for_starter(WHITE, wm) && build_for_starter(BLACK, bm);
}

// Fast integer-indexed BFS prover for 1-free-knight component!
static tuple<long long, long long, long long, long long> prove_1kn_component(
    const HubLibrary& lib, const vector<Position>& frames, uint8_t req, Color surv_col,
    const string& hub_name, const vector<tuple<int,int,Color>>& caps, int hub_cap_idx,
    const vector<tuple<int,int,Color>>& extra_pushes, const vector<pair<int,Color>>& corners,
    bool check_in_chk = true, vector<pair<int,int>>* out_sealed_corners = nullptr
) {
    int F = (int)frames.size();
    auto fedges = build_frame_edges(frames, req);
    vector<uint64_t> focc(F);
    for (int i = 0; i < F; i++) focc[i] = frames[i].occ_all;

    Color opp_col = (surv_col == WHITE) ? BLACK : WHITE;
    uint64_t opp_chk = knight_attacks((opp_col == WHITE) ? E1 : E8);

    int N = F * 64 * 2;
    vector<uint8_t> vis(N, 0);
    auto sid = [&](int fi, int k, int t) { return ((fi * 64) + k) * 2 + t; };
    queue<int> q;
    long long seeds = 0, retro_imp = 0;

    auto try_seed = [&](int fi, int k, Color turn) -> bool {
        int id = sid(fi, k, (int)turn);
        if (vis[id]) return true;
        Position T = frames[fi];
        T.put_piece(k, surv_col, KNIGHT);
        T.turn = turn; T.castling = req; T.ep_square = NO_SQ;
        auto dyn_corners = corners;
        bool is_sealed = ((knight_attacks(k) & ~T.occ_all & ~opp_chk) == 0);
        if (is_sealed && (sq_rank(k) == 0 || sq_rank(k) == 7)) {
            dyn_corners.push_back({k, surv_col});
        }
        SimplePlanTask task = build_16p_task(hub_name, T, req, caps, hub_cap_idx, extra_pushes, dyn_corners);
        Color it; vector<string> suf;
        if (execute_simple_plan(lib, task, it, suf)) {
            verify_full_from_startpos(lib, hub_name, it, suf, T, req);
            vis[id] = 1; q.push(id); seeds++;
            return true;
        }
        if (solve_pocket_from_startpos(T, req, hub_name, caps, hub_cap_idx, extra_pushes, corners, k, surv_col)) {
            vis[id] = 1; q.push(id); seeds++;
            return true;
        }
        return false;
    };

    auto run_bfs = [&]() {
        while (!q.empty()) {
            int id = q.front(); q.pop();
            int t = id & 1; int tmp = id >> 1;
            int k = tmp & 63; int fi = tmp >> 6;
            uint64_t occ = focc[fi] | (1ULL << k);
            for (const auto& e : fedges[fi][t]) {
                if (k == e.to || k == e.from) continue;
                int nid = sid(e.nf, k, 1 - t);
                if (!vis[nid]) { vis[nid] = 1; q.push(nid); }
            }
            if (t == (int)surv_col) {
                uint64_t atk = knight_attacks(k) & ~occ & ~opp_chk;
                while (atk) {
                    int nk = std::countr_zero(atk); atk &= atk - 1;
                    int nid = sid(fi, nk, 1 - t);
                    if (!vis[nid]) { vis[nid] = 1; q.push(nid); }
                }
            }
        }
    };

    // Seed BOTH turns from minimal frame!
    for (Color turn : {WHITE, BLACK}) {
        bool ok = false;
        for (int fi = 0; fi < F && !ok; fi++) {
            for (int k : {D4, E4, D5, E5, C4, F4, C5, F5, B4, G4, B5, G5, A4, H4, A5, H5}) {
                if ((focc[fi] & (1ULL << k)) || (opp_chk & (1ULL << k))) continue;
                if (try_seed(fi, k, turn)) { ok = true; break; }
            }
        }
    }
    run_bfs();

    long long proved = 0, miss = 0;
    set<pair<int,int>> sc_seen;
    for (int fi = 0; fi < F; fi++) {
        for (int k = 0; k < 64; k++) {
            if (focc[fi] & (1ULL << k)) continue;
            if (opp_chk & (1ULL << k)) {
                if (!check_in_chk) continue;
                uint64_t pre = knight_attacks(k) & ~focc[fi] & ~opp_chk;
                bool ok = false;
                while (pre) {
                    int pk = std::countr_zero(pre); pre &= pre - 1;
                    if (vis[sid(fi, pk, (int)surv_col)]) { ok = true; break; }
                }
                if (ok) proved++; else miss++;
            } else {
                // If `out_sealed_corners` is requested (for UNRES_H kind=4), defer ANY corner `k in {a8,h8,a1,h1}` that has an unvisited turn
                // (including `fl=1`/`fu=1` where `f2`/`f7` is empty so `turn=W/B` parity-locks!) to P4-locked Depth-1 closure!
                if (out_sealed_corners && (k == A8 || k == H8 || k == A1 || k == H1)) {
                    for (int t = 0; t < 2; t++) {
                        if (!vis[sid(fi, k, t)]) {
                            Position Tm = frames[fi]; Tm.put_piece(k, surv_col, KNIGHT); Tm.turn = (Color)t; Tm.castling = req;
                            if (!is_retrograde_impossible(Tm, req) && try_seed(fi, k, (Color)t)) run_bfs();
                        }
                    }
                    if (!vis[sid(fi, k, 0)] || !vis[sid(fi, k, 1)]) {
                        if (sc_seen.insert({fi, k}).second) out_sealed_corners->push_back({fi, k});
                        continue;
                    }
                    proved += 2;
                    continue;
                }
                for (int t = 0; t < 2; t++) {
                    if (!vis[sid(fi, k, t)]) {
                        Position Tm = frames[fi]; Tm.put_piece(k, surv_col, KNIGHT); Tm.turn = (Color)t; Tm.castling = req;
                        if (is_retrograde_impossible(Tm, req)) { retro_imp++; continue; }
                        if (try_seed(fi, k, (Color)t)) run_bfs();
                    }
                    if (vis[sid(fi, k, t)]) proved++; else miss++;
                }
            }
        }
    }
    return {proved, seeds, retro_imp, miss};
}

static tuple<long long, long long, long long, long long> prove_depth0_job(
    const HubLibrary& lib, const Job16p& job, vector<pair<int,int>>* out_sealed_corners = nullptr
) {
    uint8_t req = req_cr(job.tu, job.tl);
    vector<pair<int,Color>> corners;
    if (job.c1 >= 0) corners.push_back({job.c1, job.z1 ? WHITE : BLACK});
    if (job.c2 >= 0) corners.push_back({job.c2, job.z2 ? WHITE : BLACK});

    if (!job.has_free_kn) {
        int F = (int)job.frames.size();
        auto fedges = build_frame_edges(job.frames, req);
        vector<uint8_t> vis(F * 2, 0);
        queue<int> q;
        long long seeds = 0, retro_imp = 0, miss = 0;
        auto try_seed = [&](int fi, Color turn) -> bool {
            int id = fi * 2 + (int)turn;
            if (vis[id]) return true;
            Position T = job.frames[fi];
            T.turn = turn; T.castling = req; T.ep_square = NO_SQ;
            assert(T.piece_count() == 29 && !T.in_check());
            SimplePlanTask task = build_16p_task(job.hub_name, T, req, job.caps, job.hub_cap_idx, {}, corners);
            Color it; vector<string> suf;
            if (!execute_simple_plan(lib, task, it, suf)) return false;
            verify_full_from_startpos(lib, job.hub_name, it, suf, T, req);
            vis[id] = 1; q.push(id); seeds++;
            return true;
        };
        auto run_bfs = [&]() {
            while (!q.empty()) {
                int id = q.front(); q.pop();
                int fi = id >> 1, t = id & 1;
                for (const auto& e : fedges[fi][t]) {
                    int nid = e.nf * 2 + (1 - t);
                    if (!vis[nid]) { vis[nid] = 1; q.push(nid); }
                }
            }
        };
        for (int fi = 0; fi < F; fi++) {
            for (int t = 0; t < 2; t++) {
                if (!vis[fi * 2 + t]) {
                    Position Tm = job.frames[fi]; Tm.turn = (Color)t; Tm.castling = req;
                    if (is_retrograde_impossible(Tm, req)) { retro_imp++; continue; }
                    if (try_seed(fi, (Color)t)) run_bfs();
                }
            }
        }
        long long proved = 0;
        for (int fi = 0; fi < F; fi++) {
            for (int t = 0; t < 2; t++) {
                int id = fi * 2 + t;
                if (vis[id]) proved++;
                else {
                    Position Tm = job.frames[fi]; Tm.turn = (Color)t; Tm.castling = req;
                    if (!is_retrograde_impossible(Tm, req)) miss++;
                }
            }
        }
        return {proved, seeds, retro_imp, miss};
    }

    return prove_1kn_component(lib, job.frames, req, job.surv_col, job.hub_name,
                               job.caps, job.hub_cap_idx, {}, corners, true, out_sealed_corners);
}

struct C4Audit {
    long long total_caps = 0, pxp_caps = 0, ep_caps = 0, lose_castles = 0;
    int min_nb = 99, min_lp = 99;
    map<array<int,7>, long long> sig_counts;
    void record(const Position& before, const Move& mv) {
        assert(before.is_legal(mv) && before.is_capture(mv));
        bool is_ep = before.is_en_passant(mv);
        bool is_pxp = (before.piece_type_at(mv.from) == PAWN) &&
                      (is_ep || before.piece_type_at(mv.to) == PAWN);
        Position after = before.push(mv);
        assert(after.piece_count() == 28);
        PawnSig sig = compute_pawn_sig(after);
        total_caps++;
        if (is_pxp) pxp_caps++;
        if (is_ep) ep_caps++;
        if (sig.nb < min_nb) min_nb = sig.nb;
        if (sig.lp < min_lp) min_lp = sig.lp;
        sig_counts[{sig.nb, sig.lp, sig.blocked_mask, sig.triple_mask, sig.quad_mask, sig.w_single_mask, sig.b_single_mask}]++;
    }
    void merge(const C4Audit& o) {
        total_caps += o.total_caps; pxp_caps += o.pxp_caps;
        ep_caps += o.ep_caps; lose_castles += o.lose_castles;
        min_nb = min(min_nb, o.min_nb); min_lp = min(min_lp, o.min_lp);
        for (const auto& [k, v] : o.sig_counts) sig_counts[k] += v;
    }
};

struct P4LockedStats {
    long long states_checked = 0, quiet_d_exits = 0, d_jobs_proved = 0, d_seeds = 0, misses = 0;
    C4Audit c4_aud;
};

static P4LockedStats prove_p4_locked_job(const HubLibrary& lib, const Job16p& job) {
    P4LockedStats st;
    uint8_t req = req_cr(job.tu, job.tl);

    unordered_set<string> frame_keys;
    for (const Position& fr : job.frames) {
        PawnSig sig = compute_pawn_sig(fr);
        assert(sig.nb == 5 && sig.lp == 13);
        assert(((~sig.blocked_mask) & 0xFF) == ((1<<0)|(1<<5)|(1<<7)));
        assert((sig.triple_mask | sig.quad_mask) & (1<<6));
        frame_keys.insert(frame_board_key(fr));
    }

    vector<pair<int,Color>> corners;
    if (job.c1 >= 0) corners.push_back({job.c1, job.z1 ? WHITE : BLACK});
    if (job.c2 >= 0) corners.push_back({job.c2, job.z2 ? WHITE : BLACK});

    Color opp_col = (job.surv_col == WHITE) ? BLACK : WHITE;
    uint64_t opp_chk = knight_attacks((opp_col == WHITE) ? E1 : E8);

    set<pair<int,int>> d_moves;
    vector<Move> mvs;

    if (!job.has_free_kn) {
        // 0 free knights (sole surviving knight is corner-trapped in c1 or c2!)
        for (const Position& fr : job.frames) {
            for (Color turn : {WHITE, BLACK}) {
                Position S = fr;
                S.turn = turn; S.castling = req; S.ep_square = NO_SQ;
                assert(S.piece_count() == 29 && !S.in_check() && !S.is_checkmate());
                st.states_checked++;
                S.generate_legal_moves(mvs);
                for (const Move& mv : mvs) {
                    assert(!S.is_castling(mv));
                    if (S.is_capture(mv)) {
                        Position q = S.push(mv);
                        st.c4_aud.record(S, mv);
                        PawnSig s4 = compute_pawn_sig(q);
                        assert(s4.nb >= 4 && s4.lp >= 10);
                        continue;
                    }
                    Position nxt = S.make_move_unchecked(mv);
                    if ((nxt.castling & req) != req) continue;
                    assert(!nxt.is_checkmate());
                    if (frame_keys.count(frame_board_key(nxt))) continue;
                    if (S.piece_type_at(mv.from) == KNIGHT) {
                        // Corner knight unlocked quietly (Nh8-f7 or Nh1-f2)!
                        // Now the corner is empty -> the H-capture on that corner (h7xg6 or h2xg3) is UNRESERVED!
                        string uhub = (mv.from == H8) ? "UNRES_H:h7g6" : "UNRES_H:h2g3";
                        int uci = -1;
                        for (int ci = 0; ci < 3; ci++) {
                            int cf = get<0>(job.caps[ci]);
                            if ((mv.from == H8 && cf == H7) || (mv.from == H1 && cf == H2)) { uci = ci; break; }
                        }
                        assert(uci >= 0);
                        SimplePlanTask task = build_16p_task(uhub, nxt, req, job.caps, uci, {}, {});
                        Color it; vector<string> suf;
                        if (execute_simple_plan(lib, task, it, suf)) {
                            verify_full_from_startpos(lib, uhub, it, suf, nxt, req);
                            st.d_seeds++;
                            st.quiet_d_exits++;
                        } else {
                            st.misses++;
                        }
                        continue;
                    }
                    assert(S.piece_type_at(mv.from) == PAWN);
                    assert(!nxt.has_legal_en_passant());
                    d_moves.insert({mv.from, mv.to});
                    st.quiet_d_exits++;
                }
            }
        }
        // Close EVERY D-exit group at Depth 0!
        for (auto [df, dt] : d_moves) {
            Color dcol = (sq_rank(dt) > sq_rank(df)) ? WHITE : BLACK;
            string hub_name; int hub_cap_idx = -1;
            vector<tuple<int,int,Color>> extra_pushes;
            for (int ci = 0; ci < (int)job.caps.size(); ci++) {
                auto [cf, ct, cc] = job.caps[ci];
                if (ct == df && cc == dcol) {
                    int step_from = (cc == WHITE) ? (cf + 8) : (cf - 8);
                    hub_name = "STEP:" + square_name(step_from) + square_name(dt);
                    hub_cap_idx = ci; extra_pushes.push_back({cf, dt, cc}); break;
                }
            }
            if (hub_name.empty()) {
                int tr = sq_rank(dt);
                if ((dcol == WHITE && tr == 3) || (dcol == BLACK && tr == 4)) {
                    hub_name = "PUSH2:" + square_name(dt);
                    extra_pushes.push_back({make_sq(sq_file(dt), dcol == WHITE ? 1 : 6), dt, dcol});
                } else {
                    hub_name = "PUSH1:" + square_name(dt);
                    extra_pushes.push_back({df, dt, dcol});
                }
            }
            assert(lib.has(hub_name, WHITE) && lib.has(hub_name, BLACK));
            vector<Position> d_frames; unordered_set<string> d_seen;
            for (const Position& fr : job.frames) {
                if (!(fr.pieces(dcol, PAWN) & (1ULL << df)) || fr.has_piece(dt)) continue;
                Position f2 = fr; f2.remove_piece(df); f2.put_piece(dt, dcol, PAWN);
                if (d_seen.insert(frame_board_key(f2)).second) d_frames.push_back(f2);
            }
            int DF = (int)d_frames.size();
            auto fedges = build_frame_edges(d_frames, req);
            vector<uint8_t> vis(DF * 2, 0);
            queue<int> q;
            Color target_t = (dcol == WHITE) ? BLACK : WHITE;
            auto try_seed = [&](int fi, Color t) -> bool {
                int id = fi * 2 + (int)t;
                if (vis[id]) return true;
                Position T = d_frames[fi]; T.turn = t; T.castling = req; T.ep_square = NO_SQ;
                SimplePlanTask task = build_16p_task(hub_name, T, req, job.caps, hub_cap_idx, extra_pushes, corners);
                Color it; vector<string> suf;
                if (execute_simple_plan(lib, task, it, suf)) {
                    verify_full_from_startpos(lib, hub_name, it, suf, T, req);
                    vis[id] = 1; q.push(id); st.d_seeds++; return true;
                }
                if (corners.size() == 1 && solve_pocket_from_startpos(T, req, hub_name, job.caps, hub_cap_idx, extra_pushes, {}, corners[0].first, corners[0].second)) {
                    vis[id] = 1; q.push(id); st.d_seeds++; return true;
                }
                return false;
            };
            auto run_bfs = [&]() {
                while (!q.empty()) {
                    int id = q.front(); q.pop();
                    int fi = id >> 1, t = id & 1;
                    for (const auto& e : fedges[fi][t]) {
                        int nid = e.nf * 2 + (1 - t);
                        if (!vis[nid]) { vis[nid] = 1; q.push(nid); }
                    }
                }
            };
            for (int fi = 0; fi < DF; fi++) {
                if (!vis[fi * 2 + (int)target_t]) {
                    if (try_seed(fi, target_t)) run_bfs();
                    else st.misses++;
                }
            }
            st.d_jobs_proved++;
        }
        return st;
    }

    // 1) Audit ALL forced knight-check C4 replies directly!
    for (const Position& fr : job.frames) {
        for (int nsq = 0; nsq < 64; nsq++) {
            if (fr.has_piece(nsq) || !(opp_chk & (1ULL << nsq))) continue;
            Position chk = fr;
            chk.put_piece(nsq, job.surv_col, KNIGHT);
            chk.turn = opp_col; chk.castling = req;
            assert(chk.in_check() && !chk.is_checkmate());
            for (const Move& mr : chk.legal_moves()) {
                Position q = chk.push(mr);
                assert(!chk.is_castling(mr));
                if ((q.castling & req) != req) continue;
                assert(chk.is_capture(mr));
                st.c4_aud.record(chk, mr);
                PawnSig s4 = compute_pawn_sig(q);
                assert(s4.nb >= 4 && s4.lp >= 10);
            }
        }
    }

    // 2) Audit ALL legal moves from every quiet P4-locked state & collect all D-move pairs (df, dt)!
    for (const Position& fr : job.frames) {
        for (int nsq = 0; nsq < 64; nsq++) {
            if (fr.has_piece(nsq) || (opp_chk & (1ULL << nsq))) continue;
            for (Color turn : {WHITE, BLACK}) {
                Position S = fr;
                S.put_piece(nsq, job.surv_col, KNIGHT);
                S.turn = turn; S.castling = req; S.ep_square = NO_SQ;
                st.states_checked++;
                S.generate_legal_moves(mvs);
                for (const Move& mv : mvs) {
                    assert(!S.is_castling(mv));
                    if (S.is_capture(mv)) {
                        Position q = S.push(mv);
                        st.c4_aud.record(S, mv);
                        PawnSig s4 = compute_pawn_sig(q);
                        assert(s4.nb >= 4 && s4.lp >= 10);
                        continue;
                    }
                    Position nxt = S.make_move_unchecked(mv);
                    if ((nxt.castling & req) != req) continue;
                    assert(!nxt.is_checkmate());
                    if (nxt.in_check()) { assert(S.piece_type_at(mv.from) == KNIGHT); continue; }
                    if (S.piece_type_at(mv.from) == KNIGHT) continue; // stays in P4-locked!
                    // Check if frame (with knight removed) is still in `frame_keys`!
                    Position nf = nxt; nf.remove_piece(nsq);
                    if (frame_keys.count(frame_board_key(nf))) continue;
                    assert(S.piece_type_at(mv.from) == PAWN);
                    assert(!nxt.has_legal_en_passant());
                    d_moves.insert({mv.from, mv.to});
                    st.quiet_d_exits++;
                }
            }
        }
    }

    // 3) Prove EVERY D-exit group at Depth 0 using fast integer-indexed BFS from verified PUSH1/PUSH2/STEP hub!
    for (auto [df, dt] : d_moves) {
        Color dcol = (sq_rank(dt) > sq_rank(df)) ? WHITE : BLACK;
        string hub_name;
        int hub_cap_idx = -1;
        vector<tuple<int,int,Color>> extra_pushes;

        for (int ci = 0; ci < (int)job.caps.size(); ci++) {
            auto [cf, ct, cc] = job.caps[ci];
            if (ct == df && cc == dcol) {
                int step_from = (cc == WHITE) ? (cf + 8) : (cf - 8);
                hub_name = "STEP:" + square_name(step_from) + square_name(dt);
                hub_cap_idx = ci;
                extra_pushes.push_back({cf, dt, cc});
                break;
            }
        }
        if (hub_name.empty()) {
            int tr = sq_rank(dt);
            if ((dcol == WHITE && tr == 3) || (dcol == BLACK && tr == 4)) {
                hub_name = "PUSH2:" + square_name(dt);
                extra_pushes.push_back({make_sq(sq_file(dt), dcol == WHITE ? 1 : 6), dt, dcol});
            } else {
                hub_name = "PUSH1:" + square_name(dt);
                extra_pushes.push_back({df, dt, dcol});
            }
        }
        assert(lib.has(hub_name, WHITE) && lib.has(hub_name, BLACK));

        vector<Position> d_frames;
        unordered_set<string> d_seen;
        for (const Position& fr : job.frames) {
            if (!(fr.pieces(dcol, PAWN) & (1ULL << df)) || fr.has_piece(dt)) continue;
            Position f2 = fr;
            f2.remove_piece(df);
            f2.put_piece(dt, dcol, PAWN);
            if (d_seen.insert(frame_board_key(f2)).second) d_frames.push_back(f2);
        }
        auto [pr, sd, ri, ms] = prove_1kn_component(lib, d_frames, req, job.surv_col, hub_name,
                                                    job.caps, hub_cap_idx, extra_pushes, {}, false);
        st.d_jobs_proved++;
        st.d_seeds += sd;
        st.misses += ms;
    }
    return st;
}

int main() {
    auto t0 = chrono::steady_clock::now();
    HubLibrary lib;
    lib.load_and_verify("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/hubs_stage4.txt");
    cout << "Verified all 180 hub entries (360 startpos games) in clean_chess.hpp (-UNDEBUG)!\n" << flush;

    vector<pair<int,int>> tags = {{0,1},{0,2},{1,0},{1,1},{1,2},{2,0},{2,1},{2,2}};
    map<tuple<bool,int,int,int,int,int,int,int,int,int,int,int,int,int,int>, Job16p> job_map;

    auto add_pxn_from_frame = [&](const Position& base, int tu, int tl,
                                  tuple<int,int,Color> cap1, tuple<int,int,Color> cap2,
                                  int c1, int c2, int z1, int z2, bool is_3c,
                                  int n_free_w, int n_free_b) {
        PawnSig sig0 = compute_pawn_sig(base);
        uint64_t wp = base.pieces(WHITE, PAWN), bp = base.pieces(BLACK, PAWN);
        auto scan = [&](uint64_t pawns, Color pcol, bool enemy_free) {
            if (!enemy_free) return;
            uint64_t m = pawns;
            while (m) {
                int s = std::countr_zero(m); m &= m - 1;
                int r = sq_rank(s), f = sq_file(s);
                int dr = (pcol == WHITE) ? 1 : -1;
                for (int df : {-1, 1}) {
                    int nf = f + df, nr = r + dr;
                    if (nf < 0 || nf > 7 || nr < 1 || nr > 6) continue;
                    int dst = make_sq(nf, nr);
                    if (base.has_piece(dst)) continue;
                    Position q = base;
                    q.remove_piece(s);
                    q.put_piece(dst, pcol, PAWN);
                    PawnSig sg = compute_pawn_sig(q);
                    if (sig0.nb == 7) { assert(sg.nb >= 6); continue; }
                    if (sg.nb != 5) continue;

                    int rw = n_free_w - (pcol == BLACK ? 1 : 0);
                    int rb = n_free_b - (pcol == WHITE ? 1 : 0);
                    assert(rw >= 0 && rb >= 0 && rw + rb <= 1);
                    bool has_free = (rw + rb == 1);
                    Color surv_col = has_free ? (rw ? WHITE : BLACK) : (c1 >= 0 ? (z1 ? WHITE : BLACK) : (z2 ? WHITE : BLACK));

                    tuple<int,int,Color> cap3 = {s, dst, pcol};
                    int kind = 0; string hub_name; int hub_cap_idx = -1;
                    vector<tuple<int,int,Color>> caps = {cap1, cap2, cap3};

                    if (is_H_cap(s, dst)) {
                        for (int ci = 0; ci < 3; ci++) {
                            auto [cf, ct, cc] = caps[ci];
                            int cn = -1;
                            bool excl = is_home_excluded(cf, ct, tu, tl, cn);
                            bool corner_trapped_here = (cn >= 0 && (cn == c1 || cn == c2));
                            if ((!excl || cn >= 0) && !corner_trapped_here) {
                                kind = 4; hub_name = "UNRES_H:" + square_name(cf) + square_name(ct);
                                hub_cap_idx = ci; break;
                            }
                        }
                        if (kind == 0) kind = 5;
                    } else if (is_stepped_cap(s)) {
                        kind = 3; hub_name = "STEP:" + square_name(s) + square_name(dst); hub_cap_idx = 2;
                    } else {
                        kind = 2; hub_name = "PXN:" + square_name(s) + square_name(dst); hub_cap_idx = 2;
                    }

                    auto key = make_tuple(is_3c, tu, tl,
                                          get<0>(cap1), get<1>(cap1), get<0>(cap2), get<1>(cap2),
                                          s, dst, (int)pcol, c1, c2, z1, z2, (int)surv_col * 2 + (int)has_free);
                    auto& job = job_map[key];
                    if (job.frames.empty()) {
                        job.kind = kind; job.is_3c = is_3c; job.tu = tu; job.tl = tl;
                        job.caps = caps; job.c1 = c1; job.c2 = c2; job.z1 = z1; job.z2 = z2;
                        job.surv_col = surv_col; job.has_free_kn = has_free;
                        job.hub_name = hub_name; job.hub_cap_idx = hub_cap_idx;
                    }
                    job.frames.push_back(q);
                }
            }
        };
        scan(wp, WHITE, n_free_b > 0);
        scan(bp, BLACK, n_free_w > 0);
    };

    vector<array<int,4>> pairs3c = {{48,41,55,46}, {48,41,53,44}, {48,41,53,46}, {53,44,55,46}};
    for (auto [tu, tl] : tags) {
        for (auto pr : pairs3c) {
            int X1=pr[0], Y1=pr[1], X2=pr[2], Y2=pr[3];
            int c1=-1, c2=-1;
            if (!is_home_excluded(X1, Y1, tu, tl, c1) || !is_home_excluded(X2, Y2, tu, tl, c2)) continue;
            int w1 = (X1==48)?0:(X1==55)?1:-1, w2 = (X2==48)?0:(X2==55)?1:-1;
            int n_free_b = 2 - ((c1 >= 0) + (c2 >= 0));
            for (int fl = 0; fl < (tl != 0 ? 2 : 1); fl++)
            for (int fu = 0; fu < (tu != 0 ? 2 : 1); fu++)
            for (int r0 = 0; r0 < 625; r0++) {
                int dv[4] = {r0%5, (r0/5)%5, (r0/25)%5, (r0/125)%5};
                if (tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
                if (tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
                if (tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
                if (tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
                if (w1 >= 0 && dv[w1] != (c1 >= 0 ? 3 : 2)) continue;
                if (w2 >= 0 && dv[w2] != (c2 >= 0 ? 3 : 2)) continue;
                if (fu && (X1 == 53 || X2 == 53)) continue;
                Position pos = Position::empty();
                pos.put_piece(4, WHITE, KING); pos.put_piece(60, BLACK, KING);
                pos.put_piece(2, WHITE, BISHOP); pos.put_piece(3, WHITE, QUEEN); pos.put_piece(5, WHITE, BISHOP);
                pos.put_piece(58, BLACK, BISHOP); pos.put_piece(59, BLACK, QUEEN); pos.put_piece(61, BLACK, BISHOP);
                if (c1 >= 0) pos.put_piece(c1, BLACK, KNIGHT);
                if (c2 >= 0) pos.put_piece(c2, BLACK, KNIGHT);
                for (int f = 0; f < 8; f++) {
                    pos.put_piece(8 + f, WHITE, PAWN);
                    if (48 + f != X1 && 48 + f != X2) pos.put_piece(48 + f, BLACK, PAWN);
                }
                pos.put_piece(Y1, BLACK, PAWN); pos.put_piece(Y2, BLACK, PAWN);
                for (int j = 0; j < 4; j++) {
                    if (j == w1 || j == w2) continue;
                    if (dv[j] >= 2) { pos.remove_piece(HOME[j]^8); pos.put_piece(HOME[j]^16, (j>=2)?WHITE:BLACK, PAWN); }
                }
                if (fu) { pos.remove_piece(53); pos.put_piece(45, BLACK, PAWN); }
                if (fl) { pos.remove_piece(13); pos.put_piece(21, WHITE, PAWN); }
                for (int j = 0; j < 4; j++) pos.put_piece(rook_sq(j, dv[j]), (j>=2)?WHITE:BLACK, ROOK);
                pos.castling = req_cr(tu, tl);
                add_pxn_from_frame(pos, tu, tl, {X1,Y1,BLACK}, {X2,Y2,BLACK}, c1, c2, 0, 0, true, 0, n_free_b);
            }
        }
    }

    vector<pair<int,int>> HU = {{48,41},{55,46},{53,44},{53,46}};
    vector<pair<int,int>> HL = {{8,17},{15,22},{13,20},{13,22}};
    for (auto [tu, tl] : tags) {
        for (auto [XU, YU] : HU) for (auto [XL, YL] : HL) {
            int cu=-1, cl=-1;
            if (!is_home_excluded(XU, YU, tu, tl, cu) || !is_home_excluded(XL, YL, tu, tl, cl)) continue;
            int wu = (XU==48)?0:(XU==55)?1:-1, wl = (XL==8)?2:(XL==15)?3:-1;
            vector<pair<int,int>> zassigns;
            if (cu < 0 && cl < 0) zassigns.push_back({-1, -1});
            else if (cu >= 0 && cl < 0) { zassigns.push_back({0, -1}); zassigns.push_back({1, -1}); }
            else if (cu < 0 && cl >= 0) { zassigns.push_back({-1, 0}); zassigns.push_back({-1, 1}); }
            else { zassigns.push_back({0, 1}); zassigns.push_back({1, 0}); }
            for (auto [zu, zl] : zassigns)
            for (int fl = 0; fl < (tl != 0 ? 2 : 1); fl++)
            for (int fu = 0; fu < (tu != 0 ? 2 : 1); fu++)
            for (int r0 = 0; r0 < 625; r0++) {
                int dv[4] = {r0%5, (r0/5)%5, (r0/25)%5, (r0/125)%5};
                if (tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
                if (tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
                if (tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
                if (tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
                if (wu >= 0 && dv[wu] != (cu >= 0 ? 3 : 2)) continue;
                if (wl >= 0 && dv[wl] != (cl >= 0 ? 3 : 2)) continue;
                if (fu && XU == 53) continue;
                if (fl && XL == 13) continue;
                Position pos = Position::empty();
                pos.put_piece(4, WHITE, KING); pos.put_piece(60, BLACK, KING);
                pos.put_piece(2, WHITE, BISHOP); pos.put_piece(3, WHITE, QUEEN); pos.put_piece(5, WHITE, BISHOP);
                pos.put_piece(58, BLACK, BISHOP); pos.put_piece(59, BLACK, QUEEN); pos.put_piece(61, BLACK, BISHOP);
                if (cu >= 0) pos.put_piece(cu, zu ? WHITE : BLACK, KNIGHT);
                if (cl >= 0) pos.put_piece(cl, zl ? WHITE : BLACK, KNIGHT);
                for (int f = 0; f < 8; f++) {
                    if (8 + f != XL) pos.put_piece(8 + f, WHITE, PAWN);
                    if (48 + f != XU) pos.put_piece(48 + f, BLACK, PAWN);
                }
                pos.put_piece(YU, BLACK, PAWN); pos.put_piece(YL, WHITE, PAWN);
                for (int j = 0; j < 4; j++) {
                    if (j == wu || j == wl) continue;
                    if (dv[j] >= 2) { pos.remove_piece(HOME[j]^8); pos.put_piece(HOME[j]^16, (j>=2)?WHITE:BLACK, PAWN); }
                }
                if (fu) { pos.remove_piece(53); pos.put_piece(45, BLACK, PAWN); }
                if (fl) { pos.remove_piece(13); pos.put_piece(21, WHITE, PAWN); }
                for (int j = 0; j < 4; j++) pos.put_piece(rook_sq(j, dv[j]), (j>=2)?WHITE:BLACK, ROOK);
                pos.castling = req_cr(tu, tl);
                int fw = 1 - ((cu >= 0 && zu == 1) + (cl >= 0 && zl == 1));
                int fb = 1 - ((cu >= 0 && zu == 0) + (cl >= 0 && zl == 0));
                add_pxn_from_frame(pos, tu, tl, {XU,YU,BLACK}, {XL,YL,WHITE}, cu, cl, zu, zl, false, fw, fb);
            }
        }
    }

    vector<Job16p> jobs;
    for (auto& [k, v] : job_map) jobs.push_back(std::move(v));
    cout << "Collected " << jobs.size() << " total 16-pawn pre-D nb=5 jobs! Running fast integer BFS...\n" << flush;

    long long tot_p2 = 0, tot_p3 = 0, tot_p4u = 0, seeds_d0 = 0, retro_d0 = 0, miss_d0 = 0;
    P4LockedStats p4l_tot;
    vector<string> fail_descs;

    #pragma omp parallel
    {
        long long lp2 = 0, lp3 = 0, lp4u = 0, lsd = 0, lri = 0, lms = 0;
        P4LockedStats lp4;
        vector<string> lf;
        #pragma omp for schedule(dynamic, 4)
        for (size_t i = 0; i < jobs.size(); i++) {
            const auto& j = jobs[i];
            if (j.kind <= 4) {
                vector<pair<int,int>> sealed_c;
                auto [pr, sd, ri, ms] = prove_depth0_job(lib, j, (j.kind == 4 ? &sealed_c : nullptr));
                if (j.kind == 2) lp2 += pr; else if (j.kind == 3) lp3 += pr; else lp4u += pr;
                lsd += sd; lri += ri; lms += ms;
                if (ms > 0) {
                    ostringstream os;
                    os << "FAIL_D0 kind=" << j.kind << " 3c=" << j.is_3c << " tag=" << j.tu << j.tl
                       << " hub=" << j.hub_name << " free=" << j.has_free_kn << " c1=" << j.c1 << " c2=" << j.c2
                       << " miss=" << ms;
                    lf.push_back(os.str());
                }
                // Route any sealed-corner HxHxH states inside `kind=4` directly to rigorous P4-locked Depth-1 closure!
                if (!sealed_c.empty()) {
                    map<int, vector<Position>> by_c;
                    for (auto [fi, csq] : sealed_c) {
                        Position fr = j.frames[fi];
                        fr.put_piece(csq, j.surv_col, KNIGHT);
                        by_c[csq].push_back(fr);
                    }
                    for (auto& [csq, frs] : by_c) {
                        // Also include ALL frames of `j` where `csq` is empty (so `f2-f3` / `f7-f6` opening steps stay internal to `sub.frames`!)
                        unordered_set<string> have_k;
                        for (const auto& f : frs) have_k.insert(frame_board_key(f));
                        for (const auto& f0 : j.frames) {
                            if (f0.has_piece(csq)) continue;
                            Position f1 = f0; f1.put_piece(csq, j.surv_col, KNIGHT);
                            if (have_k.insert(frame_board_key(f1)).second) frs.push_back(f1);
                        }
                        Job16p sub = j;
                        sub.kind = 5; sub.has_free_kn = false;
                        sub.c1 = csq; sub.z1 = (j.surv_col == WHITE ? 1 : 0);
                        sub.c2 = -1; sub.z2 = -1;
                        sub.frames = std::move(frs);
                        auto r = prove_p4_locked_job(lib, sub);
                        lp4.states_checked += r.states_checked;
                        lp4.quiet_d_exits += r.quiet_d_exits;
                        lp4.d_jobs_proved += r.d_jobs_proved;
                        lp4.d_seeds += r.d_seeds;
                        lp4.misses += r.misses;
                        lp4.c4_aud.merge(r.c4_aud);
                        if (r.misses > 0) {
                            ostringstream os;
                            os << "FAIL_P4L_SC tag=" << j.tu << j.tl << " hub=" << j.hub_name << " c=" << square_name(csq) << " miss=" << r.misses;
                            lf.push_back(os.str());
                        }
                    }
                }
            } else {
                auto r = prove_p4_locked_job(lib, j);
                lp4.states_checked += r.states_checked;
                lp4.quiet_d_exits += r.quiet_d_exits;
                lp4.d_jobs_proved += r.d_jobs_proved;
                lp4.d_seeds += r.d_seeds;
                lp4.misses += r.misses;
                lp4.c4_aud.merge(r.c4_aud);
                if (r.misses > 0) {
                    ostringstream os;
                    os << "FAIL_P4L 3c=" << j.is_3c << " tag=" << j.tu << j.tl << " free=" << j.has_free_kn
                       << " c1=" << j.c1 << " c2=" << j.c2 << " miss=" << r.misses;
                    lf.push_back(os.str());
                }
            }
        }
        #pragma omp critical
        {
            tot_p2 += lp2; tot_p3 += lp3; tot_p4u += lp4u;
            seeds_d0 += lsd; retro_d0 += lri; miss_d0 += lms;
            p4l_tot.states_checked += lp4.states_checked;
            p4l_tot.quiet_d_exits += lp4.quiet_d_exits;
            p4l_tot.d_jobs_proved += lp4.d_jobs_proved;
            p4l_tot.d_seeds += lp4.d_seeds;
            p4l_tot.misses += lp4.misses;
            p4l_tot.c4_aud.merge(lp4.c4_aud);
            fail_descs.insert(fail_descs.end(), lf.begin(), lf.end());
        }
    }

    double dt = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    cout << "\n========================================================================\n";
    cout << "PRE-D 16-PAWN nb=5 CLEAN-ROOM CLOSURE RESULTS (" << fixed << setprecision(2) << dt << "s)\n";
    cout << "  P2 (R u S, incl. M4 5-cycles) Depth-0 proved states : " << tot_p2 << "\n";
    cout << "  P3 (Stepped P x N, Lem 3.1)   Depth-0 proved states : " << tot_p3 << "\n";
    cout << "  P4-unres (Unreserved HxHxH)   Depth-0 proved states : " << tot_p4u << "\n";
    cout << "  Retrograde-impossible (0 pred, W=B=0)               : " << retro_d0 << "\n";
    cout << "  Depth-0 verified startpos seeds (both starters)     : " << seeds_d0 << " | MISS_D0 = " << miss_d0 << "\n";
    cout << "  P4-locked (Kq/Qk HxHxH, 750 frames) Depth-1 states  : " << p4l_tot.states_checked << "\n";
    cout << "    Quiet D exits closed at Depth 0                   : " << p4l_tot.quiet_d_exits
         << " (" << p4l_tot.d_jobs_proved << " D-groups, " << p4l_tot.d_seeds << " seeds) | MISS_P4L = " << p4l_tot.misses << "\n";
    cout << "    Pruned pre-D C4 captures (incl. forced kn-checks) : " << p4l_tot.c4_aud.total_caps
         << " | pxp=" << p4l_tot.c4_aud.pxp_caps << " ep=" << p4l_tot.c4_aud.ep_caps
         << " lose_castles=" << p4l_tot.c4_aud.lose_castles
         << " | min_nb=" << p4l_tot.c4_aud.min_nb << " min_lp=" << p4l_tot.c4_aud.min_lp << "\n";
    for (size_t i = 0; i < min<size_t>(fail_descs.size(), 25); i++) cout << "  " << fail_descs[i] << "\n";
    cout << "========================================================================\n";
    {
        ofstream fsig("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/p4l_c4_sigs.txt");
        assert(fsig);
        for (const auto& [k, cnt] : p4l_tot.c4_aud.sig_counts) {
            fsig << k[0] << "|" << k[1] << "|" << k[2] << "|" << k[3] << "|" << k[4] << "|"
                 << k[5] << "|" << k[6] << "|" << cnt << "\n";
        }
    }
    assert(miss_d0 == 0 && p4l_tot.misses == 0);
    assert(p4l_tot.c4_aud.pxp_caps == 0 && p4l_tot.c4_aud.ep_caps == 0 && p4l_tot.c4_aud.lose_castles == 0);
    assert(p4l_tot.c4_aud.min_nb >= 4 && p4l_tot.c4_aud.min_lp >= 10);
    return 0;
}
