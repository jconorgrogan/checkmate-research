// Module 2B: Exhaustive Clean-Room Depth-0 Prover for ALL 15-Pawn (Class P1: N x P) Pre-D nb=5 Exits
// across ALL 26 `3c_UU` pair-tags (Lower-Lower by exact J-involution) and ALL 96 `3e_UL` pair-tags!
//
// Zero blind dual-turn injection: every job's BFS seeds (both turns) are explicitly constructed from
// verified Checkmate-32/remove(v_home) hubs (`hubs_stage4.txt`) and replayed ply-by-ply from startpos
// for BOTH White-first and Black-first starters inside clean_chess::Position (-UNDEBUG)!
// Covers BOTH quiet 2-knight states AND 100% of in-check knight-capture states (c2+,g2+,d3+,f3+,c7+,g7+,d6+,f6+)!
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

static void verify_full_from_startpos(const HubLibrary& lib, const string& hub_name, Color init_turn,
                                      const vector<string>& suf, const Position& target, uint8_t req) {
    const HubEntry& he = lib.get(hub_name, init_turn);
    for (int st = 0; st < 2; st++) {
        Color starter = (st == 0) ? WHITE : BLACK;
        const auto& pref = (st == 0) ? he.w_ucis : he.b_ucis;
        Position p = Position::startpos();
        p.turn = starter;
        for (const string& u : pref) {
            Move m = Move::from_uci(u);
            assert(p.is_legal(m));
            p = p.push(m);
        }
        for (const string& u : suf) {
            Move m = Move::from_uci(u);
            assert(p.is_legal(m));
            p = p.push(m);
        }
        assert(p.turn == target.turn);
        assert((p.castling & req) == req);
        assert(!p.has_legal_en_passant());
        for (int c = 0; c < 2; c++)
            for (int pt = PAWN; pt <= KING; pt++)
                assert(p.pieces((Color)c, (PieceType)pt) == target.pieces((Color)c, (PieceType)pt));
    }
}

static SimplePlanTask build_15p_task(const string& hub_name, const Position& T, uint8_t req,
                                     const vector<tuple<int,int,Color>>& caps, int v_home,
                                     const vector<pair<int,Color>>& corners) {
    SimplePlanTask task;
    task.hub_name = hub_name;
    task.target = T;
    task.req_cr = req;
    task.pxn_caps = caps;
    task.corner_kns = corners;

    const pair<int,int> OSTEPS[6] = {{8,16},{13,21},{15,23},{48,40},{53,45},{55,47}};
    uint64_t t_wp = T.pieces(WHITE, PAWN), t_bp = T.pieces(BLACK, PAWN);
    uint64_t skip = (1ULL << v_home);
    for (auto [cf, ct, cc] : caps) skip |= (1ULL << cf) | (1ULL << ct);
    for (int j = 0; j < 6; j++) {
        int fr = OSTEPS[j].first, to = OSTEPS[j].second;
        Color pc = (j < 3) ? WHITE : BLACK;
        uint64_t tp = (pc == WHITE) ? t_wp : t_bp;
        if (skip & (1ULL << fr)) continue;
        if (!(tp & (1ULL << fr)) && (tp & (1ULL << to))) {
            task.pawn_pushes.push_back({fr, to, pc});
        }
    }
    const int R_HOME[4] = {A8, H8, A1, H1};
    const Color R_COL[4] = {BLACK, BLACK, WHITE, WHITE};
    for (int j = 0; j < 4; j++) {
        uint64_t tr = T.pieces(R_COL[j], ROOK);
        if (tr & (1ULL << R_HOME[j])) continue;
        int cand1 = R_HOME[j] ^ 1;
        int cand2 = R_HOME[j] ^ 8;
        if (tr & (1ULL << cand1)) task.rook_moves.push_back({R_HOME[j], cand1, R_COL[j]});
        else if (tr & (1ULL << cand2)) task.rook_moves.push_back({R_HOME[j], cand2, R_COL[j]});
        else assert(false && "Unexpected rook square in 15p!");
    }
    return task;
}

