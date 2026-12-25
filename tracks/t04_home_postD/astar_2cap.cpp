#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
using namespace std;
using U = uint64_t;

static inline U bit(int s) { return U(1) << s; }
static int kdist[64][64];
static vector<int> kjump[64];
static U kattack[64];
static const int H[4] = {56, 63, 0, 7}; // a8, h8, a1, h1

void init_tables() {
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
    int color; // 0=Black, 1=White
    int home;
    int mid;   // -1 if single step, else intermediate square
    int dst;
};

struct State {
    uint8_t cap1;      // 0 or 1 (Upper X x Y)
    uint8_t cap2;      // 0 or 1 (Lower B x Z)
    uint8_t turn;      // 0=Black, 1=White
    uint8_t sl;        // 0..3 White parity-cycle slider state
    uint8_t r[4];      // 0=H[j], 1=H[j]^1, 2=H[j]^8
    uint8_t p[6];      // 0=home, 1=mid, 2=dst (or 0,1)
    uint8_t u1, u2;    // sorted Black knights (u2=64 if cap2==1)
    uint8_t v1, v2;    // sorted White knights (v2=64 if cap1==1)

    bool operator==(const State& o) const {
        return cap1 == o.cap1 && cap2 == o.cap2 && turn == o.turn && sl == o.sl &&
               r[0]==o.r[0] && r[1]==o.r[1] && r[2]==o.r[2] && r[3]==o.r[3] &&
               p[0]==o.p[0] && p[1]==o.p[1] && p[2]==o.p[2] && p[3]==o.p[3] && p[4]==o.p[4] && p[5]==o.p[5] &&
               u1==o.u1 && u2==o.u2 && v1==o.v1 && v2==o.v2;
    }
};

struct StateHash {
    size_t operator()(const State& s) const {
        uint64_t h1 = (uint64_t(s.cap1) << 63) | (uint64_t(s.cap2) << 62) |
                      (uint64_t(s.turn) << 61) | (uint64_t(s.sl) << 59) |
                      (uint64_t(s.u1) << 52) | (uint64_t(s.u2) << 45) |
                      (uint64_t(s.v1) << 38) | (uint64_t(s.v2) << 31) |
                      (uint64_t(s.r[0]) << 28) | (uint64_t(s.r[1]) << 25) |
                      (uint64_t(s.r[2]) << 22) | (uint64_t(s.r[3]) << 19);
        uint64_t h2 = 0;
        for (int i = 0; i < 6; i++) h2 = h2 * 3 + s.p[i];
        h1 ^= (h2 * 0x9e3779b97f4a7c15ULL);
        h1 ^= h1 >> 33;
        h1 *= 0xff51afd7ed558ccdULL;
        h1 ^= h1 >> 33;
        return h1;
    }
};

string sq_name(int sq) {
    string s(2, ' ');
    s[0] = 'a' + (sq % 8);
    s[1] = '1' + (sq / 8);
    return s;
}

struct Problem {
    int id;
    int x, y, B, Z, rights_mask;
    int npawns;
    PawnTask pawns[6];
    State start_target;
};

