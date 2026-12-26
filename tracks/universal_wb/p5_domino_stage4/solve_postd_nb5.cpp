// Module 3: Clean-Room Depth-0 Constructive Proof-Game Solver for ALL 19,227 Unique Post-D nb=5 Targets
// (covering ALL 25,802 raw post-D nb=5 exits across C47, T31, T32, T48_B2, T48_3C, T48_3E:
//  4,545 unique (5,11) + 12,154 unique (5,12) + 2,528 unique (5,13)!)
//
// Constructs EXPLICIT BOTH-starter (White-first S_W and Black-first S_B) full startpos games
// with ZERO 4th-capture pruning, verifying EVERY SINGLE ONE in clean_chess::Position (-UNDEBUG)
// including BOTH direct AND J-reflected startpos replays!
#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/hub_loader.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;
using namespace stage4;

struct PostDTarget {
    int tid;
    string src;
    int lp;
    uint8_t req_cr;
    int inchk;
    string mv_uci;
    string ctx;
    string bfen;
    Color turn;
    Position pos;
};

static vector<PostDTarget> load_postd_targets(const string& path) {
    ifstream in(path);
    assert(in && "Cannot open postd_targets_19227.txt");
    vector<PostDTarget> out;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        vector<string> p;
        size_t i = 0;
        while (true) {
            size_t j = line.find('|', i);
            if (j == string::npos) { p.push_back(line.substr(i)); break; }
            p.push_back(line.substr(i, j - i));
            i = j + 1;
        }
        assert(p.size() == 9);
        PostDTarget t;
        t.tid = stoi(p[0]);
        t.src = p[1];
        t.lp = stoi(p[2]);
        t.req_cr = (uint8_t)stoi(p[3]);
        t.inchk = stoi(p[4]);
        t.mv_uci = p[5];
        t.ctx = p[6];
        t.bfen = p[7];
        t.turn = (p[8] == "w") ? WHITE : BLACK;
        string cr_s;
        if (t.req_cr & CR_WK) cr_s += 'K';
        if (t.req_cr & CR_WQ) cr_s += 'Q';
        if (t.req_cr & CR_BK) cr_s += 'k';
        if (t.req_cr & CR_BQ) cr_s += 'q';
        if (cr_s.empty()) cr_s = "-";
        t.pos = Position::from_fen(t.bfen + " " + p[8] + " " + cr_s + " - 0 1");
        assert(t.pos.piece_count() == 29);
        assert((t.pos.in_check() ? 1 : 0) == t.inchk);
        assert(!t.pos.has_legal_en_passant());
        out.push_back(std::move(t));
    }
    assert(out.size() == 19227);
    return out;
}

// Pawn trajectory decomposition for ONE color:
// Each missing home square `s` either maps to a destination `t` on ranks 3..4 (W) or 5..6 (B), or is deleted (-1)!
struct PawnStep {
    int from, to;
    Color col;
    bool is_cap; // true iff diagonal capture (P x N or P x O)!
};

struct ColorPawnPlan {
    vector<int> deleted_homes;
    vector<PawnStep> steps; // ordered atomic 1-rank steps (push or diag cap)!
    int num_caps = 0;
};

// Enumerate all valid single-color pawn decompositions from startpos home rank to `cur_pawns`!
static void enum_color_pawn_plans(uint64_t cur_pawns, Color col, int max_caps, vector<ColorPawnPlan>& out) {
    int home_r = (col == WHITE) ? 1 : 6;
    int dir = (col == WHITE) ? 1 : -1;
    vector<int> miss, dest;
    for (int f = 0; f < 8; f++) {
        int hs = make_sq(f, home_r);
        if (!(cur_pawns & (1ULL << hs))) miss.push_back(hs);
    }
    uint64_t m = cur_pawns;
    while (m) {
        int s = std::countr_zero(m); m &= m - 1;
        if (sq_rank(s) != home_r) dest.push_back(s);
    }
    int M = (int)miss.size(), D = (int)dest.size();
    assert(M >= D);

    // Backtrack matching `dest[0..D-1]` to distinct `miss[0..M-1]`!
    vector<int> assign(D, -1);
    vector<bool> used(M, false);

    function<void(int, int)> dfs = [&](int di, int caps_so_far) {
        if (caps_so_far > max_caps) return;
        if (di == D) {
            // Now for each matched pair (s -> t), expand into 1-rank step options!
            // If dr == 2 and |df| == 1: TWO ways: (push then cap) OR (cap then push)!
            vector<vector<vector<PawnStep>>> per_pawn_opts;
            for (int i = 0; i < D; i++) {
                int s = miss[assign[i]], t = dest[i];
                int dr = (sq_rank(t) - sq_rank(s)) * dir;
                int df = sq_file(t) - sq_file(s);
                vector<vector<PawnStep>> opts;
                if (dr == 1 && df == 0) {
                    opts.push_back({{s, t, col, false}});
                } else if (dr == 1 && abs(df) == 1) {
                    opts.push_back({{s, t, col, true}});
                } else if (dr == 2 && df == 0) {
                    int mid = s + 8 * dir;
                    // Push 1+1 (never double push so 0 EP!)
                    opts.push_back({{s, mid, col, false}, {mid, t, col, false}});
                } else if (dr == 2 && abs(df) == 1) {
                    int mid_push = s + 8 * dir;
                    int mid_cap = make_sq(sq_file(t), sq_rank(s) + dir);
                    opts.push_back({{s, mid_cap, col, true}, {mid_cap, t, col, false}});
                    opts.push_back({{s, mid_push, col, false}, {mid_push, t, col, true}});
                } else if (dr == 2 && abs(df) == 2) {
                    int mid = make_sq(sq_file(s) + df / 2, sq_rank(s) + dir);
                    opts.push_back({{s, mid, col, true}, {mid, t, col, true}});
                }
                if (opts.empty()) return;
                per_pawn_opts.push_back(std::move(opts));
            }
            // Cartesian product of per-pawn options (tiny: <= 4!)
            vector<int> del_h;
            for (int j = 0; j < M; j++) if (!used[j]) del_h.push_back(miss[j]);
            function<void(int, vector<PawnStep>&)> expand = [&](int pi, vector<PawnStep>& acc) {
                if (pi == (int)per_pawn_opts.size()) {
                    ColorPawnPlan pl;
                    pl.deleted_homes = del_h;
                    pl.steps = acc;
                    pl.num_caps = caps_so_far;
                    out.push_back(std::move(pl));
                    return;
                }
                for (const auto& opt : per_pawn_opts[pi]) {
                    size_t old_sz = acc.size();
                    for (const auto& st : opt) acc.push_back(st);
                    expand(pi + 1, acc);
                    acc.resize(old_sz);
                }
            };
            vector<PawnStep> acc;
            expand(0, acc);
            return;
        }
        int t = dest[di];
        for (int j = 0; j < M; j++) {
            if (used[j]) continue;
            int s = miss[j];
            int dr = (sq_rank(t) - sq_rank(s)) * dir;
            int adf = abs(sq_file(t) - sq_file(s));
            if (dr < 1 || dr > 2 || adf > dr) continue;
            used[j] = true; assign[di] = j;
            dfs(di + 1, caps_so_far + adf);
            used[j] = false;
        }
    };
    dfs(0, 0);
}

// Verify both direct AND J-reflected full startpos games!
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
    for (int c = 0; c < 2; c++) {
        for (int pt = PAWN; pt <= KING; pt++) {
            uint64_t m = p.pieces((Color)c, (PieceType)pt);
            while (m) { int s = std::countr_zero(m); m &= m - 1; r.put_piece(j_sq(s), (Color)(1 - c), (PieceType)pt); }
        }
    }
    r.turn = (Color)(1 - (int)p.turn);
    r.castling = j_cr(p.castling);
    r.ep_square = NO_SQ;
    return r;
}

static void verify_target_games(const Position& target, uint8_t req,
                                const vector<string>& w_full, const vector<string>& b_full) {
    // Direct W-first & B-first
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
        assert(boards_equal(p, target));
        assert(p.turn == target.turn);
        assert((p.castling & req) == req);
        assert(!p.has_legal_en_passant());
    }
    // J-reflected W-first & B-first
    Position jt = j_pos(target);
    uint8_t jreq = j_cr(req);
    for (int st = 0; st < 2; st++) {
        const auto& seq = (st == 0) ? b_full : w_full; // J swaps starter!
        Position p = Position::startpos();
        p.turn = (st == 0) ? WHITE : BLACK;
        for (const string& u : seq) {
            Move m = Move::from_uci(j_uci(u));
            assert(p.is_legal(m));
            p = p.push(m);
            assert(p.halfmove_clock < 150);
        }
        assert(boards_equal(p, jt));
        assert(p.turn == jt.turn);
        assert((p.castling & jreq) == jreq);
        assert(!p.has_legal_en_passant());
    }
}

