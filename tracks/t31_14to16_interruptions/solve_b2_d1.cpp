// C++20/OpenMP Direct 2-Capture Parity-Aware Backward A* Solver for ALL
// 6,777 distinct Depth-1 quiet leaves of the 460 remaining Branch II PxN targets!
//
// Searches directly to chess.Board() for BOTH White-first (want_turn=1) and
// Black-first (want_turn=0) starters!
// Supports:
//   - cap1 = Black pawn x_home->(x)->y->(y_dst) (+ alt rank-6 parity route x_home->y+8->y!)
//   - cap2 = White pawn B->Z (with e1 check-capture undo!)
//   - Optional moved Black piece `ext` (Bc8/Bf8/Qd8/Ke8) moving freely along full legal rays/steps
//     (automatically serving as a parity flipper too when B or Q!)
//   - Optional active unlocked slider `sl` (straight3 or elbow4, either color)
//   - Unreserved rooks with full rook rays if moved off corner (or corner + H[j]^16 3-cycle)
//   - Double pawn push splitting (2 vs 1+1)

#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using U = uint64_t;

static inline U bit(int s) { return U(1) << s; }
static int kdist[64][64];
static vector<int> kjump[64];
static U kattack[64];
static const int H[4] = {56, 63, 0, 7};

static void init_tables() {
    for (int i = 0; i < 64; i++) {
        kattack[i] = 0;
        for (int j = 0; j < 64; j++) {
            if (abs(i/8 - j/8) * abs(i%8 - j%8) == 2) {
                kjump[i].push_back(j);
                kattack[i] |= bit(j);
            }
            kdist[i][j] = 99;
        }
        kdist[i][i] = 0;
    }
    for (int s = 0; s < 64; s++) {
        queue<int> q; q.push(s);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (int v : kjump[u]) {
                if (kdist[s][v] > kdist[s][u] + 1) { kdist[s][v] = kdist[s][u] + 1; q.push(v); }
            }
        }
    }
}

static inline int sq_col(int sq) { return ((sq >> 3) ^ (sq & 7)) & 1; }
static string sq_name(int sq) { return string(1, 'a' + sq % 8) + string(1, '1' + sq / 8); }

struct PawnTask { int color, home, mid, dst; };
struct SliderSpec { int col, is_queen, straight02, s[4]; };

struct State {
    uint8_t cap1;   // 0=x_home, 1=x, 2=y, 3=y_dst (if y_dst!=y), 4=y+8 (alt route if x!=x_home)
    uint8_t cap2;   // 0=B, 1=Z
    uint8_t turn;   // 0=Black, 1=White
    uint8_t sl;     // 0..3
    uint8_t ext_sq; // actual square of ext piece (64 if none)
    uint8_t r[4];
    uint8_t p[7];
    uint8_t u1, u2; // Black knights (u2=64 if cap2==1)
    uint8_t v1, v2; // White knights (v2=64 if cap1>=2)

    bool operator==(const State& o) const {
        return cap1==o.cap1 && cap2==o.cap2 && turn==o.turn && sl==o.sl && ext_sq==o.ext_sq &&
               r[0]==o.r[0] && r[1]==o.r[1] && r[2]==o.r[2] && r[3]==o.r[3] &&
               p[0]==o.p[0] && p[1]==o.p[1] && p[2]==o.p[2] && p[3]==o.p[3] &&
               p[4]==o.p[4] && p[5]==o.p[5] && p[6]==o.p[6] &&
               u1==o.u1 && u2==o.u2 && v1==o.v1 && v2==o.v2;
    }
};

struct StateHash {
    size_t operator()(const State& s) const {
        uint64_t h1 = (uint64_t(s.cap1) << 61) | (uint64_t(s.cap2) << 60) |
                      (uint64_t(s.turn) << 59) | (uint64_t(s.sl) << 57) |
                      (uint64_t(s.ext_sq) << 50) | (uint64_t(s.u1) << 43) |
                      (uint64_t(s.u2) << 36) | (uint64_t(s.v1) << 29) | (uint64_t(s.v2) << 22);
        uint64_t h2 = s.r[0] | (uint64_t(s.r[1]) << 7) | (uint64_t(s.r[2]) << 14) | (uint64_t(s.r[3]) << 21);
        for (int i = 0; i < 7; i++) h2 = h2 * 3 + s.p[i];
        h1 ^= (h2 * 0x9e3779b97f4a7c15ULL);
        h1 ^= h1 >> 33; h1 *= 0xff51afd7ed558ccdULL; h1 ^= h1 >> 33;
        return h1;
    }
};

