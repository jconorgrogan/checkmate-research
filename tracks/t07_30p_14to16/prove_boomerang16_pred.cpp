// C++20/OpenMP Exact 2-Knight Prover for ALL Branch III-preD 8-Intact-Pair Boomerangs
// across ALL 8 non-00 castling tags (01, 02, 10, 11, 12, 20, 21, 22) and ALL 7 boomerang pawn patterns:
//   0: a7->a5 (a7xb6 + b6xa5)
//   1: a7->a6, b7->b6 (a7xb6 + b7xa6)
//   2: h7->h5 (h7xg6 + g6xh5)
//   3: h7->h6, g7->g6 (h7xg6 + g7xh6)
//   4: f7->f5 (f7xe6 + e6xf5 or f7xg6 + g6xf5)
//   5: f7->f6, e7->e6 (f7xe6 + e7xf6)
//   6: f7->f6, g7->g6 (f7xg6 + g7xf6)
//
// Starts from verified A_{-Nb1} (both starters, BOTH turns, ALL 4 castling rights KQkq!).
// Phase A (before Ng1 captured): 2 Black knights + 1 White knight (Ng1) in pre-D frames ->
//   Black knight captures Ng1 -> Phase B (2 Black knights, 0 White knights) ->
//   apply the 1 or 2 boomerang pawn steps (in any order!) + propagate all quiet moves!
// Checks EVERY geometric 30-piece target (turn == White, non-checking; note a pawn capture
//   onto rank 5 or 6 NEVER checks White's king on e1!)!

#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using U64 = uint64_t;
static inline U64 bit(int s) { return U64(1) << s; }
static U64 KNIGHT_ATK[64];
static int PAIR38_IDX[38][38];
static pair<int,int> PAIR38_SQ[703];
static int PAIR37_IDX[37][37];
static pair<int,int> PAIR37_SQ[666];
static const int HCORN[4] = {56, 63, 0, 7};

static void init_tables() {
    for (int s = 0; s < 64; s++) {
        int r = s / 8, f = s % 8; U64 m = 0;
        const int dr[8] = {-2,-2,-1,-1,1,1,2,2}, df[8] = {-1,1,-2,2,-2,2,-1,1};
        for (int k = 0; k < 8; k++) {
            int nr = r + dr[k], nf = f + df[k];
            if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) m |= bit(nr * 8 + nf);
        }
        KNIGHT_ATK[s] = m;
    }
    int idx = 0;
    for (int i = 0; i < 38; i++) for (int j = 0; j < 38; j++) PAIR38_IDX[i][j] = -1;
    for (int i = 0; i < 38; i++) for (int j = i + 1; j < 38; j++) {
        PAIR38_IDX[i][j] = PAIR38_IDX[j][i] = idx; PAIR38_SQ[idx] = {i, j}; idx++;
    }
    assert(idx == 703);
    idx = 0;
    for (int i = 0; i < 37; i++) for (int j = 0; j < 37; j++) PAIR37_IDX[i][j] = -1;
    for (int i = 0; i < 37; i++) for (int j = i + 1; j < 37; j++) {
        PAIR37_IDX[i][j] = PAIR37_IDX[j][i] = idx; PAIR37_SQ[idx] = {i, j}; idx++;
    }
    assert(idx == 666);
}

struct Frame2 {
    int code; U64 occ; int sq_of[38], slot_of[64];
    int w[4], fu, fl;
    struct Edge { int dst, side, to_sq; };
    vector<Edge> edges;
};

// Build frames with 28 fixed non-knight pieces (all 16 pawns + 2K + 2Q + 4B + 4R = 28 -> 36 empty squares!
// WAIT: 28 fixed pieces -> 64 - 28 = 36 empty squares! Let's check:
//   32 total - 4 knights = 28 fixed pieces -> 36 empty slots!
//   When 2 Black knights + 1 White knight (31 pieces): 3 knights on 36 slots!
//   When 2 Black knights + 0 White knights (30 pieces): 2 knights on 36 slots (C(36,2) = 630)!
// Even smaller!! 36 slots -> C(36, 2) = 630!

struct Pattern {
    string name;
    vector<pair<int,int>> pushes; // (from_sq, to_sq) for Black pawns
    int req_tu; // -1 if any, 1 if tu!=0 required (for f7)
};