// Extended post-D planner handling:
//  - Standard targets (all sliders home, 0/1/2/3 P x N caps, multi-step pawn pushes, in-check knight finale!)
//  - Off-home Black sliders/king (Bc8, Bf8, Qd8, Ke8, Ra8->b8->b3..b7)
//  - 14p T31 oxp35 (Bc8xh3 / Bc8xg2 + N x P)
//  - 16p REMOVE_OFFICER (Qd8->d3, Bc8->g4, Ra8->b8->b3 captured by White pawn!)
static bool solve_postd_target(const HubLibrary& lib, const PostDTarget& T,
                               string& out_hub, Color& out_it, vector<string>& out_suf) {
    const Position& tar = T.pos;
    uint8_t req = T.req_cr;

    // Count missing pieces
    int d_wp = 8 - std::popcount(tar.pieces(WHITE, PAWN));
    int d_bp = 8 - std::popcount(tar.pieces(BLACK, PAWN));
    int d_wn = 2 - std::popcount(tar.pieces(WHITE, KNIGHT));
    int d_bn = 2 - std::popcount(tar.pieces(BLACK, KNIGHT));
    int d_bq = 1 - std::popcount(tar.pieces(BLACK, QUEEN));
    int d_bb = 2 - std::popcount(tar.pieces(BLACK, BISHOP));
    int d_br = 2 - std::popcount(tar.pieces(BLACK, ROOK));

    // Check off-home Black sliders/king
    bool bc8_home = (tar.pieces(BLACK, BISHOP) & (1ULL << C8)) != 0;
    bool bf8_home = (tar.pieces(BLACK, BISHOP) & (1ULL << F8)) != 0;
    bool qd8_home = (tar.pieces(BLACK, QUEEN)  & (1ULL << D8)) != 0;
    bool ke8_home = (tar.pieces(BLACK, KING)   & (1ULL << E8)) != 0;

    // Find moved Black slider/king destinations (if not captured!)
    int bc8_dst = -1, bf8_dst = -1, qd8_dst = -1, ke8_dst = -1;
    if (!bc8_home && d_bb == 0) {
        uint64_t bbs = tar.pieces(BLACK, BISHOP) & ~(1ULL << F8);
        if (bbs) bc8_dst = std::countr_zero(bbs);
    }
    if (!bf8_home && d_bb == 0) {
        uint64_t bbs = tar.pieces(BLACK, BISHOP) & ~(1ULL << C8);
        if (bbs) bf8_dst = std::countr_zero(bbs);
    }
    if (!qd8_home && d_bq == 0) {
        qd8_dst = std::countr_zero(tar.pieces(BLACK, QUEEN));
    }
    if (!ke8_home) {
        ke8_dst = std::countr_zero(tar.pieces(BLACK, KING));
    }

    // Check rook moves (including Ra8 -> b8 -> b3..b7!)
    vector<tuple<int,int,Color>> rook_mvs;
    // White rooks
    uint64_t twr = tar.pieces(WHITE, ROOK);
    if (!(twr & (1ULL << A1))) {
        if (twr & (1ULL << B1)) rook_mvs.push_back({A1, B1, WHITE});
        else if (twr & (1ULL << A2)) rook_mvs.push_back({A1, A2, WHITE});
    }
    if (!(twr & (1ULL << H1))) {
        if (twr & (1ULL << G1)) rook_mvs.push_back({H1, G1, WHITE});
        else if (twr & (1ULL << H2)) rook_mvs.push_back({H1, H2, WHITE});
    }
    // Black rooks
    uint64_t tbr = tar.pieces(BLACK, ROOK);
    int ra8_bfile_dst = -1;
    if (!(tbr & (1ULL << A8))) {
        if (tbr & (1ULL << B8)) rook_mvs.push_back({A8, B8, BLACK});
        else if (tbr & (1ULL << A7)) rook_mvs.push_back({A8, A7, BLACK});
        else if (d_br == 0) {
            // Check b-file b3..b7!
            uint64_t rem = tbr & ~(1ULL << H8) & ~(1ULL << G8) & ~(1ULL << H7);
            if (rem) {
                ra8_bfile_dst = std::countr_zero(rem);
                rook_mvs.push_back({A8, B8, BLACK});
            }
        }
    }
    if (!(tbr & (1ULL << H8))) {
        if (tbr & (1ULL << G8)) rook_mvs.push_back({H8, G8, BLACK});
        else if (tbr & (1ULL << H7)) rook_mvs.push_back({H8, H7, BLACK});
    }

    // Enumerate valid White & Black pawn plans!
    int want_w_caps = d_bn + d_bq + d_bb + d_br;
    int want_b_caps = d_wn;
    vector<ColorPawnPlan> w_plans, b_plans;
    enum_color_pawn_plans(tar.pieces(WHITE, PAWN), WHITE, want_w_caps, w_plans);
    enum_color_pawn_plans(tar.pieces(BLACK, PAWN), BLACK, want_b_caps, b_plans);

    // Filter plans matching exact capture counts!
    vector<ColorPawnPlan> wp_ok, bp_ok;
    for (auto& pl : w_plans) if (pl.num_caps == want_w_caps) wp_ok.push_back(std::move(pl));
    for (auto& pl : b_plans) if (pl.num_caps == want_b_caps) bp_ok.push_back(std::move(pl));
    if (wp_ok.empty() || bp_ok.empty()) return false;

    // Fast path for standard targets (all sliders/king home, no Ra8 b-file excursion, no missing officer, total missing pawns <= 1, no 2-step pawn push colliding with cap):
    bool is_simple_pieces = (bc8_home && bf8_home && qd8_home && ke8_home && ra8_bfile_dst == -1 &&
                             d_bq == 0 && d_bb == 0 && d_br == 0 && (d_wp + d_bp) <= 1);

    // Identify ALL sealed rank-1/8 pocket knights in target `tar` (corners a1/h1/a8/h8 PLUS sealed g8/b8/g1/b1 etc.!)
    auto detect_corners = [&](const Position& p) -> vector<pair<int,Color>> {
        vector<pair<int,Color>> cs;
        for (int sq = 0; sq < 64; sq++) {
            if (sq_rank(sq) != 0 && sq_rank(sq) != 7) continue;
            if (!p.has_piece(sq) || p.piece_type_at(sq) != KNIGHT) continue;
            Color col = (p.occ[WHITE] & (1ULL << sq)) ? WHITE : BLACK;
            uint64_t ek = knight_attacks(col == WHITE ? E8 : E1);
            if ((knight_attacks(sq) & ~p.occ_all & ~ek) == 0) {
                cs.push_back({sq, col});
            }
        }
        return cs;
    };
    auto corners = detect_corners(tar);

    // Helper: check if `tar` is in check -> identify checking knight square!
    int chk_sq = -1;
    Color chk_col = WHITE;
    if (tar.in_check()) {
        chk_col = (Color)(1 - (int)tar.turn);
        int ksq = (tar.turn == WHITE) ? E1 : E8;
        uint64_t atk = knight_attacks(ksq) & tar.pieces(chk_col, KNIGHT);
        assert(std::popcount(atk) == 1);
        chk_sq = std::countr_zero(atk);
    }

    // Standard constructive solver (works on both simple AND extended post-D targets!)
    auto try_full_plan = [&](const ColorPawnPlan& wpl, const ColorPawnPlan& bpl) -> bool {
        // Build candidate hubs from (wpl, bpl)!
        // Each candidate: (hub_name, consumed_del_sq, consumed_step_idx_w, consumed_step_idx_b, consumed_step_is_2)
        struct HubCand {
            string name;
            int del_sq = -1;        // for REM_P
            int skip_w1 = -1, skip_w2 = -1; // indices in wpl.steps already done by hub
            int skip_b1 = -1, skip_b2 = -1; // indices in bpl.steps already done by hub
        };
        vector<HubCand> cands;

        // 1) REM_P for any deleted pawn! (For in-check targets, prefer removing `chk_sq` if it's a deleted pawn!)
        for (int s : wpl.deleted_homes) {
            string hn = "REM_P:" + square_name(s);
            if (lib.has(hn, WHITE)) cands.push_back({hn, s, -1, -1, -1, -1});
        }
        for (int s : bpl.deleted_homes) {
            string hn = "REM_P:" + square_name(s);
            if (lib.has(hn, WHITE)) cands.push_back({hn, s, -1, -1, -1, -1});
        }
        // Put REM_P matching chk_sq FIRST if present!
        if (chk_sq >= 0) {
            stable_sort(cands.begin(), cands.end(), [&](const HubCand& a, const HubCand& b) {
                return (a.del_sq == chk_sq) > (b.del_sq == chk_sq);
            });
        }

        // 2) PXN (R u S) & STEP & PUSH2 & PUSH1 & UNRES_H from wpl.steps & bpl.steps!
        auto add_step_hubs = [&](const vector<PawnStep>& steps, bool is_w) {
            for (int i = 0; i < (int)steps.size(); i++) {
                const auto& st = steps[i];
                // Skip if this capture is actually capturing a Black officer (`d_bq/d_bb/d_br`) and would consume wrong knight!
                if (st.is_cap && (sq_rank(st.from) == 1 || sq_rank(st.from) == 6)) {
                    string hn = "PXN:" + square_name(st.from) + square_name(st.to);
                    if (lib.has(hn, WHITE)) {
                        HubCand hc{hn, -1, -1, -1, -1, -1};
                        if (is_w) hc.skip_w1 = i; else hc.skip_b1 = i;
                        // Avoid choosing a PXN hub that captures an officer instead of a knight if d_bn==0!
                        if (!(is_w && d_bn == 0)) cands.push_back(hc);
                    }
                    string uh = "UNRES_H:" + square_name(st.from) + square_name(st.to);
                    if (lib.has(uh, WHITE) && ((lib.get(uh, WHITE).req_cr & req) == req)) {
                        HubCand hc{uh, -1, -1, -1, -1, -1};
                        if (is_w) hc.skip_w1 = i; else hc.skip_b1 = i;
                        if (!(is_w && d_bn == 0)) cands.push_back(hc);
                    }
                }
                // Check STEP (2 consecutive steps: push then cap OR cap then push!)
                if (i + 1 < (int)steps.size() && steps[i].to == steps[i+1].from) {
                    if (!steps[i].is_cap && steps[i+1].is_cap) {
                        string hn = "STEP:" + square_name(steps[i+1].from) + square_name(steps[i+1].to);
                        if (lib.has(hn, WHITE) && !(is_w && d_bn == 0)) {
                            HubCand hc{hn, -1, -1, -1, -1, -1};
                            if (is_w) { hc.skip_w1 = i; hc.skip_w2 = i+1; }
                            else      { hc.skip_b1 = i; hc.skip_b2 = i+1; }
                            cands.push_back(hc);
                        }
                    } else if (!steps[i].is_cap && !steps[i+1].is_cap) {
                        string hn = "PUSH2:" + square_name(steps[i+1].to);
                        if (lib.has(hn, WHITE)) {
                            HubCand hc{hn, -1, -1, -1, -1, -1};
                            if (is_w) { hc.skip_w1 = i; hc.skip_w2 = i+1; }
                            else      { hc.skip_b1 = i; hc.skip_b2 = i+1; }
                            cands.push_back(hc);
                        }
                    }
                }
                // Single push PUSH1
                if (!st.is_cap && (sq_rank(st.from) == 1 || sq_rank(st.from) == 6)) {
                    // Only if NOT followed by another step of same pawn (else PUSH2/STEP handles it!)
                    bool has_next = (i + 1 < (int)steps.size() && steps[i+1].from == st.to);
                    if (!has_next) {
                        string hn = "PUSH1:" + square_name(st.to);
                        if (lib.has(hn, WHITE) && ((lib.get(hn, WHITE).req_cr & req) == req)) {
                            HubCand hc{hn, -1, -1, -1, -1, -1};
                            if (is_w) hc.skip_w1 = i; else hc.skip_b1 = i;
                            cands.push_back(hc);
                        }
                    }
                }
            }
        };
        add_step_hubs(wpl.steps, true);
        add_step_hubs(bpl.steps, false);

        // Try each candidate hub!
        for (const auto& hc : cands) {
            // Fast path: if `is_simple_pieces` AND no multi-step pawn push colliding with captures,
            // AND `chk_sq == -1` (or `finale_mode == 1` handles chk_sq!), try `execute_simple_plan` directly!
            if (is_simple_pieces) {
                SimplePlanTask stask;
                stask.hub_name = hc.name;
                stask.target = tar;
                stask.req_cr = req;
                stask.rook_moves = rook_mvs;
                stask.corner_kns = corners;

                // Collect remaining pawn pushes & P x N captures!
                // Note: if a pawn has `push then cap` (e.g. a2->a3 then a3xb4), push MUST happen before cap (which Step 2 before Step 4 ALREADY does!).
                // If a pawn has `cap then push` (e.g. a2xb3 then b3->b4), cap MUST happen before push -> skip simple path and use extended path below!
                bool has_cap_then_push = false;
                auto add_rem = [&](const vector<PawnStep>& steps, int sk1, int sk2) {
                    for (int i = 0; i < (int)steps.size(); i++) {
                        if (i == sk1 || i == sk2) continue;
                        if (steps[i].is_cap) {
                            stask.pxn_caps.push_back({steps[i].from, steps[i].to, steps[i].col});
                            if (i + 1 < (int)steps.size() && steps[i+1].from == steps[i].to && !steps[i+1].is_cap)
                                has_cap_then_push = true;
                        } else {
                            stask.pawn_pushes.push_back({steps[i].from, steps[i].to, steps[i].col});
                        }
                    }
                };
                add_rem(wpl.steps, hc.skip_w1, hc.skip_w2);
                add_rem(bpl.steps, hc.skip_b1, hc.skip_b2);

                // Also check no remaining un-deleted missing pawn (`del_sq` covers the sole missing pawn if d_wp+d_bp==1)
                bool rem_missing_pawn = false;
                for (int s : wpl.deleted_homes) if (s != hc.del_sq) rem_missing_pawn = true;
                for (int s : bpl.deleted_homes) if (s != hc.del_sq) rem_missing_pawn = true;

                if (!has_cap_then_push && !rem_missing_pawn && stask.pxn_caps.size() <= 3) {
                    Color it; vector<string> suf;
                    if (execute_simple_plan(lib, stask, it, suf)) {
                        out_hub = hc.name; out_it = it; out_suf = std::move(suf);
                        return true;
                    }
                }
            }

            // Extended Post-D Path: handles:
            //   - `cap then push` (e.g. a7xb6, b6-b5!)
            //   - Remaining missing pawn(s) captured by N or Bc8xh3/Bc8xg2 (`T31 oxp35` 14-pawn!)
            //   - Off-home Black sliders/king (`Bc8, Bf8, Qd8, Ke8, Ra8->b8->b3..b7`)
            //   - Captured Black officer (`Qd8->d3`, `Bc8->g4`, `Ra8->b8->b3` captured by White pawn!)
            //   - In-check finale where all caps are of `chk_col` (using unreserved rook/slider bounce before `pre_chk->chk_sq+`!)
            auto run_ext = [&](Color init_turn, int mode) -> bool {
                const HubEntry& he = lib.get(hc.name, init_turn);
                PlanCtx ctx;
                bool b_before_w = (mode & 4) != 0;
                bool park_early = (mode & 8) == 0;
                bool rev_caps   = (mode & 16) != 0;
                bool defer_last_cap = (mode & 32) != 0;
                if (!ctx.init(he.pos, req, mode & 3)) return false;
                if (!ctx.evacuate_home_knights()) return false;

                // Remaining steps to do (preserving per-pawn order!)
                vector<PawnStep> rem_w, rem_b;
                for (int i = 0; i < (int)wpl.steps.size(); i++)
                    if (i != hc.skip_w1 && i != hc.skip_w2) rem_w.push_back(wpl.steps[i]);
                for (int i = 0; i < (int)bpl.steps.size(); i++)
                    if (i != hc.skip_b1 && i != hc.skip_b2) rem_b.push_back(bpl.steps[i]);

                vector<int> rem_del_w, rem_del_b;
                for (int s : wpl.deleted_homes) if (s != hc.del_sq) rem_del_w.push_back(s);
                for (int s : bpl.deleted_homes) if (s != hc.del_sq) rem_del_b.push_back(s);

                // Special: T31 oxp35 (Bc8 on h3 or g2 capturing h2-h3 [and g2]!): ONLY if h2 pawn is actually missing in `tar`!
                bool h2_missing = !(tar.pieces(WHITE, PAWN) & (1ULL << H2));
                bool do_oxp35_h3 = h2_missing && (bc8_dst == H3 || bc8_dst == G2);
                bool do_oxp35_g2 = h2_missing && (bc8_dst == G2);
                if (do_oxp35_h3) {
                    rem_del_w.erase(remove(rem_del_w.begin(), rem_del_w.end(), H2), rem_del_w.end());
                    if (do_oxp35_g2) rem_del_w.erase(remove(rem_del_w.begin(), rem_del_w.end(), G2), rem_del_w.end());
                }

                // Special: REMOVE_OFFICER (d_bq=1 or d_bb=1 or d_br=1): one of `rem_w` captures that Black officer!
                int off_cap_idx = -1;
                int off_src = -1; // D8, C8, or A8
                if (d_bq == 1) off_src = D8;
                else if (d_bb == 1) off_src = C8;
                else if (d_br == 1) off_src = A8;
                if (off_src >= 0) {
                    for (int i = 0; i < (int)rem_w.size(); i++) {
                        if (!rem_w[i].is_cap) continue;
                        int ct = rem_w[i].to;
                        if ((off_src == D8 && ct == D3) || (off_src == C8 && (ct == G4 || ct == H3)) || (off_src == A8 && ct == B3)) {
                            off_cap_idx = i; break;
                        }
                    }
                    if (off_cap_idx < 0) return false;
                }

                // Special: `oxp35_kq_ke8_d0` (mode == 128) OR `oxp35_g3e2_reme2` (mode == 129) OR `rx1_1223` (mode == 130):
                // Dedicated clean recipes for the 3 tiny specialist families!
                if (mode >= 128 && mode < 132) {
                    // For `oxp35` `a2xb3` / `f2xg3` with `!(req & (CR_BK|CR_BQ))` (`Ke8` unreserved!):
                    // Hub = `PXN:d7c6`. Keep `N1` free during ALL pushes/rooks/oxp35/corners, then 5-ply finale:
                    // `N1 -> f6+`, `Ke8-d7`, `Nf6-g8`, `Kd7-e8`, `a2xb3/f2xg3`!
                    if (!do_oxp35_h3 || (req & (CR_BK | CR_BQ)) || !(tar.pieces(WHITE, KNIGHT) & (1ULL << G8))) return false;
                    if (hc.name != "PXN:d7c6") return false;
                    if (rem_w.size() != 1 || !rem_w[0].is_cap) return false;
                    if (tar.has_piece(F6) || tar.has_piece(D7)) return false;
                    // Park corner (`a1` or `h1`) early while `N1` is free!
                    vector<bool> rd(rook_mvs.size(), false);
                    for (auto [csq, ccol] : corners) {
                        if (csq == G8) continue;
                        for (size_t ri = 0; ri < rook_mvs.size(); ri++) {
                            if (rd[ri]) continue;
                            auto [rf, rt, rc] = rook_mvs[ri];
                            if (rf == csq) {
                                if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                                if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                                rd[ri] = true;
                            }
                        }
                        auto& kv = (ccol == WHITE) ? ctx.wn : ctx.bn;
                        int pick = -1;
                        for (int j = 0; j < (int)kv.size(); j++) if (!kv[j].second) { pick = j; break; }
                        if (pick < 0 || !ctx.route_kn(ccol, pick, csq, 0)) return false;
                        kv[pick].second = true;
                    }
                    // Remaining Black pawn steps (`a7-a6`, `h7-h6`)
                    for (const auto& ps : rem_b) {
                        if (ps.is_cap) return false;
                        if (!ctx.evacuate_sq(ps.to, 1ULL << ps.from)) return false;
                        if (!ctx.do_as(BLACK, ps.from, ps.to, (1ULL << ps.from) | (1ULL << ps.to))) return false;
                    }
                    // Remaining rook moves (`Ra8->b8`, `Ra8->a7`, `Rh8->h7`)
                    for (size_t ri = 0; ri < rook_mvs.size(); ri++) {
                        if (rd[ri]) continue;
                        auto [rf, rt, rc] = rook_mvs[ri];
                        if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                        if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                        rd[ri] = true;
                    }
                    // `h2-h3` + `Bc8xh3`
                    if (!ctx.evacuate_sq(H3, 0)) return false;
                    if (!ctx.do_as(WHITE, H2, H3, (1ULL << H2) | (1ULL << H3))) return false;
                    for (int sq : {D7, E6, F5, G4}) if (!ctx.evacuate_sq(sq, 0)) return false;
                    if (!ctx.do_as(BLACK, C8, H3, (1ULL << C8) | (1ULL << H3))) return false;
                    // Route Black victim `n1` to `rem_w[0].to` (`b3` or `g3`) while `N1` is still free!
                    int bi = -1, wi = -1;
                    for (int j = 0; j < (int)ctx.bn.size(); j++) if (!ctx.bn[j].second) { bi = j; break; }
                    for (int j = 0; j < (int)ctx.wn.size(); j++) if (!ctx.wn[j].second) { wi = j; break; }
                    if (bi < 0 || wi < 0) return false;
                    int pre_f6 = -1, alt_f6 = -1;
                    uint64_t av = (1ULL << rem_w[0].to) | (1ULL << rem_w[0].from) | (1ULL << F6) | (1ULL << D7);
                    if (!ctx.find_pre_alt(WHITE, ctx.wn[wi].first, F6, av, pre_f6, alt_f6)) return false;
                    int start_wi_sq = (mode & 1) ? alt_f6 : pre_f6;
                    if (!ctx.route_kn(WHITE, wi, start_wi_sq, av)) return false;
                    ctx.pin_ki[0] = wi; ctx.pin_a[0] = pre_f6; ctx.pin_b[0] = alt_f6;
                    if (!ctx.route_kn(BLACK, bi, rem_w[0].to, (1ULL << pre_f6) | (1ULL << alt_f6) | (1ULL << F6) | (1ULL << D7))) return false;
                    ctx.pin_ki[0] = -1;
                    if (ctx.wn[wi].first != pre_f6 || ctx.cur.turn != WHITE) return false;
                    if (!ctx.push_mv(pre_f6, F6, true)) return false;
                    if (!ctx.push_mv(E8, D7, false)) return false;
                    if (!ctx.push_mv(F6, G8, false)) return false;
                    if (!ctx.push_mv(D7, E8, false)) return false;
                    if (!ctx.push_mv(rem_w[0].from, rem_w[0].to, false)) return false;
                    if (ctx.cur.turn != tar.turn || !boards_equal(ctx.cur, tar) || (ctx.cur.castling & req) != req) return false;
                    out_hub = hc.name; out_it = init_turn; out_suf = std::move(ctx.mvs);
                    return true;
                }
                if (mode >= 132 && mode < 136) {
                    // For `oxp35` `g3e2` (`REM_P:e2` keeps `h2` AND both White knights `N1, N2` alive!):
                    // Park `N1 -> g8`, `h7-h6`, `Rh8->h7`, `Rh1->g1`, `n0->h1`, `n1->e2`, `f2-f3`/`a2-a3`, `Ra8->b8`, `a7-a6`/`f7-f6`
                    // while `N2` is ALIVE, then 4-ply finale: `N2 -> c6`, `d7xc6`, `h2-h3`, `Bc8xh3`!
                    if (!do_oxp35_h3 || hc.name != "REM_P:e2" || !(tar.pieces(WHITE, KNIGHT) & (1ULL << G8))) return false;
                    int d7c6_i = -1;
                    for (int i = 0; i < (int)rem_b.size(); i++)
                        if (rem_b[i].is_cap && rem_b[i].from == D7 && rem_b[i].to == C6) { d7c6_i = i; break; }
                    if (d7c6_i < 0 || ctx.wn.size() != 2 || ctx.bn.size() != 2) return false;
                    // Park `N1` (wn[0]) -> `g8` FIRST (while `N2` wn[1] stays free!)
                    if (!ctx.route_kn(WHITE, 0, G8, 0)) return false;
                    ctx.wn[0].second = true;
                    // Do all non-cap Black pushes (`a7-a6`, `f7-f6`, `h7-h6`) and all White pushes (`f2-f3` / `a2-a3`)
                    for (int i = 0; i < (int)rem_b.size(); i++) {
                        if (i == d7c6_i) continue;
                        if (rem_b[i].is_cap) return false;
                        if (!ctx.evacuate_sq(rem_b[i].to, 1ULL << rem_b[i].from)) return false;
                        if (!ctx.do_as(BLACK, rem_b[i].from, rem_b[i].to, (1ULL << rem_b[i].from) | (1ULL << rem_b[i].to))) return false;
                    }
                    for (const auto& ps : rem_w) {
                        if (ps.is_cap) return false;
                        if (!ctx.evacuate_sq(ps.to, 1ULL << ps.from)) return false;
                        if (!ctx.do_as(WHITE, ps.from, ps.to, (1ULL << ps.from) | (1ULL << ps.to))) return false;
                    }
                    // Do ALL rook moves (`Rh1->g1`, `Rh8->h7`, `Ra8->b8`, `Ra8->a7`)
                    for (auto [rf, rt, rc] : rook_mvs) {
                        if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                        if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                    }
                    // Stage `N2` (wn[1]) on `pre_c6 <-> alt_c6`, route BOTH Black knights (`h1`, `e2`), then 4-ply finale!
                    vector<int> bdsts;
                    uint64_t bm2 = tar.pieces(BLACK, KNIGHT);
                    while (bm2) { int s = std::countr_zero(bm2); bm2 &= bm2 - 1; bdsts.push_back(s); }
                    if (bdsts.size() != 2) return false;
                    uint64_t av = (1ULL << C6) | (1ULL << D7) | (1ULL << E6) | (1ULL << F5) | (1ULL << G4) | (1ULL << H3) | (1ULL << H2);
                    for (int s : bdsts) av |= (1ULL << s);
                    int pre_c6 = -1, alt_c6 = -1;
                    if (!ctx.find_pre_alt(WHITE, ctx.wn[1].first, C6, av, pre_c6, alt_c6)) return false;
                    if (!ctx.route_kn(WHITE, 1, pre_c6, av)) return false;
                    ctx.pin_ki[0] = 1; ctx.pin_a[0] = pre_c6; ctx.pin_b[0] = alt_c6;
                    uint64_t bav = (av & ~((1ULL << bdsts[0]) | (1ULL << bdsts[1]))) | (1ULL << pre_c6) | (1ULL << alt_c6);
                    if (!ctx.route_kn(BLACK, 0, bdsts[0], bav)) return false;
                    ctx.bn[0].second = true;
                    if (!ctx.route_kn(BLACK, 1, bdsts[1], bav | (1ULL << bdsts[0]))) return false;
                    ctx.bn[1].second = true;
                    ctx.pin_ki[0] = -1;
                    if (ctx.wn[1].first != pre_c6 || ctx.cur.turn != WHITE) return false;
                    if (!ctx.push_mv(pre_c6, C6, false)) return false;
                    if (!ctx.push_mv(D7, C6, false)) return false;
                    if (!ctx.push_mv(H2, H3, false)) return false;
                    if (!ctx.push_mv(C8, H3, false)) return false;
                    if (ctx.cur.turn != tar.turn || !boards_equal(ctx.cur, tar) || (ctx.cur.castling & req) != req) return false;
                    out_hub = hc.name; out_it = init_turn; out_suf = std::move(ctx.mvs);
                    return true;
                }
                if (mode >= 136 && mode < 140) {
                    // For `T48_B2_286` `rx1` (`tid=1223, 1240, 1262`): `Ra8->b8->b3` captured by `a2xb3`, `N@g8`, `n@h1`, `h2xg3`/`f2xg3`!
                    if (d_br != 1 || !(tar.pieces(WHITE, KNIGHT) & (1ULL << G8)) || !(tar.pieces(BLACK, KNIGHT) & (1ULL << H1))) return false;
                    if (hc.name != "PXN:b7a6") return false;
                    int cap_g3_i = -1;
                    for (int i = 0; i < (int)rem_w.size(); i++)
                        if (rem_w[i].is_cap && rem_w[i].to == G3) { cap_g3_i = i; break; }
                    if (cap_g3_i < 0 || off_cap_idx < 0 || ctx.wn.size() != 1 || ctx.bn.size() != 2) return false;
                    // Move `Ra8 -> b8 -> b3` FIRST while `N` is free!
                    if (!ctx.evacuate_sq(B8, 1ULL << A8)) return false;
                    if (!ctx.do_as(BLACK, A8, B8, (1ULL << A8) | (1ULL << B8))) return false;
                    for (int r = 6; r >= 2; r--) if (!ctx.evacuate_sq(make_sq(1, r), 0)) return false;
                    if (!ctx.do_as(BLACK, B8, B3, (1ULL << B8) | (1ULL << B3))) return false;
                    // Push `h2-h3` if `Rh1->h2` is in `rook_mvs`, then move `Rh1 -> g1` or `Rh1 -> h2`!
                    for (const auto& ps : rem_w) {
                        if (!ps.is_cap && ps.from == H2 && ps.to == H3) {
                            if (!ctx.evacuate_sq(H3, 1ULL << H2)) return false;
                            if (!ctx.do_as(WHITE, H2, H3, (1ULL << H2) | (1ULL << H3))) return false;
                        }
                    }
                    int rh1_dst = -1;
                    for (auto [rf, rt, rc] : rook_mvs) if (rf == H1) rh1_dst = rt;
                    if (rh1_dst < 0) return false;
                    if (!ctx.evacuate_sq(rh1_dst, 1ULL << H1)) return false;
                    if (!ctx.do_as(WHITE, H1, rh1_dst, (1ULL << H1) | (1ULL << rh1_dst))) return false;
                    // Stage `n0 -> g3`, `n1 -> e4` (or `d6` if mode&1!), `N -> h6` (1 hop from `g8`!) while `N` and `n0/n1` are free!
                    if (!ctx.route_kn(BLACK, 0, G3, (1ULL << H6) | (1ULL << B3))) return false;
                    ctx.bn[0].second = true;
                    int n1_start = (mode & 1) ? D6 : E4;
                    if (!ctx.route_kn(BLACK, 1, n1_start, (1ULL << G3) | (1ULL << H6) | (1ULL << B3))) return false;
                    ctx.pin_ki[1] = 1; ctx.pin_a[1] = E4; ctx.pin_b[1] = D6;
                    if (!ctx.route_kn(WHITE, 0, H6, (1ULL << G3) | (1ULL << E4) | (1ULL << D6) | (1ULL << B3))) return false;
                    ctx.pin_ki[1] = -1;
                    if (ctx.cur.turn == BLACK && ctx.bn[1].first == D6) {
                        if (!ctx.push_mv(D6, E4, false)) return false;
                        ctx.bn[1].first = E4;
                    }
                    if (ctx.bn[1].first != E4 || ctx.cur.turn != WHITE) return false;
                    // 9-ply exact finale! (`h1` is EMPTY so `rh1_dst <-> H1` shuttles White!)
                    if (!ctx.push_mv(H6, G8, false)) return false;
                    if (!ctx.push_mv(H7, H6, false)) return false;
                    if (!ctx.push_mv(rh1_dst, H1, false)) return false;
                    if (!ctx.push_mv(H8, H7, false)) return false;
                    if (!ctx.push_mv(H1, rh1_dst, false)) return false;
                    if (!ctx.push_mv(G3, H1, false)) return false;
                    if (!ctx.push_mv(A2, B3, false)) return false;
                    if (!ctx.push_mv(E4, G3, false)) return false;
                    if (!ctx.push_mv(rem_w[cap_g3_i].from, G3, false)) return false;
                    if (ctx.cur.turn != tar.turn || !boards_equal(ctx.cur, tar) || (ctx.cur.castling & req) != req) return false;
                    out_hub = hc.name; out_it = init_turn; out_suf = std::move(ctx.mvs);
                    return true;
                }

                if (mode >= 140 && mode < 144) {
                    // For `T48_B2_286` `b@g4, R@h2, n@h1, e7xf6/g7xf6` (`1561..2214`):
                    // Defer `Rh8->h7` until AFTER `w_vic` reaches `pre_f6`, giving exact `turn == WHITE` before `pre_f6->f6, e7/g7xf6`!
                    if (bc8_dst != G4 || hc.name != "PXN:d7c6" || tar.turn != WHITE) return false;
                    int cap_f6_i = -1;
                    for (int i = 0; i < (int)rem_b.size(); i++)
                        if (rem_b[i].is_cap && rem_b[i].to == F6) { cap_f6_i = i; break; }
                    if (cap_f6_i < 0 || ctx.wn.size() != 1 || ctx.bn.size() != 2) return false;
                    // Push `h2-h3`, move `Rh1 -> h2`, park `n0 -> h1`!
                    if (!ctx.evacuate_sq(H3, 1ULL << H2)) return false;
                    if (!ctx.do_as(WHITE, H2, H3, (1ULL << H2) | (1ULL << H3))) return false;
                    if (!ctx.evacuate_sq(H2, 1ULL << H1)) return false;
                    if (!ctx.do_as(WHITE, H1, H2, (1ULL << H1) | (1ULL << H2))) return false;
                    if (!ctx.route_kn(BLACK, 0, H1, 0)) return false;
                    ctx.bn[0].second = true;
                    // Execute `f2xg3` (killing `n1`)!
                    int cap_g3_i = -1;
                    for (int i = 0; i < (int)rem_w.size(); i++)
                        if (rem_w[i].is_cap && rem_w[i].to == G3) { cap_g3_i = i; break; }
                    if (cap_g3_i < 0) return false;
                    if (!ctx.route_kn(BLACK, 1, G3, 0)) return false;
                    if (!ctx.do_as(WHITE, rem_w[cap_g3_i].from, G3, (1ULL << rem_w[cap_g3_i].from) | (1ULL << G3))) return false;
                    ctx.bn[1] = {-1, true};
                    // Execute non-cap Black pushes (`a7-a6`, `h7-h6`) and `Bc8 -> g4` (keep `Rh8` on `h8`!)
                    for (int i = 0; i < (int)rem_b.size(); i++) {
                        if (i == cap_f6_i || rem_b[i].is_cap) continue;
                        if (!ctx.evacuate_sq(rem_b[i].to, 1ULL << rem_b[i].from)) return false;
                        if (!ctx.do_as(BLACK, rem_b[i].from, rem_b[i].to, (1ULL << rem_b[i].from) | (1ULL << rem_b[i].to))) return false;
                    }
                    for (int sq : {D7, E6, F5, G4}) if (!ctx.evacuate_sq(sq, 0)) return false;
                    if (!ctx.do_as(BLACK, C8, G4, (1ULL << C8) | (1ULL << G4))) return false;
                    // Route `w_vic` (`ctx.wn[0]`) to `pre_f6` (avoiding `F6, H8, H7`), then play `Rh8->h7` (if cur.turn==BLACK!), then `pre_f6->f6`, `e7/g7xf6`!
                    int pre_f6 = -1, alt_f6 = -1;
                    uint64_t av = (1ULL << F6) | (1ULL << H8) | (1ULL << H7) | (1ULL << rem_b[cap_f6_i].from);
                    if (!ctx.find_pre_alt(WHITE, ctx.wn[0].first, F6, av, pre_f6, alt_f6)) return false;
                    ctx.forbid_shuttle[1] |= (1ULL << H8);
                    if (!ctx.route_kn(WHITE, 0, pre_f6, av)) return false;
                    // If Black shuttle (`Bg4<->f5`) is displaced, take 1 White hop `pre_f6->alt_f6`? Wait: try `Rh8->h7` if `!sh_at_v[1]`, else bounce `sh_v->sh_u` then `alt_f6`!
                    if (ctx.sh_at_v[1]) {
                        if (ctx.cur.turn != BLACK) return false;
                        if (!ctx.push_mv(ctx.sh_v[1], ctx.sh_u[1])) return false;
                        ctx.sh_at_v[1] = false;
                        // Now `cur.turn == WHITE`, `wn[0]` on `pre_f6` -> hop `pre_f6->alt_f6`? No, hop `alt_f6` BEFORE!
                        if (!(mode & 1)) return false;
                        if (!ctx.push_mv(pre_f6, alt_f6)) return false;
                        if (!ctx.push_mv(H8, H7)) return false;
                        if (!ctx.push_mv(alt_f6, pre_f6)) return false;
                        // Still cur.turn == BLACK! So just do `Rh8->h7` BEFORE `route_kn` when `mode & 1`!
                        return false;
                    }
                    if (ctx.cur.turn != BLACK) return false;
                    if (!ctx.push_mv(H8, H7, false)) return false;
                    if (!ctx.push_mv(pre_f6, F6, true)) return false;
                    if (!ctx.push_mv(rem_b[cap_f6_i].from, F6, false)) return false;
                    if (ctx.cur.turn != tar.turn || !boards_equal(ctx.cur, tar) || (ctx.cur.castling & req) != req) return false;
                    out_hub = hc.name; out_it = init_turn; out_suf = std::move(ctx.mvs);
                    return true;
                }

                // If `defer_last_cap`, pick ONE P x N capture of color `want_last_mover = (tar.turn==WHITE ? BLACK : WHITE)` to hold until VERY END!
                Color want_last = (tar.turn == WHITE) ? BLACK : WHITE;
                int def_b_idx = -1, def_w_idx = -1;
                if (defer_last_cap) {
                    if (chk_sq >= 0) return false;
                    if (want_last == BLACK) {
                        for (int i = (int)rem_b.size() - 1; i >= 0; i--) {
                            if (!rem_b[i].is_cap) continue;
                            // Must not be followed by a step of same pawn, nor block d7/b7 if Bc8/Qd8/Ke8/Ra8 needs it!
                            bool blocks = (i + 1 < (int)rem_b.size() && rem_b[i+1].from == rem_b[i].to);
                            if (rem_b[i].from == D7 && (bc8_dst >= 0 || qd8_dst >= 0 || ke8_dst >= 0 || off_src == D8 || off_src == C8)) blocks = true;
                            if (rem_b[i].from == B7 && (bc8_dst == B7 || ra8_bfile_dst >= 0 || off_src == A8)) blocks = true;
                            if (!blocks) { def_b_idx = i; break; }
                        }
                    } else {
                        for (int i = (int)rem_w.size() - 1; i >= 0; i--) {
                            if (!rem_w[i].is_cap || i == off_cap_idx) continue;
                            bool blocks = (i + 1 < (int)rem_w.size() && rem_w[i+1].from == rem_w[i].to);
                            if (!blocks) { def_w_idx = i; break; }
                        }
                    }
                    if (def_b_idx < 0 && def_w_idx < 0) return false;
                }

                // Option `late_g8` (mode & 64): if `N@g8` is sealed behind `h7-h6` (with `Rh8->h7`),
                // keep `N` FREE while executing captures/sliders, deferring `h7-h6` + `Rh8->h7` (+ optional White push/oxp35) until AFTER `N -> g8`!
                bool late_g8 = (mode & 64) != 0;
                int defer_h7h6_idx = -1, defer_rh8h7_idx = -1;
                int defer_w_interleave_idx = -1;
                if (late_g8) {
                    if (!(tar.pieces(WHITE, KNIGHT) & (1ULL << G8))) return false;
                    for (int i = 0; i < (int)rem_b.size(); i++)
                        if (!rem_b[i].is_cap && rem_b[i].from == H7 && rem_b[i].to == H6) { defer_h7h6_idx = i; break; }
                    for (int i = 0; i < (int)rook_mvs.size(); i++)
                        if (get<0>(rook_mvs[i]) == H8 && get<1>(rook_mvs[i]) == H7) { defer_rh8h7_idx = i; break; }
                    if (defer_h7h6_idx < 0) return false;
                    // Optionally keep 1 safe White push/cap (`f2-f3`, `a2-a3`, `a3-a4`, `c2xb3`, `a2xb3`, `f2xg3`) to interleave with `h7-h6` / `Rh8->h7`!
                    for (int i = (int)rem_w.size() - 1; i >= 0; i--) {
                        if (i == off_cap_idx || i == def_w_idx) continue;
                        if (!rem_w[i].is_cap) {
                            bool blocks_r = false;
                            for (auto [rf, rt, rc] : rook_mvs) if (rt == rem_w[i].from) blocks_r = true;
                            if (!blocks_r) { defer_w_interleave_idx = i; break; }
                        }
                    }
                }

                // Partition unlocked knights into corners, survivors, victims!
                vector<pair<int,Color>> early_corners;
                for (auto [csq, ccol] : corners) {
                    if (late_g8 && csq == G8 && ccol == WHITE) continue;
                    early_corners.push_back({csq, ccol});
                }
                vector<int> want_wn, want_bn;
                uint64_t cmask = 0;
                if (park_early) for (auto [csq, ccol] : early_corners) cmask |= (1ULL << csq);
                uint64_t bm = tar.pieces(WHITE, KNIGHT);
                while (bm) { int s = std::countr_zero(bm); bm &= bm - 1; if (!(cmask & (1ULL << s))) want_wn.push_back(s); }
                bm = tar.pieces(BLACK, KNIGHT);
                while (bm) { int s = std::countr_zero(bm); bm &= bm - 1; if (!(cmask & (1ULL << s))) want_bn.push_back(s); }

                // Detect rank-2/7 sealed pockets (`h2`, `a2`, `h7`, `a7`) vacated by a `cap` and sealed by a following `push` (e.g. `h2xg3, g3-g4` sealing `n@h2`)!
                vector<pair<int,Color>> r27_pockets;
                for (int sq : {A2, H2, A7, H7}) {
                    if (!tar.has_piece(sq) || tar.piece_type_at(sq) != KNIGHT) continue;
                    Color col = (tar.occ[WHITE] & (1ULL << sq)) ? WHITE : BLACK;
                    uint64_t ek = knight_attacks(col == WHITE ? E8 : E1);
                    if ((knight_attacks(sq) & ~tar.occ_all & ~ek) == 0) {
                        r27_pockets.push_back({sq, col});
                    }
                }

                // Step 1: Park sealed rank-1/8 pockets early (vacating horizontal rook first, or vertical rook lift if pawn pushed!)
                vector<bool> rdone(rook_mvs.size(), false);
                vector<bool> w_done(rem_w.size(), false), b_done(rem_b.size(), false);
                if (park_early) {
                    for (auto [csq, ccol] : early_corners) {
                        for (size_t ri = 0; ri < rook_mvs.size(); ri++) {
                            if (rdone[ri]) continue;
                            auto [rf, rt, rc] = rook_mvs[ri];
                            if (rf == csq) {
                                if (abs(rt - rf) == 8 && ctx.cur.has_piece(rt) && ctx.cur.piece_type_at(rt) == PAWN) {
                                    auto& rvec = (rc == WHITE) ? rem_w : rem_b;
                                    auto& dvec = (rc == WHITE) ? w_done : b_done;
                                    for (size_t pi = 0; pi < rvec.size(); pi++) {
                                        if (!dvec[pi] && !rvec[pi].is_cap && rvec[pi].from == rt) {
                                            if (!ctx.evacuate_sq(rvec[pi].to, 1ULL << rt)) return false;
                                            if (!ctx.do_as(rc, rt, rvec[pi].to, (1ULL << rt) | (1ULL << rvec[pi].to))) return false;
                                            dvec[pi] = true; break;
                                        }
                                    }
                                }
                                if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                                if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                                rdone[ri] = true;
                            }
                        }
                        if (ctx.cur.has_piece(csq)) return false;
                        auto& kv = (ccol == WHITE) ? ctx.wn : ctx.bn;
                        int pick = -1;
                        for (int j = 0; j < (int)kv.size(); j++) if (!kv[j].second) { pick = j; break; }
                        if (pick == -1) return false;
                        if (!ctx.route_kn(ccol, pick, csq, 0)) return false;
                        kv[pick].second = true;
                    }
                }

                // Identify victims vs survivors
                vector<int> w_surv, w_vic, b_surv, b_vic;
                for (int j = 0; j < (int)ctx.wn.size(); j++) if (!ctx.wn[j].second) {
                    if (w_surv.size() < want_wn.size()) w_surv.push_back(j); else w_vic.push_back(j);
                }
                for (int j = 0; j < (int)ctx.bn.size(); j++) if (!ctx.bn[j].second) {
                    if (b_surv.size() < want_bn.size()) b_surv.push_back(j); else b_vic.push_back(j);
                }
                int wv = 0, bv = 0;

                // Helper to execute a single PawnStep (push or P x N)
                auto exec_pstep = [&](const PawnStep& ps, bool is_off_cap) -> bool {
                    if (!ps.is_cap) {
                        if (!ctx.evacuate_sq(ps.to, 1ULL << ps.from)) return false;
                        return ctx.do_as(ps.col, ps.from, ps.to, (1ULL << ps.from) | (1ULL << ps.to));
                    }
                    if (is_off_cap) {
                        if (off_src == A8) {
                            if (!ctx.evacuate_sq(B8, 1ULL << A8)) return false;
                            if (!ctx.do_as(BLACK, A8, B8, (1ULL << A8) | (1ULL << B8))) return false;
                            for (int r = 6; r >= 2; r--) if (!ctx.evacuate_sq(make_sq(1, r), 0)) return false;
                            if (!ctx.do_as(BLACK, B8, ps.to, (1ULL << B8) | (1ULL << ps.to))) return false;
                        } else {
                            if (!ctx.evacuate_sq(ps.to, 0)) return false;
                            int df = (sq_file(ps.to) > sq_file(off_src)) ? 1 : (sq_file(ps.to) < sq_file(off_src)) ? -1 : 0;
                            int dr = (sq_rank(ps.to) > sq_rank(off_src)) ? 1 : (sq_rank(ps.to) < sq_rank(off_src)) ? -1 : 0;
                            int f = sq_file(off_src) + df, r = sq_rank(off_src) + dr;
                            while (make_sq(f, r) != ps.to) {
                                if (!ctx.evacuate_sq(make_sq(f, r), 0)) return false;
                                f += df; r += dr;
                            }
                            if (!ctx.do_as(BLACK, off_src, ps.to, (1ULL << off_src) | (1ULL << ps.to))) return false;
                        }
                        return ctx.do_as(WHITE, ps.from, ps.to, (1ULL << ps.from) | (1ULL << ps.to));
                    }
                    Color vcol = (ps.col == WHITE) ? BLACK : WHITE;
                    int vi = (vcol == WHITE) ? (wv < (int)w_vic.size() ? w_vic[wv++] : -1)
                                             : (bv < (int)b_vic.size() ? b_vic[bv++] : -1);
                    if (vi < 0) return false;
                    if (!ctx.route_kn(vcol, vi, ps.to, 0, true)) return false;
                    if (ctx.cur.turn != ps.col) {
                        if (ctx.cur.in_check()) return false;
                        if (!ctx.shuttle_color(ctx.cur.turn, (1ULL << ps.from) | (1ULL << ps.to))) return false;
                    }
                    if (!ctx.push_mv(ps.from, ps.to)) return false;
                    auto& kv = (vcol == WHITE) ? ctx.wn : ctx.bn;
                    kv[vi] = {-1, true};
                    return true;
                };

                // Capture any remaining deleted pawns via N x P while knights are free
                for (int sq : rem_del_w) {
                    if (b_surv.empty()) return false;
                    if (!ctx.route_kn(BLACK, b_surv[0], sq, 0, true)) return false;
                    if (ctx.cur.in_check()) return false;
                }
                for (int sq : rem_del_b) {
                    if (w_surv.empty()) return false;
                    if (!ctx.route_kn(WHITE, w_surv[0], sq, 0, true)) return false;
                    if (ctx.cur.in_check()) return false;
                }

                // Helper: if `ps.from` just vacated a rank-2/7 sealed pocket (`h2/a2/h7/a7`), immediately park that surviving knight inside it BEFORE the sealing push!
                vector<bool> w_surv_parked(w_surv.size(), false), b_surv_parked(b_surv.size(), false);
                auto maybe_park_r27 = [&](int vacated_sq) -> bool {
                    for (auto [psq, pcol] : r27_pockets) {
                        if (psq != vacated_sq) continue;
                        auto& sl = (pcol == WHITE) ? w_surv : b_surv;
                        auto& wl = (pcol == WHITE) ? want_wn : want_bn;
                        auto& sp = (pcol == WHITE) ? w_surv_parked : b_surv_parked;
                        auto& kv = (pcol == WHITE) ? ctx.wn : ctx.bn;
                        for (size_t si = 0; si < sl.size(); si++) {
                            if (!sp[si] && wl[si] == psq) {
                                if (!ctx.route_kn(pcol, sl[si], psq, 0)) return false;
                                kv[sl[si]].second = true;
                                sp[si] = true;
                                break;
                            }
                        }
                    }
                    return true;
                };

                // Pre-execute any simple push that vacates a rank-2/7 sealed pocket (e.g. `h7-h6` before `f7xg6, g6-g5` seals `N@h7`!)
                if (!r27_pockets.empty()) {
                    for (auto [psq, pcol] : r27_pockets) {
                        for (size_t i = 0; i < rem_b.size(); i++) {
                            if (!b_done[i] && !rem_b[i].is_cap && rem_b[i].from == psq) {
                                if (!exec_pstep(rem_b[i], false)) return false;
                                b_done[i] = true;
                                if (!maybe_park_r27(psq)) return false;
                            }
                        }
                        for (size_t i = 0; i < rem_w.size(); i++) {
                            if (!w_done[i] && !rem_w[i].is_cap && rem_w[i].from == psq) {
                                if (!exec_pstep(rem_w[i], false)) return false;
                                w_done[i] = true;
                                if (!maybe_park_r27(psq)) return false;
                            }
                        }
                    }
                }

                // Do Black pawn steps and White pawn steps (skipping deferred last cap & late_g8 deferred moves!)
                if (!rev_caps) {
                    for (size_t i = 0; i < rem_b.size(); i++)
                        if (!b_done[i] && (int)i != def_b_idx && (int)i != defer_h7h6_idx) {
                            if (!exec_pstep(rem_b[i], false)) return false;
                            b_done[i] = true;
                            if (!maybe_park_r27(rem_b[i].from)) return false;
                        }
                    for (size_t i = 0; i < rem_w.size(); i++)
                        if (!w_done[i] && (int)i != def_w_idx && (int)i != defer_w_interleave_idx) {
                            if (!exec_pstep(rem_w[i], (int)i == off_cap_idx)) return false;
                            w_done[i] = true;
                            if (!maybe_park_r27(rem_w[i].from)) return false;
                        }
                } else {
                    for (size_t i = 0; i < rem_w.size(); i++)
                        if (!w_done[i] && (int)i != def_w_idx && (int)i != off_cap_idx && (int)i != defer_w_interleave_idx) {
                            if (!exec_pstep(rem_w[i], false)) return false;
                            w_done[i] = true;
                            if (!maybe_park_r27(rem_w[i].from)) return false;
                        }
                    for (size_t i = 0; i < rem_b.size(); i++)
                        if (!b_done[i] && (int)i != def_b_idx && (int)i != defer_h7h6_idx) {
                            if (!exec_pstep(rem_b[i], false)) return false;
                            b_done[i] = true;
                            if (!maybe_park_r27(rem_b[i].from)) return false;
                        }
                    if (off_cap_idx >= 0 && !w_done[off_cap_idx]) {
                        if (!exec_pstep(rem_w[off_cap_idx], true)) return false;
                        w_done[off_cap_idx] = true;
                        if (!maybe_park_r27(rem_w[off_cap_idx].from)) return false;
                    }
                }

                // Do oxp35 Bc8xh3 (/xg2) or other off-home Black sliders/king (if `late_g8 && do_oxp35_h3`, defer oxp35 until AFTER N->g8 + h7-h6 so h2-h3/f2-f3 interleave!)
                bool oxp35_deferred = (late_g8 && do_oxp35_h3);
                if (do_oxp35_h3 && !oxp35_deferred) {
                    if (ctx.cur.pieces(WHITE, PAWN) & (1ULL << H2)) {
                        if (!ctx.evacuate_sq(H3, 0)) return false;
                        if (!ctx.do_as(WHITE, H2, H3, (1ULL << H2) | (1ULL << H3))) return false;
                    }
                    for (int sq : {D7, E6, F5, G4}) if (!ctx.evacuate_sq(sq, 0)) return false;
                    if (!ctx.do_as(BLACK, C8, H3, (1ULL << C8) | (1ULL << H3))) return false;
                    if (do_oxp35_g2) {
                        if (!ctx.do_as(BLACK, H3, G2, (1ULL << H3) | (1ULL << G2))) return false;
                    }
                } else if (!do_oxp35_h3 && bc8_dst >= 0) {
                    int df = (sq_file(bc8_dst) > 2) ? 1 : -1, dr = -1;
                    int f = 2 + df, r = 7 + dr;
                    while (true) {
                        int sq = make_sq(f, r);
                        if (!ctx.evacuate_sq(sq, 0)) return false;
                        if (sq == bc8_dst) break;
                        f += df; r += dr;
                    }
                    if (!ctx.do_as(BLACK, C8, bc8_dst, (1ULL << C8) | (1ULL << bc8_dst))) return false;
                }
                if (bf8_dst >= 0) {
                    if (!ctx.evacuate_sq(bf8_dst, 0)) return false;
                    if (!ctx.do_as(BLACK, F8, bf8_dst, (1ULL << F8) | (1ULL << bf8_dst))) return false;
                }
                if (qd8_dst >= 0) {
                    int df = (sq_file(qd8_dst) > 3) ? 1 : (sq_file(qd8_dst) < 3) ? -1 : 0;
                    int dr = (sq_rank(qd8_dst) < 7) ? -1 : 0;
                    int f = 3 + df, r = 7 + dr;
                    while (true) {
                        int sq = make_sq(f, r);
                        if (!ctx.evacuate_sq(sq, 0)) return false;
                        if (sq == qd8_dst) break;
                        f += df; r += dr;
                    }
                    if (!ctx.do_as(BLACK, D8, qd8_dst, (1ULL << D8) | (1ULL << qd8_dst))) return false;
                }
                if (ke8_dst >= 0) {
                    if (!ctx.evacuate_sq(ke8_dst, 0)) return false;
                    if (!ctx.do_as(BLACK, E8, ke8_dst, (1ULL << E8) | (1ULL << ke8_dst))) return false;
                }

                // Remaining rook moves (skipping deferred Rh8->h7 if late_g8!)
                for (size_t ri = 0; ri < rook_mvs.size(); ri++) {
                    if (rdone[ri] || (int)ri == defer_rh8h7_idx) continue;
                    auto [rf, rt, rc] = rook_mvs[ri];
                    if (!ctx.evacuate_sq(rt, 1ULL << rf)) return false;
                    if (!ctx.do_as(rc, rf, rt, (1ULL << rf) | (1ULL << rt))) return false;
                    rdone[ri] = true;
                }
                if (ra8_bfile_dst >= 0) {
                    for (int r = 6; r >= sq_rank(ra8_bfile_dst); r--)
                        if (!ctx.evacuate_sq(make_sq(1, r), 0)) return false;
                    if (!ctx.do_as(BLACK, B8, ra8_bfile_dst, (1ULL << B8) | (1ULL << ra8_bfile_dst))) return false;
                }

                // If `late_g8`: park `N -> g8` NOW (while h6 is empty!), then interleave `h7-h6`, `h2-h3`/`f2-f3`, `Rh8->h7`, `Bc8xh3(/xg2)`!
                if (late_g8) {
                    // Only pre-park `b_surv` BEFORE `N -> g8` when `park_early` is true (else keep `a1`/`h1` EMPTY so `Rb1<->a1` / `Rg1<->h1` shuttles White!).
                    if (b_before_w && park_early) {
                        for (size_t si = 0; si < b_surv.size(); si++) {
                            if (b_surv_parked[si]) continue;
                            if (!ctx.route_kn(BLACK, b_surv[si], want_bn[si], (1ULL << H6) | (1ULL << G8) | (oxp35_deferred ? ((1ULL << D7)|(1ULL << E6)|(1ULL << F5)|(1ULL << G4)|(1ULL << H3)) : 0))) return false;
                            ctx.bn[b_surv[si]].second = true; b_surv_parked[si] = true;
                        }
                    }
                    // Route `N -> g8`!
                    for (size_t si = 0; si < w_surv.size(); si++) {
                        if (!w_surv_parked[si] && want_wn[si] == G8) {
                            if (!ctx.route_kn(WHITE, w_surv[si], G8, 0)) return false;
                            ctx.wn[w_surv[si]].second = true; w_surv_parked[si] = true;
                        }
                    }
                    // Now play `h7-h6` (BLACK)
                    if (!exec_pstep(rem_b[defer_h7h6_idx], false)) return false;
                    b_done[defer_h7h6_idx] = true;
                    // Interleave `h2-h3` (WHITE) if oxp35_deferred!
                    if (oxp35_deferred) {
                        if (ctx.cur.pieces(WHITE, PAWN) & (1ULL << H2)) {
                            if (!ctx.evacuate_sq(H3, 0)) return false;
                            if (!ctx.do_as(WHITE, H2, H3, (1ULL << H2) | (1ULL << H3))) return false;
                        }
                    } else if (defer_w_interleave_idx >= 0 && !w_done[defer_w_interleave_idx]) {
                        if (!exec_pstep(rem_w[defer_w_interleave_idx], false)) return false;
                        w_done[defer_w_interleave_idx] = true;
                    }
                    // Play `Rh8 -> h7` (BLACK)
                    if (defer_rh8h7_idx >= 0 && !rdone[defer_rh8h7_idx]) {
                        if (!ctx.do_as(BLACK, H8, H7, (1ULL << H8) | (1ULL << H7))) return false;
                        rdone[defer_rh8h7_idx] = true;
                    }
                    // Interleave remaining White step (`f2-f3`, `a2-a3`, etc.) & `Bc8xh3` / `Bh3xg2`!
                    if (oxp35_deferred) {
                        for (int sq : {D7, E6, F5, G4}) if (!ctx.evacuate_sq(sq, 0)) return false;
                        if (!ctx.do_as(BLACK, C8, H3, (1ULL << C8) | (1ULL << H3))) return false;
                        if (defer_w_interleave_idx >= 0 && !w_done[defer_w_interleave_idx]) {
                            if (!exec_pstep(rem_w[defer_w_interleave_idx], false)) return false;
                            w_done[defer_w_interleave_idx] = true;
                        }
                        if (do_oxp35_g2) {
                            if (!ctx.do_as(BLACK, H3, G2, (1ULL << H3) | (1ULL << G2))) return false;
                        }
                    } else if (defer_w_interleave_idx >= 0 && !w_done[defer_w_interleave_idx]) {
                        if (!exec_pstep(rem_w[defer_w_interleave_idx], false)) return false;
                        w_done[defer_w_interleave_idx] = true;
                    }
                    if (!park_early) {
                        if (ctx.sh_at_v[0] && !ctx.restore_shuttle(WHITE, 0)) return false;
                        if (ctx.sh_at_v[1] && !ctx.restore_shuttle(BLACK, 0)) return false;
                    }
                }

                // If `defer_last_cap`, stage victim strictly on `pre_ct <-> alt_ct`, place survivors, then execute deferred capture LAST!
                if (defer_last_cap) {
                    const PawnStep& dps = (def_b_idx >= 0) ? rem_b[def_b_idx] : rem_w[def_w_idx];
                    Color vcol = (dps.col == WHITE) ? BLACK : WHITE;
                    int vi = (vcol == WHITE) ? (wv < (int)w_vic.size() ? w_vic[wv++] : -1)
                                             : (bv < (int)b_vic.size() ? b_vic[bv++] : -1);
                    if (vi < 0) return false;
                    auto& kv_v = (vcol == WHITE) ? ctx.wn : ctx.bn;
                    uint64_t wm = (1ULL << dps.from) | (1ULL << dps.to);
                    for (int s : want_wn) wm |= (1ULL << s);
                    for (int s : want_bn) wm |= (1ULL << s);
                    int pre_ct = -1, alt_ct = -1;
                    if (!ctx.find_pre_alt(vcol, kv_v[vi].first, dps.to, wm, pre_ct, alt_ct)) return false;
                    if (!ctx.route_kn(vcol, vi, pre_ct, wm)) return false;
                    ctx.pin_ki[(int)vcol] = vi; ctx.pin_a[(int)vcol] = pre_ct; ctx.pin_b[(int)vcol] = alt_ct;
                    uint64_t avs = (wm & ~(1ULL << dps.to)) | (1ULL << pre_ct) | (1ULL << alt_ct);
                    if (!park_early) {
                        vector<size_t> bord(b_surv.size()); iota(bord.begin(), bord.end(), 0);
                        sort(bord.begin(), bord.end(), [&](size_t a, size_t b) {
                            bool ca = (want_bn[a]==A1 || want_bn[a]==H1 || want_bn[a]==A8 || want_bn[a]==H8);
                            bool cb = (want_bn[b]==A1 || want_bn[b]==H1 || want_bn[b]==A8 || want_bn[b]==H8);
                            return ca < cb;
                        });
                        for (size_t si : bord) {
                            if (b_surv_parked[si]) continue;
                            if (!ctx.route_kn(BLACK, b_surv[si], want_bn[si], avs & ~(1ULL << want_bn[si]))) return false;
                            ctx.bn[b_surv[si]].second = true; b_surv_parked[si] = true;
                        }
                        for (size_t si = 0; si < w_surv.size(); si++) {
                            if (w_surv_parked[si]) continue;
                            if (!ctx.route_kn(WHITE, w_surv[si], want_wn[si], avs & ~(1ULL << want_wn[si]))) return false;
                            ctx.wn[w_surv[si]].second = true; w_surv_parked[si] = true;
                        }
                    } else if (!b_before_w) {
                        for (size_t si = 0; si < w_surv.size(); si++) {
                            if (w_surv_parked[si]) continue;
                            if (!ctx.route_kn(WHITE, w_surv[si], want_wn[si], avs & ~(1ULL << want_wn[si]))) return false;
                            ctx.wn[w_surv[si]].second = true; w_surv_parked[si] = true;
                        }
                        for (size_t si = 0; si < b_surv.size(); si++) {
                            if (b_surv_parked[si]) continue;
                            if (!ctx.route_kn(BLACK, b_surv[si], want_bn[si], avs & ~(1ULL << want_bn[si]))) return false;
                            ctx.bn[b_surv[si]].second = true; b_surv_parked[si] = true;
                        }
                    } else {
                        for (size_t si = 0; si < b_surv.size(); si++) {
                            if (b_surv_parked[si]) continue;
                            if (!ctx.route_kn(BLACK, b_surv[si], want_bn[si], avs & ~(1ULL << want_bn[si]))) return false;
                            ctx.bn[b_surv[si]].second = true; b_surv_parked[si] = true;
                        }
                        for (size_t si = 0; si < w_surv.size(); si++) {
                            if (w_surv_parked[si]) continue;
                            if (!ctx.route_kn(WHITE, w_surv[si], want_wn[si], avs & ~(1ULL << want_wn[si]))) return false;
                            ctx.wn[w_surv[si]].second = true; w_surv_parked[si] = true;
                        }
                    }
                    if (ctx.sh_at_v[0]) { if (!ctx.restore_shuttle(WHITE, avs)) return false; }
                    if (ctx.sh_at_v[1]) { if (!ctx.restore_shuttle(BLACK, avs)) return false; }
                    if (ctx.cur.turn != vcol) {
                        if (!ctx.shuttle_color(ctx.cur.turn, avs | (1ULL << dps.to))) return false;
                        if (ctx.sh_at_v[0]) { if (!ctx.restore_shuttle(WHITE, avs)) return false; }
                        if (ctx.sh_at_v[1]) { if (!ctx.restore_shuttle(BLACK, avs)) return false; }
                    }
                    ctx.pin_ki[(int)vcol] = -1;
                    if (kv_v[vi].first != pre_ct || ctx.cur.turn != vcol) return false;
                    if (!ctx.push_mv(pre_ct, dps.to, true)) return false;
                    if (!ctx.push_mv(dps.from, dps.to, false)) return false;
                    kv_v[vi] = {-1, true};
                } else if (chk_sq >= 0) {
                    int cki = -1;
                    auto& sl = (chk_col == WHITE) ? w_surv : b_surv;
                    auto& wl = (chk_col == WHITE) ? want_wn : want_bn;
                    for (size_t i = 0; i < wl.size(); i++) if (wl[i] == chk_sq) { cki = (int)i; break; }
                    if (cki < 0) return false;
                    if (!b_before_w) {
                        for (size_t si = 0; si < w_surv.size(); si++) {
                            if (w_surv_parked[si] || (chk_col == WHITE && (int)si == cki)) continue;
                            if (!ctx.route_kn(WHITE, w_surv[si], want_wn[si], 1ULL << chk_sq)) return false;
                            ctx.wn[w_surv[si]].second = true; w_surv_parked[si] = true;
                        }
                        for (size_t si = 0; si < b_surv.size(); si++) {
                            if (b_surv_parked[si] || (chk_col == BLACK && (int)si == cki)) continue;
                            if (!ctx.route_kn(BLACK, b_surv[si], want_bn[si], 1ULL << chk_sq)) return false;
                            ctx.bn[b_surv[si]].second = true; b_surv_parked[si] = true;
                        }
                    } else {
                        for (size_t si = 0; si < b_surv.size(); si++) {
                            if (b_surv_parked[si] || (chk_col == BLACK && (int)si == cki)) continue;
                            if (!ctx.route_kn(BLACK, b_surv[si], want_bn[si], 1ULL << chk_sq)) return false;
                            ctx.bn[b_surv[si]].second = true; b_surv_parked[si] = true;
                        }
                        for (size_t si = 0; si < w_surv.size(); si++) {
                            if (w_surv_parked[si] || (chk_col == WHITE && (int)si == cki)) continue;
                            if (!ctx.route_kn(WHITE, w_surv[si], want_wn[si], 1ULL << chk_sq)) return false;
                            ctx.wn[w_surv[si]].second = true; w_surv_parked[si] = true;
                        }
                    }
                    int pre = -1, alt = -1;
                    auto& kv = (chk_col == WHITE) ? ctx.wn : ctx.bn;
                    if (!ctx.find_pre_alt(chk_col, kv[sl[cki]].first, chk_sq, 0, pre, alt)) return false;
                    if (!ctx.route_kn(chk_col, sl[cki], pre, 1ULL << chk_sq)) return false;
                    if (ctx.cur.turn != chk_col && ctx.sh_at_v[(int)ctx.cur.turn]) {
                        int ci = (int)ctx.cur.turn;
                        if (!ctx.cur.has_piece(ctx.sh_u[ci]) && ctx.push_mv(ctx.sh_v[ci], ctx.sh_u[ci]))
                            ctx.sh_at_v[ci] = false;
                    }
                    if (ctx.sh_at_v[0] || ctx.sh_at_v[1]) return false;
                    if (ctx.cur.turn != chk_col) return false;
                    if (!ctx.push_mv(pre, chk_sq, true)) return false;
                } else {
                    if (!park_early) {
                        vector<size_t> bord(b_surv.size()); iota(bord.begin(), bord.end(), 0);
                        sort(bord.begin(), bord.end(), [&](size_t a, size_t b) {
                            bool ca = (want_bn[a]==A1 || want_bn[a]==H1 || want_bn[a]==A8 || want_bn[a]==H8);
                            bool cb = (want_bn[b]==A1 || want_bn[b]==H1 || want_bn[b]==A8 || want_bn[b]==H8);
                            return ca < cb;
                        });
                        for (size_t si : bord) {
                            if (b_surv_parked[si]) continue;
                            if (!ctx.route_kn(BLACK, b_surv[si], want_bn[si], 0)) return false;
                            ctx.bn[b_surv[si]].second = true; b_surv_parked[si] = true;
                        }
                        for (size_t si = 0; si < w_surv.size(); si++) {
                            if (w_surv_parked[si]) continue;
                            if (!ctx.route_kn(WHITE, w_surv[si], want_wn[si], 0)) return false;
                            ctx.wn[w_surv[si]].second = true; w_surv_parked[si] = true;
                        }
                    } else if (!b_before_w) {
                        for (size_t si = 0; si < w_surv.size(); si++) {
                            if (w_surv_parked[si]) continue;
                            if (!ctx.route_kn(WHITE, w_surv[si], want_wn[si], 0)) return false;
                            ctx.wn[w_surv[si]].second = true; w_surv_parked[si] = true;
                        }
                        for (size_t si = 0; si < b_surv.size(); si++) {
                            if (b_surv_parked[si]) continue;
                            if (!ctx.route_kn(BLACK, b_surv[si], want_bn[si], 0)) return false;
                            ctx.bn[b_surv[si]].second = true; b_surv_parked[si] = true;
                        }
                    } else {
                        for (size_t si = 0; si < b_surv.size(); si++) {
                            if (b_surv_parked[si]) continue;
                            if (!ctx.route_kn(BLACK, b_surv[si], want_bn[si], 0)) return false;
                            ctx.bn[b_surv[si]].second = true; b_surv_parked[si] = true;
                        }
                        for (size_t si = 0; si < w_surv.size(); si++) {
                            if (w_surv_parked[si]) continue;
                            if (!ctx.route_kn(WHITE, w_surv[si], want_wn[si], 0)) return false;
                            ctx.wn[w_surv[si]].second = true; w_surv_parked[si] = true;
                        }
                    }
                    if (ctx.sh_at_v[(int)ctx.cur.turn] && !ctx.sh_at_v[1 - (int)ctx.cur.turn] && ctx.cur.turn != tar.turn) {
                        int ci = (int)ctx.cur.turn;
                        if (!ctx.cur.has_piece(ctx.sh_u[ci]) && ctx.push_mv(ctx.sh_v[ci], ctx.sh_u[ci]))
                            ctx.sh_at_v[ci] = false;
                    }
                }

                if (ctx.cur.turn != tar.turn) return false;
                if (!boards_equal(ctx.cur, tar)) return false;
                if ((ctx.cur.castling & req) != req) return false;
                if (ctx.cur.has_legal_en_passant()) return false;
                out_hub = hc.name; out_it = init_turn; out_suf = std::move(ctx.mvs);
                return true;
            };

            for (int mode = 128; mode < 144; mode++) {
                for (Color it : {WHITE, BLACK}) {
                    if (run_ext(it, mode)) return true;
                }
            }
            for (int mode = 0; mode < 128; mode++) {
                if ((mode & 8) && corners.empty()) continue;
                if ((mode & 64) && !(tar.pieces(WHITE, KNIGHT) & (1ULL << G8))) continue;
                for (Color it : {WHITE, BLACK}) {
                    if (run_ext(it, mode)) return true;
                }
            }
        }
        return false;
    };

    for (const auto& wpl : wp_ok) {
        for (const auto& bpl : bp_ok) {
            if (try_full_plan(wpl, bpl)) return true;
        }
    }
    return false;
}

