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
    uint64_t s1 = canonical_sig(start), s2 = canonical_sig(goal);
    std::cout << "s1=" << s1 << " s2=" << s2 << " eq=" << (s1==s2) << "\n";
    for (int i = 0; i < start.n0; i++) {
        std::cout << "  i=" << i << " h=" << TYPES[start.h[i]] << " start=" << sq_name(start.s[i])
                  << " goal=" << sq_name(goal.s[i]) << " dist=" << dist_tbl[start.h[i]][goal.s[i]][start.s[i]] << "\n";
    }
    // Check reverse moves from 8/8/4Pk2/7K/8/B6B/8/B7 b!
    Position mate = from_fen("8/8/4Pk2/7K/8/B6B/8/B7 b - - 0 1");
    std::cout << "mate static_ok=" << mate.static_ok() << "\n";
    mate.reverse([&](const Position &g1) {
        std::cout << "g1: " << g1.to_fen() << " n0=" << g1.n0 << " ep=" << g1.ep << " static=" << g1.static_ok() << "\n";
        g1.reverse([&](const Position &g2) {
            std::cout << "  g2: " << g2.to_fen() << " n0=" << g2.n0 << " ep=" << g2.ep << " static=" << g2.static_ok() << "\n";
            g2.reverse([&](const Position &g3) {
                std::cout << "    g3: " << g3.to_fen() << " n0=" << g3.n0 << " ep=" << g3.ep << " static=" << g3.static_ok() << "\n";
                return false;
            }, false);
            return false;
        }, false);
        return false;
    }, true);
}
