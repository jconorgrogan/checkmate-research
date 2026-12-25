#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <set>
#include <map>

using namespace c6;

// Minimal legal-move replayer matching Checkmate-Five/common.h (rank-major squares)
struct FastBoard {
    int b[64];
    int king[2];
    int rights;
    int t;
    int clock;
    void init() {
        std::memset(b, 0, sizeof(b));
        const char *backW = "RNBQKBNR";
        const char *backB = "rnbqkbnr";
        for (int f = 0; f < 8; f++) {
            b[f] = TYPES.find(backW[f]);
            b[8 + f] = P;
            b[48 + f] = p;
            b[56 + f] = TYPES.find(backB[f]);
        }
        king[0] = 4; king[1] = 60;
        rights = 15; t = 0; clock = 0;
    }
    static int wing(int sq) { return sq == 0 ? 1 : sq == 7 ? 2 : sq == 56 ? 4 : sq == 63 ? 8 : 0; }
    void play(const std::string &m) {
        int s = parse_sq(m, 0), d = parse_sq(m, 2);
        int pc = b[s];
        assert(pc != 0 && col(pc) == t);
        bool cap = (b[d] != 0);
        // Handle e.p. if ever present
        if (typ(pc) == P && (s & 7) != (d & 7) && !cap) {
            int ep_cap = (s & 56) | (d & 7);
            assert(b[ep_cap] != 0);
            b[ep_cap] = 0;
            cap = true;
        }
        clock = (!cap && typ(pc) != P) ? clock + 1 : 0;
        if (typ(pc) == K && std::abs((s & 7) - (d & 7)) == 2) {
            int r_from = (d > s ? 7 : 0) + (t ? 56 : 0);
            int r_to = (s + d) / 2;
            b[r_to] = b[r_from];
            b[r_from] = 0;
        }
        rights &= ~(wing(s) | wing(d));
        if (typ(pc) == K) { king[t] = d; rights &= (t ? 3 : 12); }
        if (m.size() == 5) {
            char pr = m[4];
            if (t == 0 && pr >= 'a' && pr <= 'z') pr = char(pr - 'a' + 'A');
            if (t == 1 && pr >= 'A' && pr <= 'Z') pr = char(pr - 'A' + 'a');
            pc = TYPES.find(pr);
        }
        b[s] = 0;
        b[d] = pc;
        t ^= 1;
    }
};

int main() {
    setup_tables();
    std::string base = "/Users/computer/checkmate-work/extracted/Checkmate-Bounds/Prior/Checkmate-Ledger/Prior/Checkmate-First-Principles/Small/Checkmate-Five/prefixes/";
    std::vector<std::string> files = {"biggergames", "full", "smaller"};
    std::map<std::string, int> mat_counts;
    int total_target6 = 0;
    std::set<std::string> target_invs;
    std::string defs = "pnbrq";
    for (std::string w : {"BB", "BN", "BP"})
        for (size_t i = 0; i < defs.size(); i++)
            for (size_t j = i; j < defs.size(); j++)
                target_invs.insert(w + defs[i] + defs[j]);

    const std::string worder = "BNPRQ";
    const std::string border = "pnbrq";

    for (const auto &fn : files) {
        std::ifstream in(base + fn);
        std::string line;
        int n6 = 0, n7 = 0, match6 = 0;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            std::istringstream ss(line);
            std::string label, mv;
            ss >> label;
            FastBoard fb;
            fb.init();
            while (ss >> mv) fb.play(mv);
            std::string ws, bs;
            for (int sq = 0; sq < 64; sq++) {
                int pc = fb.b[sq];
                if (!pc || typ(pc) == K) continue;
                if (col(pc) == 0) ws += TYPES[pc];
                else bs += TYPES[pc];
            }
            int n = 2 + ws.size() + bs.size();
            if (n == 6) n6++;
            if (n == 7) n7++;
            if (n == 6 && ws.size() == 2 && bs.size() == 2) {
                std::sort(ws.begin(), ws.end(), [&](char a, char b){ return worder.find(a) < worder.find(b); });
                std::sort(bs.begin(), bs.end(), [&](char a, char b){ return border.find(a) < border.find(b); });
                std::string inv = ws + bs;
                if (target_invs.count(inv)) {
                    mat_counts[inv]++;
                    match6++;
                    total_target6++;
                }
            }
        }
        std::cout << fn << ": n6=" << n6 << " n7=" << n7 << " matching_target6=" << match6 << "\n";
    }
    std::cout << "Total matching target 6-piece prefixes across Checkmate-Five: " << total_target6
              << " covering " << mat_counts.size() << "/45 inventories\n";
    for (const auto &[k, v] : mat_counts) {
        std::cout << "  " << k << ": " << v << "\n";
    }
    return 0;
}
