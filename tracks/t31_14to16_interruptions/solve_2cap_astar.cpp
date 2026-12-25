// C++20/OpenMP Parity-Aware 2-Capture Backward A* Solver for ALL
// 60 NxQ + 2,596 PxO = 2,656 distinct targets in Branch II & Branch III-postD!
//
// Searches directly from each 30-piece target back to chess.Board() for BOTH:
//   - want_turn = 1 (White-first standard game from chess.Board())
//   - want_turn = 0 (Black-first game from chess.Board())
// Supports:
//   - Mode 0: NxQ (cap1 = Black x->y takes W-N, cap2 = Black N takes Qd1)
//   - Mode 1: White PxN (cap1 = Black x_home->x->y takes W-N, cap2 = White B->Z takes B-N, with check-capture undo!)
//   - Mode 2: Black PxN independent (cap1 = Black x->y takes W-N, cap2 = Black B->Z takes W-N)
//   - Mode 3: Black PxN chain (cap1 = Black x->y takes W-N, cap2 = Black y->Z takes W-N)
//   - Arbitrary unlocked 3-square straight or 4-square elbow Bishop/Queen odd cycles
//   - Unreserved corner Rook 3-cycles (H[j] <-> H[j]^16 <-> H[j]^8 <-> H[j])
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
static const int H[4] = {56, 63, 0, 7}; // a8, h8, a1, h1

static void init_tables() {
    for (int i = 0; i < 64; i++) {
        kattack[i] = 0;
        for (int j = 0; j < 64; j++) {
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) {
                kjump[i].push_back(j);
                kattack[i] |= bit(j);
            }
            kdist[i][j] = 99;
        }
        kdist[i][i] = 0;
    }
    for (int s = 0; s < 64; s++) {
        queue<int> q;
        q.push(s);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (int v : kjump[u]) {
                if (kdist[s][v] > kdist[s][u] + 1) {
                    kdist[s][v] = kdist[s][u] + 1;
                    q.push(v);
                }
            }
        }
    }
}

struct PawnTask {
    int color;
    int home;
    int mid;
    int dst;
};

struct SliderSpec {
    int col;        // 0=Black, 1=White
    int is_queen;   // 0=Bishop, 1=Queen
    int straight02; // 1 if s0,s1,s2 collinear (s0<->s2 allowed when s1 empty), 0 if elbow4 (s0<->s1, s1-s2-s3 collinear)
    int s[4];       // s[3] == -1 when straight02==1
};

struct State {
    uint8_t cap1;   // 0=at x_home, 1=at x (stepped x_home->x), 2=at y (captured, route x->y or x_home->y+8->y), 3=at y+8 (captured W-N on y+8, only when x!=x_home!)
    uint8_t cap2;   // 0=not yet, 1=captured
    uint8_t turn;   // 0=Black, 1=White
    uint8_t sl;     // 0..3 slider state
    uint8_t r[4];   // actual square 0..63
    uint8_t p[6];   // 0=home, 1=mid, 2=dst
    uint8_t u1, u2; // Black knights (64 if absent)
    uint8_t v1, v2; // White knights (64 if absent)

    bool operator==(const State& o) const {
        return cap1==o.cap1 && cap2==o.cap2 && turn==o.turn && sl==o.sl &&
               r[0]==o.r[0] && r[1]==o.r[1] && r[2]==o.r[2] && r[3]==o.r[3] &&
               p[0]==o.p[0] && p[1]==o.p[1] && p[2]==o.p[2] && p[3]==o.p[3] && p[4]==o.p[4] && p[5]==o.p[5] &&
               u1==o.u1 && u2==o.u2 && v1==o.v1 && v2==o.v2;
    }
};

struct StateHash {
    size_t operator()(const State& s) const {
        uint64_t h1 = (uint64_t(s.cap1) << 62) | (uint64_t(s.cap2) << 61) |
                      (uint64_t(s.turn) << 60) | (uint64_t(s.sl) << 58) |
                      (uint64_t(s.u1) << 51) | (uint64_t(s.u2) << 44) |
                      (uint64_t(s.v1) << 37) | (uint64_t(s.v2) << 30);
        uint64_t h2 = s.r[0] | (uint64_t(s.r[1]) << 7) | (uint64_t(s.r[2]) << 14) | (uint64_t(s.r[3]) << 21);
        for (int i = 0; i < 6; i++) h2 = h2 * 3 + s.p[i];
        h1 ^= (h2 * 0x9e3779b97f4a7c15ULL);
        h1 ^= h1 >> 33;
        h1 *= 0xff51afd7ed558ccdULL;
        h1 ^= h1 >> 33;
        return h1;
    }
};

static string sq_name(int sq) {
    string s(2, ' ');
    s[0] = 'a' + (sq % 8);
    s[1] = '1' + (sq / 8);
    return s;
}

static inline int sq_col(int sq) { return ((sq >> 3) ^ (sq & 7)) & 1; }

