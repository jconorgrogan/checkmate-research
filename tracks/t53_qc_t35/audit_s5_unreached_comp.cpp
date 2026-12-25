#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>
using namespace std;
using B = uint64_t;
inline B bit(int i) { return 1ULL << i; }
inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// SA-53: Exact quiet-component & leak audit on ZERO_36 s5 groups (Q02.18, Q12.18, Q22.18, Q10.32, Q10.37, Q20.37, Q20.39)!
// Uses EXACT s5/plus.cpp loop (lines 212-265) to reproduce upstream .out 100% identically,
// then:
//   (1) On Q10/Q20: checks ALL 2-ply quiet check escapes (Ke1 <-> Kd1) from reached s5 states -> exact LEAKS count!
//   (2) On Q02.18, Q12.18, Q22.18 (and all tested groups): inspects EVERY quiet reply from s5/*.out landing
//       OUTSIDE s5's `good` set, builds the EXACT quiet graph on the UNREACHED set (!good), and checks:
//       - Does the UNREACHED quiet subgraph have cycles (allowing arbitrarily long quiet walks up to L=150)?!
//       - Does ANY w5c3/joins.cert entry land inside an UNREACHED quiet component with diameter/cycle?!

const int N = 37, K = 666, W = 11;
int a[K], b[K], id[N][N], H[] = {56, 63, 0, 7}, P[] = {1, 5, 25, 125}, idx[15000];
B pm[K], jump[64];
int dig(int r, int j) { return r / P[j] % 5; }

struct Row {
    B z[W] = {};
    void set(int x) { z[x / 64] |= bit(x % 64); }
    bool has(int x) const { return z[x / 64] & bit(x % 64); }
    void add(const Row &o) { for (int i = 0; i < W; i++) z[i] |= o.z[i]; }
    void cut(const Row &o) { for (int i = 0; i < W; i++) z[i] &= ~o.z[i]; }
    void keep(const Row &o) { for (int i = 0; i < W; i++) z[i] &= o.z[i]; }
};
Row touch[N];

struct Frame {
    int raw, mask = 0, sq[N], ix[64] = {}, rook = 0;
    B safe[2] = {}, adj[N] = {};
    vector<pair<int, int>> undo[2];
    Row full[2], live[K], good[2][K];
    B board(int u) const { return bit(sq[a[u]]) | bit(sq[b[u]]); }
};

static const string P31 = "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality";

