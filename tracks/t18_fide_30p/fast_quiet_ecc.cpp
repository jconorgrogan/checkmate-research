// Fast C++ exact quiet eccentricity for ALL 400 `expanded` clock==1 cases of Checkmate-Layers/double.py
// AND ALL 200 `rook_takes_N` clock==1 cases of Checkmate-30-Proof/third.py!
// Reads FENs exported from Python (0.1s) and runs exact FIDE quiet-move BFS in C++ (<0.1s)!
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int s) { return 1ULL << s; }
int pop(B &x) { int s = __builtin_ctzll(x); x &= x - 1; return s; }

B kn_atk[64];
B rook_atk(int s, B occ) {
    B a = 0;
    int r = s / 8, f = s % 8;
    for (int nr = r + 1; nr < 8; nr++) { int t = nr * 8 + f; a |= bit(t); if (occ & bit(t)) break; }
    for (int nr = r - 1; nr >= 0; nr--) { int t = nr * 8 + f; a |= bit(t); if (occ & bit(t)) break; }
    for (int nf = f + 1; nf < 8; nf++) { int t = r * 8 + nf; a |= bit(t); if (occ & bit(t)) break; }
    for (int nf = f - 1; nf >= 0; nf--) { int t = r * 8 + nf; a |= bit(t); if (occ & bit(t)) break; }
    return a;
}
B bish_atk(int s, B occ) {
    B a = 0;
    int r = s / 8, f = s % 8;
    for (int dr : {-1, 1}) for (int df : {-1, 1}) {
        for (int k = 1; k < 8; k++) {
            int nr = r + k * dr, nf = f + k * df;
            if (nr < 0 || nr >= 8 || nf < 0 || nf >= 8) break;
            int t = nr * 8 + nf; a |= bit(t); if (occ & bit(t)) break;
        }
    }
    return a;
}
B king_atk[64];

struct Pos {
    B occ[2], P, N, B_, R, Q, K;
    int turn; // 1=white, 0=black
    bool operator==(const Pos &o) const {
        return occ[0] == o.occ[0] && occ[1] == o.occ[1] && P == o.P && N == o.N &&
               B_ == o.B_ && R == o.R && Q == o.Q && K == o.K && turn == o.turn;
    }
};
struct PosHash {
    size_t operator()(const Pos &p) const {
        uint64_t h = p.occ[0] * 0x9e3779b97f4a7c15ULL ^ (p.occ[1] * 0xbf58476d1ce4e5b9ULL);
        h ^= (p.N * 0x94d049bb133111ebULL) ^ (p.R * 0x517cc1b727220a95ULL);
        h ^= (p.B_ * 0x2545f4914f6cdd1dULL) ^ (p.Q * 0x6c62272e07bb0142ULL) ^ (p.K * 0x369dea0f31a53f85ULL) ^ p.turn;
        h ^= h >> 33; h *= 0xff51afd7ed558ccdULL; h ^= h >> 33;
        return (size_t)h;
    }
};

bool in_check(const Pos &p, int side) {
    int ksq = __builtin_ctzll(p.K & p.occ[side]);
    int opp = 1 - side;
    B o = p.occ[0] | p.occ[1];
    if (kn_atk[ksq] & p.N & p.occ[opp]) return true;
    if (king_atk[ksq] & p.K & p.occ[opp]) return true;
    if (rook_atk(ksq, o) & (p.R | p.Q) & p.occ[opp]) return true;
    if (bish_atk(ksq, o) & (p.B_ | p.Q) & p.occ[opp]) return true;
    // Pawn attacks on ksq
    int r = ksq / 8, f = ksq % 8;
    int pr = side ? r + 1 : r - 1;
    if (pr >= 0 && pr < 8) {
        if (f > 0 && (p.P & p.occ[opp] & bit(pr * 8 + f - 1))) return true;
        if (f < 7 && (p.P & p.occ[opp] & bit(pr * 8 + f + 1))) return true;
    }
    return false;
}

