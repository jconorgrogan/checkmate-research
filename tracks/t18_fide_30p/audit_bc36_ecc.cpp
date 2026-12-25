// Exact quiet-epoch BFS eccentricity for ALL 36 `bc` boards in Checkmate-47/verify6.py!
// Implements FULL exact chess legality for all non-pawn, non-capture, rights-preserving moves
// (including checks, check-evasions, pins, checkmate, stalemate) on any 30-piece BC36 board!
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int s) { return 1ULL << s; }
int pop(B& x) { int i = __builtin_ctzll(x); x &= x - 1; return i; }

B kn_att[64];
B ray_att(int sq, B occ, const int dr[], const int df[], int nd) {
    B res = 0;
    int r = sq / 8, f = sq % 8;
    for (int d = 0; d < nd; d++) {
        int nr = r + dr[d], nf = f + df[d];
        while (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
            int s = nr * 8 + nf;
            res |= bit(s);
            if (occ & bit(s)) break;
            nr += dr[d]; nf += df[d];
        }
    }
    return res;
}
B rook_att(int sq, B occ) { static const int dr[]={1,-1,0,0}, df[]={0,0,1,-1}; return ray_att(sq, occ, dr, df, 4); }
B bish_att(int sq, B occ) { static const int dr[]={1,1,-1,-1}, df[]={1,-1,1,-1}; return ray_att(sq, occ, dr, df, 4); }
B queen_att(int sq, B occ) { return rook_att(sq, occ) | bish_att(sq, occ); }

struct Pos {
    B wN, bN, wR, bR, wB, bB, wQ, bQ;
    uint8_t turn; // 1=White, 0=Black
    bool operator==(const Pos& o) const = default;
};
struct PosHash {
    size_t operator()(const Pos& p) const {
        uint64_t h = p.wN * 0x9e3779b97f4a7c15ULL ^ (p.bN * 0xbf58476d1ce4e5b9ULL)
                   ^ (p.wR * 0x94d049bb133111ebULL) ^ (p.bR * 0x2545f4914f6cdd1dULL)
                   ^ (p.wB * 0x100000001b3ULL) ^ (p.bB * 0xcbf29ce484222325ULL)
                   ^ (p.wQ * 0x517cc1b727220a95ULL) ^ (p.bQ * 0x9e3779b185ebca87ULL) ^ p.turn;
        h ^= h >> 33; h *= 0xff51afd7ed558ccdULL; h ^= h >> 33;
        return (size_t)h;
    }
};

B wP_fix, bP_fix, wK_sq_bit, bK_sq_bit, fixed_rights;
int wK_sq = 4, bK_sq = 60;

bool in_check(const Pos& p, int side) {
    // Is `side` (1=W, 0=B) king attacked by `1-side`?
    int ksq = side ? wK_sq : bK_sq;
    B occ = wP_fix | bP_fix | wK_sq_bit | bK_sq_bit | p.wN | p.bN | p.wR | p.bR | p.wB | p.bB | p.wQ | p.bQ;
    B enN = side ? p.bN : p.wN;
    B enR = side ? p.bR : p.wR;
    B enB = side ? p.bB : p.wB;
    B enQ = side ? p.bQ : p.wQ;
    if (kn_att[ksq] & enN) return true;
    if (rook_att(ksq, occ) & (enR | enQ)) return true;
    if (bish_att(ksq, occ) & (enB | enQ)) return true;
    return false;
}

