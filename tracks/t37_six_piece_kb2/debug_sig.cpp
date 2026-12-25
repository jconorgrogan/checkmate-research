#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <unordered_map>

using namespace c6;

// Minimal copy of prove6's canonical_sig + check why BNpr and BBpb failed!
inline int piece_token(const Position &f, int j) {
    int pc = f.h[j], sq = f.s[j];
    return pc * 16 + (typ(pc) == P ? (sq & 7) : typ(pc) == B ? (((sq >> 3) + (sq & 7)) & 1) : f.locked(j) ? (sq & 7) + 1 : 0);
}
inline uint64_t canonical_sig(Position &f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = piece_token(f, j);
        for (int i = j; i > 2 && (tags[i] < tags[i - 1] || (tags[i] == tags[i - 1] && f.s[i] < f.s[i - 1])); i--) {
            std::swap(tags[i], tags[i - 1]); std::swap(f.s[i], f.s[i - 1]); std::swap(f.h[i], f.h[i - 1]);
        }
    }
    uint64_t ans = f.rights;
    for (int i = 2; i < f.n0; i++) ans = (ans << 8) + tags[i];
    return ans;
}

int main() {
    setup_tables();
    // 1) BNpr: 4k2r/2K2p2/5N2/8/8/B7/8/8 b k - 0 1
    //    Kc7=50, ke8=60, Ba3=16, Nf6=45, pf7=53, rh8=63, rights=8
    Position f1;
    f1.n0 = 6; f1.t = 1; f1.rights = 8;
    f1.h[0]=K; f1.h[1]=k; f1.h[2]=B; f1.h[3]=N; f1.h[4]=p; f1.h[5]=r;
    f1.s[0]=50; f1.s[1]=60; f1.s[2]=16; f1.s[3]=45; f1.s[4]=53; f1.s[5]=63;
    std::cout << "BNpr: " << f1.to_fen() << " sig=" << canonical_sig(f1) << "\n";
    int c1 = 0;
    f1.reverse([&](const Position &g) {
        if (g.n0 == 7 && g.h[6] == n) {
            c1++;
            if (c1 <= 3) {
                Position gg = g;
                std::cout << "  rev1(n): " << g.to_fen() << " sig=" << canonical_sig(gg) << "\n";
            }
        }
        return false;
    }, true);
    std::cout << "  total rev1(n)=" << c1 << "\n";

    // Compare with prefix c1f7h8: 4k2r/5pN1/1K6/7n/8/8/8/2B5 b k - 0 30
    // Kb6=41, ke8=60, Bc1=2, Ng7=54, pf7=53, nh5=39, rh8=63, rights=8
    Position p1;
    p1.n0 = 7; p1.t = 1; p1.rights = 8;
    p1.h[0]=K; p1.h[1]=k; p1.h[2]=B; p1.h[3]=N; p1.h[4]=p; p1.h[5]=n; p1.h[6]=r;
    p1.s[0]=41; p1.s[1]=60; p1.s[2]=2; p1.s[3]=54; p1.s[4]=53; p1.s[5]=39; p1.s[6]=63;
    std::cout << "c1f7h8: " << p1.to_fen() << " sig=" << canonical_sig(p1) << "\n";
    for (int j = 2; j < 7; j++) {
        std::cout << "  p1[" << j << "]=" << TYPES[p1.h[j]] << sq_name(p1.s[j]) << " locked=" << p1.locked(j) << " tok=" << piece_token(p1, j) << "\n";
    }
    return 0;
}