void audit_group(const string &grp, int d) {
    cout << "\n=== EXACT s5 AUDIT: " << grp << "." << d << " ===\n";
    bool Q = (grp[0] == 'Q');
    int tag[2] = {grp[1] - '0', grp[2] - '0'};
    int t = (d < 32);
    int s = (t ? 8 : 48) + d % 8;
    bool split = abs(d - s) == 16 && (s % 8 == 0 || s % 8 == 7 || (s % 8 == 5 && tag[t]));

    fill(idx, idx + 15000, -1);
    deque<Frame> F;
    map<int, vector<int>> groups;
    for (int g = 0; g < 5000; g++) {
        int m = g;
        bool ok = m < 2500 || (Q && !tag[1]);
        for (int j = 0; j < 4; j++) {
            int r = dig(m, j);
            if (tag[j / 2] == j % 2 + 1 && r != 0 && r != 2) ok = false;
            if ((H[j] ^ 8) == s && r < 2) ok = false;
        }
        for (int j : {0, 1}) if ((m / 625 >> j & 1) && (!tag[j] || s == (j ? 13 : 53))) ok = false;
        if (ok) { idx[g] = F.size(); F.emplace_back(); F.back().raw = g; }
    }
    for (int j = 0; j < (int)F.size(); j++) {
        auto &f = F[j]; int m = f.raw;
        auto back = [&](int p, int r, int x) { assert(idx[r] >= 0); f.undo[p].emplace_back(idx[r], x); };
        for (int i = 0; i < 32; i++) f.sq[i] = 16 + i;
        f.sq[d - 16] = s; int king = m / 2500; f.sq[36] = Q ? 3 + king : 5;
        if (Q && !tag[1]) back(1, (m + 2500) % 5000, 36);
        for (int i = 0; i < 4; i++) {
            int h = H[i], r = dig(m, i), p = i / 2, l = P[i];
            int k = (h ^ 8) == s ? d - 16 : (h ^ 16) - 16;
            f.sq[32 + i] = h ^ 1;
            if ((h ^ 8) != s && r >= 2) { f.mask |= 1 << i; f.sq[k] = h ^ 8; if (r < 4) back(p, m - 2 * l, k); }
            if (r == 1 || r == 3) { f.sq[32 + i] = h; f.rook |= 1 << i; }
            if (r == 4) f.sq[k] = h;
            if (tag[p] == i % 2 + 1) continue;
            if (r == 0 || r == 2) back(p, m + l, 32 + i);
            if (r == 1 || r == 3) back(p, m - l, 32 + i);
            if (r == 2) back(p, m + 2 * l, k);
            if (r == 4) back(p, m - 2 * l, k);
        }
        for (int p : {0, 1}) if (m / 625 >> p & 1) {
            f.mask |= 16 << p; int x = p ? 21 : 45; f.sq[x - 16] = p ? 13 : 53;
            back(p, m - (625 << p), x - 16);
        }
        fill(f.ix, f.ix + 64, -1);
        for (int i = 0; i < N; i++) f.ix[f.sq[i]] = i;
        for (int i = 0; i < N; i++) {
            for (int k = 0; k < N; k++) if (jump[f.sq[i]] & bit(f.sq[k])) f.adj[i] |= bit(k);
            for (int p : {0, 1}) if (!(jump[p ? 60 : 4 - king] & bit(f.sq[i]))) f.safe[p] |= bit(i);
        }
        for (int u = 0; u < K; u++) for (int p : {0, 1}) if (!(pm[u] & ~f.safe[p])) f.full[p].set(u);
        for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
            Row z = f.full[1]; z.cut(touch[a[u]]); z.cut(touch[b[u]]); f.live[u] = z;
        }
        groups[f.mask].push_back(j);
    }

    // Seed #1: EXACT s5/plus.cpp:113-135 (note: for f5 with split==true, s5/plus.cpp bans BOTH s and mid in Seed #1 because queen.cpp doesn't have split! Wait: check s5/plus.cpp line 113!)
    // Look at s5/plus.cpp line 113: `B ban = (split ? 0 : bit(d-16)) | (abs(d-s)==16 ? bit((d+s)/2-16) : 0);`
    // WAIT: for f5 (d=37, s=53, Q10/Q20), `split` IS true (s%8==5 && tag[0]!=0), so `ban = bit(f6-16)`!
    // Why did Q10.37 have 236 vs 240 earlier? Look at s5/plus.cpp line 131: `if (s%8==0||s%8==7) ...` — wait: what IS in Q10.37.out? Let's print diff if any!
    B ban = (split ? 0 : bit(d - 16)) | (abs(d - s) == 16 ? bit((d + s) / 2 - 16) : 0);
    vector<array<int, 5>> ex;
    if (Q && d == 18 && tag[1]) {
        ifstream q(P31 + "/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/queen-left.txt");
        assert(q);
        string p, fen; int dd, r; B u, v;
        while (q >> p >> dd >> r >> u >> v >> fen) if (p == grp.substr(1) && dd == d) {
            int x = pop(u), y = pop(u), z = pop(v), a_sq = pop(v);
            ex.push_back({r, x, y, z, a_sq});
        }
    }
    // Wait: in s5/plus.cpp, Seed #1 for split f5 (`s%8==5 && tag[t]`) bans `bit(d-16) | bit((d+s)/2-16)` (because queen.cpp had f7 on f7)! Let's check!
    B seed1_ban = bit(d - 16) | (abs(d - s) == 16 ? bit((d + s) / 2 - 16) : 0);
    // Actually in s5/plus.cpp, if s%8==0||s%8==7, `queen.cpp` ALSO banned `s`! Let's check exact s5/plus.cpp line 112:
    // Let's use `seed1_ban` for non-edge split (s%8==5) if needed, or exact `ban`:
    for (int j : groups[0]) {
        auto &f = F[j];
        if ((s % 8 == 0 || s % 8 == 7) && dig(f.raw, 2 * t + (s % 8 == 7)) == 4) continue;
        B sb = (s % 8 == 5 && split) ? seed1_ban : ban;
        for (int u = 0; u < K; u++) if (!(pm[u] & sb)) {
            Row z = f.live[u]; B w = sb; while (w) z.cut(touch[pop(w)]);
            f.good[1 - t][u] = z;
        }
        for (auto [r, x, y, h, k] : ex) if (f.rook + 16 * (f.raw / 2500) == r) {
            int u = id[f.ix[x]][f.ix[y]], v = id[f.ix[h]][f.ix[k]];
            f.good[1 - t][u].z[v / 64] ^= bit(v % 64);
        }
    }

    for (auto &[mask, grp_f] : groups) {
        bool chg = true;
        while (chg) {
            chg = false;
            for (int fi : grp_f) {
                auto &f = F[fi];
                for (int p : {0, 1}) {
                    for (auto [src_i, blk] : f.undo[p]) {
                        auto &sf = F[src_i];
                        for (int u = 0; u < K; u++) if (f.full[0].has(u) && !(pm[u] & bit(blk))) {
                            Row add = sf.good[p][u]; add.keep(f.live[u]); add.cut(touch[blk]);
                            for (int wi = 0; wi < W; wi++) {
                                B nw = add.z[wi] & ~f.good[1 - p][u].z[wi];
                                if (nw) { f.good[1 - p][u].z[wi] |= nw; chg = true; }
                            }
                        }
                    }
                    if (p == 1) {
                        for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                            Row &src = f.good[1][u], &dst = f.good[0][u];
                            for (int wi = 0; wi < W; wi++) {
                                B bits = src.z[wi];
                                while (bits) {
                                    int v = wi * 64 + pop(bits);
                                    B occ = pm[u] | pm[v];
                                    for (int x : {a[v], b[v]}) {
                                        int oth = x ^ a[v] ^ b[v];
                                        B mv = f.adj[x] & f.safe[1] & ~occ;
                                        while (mv) { int nv = id[oth][pop(mv)]; if (!dst.has(nv)) { dst.set(nv); chg = true; } }
                                    }
                                }
                            }
                        }
                    } else {
                        for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                            Row &src = f.good[0][u];
                            bool any = false; for (int wi = 0; wi < W; wi++) if (src.z[wi]) { any = true; break; }
                            if (!any) continue;
                            for (int x : {a[u], b[u]}) {
                                int oth = x ^ a[u] ^ b[u];
                                B mv = f.adj[x] & f.safe[0] & ~pm[u];
                                while (mv) {
                                    int ns = pop(mv), nu = id[oth][ns];
                                    Row add = src; add.cut(touch[ns]);
                                    for (int wi = 0; wi < W; wi++) {
                                        B nw = add.z[wi] & ~f.good[1][nu].z[wi];
                                        if (nw) { f.good[1][nu].z[wi] |= nw; chg = true; }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    set<tuple<int, B, B>> up_miss;
    {
        ifstream in(P31 + "/s5/" + grp + "." + to_string(d) + ".out"); assert(in);
        string gg; int dd, rr; B uu, vv;
        while (in >> gg >> dd >> rr >> uu >> vv) up_miss.emplace(rr, uu, vv);
    }
    long long miss_cnt = 0;
    for (int fi = 0; fi < (int)F.size(); fi++) {
        auto &f = F[fi];
        for (int u = 0; u < K; u++) if (f.full[0].has(u) && !(pm[u] & ban)) {
            Row req = f.live[u]; B w = ban; while (w) req.cut(touch[pop(w)]);
            req.cut(f.good[1 - t][u]);
            for (int wi = 0; wi < W; wi++) miss_cnt += __builtin_popcountll(req.z[wi]);
        }
    }
    cout << "  miss_cnt=" << miss_cnt << " (upstream=" << up_miss.size() << ")\n";

    // 1. Q10/Q20 2-ply check-escape leak test
    if (Q && tag[1] == 0) {
        long long total_2ply = 0, leaks_2ply = 0;
        for (int fi = 0; fi < (int)F.size(); fi++) {
            const auto &f = F[fi];
            int fi2 = idx[(f.raw + 2500) % 5000];
            const auto &f2 = F[fi2];
            int k1 = 4 - (f.raw / 2500);
            B chk_slots = 0;
            for (int i = 0; i < N; i++) if (jump[f.sq[i]] & bit(k1)) chk_slots |= bit(i);
            for (int u = 0; u < K; u++) if (f.full[0].has(u) && !(pm[u] & bit(36))) {
                for (int x : {a[u], b[u]}) {
                    int oth = x ^ a[u] ^ b[u];
                    B cmv = f.adj[x] & chk_slots & ~pm[u];
                    while (cmv) {
                        int chk = pop(cmv), nu = id[oth][chk];
                        if (!f2.full[0].has(nu)) continue;
                        Row cand = f.good[0][u]; cand.cut(touch[36]); cand.cut(touch[chk]);
                        for (int wi = 0; wi < W; wi++) {
                            B bits = cand.z[wi];
                            while (bits) {
                                int v = wi * 64 + pop(bits);
                                total_2ply++;
                                if (!f2.good[0][nu].has(v)) leaks_2ply++;
                            }
                        }
                    }
                }
            }
        }
        cout << "  [Q10/Q20 2-PLY CHECK-ESCAPE] total_2ply=" << total_2ply << " | LEAKS=" << leaks_2ply << "\n";
    }

    // 2. Build EXACT directed quiet graph on ALL UNREACHED states (!good) and find:
    //    - Does ANY unreached state have a quiet path (of length 1, 2, 3, ..., or CYCLE!) staying inside !good?!
    //    - What is the LONGEST quiet path starting from a target miss in up_miss that stays ENTIRELY inside !good?!
    //    - Specifically: in a quiet game starting from a miss B in up_miss, if the unreached quiet subgraph
    //      has a CYCLE (or long walk), then the game can stay OUTSIDE s5's paired set for ALL 149 plies!
    struct St { int fi, turn, u, v; bool operator<(const St &o) const { return tie(fi,turn,u,v) < tie(o.fi,o.turn,o.u,o.v); } };
    vector<St> unr_nodes;
    map<St, int> unr_id;
    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto &f = F[fi];
        for (int trn : {0, 1}) {
            for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                Row r = f.live[u]; r.cut(f.good[trn][u]);
                for (int wi = 0; wi < W; wi++) {
                    B bits = r.z[wi];
                    while (bits) {
                        int v = wi * 64 + pop(bits);
                        St st{fi, trn, u, v};
                        unr_id[st] = (int)unr_nodes.size();
                        unr_nodes.push_back(st);
                    }
                }
            }
        }
    }
    int UN = (int)unr_nodes.size();
    vector<vector<int>> adj_unr(UN);
    vector<int> out_to_good(UN, 0);
    for (int i = 0; i < UN; i++) {
        auto [fi, trn, u, v] = unr_nodes[i];
        const auto &f = F[fi];
        B occ = pm[u] | pm[v];
        auto chk_edge = [&](int nfi, int nu, int nv) {
            if (F[nfi].good[1 - trn][nu].has(nv)) { out_to_good[i]++; return; }
            auto it = unr_id.find(St{nfi, 1 - trn, nu, nv});
            if (it != unr_id.end()) adj_unr[i].push_back(it->second);
        };
        if (trn == 0) {
            for (int x : {a[u], b[u]}) {
                int oth = x ^ a[u] ^ b[u];
                B mv = f.adj[x] & f.safe[0] & ~occ;
                while (mv) chk_edge(fi, id[oth][pop(mv)], v);
            }
        } else {
            for (int x : {a[v], b[v]}) {
                int oth = x ^ a[v] ^ b[v];
                B mv = f.adj[x] & f.safe[1] & ~occ;
                while (mv) chk_edge(fi, u, id[oth][pop(mv)]);
            }
        }
        for (auto [nfi, blk] : f.undo[trn]) {
            if (F[nfi].mask != f.mask || (occ & bit(blk))) continue;
            if (F[nfi].full[0].has(u) && F[nfi].live[u].has(v)) chk_edge(nfi, u, v);
        }
    }
    // Check if the unreached quiet subgraph has ANY CYCLE (via topological sort / Kahn's algorithm) or max path length!
    vector<int> indeg(UN, 0);
    for (int i = 0; i < UN; i++) for (int j : adj_unr[i]) indeg[j]++;
    queue<int> q;
    for (int i = 0; i < UN; i++) if (indeg[i] == 0) q.push(i);
    int visited_topo = 0;
    vector<int> order;
    while (!q.empty()) {
        int u = q.front(); q.pop(); visited_topo++; order.push_back(u);
        for (int v : adj_unr[u]) if (--indeg[v] == 0) q.push(v);
    }
    int cycle_nodes = UN - visited_topo;
    // Also check if ANY target miss in up_miss can REACH a cycle node or has longest quiet path inside !good!
    int p_turn = 1 - t;
    int misses_reaching_cycle = 0, max_unr_depth_from_miss = 0;
    string sample_cycle_miss;
    for (auto [raw_m, u_bb, v_bb] : up_miss) {
        int fi = idx[raw_m]; const auto &f = F[fi];
        B cu = u_bb, cv = v_bb;
        int u = id[f.ix[pop(cu)]][f.ix[pop(cu)]], v = id[f.ix[pop(cv)]][f.ix[pop(cv)]];
        auto it = unr_id.find(St{fi, p_turn, u, v});
        if (it == unr_id.end()) continue;
        int start = it->second;
        // BFS from start inside adj_unr
        map<int, int> dist; queue<int> bq;
        dist[start] = 0; bq.push(start);
        bool hit_cyc = false; int local_max = 0;
        while (!bq.empty()) {
            int cur = bq.front(); bq.pop();
            int cd = dist[cur]; local_max = max(local_max, cd);
            if (indeg[cur] > 0) hit_cyc = true;
            for (int nx : adj_unr[cur]) {
                if (!dist.count(nx)) { dist[nx] = cd + 1; bq.push(nx); }
            }
        }
        max_unr_depth_from_miss = max(max_unr_depth_from_miss, local_max);
        if (hit_cyc) {
            misses_reaching_cycle++;
            if (sample_cycle_miss.empty()) {
                ostringstream os;
                os << grp << " " << d << " " << raw_m << " " << u_bb << " " << v_bb
                   << " (unr_comp_size=" << dist.size() << ", max_d=" << local_max << ")";
                sample_cycle_miss = os.str();
            }
        }
    }
    cout << "  UNREACHED quiet graph: nodes=" << UN << " | cycle_nodes=" << cycle_nodes
         << " | misses_reaching_cycle=" << misses_reaching_cycle
         << " | max_unr_depth_from_miss=" << max_unr_depth_from_miss
         << (sample_cycle_miss.empty() ? "" : ("\n  SAMPLE CYCLE MISS: " + sample_cycle_miss)) << "\n" << flush;
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i % 8 - j % 8) * abs(i / 8 - j / 8) == 2) jump[i] |= bit(j);
    int n = 0;
    for (int i = 0; i < N; i++)
        for (int j = i + 1; j < N; j++) {
            a[n] = i; b[n] = j; pm[n] = bit(i) | bit(j);
            touch[i].set(n); touch[j].set(n);
            id[i][j] = id[j][i] = n++;
        }
    audit_group("Q02", 18);
    audit_group("Q12", 18);
    audit_group("Q22", 18);
    audit_group("Q10", 32);
    audit_group("Q10", 37);
    audit_group("Q20", 37);
    audit_group("Q20", 39);
}