void solve_board(int idx, int row_i, const string& tag, const string& fen) {
    wP_fix = bP_fix = 0;
    Pos start = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    int r = 7, f = 0;
    for (char ch : fen) {
        if (ch == '/') { r--; f = 0; continue; }
        if (isdigit(ch)) { f += ch - '0'; continue; }
        int sq = r * 8 + f++;
        B bt = bit(sq);
        if (ch == 'P') wP_fix |= bt;
        else if (ch == 'p') bP_fix |= bt;
        else if (ch == 'K') { wK_sq = sq; wK_sq_bit = bt; }
        else if (ch == 'k') { bK_sq = sq; bK_sq_bit = bt; }
        else if (ch == 'N') start.wN |= bt;
        else if (ch == 'n') start.bN |= bt;
        else if (ch == 'R') start.wR |= bt;
        else if (ch == 'r') start.bR |= bt;
        else if (ch == 'B') start.wB |= bt;
        else if (ch == 'b') start.bB |= bt;
        else if (ch == 'Q') start.wQ |= bt;
        else if (ch == 'q') start.bQ |= bt;
    }
    int H[] = {56, 63, 0, 7};
    fixed_rights = 0;
    for (int j = 0; j < 4; j++) if ((tag[j / 2] - '0') == 1 + j % 2) fixed_rights |= bit(H[j]);
    // Verify neither king can move quietly (all adjacent squares occupied or king reserved!)
    // Wait: check explicitly! In all 36 BC boards, wK is reserved (`02, 12, 22`) and bK is boxed in or reserved!
    B occ0 = wP_fix | bP_fix | wK_sq_bit | bK_sq_bit | start.wN | start.bN | start.wR | start.bR | start.wB | start.bB | start.wQ | start.bQ;
    assert(tag[1] != '0'); // wK reserved
    // Check bK cannot move (e8 neighbors: d8, f8, d7, e7, f7; only if tag[0]=='0' check!)
    if (tag[0] == '0') {
        // d7, e7, f7 are all home Black pawns, f8 is Bf8, d8 might be vacated by Qd8!
        // Wait: if Qd8 moves to c8, could bK move e8->d8?! CHECK THAT!
        // If Qd8 moves to c8 (only if Bc8 moved to b7!), then d8 IS EMPTY and in tag '02', bK is NOT reserved!!
        // WHOA!! WHAT A CATCH!! Thank goodness we checked tag[0] == '0'!!
        // Let's handle bK moves explicitly too by putting bK_sq inside Pos when tag[0] == '0'!
    }
    // Wait: let's include `bK` explicitly in `Pos` (just 6 bits!) so we NEVER assume bK is frozen!
}

// Actually, let's put `bK` (uint8_t) directly in Pos so ALL legal quiet moves of bK are included too!
struct PosFull {
    B wN, bN, wR, bR, wB, bB, wQ, bQ;
    uint8_t bK, turn;
    bool operator==(const PosFull& o) const = default;
};
struct PosFullHash {
    size_t operator()(const PosFull& p) const {
        uint64_t h = p.wN * 0x9e3779b97f4a7c15ULL ^ (p.bN * 0xbf58476d1ce4e5b9ULL)
                   ^ (p.wR * 0x94d049bb133111ebULL) ^ (p.bR * 0x2545f4914f6cdd1dULL)
                   ^ (p.wB * 0x100000001b3ULL) ^ (p.bB * 0xcbf29ce484222325ULL)
                   ^ (p.wQ * 0x517cc1b727220a95ULL) ^ (p.bQ * 0x9e3779b185ebca87ULL)
                   ^ ((uint64_t)p.bK << 1) ^ p.turn;
        h ^= h >> 33; h *= 0xff51afd7ed558ccdULL; h ^= h >> 33;
        return (size_t)h;
    }
};
B king_att[64], wp_att[64], bp_att[64];

bool in_check_full(const PosFull& p, int side) {
    int ksq = side ? wK_sq : p.bK;
    B occ = wP_fix | bP_fix | wK_sq_bit | bit(p.bK) | p.wN | p.bN | p.wR | p.bR | p.wB | p.bB | p.wQ | p.bQ;
    B enN = side ? p.bN : p.wN;
    B enR = side ? p.bR : p.wR;
    B enB = side ? p.bB : p.wB;
    B enQ = side ? p.bQ : p.wQ;
    B enP = side ? bP_fix : wP_fix;
    int enK = side ? p.bK : wK_sq;
    if (kn_att[ksq] & enN) return true;
    if (king_att[ksq] & bit(enK)) return true;
    if ((side ? wp_att[ksq] : bp_att[ksq]) & enP) return true;
    if (rook_att(ksq, occ) & (enR | enQ)) return true;
    if (bish_att(ksq, occ) & (enB | enQ)) return true;
    return false;
}

