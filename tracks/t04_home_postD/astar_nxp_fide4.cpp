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
        queue<int> q; q.push(s);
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

// Direct N x P zero-clock solver from chess.Board() (NO remove pre-deletion!)
// Supports:
//  - cap1 = Upper X x Y (Black pawn takes White knight)
//  - cap2 = Knight takes Pawn on `cap2_dst` (victim pawn started at `z_home`, moved to `cap2_dst` with optional `z_mid`)
//  - Double-pawn parity flips (1-ply vs 2-ply)
//  - Rook 3-cycles on unreserved edges: H <-> H^8 <-> H^16 (state 0=H, 1=H^1, 2=H^8, 3=H^16)
//  - One optional 3-cycle slider (bishop/queen) unlocked by a vacated pawn!
struct SliderSpec {
    int color;   // 0 or 1
    int sq[4];   // active==1: 3-cycle sq[0..2]; active==2: 5-cycle sq[0]<->sq[1] + triangle sq[1..3]!
    int active;  // 0 if none
};

struct State {
    uint8_t cap1;     // 0 or 1 (X x Y)
    uint8_t cap2;     // 0 or 1 (N x P on cap2_dst)
    uint8_t zst;      // when cap2==0: victim pawn state 0=z_home, 1=z_mid (if >=0), 2=cap2_dst (or 1 if z_mid<0 and dst!=z_home, 0 if dst==z_home)
    uint8_t turn;     // 0=Black, 1=White
    uint8_t sl;       // 0, 1, 2 for optional 3-cycle slider
    uint8_t r[4];     // 0=H[j], 1=H[j]^1, 2=H[j]^8, 3=H[j]^16
    uint8_t p[6];     // straight pawn pushes
    uint8_t u1, u2;   // Black knights (sorted)
    uint8_t v1, v2;   // White knights (sorted; v2=64 if cap1==1)

    bool operator==(const State& o) const {
        return cap1==o.cap1 && cap2==o.cap2 && zst==o.zst && turn==o.turn && sl==o.sl &&
               r[0]==o.r[0] && r[1]==o.r[1] && r[2]==o.r[2] && r[3]==o.r[3] &&
               p[0]==o.p[0] && p[1]==o.p[1] && p[2]==o.p[2] && p[3]==o.p[3] && p[4]==o.p[4] && p[5]==o.p[5] &&
               u1==o.u1 && u2==o.u2 && v1==o.v1 && v2==o.v2;
    }
};

struct StateHash {
    size_t operator()(const State& s) const {
        uint64_t h1 = (uint64_t(s.cap1) << 63) | (uint64_t(s.cap2) << 62) |
                      (uint64_t(s.turn) << 61) | (uint64_t(s.zst) << 59) |
                      (uint64_t(s.sl) << 57) | (uint64_t(s.u1) << 50) |
                      (uint64_t(s.u2) << 43) | (uint64_t(s.v1) << 36) |
                      (uint64_t(s.v2) << 29) | (uint64_t(s.r[0]) << 27) |
                      (uint64_t(s.r[1]) << 25) | (uint64_t(s.r[2]) << 23) |
                      (uint64_t(s.r[3]) << 21);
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
    string s(2, ' '); s[0] = 'a' + (sq % 8); s[1] = '1' + (sq / 8); return s;
}

struct Problem {
    int id;
    int cap2_mover; // 0=Black knight took White pawn, 1=White knight took Black pawn
    int z_home, z_mid, cap2_dst; // victim pawn trajectory
    int x, y, rights_mask;
    int npawns;
    PawnTask pawns[6];
    SliderSpec sl_spec;
    State start_target;
};

static inline int sq_col(int sq) { return ((sq >> 3) ^ (sq & 7)) & 1; }

tuple<bool, vector<pair<int,int>>> solve_one(const Problem& prob, int want_turn, int weight, int max_exp) {
    U base_occ = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);
    if (prob.sl_spec.active) base_occ &= ~bit(prob.sl_spec.sq[0]);
    U home_pawns = 0x00ff00000000ff00ULL;
    home_pawns &= ~bit(prob.z_home);
    home_pawns &= ~bit(prob.x);
    for (int i = 0; i < prob.npawns; i++) home_pawns &= ~bit(prob.pawns[i].home);
    base_occ |= home_pawns;

