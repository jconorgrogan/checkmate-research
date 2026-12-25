#include "audit6.h"
struct Aim { U moves[3]; int dist; };
Aim prep[13][64][64];
void aimsetup() {
    const auto &tb = T();
    for (int h = 1; h <= 12; h++) for (int d = 0; d < 64; d++) {
        auto p0 = prep[h][d]; int ds[64]; fill(ds, ds+64, 99); ds[d] = 0; U m = bit(d);
        for (int z = 1; z < 10; z++) { U a = m; while (a) { int v = pop(a); m |= tb.att[h][v]; } for (int i = 0; i < 64; i++) if (m & bit(i)) ds[i] = min(ds[i], z); }
        for (int i = 0; i < 64; i++) {
            p0[i].moves[0] = p0[i].moves[1] = p0[i].moves[2] = 0;
            if (typ(h) == P) {
                int diff = (i - d) * (h == P ? 1 : -1);
                p0[i].dist = (diff < 0 || diff % 8) ? 99 : (diff / 8);
                if (diff > 0 && diff % 8 == 0 && (bit(i) & PAWN_MASK)) p0[i].moves[0] = bit(i + (h == P ? -8 : 8));
            } else {
                p0[i].dist = ds[i]; U z = tb.att[h][i];
                while (z) { int v = pop(z); p0[i].moves[ds[v] - ds[i] + 1] |= bit(v); }
            }
        }
    }
}
uint64_t encode_state(const Position &g) {
    uint64_t z = g.t; for (int i = 0; i < g.n0; i++) z = (z << 6) | uint64_t(g.s[i]); return z;
}
int fuel; uint64_t stack0[100];
int rec(Position &f, const Position &gf, Aim *a[10], uint64_t co, U occ, int d, int score, int maxd, bool trace) {
    const auto &tb = T();
    if (score == 0 && f.t == gf.t) return 0;
    if (d >= 64 || fuel <= 0) return -1;
    for (int j = d - 4; j >= 0; j -= 2) if (stack0[j] == co) return -1;
    stack0[d] = co; --fuel;
    int t = f.t, mover = 1 - t;
    for (int kind = 0; kind < 3; kind++) {
        for (int j = f.n0 - 1; j >= 0; j--) {
            if (col(f.h[j]) != mover) continue;
            int sq = f.s[j];
            U poss = a[j][sq].moves[kind] & ~occ;
            while (poss) {
                int b0 = pop(poss);
                if (tb.lineTo[sq][b0] & occ) continue;
                U occ2 = occ ^ bit(sq) ^ bit(b0);
                f.s[j] = b0;
                bool good = true;
                for (int l = 0; l < f.n0; l++) if (col(f.h[l]) == mover && hits(f.h[l], f.s[l], f.s[t], occ2)) { good = false; break; }
                if (good) {
                    if (trace) cout << "d=" << d << " fuel=" << fuel << " kind=" << kind << " " << TYPES[f.h[j]] << sq_str(sq) << "->" << sq_str(b0) << " sc=" << score+kind-1 << "\n";
                    f.t = mover;
                    uint64_t code = co ^ (uint64_t(sq ^ b0) << ((f.n0 - j - 1) * 6)) ^ (1ULL << (6 * f.n0));
                    int r0 = rec(f, gf, a, code, occ2, d + 1, score + kind - 1, maxd, trace);
                    f.s[j] = sq; f.t = t;
                    if (r0 >= 0) return r0 + 1;
                    if (fuel <= 0) return -1;
                }
                f.s[j] = sq;
            }
        }
    }
    return -1;
}
int main() {
    aimsetup();
    Position f; f.n0 = 6; f.t = 1; f.rights = 0;
    f.h[0]=K; f.s[0]=sq_num("c1");
    f.h[1]=k; f.s[1]=sq_num("a1");
    f.h[2]=B; f.s[2]=sq_num("b2");
    f.h[3]=p; f.s[3]=sq_num("a2");
    f.h[4]=p; f.s[4]=sq_num("f2");
    f.h[5]=n; f.s[5]=sq_num("f1");
    uint64_t fsig = sig6(f);
    ifstream in("/Users/computer/checkmate-work/tracks/t16_six_piece/prefixes_KB.txt");
    string ln;
    while (getline(in, ln)) {
        int clk; auto g = read_prefix_game(ln, clk);
        if (sig6(g) == fsig) {
            Aim *a[10]; int sc = 0;
            for (int j = 0; j < 6; j++) { a[j] = prep[g.h[j]][g.s[j]]; sc += a[j][f.s[j]].dist; }
            fuel = 80;
            int r = rec(f, g, a, encode_state(f), f.occ(), 0, sc, 88, true);
            cout << "Result with fuel=80: " << r << " rem_fuel=" << fuel << "\n";
        }
    }
}
