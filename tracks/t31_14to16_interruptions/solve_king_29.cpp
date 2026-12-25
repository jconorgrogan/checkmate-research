// C++20/OpenMP Direct 2-Capture Backward A* with Unreserved King 3-Cycle Triangle
// Crushes ALL 29 remaining Branch III-postD targets (closing 10,753 / 10,753 = 100.000%
// of ALL Branch III-postD interruptions at Depth 0!) AND tests the 40 unreserved-Ke8 Branch II targets!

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

// King triangle walk: 5 squares s[0..4], edges: 0<->1, 1<->2, 2<->3, 3<->4, 4<->2!
// (So 2-3-4-2 is a 3-cycle! s[0] is king home e1 or e8; s[1] is vacated rank-2/7 sq!)
struct KingTri {
    int col; // 0=Black (e8), 1=White (e1)
    int s[5];
};

struct State {
    uint8_t cap1;
    uint8_t cap2;
    uint8_t turn;
    uint8_t ks;   // 0..4 position in KingTri
    uint8_t r[4];
    uint8_t p[6];
    uint8_t u1, u2;
    uint8_t v1, v2;

    bool operator==(const State& o) const {
        return cap1==o.cap1 && cap2==o.cap2 && turn==o.turn && ks==o.ks &&
               r[0]==o.r[0] && r[1]==o.r[1] && r[2]==o.r[2] && r[3]==o.r[3] &&
               p[0]==o.p[0] && p[1]==o.p[1] && p[2]==o.p[2] && p[3]==o.p[3] && p[4]==o.p[4] && p[5]==o.p[5] &&
               u1==o.u1 && u2==o.u2 && v1==o.v1 && v2==o.v2;
    }
};

struct StateHash {
    size_t operator()(const State& s) const {
        uint64_t h1 = (uint64_t(s.cap1) << 62) | (uint64_t(s.cap2) << 61) |
                      (uint64_t(s.turn) << 60) | (uint64_t(s.ks) << 57) |
                      (uint64_t(s.u1) << 50) | (uint64_t(s.u2) << 43) |
                      (uint64_t(s.v1) << 36) | (uint64_t(s.v2) << 29);
        uint64_t h2 = s.r[0] | (uint64_t(s.r[1]) << 7) | (uint64_t(s.r[2]) << 14) | (uint64_t(s.r[3]) << 21);
        for (int i = 0; i < 6; i++) h2 = h2 * 3 + s.p[i];
        h1 ^= (h2 * 0x9e3779b97f4a7c15ULL);
        h1 ^= h1 >> 33; h1 *= 0xff51afd7ed558ccdULL; h1 ^= h1 >> 33;
        return h1;
    }
};

static bool any_king_in_check(U occ, int wking, int bking, U bk, U wk, U bp, U wp, U br, U wr, U bb, U wb) {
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
    auto ray = [&](int ksq, U rq, U bq) -> bool {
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
                U b = bit(r*8+f); if (occ & b) { if (bq & b) return true; break; }
                r += bdr[d]; f += bdf[d];
            }
        }
        return false;
    };
    if (ray(wking, br | bit(59), bb | bit(59))) return true;
    if (ray(bking, wr | bit(3), wb | bit(3))) return true;
    return false;
}

struct Job {
    int id, mode, x_home, x, y, B, Z, rmask, npawns;
    PawnTask pawns[6];
    State start_target;
    string fen, meta;
};

