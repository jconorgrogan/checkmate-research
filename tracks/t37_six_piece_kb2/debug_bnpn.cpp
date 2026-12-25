#include "chess6.hpp"
#include <iostream>
using namespace c6;

int main() {
    setup_tables();
    // nBK5/k1N5/1p6/8/8/8/8/8 b - - 0 1
    // Kc8=58, ka7=48, Bb8=57, Nc7=50, pb6=41, na8=56
    Position f;
    f.n0 = 6; f.t = 1; f.rights = 0;
    f.h[0]=K; f.h[1]=k; f.h[2]=B; f.h[3]=N; f.h[4]=p; f.h[5]=n;
    f.s[0]=58; f.s[1]=48; f.s[2]=57; f.s[3]=50; f.s[4]=41; f.s[5]=56;
    std::cout << "FEN: " << f.to_fen() << " mating=" << f.mating() << " d4=" << f.chain_with_static(4, true) << "\n";
    f.reverse([&](const Position &g) {
        std::cout << "  rev1: " << g.to_fen() << " static=" << g.static_ok() << "\n";
        g.reverse([&](const Position &g2) {
            std::cout << "    rev2: " << g2.to_fen() << " static=" << g2.static_ok() << "\n";
            return false;
        }, false);
        return false;
    }, true);
    return 0;
}