struct Job {
    int id;
    int mode; // 0=NxQ, 1=White PxN, 2=Black PxN indep, 3=Black PxN chain
    int x_home, x, y, B, Z;
    int rmask;
    int npawns;
    PawnTask pawns[6];
    vector<SliderSpec> sliders;
    State start_target;
    string fen;
    string meta;
};

static bool any_king_in_check(U occ, U bk, U wk, U bp, U wp, U br, U wr, U bb, U wb, U bq, U wq) {
    if (kattack[4] & bk) return true;
    if (kattack[60] & wk) return true;
    if (bp & (bit(11) | bit(13))) return true;
    if (wp & (bit(51) | bit(53))) return true;

    auto ray_check = [&](int ksq, U rq, U bq_mask) -> bool {
        int kr = ksq / 8, kf = ksq % 8;
        const int rdr[4] = {1,-1,0,0}, rdf[4] = {0,0,1,-1};
        for (int d = 0; d < 4; d++) {
            int r = kr + rdr[d], f = kf + rdf[d];
            while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                U b = bit(r * 8 + f);
                if (occ & b) { if (rq & b) return true; break; }
                r += rdr[d]; f += rdf[d];
            }
        }
        const int bdr[4] = {1,1,-1,-1}, bdf[4] = {1,-1,1,-1};
        for (int d = 0; d < 4; d++) {
            int r = kr + bdr[d], f = kf + bdf[d];
            while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                U b = bit(r * 8 + f);
                if (occ & b) { if (bq_mask & b) return true; break; }
                r += bdr[d]; f += bdf[d];
            }
        }
        return false;
    };
    if (ray_check(4, br | bq, bb | bq)) return true;
    if (ray_check(60, wr | wq, wb | wq)) return true;
    return false;
}