static bool any_king_in_check(U occ, int wking, int bking, U bk, U wk, U bp, U wp, U br, U wr, U bb, U wb, U bq, U wq) {
    if (kattack[wking] & bk) return true;
    if (kattack[bking] & wk) return true;
    if (abs(wking/8 - bking/8) <= 1 && abs(wking%8 - bking%8) <= 1) return true;
    auto pchk = [&](int ksq, U epawns, int opp_col) -> bool {
        int kr = ksq / 8, kf = ksq % 8;
        int pr = opp_col == 1 ? kr - 1 : kr + 1;
        if (pr >= 0 && pr < 8) {
            if (kf > 0 && (epawns & bit(pr * 8 + kf - 1))) return true;
            if (kf < 7 && (epawns & bit(pr * 8 + kf + 1))) return true;
        }
        return false;
    };
    if (pchk(wking, bp, 0) || pchk(bking, wp, 1)) return true;
    auto ray = [&](int ksq, U rq, U bq_m) -> bool {
        int kr = ksq / 8, kf = ksq % 8;
        const int rdr[4] = {1,-1,0,0}, rdf[4] = {0,0,1,-1};
        for (int d = 0; d < 4; d++) {
            int r = kr + rdr[d], f = kf + rdf[d];
            while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                U b = bit(r*8+f); if (occ & b) { if (rq & b) return true; break; }
                r += rdr[d]; f += rdf[d];
            }
        }
        const int bdr[4] = {1,1,-1,-1}, bdf[4] = {1,-1,1,-1};
        for (int d = 0; d < 4; d++) {
            int r = kr + bdr[d], f = kf + bdf[d];
            while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                U b = bit(r*8+f); if (occ & b) { if (bq_m & b) return true; break; }
                r += bdr[d]; f += bdf[d];
            }
        }
        return false;
    };
    if (ray(wking, br | bq, bb | bq)) return true;
    if (ray(bking, wr | wq, wb | wq)) return true;
    return false;
}

struct Job {
    int id, x_home, x, y, y_dst, B, Z, rmask;
    int ext_type, ext_home, ext_cur; // 0=none, 3=B, 5=Q, 6=K (always Black!)
    int npawns;
    PawnTask pawns[7];
    vector<SliderSpec> sliders;
    State start_target;
    string fen;
};