struct Job15p {
    bool is_3c;
    int tu, tl;
    vector<tuple<int,int,Color>> caps; // exact 2 home captures (C1, C2)
    int v_home;                        // removed home pawn square (a2..h2 or a7..h7)
    int trapped_sq;                    // -1 if 2 free knights; else corner sq in {a8,h8,a1,h1}
    int trapped_col;                   // -1 if none, 0=B, 1=W
    vector<Position> frames;           // unique 27-piece (if 2 free) or 28-piece (if 1 trapped + 1 free) frames!
};

static string frame_board_key(const Position& p) {
    string f = p.fen();
    return f.substr(0, f.find(' '));
}

static tuple<long long, long long, long long, long long, long long> prove_15p_job(const HubLibrary& lib, const Job15p& job) {
    uint8_t req = req_cr(job.tu, job.tl);
    string hub_name = "REM_P:" + square_name(job.v_home);
    assert(lib.has(hub_name, WHITE) && lib.has(hub_name, BLACK));

    int F = (int)job.frames.size();
    unordered_map<string, int> f_idx;
    for (int i = 0; i < F; i++) f_idx[frame_board_key(job.frames[i])] = i;

    // Precompute frame quiet moves (rook moves & opening steps): for each frame i and side col in {0=W, 1=B},
    // list of (dst_frame_idx, mv_from, mv_to) where move is legal provided mv_to is not occupied by free knight(s)!
    // Check in clean_chess::Position directly!
    struct FEdge { int nf; int from; int to; };
    vector<array<vector<FEdge>, 2>> fedges(F);
    vector<uint64_t> focc(F);
    vector<Move> mvs;
    for (int i = 0; i < F; i++) {
        focc[i] = job.frames[i].occ_all;
        for (int c = 0; c < 2; c++) {
            Position p = job.frames[i];
            p.turn = (Color)c;
            p.castling = req;
            p.ep_square = NO_SQ;
            p.generate_legal_moves(mvs);
            for (const Move& mv : mvs) {
                if (p.is_capture(mv)) continue;
                PieceType pt = p.piece_type_at(mv.from);
                if (pt != ROOK && pt != PAWN) continue;
                Position q = p.make_move_unchecked(mv);
                if ((q.castling & req) != req) continue;
                if (q.in_check() || q.has_legal_en_passant()) continue;
                auto it = f_idx.find(frame_board_key(q));
                if (it != f_idx.end()) {
                    fedges[i][c].push_back({it->second, mv.from, mv.to});
                }
            }
        }
    }

    vector<pair<int,Color>> corners;
    if (job.trapped_sq >= 0) corners.push_back({job.trapped_sq, job.trapped_col ? WHITE : BLACK});

    // Two subcases:
    // Case A: 1 trapped knight (`job.trapped_sq >= 0`) -> 1 free knight (`free_col`)!
    // Case B: 0 trapped knights (`job.trapped_sq < 0`) -> 2 free knights:
    //   - if `job.is_3c`: 2 Black knights (`kn1 < kn2`)
    //   - if `!job.is_3c`: 1 White knight (`kn1`) + 1 Black knight (`kn2`)
    long long quiet_proved = 0, chk_proved = 0, seeds = 0, retro_imp = 0, miss = 0;

    if (job.trapped_sq >= 0) {
        Color free_col = job.is_3c ? BLACK : (job.trapped_col ? BLACK : WHITE);
        int opp_k = (free_col == WHITE) ? E8 : E1;
        uint64_t opp_chk = knight_attacks(opp_k);

        int N = F * 64 * 2;
        vector<uint8_t> vis(N, 0);
        auto sid = [&](int fi, int k, int t) { return ((fi * 64) + k) * 2 + t; };
        queue<int> q;

        auto try_seed = [&](int fi, int k, Color turn) -> bool {
            int id = sid(fi, k, (int)turn);
            if (vis[id]) return true;
            Position T = job.frames[fi];
            T.put_piece(k, free_col, KNIGHT);
            T.turn = turn; T.castling = req; T.ep_square = NO_SQ;
            auto dyn_corners = corners;
            if ((sq_rank(k) == 0 || sq_rank(k) == 7) && (knight_attacks(k) & ~T.occ_all & ~opp_chk) == 0) {
                dyn_corners.push_back({k, free_col});
            }
            SimplePlanTask task = build_15p_task(hub_name, T, req, job.caps, job.v_home, dyn_corners);
            Color it; vector<string> suf;
            if (execute_simple_plan(lib, task, it, suf)) {
                verify_full_from_startpos(lib, hub_name, it, suf, T, req);
                vis[id] = 1; q.push(id); seeds++;
                return true;
            }
            // Alternate decomposition when `v_home` and a same-color cap share destination `g6`/`g3` (`REM_P:h7 + f7xg6` == `REM_P:f7 + h7xg6`!)
            for (size_t ci = 0; ci < job.caps.size(); ci++) {
                auto [cf, ct, cc] = job.caps[ci];
                if (sq_rank(job.v_home) == sq_rank(cf) && abs(sq_file(job.v_home) - sq_file(ct)) == 1 && job.v_home != cf) {
                    string alt_hub = "REM_P:" + square_name(cf);
                    auto alt_caps = job.caps;
                    alt_caps[ci] = {job.v_home, ct, cc};
                    SimplePlanTask atask = build_15p_task(alt_hub, T, req, alt_caps, cf, dyn_corners);
                    if (execute_simple_plan(lib, atask, it, suf)) {
                        verify_full_from_startpos(lib, alt_hub, it, suf, T, req);
                        vis[id] = 1; q.push(id); seeds++;
                        return true;
                    }
                }
            }
            return false;
        };

        auto run_bfs = [&]() {
            while (!q.empty()) {
                int id = q.front(); q.pop();
                int t = id & 1; int tmp = id >> 1;
                int k = tmp & 63; int fi = tmp >> 6;
                uint64_t occ = focc[fi] | (1ULL << k);
                // Frame edges for side t
                for (const auto& e : fedges[fi][t]) {
                    if (k == e.to || k == e.from) continue;
                    // Also check sliding rook doesn't pass through k (rook moves are 1 square in pre-D!)
                    int nid = sid(e.nf, k, 1 - t);
                    if (!vis[nid]) { vis[nid] = 1; q.push(nid); }
                }
                // Free knight moves if t == free_col
                if (t == (int)free_col) {
                    uint64_t atk = knight_attacks(k) & ~occ & ~opp_chk;
                    while (atk) {
                        int nk = std::countr_zero(atk); atk &= atk - 1;
                        int nid = sid(fi, nk, 1 - t);
                        if (!vis[nid]) { vis[nid] = 1; q.push(nid); }
                    }
                }
            }
        };

        for (Color turn : {WHITE, BLACK}) {
            bool ok = false;
            for (int fi = 0; fi < F && !ok; fi++) {
                for (int k : {D4, E4, D5, E5, C4, F4, C5, F5, B4, G4, B5, G5}) {
                    if ((focc[fi] & (1ULL << k)) || (opp_chk & (1ULL << k))) continue;
                    if (try_seed(fi, k, turn)) { ok = true; break; }
                }
            }
        }
        run_bfs();

        // Pass 1: Verify & seed ALL valid quiet targets first!
        for (int fi = 0; fi < F; fi++) {
            for (int k = 0; k < 64; k++) {
                if ((focc[fi] & (1ULL << k)) || (opp_chk & (1ULL << k))) continue;
                for (int t = 0; t < 2; t++) {
                    if (!vis[sid(fi, k, t)]) {
                        Position Tm = job.frames[fi]; Tm.put_piece(k, free_col, KNIGHT); Tm.turn = (Color)t; Tm.castling = req;
                        if (is_retrograde_impossible(Tm, req)) { retro_imp++; continue; }
                        if (try_seed(fi, k, (Color)t)) run_bfs();
                    }
                    if (vis[sid(fi, k, t)]) quiet_proved++; else miss++;
                }
            }
        }
        // Pass 2: Verify ALL valid in-check targets from BFS-reached quiet predecessors!
        for (int fi = 0; fi < F; fi++) {
            for (int k = 0; k < 64; k++) {
                if ((focc[fi] & (1ULL << k)) || !(opp_chk & (1ULL << k))) continue;
                uint64_t pre = knight_attacks(k) & ~focc[fi] & ~opp_chk;
                bool ok = false;
                while (pre) {
                    int pk = std::countr_zero(pre); pre &= pre - 1;
                    if (vis[sid(fi, pk, (int)free_col)]) { ok = true; break; }
                }
                if (ok) chk_proved++; else miss++;
            }
        }
    } else {
        // 2 free knights!
        bool same_col = job.is_3c; // both BLACK if is_3c; else k1=WHITE, k2=BLACK!
        uint64_t chk1 = same_col ? knight_attacks(E1) : knight_attacks(E8); // squares where k1 gives check
        uint64_t chk2 = knight_attacks(E1); // squares where k2 (BLACK) gives check
        Color col1 = same_col ? BLACK : WHITE;
        Color col2 = BLACK;

        int N = F * 64 * 64 * 2;
        vector<uint8_t> vis(N, 0);
        auto sid = [&](int fi, int k1, int k2, int t) {
            if (same_col && k1 > k2) swap(k1, k2);
            return (((fi * 64 + k1) * 64 + k2) * 2) + t;
        };
        queue<int> q;

        auto try_seed = [&](int fi, int k1, int k2, Color turn) -> bool {
            int id = sid(fi, k1, k2, (int)turn);
            if (vis[id]) return true;
            Position T = job.frames[fi];
            T.put_piece(k1, col1, KNIGHT);
            T.put_piece(k2, col2, KNIGHT);
            T.turn = turn; T.castling = req; T.ep_square = NO_SQ;
            auto dyn_corners = corners;
            if ((sq_rank(k1) == 0 || sq_rank(k1) == 7) && (knight_attacks(k1) & ~T.occ_all & ~chk1) == 0)
                dyn_corners.push_back({k1, col1});
            if ((sq_rank(k2) == 0 || sq_rank(k2) == 7) && (knight_attacks(k2) & ~T.occ_all & ~chk2) == 0)
                dyn_corners.push_back({k2, col2});
            SimplePlanTask task = build_15p_task(hub_name, T, req, job.caps, job.v_home, dyn_corners);
            Color it; vector<string> suf;
            if (execute_simple_plan(lib, task, it, suf)) {
                verify_full_from_startpos(lib, hub_name, it, suf, T, req);
                vis[id] = 1; q.push(id); seeds++;
                return true;
            }
            // Alternate decomposition when `v_home` and a same-color cap share destination `g6`/`g3` (`REM_P:h7 + f7xg6` == `REM_P:f7 + h7xg6`!)
            for (size_t ci = 0; ci < job.caps.size(); ci++) {
                auto [cf, ct, cc] = job.caps[ci];
                if (sq_rank(job.v_home) == sq_rank(cf) && abs(sq_file(job.v_home) - sq_file(ct)) == 1 && job.v_home != cf) {
                    string alt_hub = "REM_P:" + square_name(cf);
                    auto alt_caps = job.caps;
                    alt_caps[ci] = {job.v_home, ct, cc};
                    SimplePlanTask atask = build_15p_task(alt_hub, T, req, alt_caps, cf, dyn_corners);
                    if (execute_simple_plan(lib, atask, it, suf)) {
                        verify_full_from_startpos(lib, alt_hub, it, suf, T, req);
                        vis[id] = 1; q.push(id); seeds++;
                        return true;
                    }
                }
            }
            return false;
        };

        auto run_bfs = [&]() {
            while (!q.empty()) {
                int id = q.front(); q.pop();
                int t = id & 1; int tmp = id >> 1;
                int k2 = tmp & 63; tmp >>= 6;
                int k1 = tmp & 63; int fi = tmp >> 6;
                uint64_t occ = focc[fi] | (1ULL << k1) | (1ULL << k2);
                // Frame edges for side t
                for (const auto& e : fedges[fi][t]) {
                    if (k1 == e.to || k2 == e.to || k1 == e.from || k2 == e.from) continue;
                    int nid = sid(e.nf, k1, k2, 1 - t);
                    if (!vis[nid]) { vis[nid] = 1; q.push(nid); }
                }
                // Move k1 if t == col1
                if (t == (int)col1) {
                    uint64_t atk = knight_attacks(k1) & ~occ & ~chk1;
                    while (atk) {
                        int nk = std::countr_zero(atk); atk &= atk - 1;
                        int nid = sid(fi, nk, k2, 1 - t);
                        if (!vis[nid]) { vis[nid] = 1; q.push(nid); }
                    }
                }
                // Move k2 if t == col2
                if (t == (int)col2) {
                    uint64_t atk = knight_attacks(k2) & ~occ & ~chk2;
                    while (atk) {
                        int nk = std::countr_zero(atk); atk &= atk - 1;
                        int nid = sid(fi, k1, nk, 1 - t);
                        if (!vis[nid]) { vis[nid] = 1; q.push(nid); }
                    }
                }
            }
        };

        // Seed BOTH turns from minimal frame!
        for (Color turn : {WHITE, BLACK}) {
            bool ok = false;
            for (int fi = 0; fi < F && !ok; fi++) {
                int cand_sqs[] = {D4, E4, D5, E5, C4, F4, C5, F5, B4, G4, B5, G5};
                for (int a = 0; a < 12 && !ok; a++) {
                    int k1 = cand_sqs[a];
                    if ((focc[fi] & (1ULL << k1)) || (chk1 & (1ULL << k1))) continue;
                    for (int b = 0; b < 12 && !ok; b++) {
                        int k2 = cand_sqs[b];
                        if (k1 == k2 || (focc[fi] & (1ULL << k2)) || (chk2 & (1ULL << k2))) continue;
                        if (same_col && k1 > k2) continue;
                        if (try_seed(fi, k1, k2, turn)) { ok = true; break; }
                    }
                }
            }
        }
        run_bfs();

        // Pass 1: Verify & seed ALL valid quiet 2-knight targets first!
        for (int fi = 0; fi < F; fi++) {
            uint64_t occ0 = focc[fi];
            for (int k1 = 0; k1 < 64; k1++) {
                if ((occ0 & (1ULL << k1)) || (chk1 & (1ULL << k1))) continue;
                int k2_start = same_col ? (k1 + 1) : 0;
                for (int k2 = k2_start; k2 < 64; k2++) {
                    if (k2 == k1 || (occ0 & (1ULL << k2)) || (chk2 & (1ULL << k2))) continue;
                    for (int t = 0; t < 2; t++) {
                        if (!vis[sid(fi, k1, k2, t)]) {
                            Position Tm = job.frames[fi]; Tm.put_piece(k1, col1, KNIGHT); Tm.put_piece(k2, col2, KNIGHT); Tm.turn = (Color)t; Tm.castling = req;
                            if (is_retrograde_impossible(Tm, req)) { retro_imp++; continue; }
                            if (try_seed(fi, k1, k2, (Color)t)) run_bfs();
                        }
                        if (vis[sid(fi, k1, k2, t)]) quiet_proved++; else miss++;
                    }
                }
            }
        }
        // Pass 2: Verify ALL valid in-check 2-knight targets!
        for (int fi = 0; fi < F; fi++) {
            uint64_t occ0 = focc[fi];
            for (int k1 = 0; k1 < 64; k1++) {
                if (occ0 & (1ULL << k1)) continue;
                int k2_start = same_col ? (k1 + 1) : 0;
                for (int k2 = k2_start; k2 < 64; k2++) {
                    if (k2 == k1 || (occ0 & (1ULL << k2))) continue;
                    bool c1 = (chk1 & (1ULL << k1)) != 0;
                    bool c2 = (chk2 & (1ULL << k2)) != 0;
                    if (c1 == c2) continue;
                    if (c1) {
                        uint64_t pre = knight_attacks(k1) & ~occ0 & ~(1ULL << k2) & ~chk1;
                        bool ok = false;
                        while (pre) {
                            int pk = std::countr_zero(pre); pre &= pre - 1;
                            if (vis[sid(fi, pk, k2, (int)col1)]) { ok = true; break; }
                        }
                        if (ok) chk_proved++; else {
                            // 100% sound 2-ply retrograde check for single-knight check `pk -> chk_sq+`:
                            // When ALL 16 pieces of `col1` are on board (`same_col` = 3c_UU: 16 Black pieces on board!),
                            // White made 0 captures so missing White pawn `v_home` never left its file; White's 2 missing knights
                            // are strictly accounted for by Black's 2 pawn captures (`job.caps.size()==2`, 0 White knights left).
                            // Hence `chk_sq` (if on a different file from `v_home`) CANNOT be a capture — last move MUST be quiet `pk -> k1`,
                            // so if EVERY legal predecessor `(fi, pk, k2, col1)` is retrograde-impossible, T has 0 predecessors in all of chess!
                            bool all_pred_imp = false;
                            if (same_col && sq_file(k1) != sq_file(job.v_home) && job.caps.size() == 2) {
                                all_pred_imp = true;
                                uint64_t p2 = knight_attacks(k1) & ~occ0 & ~(1ULL << k2);
                                while (p2) {
                                    int pk = std::countr_zero(p2); p2 &= p2 - 1;
                                    Position Pm = job.frames[fi];
                                    Pm.put_piece(pk, col1, KNIGHT); Pm.put_piece(k2, col2, KNIGHT);
                                    Pm.turn = col1; Pm.castling = req;
                                    if (!is_retrograde_impossible(Pm, req)) { all_pred_imp = false; break; }
                                }
                            }
                            if (all_pred_imp) retro_imp++; else miss++;
                        }
                    } else {
                        uint64_t pre = knight_attacks(k2) & ~occ0 & ~(1ULL << k1) & ~chk2;
                        bool ok = false;
                        while (pre) {
                            int pk = std::countr_zero(pre); pre &= pre - 1;
                            if (vis[sid(fi, k1, pk, (int)col2)]) { ok = true; break; }
                        }
                        if (ok) chk_proved++; else {
                            bool all_pred_imp = false;
                            if (same_col && sq_file(k2) != sq_file(job.v_home) && job.caps.size() == 2) {
                                all_pred_imp = true;
                                uint64_t p2 = knight_attacks(k2) & ~occ0 & ~(1ULL << k1);
                                while (p2) {
                                    int pk = std::countr_zero(p2); p2 &= p2 - 1;
                                    Position Pm = job.frames[fi];
                                    Pm.put_piece(k1, col1, KNIGHT); Pm.put_piece(pk, col2, KNIGHT);
                                    Pm.turn = col2; Pm.castling = req;
                                    if (!is_retrograde_impossible(Pm, req)) { all_pred_imp = false; break; }
                                }
                            }
                            if (all_pred_imp) retro_imp++; else miss++;
                        }
                    }
                }
            }
        }
    }

    return {quiet_proved, chk_proved, seeds, retro_imp, miss};
}

