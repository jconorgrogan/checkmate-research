#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <unordered_map>

using namespace c6;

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
inline int bishop_pocket_mask(const Position &f) {
    int bd[64] = {};
    for (int j = 0; j < f.n0; j++) bd[f.s[j]] = f.h[j];
    int m = 0;
    if (bd[0] == b && bd[9] == P) m |= 1;
    if (bd[7] == b && bd[14] == P) m |= 2;
    if (bd[56] == B && bd[49] == p) m |= 4;
    if (bd[63] == B && bd[54] == p) m |= 8;
    if (bd[2] == B && bd[9] == P && bd[11] == P) m |= 16;
    if (bd[5] == B && bd[12] == P && bd[14] == P) m |= 32;
    if (bd[58] == b && bd[49] == p && bd[51] == p) m |= 64;
    if (bd[61] == b && bd[52] == p && bd[54] == p) m |= 128;
    return m;
}
Position from_fen(const std::string &fen) {
    Position f; f.n0 = 2; f.h[0] = K; f.h[1] = k; f.rights = 0; f.t = 1;
    int sq = 56;
    for (char c : fen) {
        if (c == ' ') break;
        if (c == '/') { sq -= 16; continue; }
        if (c >= '1' && c <= '8') { sq += c - '0'; continue; }
        int z = TYPES.find(c);
        if (typ(z) == K) f.s[col(z)] = sq;
        else { f.h[f.n0] = z; f.s[f.n0] = sq; f.n0++; }
        sq++;
    }
    return f;
}

int main() {
    setup_tables();
    std::ifstream pin("prefixes_kpb_v4.txt");
    std::string ln;
    std::unordered_map<uint64_t, std::vector<Position>> book;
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

    for (std::string fen : {
        "8/8/8/8/8/8/5KPk/1B3N1b b - - 0 1",
        "8/8/8/8/8/6B1/5KPk/1B5b b - - 0 1",
        "8/8/8/8/8/1B6/kPP5/b1K5 b - - 0 1",
        "7B/5B2/6P1/8/8/8/P7/k1K5 b - - 0 1",
        "8/8/4Pk2/7K/8/B6B/8/B7 b - - 0 1"
    }) {
        Position f = from_fen(fen);
        std::cout << "\n=== " << fen << " (pocket=" << bishop_pocket_mask(f) << ") ===\n";
        Position fc = f;
        uint64_t sg = canonical_sig(fc);
        std::cout << "  book[sig] size = " << book[sg].size() << "\n";
        for (const auto &g : book[sg]) {
            if (bishop_pocket_mask(g) == bishop_pocket_mask(f))
                std::cout << "    MATCH POCKET: " << g.to_fen() << " (pocket=" << bishop_pocket_mask(g) << ")\n";
        }
        int rcnt = 0, qcnt = 0;
        f.reverse([&](const Position &g) {
            rcnt++;
            if (g.n0 == f.n0) {
                qcnt++;
                if (qcnt <= 5) std::cout << "    quiet rev1: " << g.to_fen() << " static_ok=" << g.static_ok() << " chk(t)=" << g.chk(g.t) << "\n";
            }
            return false;
        }, true);
        std::cout << "  rev1 total=" << rcnt << " quiet=" << qcnt << "\n";
    }
}