static pair<bool, vector<pair<int,int>>> solve_starter(const Job& job, int want_turn, const SliderSpec* sl, int weight, int max_exp) {
    U static_wq = bit(3), static_bq = bit(59), static_wb = bit(2)|bit(5), static_bb = bit(58)|bit(61);
    if (job.ext_type == 3) static_bb &= ~bit(job.ext_home);
    else if (job.ext_type == 5) static_bq &= ~bit(job.ext_home);
    if (sl) {
        if (sl->col == 1 && sl->is_queen) static_wq &= ~bit(sl->s[0]);
        else if (sl->col == 0 && sl->is_queen) static_bq &= ~bit(sl->s[0]);
        else if (sl->col == 1 && !sl->is_queen) static_wb &= ~bit(sl->s[0]);
        else static_bb &= ~bit(sl->s[0]);
    }
    U w_home_pawns = 0x000000000000ff00ULL & ~bit(job.B);
    U b_home_pawns = 0x00ff000000000000ULL & ~bit(job.x_home);
    for (int i = 0; i < job.npawns; i++) {
        if (job.pawns[i].color == 1) w_home_pawns &= ~bit(job.pawns[i].home);
        else b_home_pawns &= ~bit(job.pawns[i].home);
    }

    auto pawn_sq = [&](const State& s, int i) -> int {
        const auto& pt = job.pawns[i];
        if (s.p[i] == 0) return pt.home;
        if (pt.mid >= 0 && s.p[i] == 1) return pt.mid;
        return pt.dst;
    };

    auto cap1_sq = [&](const State& s) -> int {
        if (s.cap1 == 0) return job.x_home;
        if (s.cap1 == 1) return (job.x == job.x_home) ? (job.x - 8) : job.x;
        if (s.cap1 == 2) return job.y;
        if (s.cap1 == 3) return job.y_dst;
        return job.y + 8;
    };

    auto build_boards = [&](const State& s, U& occ, int& wk_sq, int& bk_sq,
                            U& bk, U& wk, U& bp, U& wp, U& br, U& wr, U& bb, U& wb, U& bq, U& wq) {
        wk_sq = 4;
        bk_sq = (job.ext_type == 6) ? s.ext_sq : 60;
        wq = static_wq; bq = static_bq; wb = static_wb; bb = static_bb;
        if (job.ext_type == 3) bb |= bit(s.ext_sq);
        else if (job.ext_type == 5) bq |= bit(s.ext_sq);
        if (sl) {
            U sb = bit(sl->s[s.sl]);
            if (sl->col == 1 && sl->is_queen) wq |= sb;
            else if (sl->col == 0 && sl->is_queen) bq |= sb;
            else if (sl->col == 1 && !sl->is_queen) wb |= sb;
            else bb |= sb;
        }
        wp = w_home_pawns | bit(s.cap2 ? job.Z : job.B);
        bp = b_home_pawns | bit(cap1_sq(s));
        for (int i = 0; i < job.npawns; i++) {
            int ps = pawn_sq(s, i);
            if (job.pawns[i].color == 1) wp |= bit(ps); else bp |= bit(ps);
        }
        br = bit(s.r[0]) | bit(s.r[1]);
        wr = bit(s.r[2]) | bit(s.r[3]);
        bk = bit(s.u1) | (s.u2 < 64 ? bit(s.u2) : 0);
        wk = bit(s.v1) | (s.v2 < 64 ? bit(s.v2) : 0);
        occ = bit(wk_sq) | bit(bk_sq) | wq | bq | wb | bb | wp | bp | br | wr | bk | wk;
    };

    auto state_parity = [&](const State& s) -> int {
        int par = s.turn;
        if (sl) par ^= sq_col(sl->s[s.sl]);
        if (job.ext_type != 0) par ^= sq_col(s.ext_sq);
        par ^= sq_col(cap1_sq(s));
        par ^= sq_col(s.cap2 ? job.Z : job.B);
        for (int j = 0; j < 4; j++) par ^= sq_col(s.r[j]);
        for (int i = 0; i < job.npawns; i++) par ^= sq_col(pawn_sq(s, i));
        par ^= sq_col(s.u1) ^ sq_col(s.v1);
        if (s.u2 < 64) par ^= sq_col(s.u2);
        if (s.v2 < 64) par ^= sq_col(s.v2);
        if (s.cap1 == 2 || s.cap1 == 3) par ^= (1 ^ sq_col(job.y));
        else if (s.cap1 == 4) par ^= (1 ^ sq_col(job.y + 8));
        if (s.cap2 == 1) par ^= (1 ^ sq_col(job.Z));
        return par & 1;
    };

    State goal_st{};
    goal_st.cap1=0; goal_st.cap2=0; goal_st.turn=want_turn; goal_st.sl=0;
    goal_st.ext_sq = (job.ext_type != 0) ? job.ext_home : 64;
    goal_st.r[0]=56; goal_st.r[1]=63; goal_st.r[2]=0; goal_st.r[3]=7;
    goal_st.u1=57; goal_st.u2=62; goal_st.v1=1; goal_st.v2=6;
    int goal_par = state_parity(goal_st);

    bool has_any_double = false;
    for (int i = 0; i < job.npawns; i++) if (job.pawns[i].mid >= 0) has_any_double = true;
    bool rook_far[2] = {
        (job.start_target.r[0] != 56 && job.start_target.r[0] != 57 && job.start_target.r[0] != 48),
        (job.start_target.r[1] != 63 && job.start_target.r[1] != 62 && job.start_target.r[1] != 55),
    };

    auto can_still_flip = [&](const State& s, U nwp, U nbp) -> bool {
        if (job.x != job.x_home && (s.cap1 == 2 || s.cap1 == 3)) return true;
        if (job.y_dst != job.y && s.cap1 == 3) return true; // pushed displaced pawn!
        if (job.ext_type != 0) return true; // ext B/Q/K can flip parity while unlocked!
        for (int i = 0; i < job.npawns; i++) if (job.pawns[i].mid >= 0 && s.p[i] == 2) return true;
        if (sl) {
            if (s.sl != 0) return true;
            if (!((nwp | nbp) & bit(sl->s[1]))) return true;
        }
        for (int j = 0; j < 4; j++) {
            if (job.rmask & (1 << j)) continue;
            int h = H[j];
            if (s.r[j] != h && s.r[j] != (h^1) && s.r[j] != (h^8)) return true;
            if (!((nwp | nbp) & (bit(h ^ 8) | bit(h ^ 16)))) return true;
        }
        return false;
    };

    auto heuristic = [&](const State& s) -> int {
        int par_diff = (state_parity(s) != goal_par) ? 1 : 0;
        int h = (s.cap1 == 0 ? 0 : (s.cap1 == 3 ? 2 : 1)) + s.cap2;
        if (job.ext_type != 0 && s.ext_sq != job.ext_home) h += 1;
        if (par_diff) h += (s.sl > 0 ? 1 : 2);
        else if (s.sl > 0) h += 1;
        for (int j = 0; j < 4; j++) if (s.r[j] != H[j]) h++;
        for (int i = 0; i < job.npawns; i++) h += (s.p[i] > 0 ? 1 : 0);
        int du = (s.u2 < 64)
            ? min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57])
            : min(kdist[s.u1][57] + kdist[job.Z][62], kdist[s.u1][62] + kdist[job.Z][57]);
        int resp = (s.cap1 == 4) ? (job.y + 8) : job.y;
        int dv = (s.v2 < 64)
            ? min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1])
            : min(kdist[s.v1][1] + kdist[resp][6], kdist[s.v1][6] + kdist[resp][1]);
        return h + du + dv;
    };

    auto is_goal = [&](const State& s) -> bool {
        if (s.turn != want_turn || s.cap1 != 0 || s.cap2 != 0 || s.sl != 0) return false;
        if (job.ext_type != 0 && s.ext_sq != job.ext_home) return false;
        if (s.u1 != 57 || s.u2 != 62 || s.v1 != 1 || s.v2 != 6) return false;
        for (int j = 0; j < 4; j++) if (s.r[j] != H[j]) return false;
        for (int i = 0; i < job.npawns; i++) if (s.p[i] != 0) return false;
        return true;
    };

    vector<State> nodes; vector<int> parent_idx; vector<pair<int,int>> forward_move; vector<int> g_cost;
    unordered_map<State, int, StateHash> visited; visited.reserve(8192);
    using PQItem = tuple<int,int,int>;
    priority_queue<PQItem, vector<PQItem>, greater<PQItem>> pq;
    nodes.push_back(job.start_target); parent_idx.push_back(-1); forward_move.push_back({-1,-1}); g_cost.push_back(0);
    visited[job.start_target] = 0; pq.emplace(weight * heuristic(job.start_target), 0, 0);

    int expansions = 0;
    while (!pq.empty() && expansions < max_exp) {
        auto top_item = pq.top(); pq.pop();
        int g = get<1>(top_item), idx = get<2>(top_item);
        if (g > g_cost[idx]) continue;
        State cur = nodes[idx];
        if (is_goal(cur)) {
            vector<pair<int,int>> seq;
            int c = idx;
            while (parent_idx[c] != -1) { seq.push_back(forward_move[c]); c = parent_idx[c]; }
            return {true, seq};
        }
        expansions++;
        U occ, bk, wk, bp, wp, br, wr, bb, wb, bq, wq;
        int wk_sq, bk_sq;
        build_boards(cur, occ, wk_sq, bk_sq, bk, wk, bp, wp, br, wr, bb, wb, bq, wq);
        int mover = 1 - cur.turn;

        auto push_prev = [&](State nxt, int fm_from, int fm_to, bool is_dp, int allow_chk) {
            if (idx == 0 && is_dp) {
                int dst_f = fm_to % 8;
                U enemy_pawns = (mover == 1) ? bp : wp;
                if (dst_f > 0 && (enemy_pawns & bit(fm_to - 1))) return;
                if (dst_f < 7 && (enemy_pawns & bit(fm_to + 1))) return;
            }
            U nocc, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq;
            int nwk_sq, nbk_sq;
            build_boards(nxt, nocc, nwk_sq, nbk_sq, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq);
            if (sl && nxt.sl != 0 && ((nwp | nbp) & bit(sl->s[1]))) return;
            for (int j = 0; j < 4; j++) {
                if (nxt.r[j] == (H[j]^16) && ((nwp | nbp) & bit(H[j]^8))) return;
            }
            U nbk_c = (allow_chk == 1) ? (nbk & ~bit(job.Z)) : nbk;
            U nwk_c = (allow_chk == 2) ? (nwk & ~bit(job.y)) : ((allow_chk == 3) ? (nwk & ~bit(job.y + 8)) : nwk);
            if (any_king_in_check(nocc, nwk_sq, nbk_sq, nbk_c, nwk_c, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq)) return;
            nxt.turn = mover;
            if (state_parity(nxt) != goal_par && !can_still_flip(nxt, nwp, nbp)) return;
            int ng = g + 1;
            auto it = visited.find(nxt);
            if (it != visited.end()) {
                if (ng < g_cost[it->second]) {
                    g_cost[it->second] = ng; parent_idx[it->second] = idx; forward_move[it->second] = {fm_from, fm_to};
                    pq.emplace(ng + weight * heuristic(nxt), ng, it->second);
                }
                return;
            }
            int nid = (int)nodes.size();
            nodes.push_back(nxt); parent_idx.push_back(idx); forward_move.push_back({fm_from, fm_to}); g_cost.push_back(ng);
            visited[nxt] = nid; pq.emplace(ng + weight * heuristic(nxt), ng, nid);
        };

        // Check-capture undo handlers
        if (cur.turn == 1 && (kattack[wk_sq] & bk)) {
            int chk_sq = job.Z;
            int oth = (cur.u1 == chk_sq) ? cur.u2 : cur.u1;
            if ((cur.u1 == chk_sq || cur.u2 == chk_sq) && !(kattack[wk_sq] & bit(oth))) {
                for (int from : kjump[chk_sq]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur; uint8_t a = from, b = oth; if (a > b) swap(a, b);
                    nxt.u1 = a; nxt.u2 = b; push_prev(nxt, from, chk_sq, false, 0);
                }
            }
            continue;
        }
        if (cur.turn == 0 && (kattack[bk_sq] & wk)) {
            int chk_sq = (kattack[bk_sq] & bit(cur.v1)) ? cur.v1 : cur.v2;
            int oth = (cur.v1 == chk_sq) ? cur.v2 : cur.v1;
            if ((chk_sq == job.y || chk_sq == job.y + 8) && (oth == 64 || !(kattack[bk_sq] & bit(oth)))) {
                for (int from : kjump[chk_sq]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur; uint8_t a = from, b = oth; if (a > b) swap(a, b);
                    nxt.v1 = a; nxt.v2 = b; push_prev(nxt, from, chk_sq, false, 0);
                }
            }
            continue;
        }

        // 1. Reverse cap1 (y_dst -> y -> x -> x_home, plus alt parity route y->y+8->x_home when x!=x_home,
        //    AND alt parity route when y_dst!=y: y_dst can ALSO be reached by (x_home->x->y_dst) if y_dst==y-8 and x==x_home -> push x_home->x-8 then cap (x-8)->y_dst?
        //    Wait: y_dst = y-8 (e.g. b6->b5 after c7xb6 -> alt route c7-c6 + c6xb5!! OPPOSITE PARITY!!)
        //    LET'S SUPPORT THAT TOO! Wait: simpler, cap1=3->2 undoes y->y_dst!)
        // Dead-end guard: do NOT restore cap1 onto x_home while ext piece or far-rook is still out!
        bool allow_c1_home = true;
        if (job.ext_type != 0 && cur.ext_sq != job.ext_home) allow_c1_home = false;
        if (rook_far[0] && cur.r[0] != 56 && cur.r[0] != 57 && cur.r[0] != 48) allow_c1_home = false;
        if (rook_far[1] && cur.r[1] != 63 && cur.r[1] != 62 && cur.r[1] != 55) allow_c1_home = false;

        if (mover == 0 && cur.cap1 == 3 && !(occ & bit(job.y))) {
            State nxt = cur; nxt.cap1 = 2; push_prev(nxt, job.y, job.y_dst, false, 0);
        }
        // Alt parity route when y_dst == y - 8 and x == x_home (e.g. c7xb6 + b6-b5 <-> c7-c6 + c6xb5!):
        // cap1=3 -> cap1=5 (at x-8, resurrecting W-N on y_dst!), wait: we can use cap1=1 (at x-8) ONLY when x==x_home!
        if (allow_c1_home && mover == 0 && cur.cap1 == 3 && job.x == job.x_home && job.y_dst == job.y - 8 && !(occ & bit(job.x - 8))) {
            State nxt = cur; nxt.cap1 = 1; // reuse cap1=1 to mean pawn stepped to x-8 (when x==x_home)!
            uint8_t a = cur.v1, b = job.y_dst; if (a > b) swap(a, b);
            nxt.v1 = a; nxt.v2 = b;
            push_prev(nxt, job.x - 8, job.y_dst, false, (kattack[bk_sq] & bit(job.y_dst)) ? 2 : 0);
        }
        if (allow_c1_home && mover == 0 && cur.cap1 == 2 && !(occ & bit(job.x))) {
            State nxt = cur; nxt.cap1 = (job.x == job.x_home) ? 0 : 1;
            uint8_t a = cur.v1, b = job.y; if (a > b) swap(a, b);
            nxt.v1 = a; nxt.v2 = b;
            push_prev(nxt, job.x, job.y, false, (kattack[bk_sq] & bit(job.y)) ? 2 : 0);
        }
        if (mover == 0 && job.x != job.x_home && cur.cap1 == 2 && !(occ & bit(job.y + 8))) {
            State nxt = cur; nxt.cap1 = 4; push_prev(nxt, job.y + 8, job.y, false, 0);
        }
        if (allow_c1_home && mover == 0 && job.x != job.x_home && cur.cap1 == 4 && !(occ & bit(job.x_home))) {
            State nxt = cur; nxt.cap1 = 0;
            uint8_t a = cur.v1, b = job.y + 8; if (a > b) swap(a, b);
            nxt.v1 = a; nxt.v2 = b;
            push_prev(nxt, job.x_home, job.y + 8, false, (kattack[bk_sq] & bit(job.y + 8)) ? 3 : 0);
        }
        if (allow_c1_home && mover == 0 && cur.cap1 == 1 && !(occ & bit(job.x_home))) {
            State nxt = cur; nxt.cap1 = 0;
            int from_step = (job.x == job.x_home) ? (job.x - 8) : job.x;
            push_prev(nxt, job.x_home, from_step, false, 0);
        }

        // 2. Reverse cap2 (White B -> Z)
        if (mover == 1 && cur.cap2 == 1 && !(occ & bit(job.B))) {
            State nxt = cur; nxt.cap2 = 0;
            uint8_t a = cur.u1, b = job.Z; if (a > b) swap(a, b);
            nxt.u1 = a; nxt.u2 = b;
            push_prev(nxt, job.B, job.Z, false, (kattack[wk_sq] & bit(job.Z)) ? 1 : 0);
        }

        // 3. Reverse ext piece (Black B, Q, or K)
        if (job.ext_type != 0 && mover == 0) {
            int r0 = cur.ext_sq / 8, f0 = cur.ext_sq % 8;
            if (job.ext_type == 3 || job.ext_type == 5) {
                const int bdr[4] = {1,1,-1,-1}, bdf[4] = {1,-1,1,-1};
                for (int d = 0; d < 4; d++) {
                    int r = r0 + bdr[d], f = f0 + bdf[d];
                    while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                        int nsq = r*8+f; if (occ & bit(nsq)) break;
                        State nxt = cur; nxt.ext_sq = nsq; push_prev(nxt, nsq, cur.ext_sq, false, 0);
                        r += bdr[d]; f += bdf[d];
                    }
                }
            }
            if (job.ext_type == 5) {
                const int rdr[4] = {1,-1,0,0}, rdf[4] = {0,0,1,-1};
                for (int d = 0; d < 4; d++) {
                    int r = r0 + rdr[d], f = f0 + rdf[d];
                    while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                        int nsq = r*8+f; if (occ & bit(nsq)) break;
                        State nxt = cur; nxt.ext_sq = nsq; push_prev(nxt, nsq, cur.ext_sq, false, 0);
                        r += rdr[d]; f += rdf[d];
                    }
                }
            }
            if (job.ext_type == 6) {
                for (int dr = -1; dr <= 1; dr++) for (int df = -1; df <= 1; df++) {
                    if (!dr && !df) continue;
                    int r = r0 + dr, f = f0 + df;
                    if (r >= 0 && r < 8 && f >= 0 && f < 8) {
                        int nsq = r*8+f; if (occ & bit(nsq)) continue;
                        State nxt = cur; nxt.ext_sq = nsq; push_prev(nxt, nsq, cur.ext_sq, false, 0);
                    }
                }
            }
        }

        // 4. Reverse other pawns
        for (int i = 0; i < job.npawns; i++) {
            if (job.pawns[i].color != mover || cur.p[i] == 0) continue;
            const auto& pt = job.pawns[i];
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.dst, false, 0); }
            } else if (cur.p[i] == 2) {
                if (!(occ & bit(pt.mid))) {
                    State nxt = cur; nxt.p[i] = 1; push_prev(nxt, pt.mid, pt.dst, false, 0);
                    if (!(occ & bit(pt.home))) { State nxt2 = cur; nxt2.p[i] = 0; push_prev(nxt2, pt.home, pt.dst, true, 0); }
                }
            } else {
                if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.mid, false, 0); }
            }
        }

        // 5. Reverse parity slider
        if (sl && mover == sl->col) {
            if (sl->straight02) {
                for (int ps : {0, 1, 2}) {
                    if (ps == cur.sl || (occ & bit(sl->s[ps]))) continue;
                    if (((ps==0 && cur.sl==2) || (ps==2 && cur.sl==0)) && (occ & bit(sl->s[1]))) continue;
                    State nxt = cur; nxt.sl = ps; push_prev(nxt, sl->s[ps], sl->s[cur.sl], false, 0);
                }
            } else {
                if (cur.sl == 0) {
                    if (!(occ & bit(sl->s[1]))) { State nxt = cur; nxt.sl = 1; push_prev(nxt, sl->s[1], sl->s[0], false, 0); }
                } else if (cur.sl == 1) {
                    if (!(occ & bit(sl->s[0]))) { State nxt = cur; nxt.sl = 0; push_prev(nxt, sl->s[0], sl->s[1], false, 0); }
                    if (!(occ & bit(sl->s[2]))) { State nxt = cur; nxt.sl = 2; push_prev(nxt, sl->s[2], sl->s[1], false, 0); }
                    if (!(occ & bit(sl->s[2])) && !(occ & bit(sl->s[3]))) { State nxt = cur; nxt.sl = 3; push_prev(nxt, sl->s[3], sl->s[1], false, 0); }
                } else if (cur.sl == 2) {
                    if (!(occ & bit(sl->s[1]))) { State nxt = cur; nxt.sl = 1; push_prev(nxt, sl->s[1], sl->s[2], false, 0); }
                    if (!(occ & bit(sl->s[3]))) { State nxt = cur; nxt.sl = 3; push_prev(nxt, sl->s[3], sl->s[2], false, 0); }
                } else if (cur.sl == 3) {
                    if (!(occ & bit(sl->s[2]))) { State nxt = cur; nxt.sl = 2; push_prev(nxt, sl->s[2], sl->s[3], false, 0); }
                    if (!(occ & bit(sl->s[1])) && !(occ & bit(sl->s[2]))) { State nxt = cur; nxt.sl = 1; push_prev(nxt, sl->s[1], sl->s[3], false, 0); }
                }
            }
        }

        // 6. Reverse unreserved rooks (full rays if rook_far[j], else corner + H[j]^16 3-cycle!)
        for (int j = 0; j < 4; j++) {
            int rcol = (j < 2) ? 0 : 1;
            if (rcol != mover || (job.rmask & (1 << j))) continue;
            int cur_sq = cur.r[j];
            if (j < 2 && rook_far[j]) {
                int r0 = cur_sq / 8, f0 = cur_sq % 8;
                const int rdr[4] = {1,-1,0,0}, rdf[4] = {0,0,1,-1};
                for (int d = 0; d < 4; d++) {
                    int r = r0 + rdr[d], f = f0 + rdf[d];
                    while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                        int nsq = r*8+f; if (occ & bit(nsq)) break;
                        State nxt = cur; nxt.r[j] = nsq; push_prev(nxt, nsq, cur_sq, false, 0);
                        r += rdr[d]; f += rdf[d];
                    }
                }
            } else {
                int h = H[j], s0 = h, s1 = h^1, s2 = h^8, s3 = h^16;
                if (cur_sq == s0) {
                    if (!(occ & bit(s1))) { State nxt = cur; nxt.r[j] = s1; push_prev(nxt, s1, s0, false, 0); }
                    if (!(occ & bit(s2))) {
                        State nxt = cur; nxt.r[j] = s2; push_prev(nxt, s2, s0, false, 0);
                        if (!(occ & bit(s3))) { State nxt2 = cur; nxt2.r[j] = s3; push_prev(nxt2, s3, s0, false, 0); }
                    }
                } else if (cur_sq == s1) {
                    if (!(occ & bit(s0))) { State nxt = cur; nxt.r[j] = s0; push_prev(nxt, s0, s1, false, 0); }
                } else if (cur_sq == s2) {
                    if (!(occ & bit(s0))) { State nxt = cur; nxt.r[j] = s0; push_prev(nxt, s0, s2, false, 0); }
                    if (!(occ & bit(s3))) { State nxt = cur; nxt.r[j] = s3; push_prev(nxt, s3, s2, false, 0); }
                } else if (cur_sq == s3) {
                    if (!(occ & bit(s2))) {
                        State nxt = cur; nxt.r[j] = s2; push_prev(nxt, s2, s3, false, 0);
                        if (!(occ & bit(s0))) { State nxt2 = cur; nxt2.r[j] = s0; push_prev(nxt2, s0, s3, false, 0); }
                    }
                }
            }
        }

        // 7. Reverse knights
        if (mover == 0) {
            int cnt = (cur.u2 < 64) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.u1 : cur.u2;
                int oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) { nxt.u1 = from; nxt.u2 = 64; }
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.u1 = a; nxt.u2 = b; }
                    push_prev(nxt, from, to, false, 0);
                }
            }
        } else {
            int cnt = (cur.v2 < 64) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.v1 : cur.v2;
                int oth = (which == 0) ? cur.v2 : cur.v1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) { nxt.v1 = from; nxt.v2 = 64; }
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                    push_prev(nxt, from, to, false, 0);
                }
            }
        }
    }
    return {false, {}};
}

