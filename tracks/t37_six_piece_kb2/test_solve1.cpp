#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <queue>
#include <tuple>

using namespace c6;

int dist_tbl[13][64][64];
void setup_dist() {
    setup_tables();
    for (int h = 1; h <= 12; h++) {
        for (int d = 0; d < 64; d++) {
            int ds[64]; std::fill(ds, ds + 64, 99); ds[d] = 0;
            U m = bit(d);
            for (int z = 1; z < 10; z++) {
                U a = m; while (a) { int v = pop(a); m |= att[h][v]; }
                for (int i = 0; i < 64; i++) if (m & bit(i)) ds[i] = std::min(ds[i], z);
            }
            for (int i = 0; i < 64; i++) {
                if (typ(h) == P) {
                    int diff = (i - d) * (h == P ? 1 : -1);
                    dist_tbl[h][d][i] = (diff < 0 || (diff & 7)) ? 99 : (diff >> 3);
                } else dist_tbl[h][d][i] = ds[i];
            }
        }
    }
}
inline int ptok(const Position &f, int j) {
    int pc = f.h[j], sq = f.s[j];
    return pc * 16 + (typ(pc) == P ? (sq & 7) : typ(pc) == B ? (((sq >> 3) + (sq & 7)) & 1) : f.locked(j) ? (sq & 7) + 1 : 0);
}
inline uint64_t canonical_sig(Position &f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = ptok(f, j);
        for (int i = j; i > 2 && (tags[i] < tags[i - 1] || (tags[i] == tags[i - 1] && f.s[i] < f.s[i - 1])); i--) {
            std::swap(tags[i], tags[i - 1]); std::swap(f.s[i], f.s[i - 1]); std::swap(f.h[i], f.h[i - 1]);
        }
    }
    uint64_t ans = f.rights;
    for (int i = 2; i < f.n0; i++) ans = (ans << 8) + tags[i];
    return ans;
}
inline uint64_t encode_pos(const Position &g) {
    uint64_t z = g.t;
    for (int i = 0; i < g.n0; i++) z = (z << 6) | g.s[i];
    return z;
}
Position from_fen(const std::string &fen) {
    Position f; f.n0 = 2; f.h[0] = K; f.h[1] = k; f.rights = 0; f.t = (fen.find(" b ") != std::string::npos);
    int sq = 56;
    for (char c : fen) {
        if (c == ' ') break;
        if (c == '/') { sq -= 16; continue; }
        if (c >= '1' && c <= '8') { sq += c - '0'; continue; }
        int z = TYPES.find(c);
        if (typ(z) == K) f.s[col(z)] = sq;
        else { f.h[f.n0] = z; f.s[f.n0] = sq; f.n0++; }
        sq++;
    }
    return f;
}

int main() {
    setup_dist();
    Position start = from_fen("8/4p3/5k2/7K/3P4/B6B/8/B7 w - - 0 1");
    Position goal = from_fen("5B2/4p3/5k2/8/8/1B4K1/3P4/2B5 b - - 0 1");
    canonical_sig(start); canonical_sig(goal);
    uint64_t goal_code = encode_pos(goal);
    int n0 = start.n0;
    auto heuristic = [&](const Position &p) -> int {
        int h = 0;
        U pocc = 0;
        for (int i = 2; i < n0; i++) if (typ(p.h[i]) == P && p.s[i] == goal.s[i]) pocc |= bit(p.s[i]);
        for (int i = 0; i < n0; i++) {
            int d = dist_tbl[p.h[i]][goal.s[i]][p.s[i]];
            if (d >= 90) return 999;
            if (d == 1 && (typ(p.h[i]) >= B && typ(p.h[i]) <= Q) && (lineTo[p.s[i]][goal.s[i]] & pocc)) d = 2;
            h += d;
        }
        return h;
    };
    std::unordered_map<uint64_t, int> best_g;
    std::vector<uint64_t> states = {encode_pos(start)};
    best_g[states[0]] = 0;
    using Node = std::tuple<int,int,int>;
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;
    pq.push({2 * heuristic(start), 0, 0});
    Position cur = start;
    int exp = 0, best_h = 999;
    while (!pq.empty() && exp < 50000) {
        auto [pr, g, idx] = pq.top(); pq.pop();
        uint64_t co = states[idx];
        if (g > best_g[co]) continue;
        exp++;
        uint64_t tmp = co;
        for (int i = n0 - 1; i >= 0; i--) { cur.s[i] = tmp & 63; tmp >>= 6; }
        cur.t = (int)(tmp & 1);
        int ch = heuristic(cur);
        if (ch < best_h) { best_h = ch; std::cout << "exp=" << exp << " g=" << g << " h=" << ch << " " << cur.to_fen() << "\n"; }
        U occ = cur.occ(); int t = cur.t, mover = 1 - t;
        for (int j = 0; j < n0; j++) {
            if (col(cur.h[j]) != mover || cur.locked(j)) continue;
            int a = cur.s[j];
            U poss = (typ(cur.h[j]) == P) ? ((a + (mover ? 8 : -8) >= 8 && a + (mover ? 8 : -8) < 56 && dist_tbl[cur.h[j]][goal.s[j]][a + (mover ? 8 : -8)] < 90) ? (bit(a + (mover ? 8 : -8)) & ~occ) : 0ULL) : (att[cur.h[j]][a] & ~occ);
            while (poss) {
                int b0 = pop(poss);
                if (lineTo[a][b0] & occ) continue;
                U occ2 = occ ^ bit(a) ^ bit(b0);
                cur.s[j] = b0;
                bool good = true;
                for (int l = 0; l < n0; l++) if (col(cur.h[l]) == mover && hits(cur.h[l], cur.s[l], cur.s[t], occ2)) { good = false; break; }
                if (good) {
                    cur.t = mover;
                    uint64_t nco = encode_pos(cur);
                    int ng = g + 1;
                    if (nco == goal_code) { std::cout << "FOUND in exp=" << exp << " plies=" << ng << "!\n"; return 0; }
                    int nh = heuristic(cur);
                    if (ng + nh <= 84) {
                        auto it2 = best_g.find(nco);
                        if (it2 == best_g.end() || ng < it2->second) {
                            best_g[nco] = ng;
                            int nidx = states.size(); states.push_back(nco);
                            pq.push({ng + 4 * nh, ng, nidx});
                        }
                    }
                    cur.t = t;
                }
                cur.s[j] = a;
            }
        }
    }
    std::cout << "FAILED after exp=" << exp << " best_h=" << best_h << "\n";
}