static vector<Frame2> build_frames_36(int tu, int tl, const vector<pair<int,int>>& pushes, vector<int>& c2i) {
    c2i.assign(2500, -1);
    vector<Frame2> frames;
    U64 push_from = 0, push_to = 0;
    for (auto [fs, ts] : pushes) { push_from |= bit(fs); push_to |= bit(ts); }
    int max_fu = (tu != 0) ? 2 : 1;
    int max_fl = (tl != 0) ? 2 : 1;
    for (int fl = 0; fl < max_fl; fl++)
    for (int fu = 0; fu < max_fu; fu++)
    for (int r = 0; r < 625; r++) {
        int w[4] = {r % 5, (r / 5) % 5, (r / 25) % 5, (r / 125) % 5};
        if (tu == 1 && (w[0] != 0 && w[0] != 2)) continue;
        if (tu == 2 && (w[1] != 0 && w[1] != 2)) continue;
        if (tl == 1 && (w[2] != 0 && w[2] != 2)) continue;
        if (tl == 2 && (w[3] != 0 && w[3] != 2)) continue;
        bool ok = true;
        for (int i = 0; i < 4; i++) {
            int h = HCORN[i];
            if ((push_from & bit(h ^ 8)) && w[i] < 2) { ok = false; break; }
        }
        if (fu && (push_from & bit(53))) ok = false;
        if (fl && (push_from & bit(13))) ok = false;
        if (!ok) continue;

        U64 occ = 0xFFFF00000000FFFFULL ^ (bit(1)|bit(6)|bit(57)|bit(62));
        for (auto [fs, ts] : pushes) {
            if (occ & bit(ts)) { ok = false; break; }
            occ ^= bit(fs); occ |= bit(ts);
        }
        if (!ok) continue;
        for (int i = 0; i < 4; i++) {
            int h = HCORN[i];
            if (w[i] >= 2 && !(push_from & bit(h ^ 8))) {
                if (occ & bit(h ^ 16)) { ok = false; break; }
                occ ^= bit(h ^ 8); occ |= bit(h ^ 16);
            }
            if (w[i] == 1 || w[i] == 3) {
                if (occ & bit(h ^ 1)) { ok = false; break; }
                occ ^= bit(h); occ |= bit(h ^ 1);
            }
            if (w[i] == 4) {
                if (occ & bit(h ^ 8)) { ok = false; break; }
                occ ^= bit(h); occ |= bit(h ^ 8);
            }
        }
        if (!ok) continue;
        if (fu) { if (occ & bit(45)) continue; occ ^= bit(53); occ |= bit(45); }
        if (fl) { if (occ & bit(21)) continue; occ ^= bit(13); occ |= bit(21); }
        assert(__builtin_popcountll(occ) == 28);

        Frame2 fr;
        fr.code = r + 625 * (fu + 2 * fl);
        fr.occ = occ;
        memcpy(fr.w, w, sizeof(w)); fr.fu = fu; fr.fl = fl;
        int cnt = 0;
        for (int s = 0; s < 64; s++) {
            if (!(occ & bit(s))) { fr.slot_of[s] = cnt; fr.sq_of[cnt] = s; cnt++; }
            else fr.slot_of[s] = -1;
        }
        assert(cnt == 36);
        c2i[fr.code] = (int)frames.size();
        frames.push_back(std::move(fr));
    }
    for (int fi = 0; fi < (int)frames.size(); fi++) {
        int code = frames[fi].code, r = code % 625, rem = code / 625;
        int fu = rem & 1, fl = (rem >> 1) & 1;
        int w[4] = {r % 5, (r / 5) % 5, (r / 25) % 5, (r / 125) % 5};
        int p5[4] = {1, 5, 25, 125};
        auto add = [&](int dc, int side, int tsq) {
            int di = c2i[dc]; if (di >= 0) frames[fi].edges.push_back({di, side, tsq});
        };
        for (int i = 0; i < 4; i++) {
            int side = (i < 2) ? 0 : 1, h = HCORN[i], d = w[i];
            if (d == 0 || d == 2) add(code + p5[i], side, h ^ 1);
            if (d == 1 || d == 3) add(code - p5[i], side, h);
            if (d == 2) add(code + 2 * p5[i], side, h ^ 8);
            if (d == 4) add(code - 2 * p5[i], side, h);
            if (d < 2 && !(push_from & bit(h ^ 8))) add(code + 2 * p5[i], side, h ^ 16);
        }
        if (!fu && max_fu == 2 && !(push_from & bit(53))) add(code + 625, 0, 45);
        if (!fl && max_fl == 2 && !(push_from & bit(13))) add(code + 1250, 1, 21);
    }
    return frames;
}

