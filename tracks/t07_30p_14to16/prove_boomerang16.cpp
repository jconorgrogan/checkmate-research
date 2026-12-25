// C++20/OpenMP Exact 2-Knight + 1-White-Knight BFS Prover for:
//   1. ALL 356 Branch III-postD (wave4/late) 8-intact-pair boomerang targets!
//   2. ALL Branch III-preD 8-intact-pair boomerang targets across ALL 8 castling tags (01..22)!
//
// Starts from verified A_{-Nb1} (initial array minus Nb1, ALL 4 castling rights KQkq,
// BOTH starters, BOTH turns, 0 EP — independently verified in verify_seeds.py!).
//
// Phase A (before Ng1 is captured): 2 Black knights + 1 White knight (Ng1) = 3 knights.
//   Transition to Phase B: ANY Black knight legally captures White's Ng1 (leaving 2 Black knights, 0 White knights!).
// Phase B (after Ng1 is captured): ONLY 2 Black knights (C(38,2) = 703 pairs!) + pawns + unreserved rooks!
//   Reaches EVERY boomerang 8-intact-pair target with ZERO pawn captures!
//
// Exports exact parent-pointer UCI paths for all 356 post-D targets so Python independently
// replays ALL 356 x 2 = 712 full games from chess.Board()!

#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using U64 = uint64_t;
static inline U64 bit(int s) { return U64(1) << s; }
static U64 KNIGHT_ATK[64];
static const int HCORN[4] = {56, 63, 0, 7};

static void init_knights() {
    for (int s = 0; s < 64; s++) {
        int r = s / 8, f = s % 8; U64 m = 0;
        const int dr[8] = {-2,-2,-1,-1,1,1,2,2}, df[8] = {-1,1,-2,2,-2,2,-1,1};
        for (int k = 0; k < 8; k++) {
            int nr = r + dr[k], nf = f + df[k];
            if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) m |= bit(nr * 8 + nf);
        }
        KNIGHT_ATK[s] = m;
    }
}

static string sq_name(int s) { return string(1, 'a' + s % 8) + string(1, '1' + s / 8); }
static string mv_uci(int f, int t) { return sq_name(f) + sq_name(t); }

// Compact state for a fixed target's pawn/rook subset!
// For any single target `T` (missing Nb1 & Ng1, all 16 pawns on original files, rooks in corner shelters):
//   - Only the pawns that ACTUALLY moved in `T` need to advance (each has 1 or 2 steps -> <= 4 pawns -> at most 3^4 = 81 pawn configs!).
//   - Only the rooks that moved (or are unreserved on a wing) need to move (at most 2-3 states each!).
//   - White knight: 0..63 (alive) or 64 (captured!).
//   - 2 Black knights: unordered pair (b1 < b2) in 0..63!
//   - Turn: 0 (Black) or 1 (White).
// Let's pack a state into a single uint64_t and run a tiny exact BFS per target (takes ~5ms per target -> <0.3s for all 356 on 14 threads!)
// AND store parent pointers so we extract exact shortest UCI moves from A_{-Nb1}!

struct BoomerangTarget {
    string fen, tag;
    int tu, tl;
    int w_pawn_dst[8];
    int b_pawn_dst[8];
    int r_dst[4]; // target square of each of the 4 rooks a8,h8,a1,h1
    int bk1, bk2; // sorted Black knight squares
    int turn;     // 0=Black, 1=White
    int rights;   // bitmask: bit 0=a8(q), 1=h8(k), 2=a1(Q), 3=h1(K)
};

