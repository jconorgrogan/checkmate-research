#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <unordered_map>

using namespace c6;

struct FastBoard {
    int b[64]; int king[2]; int rights; int t; int clock;
    void init() {
        std::memset(b, 0, sizeof(b));
        const char *backW = "RNBQKBNR", *backB = "rnbqkbnr";
        for (int f = 0; f < 8; f++) {
            b[f] = TYPES.find(backW[f]); b[8 + f] = P; b[48 + f] = p; b[56 + f] = TYPES.find(backB[f]);
        }
        king[0] = 4; king[1] = 60; rights = 15; t = 0; clock = 0;
    }
    static int wing(int sq) { return sq == 0 ? 1 : sq == 7 ? 2 : sq == 56 ? 4 : sq == 63 ? 8 : 0; }
    void play(const std::string &m) {
        int s = parse_sq(m, 0), d = parse_sq(m, 2);
        int pc = b[s]; bool cap = (b[d] != 0);
        if (typ(pc) == P && (s & 7) != (d & 7) && !cap) { b[(s & 56) | (d & 7)] = 0; cap = true; }
        clock = (!cap && typ(pc) != P) ? clock + 1 : 0;
        if (typ(pc) == K && std::abs((s & 7) - (d & 7)) == 2) {
            int rf = (d > s ? 7 : 0) + (t ? 56 : 0), rt = (s + d) / 2;
            b[rt] = b[rf]; b[rf] = 0;
        }
        rights &= ~(wing(s) | wing(d));
        if (typ(pc) == K) { king[t] = d; rights &= (t ? 3 : 12); }
        if (m.size() == 5) {
            char pr = m[4];
            if (t == 0 && pr >= 'a' && pr <= 'z') pr = char(pr - 'a' + 'A');
            if (t == 1 && pr >= 'A' && pr <= 'Z') pr = char(pr - 'A' + 'a');
            pc = TYPES.find(pr);
        }
        b[s] = 0; b[d] = pc; t ^= 1;
    }
    Position to_pos() const {
        Position f; f.t = t; f.rights = rights; f.n0 = 2; f.h[0] = K; f.h[1] = k;
        f.s[0] = king[0]; f.s[1] = king[1];
        for (int sq = 0; sq < 64; sq++) if (b[sq] && typ(b[sq]) != K) { f.h[f.n0] = b[sq]; f.s[f.n0] = sq; f.n0++; }
        return f;
    }
};

bool is_corner_pocket(const Position &f) {
    int bd[64] = {};
    for (int j = 0; j < f.n0; j++) bd[f.s[j]] = f.h[j];
    if (bd[0] == b && bd[9] == P) return true;
    if (bd[7] == b && bd[14] == P) return true;
    if (bd[56] == B && bd[49] == p) return true;
    if (bd[63] == B && bd[54] == p) return true;
    return false;
}

bool pawns_are_home(const Position &g) {
    int wp_cnt[8] = {}, bp_cnt[8] = {};
    for (int j = 2; j < g.n0; j++) {
        if (g.h[j] == P) wp_cnt[g.s[j] & 7]++;
        if (g.h[j] == p) bp_cnt[g.s[j] & 7]++;
    }
    for (int j = 2; j < g.n0; j++) {
        int fl = g.s[j] & 7, rk = g.s[j] >> 3;
        if (g.h[j] == P) {
            if (wp_cnt[fl] == 1 && rk != 1) return false;
            if (wp_cnt[fl] == 2 && rk != 1 && rk != 2) return false;
            if (wp_cnt[fl] == 3 && rk != 1 && rk != 2 && rk != 3) return false;
        }
        if (g.h[j] == p) {
            if (bp_cnt[fl] == 1 && rk != 6) return false;
            if (bp_cnt[fl] == 2 && rk != 6 && rk != 5) return false;
        }
    }
    return true;
}

std::string desc_sig(const Position &f) {
    std::vector<std::string> toks;
    for (int j = 2; j < f.n0; j++) {
        int pc = f.h[j], sq = f.s[j];
        std::string s; s += TYPES[pc];
        if (typ(pc) == P) s += char('a' + (sq & 7));
        else if (typ(pc) == B) s += (((sq >> 3) + (sq & 7)) & 1) ? 'L' : 'D';
        toks.push_back(s);
    }
    std::sort(toks.begin(), toks.end());
    std::string out = "r0:";
    for (size_t i = 0; i < toks.size(); i++) { if (i) out += ","; out += toks[i]; }
    return out;
}

