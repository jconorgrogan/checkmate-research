#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <unordered_map>

using namespace c6;
namespace fs = std::filesystem;

inline int ptok(const Position &f, int j) {
    int pc = f.h[j], sq = f.s[j];
    return pc * 16 + (typ(pc) == P ? (sq & 7) : typ(pc) == B ? (((sq >> 3) + (sq & 7)) & 1) : f.locked(j) ? (sq & 7) + 1 : 0);
}
inline uint64_t canonical_sig(Position &f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = ptok(f, j);
        for (int i = j; i > 2 && (tags[i] < tags[i - 1] || (tags[i] == tags[i - 1] && f.s[i] < f.s[i - 1])); i--) {
            std::swap(tags[i], tags[i - 1]); std::swap(f.s[i], f.s[i - 1]); std::swap(f.h[i], f.h[i - 1]);
        }
    }
    uint64_t ans = f.rights;
    for (int i = 2; i < f.n0; i++) ans = (ans << 8) + tags[i];
    return ans;
}
std::string make_spec(Position f) {
    std::vector<std::string> toks;
    for (int j = 2; j < f.n0; j++) {
        int pc = f.h[j], sq = f.s[j];
        std::string s(1, TYPES[pc]);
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
    std::unordered_map<uint64_t, std::vector<Position>> book;
    std::ifstream pin("prefixes_kpb_v6.txt");
    std::string ln;
    while (std::getline(pin, ln)) {
        if (ln.empty()) continue;
        std::istringstream ss(ln); std::string lbl, mv; ss >> lbl;
        int bd[64] = {}; const char *bw = "RNBQKBNR", *bb = "rnbqkbnr";
        for (int i = 0; i < 8; i++) { bd[i] = TYPES.find(bw[i]); bd[8+i]=P; bd[48+i]=p; bd[56+i]=TYPES.find(bb[i]); }
        int t = 0, rights = 15, king[2] = {4, 60};
        while (ss >> mv) {
            int s = parse_sq(mv, 0), d = parse_sq(mv, 2), pc = bd[s];
            if (typ(pc) == P && (s & 7) != (d & 7) && !bd[d]) bd[(s & 56) | (d & 7)] = 0;
            if (typ(pc) == K && std::abs((s & 7) - (d & 7)) == 2) {
                int rf = (d > s ? 7 : 0) + (t ? 56 : 0), rt = (s + d) / 2;
                bd[rt] = bd[rf]; bd[rf] = 0;
            }
            if (s == 0 || d == 0) rights &= ~1; if (s == 7 || d == 7) rights &= ~2;
            if (s == 56 || d == 56) rights &= ~4; if (s == 63 || d == 63) rights &= ~8;
            if (typ(pc) == K) { king[t] = d; rights &= (t ? 3 : 12); }
            if (mv.size() == 5) { char pr = mv[4]; if (t == 0 && pr >= 'a') pr -= 32; if (t == 1 && pr < 'a') pr += 32; pc = TYPES.find(pr); }
            bd[s] = 0; bd[d] = pc; t ^= 1;
        }
        Position f; f.t = t; f.rights = rights; f.n0 = 2; f.h[0] = K; f.h[1] = k; f.s[0] = king[0]; f.s[1] = king[1];
        for (int i = 0; i < 64; i++) if (bd[i] && typ(bd[i]) != K) { f.h[f.n0] = bd[i]; f.s[f.n0] = i; f.n0++; }
        if (f.n0 <= 8) book[canonical_sig(f)].push_back(f);
    }

    for (auto &ent : fs::directory_iterator("unres_kpb7")) {
        if (ent.path().extension() != ".bin" || fs::file_size(ent.path()) == 0) continue;
        std::string id = ent.path().stem().string().substr(3);
        std::ifstream in(ent.path(), std::ios::binary | std::ios::ate);
        size_t npos = in.tellg() / sizeof(uint64_t); in.seekg(0);
        std::vector<uint64_t> data(npos);
        in.read((char*)data.data(), npos * sizeof(uint64_t));
        int p0 = TYPES.find(id[0]), p1 = TYPES.find(id[1]), p2 = TYPES.find(id[2]), p3 = TYPES.find(id[3]);
        std::cout << "\n=== " << id << " (" << npos << ") ===\n";
        for (uint64_t code : data) {
            Position f; f.n0 = 6; f.t = 1;
            f.h[0] = K; f.h[1] = k; f.h[2] = p0; f.h[3] = p1; f.h[4] = p2; f.h[5] = p3;
            for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
            f.rights = (code >> 36) & 15;
            std::cout << "  " << f.to_fen() << "\n";
            // Print d1/d2 rev moves that have n0<=7
            int c1 = 0;
            f.reverse([&](const Position &g1) {
                if (g1.n0 <= 7 && (g1.n0 == 6 || g1.ep >= 0 || typ(g1.h[6]) == N)) {
                    if (c1 < 3) {
                        Position h1 = g1; uint64_t s1 = canonical_sig(h1);
                        std::cout << "    d1: " << g1.to_fen() << " [" << make_spec(g1) << "] bk=" << book[s1].size() << "\n";
                        int c2 = 0;
                        g1.reverse([&](const Position &g2) {
                            if (c2 < 2 && g2.n0 <= 7 && (g2.n0 == g1.n0 || typ(g2.h[g1.n0]) == N)) {
                                Position h2 = g2; uint64_t s2 = canonical_sig(h2);
                                std::cout << "      d2: " << g2.to_fen() << " [" << make_spec(g2) << "] bk=" << book[s2].size();
                                if (book[s2].size()) std::cout << " pref0=" << book[s2][0].to_fen();
                                std::cout << "\n";
                                c2++;
                            }
                            return false;
                        }, false);
                    }
                    c1++;
                }
                return false;
            }, true);
        }
    }
}