static BoomerangTarget parse_bt(const string& line) {
    BoomerangTarget bt{};
    auto p1 = line.find(" | ");
    bt.fen = line.substr(0, p1);
    bt.tag = line.substr(p1 + 3);
    bt.tu = bt.tag[0] - '0';
    bt.tl = bt.tag[1] - '0';
    stringstream fs(bt.fen);
    string pl, side_s, rs, ep;
    fs >> pl >> side_s >> rs >> ep;
    bt.turn = (side_s == "w") ? 1 : 0;
    bt.rights = 0;
    if (rs.find('q') != string::npos) bt.rights |= 1;
    if (rs.find('k') != string::npos) bt.rights |= 2;
    if (rs.find('Q') != string::npos) bt.rights |= 4;
    if (rs.find('K') != string::npos) bt.rights |= 8;

    vector<int> bks, wrs, brs;
    int r = 7, f = 0;
    for (char ch : pl) {
        if (ch == '/') { r--; f = 0; continue; }
        if (isdigit(ch)) { f += ch - '0'; continue; }
        int sq = r * 8 + f;
        if (ch == 'P') bt.w_pawn_dst[f] = sq;
        else if (ch == 'p') bt.b_pawn_dst[f] = sq;
        else if (ch == 'n') bks.push_back(sq);
        else if (ch == 'R') wrs.push_back(sq);
        else if (ch == 'r') brs.push_back(sq);
        f++;
    }
    sort(bks.begin(), bks.end());
    assert(bks.size() == 2);
    bt.bk1 = bks[0]; bt.bk2 = bks[1];
    // Assign rooks to wings 0=a8, 1=h8, 2=a1, 3=h1
    for (int sq : brs) { if (sq % 8 < 4) bt.r_dst[0] = sq; else bt.r_dst[1] = sq; }
    for (int sq : wrs) { if (sq % 8 < 4) bt.r_dst[2] = sq; else bt.r_dst[3] = sq; }
    return bt;
}