int main() {
    auto t0 = chrono::steady_clock::now();
    HubLibrary lib;
    lib.load_and_verify("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/hubs_stage4.txt");
    cout << "Verified all 180 hub entries (360 startpos games) in clean_chess.hpp (-UNDEBUG)!\n";

    vector<pair<int,int>> tags = {{0,1},{0,2},{1,0},{1,1},{1,2},{2,0},{2,1},{2,2}};
    map<tuple<bool,int,int,int,int,int,int,int,int,int>, Job15p> job_map;
    map<tuple<bool,int,int,int,int,int,int,int,int,int>, unordered_set<string>> job_fseen;

    auto add_frame_nxp = [&](const Position& base, int tu, int tl,
                             tuple<int,int,Color> cap1, tuple<int,int,Color> cap2,
                             int c1, int c2, int z1, int z2, bool is_3c) {
        PawnSig sig0 = compute_pawn_sig(base);
        if (sig0.nb > 6) return;
        assert(sig0.nb == 6);
        int f1 = sq_file(get<0>(cap1)), f2 = sq_file(get<0>(cap2));
        // Scan ALL pawns on files f not in {f1, f2}!
        // In 3c_UU, only Black knights exist -> only White pawns can be captured by Black knight!
        // In 3e_UL, 1 White + 1 Black knight -> BOTH White and Black pawns can be captured!
        // Note: if c1 >= 0 && c2 >= 0, a corner knight can ONLY capture if it's of OPPOSITE color to the pawn
        // (and after leaving its corner, only the OTHER corner stays trapped!).
        // To be 100% conservative, for each pawn `s` (on file not in {f1, f2}), record EVERY valid post-capture
        // trapped-knight configuration:
        //   - if c1 < 0 && c2 < 0: trapped = (-1, -1)
        //   - if c1 >= 0 && c2 < 0: if enemy knight is free -> trapped = (c1, z1); also if c1's knight is opp color -> it could jump out (e.g. Na8xc7) leaving trapped = (-1, -1)!
        //   - if c1 < 0 && c2 >= 0: symmetric!
        //   - if c1 >= 0 && c2 >= 0: only if one corner knight has opp color and attacks `s` (e.g. Na8xc7/Nb6 -> c7, Nh8xf7 -> f7, Na1xc2 -> c2, Nh1xf2 -> f2), leaving ONLY the other corner trapped!
        for (int pcol_i = 0; pcol_i < 2; pcol_i++) {
            Color pcol = (Color)pcol_i;
            if (is_3c && pcol == BLACK) continue; // 3c_UU has 0 White knights!
            Color cap_col = (pcol == WHITE) ? BLACK : WHITE;
            int cap_z = (cap_col == WHITE) ? 1 : 0;
            uint64_t pawns = base.pieces(pcol, PAWN);
            while (pawns) {
                int s = std::countr_zero(pawns); pawns &= pawns - 1;
                int sf = sq_file(s);
                if (sf == f1 || sf == f2) continue;
                int v_home = make_sq(sf, (pcol == WHITE) ? 1 : 6);
                Position q = base;
                q.remove_piece(s);
                PawnSig sg = compute_pawn_sig(q);
                if (sg.nb != 5) continue;

                // Determine all possible (trapped_sq, trapped_col) AFTER `cap_col` knight captures `s`!
                vector<pair<int,int>> tr_opts;
                int n_tr_cap = (c1 >= 0 && z1 == cap_z) + (c2 >= 0 && z2 == cap_z);
                int n_tot_cap = is_3c ? 2 : 1;
                bool has_free_cap = (n_tot_cap > n_tr_cap);

                if (has_free_cap) {
                    // Free `cap_col` knight captures `s` -> existing trapped corner stays trapped!
                    // Note: at most 1 corner can be trapped when has_free_cap is true (except 3c_UU: 2 Black knights, if 1 trapped -> 1 free!).
                    if (c1 >= 0 && c2 < 0) tr_opts.push_back({c1, z1});
                    else if (c1 < 0 && c2 >= 0) tr_opts.push_back({c2, z2});
                    else if (c1 < 0 && c2 < 0) tr_opts.push_back({-1, -1});
                    else assert(false);
                }
                // Check if corner knight `c1` can capture `s` directly (leaving `c1` empty and only `c2` trapped!)
                if (c1 >= 0 && z1 == cap_z && (knight_attacks(c1) & (1ULL << s))) {
                    tr_opts.push_back({c2, z2});
                }
                if (c2 >= 0 && z2 == cap_z && (knight_attacks(c2) & (1ULL << s))) {
                    tr_opts.push_back({c1, z1});
                }

                for (auto [tsq, tcol] : tr_opts) {
                    Position fq = q;
                    // Remove any corner knight that jumped out!
                    if (c1 >= 0 && c1 != tsq) fq.remove_piece(c1);
                    if (c2 >= 0 && c2 != tsq) fq.remove_piece(c2);
                    // Verify piece count: 27 if tsq<0 (2 free knights), 28 if tsq>=0 (1 free knight)!
                    assert(fq.piece_count() == (tsq < 0 ? 27 : 28));
                    auto key = make_tuple(is_3c, tu, tl,
                                          get<0>(cap1), get<1>(cap1),
                                          get<0>(cap2), get<1>(cap2),
                                          v_home, tsq, tcol);
                    string fbk = frame_board_key(fq);
                    if (job_fseen[key].insert(fbk).second) {
                        auto& jb = job_map[key];
                        if (jb.frames.empty()) {
                            jb.is_3c = is_3c; jb.tu = tu; jb.tl = tl;
                            jb.caps = {cap1, cap2};
                            jb.v_home = v_home;
                            jb.trapped_sq = tsq; jb.trapped_col = tcol;
                        }
                        jb.frames.push_back(fq);
                    }
                }
            }
        }
    };

    // 3c_UU (26 pair-tags)
    vector<array<int,4>> pairs3c = {{48,41,55,46}, {48,41,53,44}, {48,41,53,46}, {53,44,55,46}};
    for (auto [tu, tl] : tags) {
        for (auto pr : pairs3c) {
            int X1=pr[0], Y1=pr[1], X2=pr[2], Y2=pr[3];
            int c1=-1, c2=-1;
            if (!is_home_excluded(X1, Y1, tu, tl, c1) || !is_home_excluded(X2, Y2, tu, tl, c2)) continue;
            int w1 = (X1==48)?0:(X1==55)?1:-1;
            int w2 = (X2==48)?0:(X2==55)?1:-1;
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
                add_frame_nxp(pos, tu, tl, {X1,Y1,BLACK}, {X2,Y2,BLACK}, c1, c2, 0, 0, true);
            }
        }
    }

    // 3e_UL (96 pair-tags)
    vector<pair<int,int>> HU = {{48,41},{55,46},{53,44},{53,46}};
    vector<pair<int,int>> HL = {{8,17},{15,22},{13,20},{13,22}};
    for (auto [tu, tl] : tags) {
        for (auto [XU, YU] : HU) for (auto [XL, YL] : HL) {
            int cu=-1, cl=-1;
            if (!is_home_excluded(XU, YU, tu, tl, cu) || !is_home_excluded(XL, YL, tu, tl, cl)) continue;
            int wu = (XU==48)?0:(XU==55)?1:-1;
            int wl = (XL==8)?2:(XL==15)?3:-1;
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
                add_frame_nxp(pos, tu, tl, {XU,YU,BLACK}, {XL,YL,WHITE}, cu, cl, zu, zl, false);
            }
        }
    }

    vector<Job15p> jobs;
    for (auto& [k, v] : job_map) jobs.push_back(std::move(v));
    cout << "Collected " << jobs.size() << " total 15-pawn (P1: N x P) pre-D nb=5 jobs! Running parallel Depth-0 BFS...\n";

    long long tot_q = 0, tot_chk = 0, tot_seeds = 0, tot_retro = 0, tot_miss = 0;
    vector<string> fails;

    #pragma omp parallel
    {
        long long lq = 0, lc = 0, ls = 0, lr = 0, lm = 0;
        vector<string> lf;
        #pragma omp for schedule(dynamic, 4)
        for (size_t i = 0; i < jobs.size(); i++) {
            auto [qp, cp, sd, ri, ms] = prove_15p_job(lib, jobs[i]);
            lq += qp; lc += cp; ls += sd; lr += ri; lm += ms;
            if (ms > 0) {
                ostringstream os;
                os << "FAIL_15P 3c=" << jobs[i].is_3c << " tag=" << jobs[i].tu << jobs[i].tl
                   << " v=" << square_name(jobs[i].v_home) << " trap=" << jobs[i].trapped_sq
                   << " F=" << jobs[i].frames.size() << " miss=" << ms;
                lf.push_back(os.str());
            }
        }
        #pragma omp critical
        {
            tot_q += lq; tot_chk += lc; tot_seeds += ls; tot_retro += lr; tot_miss += lm;
            fails.insert(fails.end(), lf.begin(), lf.end());
        }
    }

    double dt = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    cout << "\n========================================================================\n";
    cout << "PRE-D 15-PAWN (P1: N x P) nb=5 CLEAN-ROOM DEPTH-0 RESULTS (" << fixed << setprecision(2) << dt << "s)\n";
    cout << "  Total jobs proved                    : " << jobs.size() << "\n";
    cout << "  Quiet 2-knight states proved Depth-0 : " << tot_q << "\n";
    cout << "  In-check N x P states proved Depth-0 : " << tot_chk << "\n";
    cout << "  Retrograde-impossible (0 pred, W=B=0): " << tot_retro << "\n";
    cout << "  Verified startpos seeds (2 starters) : " << tot_seeds << "\n";
    cout << "  MISS                                 : " << tot_miss << "\n";
    for (size_t i = 0; i < min<size_t>(fails.size(), 25); i++) cout << "  " << fails[i] << "\n";
    cout << "========================================================================\n";
    assert(tot_miss == 0);
    return 0;
}