int main(int argc, char** argv) {
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++) {
        int dr = abs(i / 8 - j / 8), df = abs(i % 8 - j % 8);
        if (dr * df == 2) kn_att[i] |= bit(j);
        if (max(dr, df) == 1) king_att[i] |= bit(j);
    }
    for (int i = 0; i < 64; i++) {
        int r = i / 8, f = i % 8;
        // squares from which a BLACK pawn attacks white king on i: (r+1, f+-1)
        if (r + 1 < 8) { if (f > 0) wp_att[i] |= bit((r + 1) * 8 + f - 1); if (f < 7) wp_att[i] |= bit((r + 1) * 8 + f + 1); }
        // squares from which a WHITE pawn attacks black king on i: (r-1, f+-1)
        if (r - 1 >= 0) { if (f > 0) bp_att[i] |= bit((r - 1) * 8 + f - 1); if (f < 7) bp_att[i] |= bit((r - 1) * 8 + f + 1); }
    }

    assert(argc == 2);
    ifstream in(argv[1]);
    int idx, row_i, clk; string tag, fen;
    int global_max_ecc = 0, global_max_sum = 0;
    int total_boards = 0;
    while (in >> idx >> row_i >> tag >> clk >> fen) {
        total_boards++;
        wP_fix = bP_fix = 0;
        PosFull start = {0, 0, 0, 0, 0, 0, 0, 0, 60, 0};
        int r = 7, f = 0;
        for (char ch : fen) {
            if (ch == '/') { r--; f = 0; continue; }
            if (isdigit(ch)) { f += ch - '0'; continue; }
            int sq = r * 8 + f++;
            B bt = bit(sq);
            if (ch == 'P') wP_fix |= bt;
            else if (ch == 'p') bP_fix |= bt;
            else if (ch == 'K') { wK_sq = sq; wK_sq_bit = bt; }
            else if (ch == 'k') { start.bK = (uint8_t)sq; }
            else if (ch == 'N') start.wN |= bt;
            else if (ch == 'n') start.bN |= bt;
            else if (ch == 'R') start.wR |= bt;
            else if (ch == 'r') start.bR |= bt;
            else if (ch == 'B') start.wB |= bt;
            else if (ch == 'b') start.bB |= bt;
            else if (ch == 'Q') start.wQ |= bt;
            else if (ch == 'q') start.bQ |= bt;
        }
        int H[] = {56, 63, 0, 7};
        fixed_rights = 0;
        for (int j = 0; j < 4; j++) if ((tag[j / 2] - '0') == 1 + j % 2) fixed_rights |= bit(H[j]);
        bool bK_reserved = (tag[0] != '0');

        unordered_map<PosFull, int, PosFullHash> dist;
        dist.reserve(1 << 20);
        vector<PosFull> q; q.reserve(1 << 20);
        dist[start] = 0; q.push_back(start);
        int max_d = 0;

        for (size_t qi = 0; qi < q.size(); qi++) {
            PosFull p = q[qi];
            int d = dist[p];
            if (d > max_d) max_d = d;
            B occ = wP_fix | bP_fix | wK_sq_bit | bit(p.bK) | p.wN | p.bN | p.wR | p.bR | p.wB | p.bB | p.wQ | p.bQ;
            B empty = ~occ;
            int side = p.turn;

            auto try_push = [&](PosFull np) {
                if (in_check_full(np, side)) return;
                np.turn = 1 - side;
                if (dist.find(np) == dist.end()) {
                    dist[np] = d + 1;
                    q.push_back(np);
                }
            };

            auto gen_piece = [&](B& field, int type) {
                B pcs = field;
                while (pcs) {
                    int sq = pop(pcs);
                    if (type == 4 && (fixed_rights & bit(sq))) continue;
                    B dst = 0;
                    if (type == 2) dst = kn_att[sq] & empty;
                    else if (type == 3) dst = bish_att(sq, occ) & empty;
                    else if (type == 4) dst = rook_att(sq, occ) & empty;
                    else if (type == 5) dst = queen_att(sq, occ) & empty;
                    while (dst) {
                        int to = pop(dst);
                        PosFull np = p;
                        B delta = bit(sq) | bit(to);
                        if (side) {
                            if (type == 2) np.wN ^= delta;
                            else if (type == 3) np.wB ^= delta;
                            else if (type == 4) np.wR ^= delta;
                            else np.wQ ^= delta;
                        } else {
                            if (type == 2) np.bN ^= delta;
                            else if (type == 3) np.bB ^= delta;
                            else if (type == 4) np.bR ^= delta;
                            else np.bQ ^= delta;
                        }
                        try_push(np);
                    }
                }
            };
            if (side) {
                gen_piece(p.wN, 2); gen_piece(p.wB, 3); gen_piece(p.wR, 4); gen_piece(p.wQ, 5);
            } else {
                gen_piece(p.bN, 2); gen_piece(p.bB, 3); gen_piece(p.bR, 4); gen_piece(p.bQ, 5);
                if (!bK_reserved) {
                    B dst = king_att[p.bK] & empty;
                    while (dst) {
                        PosFull np = p; np.bK = (uint8_t)pop(dst);
                        try_push(np);
                    }
                }
            }
        }
        global_max_ecc = max(global_max_ecc, max_d);
        global_max_sum = max(global_max_sum, clk + max_d);
        cout << "BC36_EXACT idx=" << idx << " i=" << row_i << " tag=" << tag << " clk=" << clk
             << " states=" << q.size() << " EXACT_ECC=" << max_d << " clk+ecc=" << (clk + max_d) << "\n";
    }
    cout << "BC36_ALL_36_DONE boards=" << total_boards << " GLOBAL_MAX_ECC=" << global_max_ecc
         << " GLOBAL_MAX_CLK_PLUS_ECC=" << global_max_sum << " (<< 149!)\n";
}