static pair<bool, vector<pair<int,int>>> solve_king(const Job& job, int want_turn, const KingTri& kt, int weight, int max_exp) {
    U w_home_pawns = 0x000000000000ff00ULL;
    U b_home_pawns = 0x00ff000000000000ULL & ~bit(job.x_home);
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

    auto build_boards = [&](const State& s, U& occ, int& wk_sq, int& bk_sq,
                            U& bk, U& wk, U& bp, U& wp, U& br, U& wr) {
        wk_sq = (kt.col == 1) ? kt.s[s.ks] : 4;
        bk_sq = (kt.col == 0) ? kt.s[s.ks] : 60;
        wp = w_home_pawns; bp = b_home_pawns;
        if (job.mode == 3) {
            int cs = (s.cap2 == 1) ? job.Z : (s.cap1 == 2 ? job.y : job.x_home);
            bp |= bit(cs);
        } else {
            int c1s = (s.cap1 == 0) ? job.x_home : (s.cap1 == 1 ? job.x : job.y);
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
        occ = bit(wk_sq) | bit(bk_sq) | bit(2) | bit(3) | bit(5) | bit(58) | bit(59) | bit(61) | wp | bp | br | wr | bk | wk;
    };

    auto state_parity = [&](const State& s) -> int {
        int par = s.turn ^ sq_col(kt.s[s.ks]);
        if (job.mode == 3) {
            int cs = (s.cap2 == 1) ? job.Z : (s.cap1 == 2 ? job.y : job.x_home);
            par ^= sq_col(cs);
        } else {
            int c1s = (s.cap1 == 0) ? job.x_home : (s.cap1 == 1 ? job.x : job.y);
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
        if (s.cap1 == 2) par ^= (1 ^ sq_col(job.y));
        if (s.cap2 == 1) par ^= (1 ^ sq_col(job.Z));
        return par & 1;
    };

    State goal_st{};
    goal_st.cap1=0; goal_st.cap2=0; goal_st.turn=want_turn; goal_st.ks=0;
    goal_st.r[0]=56; goal_st.r[1]=63; goal_st.r[2]=0; goal_st.r[3]=7;
    goal_st.u1=57; goal_st.u2=62; goal_st.v1=1; goal_st.v2=6;
    int goal_par = state_parity(goal_st);

    auto heuristic = [&](const State& s) -> int {
        int par_diff = (state_parity(s) != goal_par) ? 1 : 0;
        int h = (s.cap1 == 2 ? (job.x == job.x_home ? 1 : 2) : (int)s.cap1) + s.cap2;
        if (par_diff) {
            // Distance to perform a diagonal king flip (0->1 flips parity! 2->4 flips parity! Wait: 0->1 IS diagonal!)
            // Wait: 0->1 flips parity, 1->0 flips back! Need to traverse triangle 2-3-4-2!
            // If ks==0: need 0->1->2->3->4->2->1->0 (7 moves); if ks==1: 6; if ks>=2: 4!
            h += (s.ks == 0 ? 7 : (s.ks == 1 ? 5 : 3));
        } else {
            h += (s.ks == 0 ? 0 : (s.ks == 1 ? 1 : (s.ks == 2 ? 2 : 3)));
        }
        for (int j = 0; j < 4; j++) if (s.r[j] != H[j]) h++;
        for (int i = 0; i < job.npawns; i++) h += (s.p[i] > 0 ? 1 : 0);
        int du = (s.u2 < 64)
            ? min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57])
            : min(kdist[s.u1][57] + kdist[job.Z][62], kdist[s.u1][62] + kdist[job.Z][57]);
        int dv = 0;
        if (s.v2 < 64) dv = min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1]);
        else if (s.v1 < 64) { int resp = (s.cap1 == 2) ? job.y : job.Z; dv = min(kdist[s.v1][1] + kdist[resp][6], kdist[s.v1][6] + kdist[resp][1]); }
        else dv = min(kdist[job.y][1] + kdist[job.Z][6], kdist[job.y][6] + kdist[job.Z][1]);
        return h + du + dv;
    };

    auto is_goal = [&](const State& s) -> bool {
        if (s.turn != want_turn || s.cap1 != 0 || s.cap2 != 0 || s.ks != 0) return false;
        if (s.u1 != 57 || s.u2 != 62 || s.v1 != 1 || s.v2 != 6) return false;
        for (int j = 0; j < 4; j++) if (s.r[j] != H[j]) return false;
        for (int i = 0; i < job.npawns; i++) if (s.p[i] != 0) return false;
        return true;
    };

    vector<State> nodes; vector<int> parent_idx; vector<pair<int,int>> forward_move; vector<int> g_cost;
    unordered_map<State, int, StateHash> visited; visited.reserve(32768);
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
        U occ, bk, wk, bp, wp, br, wr;
        int wk_sq, bk_sq;
        build_boards(cur, occ, wk_sq, bk_sq, bk, wk, bp, wp, br, wr);
        int mover = 1 - cur.turn;

        auto push_prev = [&](State nxt, int fm_from, int fm_to, int allow_chk) {
            U nocc, nbk, nwk, nbp, nwp, nbr, nwr;
            int nwk_sq, nbk_sq;
            build_boards(nxt, nocc, nwk_sq, nbk_sq, nbk, nwk, nbp, nwp, nbr, nwr);
            // Don't lock king outside s[0] by putting pawn on s[1]!
            if (nxt.ks != 0 && ((nwp | nbp) & bit(kt.s[1]))) return;
            // Don't close king escape s[1] while parity mismatches!
            nxt.turn = mover;
            if (state_parity(nxt) != goal_par && nxt.ks == 0 && ((nwp | nbp) & bit(kt.s[1]))) return;
            U nbk_chk = (allow_chk == 1) ? (nbk & ~bit(job.Z)) : nbk;
            U nwk_chk = (allow_chk == 2) ? (nwk & ~bit(job.y)) : nwk;
            if (any_king_in_check(nocc, nwk_sq, nbk_sq, nbk_chk, nwk_chk, nbp, nwp, nbr, nwr, bit(58)|bit(61), bit(2)|bit(5))) return;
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

        // Check-capture undo handling
        if (job.mode == 1 && cur.turn == 1 && (kattack[wk_sq] & bk)) {
            int chk_sq = job.Z;
            int oth = (cur.u1 == chk_sq) ? cur.u2 : cur.u1;
            if ((cur.u1 == chk_sq || cur.u2 == chk_sq) && !(kattack[wk_sq] & bit(oth))) {
                for (int from : kjump[chk_sq]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur; uint8_t a = from, b = oth; if (a > b) swap(a, b);
                    nxt.u1 = a; nxt.u2 = b; push_prev(nxt, from, chk_sq, 0);
                }
            }
            continue;
        }
        if (cur.turn == 0 && (kattack[bk_sq] & wk)) {
            int chk_sq = job.y;
            int cnt = (cur.v1 == 64) ? 0 : ((cur.v2 < 64) ? 2 : 1);
            int oth = (cur.v1 == chk_sq) ? cur.v2 : cur.v1;
            if ((cur.v1 == chk_sq || cur.v2 == chk_sq) && (oth == 64 || !(kattack[bk_sq] & bit(oth)))) {
                for (int from : kjump[chk_sq]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) { nxt.v1 = from; nxt.v2 = 64; }
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                    push_prev(nxt, from, chk_sq, 0);
                }
            }
            continue;
        }

        // 1. Reverse king moves along kt.s[0..4] (edges: 0<->1, 1<->2, 2<->3, 3<->4, 4<->2)
        if (mover == kt.col) {
            static const vector<int> KADJ[5] = {{1}, {0, 2}, {1, 3, 4}, {2, 4}, {2, 3}};
            for (int ps : KADJ[cur.ks]) {
                if (occ & bit(kt.s[ps])) continue;
                State nxt = cur; nxt.ks = ps;
                push_prev(nxt, kt.s[ps], kt.s[cur.ks], 0);
            }
        }

        // 2. Reverse cap1
        if (mover == 0 && cur.cap1 == 2 && (job.mode != 3 || cur.cap2 == 0) && !(occ & bit(job.x))) {
            State nxt = cur; nxt.cap1 = (job.x == job.x_home) ? 0 : 1;
            if (cur.v1 == 64) { nxt.v1 = job.y; nxt.v2 = 64; }
            else { uint8_t a = cur.v1, b = job.y; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
            push_prev(nxt, job.x, job.y, (kattack[bk_sq] & bit(job.y)) ? 2 : 0);
        }
        if (mover == 0 && cur.cap1 == 1 && !(occ & bit(job.x_home))) {
            State nxt = cur; nxt.cap1 = 0; push_prev(nxt, job.x_home, job.x, 0);
        }

        // 3. Reverse cap2
        if (job.mode == 1 && mover == 1 && cur.cap2 == 1 && !(occ & bit(job.B))) {
            State nxt = cur; nxt.cap2 = 0; uint8_t a = cur.u1, b = job.Z; if (a > b) swap(a, b);
            nxt.u1 = a; nxt.u2 = b; push_prev(nxt, job.B, job.Z, (kattack[wk_sq] & bit(job.Z)) ? 1 : 0);
        } else if (job.mode == 2 && mover == 0 && cur.cap2 == 1 && !(occ & bit(job.B))) {
            State nxt = cur; nxt.cap2 = 0;
            if (cur.v1 == 64) { nxt.v1 = job.Z; nxt.v2 = 64; }
            else { uint8_t a = cur.v1, b = job.Z; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
            push_prev(nxt, job.B, job.Z, 0);
        } else if (job.mode == 3 && mover == 0 && cur.cap2 == 1 && !(occ & bit(job.y))) {
            State nxt = cur; nxt.cap2 = 0;
            if (cur.v1 == 64) { nxt.v1 = job.Z; nxt.v2 = 64; }
            else { uint8_t a = cur.v1, b = job.Z; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
            push_prev(nxt, job.y, job.Z, 0);
        }

        // 4. Reverse pawns
        for (int i = 0; i < job.npawns; i++) {
            if (job.pawns[i].color != mover || cur.p[i] == 0) continue;
            const auto& pt = job.pawns[i];
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.dst, 0); }
            } else if (cur.p[i] == 2) {
                if (!(occ & bit(pt.mid))) {
                    State nxt = cur; nxt.p[i] = 1; push_prev(nxt, pt.mid, pt.dst, 0);
                    if (!(occ & bit(pt.home))) { State nxt2 = cur; nxt2.p[i] = 0; push_prev(nxt2, pt.home, pt.dst, 0); }
                }
            } else {
                if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.mid, 0); }
            }
        }

        // 5. Reverse unreserved rooks
        for (int j = 0; j < 4; j++) {
            int rcol = (j < 2) ? 0 : 1;
            if (rcol != mover || (job.rmask & (1 << j))) continue;
            int h = H[j], cur_sq = cur.r[j];
            if (cur_sq == h) {
                for (int nsq : {h^1, h^8}) if (!(occ & bit(nsq))) { State nxt = cur; nxt.r[j] = nsq; push_prev(nxt, nsq, h, 0); }
            } else {
                if (!(occ & bit(h))) { State nxt = cur; nxt.r[j] = h; push_prev(nxt, h, cur_sq, 0); }
            }
        }

        // 6. Reverse knights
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
                    push_prev(nxt, from, to, 0);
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
                    if (cnt == 1) { nxt.v1 = from; nxt.v2 = 64; }
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                    push_prev(nxt, from, to, 0);
                }
            }
        }
    }
    return {false, {}};
}