static const int P36 = 630;
static const int SPF3 = P36 * 36 * 2; // 45,360 states/frame (3 knights: 2B + 1W)
static const int SPF2 = P36 * 2;      // 1,260 states/frame (2 knights: 2B)

static inline size_t sid3(int fi, int pi, int si, int turn) { return (size_t)fi * SPF3 + (pi * 36 + si) * 2 + turn; }
static inline size_t sid2(int fi, int pi, int turn) { return (size_t)fi * SPF2 + pi * 2 + turn; }

// Helper to run 3-knight BFS + transition to 2-knight via capture of White knight + 2-knight BFS
// For any fixed (tu, tl) and pattern `pat`:
//   Stage 0: A_{-Nb1} (0 pushes, 3 knights = 2B + 1W) -> full 3-knight BFS!
//   Stage 1: Either capture Ng1 FIRST (before pushes) OR push pawn(s) FIRST (while Ng1 alive!) and capture Ng1 AFTER!
//   Let's do BOTH orders so we get the FULL reachable 2-knight set for `pat`!
int main() {
    init_tables();
    double t0 = omp_get_wtime();

    vector<pair<int,int>> tags = {{0,1},{0,2},{1,0},{1,1},{1,2},{2,0},{2,1},{2,2}};
    vector<Pattern> pats = {
        {"a7a5",      {{48,32}}, 0},
        {"a7a6_b7b6", {{48,40},{49,41}}, 0},
        {"h7h5",      {{55,39}}, 0},
        {"h7h6_g7g6", {{55,47},{54,46}}, 0},
        {"f7f5",      {{53,37}}, 1},
        {"f7f6_e7e6", {{53,45},{52,44}}, 1},
        {"f7f6_g7g6", {{53,45},{54,46}}, 1},
    };

    // Build 3-knight pre-D reachable sets for all 8 tags!
    struct Base3 {
        int tu, tl;
        vector<Frame2> fr;
        vector<int> c2i;
        vector<uint8_t> vis3;
        vector<uint8_t> vis2; // 2-knight reachable at 0 pushes (after Black captures Ng1!)
    };
    vector<Base3> bases(8);

    auto run_bfs3 = [&](const vector<Frame2>& fr, vector<uint8_t>& vis3, deque<uint32_t>& q) {
        while (!q.empty()) {
            uint32_t id = q.front(); q.pop_front();
            int turn = id & 1; uint32_t tmp = id >> 1;
            int si = tmp % 36; tmp /= 36; int pi = tmp % P36; int fi = tmp / P36;
            const Frame2& f = fr[fi];
            auto [a, b] = PAIR37_SQ[0]; // use explicit 36-pair below
            // Decode 36-slot pair from PAIR38_SQ? Better compute 36-pair table!
        }
    };

    // Build clean PAIR36 table!
    int P36_IDX[36][36];
    pair<int,int> P36_SQ[630];
    {
        int k = 0;
        for (int i = 0; i < 36; i++) for (int j = 0; j < 36; j++) P36_IDX[i][j] = -1;
        for (int i = 0; i < 36; i++) for (int j = i + 1; j < 36; j++) {
            P36_IDX[i][j] = P36_IDX[j][i] = k; P36_SQ[k] = {i, j}; k++;
        }
        assert(k == 630);
    }

    auto bfs3_prop = [&](const vector<Frame2>& fr, vector<uint8_t>& vis3, deque<uint32_t>& q) {
        while (!q.empty()) {
            uint32_t id = q.front(); q.pop_front();
            int turn = id & 1; uint32_t tmp = id >> 1;
            int si = tmp % 36; tmp /= 36; int pi = tmp % 630; int fi = tmp / 630;
            const Frame2& f = fr[fi];
            auto [a, b] = P36_SQ[pi];
            int sq_a = f.sq_of[a], sq_b = f.sq_of[b], sq_s = f.sq_of[si];
            U64 kocc = bit(sq_a)|bit(sq_b)|bit(sq_s), full = f.occ | kocc;
            if (turn == 0) { // Black (2 knights)
                for (int w = 0; w < 2; w++) {
                    int s = w ? sq_b : sq_a, o = w ? a : b;
                    U64 m = KNIGHT_ATK[s] & ~full & ~KNIGHT_ATK[4];
                    while (m) {
                        int d = __builtin_ctzll(m); m &= m-1;
                        size_t nid = sid3(fi, P36_IDX[o][f.slot_of[d]], si, 1);
                        if (!vis3[nid]) { vis3[nid] = 1; q.push_back((uint32_t)nid); }
                    }
                }
            } else { // White (1 knight)
                U64 m = KNIGHT_ATK[sq_s] & ~full & ~KNIGHT_ATK[60];
                while (m) {
                    int d = __builtin_ctzll(m); m &= m-1;
                    size_t nid = sid3(fi, pi, f.slot_of[d], 0);
                    if (!vis3[nid]) { vis3[nid] = 1; q.push_back((uint32_t)nid); }
                }
            }
            for (const auto& e : f.edges) {
                if (e.side != turn || (kocc & bit(e.to_sq))) continue;
                const Frame2& df = fr[e.dst];
                size_t nid = sid3(e.dst, P36_IDX[df.slot_of[sq_a]][df.slot_of[sq_b]], df.slot_of[sq_s], 1 - turn);
                if (!vis3[nid]) { vis3[nid] = 1; q.push_back((uint32_t)nid); }
            }
        }
    };

    auto bfs2_prop = [&](const vector<Frame2>& fr, vector<uint8_t>& vis2, deque<uint32_t>& q) {
        while (!q.empty()) {
            uint32_t id = q.front(); q.pop_front();
            int turn = id & 1; uint32_t tmp = id >> 1;
            int pi = tmp % 630; int fi = tmp / 630;
            const Frame2& f = fr[fi];
            auto [a, b] = P36_SQ[pi];
            int sq_a = f.sq_of[a], sq_b = f.sq_of[b];
            U64 kocc = bit(sq_a)|bit(sq_b), full = f.occ | kocc;
            if (turn == 0) {
                for (int w = 0; w < 2; w++) {
                    int s = w ? sq_b : sq_a, o = w ? a : b;
                    U64 m = KNIGHT_ATK[s] & ~full & ~KNIGHT_ATK[4];
                    while (m) {
                        int d = __builtin_ctzll(m); m &= m-1;
                        size_t nid = sid2(fi, P36_IDX[o][f.slot_of[d]], 1);
                        if (!vis2[nid]) { vis2[nid] = 1; q.push_back((uint32_t)nid); }
                    }
                }
            }
            for (const auto& e : f.edges) {
                if (e.side != turn || (kocc & bit(e.to_sq))) continue;
                const Frame2& df = fr[e.dst];
                size_t nid = sid2(e.dst, P36_IDX[df.slot_of[sq_a]][df.slot_of[sq_b]], 1 - turn);
                if (!vis2[nid]) { vis2[nid] = 1; q.push_back((uint32_t)nid); }
            }
        }
    };

    // Helper: capture White knight (3-knight vis3 -> 2-knight vis2 at same frames!)
    auto cap_white_n = [&](const vector<Frame2>& fr, const vector<uint8_t>& vis3, vector<uint8_t>& vis2, deque<uint32_t>& q2) {
        int NF = (int)fr.size();
        for (int fi = 0; fi < NF; fi++) {
            const Frame2& f = fr[fi];
            for (int pi = 0; pi < 630; pi++) {
                auto [a, b] = P36_SQ[pi];
                int sq_a = f.sq_of[a], sq_b = f.sq_of[b];
                for (int si = 0; si < 36; si++) {
                    if (si == a || si == b) continue;
                    if (!vis3[sid3(fi, pi, si, 0)]) continue; // Black to move!
                    int sq_s = f.sq_of[si];
                    if (KNIGHT_ATK[4] & bit(sq_s)) continue; // don't check Ke1!
                    if (KNIGHT_ATK[sq_a] & bit(sq_s)) {
                        size_t nid = sid2(fi, P36_IDX[b][si], 1);
                        if (!vis2[nid]) { vis2[nid] = 1; q2.push_back((uint32_t)nid); }
                    }
                    if (KNIGHT_ATK[sq_b] & bit(sq_s)) {
                        size_t nid = sid2(fi, P36_IDX[a][si], 1);
                        if (!vis2[nid]) { vis2[nid] = 1; q2.push_back((uint32_t)nid); }
                    }
                }
            }
        }
    };

    // Helper: apply a Black pawn push (pfrom -> pto) on 3-knight vis3!
    auto push3 = [&](int tu, int tl, const vector<Frame2>& sfr, const vector<uint8_t>& svis3,
                     const vector<pair<int,int>>& dst_pushes, pair<int,int> np,
                     vector<Frame2>& dfr, vector<int>& dc2i, vector<uint8_t>& dvis3) {
        dfr = build_frames_36(tu, tl, dst_pushes, dc2i);
        dvis3.assign((size_t)dfr.size() * SPF3, 0);
        deque<uint32_t> q;
        auto [pfrom, pto] = np;
        bool is_dbl = (pfrom - pto == 16);
        int mid = pfrom - 8;
        for (int sfi = 0; sfi < (int)sfr.size(); sfi++) {
            const Frame2& sf = sfr[sfi];
            int sc = sf.code, sr = sc % 625, srem = sc / 625;
            int sfu = srem & 1, sw[4] = {sr%5, (sr/5)%5, (sr/25)%5, (sr/125)%5};
            int wing = (pfrom == 48) ? 0 : (pfrom == 55) ? 1 : -1;
            int dc = sc; bool direct = false, split = false;
            if (wing >= 0) {
                int p5[4] = {1,5,25,125};
                if (sw[wing] < 2) { direct = true; dc = sc + 2 * p5[wing]; }
                else if (is_dbl) { split = true; dc = sc; }
            } else if (pfrom == 53 && tu != 0) {
                if (!sfu) { direct = true; dc = sc; }
                else if (is_dbl) { split = true; dc = sc - 625; }
            } else {
                direct = true; dc = sc;
            }
            int dfi = dc2i[dc];
            if (dfi < 0 || (!direct && !split)) continue;
            if (sf.occ & bit(pto)) continue;
            if (direct && is_dbl && (sf.occ & bit(mid))) continue;
            U64 must_free = bit(pto) | (direct && is_dbl ? bit(mid) : 0ULL);
            const Frame2& df = dfr[dfi];
            for (int pi = 0; pi < 630; pi++) {
                auto [a, b] = P36_SQ[pi];
                int sq_a = sf.sq_of[a], sq_b = sf.sq_of[b];
                if ((bit(sq_a)|bit(sq_b)) & must_free) continue;
                int npi = P36_IDX[df.slot_of[sq_a]][df.slot_of[sq_b]];
                for (int si = 0; si < 36; si++) {
                    if (si == a || si == b) continue;
                    if (!svis3[sid3(sfi, pi, si, 0)]) continue;
                    int sq_s = sf.sq_of[si];
                    if (bit(sq_s) & must_free) continue;
                    size_t nid = sid3(dfi, npi, df.slot_of[sq_s], 1);
                    if (!dvis3[nid]) { dvis3[nid] = 1; q.push_back((uint32_t)nid); }
                }
            }
        }
        bfs3_prop(dfr, dvis3, q);
    };

    // Helper: apply a Black pawn push (pfrom -> pto) on 2-knight vis2!
    auto push2 = [&](int tu, int tl, const vector<Frame2>& sfr, const vector<uint8_t>& svis2,
                     const vector<Frame2>& dfr, const vector<int>& dc2i,
                     pair<int,int> np, vector<uint8_t>& dvis2, deque<uint32_t>& q2) {
        auto [pfrom, pto] = np;
        bool is_dbl = (pfrom - pto == 16);
        int mid = pfrom - 8;
        for (int sfi = 0; sfi < (int)sfr.size(); sfi++) {
            const Frame2& sf = sfr[sfi];
            int sc = sf.code, sr = sc % 625, srem = sc / 625;
            int sfu = srem & 1, sw[4] = {sr%5, (sr/5)%5, (sr/25)%5, (sr/125)%5};
            int wing = (pfrom == 48) ? 0 : (pfrom == 55) ? 1 : -1;
            int dc = sc; bool direct = false, split = false;
            if (wing >= 0) {
                int p5[4] = {1,5,25,125};
                if (sw[wing] < 2) { direct = true; dc = sc + 2 * p5[wing]; }
                else if (is_dbl) { split = true; dc = sc; }
            } else if (pfrom == 53 && tu != 0) {
                if (!sfu) { direct = true; dc = sc; }
                else if (is_dbl) { split = true; dc = sc - 625; }
            } else {
                direct = true; dc = sc;
            }
            int dfi = dc2i[dc];
            if (dfi < 0 || (!direct && !split)) continue;
            if (sf.occ & bit(pto)) continue;
            if (direct && is_dbl && (sf.occ & bit(mid))) continue;
            U64 must_free = bit(pto) | (direct && is_dbl ? bit(mid) : 0ULL);
            const Frame2& df = dfr[dfi];
            for (int pi = 0; pi < 630; pi++) {
                if (!svis2[sid2(sfi, pi, 0)]) continue;
                auto [a, b] = P36_SQ[pi];
                int sq_a = sf.sq_of[a], sq_b = sf.sq_of[b];
                if ((bit(sq_a)|bit(sq_b)) & must_free) continue;
                int npi = P36_IDX[df.slot_of[sq_a]][df.slot_of[sq_b]];
                size_t nid = sid2(dfi, npi, 1);
                if (!dvis2[nid]) { dvis2[nid] = 1; q2.push_back((uint32_t)nid); }
            }
        }
    };

    // Build all 8 base 3-knight AND 2-knight graphs first!
    #pragma omp parallel for schedule(dynamic)
    for (int ti = 0; ti < 8; ti++) {
        auto [tu, tl] = tags[ti];
        bases[ti].tu = tu; bases[ti].tl = tl;
        bases[ti].fr = build_frames_36(tu, tl, {}, bases[ti].c2i);
        bases[ti].vis3.assign((size_t)bases[ti].fr.size() * SPF3, 0);
        int f0 = bases[ti].c2i[0];
        const Frame2& fr0 = bases[ti].fr[f0];
        int pi0 = P36_IDX[fr0.slot_of[57]][fr0.slot_of[62]];
        int si0 = fr0.slot_of[6];
        deque<uint32_t> q;
        bases[ti].vis3[sid3(f0, pi0, si0, 0)] = 1; q.push_back((uint32_t)sid3(f0, pi0, si0, 0));
        bases[ti].vis3[sid3(f0, pi0, si0, 1)] = 1; q.push_back((uint32_t)sid3(f0, pi0, si0, 1));
        bfs3_prop(bases[ti].fr, bases[ti].vis3, q);
        bases[ti].vis2.assign((size_t)bases[ti].fr.size() * SPF2, 0);
        deque<uint32_t> q2;
        cap_white_n(bases[ti].fr, bases[ti].vis3, bases[ti].vis2, q2);
        bfs2_prop(bases[ti].fr, bases[ti].vis2, q2);
    }

    // Now test ALL 8 tags x 7 patterns = 56 combinations (skipping f7 patterns when tu==0)!
    long long grand_targets = 0, grand_miss = 0;
    #pragma omp parallel for schedule(dynamic) reduction(+:grand_targets,grand_miss)
    for (int job = 0; job < 56; job++) {
        int ti = job / 7, pi_pat = job % 7;
        const auto& pat = pats[pi_pat];
        int tu = tags[ti].first, tl = tags[ti].second;
        if (pat.req_tu && tu == 0) continue;

        vector<Frame2> dfr; vector<int> dc2i; vector<uint8_t> dvis3;
        vector<uint8_t> vis2; deque<uint32_t> q2;
        if (pat.pushes.size() == 1) {
            push3(tu, tl, bases[ti].fr, bases[ti].vis3, pat.pushes, pat.pushes[0], dfr, dc2i, dvis3);
            vis2.assign((size_t)dfr.size() * SPF2, 0);
            cap_white_n(dfr, dvis3, vis2, q2);
            push2(tu, tl, bases[ti].fr, bases[ti].vis2, dfr, dc2i, pat.pushes[0], vis2, q2);
            bfs2_prop(dfr, vis2, q2);
        } else {
            // Try BOTH orders, AND capture Ng1 at 0 pushes, 1 push, OR 2 pushes!
            vector<Frame2> f1a, f1b, f2b; vector<int> c1a, c1b, c2b; vector<uint8_t> v1a, v1b, v2b;
            push3(tu, tl, bases[ti].fr, bases[ti].vis3, {pat.pushes[0]}, pat.pushes[0], f1a, c1a, v1a);
            push3(tu, tl, f1a, v1a, pat.pushes, pat.pushes[1], dfr, dc2i, dvis3);
            push3(tu, tl, bases[ti].fr, bases[ti].vis3, {pat.pushes[1]}, pat.pushes[1], f1b, c1b, v1b);
            push3(tu, tl, f1b, v1b, pat.pushes, pat.pushes[0], f2b, c2b, v2b);
            for (size_t k = 0; k < dvis3.size(); k++) dvis3[k] |= v2b[k];

            // 2-knight at 1-push intermediate f1a (from base vis2 + push0, OR cap on v1a!)
            vector<uint8_t> vis2_1a((size_t)f1a.size() * SPF2, 0); deque<uint32_t> q1a;
            cap_white_n(f1a, v1a, vis2_1a, q1a);
            push2(tu, tl, bases[ti].fr, bases[ti].vis2, f1a, c1a, pat.pushes[0], vis2_1a, q1a);
            bfs2_prop(f1a, vis2_1a, q1a);

            // 2-knight at 1-push intermediate f1b (from base vis2 + push1, OR cap on v1b!)
            vector<uint8_t> vis2_1b((size_t)f1b.size() * SPF2, 0); deque<uint32_t> q1b;
            cap_white_n(f1b, v1b, vis2_1b, q1b);
            push2(tu, tl, bases[ti].fr, bases[ti].vis2, f1b, c1b, pat.pushes[1], vis2_1b, q1b);
            bfs2_prop(f1b, vis2_1b, q1b);

            // Final 2-knight at dfr (from cap on dvis3, OR vis2_1a + push1, OR vis2_1b + push0!)
            vis2.assign((size_t)dfr.size() * SPF2, 0);
            cap_white_n(dfr, dvis3, vis2, q2);
            push2(tu, tl, f1a, vis2_1a, dfr, dc2i, pat.pushes[1], vis2, q2);
            push2(tu, tl, f1b, vis2_1b, dfr, dc2i, pat.pushes[0], vis2, q2);
            bfs2_prop(dfr, vis2, q2);
        }

        // Count ALL geometric targets in dfr with turn == White (1), neither Black knight checking Ke1!
        long long loc_tar = 0, loc_miss = 0;
        for (int fi = 0; fi < (int)dfr.size(); fi++) {
            const Frame2& f = dfr[fi];
            for (int k = 0; k < 630; k++) {
                auto [a, b] = P36_SQ[k];
                int sq_a = f.sq_of[a], sq_b = f.sq_of[b];
                if ((KNIGHT_ATK[4] & bit(sq_a)) || (KNIGHT_ATK[4] & bit(sq_b))) continue;
                // Must also exclude illegal corner condition? No, test SUPERSET (ALL 630 non-checking pairs)!
                loc_tar++;
                if (!vis2[sid2(fi, k, 1)]) loc_miss++;
            }
        }
        #pragma omp critical
        {
            if (loc_miss > 0 || pi_pat == 0) {
                cout << "Tag " << tu << tl << " pat=" << pat.name << " frames=" << dfr.size()
                     << " targets=" << loc_tar << " MISS=" << loc_miss << "\n";
            }
        }
        grand_targets += loc_tar;
        grand_miss += loc_miss;
    }

    cout << "========================================================================\n";
    cout << "BRANCH III-preD 8-INTACT BOOMERANG TOTALS (time=" << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s):\n";
    cout << "  ALL 50 (tag, pattern) sweeps: Targets=" << grand_targets << " MISS=" << grand_miss << "\n";
    cout << "========================================================================\n";
    return 0;
}