Pos parse_fen(const string &bfen, int turn) {
    Pos p{}; p.turn = turn;
    int r = 7, f = 0;
    for (char c : bfen) {
        if (c == '/') { r--; f = 0; }
        else if (c >= '1' && c <= '8') f += c - '0';
        else {
            int s = r * 8 + f++;
            int col = isupper(c) ? 1 : 0;
            p.occ[col] |= bit(s);
            char lc = tolower(c);
            if (lc == 'p') p.P |= bit(s);
            else if (lc == 'n') p.N |= bit(s);
            else if (lc == 'b') p.B_ |= bit(s);
            else if (lc == 'r') p.R |= bit(s);
            else if (lc == 'q') p.Q |= bit(s);
            else if (lc == 'k') p.K |= bit(s);
        }
    }
    return p;
}

pair<int, int> quiet_ecc(const Pos &start, int cap) {
    unordered_set<Pos, PosHash> seen;
    seen.reserve(min(cap, 30000) * 2);
    vector<pair<Pos, int>> q;
    seen.insert(start);
    q.push_back({start, 0});
    int max_d = 0;
    for (size_t qi = 0; qi < q.size(); qi++) {
        Pos p = q[qi].first;
        int d = q[qi].second;
        if (d > max_d) max_d = d;
        int side = p.turn;
        B all = p.occ[0] | p.occ[1];
        auto try_mv = [&](int from, int to, B Pos::*field) {
            Pos np = p;
            B m = bit(from) | bit(to);
            np.occ[side] ^= m;
            np.*field ^= m;
            np.turn = 1 - side;
            if (!in_check(np, side)) {
                if (seen.insert(np).second) {
                    q.push_back({np, d + 1});
                }
            }
        };
        // Non-pawn quiet moves (non-captures, no castling rights exist!)
        B z = p.N & p.occ[side];
        while (z) { int s = pop(z); B dst = kn_atk[s] & ~all; while (dst) try_mv(s, pop(dst), &Pos::N); }
        z = p.R & p.occ[side];
        while (z) { int s = pop(z); B dst = rook_atk(s, all) & ~all; while (dst) try_mv(s, pop(dst), &Pos::R); }
        z = p.B_ & p.occ[side];
        while (z) { int s = pop(z); B dst = bish_atk(s, all) & ~all; while (dst) try_mv(s, pop(dst), &Pos::B_); }
        z = p.Q & p.occ[side];
        while (z) { int s = pop(z); B dst = (rook_atk(s, all) | bish_atk(s, all)) & ~all; while (dst) try_mv(s, pop(dst), &Pos::Q); }
        z = p.K & p.occ[side];
        while (z) { int s = pop(z); B dst = king_atk[s] & ~all; while (dst) try_mv(s, pop(dst), &Pos::K); }
        if ((int)seen.size() >= cap) return {(int)seen.size(), -1};
    }
    return {(int)seen.size(), max_d};
}

int main() {
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++) {
        int dr = abs(i / 8 - j / 8), df = abs(i % 8 - j % 8);
        if (dr * df == 2) kn_atk[i] |= bit(j);
        if (max(dr, df) == 1) king_atk[i] |= bit(j);
    }
    string kind, fen; int turn, cap;
    map<string, int> cnt, max_st, max_ecc, capped;
    while (cin >> kind >> fen >> turn >> cap) {
        auto [st, ecc] = quiet_ecc(parse_fen(fen, turn), cap);
        cnt[kind]++;
        if (ecc < 0) capped[kind]++;
        else {
            max_st[kind] = max(max_st[kind], st);
            max_ecc[kind] = max(max_ecc[kind], ecc);
        }
    }
    for (auto &[k, n] : cnt) {
        cout << k << " unique_tested=" << n << " capped=" << capped[k]
             << " max_states=" << max_st[k] << " MAX_QUIET_ECC=" << max_ecc[k] << "\n";
    }
}