    int z_max_st = (prob.cap2_dst == prob.z_home) ? 0 : (prob.z_mid >= 0 ? 2 : 1);
    auto z_sq_of = [&](int zst) -> int {
        if (zst == 0) return prob.z_home;
        if (prob.z_mid >= 0 && zst == 1) return prob.z_mid;
        return prob.cap2_dst;
    };

    auto get_occ = [&](const State& s) -> U {
        U occ = base_occ;
        if (prob.sl_spec.active) occ |= bit(prob.sl_spec.sq[s.sl]);
        occ |= bit(s.cap1 ? prob.y : prob.x);
        if (s.cap2 == 0) occ |= bit(z_sq_of(s.zst));
        for (int j = 0; j < 4; j++) {
            int sq = (s.r[j]==0) ? H[j] : (s.r[j]==1 ? (H[j]^1) : (s.r[j]==2 ? (H[j]^8) : (H[j]^16)));
            occ |= bit(sq);
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i] == 0) ? prob.pawns[i].home :
                     (prob.pawns[i].mid >= 0 && s.p[i] == 1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            occ |= bit(sq);
        }
        occ |= bit(s.u1) | bit(s.u2) | bit(s.v1);
        if (s.cap1 == 0) occ |= bit(s.v2);
        return occ;
    };

    auto state_parity = [&](const State& s) -> int {
        int par = s.turn;
        if (prob.sl_spec.active) par ^= sq_col(prob.sl_spec.sq[s.sl]);
        par ^= sq_col(s.cap1 ? prob.y : prob.x);
        if (s.cap2 == 0) par ^= sq_col(z_sq_of(s.zst));
        for (int j = 0; j < 4; j++) {
            int sq = (s.r[j]==0) ? H[j] : (s.r[j]==1 ? (H[j]^1) : (s.r[j]==2 ? (H[j]^8) : (H[j]^16)));
            par ^= sq_col(sq);
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i] == 0) ? prob.pawns[i].home :
                     (prob.pawns[i].mid >= 0 && s.p[i] == 1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            par ^= sq_col(sq);
        }
        par ^= sq_col(s.u1) ^ sq_col(s.u2) ^ sq_col(s.v1);
        if (s.cap1 == 0) par ^= sq_col(s.v2);
        // cap1 (XxY) removes knight on Y and flips turn -> changes par by 1 ^ sq_col(Y)
        par ^= (s.cap1 ? (1 ^ sq_col(prob.y)) : 0);
        // cap2 (N x P on cap2_dst): knight changes color (1), pawn on cap2_dst disappears (sq_col(cap2_dst)), turn flips (1)
        // -> net change = 1 ^ 1 ^ sq_col(cap2_dst) = sq_col(cap2_dst)!
        par ^= (s.cap2 ? sq_col(prob.cap2_dst) : 0);
        return par & 1;
    };

    State goal_st{};
    goal_st.cap1 = 0; goal_st.cap2 = 0; goal_st.zst = 0; goal_st.turn = want_turn; goal_st.sl = 0;
    goal_st.u1 = 57; goal_st.u2 = 62; goal_st.v1 = 1; goal_st.v2 = 6;
    int goal_par = state_parity(goal_st);

    auto heuristic = [&](const State& s) -> int {
        int par_diff = (state_parity(s) != goal_par) ? 1 : 0;
        bool has_dbl = (s.cap2 == 0 && prob.z_mid >= 0 && s.zst == 2);
        for (int i = 0; i < prob.npawns; i++) if (prob.pawns[i].mid >= 0 && s.p[i] == 2) has_dbl = true;
        int h = s.cap1 + s.cap2 + (s.cap2 == 0 && s.zst > 0 ? 1 : 0);
        if (par_diff) {
            bool sl_blocked = false;
            if (prob.sl_spec.active > 0) {
                for (int i = 0; i < prob.npawns; i++)
                    if (prob.pawns[i].home == prob.sl_spec.sq[1] && s.p[i] == 0) sl_blocked = true;
            }
            h += (s.sl > 0 ? 1 : (has_dbl ? 1 : (sl_blocked ? 10 : 3)));
        } else {
            h += (s.sl > 0 ? 1 : 0);
        }
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) h++;
        for (int i = 0; i < prob.npawns; i++) h += (s.p[i] > 0 ? 1 : 0);
        int du = min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57]);
        int dv = (s.cap1 == 0)
            ? min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1])
            : min(kdist[s.v1][1] + kdist[prob.y][6], kdist[s.v1][6] + kdist[prob.y][1]);
        return h + du + dv;
    };

    auto is_goal = [&](const State& s) -> bool {
        if (s.turn != want_turn || s.cap1 || s.cap2 || s.zst || s.sl) return false;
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
    while (!pq.empty() && expansions < max_exp) {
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
        bool only_cap2 = (idx == 0); // MUST undo N x P on step 0 -> guarantees halfmove_clock == 0!

        auto push_prev = [&](State nxt, int fm_from, int fm_to) {
            if ((kattack[4] & (bit(nxt.u1) | bit(nxt.u2))) != 0) return;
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
            nodes.push_back(nxt); parent_idx.push_back(idx);
            forward_move.push_back({fm_from, fm_to}); g_cost.push_back(ng);
            visited[nxt] = nid;
            pq.emplace(ng + weight * heuristic(nxt), ng, nid);
        };

        // 0. Reverse cap2 (N x P on cap2_dst, by cap2_mover)
        if (cur.cap2 == 1 && mover == prob.cap2_mover) {
            if (mover == 0) {
                for (int which : {0, 1}) {
                    int to = (which == 0) ? cur.u1 : cur.u2;
                    if (to != prob.cap2_dst) continue;
                    int oth = (which == 0) ? cur.u2 : cur.u1;
                    for (int from : kjump[to]) {
                        if (occ & bit(from)) continue;
                        State nxt = cur;
                        nxt.cap2 = 0; nxt.zst = z_max_st;
                        uint8_t a = from, b = oth; if (a > b) swap(a, b);
                        nxt.u1 = a; nxt.u2 = b;
                        push_prev(nxt, from, to);
                    }
                }
            } else {
                int cnt = (cur.cap1 == 0) ? 2 : 1;
                for (int which = 0; which < cnt; which++) {
                    int to = (which == 0) ? cur.v1 : cur.v2;
                    if (to != prob.cap2_dst) continue;
                    int oth = (which == 0) ? cur.v2 : cur.v1;
                    for (int from : kjump[to]) {
                        if (occ & bit(from)) continue;
                        State nxt = cur;
                        nxt.cap2 = 0; nxt.zst = z_max_st;
                        if (cur.cap1 == 1) nxt.v1 = from;
                        else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                        push_prev(nxt, from, to);
                    }
                }
            }
        }

        if (only_cap2) continue;

        // 1. Reverse cap1 (X x Y, mover==0)
        if (mover == 0 && cur.cap1 == 1 && !(occ & bit(prob.x))) {
            State nxt = cur; nxt.cap1 = 0;
            uint8_t a = cur.v1, b = prob.y; if (a > b) swap(a, b);
            nxt.v1 = a; nxt.v2 = b;
            push_prev(nxt, prob.x, prob.y);
        }

        // 2. Reverse victim pawn push (when cap2 == 0, mover == 1 - cap2_mover)
        if (cur.cap2 == 0 && mover == (1 - prob.cap2_mover) && cur.zst > 0) {
            if (prob.z_mid < 0) {
                if (!(occ & bit(prob.z_home))) {
                    State nxt = cur; nxt.zst = 0;
                    push_prev(nxt, prob.z_home, prob.cap2_dst);
                }
            } else {
                if (cur.zst == 2) {
                    if (!(occ & bit(prob.z_mid))) {
                        State nxt = cur; nxt.zst = 1;
                        push_prev(nxt, prob.z_mid, prob.cap2_dst);
                        if (!(occ & bit(prob.z_home))) {
                            State nxt2 = cur; nxt2.zst = 0;
                            push_prev(nxt2, prob.z_home, prob.cap2_dst);
                        }
                    }
                } else {
                    if (!(occ & bit(prob.z_home))) {
                        State nxt = cur; nxt.zst = 0;
                        push_prev(nxt, prob.z_home, prob.z_mid);
                    }
                }
            }
        }

        // 3. Reverse other pawn pushes
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].color != mover) continue;
            int st = cur.p[i]; if (st == 0) continue;
            const auto& pt = prob.pawns[i];
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.dst); }
            } else {
                if (st == 2) {
                    if (!(occ & bit(pt.mid))) {
                        State nxt = cur; nxt.p[i] = 1; push_prev(nxt, pt.mid, pt.dst);
                        if (!(occ & bit(pt.home))) { State nxt2 = cur; nxt2.p[i] = 0; push_prev(nxt2, pt.home, pt.dst); }
                    }
                } else {
                    if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.mid); }
                }
            }
        }

        // 4. Reverse optional 3-cycle / 5-cycle slider
        if (prob.sl_spec.active == 1 && mover == prob.sl_spec.color) {
            for (int prev_sl : {0, 1, 2}) {
                if (prev_sl == cur.sl) continue;
                if (occ & bit(prob.sl_spec.sq[prev_sl])) continue;
                if ((prev_sl == 0 && cur.sl == 2) || (prev_sl == 2 && cur.sl == 0)) {
                    if (occ & bit(prob.sl_spec.sq[1])) continue;
                }
                State nxt = cur; nxt.sl = prev_sl;
                push_prev(nxt, prob.sl_spec.sq[prev_sl], prob.sl_spec.sq[cur.sl]);
            }
        } else if (prob.sl_spec.active == 2 && mover == prob.sl_spec.color) {
            // 0<->1, and 1,2,3 mutually on diagonal (2 between 1 and 3)
            int cands[3], nc = 0;
            if (cur.sl == 0) { cands[0]=1; nc=1; }
            else if (cur.sl == 1) { cands[0]=0; cands[1]=2; cands[2]=3; nc=3; }
            else if (cur.sl == 2) { cands[0]=1; cands[1]=3; nc=2; }
            else { cands[0]=2; cands[1]=1; nc=2; }
            for (int ci = 0; ci < nc; ci++) {
                int p = cands[ci];
                if (occ & bit(prob.sl_spec.sq[p])) continue;
                if ((cur.sl == 1 && p == 3) || (cur.sl == 3 && p == 1)) {
                    if (occ & bit(prob.sl_spec.sq[2])) continue;
                }
                State nxt = cur; nxt.sl = p;
                push_prev(nxt, prob.sl_spec.sq[p], prob.sl_spec.sq[cur.sl]);
            }
        }

        // 5. Reverse knight moves
        if (mover == 0) {
            for (int which : {0, 1}) {
                int to = (which == 0) ? cur.u1 : cur.u2;
                int oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    uint8_t a = from, b = oth; if (a > b) swap(a, b);
                    nxt.u1 = a; nxt.u2 = b;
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

        // 6. Reverse rook moves (including 3-cycle H <-> H^8 <-> H^16 on unreserved edge!)
        int r_start = (mover == 0) ? 0 : 2;
        for (int j = r_start; j < r_start + 2; j++) {
            if ((prob.rights_mask >> j) & 1) continue;
            int rsq[4] = {H[j], H[j]^1, H[j]^8, H[j]^16};
            int c = cur.r[j];
            // Legal rook transitions among {0,1,2,3}:
            // 0 <-> 1, 0 <-> 2, 2 <-> 3, and 0 <-> 3 (if rsq[2] empty!)
            int cands[3], nc = 0;
            if (c == 0) { cands[0]=1; cands[1]=2; cands[2]=3; nc=3; }
            else if (c == 1) { cands[0]=0; nc=1; }
            else if (c == 2) { cands[0]=0; cands[1]=3; nc=2; }
            else { cands[0]=2; cands[1]=0; nc=2; }
            for (int ci = 0; ci < nc; ci++) {
                int p = cands[ci];
                if (occ & bit(rsq[p])) continue;
                if ((c == 0 && p == 3) || (c == 3 && p == 0)) {
                    if (occ & bit(rsq[2])) continue;
                }
                State nxt = cur; nxt.r[j] = p;
                push_prev(nxt, rsq[p], rsq[c]);
            }
        }
    }
    return {false, {}};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    init_tables();

    // Input: id cap2_mover z_home z_mid cap2_dst x y rmask turn r0 r1 r2 r3 u1 u2 v1 sl_act sl_col sl0 sl1 sl2 np [col home mid dst]...
    vector<Problem> probs;
    int id;
    while (cin >> id) {
        Problem p{};
        p.id = id;
        int turn, r0, r1, r2, r3, u1, u2, v1, np;
        cin >> p.cap2_mover >> p.z_home >> p.z_mid >> p.cap2_dst >> p.x >> p.y >> p.rights_mask
            >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> u2 >> v1
            >> p.sl_spec.active >> p.sl_spec.color >> p.sl_spec.sq[0] >> p.sl_spec.sq[1] >> p.sl_spec.sq[2] >> p.sl_spec.sq[3] >> np;
        p.npawns = np;
        State s{};
        s.cap1 = 1; s.cap2 = 1; s.zst = 0; s.turn = turn; s.sl = 0;
        s.r[0]=r0; s.r[1]=r1; s.r[2]=r2; s.r[3]=r3;
        if (u1 > u2) swap(u1, u2);
        s.u1 = u1; s.u2 = u2; s.v1 = v1; s.v2 = 64;
        for (int i = 0; i < np; i++) {
            cin >> p.pawns[i].color >> p.pawns[i].home >> p.pawns[i].mid >> p.pawns[i].dst;
            s.p[i] = (p.pawns[i].mid >= 0) ? 2 : 1;
        }
        p.start_target = s;
        probs.push_back(p);
    }

    vector<string> outputs(probs.size() * 2);
    int ok0 = 0, ok1 = 0, fail0 = 0, fail1 = 0;

    #pragma omp parallel for schedule(dynamic, 16) reduction(+:ok0,ok1,fail0,fail1)
    for (int i = 0; i < (int)probs.size(); i++) {
        for (int wt : {0, 1}) {
            auto [ok, seq] = solve_one(probs[i], wt, 3, 60000);
            if (!ok) tie(ok, seq) = solve_one(probs[i], wt, 2, 500000);
            if (!ok) tie(ok, seq) = solve_one(probs[i], wt, 1, 1500000);
            if (ok) {
                if (wt == 0) ok0++; else ok1++;
                ostringstream os;
                os << probs[i].id << " " << wt << " OK " << seq.size();
                for (auto [f, t] : seq) os << " " << sq_name(f) << sq_name(t);
                outputs[i * 2 + wt] = os.str();
            } else {
                if (wt == 0) fail0++; else fail1++;
                outputs[i * 2 + wt] = to_string(probs[i].id) + " " + to_string(wt) + " FAIL";
            }
        }
    }
    for (const auto& line : outputs) cout << line << "\n";
    cerr << "N x P zero-clk: ok0=" << ok0 << " fail0=" << fail0 << " | ok1=" << ok1 << " fail1=" << fail1 << "\n";
    return 0;
}
