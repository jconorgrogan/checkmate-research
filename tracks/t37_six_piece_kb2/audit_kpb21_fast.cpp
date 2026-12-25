#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <unordered_set>

using namespace c6;

inline int ptok(const Position &f, int j) {
    int pc = f.h[j], sq = f.s[j];
    return pc * 16 + (typ(pc) == P ? (sq & 7) : typ(pc) == B ? (((sq >> 3) + (sq & 7)) & 1) : 0);
}
inline uint64_t psig(Position f) {
    int tags[8];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = ptok(f, j);
        for (int i = j; i > 2 && tags[i] < tags[i - 1]; i--) {
            std::swap(tags[i], tags[i - 1]); std::swap(f.s[i], f.s[i - 1]); std::swap(f.h[i], f.h[i - 1]);
        }
    }
    uint64_t ans = 0;
    for (int i = 2; i < f.n0; i++) ans = (ans << 8) + tags[i];
    return ans;
}
std::string sig_to_str(uint64_t sg, int n_nonk) {
    std::vector<std::string> toks;
    for (int i = n_nonk - 1; i >= 0; i--) {
        int t = (sg >> (8 * i)) & 255;
        int pc = t >> 4, sub = t & 15;
        std::string s(1, TYPES[pc]);
        if (typ(pc) == P) s += char('a' + sub);
        else if (typ(pc) == B) s += (sub ? 'L' : 'D');
        toks.push_back(s);
    }
    std::sort(toks.begin(), toks.end());
    std::string out = "r0:";
    for (size_t i = 0; i < toks.size(); i++) { if (i) out += ","; out += toks[i]; }
    return out;
}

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

bool is_corner_pocket(const Position &f) {
    int bd[64] = {};
    for (int j = 0; j < f.n0; j++) bd[f.s[j]] = f.h[j];
    if (bd[0] == b && bd[9] == P) return true;
    if (bd[7] == b && bd[14] == P) return true;
    if (bd[56] == B && bd[49] == p) return true;
    if (bd[63] == B && bd[54] == p) return true;
    return false;
}

int main() {
    setup_tables();
    std::string base = "/Users/computer/checkmate-work/extracted/Checkmate-Bounds/Prior/Checkmate-Ledger/Prior/Checkmate-First-Principles/Small/Checkmate-Five/prefixes/";
    std::vector<std::string> files = {"biggergames", "full", "smaller"};
    std::unordered_set<uint64_t> have_home6;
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
            std::istringstream ss(mvstr); std::string mv;
            FastBoard fb; fb.init();
            while (ss >> mv) fb.play(mv);
            if (fb.clock > 50 || fb.rights != 0) continue;
            Position g = fb.to_pos();
            if (g.n0 != 6 && g.n0 != 7) continue;
            if (g.chk(g.t) || is_corner_pocket(g)) continue;
            bool has_wRQ = false; int nw = 0;
            for (int j = 2; j < g.n0; j++) {
                if (col(g.h[j]) == 0) { nw++; if (g.h[j] == R || g.h[j] == Q) has_wRQ = true; }
            }
            if (has_wRQ || nw < 2) continue;
            pout << ln << "\n";
            kept++;
            if (g.n0 == 6 && pawns_are_home(g)) have_home6.insert(psig(g));
        }
    }
    pout.close();
    std::cout << "Cleanly wrote " << kept << " CF5 prefixes (" << have_home6.size() << " home6 sigs).\n";

    std::vector<std::string> invs = {
        "PPBp", "PPBn", "PPBb", "PPBr", "PPBq",
        "PNBp", "PNBn", "PNBb", "PNBr", "PNBq",
        "PBBp", "PBBn", "PBBb", "PBBr", "PBBq",
        "PPPB", "PPNB", "PPBB", "PNNB", "PNBB", "PBBB"
    };

    std::unordered_map<uint64_t, long long> miss_counts;
    long long tot = 0, cov = 0;
    for (const auto &id : invs) {
        int nw = 0; for (char ch : id) if (ch >= 'A' && ch <= 'Z') nw++;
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
                tot++;
                uint64_t sg = psig(f);
                if (have_home6.count(sg)) cov++;
                else miss_counts[sg]++;
            }
        }
    }

    std::ofstream mout("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/missing_kpb21_sigs.txt");
    for (const auto &[sg, cnt] : miss_counts) mout << sig_to_str(sg, 4) << " " << cnt << "\n";
    std::cout << "Total kpb21 records: " << tot << " (expected 56927066)"
              << " | covered by CF5 home6: " << cov << " (" << (100.0 * cov / tot) << "%)\n"
              << "Missing home6 sigs to build: " << miss_counts.size() << "\n";
    return 0;
}
