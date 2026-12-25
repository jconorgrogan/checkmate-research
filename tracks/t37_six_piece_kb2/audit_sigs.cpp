#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <set>
#include <map>
#include <unordered_map>

using namespace c6;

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
    Position to_pos() const {
        Position f;
        f.t = t; f.rights = rights; f.n0 = 2;
        f.h[0] = K; f.h[1] = k;
        f.s[0] = king[0]; f.s[1] = king[1];
        for (int sq = 0; sq < 64; sq++) {
            int pc = b[sq];
            if (!pc || typ(pc) == K) continue;
            f.h[f.n0] = pc;
            f.s[f.n0] = sq;
            f.n0++;
        }
        return f;
    }
};

// Signature of a position for quiet routing (matches Checkmate-Five/common.h!)
int piece_token(const Position &f, int j) {
    int pc = f.h[j], sq = f.s[j];
    return pc * 16 + (typ(pc) == P ? (sq & 7) : typ(pc) == B ? (((sq >> 3) + (sq & 7)) & 1) : f.locked(j) ? (sq & 7) + 1 : 0);
}

uint64_t pos_sig(Position f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = piece_token(f, j);
        for (int i = j; i > 2 && tags[i] < tags[i - 1]; i--) {
            std::swap(tags[i], tags[i - 1]);
            std::swap(f.s[i], f.s[i - 1]);
            std::swap(f.h[i], f.h[i - 1]);
        }
    }
    uint64_t ans = f.rights;
    for (int i = 2; i < f.n0; i++) ans = (ans << 8) + tags[i];
    return ans;
}

std::string sig_str(Position f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = piece_token(f, j);
        for (int i = j; i > 2 && tags[i] < tags[i - 1]; i--) {
            std::swap(tags[i], tags[i - 1]);
            std::swap(f.s[i], f.s[i - 1]);
            std::swap(f.h[i], f.h[i - 1]);
        }
    }
    std::string out = "r" + std::to_string(f.rights) + ":";
    for (int j = 2; j < f.n0; j++) {
        int pc = f.h[j], sq = f.s[j];
        out += TYPES[pc];
        if (typ(pc) == P) out += char('a' + (sq & 7));
        else if (typ(pc) == B) out += (((sq >> 3) + (sq & 7)) & 1) ? 'L' : 'D';
        else if (f.locked(j)) out += std::string("@") + sq_name(sq);
        if (j + 1 < f.n0) out += ",";
    }
    return out;
}

int main() {
    setup_tables();
    std::string base = "/Users/computer/checkmate-work/extracted/Checkmate-Bounds/Prior/Checkmate-Ledger/Prior/Checkmate-First-Principles/Small/Checkmate-Five/prefixes/";
    std::vector<std::string> files = {"biggergames", "full", "smaller"};

    std::map<uint64_t, int> have6_count;
    std::map<uint64_t, std::string> have6_desc;
    std::set<std::string> seen_lines;
    std::ofstream out_p("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_from_cf5.txt");

    int kept_lines = 0;
    for (const auto &fn : files) {
        std::ifstream in(base + fn);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            auto sp = line.find(' ');
            if (sp == std::string::npos) continue;
            std::string moves_only = line.substr(sp + 1);
            if (!seen_lines.insert(moves_only).second) continue;

            std::istringstream ss(moves_only);
            std::string mv;
            FastBoard fb;
            fb.init();
            while (ss >> mv) fb.play(mv);
            if (fb.clock > 50) continue;
            Position p = fb.to_pos();
            if (p.n0 == 6 || p.n0 == 7) {
                // Keep ALL 6-piece and 7-piece prefixes where White has 0 castling rights and at most 2-3 non-kings!
                if ((p.rights & 3) != 0) continue;
                int nw = 0, nb = 0, wB = 0, wQ = 0, wR = 0;
                for (int j = 2; j < p.n0; j++) {
                    if (col(p.h[j]) == 0) {
                        nw++;
                        if (p.h[j] == B) wB++;
                        if (p.h[j] == Q) wQ++;
                        if (p.h[j] == R) wR++;
                    } else nb++;
                }
                // Useful for K+B+{B,N,P} vs K+2 (and predecessors with promotions P->B/N or captures restoring 1 enemy piece!)
                if (wQ == 0 && wR == 0 && nw <= 3 && nb <= 4) {
                    out_p << line << "\n";
                    kept_lines++;
                    if (p.n0 == 6 && nw == 2 && nb == 2) {
                        uint64_t sg = pos_sig(p);
                        have6_count[sg]++;
                        have6_desc[sg] = sig_str(p);
                    }
                }
            }
        }
    }
    std::cout << "Extracted " << kept_lines << " relevant 6/7-piece prefixes from Checkmate-Five.\n";

    // Now scan all 45 survivor files and collect all needed 6-piece signatures!
    std::vector<std::string> winners = {"BB", "BN", "BP"};
    std::string defs = "pnbrq";
    std::map<uint64_t, long long> need6_count;
    std::map<uint64_t, std::string> need6_desc;
    std::map<uint64_t, std::string> need6_inv;

    for (const auto &w : winners) {
        for (size_t i = 0; i < defs.size(); i++) {
            for (size_t j = i; j < defs.size(); j++) {
                std::string id = w + defs[i] + defs[j];
                Position f;
                f.n0 = 6; f.t = 1;
                f.h[0] = K; f.h[1] = k;
                f.h[2] = TYPES.find(id[0]); f.h[3] = TYPES.find(id[1]);
                f.h[4] = TYPES.find(id[2]); f.h[5] = TYPES.find(id[3]);
                std::ifstream in("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/surv/" + id + ".bin", std::ios::binary);
                assert(in.is_open());
                std::vector<uint64_t> buf(1 << 18);
                while (in) {
                    in.read(reinterpret_cast<char *>(buf.data()), buf.size() * sizeof(uint64_t));
                    size_t got = in.gcount() / sizeof(uint64_t);
                    for (size_t idx = 0; idx < got; idx++) {
                        uint64_t code = buf[idx];
                        for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
                        f.rights = (code >> 36) & 15;
                        uint64_t sg = pos_sig(f);
                        auto &cnt = need6_count[sg];
                        if (cnt == 0) {
                            need6_desc[sg] = sig_str(f);
                            need6_inv[sg] = id;
                        }
                        cnt++;
                    }
                }
            }
        }
    }

    long long total_boards = 0, covered_boards = 0, missing_boards = 0;
    int covered_sigs = 0, missing_sigs = 0;
    std::ofstream miss("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/missing_sigs6.txt");
    for (const auto &[sg, cnt] : need6_count) {
        total_boards += cnt;
        if (have6_count.count(sg)) {
            covered_sigs++;
            covered_boards += cnt;
        } else {
            missing_sigs++;
            missing_boards += cnt;
            miss << need6_inv[sg] << " " << need6_desc[sg] << " " << cnt << "\n";
        }
    }
    std::cout << "Total unique 6-piece signatures needed: " << need6_count.size() << "\n";
    std::cout << "  Already covered by CF5: " << covered_sigs << " sigs (" << covered_boards << " / " << total_boards << " positions = "
              << (100.0 * covered_boards / total_boards) << "%)\n";
    std::cout << "  Missing from CF5:       " << missing_sigs << " sigs (" << missing_boards << " positions)\n";
    return 0;
}
