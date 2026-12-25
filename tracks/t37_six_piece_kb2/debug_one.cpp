#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
using namespace c6;

int main() {
    setup_tables();
    // Test BBbb_r0_545 vs 8/8/8/8/8/K7/1B6/kbBb4 b - - 0 1
    // Also test BBbr: 4k2r/b1K5/6B1/2B5/8/8/8/8 b k - 0 1
    Position f;
    f.n0 = 6; f.t = 1; f.rights = 0;
    f.h[0]=K; f.h[1]=k; f.h[2]=B; f.h[3]=B; f.h[4]=b; f.h[5]=b;
    f.s[0]=16; f.s[1]=0; f.s[2]=2; f.s[3]=9; f.s[4]=1; f.s[5]=3; // Ka3, ka1, Bc1, Bb2, bb1, bd1
    std::cout << "FEN=" << f.to_fen() << " mating=" << f.mating() << " static=" << f.static_ok() << "\n";
    int nrev = 0;
    f.reverse([&](const Position &g){
        nrev++;
        if (nrev <= 10) std::cout << "  rev1: " << g.to_fen() << " n0=" << g.n0 << "\n";
        return false;
    }, true);
    std::cout << "total rev1=" << nrev << "\n";
    return 0;
}
