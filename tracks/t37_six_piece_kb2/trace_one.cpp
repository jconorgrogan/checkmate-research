#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <unordered_map>

using namespace c6;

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
bool has_quiet_rev(const Position &f) {
    U occ = f.occ(); int t = f.t, mover = 1 - t;
    for (int j = 0; j < f.n0; j++) {
        if (col(f.h[j]) != mover || f.locked(j)) continue;
        int a = f.s[j];
        U poss = (typ(f.h[j]) == P) ? ((a + (mover ? 8 : -8) >= 8 && a + (mover ? 8 : -8) < 56) ? (bit(a + (mover ? 8 : -8)) & ~occ) : 0ULL) : (att[f.h[j]][a] & ~occ);
        while (poss) {
            int b0 = pop(poss);
            if (lineTo[a][b0] & occ) continue;
            U occ2 = occ ^ bit(a) ^ bit(b0);
            Position g = f; g.s[j] = b0;
            bool bad = false;
            for (int l = 0; l < g.n0; l++) if (col(g.h[l]) == mover && hits(g.h[l], g.s[l], g.s[t], occ2)) { bad = true; break; }
            if (!bad) return true;
        }
    }
    return false;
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
    Position f = from_fen("8/8/8/8/8/8/5KPk/1B3N1b b - - 0 1");
    std::cout << "Start: " << f.to_fen() << "\n";
    f.reverse([&](const Position &g1) {
        if (g1.n0 > 7) return false;
        std::cout << "  d1: " << g1.to_fen() << " n0=" << g1.n0 << " qrev=" << has_quiet_rev(g1) << "\n";
        int c2 = 0;
        g1.reverse([&](const Position &g2) {
            if (c2 < 5 && g2.n0 <= 7) std::cout << "    d2: " << g2.to_fen() << " n0=" << g2.n0 << " qrev=" << has_quiet_rev(g2) << "\n";
            c2++;
            return false;
        }, false);
        std::cout << "    total d2=" << c2 << "\n";
        return false;
    }, true);
}
