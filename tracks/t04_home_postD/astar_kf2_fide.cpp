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
static const int H[4] = {56, 63, 0, 7};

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

struct PawnTask { int color, home, mid, dst; };

// Solver for FIDE Depth-1 `Ke1-f2` targets from removed[z_home] requiring halfmove_clock <= 1!
// State tracks White king on {0: e1 (4), 1: f2 (13)}!
// Since real_clock == 1 after Ke1-f2, backward step 0 (last forward move, White) can be quiet
// as long as backward step 1 (penultimate forward move, Black) IS a capture (X x Y) or pawn push!
// (Or backward step 0 itself is a White pawn push -> clock == 0 <= 1!)
struct State {
    uint8_t cap;     // 0 or 1 (X x Y)
    uint8_t wk;      // 0=e1(4), 1=f2(13)
    uint8_t turn;    // 0=Black, 1=White
    uint8_t r[4];    // 0=H[j], 1=H[j]^1, 2=H[j]^8
    uint8_t p[6];
    uint8_t u1, u2, v1, v2;
    bool operator==(const State& o) const {
        return cap==o.cap && wk==o.wk && turn==o.turn &&
               r[0]==o.r[0] && r[1]==o.r[1] && r[2]==o.r[2] && r[3]==o.r[3] &&
               p[0]==o.p[0] && p[1]==o.p[1] && p[2]==o.p[2] && p[3]==o.p[3] && p[4]==o.p[4] && p[5]==o.p[5] &&
               u1==o.u1 && u2==o.u2 && v1==o.v1 && v2==o.v2;
    }
};

struct StateHash {
    size_t operator()(const State& s) const {
        uint64_t h1 = (uint64_t(s.cap)<<63)|(uint64_t(s.wk)<<62)|(uint64_t(s.turn)<<61)|
                      (uint64_t(s.u1)<<54)|(uint64_t(s.u2)<<47)|(uint64_t(s.v1)<<40)|(uint64_t(s.v2)<<33)|
                      (uint64_t(s.r[0])<<30)|(uint64_t(s.r[1])<<27)|(uint64_t(s.r[2])<<24)|(uint64_t(s.r[3])<<21);
        uint64_t h2 = 0; for (int i=0;i<6;i++) h2 = h2*3 + s.p[i];
        h1 ^= h2 * 0x9e3779b97f4a7c15ULL; h1 ^= h1>>33; h1 *= 0xff51afd7ed558ccdULL; h1 ^= h1>>33;
        return h1;
    }
};

string sq_name(int sq) { string s(2,' '); s[0]='a'+(sq%8); s[1]='1'+(sq/8); return s; }

struct Problem {
    int id, z_home, x, y, rights_mask, npawns;
    PawnTask pawns[6];
    State start_target;
};

