#ifdef NDEBUG
#error "Assertions must remain enabled (-UNDEBUG)"
#endif

#include "cr0_constructive_pairer.hpp"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <map>
#include <random>
#include <set>
#include <mutex>
#include <thread>
double omp_get_wtime(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
std::mutex record_mutex,sample_mutex;

using namespace clean_chess;
using namespace p2_03;

struct Frame {
    uint8_t p[4], r[4], qW, qB, kW, kB;
    int fW, fB;
};

[[maybe_unused]] static std::vector<Frame> build_all_16875_frames() {
    std::vector<Frame> frames;
    for (int p0 = 0; p0 < 4; ++p0)
    for (int p1 = 0; p1 < 4; ++p1)
    for (int p2 = 0; p2 < 4; ++p2)
    for (int p3 = 0; p3 < 4; ++p3) {
        int cW = (p0 >= 2) + (p1 >= 2), cB = (p2 >= 2) + (p3 >= 2);
        int tW = (p0 == 2) + (p1 == 2) + (p2 == 2) + (p3 == 2);
        int tB = (p0 == 3) + (p1 == 3) + (p2 == 3) + (p3 == 3);
        int fW = (2 - cB) - tW, fB = (2 - cW) - tB;
        if (fW < 0 || fB < 0) continue;
        int rc0 = p0 == 0 ? 2 : (p0 == 1 ? 3 : 1);
        int rc1 = p1 == 0 ? 2 : (p1 == 1 ? 3 : 1);
        int rc2 = p2 == 0 ? 2 : (p2 == 1 ? 3 : 1);
        int rc3 = p3 == 0 ? 2 : (p3 == 1 ? 3 : 1);
        for (int qW = 0; qW < 2; ++qW)
        for (int qB = 0; qB < 2; ++qB)
        for (int r0 = 0; r0 < rc0; ++r0)
        for (int r1 = 0; r1 < rc1; ++r1)
        for (int r2 = 0; r2 < rc2; ++r2)
        for (int r3 = 0; r3 < rc3; ++r3)
        for (int kW = 0; kW <= qW; ++kW)
        for (int kB = 0; kB <= qB; ++kB) {
            frames.push_back({{(uint8_t)p0,(uint8_t)p1,(uint8_t)p2,(uint8_t)p3},
                              {(uint8_t)r0,(uint8_t)r1,(uint8_t)r2,(uint8_t)r3},
                              (uint8_t)qW,(uint8_t)qB,(uint8_t)kW,(uint8_t)kB,fW,fB});
        }
    }
    assert(frames.size() == 16875);
    return frames;
}

[[maybe_unused]] static Position build_frame_pos(const Frame& fr) {
    Position p = Position::empty();
    p.castling = CR_NONE;
    p.ep_square = NO_SQ;
    for (int f = 1; f <= 6; ++f) {
        p.put_piece(8 + f, WHITE, PAWN);
        p.put_piece(48 + f, BLACK, PAWN);
    }
    p.put_piece(C1, WHITE, BISHOP); p.put_piece(F1, WHITE, BISHOP);
    p.put_piece(C8, BLACK, BISHOP); p.put_piece(F8, BLACK, BISHOP);
    if (fr.qW == 0) { p.put_piece(D1, WHITE, QUEEN); p.put_piece(E1, WHITE, KING); }
    else p.put_piece(fr.kW == 0 ? E1 : D1, WHITE, KING);
    if (fr.qB == 0) { p.put_piece(D8, BLACK, QUEEN); p.put_piece(E8, BLACK, KING); }
    else p.put_piece(fr.kB == 0 ? E8 : D8, BLACK, KING);
    for (int w = 0; w < 4; ++w) {
        const auto& g = WINGS[w];
        int pw = fr.p[w], rw = fr.r[w];
        if (pw == 0) {
            p.put_piece(g.ph, g.own, PAWN);
            p.put_piece(rw == 0 ? g.corner : g.adj, g.own, ROOK);
        } else if (pw == 1) {
            p.put_piece(g.pp, g.own, PAWN);
            p.put_piece(rw == 0 ? g.corner : (rw == 1 ? g.adj : g.ph), g.own, ROOK);
        } else {
            p.put_piece(g.psl, g.own, PAWN);
            p.put_piece(g.adj, g.own, ROOK);
            p.put_piece(g.corner, pw == 2 ? WHITE : BLACK, KNIGHT);
        }
    }
    return p;
}