// Solve for a specific desired starting turn `want_turn` (0=Black-first, 1=White-first)
// If require_zero_clk is true, the first backward move (last forward move) MUST be a capture or pawn push!
tuple<bool, vector<pair<int,int>>> solve_one_starter(const Problem& prob, int want_turn, bool require_zero_clk, int weight, int max_expansions) {
    // Slider geometry based on (B, Z):
    // Mode 0 (B=14 g2, Z=21 f3): f1 bishop (5) -> g2 (14) -> h3 (23) -> f1 (5)  [3-cycle, states 0,1,2]
    // Mode 1 (B=12 e2, Z=21 f3): f1 bishop (5) -> e2 (12) -> d3 (19) -> f1 (5)  [3-cycle, states 0,1,2]
    // Mode 2 (B=12 e2, Z=19 d3): d1 queen  (3) -> e2 (12) -> e3 (20) -> e4 (28) [e2-e3-e4 triangle, states 0,1,2,3]
    int sl_mode = (prob.B == 14) ? 0 : (prob.Z == 21 ? 1 : 2);
    int sl_sq[4];
    if (sl_mode == 0) { sl_sq[0]=5; sl_sq[1]=14; sl_sq[2]=23; sl_sq[3]=-1; }
    else if (sl_mode == 1) { sl_sq[0]=5; sl_sq[1]=12; sl_sq[2]=19; sl_sq[3]=-1; }
    else { sl_sq[0]=3; sl_sq[1]=12; sl_sq[2]=20; sl_sq[3]=28; }

    // Fixed base occupancy (kings, queens, bishops EXCEPT sl_sq[0], plus unmoved pawns)
    U base_occ = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);
    base_occ &= ~bit(sl_sq[0]);
    U home_pawns = 0x00ff00000000ff00ULL;
    home_pawns &= ~bit(prob.x);
    home_pawns &= ~bit(prob.B);
    for (int i = 0; i < prob.npawns; i++) home_pawns &= ~bit(prob.pawns[i].home);
    base_occ |= home_pawns;

    auto get_occ = [&](const State& s) -> U {
        U occ = base_occ;
        occ |= bit(sl_sq[s.sl]);
        occ |= bit(s.cap1 ? prob.y : prob.x);
        occ |= bit(s.cap2 ? prob.Z : prob.B);
        for (int j = 0; j < 4; j++) {
            int sq = (s.r[j] == 0) ? H[j] : (s.r[j] == 1 ? (H[j]^1) : (H[j]^8));
            occ |= bit(sq);
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i] == 0) ? prob.pawns[i].home :
                     (prob.pawns[i].mid >= 0 && s.p[i] == 1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            occ |= bit(sq);
        }
        occ |= bit(s.u1) | bit(s.v1);
        if (s.cap2 == 0) occ |= bit(s.u2);
        if (s.cap1 == 0) occ |= bit(s.v2);
        return occ;
    };

    auto edge_pawn_absent = [&](const State& s, int h_sq) -> bool {
        int ep = h_sq ^ 8;
        if (ep == prob.x) return (s.cap1 == 1);
        if (ep == prob.B) return (s.cap2 == 1);
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].home == ep) return (s.p[i] > 0);
        }
        return false;
    };

    auto sq_col = [](int sq) -> int { return ((sq >> 3) ^ (sq & 7)) & 1; };
    // Compute exact parity of light squares of moving pieces + turn at goal (chess.Board() with turn=want_turn)
    auto state_parity = [&](const State& s) -> int {
        int par = s.turn;
        par ^= sq_col(sl_sq[s.sl]);
        par ^= sq_col(s.cap1 ? prob.y : prob.x);
        par ^= sq_col(s.cap2 ? prob.Z : prob.B);
        for (int j = 0; j < 4; j++) {
            int sq = (s.r[j] == 0) ? H[j] : (s.r[j] == 1 ? (H[j]^1) : (H[j]^8));
            par ^= sq_col(sq);
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i] == 0) ? prob.pawns[i].home :
                     (prob.pawns[i].mid >= 0 && s.p[i] == 1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            par ^= sq_col(sq);
        }
        par ^= sq_col(s.u1) ^ sq_col(s.v1);
        if (s.cap2 == 0) par ^= sq_col(s.u2);
        if (s.cap1 == 0) par ^= sq_col(s.v2);
        // Also account for cap1/cap2 count (each capture flips turn without moving a piece's color if pawn diagonal,
        // wait: diagonal pawn keeps color, victim knight disappears -> par changes by 1 ^ sq_col(victim)!
        // Let's keep it exact: every non-parity-flipping quiet move preserves `par`!
        // A capture XxY removes knight on Y and flips turn -> changes `par` by `1 ^ sq_col(Y)`.
        // So `eff_par = par ^ (s.cap1 * (1 ^ sq_col(prob.y))) ^ (s.cap2 * (1 ^ sq_col(prob.Z)))` is INVARIANT
        // under ALL knight moves, 1-sq rook moves, 1-rank pawn pushes, AND BOTH captures!!
        // It ONLY flips on: double pawn push, diagonal bishop/queen move, or 2-sq queen move!
        par ^= (s.cap1 ? (1 ^ sq_col(prob.y)) : 0);
        par ^= (s.cap2 ? (1 ^ sq_col(prob.Z)) : 0);
        return par & 1;
    };

    State goal_st{};
    goal_st.cap1 = 0; goal_st.cap2 = 0; goal_st.turn = want_turn; goal_st.sl = 0;
    goal_st.u1 = 57; goal_st.u2 = 62; goal_st.v1 = 1; goal_st.v2 = 6;
    int goal_par = state_parity(goal_st);

    auto heuristic = [&](const State& s) -> int {
        int par_diff = (state_parity(s) != goal_par) ? 1 : 0;
        bool has_double = false;
        for (int i = 0; i < prob.npawns; i++) if (prob.pawns[i].mid >= 0 && s.p[i] == 2) has_double = true;
        int h = s.cap1 + s.cap2;
        if (par_diff) {
            // Need a parity flip (via slider cycle or double pawn push)!
            h += (s.sl > 0 ? 1 : (has_double ? 1 : 3));
            if (s.cap2 == 0 && !has_double) h += 6;
        } else {
            h += (s.sl > 0 ? 1 : 0);
        }
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) h++;
        for (int i = 0; i < prob.npawns; i++) h += (s.p[i] > 0 ? 1 : 0);
        int du = (s.cap2 == 0)
            ? min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57])
            : min(kdist[s.u1][57] + kdist[prob.Z][62], kdist[s.u1][62] + kdist[prob.Z][57]);
        int dv = (s.cap1 == 0)
            ? min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1])
            : min(kdist[s.v1][1] + kdist[prob.y][6], kdist[s.v1][6] + kdist[prob.y][1]);
        return h + du + dv;
    };

    auto is_goal = [&](const State& s) -> bool {
        if (s.turn != want_turn) return false;
        if (s.cap1 != 0 || s.cap2 != 0 || s.sl != 0) return false;
        if (s.u1 != 57 || s.u2 != 62 || s.v1 != 1 || s.v2 != 6) return false;
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) return false;
        for (int i = 0; i < prob.npawns; i++) if (s.p[i] != 0) return false;
        return true;
    };

    vector<State> nodes;
    vector<int> parent_idx;
    vector<pair<int,int>> forward_move;
    vector<int> g_cost;
    unordered_map<State, int, StateHash> visited;
    visited.reserve(32768);

    using PQItem = tuple<int, int, int>;
    priority_queue<PQItem, vector<PQItem>, greater<PQItem>> pq;

    nodes.push_back(prob.start_target);
    parent_idx.push_back(-1);
    forward_move.push_back({-1, -1});
    g_cost.push_back(0);
    visited[prob.start_target] = 0;
    pq.emplace(weight * heuristic(prob.start_target), 0, 0);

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
        U occ = get_occ(cur);
        int mover = 1 - cur.turn;
        bool only_reset = (require_zero_clk && idx == 0);

        auto push_prev = [&](State nxt, int fm_from, int fm_to) {
            U b_knights = bit(nxt.u1) | (nxt.cap2 == 0 ? bit(nxt.u2) : 0);
            if ((kattack[4] & b_knights) != 0) return;
            U w_knights = bit(nxt.v1) | (nxt.cap1 == 0 ? bit(nxt.v2) : 0);
            if ((kattack[60] & w_knights) != 0) return;
            nxt.turn = mover;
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
            int nid = nodes.size();
            nodes.push_back(nxt);
            parent_idx.push_back(idx);
            forward_move.push_back({fm_from, fm_to});
            g_cost.push_back(ng);
            visited[nxt] = nid;
            pq.emplace(ng + weight * heuristic(nxt), ng, nid);
        };

        // 1. Reverse capture1 X x Y (mover==0 Black, cur.cap1==1, X vacant)
        if (mover == 0 && cur.cap1 == 1 && !(occ & bit(prob.x))) {
            State nxt = cur;
            nxt.cap1 = 0;
            uint8_t a = cur.v1, b = prob.y;
            if (a > b) swap(a, b);
            nxt.v1 = a; nxt.v2 = b;
            push_prev(nxt, prob.x, prob.y);
        }

        // 2. Reverse capture2 B x Z (mover==1 White, cur.cap2==1, B vacant, sl==0!)
        // Note: if B is on Z, and we undo B x Z, the spawned Black knight on Z (d3/f3) ATTACKS e1 (king)!
        // Wait: on the forward move B x Z, Black's knight on Z WAS giving check to e1, and White captured it!
        // That IS LEGAL!! In `nxt` (BEFORE B x Z, White to move!), White's king e1 IS in check by the Black knight on Z,
        // and B x Z legally captures the checker!!
        // So we MUST allow `kattack[4] & bit(prob.Z)` specifically when undoing cap2!
        if (mover == 1 && cur.cap2 == 1 && cur.sl == 0 && !(occ & bit(prob.B))) {
            // Check Black's OTHER knight (cur.u1) doesn't also check e1, and White knights don't check e8!
            U w_knights = bit(cur.v1) | (cur.cap1 == 0 ? bit(cur.v2) : 0);
            if (!(kattack[4] & bit(cur.u1)) && !(kattack[60] & w_knights)) {
                // Only valid if we can immediately undo the checking Black knight move from Z in the NEXT step,
                // Wait: if we allow `nxt` to have e1 in check by Z, then in `nxt` (White to move), the previous move
                // (Black's move!) MUST have moved that Black knight onto Z!
                // Handle that cleanly as a 2-ply macro OR allow check-only-by-Z!
                // Even cleaner: 2-ply macro! Undo BOTH (Black knight z0 -> Z) AND (White B x Z) at once?
                // No, if we undo B x Z into `nxt`, `nxt` is White to move, so the PREVIOUS move was Black's move!
                // Wait: in backward search, from `nxt` (White to move, mover_prev=Black), if e1 IS in check by Z,
                // Black could ONLY have just moved the knight onto Z!
                // Let's handle 2-ply reverse directly: for every vacant z0 in kjump[Z] (not attacking e1!),
                // create intermediate or just allow normal reverse?
                // Wait: if we don't put `nxt` in queue with check, just expand 2 plies atomically? No, we need the move pair!
                // Even simpler: just check in `push_prev` — wait, `cur` is NEVER in check except when `cur` is the
                // intermediate state right after undoing `cap2`! If we simply check BEFORE expanding `cur`:
                // if `cur.turn == 1` and `(kattack[4] & b_knights) != 0`, ONLY reverse moves of the checking Black knight!
                // Let's do that cleanly!
                State nxt = cur;
                nxt.cap2 = 0;
                uint8_t a = cur.u1, b = prob.Z;
                if (a > b) swap(a, b);
                nxt.u1 = a; nxt.u2 = b;
                nxt.turn = 1;
                int ng = g + 1;
                auto it = visited.find(nxt);
                if (it == visited.end() || ng < g_cost[it->second]) {
                    int nid = (it == visited.end()) ? (int)nodes.size() : it->second;
                    if (it == visited.end()) {
                        nodes.push_back(nxt); parent_idx.push_back(idx);
                        forward_move.push_back({prob.B, prob.Z}); g_cost.push_back(ng);
                        visited[nxt] = nid;
                    } else {
                        g_cost[nid] = ng; parent_idx[nid] = idx; forward_move[nid] = {prob.B, prob.Z};
                    }
                    pq.emplace(ng + weight * heuristic(nxt), ng, nid);
                }
            }
        }

        // Check if cur itself has White king e1 in check by a Black knight (only possible right after undoing cap2!)
        U cur_b_knights = bit(cur.u1) | (cur.cap2 == 0 ? bit(cur.u2) : 0);
        if (cur.turn == 1 && (kattack[4] & cur_b_knights)) {
            // mover == 0 (Black) MUST have just moved the checking knight onto prob.Z!
            // Verify only ONE knight checks e1 (namely prob.Z)
            int chk_sq = prob.Z;
            int oth = (cur.u1 == chk_sq) ? cur.u2 : cur.u1;
            if (!(kattack[4] & bit(oth))) {
                for (int from : kjump[chk_sq]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    uint8_t a = from, b = oth;
                    if (a > b) swap(a, b);
                    nxt.u1 = a; nxt.u2 = b;
                    push_prev(nxt, from, chk_sq);
                }
            }
            continue; // Cannot undo any other move when e1 is in check!
        }

        // 3. Reverse pawn moves by `mover`
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].color != mover) continue;
            int st = cur.p[i];
            if (st == 0) continue;
            const auto& pt = prob.pawns[i];
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) {
                    State nxt = cur; nxt.p[i] = 0;
                    push_prev(nxt, pt.home, pt.dst);
                }
            } else {
                if (st == 2) {
                    if (!(occ & bit(pt.mid))) {
                        State nxt = cur; nxt.p[i] = 1;
                        push_prev(nxt, pt.mid, pt.dst);
                        if (!(occ & bit(pt.home))) {
                            State nxt2 = cur; nxt2.p[i] = 0;
                            push_prev(nxt2, pt.home, pt.dst);
                        }
                    }
                } else {
                    if (!(occ & bit(pt.home))) {
                        State nxt = cur; nxt.p[i] = 0;
                        push_prev(nxt, pt.home, pt.mid);
                    }
                }
            }
        }

        if (only_reset) continue; // First backward move must be capture or pawn push for halfmove_clock==0!

        // 4. Reverse White slider parity-cycle moves (mover==1 White, cur.cap2==1 so B is vacated!)
        if (mover == 1 && cur.cap2 == 1) {
            if (sl_mode == 0 || sl_mode == 1) {
                // 3-cycle among sl_sq[0], sl_sq[1], sl_sq[2] (f1, g2, h3 or f1, e2, d3)
                // All 3 are mutually on the same diagonal! Path between 0 and 2 passes through 1!
                for (int prev_sl : {0, 1, 2}) {
                    if (prev_sl == cur.sl) continue;
                    if (occ & bit(sl_sq[prev_sl])) continue;
                    if ((prev_sl == 0 && cur.sl == 2) || (prev_sl == 2 && cur.sl == 0)) {
                        if (occ & bit(sl_sq[1])) continue; // intermediate square must be empty!
                    }
                    State nxt = cur; nxt.sl = prev_sl;
                    push_prev(nxt, sl_sq[prev_sl], sl_sq[cur.sl]);
                }
            } else {
                // Mode 2: d1(0) <-> e2(1), and e2(1), e3(2), e4(3) mutually on e-file!
                if (cur.sl == 0) {
                    if (!(occ & bit(sl_sq[1]))) { State nxt = cur; nxt.sl = 1; push_prev(nxt, sl_sq[1], sl_sq[0]); }
                } else if (cur.sl == 1) {
                    if (!(occ & bit(sl_sq[0]))) { State nxt = cur; nxt.sl = 0; push_prev(nxt, sl_sq[0], sl_sq[1]); }
                    if (!(occ & bit(sl_sq[2]))) { State nxt = cur; nxt.sl = 2; push_prev(nxt, sl_sq[2], sl_sq[1]); }
                    if (!(occ & bit(sl_sq[3])) && !(occ & bit(sl_sq[2]))) { State nxt = cur; nxt.sl = 3; push_prev(nxt, sl_sq[3], sl_sq[1]); }
                } else if (cur.sl == 2) {
                    if (!(occ & bit(sl_sq[1]))) { State nxt = cur; nxt.sl = 1; push_prev(nxt, sl_sq[1], sl_sq[2]); }
                    if (!(occ & bit(sl_sq[3]))) { State nxt = cur; nxt.sl = 3; push_prev(nxt, sl_sq[3], sl_sq[2]); }
                } else if (cur.sl == 3) {
                    if (!(occ & bit(sl_sq[2]))) { State nxt = cur; nxt.sl = 2; push_prev(nxt, sl_sq[2], sl_sq[3]); }
                    if (!(occ & bit(sl_sq[1])) && !(occ & bit(sl_sq[2]))) { State nxt = cur; nxt.sl = 1; push_prev(nxt, sl_sq[1], sl_sq[3]); }
                }
            }
        }

        // 5. Reverse knight moves by `mover`
        if (mover == 0) {
            int cnt = (cur.cap2 == 0) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.u1 : cur.u2;
                int oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cur.cap2 == 1) nxt.u1 = from;
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.u1 = a; nxt.u2 = b; }
                    push_prev(nxt, from, to);
                }
            }
        } else {
            int cnt = (cur.cap1 == 0) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.v1 : cur.v2;
                int oth = (which == 0) ? cur.v2 : cur.v1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cur.cap1 == 1) nxt.v1 = from;
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                    push_prev(nxt, from, to);
                }
            }
        }

        // 6. Reverse rook moves by `mover`
        int r_start = (mover == 0) ? 0 : 2;
        for (int j = r_start; j < r_start + 2; j++) {
            if ((prob.rights_mask >> j) & 1) continue;
            int cur_r = cur.r[j];
            int cur_sq = (cur_r == 0) ? H[j] : (cur_r == 1 ? (H[j]^1) : (H[j]^8));
            if (cur_r == 0) {
                if (!(occ & bit(H[j]^1))) { State nxt = cur; nxt.r[j] = 1; push_prev(nxt, H[j]^1, H[j]); }
                if (!(occ & bit(H[j]^8)) && edge_pawn_absent(cur, H[j])) { State nxt = cur; nxt.r[j] = 2; push_prev(nxt, H[j]^8, H[j]); }
            } else {
                if (!(occ & bit(H[j]))) { State nxt = cur; nxt.r[j] = 0; push_prev(nxt, H[j], cur_sq); }
            }
        }
    }
    return {false, {}};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    init_tables();

    // Input format per line:
    // id x y B Z rights_mask turn r0 r1 r2 r3 u1 v1 npawns [color home mid dst]...
    vector<Problem> probs;
    int id;
    while (cin >> id) {
        Problem p{};
        p.id = id;
        int turn, r0, r1, r2, r3, u1, v1, np;
        cin >> p.x >> p.y >> p.B >> p.Z >> p.rights_mask >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> v1 >> np;
        p.npawns = np;
        assert(np <= 6);
        State s{};
        s.cap1 = 1; s.cap2 = 1; s.turn = turn; s.sl = 0;
        s.r[0] = r0; s.r[1] = r1; s.r[2] = r2; s.r[3] = r3;
        s.u1 = u1; s.u2 = 64; s.v1 = v1; s.v2 = 64;
        for (int i = 0; i < np; i++) {
            cin >> p.pawns[i].color >> p.pawns[i].home >> p.pawns[i].mid >> p.pawns[i].dst;
            s.p[i] = (p.pawns[i].mid >= 0) ? 2 : 1;
        }
        p.start_target = s;
        probs.push_back(p);
    }

    vector<string> outputs(probs.size() * 2);
    int ok0_zero = 0, ok0_any = 0, fail0 = 0;
    int ok1_zero = 0, ok1_any = 0, fail1 = 0;

    #pragma omp parallel for schedule(dynamic, 16) reduction(+:ok0_zero,ok0_any,fail0,ok1_zero,ok1_any,fail1)
    for (int i = 0; i < (int)probs.size(); i++) {
        for (int wt : {0, 1}) {
            auto [ok, seq] = solve_one_starter(probs[i], wt, true, 3, 40000);
            if (!ok) tie(ok, seq) = solve_one_starter(probs[i], wt, true, 2, 120000);
            bool zero_clk = ok;
            if (!ok) {
                tie(ok, seq) = solve_one_starter(probs[i], wt, false, 3, 60000);
                if (!ok) tie(ok, seq) = solve_one_starter(probs[i], wt, false, 2, 200000);
            }
            if (ok) {
                if (wt == 0) { if (zero_clk) ok0_zero++; else ok0_any++; }
                else         { if (zero_clk) ok1_zero++; else ok1_any++; }
                ostringstream os;
                os << probs[i].id << " " << wt << " OK " << (zero_clk ? 0 : 1) << " " << seq.size();
                for (auto [f, t] : seq) os << " " << sq_name(f) << sq_name(t);
                outputs[i * 2 + wt] = os.str();
            } else {
                if (wt == 0) fail0++; else fail1++;
                outputs[i * 2 + wt] = to_string(probs[i].id) + " " + to_string(wt) + " FAIL";
            }
        }
    }

    for (const auto& line : outputs) cout << line << "\n";
    cerr << "Starter 0: zero_clk=" << ok0_zero << " nonzero_clk=" << ok0_any << " fail=" << fail0 << "\n";
    cerr << "Starter 1: zero_clk=" << ok1_zero << " nonzero_clk=" << ok1_any << " fail=" << fail1 << "\n";
    return 0;
}