static pair<bool, vector<pair<int,int>>> solve_starter(const Job& job, int want_turn, const SliderSpec* sl, int weight, int max_expansions) {
    // Fixed static pieces: kings, queens, bishops (excluding sl->s[0] if sl!=nullptr, and excluding d1 if mode==0)
    U static_wq = (job.mode == 0) ? 0 : bit(3);
    U static_bq = bit(59);
    U static_wb = bit(2) | bit(5);
    U static_bb = bit(58) | bit(61);
    if (sl) {
        if (sl->col == 1 && sl->is_queen) static_wq &= ~bit(sl->s[0]);
        else if (sl->col == 0 && sl->is_queen) static_bq &= ~bit(sl->s[0]);
        else if (sl->col == 1 && !sl->is_queen) static_wb &= ~bit(sl->s[0]);
        else static_bb &= ~bit(sl->s[0]);
    }
    U base_nonpawn = bit(4) | bit(60) | static_wq | static_bq | static_wb | static_bb;
    U w_home_pawns = 0x000000000000ff00ULL;
    U b_home_pawns = 0x00ff000000000000ULL;
    b_home_pawns &= ~bit(job.x_home);
    if (job.mode == 1) w_home_pawns &= ~bit(job.B);
    else if (job.mode == 2) b_home_pawns &= ~bit(job.B);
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

    auto build_boards = [&](const State& s, U& occ, U& bk, U& wk, U& bp, U& wp, U& br, U& wr, U& bb, U& wb, U& bq, U& wq) {
        wq = static_wq | ((job.mode == 0 && s.cap2 == 0) ? bit(3) : 0);
        bq = static_bq;
        wb = static_wb;
        bb = static_bb;
        if (sl) {
            U sb = bit(sl->s[s.sl]);
            if (sl->col == 1 && sl->is_queen) wq |= sb;
            else if (sl->col == 0 && sl->is_queen) bq |= sb;
            else if (sl->col == 1 && !sl->is_queen) wb |= sb;
            else bb |= sb;
        }
        wp = w_home_pawns;
        bp = b_home_pawns;
        // cap1 / cap2 pawns
        if (job.mode == 3) {
            int cs = (s.cap2 == 1) ? job.Z : (s.cap1 == 2 ? job.y : job.x_home);
            bp |= bit(cs);
        } else {
            int c1s = (s.cap1 == 0) ? job.x_home : (s.cap1 == 1 ? job.x : (s.cap1 == 3 ? (job.y + 8) : job.y));
            bp |= bit(c1s);
            if (job.mode == 1) wp |= bit(s.cap2 ? job.Z : job.B);
            else if (job.mode == 2) bp |= bit(s.cap2 ? job.Z : job.B);
        }
        for (int i = 0; i < job.npawns; i++) {
            int ps = pawn_sq(s, i);
            if (job.pawns[i].color == 1) wp |= bit(ps); else bp |= bit(ps);
        }
        br = bit(s.r[0]) | bit(s.r[1]);
        wr = bit(s.r[2]) | bit(s.r[3]);
        bk = (s.u1 < 64 ? bit(s.u1) : 0) | (s.u2 < 64 ? bit(s.u2) : 0);
        wk = (s.v1 < 64 ? bit(s.v1) : 0) | (s.v2 < 64 ? bit(s.v2) : 0);
        occ = bit(4) | bit(60) | wq | bq | wb | bb | wp | bp | br | wr | bk | wk;
    };

    // Exact bipartite parity invariant (preserved by knight moves, 1-sq orthogonal rook/pawn moves, and captures!)
    // Flips ONLY on double pawn pushes, diagonal/2-sq slider moves, and 2-sq rook slides!
    auto state_parity = [&](const State& s) -> int {
        int par = s.turn;
        if (sl) par ^= sq_col(sl->s[s.sl]);
        if (job.mode == 0 && s.cap2 == 0) par ^= sq_col(3);
        if (job.mode == 3) {
            int cs = (s.cap2 == 1) ? job.Z : (s.cap1 == 2 ? job.y : job.x_home);
            par ^= sq_col(cs);
        } else {
            int c1s = (s.cap1 == 0) ? job.x_home : (s.cap1 == 1 ? job.x : (s.cap1 == 3 ? (job.y + 8) : job.y));
            par ^= sq_col(c1s);
            if (job.mode == 1) par ^= sq_col(s.cap2 ? job.Z : job.B);
            else if (job.mode == 2) par ^= sq_col(s.cap2 ? job.Z : job.B);
        }
        for (int j = 0; j < 4; j++) par ^= sq_col(s.r[j]);
        for (int i = 0; i < job.npawns; i++) par ^= sq_col(pawn_sq(s, i));
        if (s.u1 < 64) par ^= sq_col(s.u1);
        if (s.u2 < 64) par ^= sq_col(s.u2);
        if (s.v1 < 64) par ^= sq_col(s.v1);
        if (s.v2 < 64) par ^= sq_col(s.v2);
        // Captures:
        // cap1==2 (at y): nominal route x->y took knight on y (flips by 1 ^ sq_col(y));
        // cap1==3 (at y+8): alt route x_home->y+8 took knight on y+8 (flips by 1 ^ sq_col(y+8) = opposite parity!)
        if (s.cap1 == 2) par ^= (1 ^ sq_col(job.y));
        else if (s.cap1 == 3) par ^= (1 ^ sq_col(job.y + 8));
        if (s.cap2 == 1) {
            if (job.mode == 0) par ^= sq_col(3); // Nxd1: knight changes color (1), turn flips (1), Qd1 disappears (sq_col(3)) -> 1^1^sq_col(3) = sq_col(3)
            else par ^= (1 ^ sq_col(job.Z)); // PxN: pawn keeps color, victim knight on Z disappears, turn flips -> 1 ^ sq_col(Z)
        }
        return par & 1;
    };

    State goal_st{};
    goal_st.cap1 = 0; goal_st.cap2 = 0; goal_st.turn = want_turn; goal_st.sl = 0;
    goal_st.r[0] = 56; goal_st.r[1] = 63; goal_st.r[2] = 0; goal_st.r[3] = 7;
    goal_st.u1 = 57; goal_st.u2 = 62; goal_st.v1 = 1; goal_st.v2 = 6;
    int goal_par = state_parity(goal_st);

    bool has_any_double = false;
    for (int i = 0; i < job.npawns; i++) if (job.pawns[i].mid >= 0) has_any_double = true;
    bool has_rook_3cycle = false;
    // Unreserved rook on a/h where edge pawn leaves rank 2/7 can flip parity via H[j] <-> H[j]^16!
    for (int j = 0; j < 4; j++) if (!(job.rmask & (1 << j))) has_rook_3cycle = true;

    // Quick parity feasibility check when sl == nullptr!
    if (!sl && state_parity(job.start_target) != goal_par && !has_any_double && job.x == job.x_home) {
        // Only unreserved rook whose edge pawn leaves rank 2/7 can flip parity!
        bool can_rook_flip = false;
        U occ0, bk0, wk0, bp0, wp0, br0, wr0, bb0, wb0, bq0, wq0;
        build_boards(job.start_target, occ0, bk0, wk0, bp0, wp0, br0, wr0, bb0, wb0, bq0, wq0);
        for (int j = 0; j < 4; j++) {
            if (job.rmask & (1 << j)) continue;
            int ep = H[j] ^ 8;
            U ep_pawns = (j < 2) ? bp0 : wp0;
            if (!(ep_pawns & bit(ep))) can_rook_flip = true;
        }
        if (!can_rook_flip) return {false, {}};
    }

    auto heuristic = [&](const State& s) -> int {
        int par_diff = (state_parity(s) != goal_par) ? 1 : 0;
        int h = (s.cap1 == 2 ? (job.x == job.x_home ? 1 : 2) : (s.cap1 == 3 ? 1 : (int)s.cap1)) + s.cap2;
        if (par_diff) {
            h += (s.sl > 0 ? 1 : 2);
            // Heuristic penalty if parity still mismatches and slider's unlock pawn was already restored!
            if (par_diff && sl) {
                // Check if sl->s[1] has a pawn on it right now!
                // Encourage flipping parity BEFORE restoring sl->s[1]!
                U occ_, bk_, wk_, bp_, wp_, br_, wr_, bb_, wb_, bq_, wq_;
                build_boards(s, occ_, bk_, wk_, bp_, wp_, br_, wr_, bb_, wb_, bq_, wq_);
                if ((wp_ | bp_) & bit(sl->s[1])) h += 12;
            }
        } else {
            h += (s.sl > 0 ? 1 : 0);
        }
        for (int j = 0; j < 4; j++) if (s.r[j] != H[j]) h++;
        for (int i = 0; i < job.npawns; i++) h += (s.p[i] > 0 ? 1 : 0);
        int du = 0;
        if (s.u2 < 64) du = min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57]);
        else du = min(kdist[s.u1][57] + kdist[job.Z][62], kdist[s.u1][62] + kdist[job.Z][57]);
        int dv = 0;
        if (s.v2 < 64) {
            dv = min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1]);
        } else if (s.v1 < 64) {
            int resp = (s.cap1 == 2) ? job.y : (s.cap1 == 3 ? (job.y + 8) : job.Z);
            dv = min(kdist[s.v1][1] + kdist[resp][6], kdist[s.v1][6] + kdist[resp][1]);
        } else {
            // Both White knights dead (mode 2 or 3)
            dv = min(kdist[job.y][1] + kdist[job.Z][6], kdist[job.y][6] + kdist[job.Z][1]);
        }
        return h + du + dv;
    };

    auto is_goal = [&](const State& s) -> bool {
        if (s.turn != want_turn) return false;
        if (s.cap1 != 0 || s.cap2 != 0 || s.sl != 0) return false;
        if (s.u1 != 57 || s.u2 != 62 || s.v1 != 1 || s.v2 != 6) return false;
        for (int j = 0; j < 4; j++) if (s.r[j] != H[j]) return false;
        for (int i = 0; i < job.npawns; i++) if (s.p[i] != 0) return false;
        return true;
    };

    vector<State> nodes;
    vector<int> parent_idx;
    vector<pair<int,int>> forward_move;
    vector<int> g_cost;
    unordered_map<State, int, StateHash> visited;
    visited.reserve(16384);

    using PQItem = tuple<int, int, int>;
    priority_queue<PQItem, vector<PQItem>, greater<PQItem>> pq;

    nodes.push_back(job.start_target);
    parent_idx.push_back(-1);
    forward_move.push_back({-1, -1});
    g_cost.push_back(0);
    visited[job.start_target] = 0;
    pq.emplace(weight * heuristic(job.start_target), 0, 0);

    int expansions = 0;
    while (!pq.empty() && expansions < max_expansions) {
        auto top_item = pq.top(); pq.pop();
        int g = get<1>(top_item), idx = get<2>(top_item);
        if (g > g_cost[idx]) continue;
        State cur = nodes[idx];
        if (is_goal(cur)) {
            vector<pair<int,int>> seq;
            int c = idx;
            while (parent_idx[c] != -1) {
                seq.push_back(forward_move[c]);
                c = parent_idx[c];
            }
            return {true, seq};
        }
        expansions++;

        U occ, bk, wk, bp, wp, br, wr, bb, wb, bq, wq;
        build_boards(cur, occ, bk, wk, bp, wp, br, wr, bb, wb, bq, wq);
        int mover = 1 - cur.turn;

        auto can_still_flip = [&](const State& s, U nwp, U nbp) -> bool {
            // 0. If x != x_home and cap1 == 2, alt route (y+8->y then x_home->y+8) can flip parity!
            if (job.x != job.x_home && s.cap1 == 2) return true;
            // 1. Any double-pushed pawn still at dst (state 2)?
            for (int i = 0; i < job.npawns; i++) {
                if (job.pawns[i].mid >= 0 && s.p[i] == 2) return true;
            }
            // 2. Active parity slider unlocked (either already out of s[0], or s[1] has no pawn blocking it)?
            if (sl) {
                if (s.sl != 0) return true;
                if (!((nwp | nbp) & bit(sl->s[1]))) return true;
            }
            // 3. Any unreserved rook able to do a 2-square slide on edge file (either at H[j]^16, or H[j]^8 has no pawn)?
            for (int j = 0; j < 4; j++) {
                if (job.rmask & (1 << j)) continue;
                int h = H[j];
                if (s.r[j] == (h ^ 16)) return true;
                if (!((nwp | nbp) & (bit(h ^ 8) | bit(h ^ 16)))) return true;
            }
            return false;
        };

        auto push_prev = [&](State nxt, int fm_from, int fm_to, bool is_double_push, int allow_chk_mode) {
            if (idx == 0 && is_double_push) {
                int dst_f = fm_to % 8;
                U enemy_pawns = (mover == 1) ? bp : wp;
                if (dst_f > 0 && (enemy_pawns & bit(fm_to - 1))) return;
                if (dst_f < 7 && (enemy_pawns & bit(fm_to + 1))) return;
            }
            U nocc, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq;
            build_boards(nxt, nocc, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq);
            // Never lock the parity slider outside its home square s[0] by restoring a pawn onto s[1]!
            if (sl && nxt.sl != 0 && ((nwp | nbp) & bit(sl->s[1]))) return;
            // Never lock an unreserved rook on H[j]^16 by restoring the edge pawn onto H[j]^8!
            for (int j = 0; j < 4; j++) {
                if (nxt.r[j] == (H[j] ^ 16) && ((nwp | nbp) & bit(H[j] ^ 8))) return;
            }
            if (allow_chk_mode == 1) {
                U nbk_other = nbk & ~bit(job.Z);
                if (any_king_in_check(nocc, nbk_other, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq)) return;
            } else if (allow_chk_mode == 2) {
                U nwk_other = nwk & ~bit(job.y);
                if (any_king_in_check(nocc, nbk, nwk_other, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq)) return;
            } else if (allow_chk_mode == 3) {
                U nwk_other = nwk & ~bit(job.y + 8);
                if (any_king_in_check(nocc, nbk, nwk_other, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq)) return;
            } else {
                if (any_king_in_check(nocc, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq)) return;
            }
            nxt.turn = mover;
            // Exact dead-end parity pruning!
            if (state_parity(nxt) != goal_par && !can_still_flip(nxt, nwp, nbp)) return;
            int ng = g + 1;
            auto it = visited.find(nxt);
            if (it != visited.end()) {
                if (ng < g_cost[it->second]) {
                    g_cost[it->second] = ng;
                    parent_idx[it->second] = idx;
                    forward_move[it->second] = {fm_from, fm_to};
                    pq.emplace(ng + weight * heuristic(nxt), ng, it->second);
                }
                return;
            }
            int nid = (int)nodes.size();
            nodes.push_back(nxt);
            parent_idx.push_back(idx);
            forward_move.push_back({fm_from, fm_to});
            g_cost.push_back(ng);
            visited[nxt] = nid;
            pq.emplace(ng + weight * heuristic(nxt), ng, nid);
        };

        // Special handling 1: cur has White king e1 in check by a Black knight on job.Z (after undoing Mode 1 cap2!)
        if (job.mode == 1 && cur.turn == 1 && (kattack[4] & bk)) {
            int chk_sq = job.Z;
            int oth = (cur.u1 == chk_sq) ? cur.u2 : cur.u1;
            if ((cur.u1 == chk_sq || cur.u2 == chk_sq) && !(kattack[4] & bit(oth))) {
                for (int from : kjump[chk_sq]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    uint8_t a = from, b = oth;
                    if (a > b) swap(a, b);
                    nxt.u1 = a; nxt.u2 = b;
                    push_prev(nxt, from, chk_sq, false, 0);
                }
            }
            continue;
        }
        // Special handling 2: cur has Black king e8 in check by a White knight on job.y or job.y+8!
        if (cur.turn == 0 && (kattack[60] & wk)) {
            int chk_sq = (cur.v1 < 64 && (kattack[60] & bit(cur.v1))) ? cur.v1 : cur.v2;
            int cnt = (cur.v1 == 64) ? 0 : ((cur.v2 < 64) ? 2 : 1);
            int oth = (cur.v1 == chk_sq) ? cur.v2 : cur.v1;
            if ((chk_sq == job.y || chk_sq == job.y + 8) && (oth == 64 || !(kattack[60] & bit(oth)))) {
                for (int from : kjump[chk_sq]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) {
                        nxt.v1 = from; nxt.v2 = 64;
                    } else {
                        uint8_t a = from, b = oth;
                        if (a > b) swap(a, b);
                        nxt.v1 = a; nxt.v2 = b;
                    }
                    push_prev(nxt, from, chk_sq, false, 0);
                }
            }
            continue;
        }

        // 1. Reverse cap1 (x -> y, Black pawn takes White knight)
        if (mover == 0 && cur.cap1 == 2 && (job.mode != 3 || cur.cap2 == 0) && !(occ & bit(job.x))) {
            State nxt = cur;
            nxt.cap1 = (job.x == job.x_home) ? 0 : 1;
            if (cur.v1 == 64) {
                nxt.v1 = job.y; nxt.v2 = 64;
            } else {
                uint8_t a = cur.v1, b = job.y;
                if (a > b) swap(a, b);
                nxt.v1 = a; nxt.v2 = b;
            }
            push_prev(nxt, job.x, job.y, false, (kattack[60] & bit(job.y)) ? 2 : 0);
        }
        // Alt parity-flipping route when x != x_home: undo quiet push (y+8 -> y), then undo capture (x_home -> y+8)!
        if (mover == 0 && job.x != job.x_home && cur.cap1 == 2 && !(occ & bit(job.y + 8))) {
            State nxt = cur;
            nxt.cap1 = 3;
            push_prev(nxt, job.y + 8, job.y, false, 0);
        }
        if (mover == 0 && job.x != job.x_home && cur.cap1 == 3 && !(occ & bit(job.x_home))) {
            State nxt = cur;
            nxt.cap1 = 0;
            if (cur.v1 == 64) {
                nxt.v1 = job.y + 8; nxt.v2 = 64;
            } else {
                uint8_t a = cur.v1, b = job.y + 8;
                if (a > b) swap(a, b);
                nxt.v1 = a; nxt.v2 = b;
            }
            push_prev(nxt, job.x_home, job.y + 8, false, (kattack[60] & bit(job.y + 8)) ? 3 : 0);
        }
        // Reverse step x_home -> x
        if (mover == 0 && cur.cap1 == 1 && !(occ & bit(job.x_home))) {
            State nxt = cur;
            nxt.cap1 = 0;
            push_prev(nxt, job.x_home, job.x, false, 0);
        }

        // 2. Reverse cap2
        if (job.mode == 0 && mover == 0 && cur.cap2 == 1) {
            // Black knight took Qd1 on d1(3)
            if (cur.u1 == 3 || cur.u2 == 3) {
                int oth = (cur.u1 == 3) ? cur.u2 : cur.u1;
                for (int from : kjump[3]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    nxt.cap2 = 0;
                    uint8_t a = from, b = oth;
                    if (a > b) swap(a, b);
                    nxt.u1 = a; nxt.u2 = b;
                    push_prev(nxt, from, 3, false, 0);
                }
            }
        } else if (job.mode == 1 && mover == 1 && cur.cap2 == 1 && !(occ & bit(job.B))) {
            // White pawn B -> Z took Black knight on Z (may check e1!)
            State nxt = cur;
            nxt.cap2 = 0;
            uint8_t a = cur.u1, b = job.Z;
            if (a > b) swap(a, b);
            nxt.u1 = a; nxt.u2 = b;
            push_prev(nxt, job.B, job.Z, false, (kattack[4] & bit(job.Z)) ? 1 : 0);
        } else if (job.mode == 2 && mover == 0 && cur.cap2 == 1 && !(occ & bit(job.B))) {
            // Black pawn B -> Z took White knight on Z
            State nxt = cur;
            nxt.cap2 = 0;
            if (cur.v1 == 64) {
                nxt.v1 = job.Z; nxt.v2 = 64;
            } else {
                uint8_t a = cur.v1, b = job.Z;
                if (a > b) swap(a, b);
                nxt.v1 = a; nxt.v2 = b;
            }
            push_prev(nxt, job.B, job.Z, false, 0);
        } else if (job.mode == 3 && mover == 0 && cur.cap2 == 1 && !(occ & bit(job.y))) {
            // Chain: Black pawn y -> Z took White knight on Z
            State nxt = cur;
            nxt.cap2 = 0;
            if (cur.v1 == 64) {
                nxt.v1 = job.Z; nxt.v2 = 64;
            } else {
                uint8_t a = cur.v1, b = job.Z;
                if (a > b) swap(a, b);
                nxt.v1 = a; nxt.v2 = b;
            }
            push_prev(nxt, job.y, job.Z, false, 0);
        }

        // 3. Reverse other pawn moves
        for (int i = 0; i < job.npawns; i++) {
            if (job.pawns[i].color != mover) continue;
            int st = cur.p[i];
            if (st == 0) continue;
            const auto& pt = job.pawns[i];
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) {
                    State nxt = cur; nxt.p[i] = 0;
                    push_prev(nxt, pt.home, pt.dst, false, false);
                }
            } else {
                if (st == 2) {
                    if (!(occ & bit(pt.mid))) {
                        State nxt = cur; nxt.p[i] = 1;
                        push_prev(nxt, pt.mid, pt.dst, false, false);
                        if (!(occ & bit(pt.home))) {
                            State nxt2 = cur; nxt2.p[i] = 0;
                            push_prev(nxt2, pt.home, pt.dst, true, false);
                        }
                    }
                } else {
                    if (!(occ & bit(pt.home))) {
                        State nxt = cur; nxt.p[i] = 0;
                        push_prev(nxt, pt.home, pt.mid, false, false);
                    }
                }
            }
        }

        // 4. Reverse parity slider moves
        if (sl && mover == sl->col) {
            if (sl->straight02) {
                // s[0], s[1], s[2] collinear!
                for (int ps : {0, 1, 2}) {
                    if (ps == cur.sl) continue;
                    if (occ & bit(sl->s[ps])) continue;
                    if ((ps == 0 && cur.sl == 2) || (ps == 2 && cur.sl == 0)) {
                        if (occ & bit(sl->s[1])) continue;
                    }
                    State nxt = cur; nxt.sl = ps;
                    push_prev(nxt, sl->s[ps], sl->s[cur.sl], false, false);
                }
            } else {
                // Elbow4: s[0] <-> s[1], and s[1], s[2], s[3] collinear!
                if (cur.sl == 0) {
                    if (!(occ & bit(sl->s[1]))) {
                        State nxt = cur; nxt.sl = 1;
                        push_prev(nxt, sl->s[1], sl->s[0], false, false);
                    }
                } else if (cur.sl == 1) {
                    if (!(occ & bit(sl->s[0]))) { State nxt = cur; nxt.sl = 0; push_prev(nxt, sl->s[0], sl->s[1], false, false); }
                    if (!(occ & bit(sl->s[2]))) { State nxt = cur; nxt.sl = 2; push_prev(nxt, sl->s[2], sl->s[1], false, false); }
                    if (!(occ & bit(sl->s[2])) && !(occ & bit(sl->s[3]))) { State nxt = cur; nxt.sl = 3; push_prev(nxt, sl->s[3], sl->s[1], false, false); }
                } else if (cur.sl == 2) {
                    if (!(occ & bit(sl->s[1]))) { State nxt = cur; nxt.sl = 1; push_prev(nxt, sl->s[1], sl->s[2], false, false); }
                    if (!(occ & bit(sl->s[3]))) { State nxt = cur; nxt.sl = 3; push_prev(nxt, sl->s[3], sl->s[2], false, false); }
                } else if (cur.sl == 3) {
                    if (!(occ & bit(sl->s[2]))) { State nxt = cur; nxt.sl = 2; push_prev(nxt, sl->s[2], sl->s[3], false, false); }
                    if (!(occ & bit(sl->s[1])) && !(occ & bit(sl->s[2]))) { State nxt = cur; nxt.sl = 1; push_prev(nxt, sl->s[1], sl->s[3], false, false); }
                }
            }
        }

        // 5. Reverse unreserved corner rook moves (including 3-cycle {H[j], H[j]^8, H[j]^16}!)
        for (int j = 0; j < 4; j++) {
            int rcol = (j < 2) ? 0 : 1;
            if (rcol != mover) continue;
            if (job.rmask & (1 << j)) continue;
            int h = H[j];
            int s0 = h, s1 = h ^ 1, s2 = h ^ 8, s3 = h ^ 16;
            int cur_sq = cur.r[j];
            if (cur_sq == s0) {
                if (!(occ & bit(s1))) { State nxt = cur; nxt.r[j] = s1; push_prev(nxt, s1, s0, false, false); }
                if (!(occ & bit(s2))) {
                    State nxt = cur; nxt.r[j] = s2; push_prev(nxt, s2, s0, false, false);
                    if (!(occ & bit(s3))) {
                        State nxt2 = cur; nxt2.r[j] = s3; push_prev(nxt2, s3, s0, false, false);
                    }
                }
            } else if (cur_sq == s1) {
                if (!(occ & bit(s0))) { State nxt = cur; nxt.r[j] = s0; push_prev(nxt, s0, s1, false, false); }
            } else if (cur_sq == s2) {
                if (!(occ & bit(s0))) { State nxt = cur; nxt.r[j] = s0; push_prev(nxt, s0, s2, false, false); }
                if (!(occ & bit(s3))) { State nxt = cur; nxt.r[j] = s3; push_prev(nxt, s3, s2, false, false); }
            } else if (cur_sq == s3) {
                if (!(occ & bit(s2))) {
                    State nxt = cur; nxt.r[j] = s2; push_prev(nxt, s2, s3, false, false);
                    if (!(occ & bit(s0))) {
                        State nxt2 = cur; nxt2.r[j] = s0; push_prev(nxt2, s0, s3, false, false);
                    }
                }
            }
        }

        // 6. Reverse knight moves
        if (mover == 0) {
            int cnt = (cur.u2 < 64) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.u1 : cur.u2;
                int oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) {
                        nxt.u1 = from; nxt.u2 = 64;
                    } else {
                        uint8_t a = from, b = oth;
                        if (a > b) swap(a, b);
                        nxt.u1 = a; nxt.u2 = b;
                    }
                    push_prev(nxt, from, to, false, false);
                }
            }
        } else {
            int cnt = (cur.v1 == 64) ? 0 : ((cur.v2 < 64) ? 2 : 1);
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.v1 : cur.v2;
                int oth = (which == 0) ? cur.v2 : cur.v1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) {
                        nxt.v1 = from; nxt.v2 = 64;
                    } else {
                        uint8_t a = from, b = oth;
                        if (a > b) swap(a, b);
                        nxt.v1 = a; nxt.v2 = b;
                    }
                    push_prev(nxt, from, to, false, false);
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
        auto p3 = line.find(" | ", p2 + 3);
        string left = line.substr(0, p1);
        string mid = line.substr(p1 + 3, p2 - (p1 + 3));
        Job job{};
        job.fen = line.substr(p2 + 3, p3 - (p2 + 3));
        job.meta = line.substr(p3 + 3);
        {
            stringstream ss(left);
            int turn, r0, r1, r2, r3, u1, u2, v1, v2;
            ss >> job.id >> job.mode >> job.x_home >> job.x >> job.y >> job.B >> job.Z
               >> job.rmask >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> u2 >> v1 >> v2 >> job.npawns;
            job.start_target.cap1 = 2;
            job.start_target.cap2 = 1;
            job.start_target.turn = turn;
            job.start_target.sl = 0;
            job.start_target.r[0] = r0; job.start_target.r[1] = r1;
            job.start_target.r[2] = r2; job.start_target.r[3] = r3;
            job.start_target.u1 = u1; job.start_target.u2 = u2;
            job.start_target.v1 = v1; job.start_target.v2 = v2;
            for (int i = 0; i < 6; i++) job.start_target.p[i] = 0;
            for (int i = 0; i < job.npawns; i++) {
                ss >> job.pawns[i].color >> job.pawns[i].home >> job.pawns[i].mid >> job.pawns[i].dst;
                job.start_target.p[i] = (job.pawns[i].mid >= 0) ? 2 : 1;
            }
        }
        {
            stringstream ss(mid);
            int nsl;
            ss >> nsl;
            for (int i = 0; i < nsl; i++) {
                SliderSpec sp{};
                ss >> sp.col >> sp.is_queen >> sp.straight02 >> sp.s[0] >> sp.s[1] >> sp.s[2] >> sp.s[3];
                job.sliders.push_back(sp);
            }
        }
        jobs.push_back(job);
    }
    int N = (int)jobs.size();
    cerr << "Loaded " << N << " 2cap jobs. Running on " << omp_get_max_threads() << " threads...\n";

    struct Res { bool ok; vector<pair<int,int>> seq_w; vector<pair<int,int>> seq_b; };
    vector<Res> results(N);
    atomic<int> solved_both{0}, solved_one{0}, solved_zero{0};

    double t0 = omp_get_wtime();
    #pragma omp parallel for schedule(dynamic, 8)
    for (int i = 0; i < N; i++) {
        const auto& job = jobs[i];
        bool ok_s[2] = {false, false};
        vector<pair<int,int>> seq_s[2];
        for (int want = 0; want < 2; want++) {
            // Try nullptr slider first (fast if parity already matches or double push/rook 3-cycle works),
            // then try each candidate slider!
            vector<const SliderSpec*> sl_list;
            sl_list.push_back(nullptr);
            for (const auto& sp : job.sliders) sl_list.push_back(&sp);
            for (auto [w, lim] : vector<pair<int,int>>{{3, 20000}}) {
                if (ok_s[want]) break;
                for (const SliderSpec* sp : sl_list) {
                    auto res = solve_starter(job, want, sp, w, lim);
                    if (res.first) {
                        ok_s[want] = true;
                        seq_s[want] = std::move(res.second);
                        break;
                    }
                }
            }
        }
        if (ok_s[0] && ok_s[1]) {
            results[i] = {true, std::move(seq_s[1]), std::move(seq_s[0])};
            solved_both++;
        } else {
            results[i] = {false, {}, {}};
            if (ok_s[0] || ok_s[1]) solved_one++;
            else solved_zero++;
        }
    }
    double dt = omp_get_wtime() - t0;
    cerr << "Done in " << fixed << setprecision(2) << dt << "s: BOTH=" << solved_both.load()
         << " / " << N << " (ONE_ONLY=" << solved_one.load() << ", ZERO=" << solved_zero.load() << ")\n";

    ofstream out(argv[2]);
    for (int i = 0; i < N; i++) {
        if (results[i].ok) {
            out << jobs[i].id << " | " << jobs[i].fen << " |";
            for (auto [f, t] : results[i].seq_w) out << " " << sq_name(f) << sq_name(t);
            out << " |";
            for (auto [f, t] : results[i].seq_b) out << " " << sq_name(f) << sq_name(t);
            out << "\n";
        }
    }
    int fail = N - solved_both.load();
    if (fail > 0) {
        cerr << "First 30 failed 2cap jobs:\n";
        int shown = 0;
        for (int i = 0; i < N && shown < 30; i++) {
            if (!results[i].ok) {
                cerr << "  id=" << jobs[i].id << " mode=" << jobs[i].mode << " " << jobs[i].meta
                     << " " << sq_name(jobs[i].x) << "x" << sq_name(jobs[i].y)
                     << " B=" << (jobs[i].B>=0?sq_name(jobs[i].B):"-") << " Z=" << sq_name(jobs[i].Z)
                     << " nsl=" << jobs[i].sliders.size() << " " << jobs[i].fen << "\n";
                shown++;
            }
        }
    }
    return 0;
}