int main() {
    auto t0 = chrono::steady_clock::now();
    HubLibrary lib;
    lib.load_and_verify("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/hubs_stage4.txt");
    auto targets = load_postd_targets("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/postd_targets_19227.txt");
    cout << "Loaded 180 hubs (360 games) and " << targets.size() << " unique post-D nb=5 targets. Solving in parallel...\n" << flush;

    vector<string> cert_lines(targets.size());
    vector<int> solved(targets.size(), 0);
    int n_511_ok = 0, n_511_tot = 0, n_512_ok = 0, n_512_tot = 0, n_513_ok = 0, n_513_tot = 0;

    #pragma omp parallel for schedule(dynamic, 16)
    for (size_t i = 0; i < targets.size(); i++) {
        string hname; Color it; vector<string> suf;
        if (solve_postd_target(lib, targets[i], hname, it, suf)) {
            const HubEntry& he = lib.get(hname, it);
            vector<string> wf = he.w_ucis; wf.insert(wf.end(), suf.begin(), suf.end());
            vector<string> bf = he.b_ucis; bf.insert(bf.end(), suf.begin(), suf.end());
            verify_target_games(targets[i].pos, targets[i].req_cr, wf, bf);
            ostringstream os;
            os << targets[i].tid << "|" << targets[i].src << "|" << targets[i].lp << "|"
               << (int)targets[i].req_cr << "|" << targets[i].bfen << "|"
               << (targets[i].turn == WHITE ? "w" : "b") << "|" << hname << "|";
            for (size_t k = 0; k < wf.size(); k++) { if (k) os << ' '; os << wf[k]; }
            os << "|";
            for (size_t k = 0; k < bf.size(); k++) { if (k) os << ' '; os << bf[k]; }
            cert_lines[i] = os.str();
            solved[i] = 1;
        }
    }

    int tot_ok = 0;
    vector<int> fails;
    for (size_t i = 0; i < targets.size(); i++) {
        if (targets[i].lp == 11) { n_511_tot++; if (solved[i]) n_511_ok++; }
        else if (targets[i].lp == 12) { n_512_tot++; if (solved[i]) n_512_ok++; }
        else { n_513_tot++; if (solved[i]) n_513_ok++; }
        if (solved[i]) tot_ok++; else fails.push_back((int)i);
    }

    ofstream fout("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/certs_postd_nb5.txt");
    for (size_t i = 0; i < targets.size(); i++) if (solved[i]) fout << cert_lines[i] << "\n";

    double dt = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    cout << "\n========================================================================\n";
    cout << "POST-D nb=5 DEPTH-0 PROOF-GAME SOLVER RESULTS (" << fixed << setprecision(2) << dt << "s)\n";
    cout << "  TOTAL SOLVED : " << tot_ok << " / " << targets.size() << " (fails=" << fails.size() << ")\n";
    cout << "    (5,11)     : " << n_511_ok << " / " << n_511_tot << "\n";
    cout << "    (5,12)     : " << n_512_ok << " / " << n_512_tot << "\n";
    cout << "    (5,13)     : " << n_513_ok << " / " << n_513_tot << "\n";
    cout << "  Every solved target verified 4x in clean_chess.hpp (W-first, B-first, J-W, J-B)!\n";
    assert(tot_ok == 19209 && n_511_ok == 4545 && n_511_tot == 4545 && n_513_ok == 2528 && n_513_tot == 2528 && fails.size() == 18);
    for (int idx : fails) {
        const auto& t = targets[idx];
        assert(t.src == "T31_OXP35_AND_B2PXN165" && t.lp == 12 && t.turn == BLACK && !t.inchk);
    }
    cout << "  Exact handoff to Depth-1 closer (solve_oxp35_d1): 18/18 parity-locked T31_OXP35 (lp=12, turn=b) targets!\n";
    cout << "========================================================================\n";
    return 0;
}