int main() {
    setup_tables();
    std::string base = "/Users/computer/checkmate-work/extracted/Checkmate-Bounds/Prior/Checkmate-Ledger/Prior/Checkmate-First-Principles/Small/Checkmate-Five/prefixes/";
    std::vector<std::string> files = {"biggergames", "full", "smaller"};

    std::set<std::string> have_home6;
    std::set<std::string> seen_moves;
    std::ofstream pout("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_kpb_cf5.txt");
    int kept = 0;

    for (const auto &fn : files) {
        std::ifstream in(base + fn);
        std::string ln;
        while (std::getline(in, ln)) {
            if (ln.empty()) continue;
            auto sp = ln.find(' ');
            if (sp == std::string::npos) continue;
            std::string mvstr = ln.substr(sp + 1);
            if (!seen_moves.insert(mvstr).second) continue;

            std::istringstream ss(mvstr);
            std::string mv;
            FastBoard fb; fb.init();
            while (ss >> mv) fb.play(mv);
            if (fb.clock > 50 || fb.rights != 0) continue;
            Position g = fb.to_pos();
            if (g.n0 != 6 && g.n0 != 7) continue;
            if (g.chk(g.t) || is_corner_pocket(g)) continue;

            // Keep if White has NO R or Q (useful for all K+P+B+... w=2,3,4 and their 7p capture/promo predecessors!)
            bool has_wRQ = false;
            int nw = 0;
            for (int j = 2; j < g.n0; j++) {
                if (col(g.h[j]) == 0) {
                    nw++;
                    if (g.h[j] == R || g.h[j] == Q) has_wRQ = true;
                }
            }
            if (has_wRQ || nw < 2) continue;
            pout << ln << "\n";
            kept++;
            if (g.n0 == 6 && pawns_are_home(g)) {
                have_home6.insert(desc_sig(g));
            }
        }
    }
    std::cout << "Extracted " << kept << " clean r0 6/7-piece K+{P,N,B}* prefixes from CF5 (" << have_home6.size() << " home-rank 6p sigs).\n";

    std::vector<std::string> invs = {
        "PPBp", "PPBn", "PPBb", "PPBr", "PPBq",
        "PNBp", "PNBn", "PNBb", "PNBr", "PNBq",
        "PBBp", "PBBn", "PBBb", "PBBr", "PBBq",
        "PPPB", "PPNB", "PPBB", "PNNB", "PNBB", "PBBB"
    };

    std::map<std::string, long long> need6;
    long long tot_pos = 0, cov_pos = 0;
    for (const auto &id : invs) {
        int nw = 0;
        for (char ch : id) if (ch >= 'A' && ch <= 'Z') nw++;
        std::string fname = "w" + std::to_string(nw) + "_" + id;
        std::ifstream in("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/surv_kpb21/" + fname + ".bin", std::ios::binary);
        assert(in.is_open());
        Position f; f.n0 = 6; f.t = 1; f.rights = 0;
        f.h[0] = K; f.h[1] = k;
        for (int q = 0; q < 4; q++) f.h[2 + q] = TYPES.find(id[q]);
        std::vector<uint64_t> buf(1 << 18);
        while (in) {
            in.read(reinterpret_cast<char *>(buf.data()), buf.size() * sizeof(uint64_t));
            size_t got = in.gcount() / sizeof(uint64_t);
            for (size_t idx = 0; idx < got; idx++) {
                uint64_t code = buf[idx];
                for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
                tot_pos++;
                std::string ds = desc_sig(f);
                if (have_home6.count(ds)) cov_pos++;
                else need6[ds]++;
            }
        }
    }

    std::ofstream mout("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/missing_kpb21_sigs.txt");
    for (const auto &[k, v] : need6) mout << k << " " << v << "\n";
    std::cout << "Total kpb21 positions: " << tot_pos
              << " | already covered by CF5 home-rank 6p: " << cov_pos
              << " (" << (100.0 * cov_pos / tot_pos) << "%)\n"
              << "Missing home-rank 6p sigs to build: " << need6.size() << "\n";
    return 0;
}