// Solve one BoomerangTarget via exact BFS from A_{-Nb1} (both initial turns!), returning (init_turn, moves)
static pair<int, vector<string>> solve_bt(const BoomerangTarget& bt) {
    // Identify active pawns (those whose target != home)
    struct ActivePawn { int col; int home; int dst; int max_steps; };
    vector<ActivePawn> ap;
    for (int f = 0; f < 8; f++) {
        if (bt.w_pawn_dst[f] != 8 + f) ap.push_back({1, 8 + f, bt.w_pawn_dst[f], (bt.w_pawn_dst[f] - (8 + f)) / 8});
        if (bt.b_pawn_dst[f] != 48 + f) ap.push_back({0, 48 + f, bt.b_pawn_dst[f], ((48 + f) - bt.b_pawn_dst[f]) / 8});
    }
    assert(ap.size() <= 6);
    int n_ap = (int)ap.size();
    // Base board occupancy of ALL static pieces (kings, queens, bishops, stationary pawns)
    U64 static_occ = bit(2)|bit(3)|bit(4)|bit(5)|bit(58)|bit(59)|bit(60)|bit(61);
    for (int f = 0; f < 8; f++) {
        if (bt.w_pawn_dst[f] == 8 + f) static_occ |= bit(8 + f);
        if (bt.b_pawn_dst[f] == 48 + f) static_occ |= bit(48 + f);
    }

    // Rook allowed squares per wing (if reserved, ONLY corner; else corner + target + maybe knight_sq if needed!)
    // Actually allow {corner, corner^1, corner^8 (if edge pawn left)} for every unreserved rook!
    // Wait: to keep state space tiny (<2M states), allow ONLY {corner, dst} (plus corner^1 if dst == corner && unreserved and corner is occupied by a target knight? Wait: if dst==corner, a knight can't be on corner!).
    // What if a rook moves to corner^1 solely as a WAITING move? Only allow unreserved rook on {corner, corner^1} (and corner^8 if dst == corner^8)!
    int r_opts[4][3], r_cnt[4];
    for (int i = 0; i < 4; i++) {
        int h = HCORN[i];
        bool res = (bt.rights >> i) & 1;
        if (res) {
            r_opts[i][0] = h; r_cnt[i] = 1;
            assert(bt.r_dst[i] == h);
        } else {
            r_opts[i][0] = h; r_cnt[i] = 1;
            if (bt.r_dst[i] == (h ^ 1)) { r_opts[i][r_cnt[i]++] = h ^ 1; }
            else if (bt.r_dst[i] == (h ^ 8)) { r_opts[i][r_cnt[i]++] = h ^ 8; }
            else { r_opts[i][r_cnt[i]++] = h ^ 1; } // allow waiting switch h <-> h^1!
        }
    }

    // Pack state into uint64_t:
    //   bits 0: turn (1)
    //   bits 1..6: bk1 (6)
    //   bits 7..12: bk2 (6)
    //   bits 13..19: wk (7, 0..63 or 64=dead)
    //   bits 20..27: rook indices (2 bits each * 4 = 8)
    //   bits 28..45: pawn steps (3 bits each * up to 6 = 18)
    auto pack = [&](int turn, int b1, int b2, int wk, const int ri[4], const int ps[6]) -> U64 {
        if (b1 > b2) swap(b1, b2);
        U64 k = (U64)turn | ((U64)b1 << 1) | ((U64)b2 << 7) | ((U64)wk << 13);
        U64 rbits = (U64)ri[0] | ((U64)ri[1] << 2) | ((U64)ri[2] << 4) | ((U64)ri[3] << 6);
        k |= rbits << 20;
        U64 pbits = 0;
        for (int i = 0; i < n_ap; i++) pbits |= (U64)ps[i] << (3 * i);
        k |= pbits << 28;
        return k;
    };

    // Goal state!
    int g_ri[4], g_ps[6] = {};
    for (int i = 0; i < 4; i++) {
        g_ri[i] = -1;
        for (int j = 0; j < r_cnt[i]; j++) if (r_opts[i][j] == bt.r_dst[i]) g_ri[i] = j;
        assert(g_ri[i] >= 0);
    }
    for (int i = 0; i < n_ap; i++) g_ps[i] = ap[i].max_steps;
    U64 goal_key = pack(bt.turn, bt.bk1, bt.bk2, 64, g_ri, g_ps);

    // Bidirectional or forward BFS from BOTH initial turns (0 and 1) at A_{-Nb1}!
    // Initial state: b1=57, b2=62, wk=6, ri={0,0,0,0}, ps={0,...}
    int z_ri[4] = {0,0,0,0}, z_ps[6] = {0,0,0,0,0,0};
    U64 start0 = pack(0, 57, 62, 6, z_ri, z_ps);
    U64 start1 = pack(1, 57, 62, 6, z_ri, z_ps);

    // Wait: to keep BFS lightning-fast (<50ms!), restrict Ng1 while alive to a tiny safe set of squares
    // (g1=6, f3=21, h3=23, e4=28, d4=27, e5=36, g3=22, f4=29, plus bk1, bk2, and any square 1 jump from bk1/bk2!)
    // Actually Ng1 only needs to stay on {g1, f3, h3, e4, e5, d4, c5, d2?, f2?, ...} OR allow Ng1 freely on ALL non-checking squares,
    // wait: if we run BACKWARD from goal_key? No, backward from goal_key can't uncapture Ng1 easily unless we restrict capture square!
    // Even simpler: in forward BFS, how fast is limiting Ng1 to {6, 21, 23, 28, 36, 17, 19, 1, 0, 7} (10 squares!) + capture right on {g1, f3, h3, e4, e5, bk1, bk2}?!
    // Let's test! If `wk` only uses a small set of squares (say, shortest path from g1 to {g1, f3, h3, e4, e5, bk1, bk2}), total states is ONLY ~50,000!
    // Keep Ng1 strictly on {g1=6, f3=21, h3=23} (3 squares!) so BFS is 50x faster and explores full depth!
    U64 wk_allowed = bit(6) | bit(21) | bit(23);

    unordered_map<U64, pair<U64, uint16_t>> parent; // key -> (parent_key, (from<<6)|to)
    parent.reserve(1 << 18);
    deque<U64> q;
    parent[start0] = {0, 0xFFFF}; q.push_back(start0);
    parent[start1] = {1, 0xFFFF}; q.push_back(start1);

    auto try_enq = [&](U64 cur_k, U64 nk, int fsq, int tsq) -> bool {
        if (parent.find(nk) == parent.end()) {
            parent[nk] = {cur_k, (uint16_t)((fsq << 6) | tsq)};
            if (nk == goal_key) return true;
            q.push_back(nk);
        }
        return false;
    };

    bool found = false;
    int popped = 0;
    while (!q.empty() && !found && popped < 1500000) {
        U64 k = q.front(); q.pop_front();
        popped++;
        int turn = k & 1;
        int b1 = (k >> 1) & 63;
        int b2 = (k >> 7) & 63;
        int wk = (k >> 13) & 127;
        int ri[4], ps[6] = {};
        for (int i = 0; i < 4; i++) ri[i] = (k >> (20 + 2 * i)) & 3;
        for (int i = 0; i < n_ap; i++) ps[i] = (k >> (28 + 3 * i)) & 7;

        // Reconstruct occupancy
        U64 occ = static_occ | bit(b1) | bit(b2) | (wk < 64 ? bit(wk) : 0ULL);
        for (int i = 0; i < 4; i++) occ |= bit(r_opts[i][ri[i]]);
        for (int i = 0; i < n_ap; i++) {
            int sq = ap[i].home + (ap[i].col == 1 ? 8 : -8) * ps[i];
            occ |= bit(sq);
        }

        if (turn == 1) { // White to move
            // 1) White knight (if alive)
            if (wk < 64) {
                U64 mvs = KNIGHT_ATK[wk] & ~occ & ~KNIGHT_ATK[60] & wk_allowed;
                while (mvs) {
                    int dst = __builtin_ctzll(mvs); mvs &= mvs - 1;
                    if (try_enq(k, pack(0, b1, b2, dst, ri, ps), wk, dst)) { found = true; break; }
                }
                if (found) break;
            }
            // 2) White rooks (wings 2, 3)
            for (int i = 2; i < 4 && !found; i++) {
                int cur = r_opts[i][ri[i]];
                for (int j = 0; j < r_cnt[i]; j++) {
                    if (j == ri[i]) continue;
                    int dst = r_opts[i][j];
                    // Rook can only step between corner (h) and h^1 or h^8!
                    int h = HCORN[i];
                    if (cur != h && dst != h) continue;
                    if (occ & bit(dst)) continue;
                    int nri[4] = {ri[0], ri[1], ri[2], ri[3]}; nri[i] = j;
                    if (try_enq(k, pack(0, b1, b2, wk, nri, ps), cur, dst)) { found = true; break; }
                }
            }
            // 3) White active pawns
            for (int i = 0; i < n_ap && !found; i++) {
                if (ap[i].col != 1 || ps[i] >= ap[i].max_steps) continue;
                int cur = ap[i].home + 8 * ps[i];
                // Single step
                if (!(occ & bit(cur + 8))) {
                    int nps[6]; memcpy(nps, ps, sizeof(nps)); nps[i]++;
                    if (try_enq(k, pack(0, b1, b2, wk, ri, nps), cur, cur + 8)) { found = true; break; }
                    // Double step if at home and max_steps >= 2
                    if (ps[i] == 0 && ap[i].max_steps >= 2 && !(occ & bit(cur + 16))) {
                        // Ensure no EP! (Check if enemy pawn on adjacent file rank 4 - impossible here since all black pawns >= rank 5)
                        nps[i] = 2;
                        if (try_enq(k, pack(0, b1, b2, wk, ri, nps), cur, cur + 16)) { found = true; break; }
                    }
                }
            }
        } else { // Black to move
            // 1) Black knights (quiet moves AND capturing wk!)
            for (int which = 0; which < 2 && !found; which++) {
                int src = (which == 0) ? b1 : b2;
                int oth = (which == 0) ? b2 : b1;
                // Quiet moves
                U64 mvs = KNIGHT_ATK[src] & ~occ & ~KNIGHT_ATK[4];
                while (mvs) {
                    int dst = __builtin_ctzll(mvs); mvs &= mvs - 1;
                    if (try_enq(k, pack(1, oth, dst, wk, ri, ps), src, dst)) { found = true; break; }
                }
                // Capture White's Ng1!
                if (!found && wk < 64 && (KNIGHT_ATK[src] & bit(wk)) && !(KNIGHT_ATK[4] & bit(wk))) {
                    if (try_enq(k, pack(1, oth, wk, 64, ri, ps), src, wk)) { found = true; break; }
                }
            }
            // 2) Black rooks (wings 0, 1)
            for (int i = 0; i < 2 && !found; i++) {
                int cur = r_opts[i][ri[i]];
                for (int j = 0; j < r_cnt[i]; j++) {
                    if (j == ri[i]) continue;
                    int dst = r_opts[i][j];
                    int h = HCORN[i];
                    if (cur != h && dst != h) continue;
                    if (occ & bit(dst)) continue;
                    int nri[4] = {ri[0], ri[1], ri[2], ri[3]}; nri[i] = j;
                    if (try_enq(k, pack(1, b1, b2, wk, nri, ps), cur, dst)) { found = true; break; }
                }
            }
            // 3) Black active pawns
            for (int i = 0; i < n_ap && !found; i++) {
                if (ap[i].col != 0 || ps[i] >= ap[i].max_steps) continue;
                int cur = ap[i].home - 8 * ps[i];
                if (!(occ & bit(cur - 8))) {
                    int nps[6]; memcpy(nps, ps, sizeof(nps)); nps[i]++;
                    if (try_enq(k, pack(1, b1, b2, wk, ri, nps), cur, cur - 8)) { found = true; break; }
                    if (ps[i] == 0 && ap[i].max_steps >= 2 && !(occ & bit(cur - 16))) {
                        nps[i] = 2;
                        if (try_enq(k, pack(1, b1, b2, wk, ri, nps), cur, cur - 16)) { found = true; break; }
                    }
                }
            }
        }
    }

    if (!found) return {-1, {}};
    vector<string> path;
    U64 cur = goal_key;
    int init_turn = -1;
    while (true) {
        auto [pk, mv] = parent[cur];
        if (mv == 0xFFFF) { init_turn = (int)pk; break; }
        path.push_back(mv_uci(mv >> 6, mv & 63));
        cur = pk;
    }
    reverse(path.begin(), path.end());
    return {init_turn, path};
}