int main(int argc, char** argv) {
    assert(argc == 3);
    init_tables();

    vector<Job> jobs;
    ifstream in(argv[1]);
    assert(in.good());
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        auto p1 = line.find(" | ");
        auto p2 = line.find(" | ", p1 + 3);
        Job job{};
        job.fen = line.substr(p2 + 3);
        {
            stringstream ss(line.substr(0, p1));
            int turn, r0, r1, r2, r3, u1, v1;
            ss >> job.id >> job.x_home >> job.x >> job.y >> job.y_dst >> job.B >> job.Z >> job.rmask
               >> job.ext_type >> job.ext_home >> job.ext_cur >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> v1 >> job.npawns;
            job.start_target.cap1 = (job.y_dst != job.y) ? 3 : 2;
            job.start_target.cap2 = 1;
            job.start_target.turn = turn;
            job.start_target.sl = 0;
            job.start_target.ext_sq = (job.ext_type != 0) ? job.ext_cur : 64;
            job.start_target.r[0]=r0; job.start_target.r[1]=r1; job.start_target.r[2]=r2; job.start_target.r[3]=r3;
            job.start_target.u1=u1; job.start_target.u2=64; job.start_target.v1=v1; job.start_target.v2=64;
            for (int i = 0; i < 7; i++) job.start_target.p[i] = 0;
            for (int i = 0; i < job.npawns; i++) {
                ss >> job.pawns[i].color >> job.pawns[i].home >> job.pawns[i].mid >> job.pawns[i].dst;
                job.start_target.p[i] = (job.pawns[i].mid >= 0) ? 2 : 1;
            }
        }
        {
            stringstream ss(line.substr(p1 + 3, p2 - (p1 + 3)));
            int nsl; ss >> nsl;
            for (int i = 0; i < nsl; i++) {
                SliderSpec sp{};
                ss >> sp.col >> sp.is_queen >> sp.straight02 >> sp.s[0] >> sp.s[1] >> sp.s[2] >> sp.s[3];
                job.sliders.push_back(sp);
            }
        }
        jobs.push_back(job);
    }
    int N = (int)jobs.size();
    cerr << "Loaded " << N << " Branch II Depth-1 leaf jobs...\n";

    struct Res { bool ok; vector<pair<int,int>> sw, sb; };
    vector<Res> results(N);
    atomic<int> solved_both{0}, solved_one{0}, solved_zero{0};
    double t0 = omp_get_wtime();

    #pragma omp parallel for schedule(dynamic, 8)
    for (int i = 0; i < N; i++) {
        const auto& job = jobs[i];
        bool ok_s[2] = {false, false};
        vector<pair<int,int>> seq_s[2];
        vector<const SliderSpec*> sl_list;
        sl_list.push_back(nullptr);
        for (const auto& sp : job.sliders) sl_list.push_back(&sp);
        for (int want = 0; want < 2; want++) {
            for (const SliderSpec* sp : sl_list) {
                auto r = solve_starter(job, want, sp, 3, 25000);
                if (r.first) { ok_s[want] = true; seq_s[want] = std::move(r.second); break; }
            }
        }
        if (ok_s[0] && ok_s[1]) {
            results[i] = {true, std::move(seq_s[1]), std::move(seq_s[0])};
            solved_both++;
        } else {
            results[i] = {false, {}, {}};
            if (ok_s[0] || ok_s[1]) solved_one++; else solved_zero++;
        }
    }
    cerr << "Done in " << fixed << setprecision(2) << (omp_get_wtime() - t0)
         << "s: BOTH=" << solved_both.load() << " / " << N
         << " (ONE_ONLY=" << solved_one.load() << ", ZERO=" << solved_zero.load() << ")\n";

    ofstream out(argv[2]);
    for (int i = 0; i < N; i++) {
        if (results[i].ok) {
            out << jobs[i].id << " | " << jobs[i].fen << " |";
            for (auto [f, t] : results[i].sw) out << " " << sq_name(f) << sq_name(t);
            out << " |";
            for (auto [f, t] : results[i].sb) out << " " << sq_name(f) << sq_name(t);
            out << "\n";
        }
    }
    return 0;
}