tuple<bool, int, vector<pair<int,int>>> solve_kf2(const Problem& prob, int weight, int max_exp) {
    U base_occ = bit(2)|bit(3)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61); // omit e1(4) since wk moves!
    U home_pawns = 0x00ff00000000ff00ULL;
    home_pawns &= ~bit(prob.z_home);
    home_pawns &= ~bit(prob.x);
    for (int i = 0; i < prob.npawns; i++) home_pawns &= ~bit(prob.pawns[i].home);
    base_occ |= home_pawns;

    auto get_occ = [&](const State& s) -> U {
        U occ = base_occ | bit(s.wk ? 13 : 4);
        occ |= bit(s.cap ? prob.y : prob.x);
        for (int j = 0; j < 4; j++) {
            int sq = (s.r[j]==0) ? H[j] : (s.r[j]==1 ? (H[j]^1) : (H[j]^8));
            occ |= bit(sq);
        }
        for (int i = 0; i < prob.npawns; i++) {
            int sq = (s.p[i]==0) ? prob.pawns[i].home :
                     (prob.pawns[i].mid >= 0 && s.p[i]==1 ? prob.pawns[i].mid : prob.pawns[i].dst);
            occ |= bit(sq);
        }
        occ |= bit(s.u1) | bit(s.u2) | bit(s.v1);
        if (s.cap == 0) occ |= bit(s.v2);
        return occ;
    };

    auto heuristic = [&](const State& s) -> int {
        int h = s.cap + s.wk;
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) h++;
        for (int i = 0; i < prob.npawns; i++) h += (s.p[i] > 0 ? 1 : 0);
        int du = min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57]);
        int dv = (s.cap == 0)
            ? min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1])
            : min(kdist[s.v1][1] + kdist[prob.y][6], kdist[s.v1][6] + kdist[prob.y][1]);
        return h + du + dv;
    };

    auto is_goal = [&](const State& s) -> bool {
        if (s.cap || s.wk || s.u1!=57 || s.u2!=62 || s.v1!=1 || s.v2!=6) return false;
        for (int j = 0; j < 4; j++) if (s.r[j] != 0) return false;
        for (int i = 0; i < prob.npawns; i++) if (s.p[i] != 0) return false;
        return true;
    };

    // Track (state, reset_done) where reset_done means we undid a pawn/capture within g <= 1!
    // Actually: at g==0 (last forward move, White), if we undo a White pawn move -> reset_done=1; else reset_done=0.
    // At g==1 (penultimate forward move, Black), if reset_done==0, we MUST undo X x Y or a Black pawn move!
    // Simply encode g<=1 check by storing `clk_ok`? No, g==0 -> idx==0, g==1 -> parent==0!
    vector<State> nodes;
    vector<int> parent_idx;
    vector<pair<int,int>> forward_move;
    vector<int> g_cost;
    vector<uint8_t> clk_reset; // 1 if a pawn/capture was undone at g==0 or g==1
    unordered_map<State, int, StateHash> visited;
    visited.reserve(32768);
    using PQItem = tuple<int, int, int>;
    priority_queue<PQItem, vector<PQItem>, greater<PQItem>> pq;

    nodes.push_back(prob.start_target);
    parent_idx.push_back(-1);
    forward_move.push_back({-1,-1});
    g_cost.push_back(0);
    clk_reset.push_back(0);
    visited[prob.start_target] = 0;
    pq.emplace(weight * heuristic(prob.start_target), 0, 0);

    int exp = 0;
    while (!pq.empty() && exp < max_exp) {
        auto top_item = pq.top(); pq.pop();
        int g = get<1>(top_item), idx = get<2>(top_item);
        if (g > g_cost[idx]) continue;
        State cur = nodes[idx];
        uint8_t cr = clk_reset[idx];
        if (is_goal(cur)) {
            if (!cr) continue; // safety: must have halfmove_clock <= 1!
            vector<pair<int,int>> seq;
            int c = idx;
            while (parent_idx[c] != -1) { seq.push_back(forward_move[c]); c = parent_idx[c]; }
            return {true, int(cur.turn), seq};
        }
        exp++;
        U occ = get_occ(cur);
        int mover = 1 - cur.turn;
        bool must_reset_now = (g == 1 && !cr);

        auto push_prev = [&](State nxt, int fm_from, int fm_to, bool is_reset_mv) {
            int wk_sq = nxt.wk ? 13 : 4;
            if ((kattack[wk_sq] & (bit(nxt.u1) | bit(nxt.u2))) != 0) return;
            U w_knights = bit(nxt.v1) | (nxt.cap == 0 ? bit(nxt.v2) : 0);
            if ((kattack[60] & w_knights) != 0) return;
            uint8_t ncr = cr | (g <= 1 && is_reset_mv ? 1 : 0);
            if (g == 1 && !ncr) return;
            nxt.turn = mover;
            int ng = g + 1;
            auto it = visited.find(nxt);
            if (it != visited.end()) {
                // Only update if better or upgrading clk_reset
                if (ng < g_cost[it->second] || (ncr && !clk_reset[it->second])) {
                    g_cost[it->second] = ng; parent_idx[it->second] = idx;
                    forward_move[it->second] = {fm_from, fm_to}; clk_reset[it->second] = ncr;
                    pq.emplace(ng + weight * heuristic(nxt), ng, it->second);
                }
                return;
            }
            int nid = nodes.size();
            nodes.push_back(nxt); parent_idx.push_back(idx);
            forward_move.push_back({fm_from, fm_to}); g_cost.push_back(ng); clk_reset.push_back(ncr);
            visited[nxt] = nid;
            pq.emplace(ng + weight * heuristic(nxt), ng, nid);
        };

        // 1. Reverse X x Y (reset!)
        if (mover == 0 && cur.cap == 1 && !(occ & bit(prob.x))) {
            State nxt = cur; nxt.cap = 0;
            uint8_t a = cur.v1, b = prob.y; if (a > b) swap(a, b);
            nxt.v1 = a; nxt.v2 = b;
            push_prev(nxt, prob.x, prob.y, true);
        }

        // 2. Reverse pawn moves (reset!)
        for (int i = 0; i < prob.npawns; i++) {
            if (prob.pawns[i].color != mover) continue;
            int st = cur.p[i]; if (st == 0) continue;
            const auto& pt = prob.pawns[i];
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.dst, true); }
            } else {
                if (st == 2) {
                    if (!(occ & bit(pt.mid))) {
                        State nxt = cur; nxt.p[i] = 1; push_prev(nxt, pt.mid, pt.dst, true);
                        if (!(occ & bit(pt.home))) { State nxt2 = cur; nxt2.p[i] = 0; push_prev(nxt2, pt.home, pt.dst, true); }
                    }
                } else {
                    if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.mid, true); }
                }
            }
        }

        if (must_reset_now) continue;

        // 3. Reverse White king move e1 <-> f2 (mover == 1)
        if (mover == 1) {
            int other_k = cur.wk ? 4 : 13;
            if (!(occ & bit(other_k))) {
                State nxt = cur; nxt.wk = 1 - cur.wk;
                push_prev(nxt, other_k, cur.wk ? 13 : 4, false);
            }
        }

        // 4. Reverse knight moves
        if (mover == 0) {
            for (int which : {0, 1}) {
                int to = (which == 0) ? cur.u1 : cur.u2;
                int oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur; uint8_t a = from, b = oth; if (a > b) swap(a, b);
                    nxt.u1 = a; nxt.u2 = b;
                    push_prev(nxt, from, to, false);
                }
            }
        } else {
            int cnt = (cur.cap == 0) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.v1 : cur.v2;
                int oth = (which == 0) ? cur.v2 : cur.v1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cur.cap == 1) nxt.v1 = from;
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                    push_prev(nxt, from, to, false);
                }
            }
        }

        // 5. Reverse rook moves
        int r_start = (mover == 0) ? 0 : 2;
        for (int j = r_start; j < r_start + 2; j++) {
            if ((prob.rights_mask >> j) & 1) continue;
            int cur_r = cur.r[j];
            int cur_sq = (cur_r==0) ? H[j] : (cur_r==1 ? (H[j]^1) : (H[j]^8));
            if (cur_r == 0) {
                if (!(occ & bit(H[j]^1))) { State nxt = cur; nxt.r[j] = 1; push_prev(nxt, H[j]^1, H[j], false); }
                if (!(occ & bit(H[j]^8))) {
                    // Check edge pawn absent
                    int ep = H[j]^8; bool abs_p = (ep == prob.z_home) || (ep == prob.x && cur.cap == 1);
                    for (int i=0;i<prob.npawns;i++) if (prob.pawns[i].home == ep && cur.p[i] > 0) abs_p = true;
                    if (abs_p) { State nxt = cur; nxt.r[j] = 2; push_prev(nxt, H[j]^8, H[j], false); }
                }
            } else {
                if (!(occ & bit(H[j]))) { State nxt = cur; nxt.r[j] = 0; push_prev(nxt, H[j], cur_sq, false); }
            }
        }
    }
    return {false, 0, {}};
}