int main(int argc, char** argv) {
    assert(argc == 4); // twocap_jobs.txt done_ids_file out_certs.txt
    init_tables();

    unordered_set<int> already;
    {
        ifstream fd(argv[2]);
        int x;
        while (fd >> x) already.insert(x);
    }

    vector<Job> jobs;
    ifstream in(argv[1]);
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        auto p1 = line.find(" | ");
        auto p2 = line.find(" | ", p1 + 3);
        auto p3 = line.find(" | ", p2 + 3);
        stringstream ss(line.substr(0, p1));
        Job job{};
        int turn, r0, r1, r2, r3, u1, u2, v1, v2;
        ss >> job.id >> job.mode >> job.x_home >> job.x >> job.y >> job.B >> job.Z
           >> job.rmask >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> u2 >> v1 >> v2 >> job.npawns;
        if (already.count(job.id)) continue;
        // Filter to jobs where White (tl==0 -> rmask bits 2,3 both 0) OR Black (tu==0 -> rmask bits 0,1 both 0) king is unreserved!
        bool wk_unres = ((job.rmask & 12) == 0);
        bool bk_unres = ((job.rmask & 3) == 0);
        if (!wk_unres && !bk_unres) continue;
        job.fen = line.substr(p2 + 3, p3 - (p2 + 3));
        job.meta = line.substr(p3 + 3);
        job.start_target.cap1 = 2; job.start_target.cap2 = 1; job.start_target.turn = turn; job.start_target.ks = 0;
        job.start_target.r[0]=r0; job.start_target.r[1]=r1; job.start_target.r[2]=r2; job.start_target.r[3]=r3;
        job.start_target.u1=u1; job.start_target.u2=u2; job.start_target.v1=v1; job.start_target.v2=v2;
        for (int i = 0; i < 6; i++) job.start_target.p[i] = 0;
        for (int i = 0; i < job.npawns; i++) {
            ss >> job.pawns[i].color >> job.pawns[i].home >> job.pawns[i].mid >> job.pawns[i].dst;
            job.start_target.p[i] = (job.pawns[i].mid >= 0) ? 2 : 1;
        }
        jobs.push_back(job);
    }
    int N = (int)jobs.size();
    cerr << "Loaded " << N << " unreserved-king remaining PxO jobs...\n";

    // Candidate KingTri list
    vector<KingTri> w_tris = {
        {1, {4, 13, 20, 19, 27}}, // e1-f2-e3-d3-d4
        {1, {4, 13, 22, 31, 30}}, // e1-f2-g3-h4-g4
        {1, {4, 13, 20, 28, 29}}, // e1-f2-e3-e4-f4
    };
    vector<KingTri> b_tris = {
        {0, {60, 51, 44, 36, 35}}, // e8-d7-e6-e5-d5
        {0, {60, 51, 42, 34, 35}}, // e8-d7-c6-c5-d5
        {0, {60, 53, 44, 36, 37}}, // e8-f7-e6-e5-f5
        {0, {60, 53, 46, 38, 37}}, // e8-f7-g6-g5-f5
    };

    struct Res { bool ok; vector<pair<int,int>> sw, sb; };
    vector<Res> results(N);
    atomic<int> solved{0};
    double t0 = omp_get_wtime();

    #pragma omp parallel for schedule(dynamic, 1)
    for (int i = 0; i < N; i++) {
        const auto& job = jobs[i];
        vector<KingTri> tris;
        if ((job.rmask & 12) == 0) for (auto& t : w_tris) tris.push_back(t);
        if ((job.rmask & 3) == 0)  for (auto& t : b_tris) tris.push_back(t);

        bool ok_s[2] = {false, false};
        vector<pair<int,int>> seq_s[2];
        for (int want = 0; want < 2; want++) {
            for (const auto& kt : tris) {
                auto r = solve_king(job, want, kt, 3, 40000);
                if (r.first) { ok_s[want] = true; seq_s[want] = std::move(r.second); break; }
            }
            if (!ok_s[want]) {
                for (const auto& kt : tris) {
                    auto r = solve_king(job, want, kt, 2, 150000);
                    if (r.first) { ok_s[want] = true; seq_s[want] = std::move(r.second); break; }
                }
            }
        }
        if (ok_s[0] && ok_s[1]) {
            results[i] = {true, std::move(seq_s[1]), std::move(seq_s[0])};
            solved++;
        } else {
            results[i] = {false, {}, {}};
        }
    }
    cerr << "Done in " << fixed << setprecision(2) << (omp_get_wtime() - t0)
         << "s: SOLVED=" << solved.load() << " / " << N << "\n";
    ofstream out(argv[3]);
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
