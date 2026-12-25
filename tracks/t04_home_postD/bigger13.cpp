#ifdef NDEBUG
#error Assertions required
#endif
#include<bits/stdc++.h>
using namespace std;
using U = uint64_t;
U bit(int i) { return U(1) << i; }
bool jump(int a, int b) { return abs(a/8 - b/8) * abs(a%8 - b%8) == 2; }
int h[] = {56, 63, 0, 7};
struct Frame {
    U free = 0;
    bool mark[2][64][64] = {};
    vector<pair<int,int>> edges[2];
};
struct Node { int r, p, u, v; };

int main(int argc, char** argv) {
    assert(argc >= 2);
    string holes_path = argv[1];
    set<tuple<string,int,int,U,U>> bad;
    {
        string tag; int a, b; U c, d;
        ifstream in(holes_path);
        assert(in.good());
        while (in >> tag >> a >> b >> c >> d) bad.emplace(tag, a, b, c, d);
    }
    assert(bad.size() == 111);

    vector<int> jumps[64];
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (jump(i, j)) jumps[i].push_back(j);

    // The 4 forced-knight-check 13p pairs (X, Y, B, Z):
    // 1. f7->e6 (53,44), g2->f3 (14,21)
    // 2. f7->g6 (53,46), e2->f3 (12,21)
    // 3. f7->e6 (53,44), e2->d3 (12,19)
    // 4. h7->g6 (55,46), g2->f3 (14,21)
    vector<array<int,4>> pairs = {
        {53, 44, 14, 21},
        {53, 46, 12, 21},
        {53, 44, 12, 19},
        {55, 46, 14, 21}
    };

    for (auto [X, Y, B, Z] : pairs) {
        int A = X; // X is on rank 7 (53 or 55)
        // B is on rank 2 (12 or 14)
        for (int t = 1; t < 23; t++) {
            if (t % 10 > 2) continue;
            if (X == 53 && t < 10) continue; // f7 capture requires U reservation
            string tag = to_string(t + 100).substr(1);
            int p[2] = {t / 10, t % 10};
            map<int, Frame> F;
            // Slider that can step onto B (e2=12 or g2=14): f1 bishop (5) can reach both e2 and g2!
            int slider = 5;
            for (int ext : {0, 2500}) for (int r = 0; r < 2500; r++) {
                U occ = 0xffff00000000ffffULL;
                for (int k : {1, 6, 57, 62, A, B}) occ ^= bit(k);
                occ |= bit(Y) | bit(Z);
                bool ok = true;
                for (int i = 0, j = 1; i < 4; i++, j *= 5) {
                    int digit = r / j % 5, H = h[i];
                    if (p[i/2] == 1 + i%2 && digit != 0 && digit != 2) ok = false;
                    if ((H ^ 8) == A || (H ^ 8) == B) {
                        if (digit >= 2) ok = false;
                    } else if (digit >= 2) {
                        if (occ & bit(H ^ 16)) ok = false;
                        occ ^= bit(H ^ 8); occ |= bit(H ^ 16);
                    }
                    if (digit % 2) occ ^= bit(H) | bit(H ^ 1);
                    if (digit == 4) occ ^= bit(H) | bit(H ^ 8);
                }
                for (int j : {0, 1}) if ((r / 625 >> j) & 1) {
                    int f = j ? 13 : 53;
                    if (f == A || f == B || !p[j] || (occ & bit(f ^ 24))) ok = false;
                    occ ^= bit(f) | bit(f ^ 24);
                }
                if (ok) {
                    assert(__builtin_popcountll(occ) == 28);
                    F[r + ext].free = ~occ ^ (ext ? (bit(slider) | bit(B)) : 0);
                }
            }
            deque<Node> q;
            auto visit = [&](int r, int turn, int u, int v) {
                auto &f = F.at(r);
                if (u == v || !(f.free & bit(u)) || !(f.free & bit(v)) || jump(u, 4) || jump(v, 60) || f.mark[turn][u][v]) return;
                f.mark[turn][u][v] = 1;
                q.push_back({r, turn, u, v});
            };
            for (auto &[r, f] : F) {
                f.edges[1].push_back({(r + 2500) % 5000, r >= 2500 ? slider : B});
                for (int i = 0, j = 1; i < 4; i++, j *= 5) {
                    int a = r / j % 5, H = h[i];
                    auto link = [&](int z, int dest) {
                        int rr = r + (z - a) * j;
                        if (F.count(rr)) f.edges[i/2].push_back({rr, dest});
                    };
                    if (a == 0 || a == 2) link(a + 1, H ^ 1);
                    if (a == 1 || a == 3) link(a - 1, H);
                    if (a == 4) link(2, H);
                    if (a == 2) link(4, H ^ 8);
                    if (a < 2) link(a + 2, H ^ 16);
                }
                for (int k : {0, 1})
                    if (!(r / 625 >> k & 1) && F.count(r + (625 << k)))
                        f.edges[k].push_back({r + (625 << k), k ? 21 : 45});
                if (r >= 2500) continue;
                for (int u = 0; u < 64; u++) if (f.free & bit(u))
                for (int v = 0; v < 64; v++) if (f.free & bit(v)) {
                    if (u == v || jump(u, 4) || jump(v, 60) || u == A || u == B || v == A || v == B) continue;
                    if (jump(Y, 60)) continue;
                    // Reverse capture order: Lower B x Z first (in pawn31 table), then Upper A x Y.
                    if (!bad.count({string(tag.rbegin(), tag.rend()), B ^ 56, Z ^ 56, bit(v ^ 56) | bit(Y ^ 56), bit(u ^ 56)}))
                        visit(r, 1, u, v);
                }
            }
            while (!q.empty()) {
                auto [r, k, u, v] = q.front(); q.pop_front();
                auto &f = F.at(r);
                for (int z : jumps[k ? v : u]) visit(r, 1 - k, k ? u : z, k ? z : v);
                for (auto [rr, z] : f.edges[k]) if (z != u && z != v) visit(rr, 1 - k, u, v);
            }
            long long count = 0, miss = 0;
            for (auto &[r, f] : F) if (r < 2500)
                for (int u = 0; u < 64; u++) if ((f.free & bit(u)) && !jump(u, 4))
                for (int v = 0; v < 64; v++) if ((f.free & bit(v)) && v != u && !jump(v, 60))
                for (int k : {0, 1}) {
                    count++;
                    if (!f.mark[k][u][v]) {
                        miss++;
                        cout << tag << " " << X << " " << Y << " " << B << " " << Z << " " << r << " " << k << " " << u << " " << v << "\n";
                    }
                }
            cerr << tag << " " << X << " " << Y << " " << B << " " << Z << " " << count << " " << miss << "\n";
        }
    }
}