int main() {
    ios::sync_with_stdio(false); cin.tie(nullptr);
    init_tables();
    vector<Problem> probs;
    int id;
    while (cin >> id) {
        Problem p{}; p.id = id;
        int turn, r0, r1, r2, r3, u1, u2, v1, np;
        cin >> p.z_home >> p.x >> p.y >> p.rights_mask >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> u2 >> v1 >> np;
        p.npawns = np;
        State s{}; s.cap = 1; s.wk = 1; s.turn = turn;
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
    vector<string> outputs(probs.size());
    int ok = 0, fail = 0;
    #pragma omp parallel for schedule(dynamic, 8) reduction(+:ok,fail)
    for (int i = 0; i < (int)probs.size(); i++) {
        auto [found, sturn, seq] = solve_kf2(probs[i], 3, 40000);
        if (!found) tie(found, sturn, seq) = solve_kf2(probs[i], 2, 150000);
        if (found) {
            ok++;
            ostringstream os;
            os << probs[i].id << " OK " << sturn << " " << seq.size();
            for (auto [f, t] : seq) os << " " << sq_name(f) << sq_name(t);
            outputs[i] = os.str();
        } else {
            fail++;
            outputs[i] = to_string(probs[i].id) + " FAIL";
        }
    }
    for (const auto& l : outputs) cout << l << "\n";
    cerr << "Ke1-f2 Depth-1 FIDE (clk<=1): ok=" << ok << " / " << probs.size() << ", fail=" << fail << "\n";
    return 0;
}
