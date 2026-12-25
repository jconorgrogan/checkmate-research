#include "chess6.hpp"
#include <omp.h>
#include <fstream>
#include <sstream>
#include <map>

using namespace c6;

struct CalibStats {
    long long geometric = 0;
    long long fail1 = 0, fail2 = 0, fail3 = 0, fail4 = 0;
    long long corner_now = 0, corner_pred = 0;
    long long per_winner = 0, retained_rights = 0, boards_per_winner = 0;
    long long strict_ep_diff = 0;
};

CalibStats run_five(const std::string &id) {
    int x = TYPES.find(id[0]), y = TYPES.find(id[1]), z = TYPES.find(id[2]);
    U xs0 = typ(x) == P ? PAWN_MASK : ~0ULL;
    U ys0 = typ(y) == P ? PAWN_MASK : ~0ULL;
    U zs0 = typ(z) == P ? PAWN_MASK : ~0ULL;

    CalibStats total;
    #pragma omp parallel
    {
        CalibStats loc;
        Position f;
        f.n0 = 5;
        f.h[0] = K; f.h[1] = k;
        f.h[2] = x; f.h[3] = y; f.h[4] = z;

        #pragma omp for schedule(dynamic, 1)
        for (int c = 0; c < 64; c++) {
            f.s[1] = c;
            U xs = xs0 & ~bit(c);
            if (col(y)) xs &= checks[x][c];
            while (xs) {
                int i = pop(xs);
                f.s[2] = i;
                U ys = ys0 & ~(bit(c) | bit(i));
                if (x == y) ys &= ~(bit(i) | (bit(i) - 1));
                if (col(z) && !col(y) && !(checks[x][c] & bit(i))) ys &= checks[y][c];
                while (ys) {
                    int j = pop(ys);
                    f.s[3] = j;
                    U zs = zs0 & ~(bit(c) | bit(i) | bit(j));
                    if (y == z) zs &= ~(bit(j) | (bit(j) - 1));
                    if (!col(z) && !(checks[x][c] & bit(i)) && !(checks[y][c] & bit(j))) zs &= checks[z][c];
                    while (zs) {
                        int l = pop(zs);
                        f.s[4] = l;
                        U trio = bit(i) | bit(j) | bit(l);
                        U attacked = cover_mask(x, i, bit(j) | bit(l))
                                   | (col(y) ? bit(j) : cover_mask(y, j, bit(i) | bit(l)))
                                   | (col(z) ? bit(l) : cover_mask(z, l, bit(i) | bit(j)));
                        if (!(attacked & bit(c))) continue;
                        U kings = ~(trio | bit(c) | att[k][c]);
                        U open = att[k][c] & ~attacked;
                        while (open && kings) kings &= att[K][pop(open)];
                        while (kings) {
                            int a = pop(kings);
                            f.s[0] = a;
                            if (!f.mating()) continue;
                            int possible = 0;
                            for (int q = 2; q < 5; q++) possible |= piece_rights(f.s[0], f.s[1], f.h[q], f.s[q]);
                            for (int h = possible;; h = (h - 1) & possible) {
                                f.rights = h;
                                loc.geometric++;
                                if (!f.chain_pure(4, false)) {
                                    int d = 4;
                                    while (d > 1 && !f.chain_pure(d - 1, false)) d--;
                                    if (d == 1) loc.fail1++;
                                    else if (d == 2) loc.fail2++;
                                    else if (d == 3) loc.fail3++;
                                    else if (d == 4) loc.fail4++;
                                } else {
                                    if (f.corner_trap_only()) {
                                        loc.corner_now++;
                                    } else if (!f.viable_corner(1)) {
                                        loc.corner_pred++;
                                    } else {
                                        loc.per_winner++;
                                        if (h == 0) loc.boards_per_winner++;
                                        else loc.retained_rights++;
                                        if (!f.chain_with_static(4, true)) loc.strict_ep_diff++;
                                    }
                                }
                                if (!h) break;
                            }
                        }
                    }
                }
            }
        }
        #pragma omp critical
        {
            total.geometric += loc.geometric;
            total.fail1 += loc.fail1;
            total.fail2 += loc.fail2;
            total.fail3 += loc.fail3;
            total.fail4 += loc.fail4;
            total.corner_now += loc.corner_now;
            total.corner_pred += loc.corner_pred;
            total.per_winner += loc.per_winner;
            total.retained_rights += loc.retained_rights;
            total.boards_per_winner += loc.boards_per_winner;
            total.strict_ep_diff += loc.strict_ep_diff;
        }
    }
    return total;
}

int main() {
    setup_tables();
    std::ifstream ref("/Users/computer/checkmate-work/extracted/Checkmate-Bounds/Prior/Checkmate-Ledger/Prior/Checkmate-First-Principles/Small/Checkmate-Five/material.csv");
    assert(ref.is_open());
    std::string line;
    std::getline(ref, line);
    std::map<std::string, std::array<long long, 10>> expected;
    while (std::getline(ref, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string id, tok;
        std::getline(ss, id, ',');
        std::array<long long, 10> vals{};
        for (int i = 0; i < 10; i++) {
            std::getline(ss, tok, ',');
            vals[i] = std::stoll(tok);
        }
        expected[id] = vals;
    }

    std::vector<std::string> tests = {
        "BBp", "BBn", "BBb", "BBr", "BBq",
        "NBp", "NBn", "NBb", "NBr", "NBq",
        "PBp", "PBn", "PBb", "PBr", "PBq",
        "PBB", "PBR", "BBR"
    };

    int failures = 0;
    for (const auto &id : tests) {
        auto st = run_five(id);
        auto &ex = expected.at(id);
        std::array<long long, 10> got = {
            st.geometric, st.fail1, st.fail2, st.fail3, st.fail4,
            st.corner_now, st.corner_pred, st.per_winner, st.retained_rights, st.boards_per_winner
        };
        bool ok = (got == ex);
        if (!ok) failures++;
        std::cout << (ok ? "PASS " : "FAIL ") << id
                  << " geom=" << st.geometric
                  << " f1=" << st.fail1 << " f2=" << st.fail2 << " f3=" << st.fail3 << " f4=" << st.fail4
                  << " c0=" << st.corner_now << " c1=" << st.corner_pred
                  << " win=" << st.per_winner << " rights=" << st.retained_rights
                  << " boards=" << st.boards_per_winner
                  << " strict_ep_diff=" << st.strict_ep_diff << "\n";
        if (!ok) {
            std::cout << "  EXP: ";
            for (auto v : ex) std::cout << v << " ";
            std::cout << "\n  GOT: ";
            for (auto v : got) std::cout << v << " ";
            std::cout << "\n";
        }
    }
    std::cout << "Total calibration tests: " << tests.size() << ", failures: " << failures << "\n";
    return failures ? 1 : 0;
}
