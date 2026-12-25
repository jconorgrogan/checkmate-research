// Measure exact quiet clock in Checkmate-47/bigger.cpp specifically for the 36 `bc` cases!
#include <bits/stdc++.h>
using namespace std;
using U = uint64_t;
U bit(int i) { return U(1) << i; }
bool jump(int a, int b) { return abs(a / 8 - b / 8) * abs(a % 8 - b % 8) == 2; }
int h[] = {56, 63, 0, 7};
struct Frame {
    U free = 0; int mask = 0;
    uint8_t dist[2][64][64];
    vector<pair<int, int>> edges[2];
    vector<bool> is_pawn[2];
    Frame() { memset(dist, 255, sizeof(dist)); }
};
struct Node { int r, p, u, v; };

int main(int argc, char** argv) {
    assert(argc == 3); // holes_file bc36_queries_file
    set<tuple<string, int, int, U, U>> bad;
    { ifstream in(argv[1]); string tag; int a, b; U c, d; while (in >> tag >> a >> b >> c >> d) bad.emplace(tag, a, b, c, d); }
    vector<tuple<int, string, int, int, int, int>> queries; // i, tag, r, k, u, v
    { ifstream in(argv[2]); int i, r, k, u, v; string tag; while (in >> i >> tag >> r >> k >> u >> v) queries.emplace_back(i, tag, r, k, u, v); }

    vector<int> jumps[64];
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++) if (jump(i, j)) jumps[i].push_back(j);

    int X = 49, Y = 42, x = 1, y = 2, A = 49, B = 10, Z = 17;
    map<int, int> hist;
    for (int t : {2, 12, 22}) {
        string tag = to_string(t + 100).substr(1);
        int p[2] = {t / 10, t % 10};
        map<int, Frame> F;
        int slider = 3;
        for (int ext : {0, 2500}) for (int r = 0; r < 2500; r++) {
            U occ = 0xffff00000000ffffULL;
            for (int k : {1, 6, 57, 62, A, B}) occ ^= bit(k);
            occ |= bit(Y) | bit(Z);
            bool ok = true; int pmask = 0;
            for (int i = 0, j = 1; i < 4; i++, j *= 5) {
                int digit = r / j % 5, H = h[i];
                if (p[i / 2] == 1 + i % 2 && digit != 0 && digit != 2) ok = false;
                if ((H ^ 8) == A || (H ^ 8) == B) { if (digit >= 2) ok = false; }
                else if (digit >= 2) {
                    if (occ & bit(H ^ 16)) ok = false;
                    occ ^= bit(H ^ 8); occ |= bit(H ^ 16); pmask |= 1 << i;
                }
                if (digit % 2) occ ^= bit(H) | bit(H ^ 1);
                if (digit == 4) occ ^= bit(H) | bit(H ^ 8);
            }
            for (int j : {0, 1}) if ((r / 625 >> j) & 1) {
                int f = j ? 13 : 53;
                if (f == A || f == B || !p[j] || (occ & bit(f ^ 24))) ok = false;
                occ ^= bit(f) | bit(f ^ 24); pmask |= 16 << j;
            }
            if (ok) { F[r + ext].free = ~occ ^ (ext ? (bit(slider) | bit(B)) : 0); F[r + ext].mask = pmask; }
        }
        for (auto& [r, f] : F) {
            f.edges[1].push_back({(r + 2500) % 5000, r >= 2500 ? slider : B}); f.is_pawn[1].push_back(false);
            for (int i = 0, j = 1; i < 4; i++, j *= 5) {
                int a = r / j % 5, H = h[i];
                auto link = [&](int z, int dest, bool pawn) {
                    int rr = r + (z - a) * j;
                    if (F.count(rr)) { f.edges[i / 2].push_back({rr, dest}); f.is_pawn[i / 2].push_back(pawn); }
                };
                if (a == 0 || a == 2) link(a + 1, H ^ 1, false);
                if (a == 1 || a == 3) link(a - 1, H, false);
                if (a == 4) link(2, H, false);
                if (a == 2) link(4, H ^ 8, false);
                if (a < 2) link(a + 2, H ^ 16, true);
            }
            for (int k : {0, 1}) if (!(r / 625 >> k & 1) && F.count(r + (625 << k))) {
                f.edges[k].push_back({r + (625 << k), k ? 21 : 45}); f.is_pawn[k].push_back(true);
            }
            if (r >= 2500) continue;
            for (int u = 0; u < 64; u++) if (f.free & bit(u))
            for (int v = 0; v < 64; v++) if (f.free & bit(v)) {
                if (u == v || jump(u, 4) || jump(v, 60) || u == A || u == B || v == A || v == B) continue;
                if (!jump(Y, 60) && !bad.count({string(tag.rbegin(), tag.rend()), B ^ 56, Z ^ 56, bit(v ^ 56) | bit(Y ^ 56), bit(u ^ 56)}))
                    f.dist[1][u][v] = 0;
                if (u != X && v != X && !jump(Z, 4) && !bad.count({tag, X, Y, bit(u) | bit(Z), bit(v)}))
                    f.dist[0][u][v] = 0;
            }
        }
        for (int pm = 0; pm < 64; pm++) {
            deque<Node> q;
            for (auto& [r, f] : F) if (f.mask == pm)
                for (int k : {0, 1}) for (int u = 0; u < 64; u++) if (f.free & bit(u))
                    for (int v = 0; v < 64; v++) if (f.dist[k][u][v] == 0) q.push_back({r, k, u, v});
            while (!q.empty()) {
                auto [r, k, u, v] = q.front(); q.pop_front();
                auto& f = F.at(r); uint8_t d0 = f.dist[k][u][v];
                auto relax = [&](int rr, int nk, int nu, int nv, uint8_t nd) {
                    auto& fn = F.at(rr);
                    if (nu == nv || !(fn.free & bit(nu)) || !(fn.free & bit(nv)) || jump(nu, 4) || jump(nv, 60)) return;
                    if (nd < fn.dist[nk][nu][nv]) { fn.dist[nk][nu][nv] = nd; if (fn.mask == pm) q.push_back({rr, nk, nu, nv}); }
                };
                for (int z : jumps[k ? v : u]) relax(r, 1 - k, k ? u : z, k ? z : v, d0 + 1);
                for (size_t e = 0; e < f.edges[k].size(); e++) {
                    auto [rr, z] = f.edges[k][e];
                    if (z != u && z != v) relax(rr, 1 - k, u, v, f.is_pawn[k][e] ? 0 : d0 + 1);
                }
            }
        }
        for (auto [i, qtag, r, k, u, v] : queries) if (qtag == tag) {
            int d = F.at(r).dist[k][u][v];
            hist[d]++;
            cout << "BC36 i=" << i << " tag=" << tag << " r=" << r << " u=" << u << " v=" << v << " clock=" << d << "\n";
        }
    }
    cout << "BC36_SUMMARY:";
    for (auto [k, v] : hist) cout << " " << k << ":" << v;
    cout << "\n";
}
