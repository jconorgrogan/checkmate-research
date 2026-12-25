#include <iostream>
#include <chrono>
#include <cassert>
#include "chess_core.hpp"

using namespace chess4;

uint64_t perft(Board& b, int depth) {
    if (depth == 0) return 1;
    Move moves[256];
    int n = b.gen_legal(moves);
    if (depth == 1) return n;
    uint64_t nodes = 0;
    Undo u;
    for (int i = 0; i < n; ++i) {
        b.push(moves[i], u);
        nodes += perft(b, depth - 1);
        b.pop(moves[i], u);
    }
    return nodes;
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    Board b;
    // 1. Standard startpos
    uint64_t exp_start[6] = {1, 20, 400, 8902, 197281, 4865609};
    for (int d = 1; d <= 5; ++d) {
        uint64_t got = perft(b, d);
        std::cout << "startpos perft(" << d << ") = " << got << " (exp " << exp_start[d] << ")\n";
        assert(got == exp_start[d]);
    }
    // 2. Kiwipete
    b.set_fen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    uint64_t exp_kiwi[5] = {1, 48, 2039, 97862, 4085603};
    for (int d = 1; d <= 4; ++d) {
        uint64_t got = perft(b, d);
        std::cout << "kiwipete perft(" << d << ") = " << got << " (exp " << exp_kiwi[d] << ")\n";
        assert(got == exp_kiwi[d]);
    }
    // 3. EP horizontal pin position
    b.set_fen("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1");
    uint64_t exp_ep[6] = {1, 14, 191, 2812, 43238, 674624};
    for (int d = 1; d <= 5; ++d) {
        uint64_t got = perft(b, d);
        std::cout << "ep_pin perft(" << d << ") = " << got << " (exp " << exp_ep[d] << ")\n";
        assert(got == exp_ep[d]);
    }
    // 4. Tricky promotions + castling position 4
    b.set_fen("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1");
    uint64_t got4 = perft(b, 4);
    std::cout << "pos4 perft(4) = " << got4 << " (exp 422333)\n";
    assert(got4 == 422333);

    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "ALL PERFT PASSED in " << sec << "s (~" << uint64_t((4865609 + 4085603 + 674624 + 422333) / sec) << " leaf-nodes/s single-thread!)\n";
    return 0;
}