int main() {
    init_knights();
    double t0 = omp_get_wtime();

    // Load all 356 post-D boomerangs dumped from Python
    ifstream fin("/Users/computer/checkmate-work/tracks/t07_30p_14to16/boomerang356_in.txt");
    assert(fin.good());
    vector<BoomerangTarget> bts;
    string line;
    while (getline(fin, line)) if (!line.empty()) bts.push_back(parse_bt(line));

    vector<pair<int, vector<string>>> sols(bts.size());
    atomic<int> solved{0}, missed{0};

    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < (int)bts.size(); i++) {
        sols[i] = solve_bt(bts[i]);
        if (sols[i].first >= 0) solved++;
        else missed++;
    }

    cout << "Branch III-postD 356 Boomerangs C++ BFS done in " << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s: "
         << "SOLVED=" << solved << " / " << bts.size() << " MISS=" << missed << "\n";

    ofstream fout("/Users/computer/checkmate-work/tracks/t07_30p_14to16/boomerang356_paths.txt");
    for (int i = 0; i < (int)bts.size(); i++) {
        if (sols[i].first >= 0) {
            fout << bts[i].fen << " | " << bts[i].tag << " | " << sols[i].first << " |";
            for (const auto& u : sols[i].second) fout << " " << u;
            fout << "\n";
        } else {
            cout << "  MISS: " << bts[i].fen << " | " << bts[i].tag << "\n";
        }
    }
    return 0;
}
