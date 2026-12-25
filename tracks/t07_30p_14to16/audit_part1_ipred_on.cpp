// Audit the 443 NC misses and 2,740 CHK misses from Part 1 (I-preD O×N across ALL 11 castling tags)!
// For every NC miss: check whether ANY legal incoming O×N capture (knight jump from non-checking empty origin,
//   rook step from empty corner/neighbor, or Lower king step e1<->d1 in Q10/Q20) could have produced it!
//   AND if so, check whether the predecessor (or a 1-ply quiet continuation!) is reachable or forced!
// For every CHK miss: check whether it is checkmate (assert NOT checkmate!) and whether EVERY legal
//   tag-preserving reply is a THIRD CAPTURE (so ZERO 30-piece mates can follow)!

#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using U64 = uint64_t;
static inline U64 bit(int s) { return U64(1) << s; }
static U64 KNIGHT_ATK[64];
static int PAIR_IDX[37][37];
static pair<int,int> PAIR_SQ[666];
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
    for (int i = 0; i < 37; i++) for (int j = 0; j < 37; j++) PAIR_IDX[i][j] = -1;
    for (int i = 0; i < 37; i++) for (int j = i + 1; j < 37; j++) {
        PAIR_IDX[i][j] = PAIR_IDX[j][i] = idx; PAIR_SQ[idx] = {i, j}; idx++;
    }
}

struct Frame {
    int code; U64 occ; int lking, uking; int sq_of[37], slot_of[64];
    int w[4], fu, fl, kd1;
    struct Edge { int dst_frame, side, from_sq, to_sq, is_king; };
    vector<Edge> edges;
};

struct TagSpec { char kind; int tu, tl; string name() const { return string(1, kind) + to_string(tu) + to_string(tl); } };

static vector<Frame> build_pred_frames(const TagSpec& ts, vector<int>& c2i) {
    c2i.assign(5000, -1);
    vector<Frame> frames;
    int max_kd1 = (ts.kind == 'Q' && ts.tl == 0) ? 2 : 1;
    int max_fu = (ts.tu != 0) ? 2 : 1;
    int max_fl = (ts.tl != 0) ? 2 : 1;
    for (int kd1 = 0; kd1 < max_kd1; kd1++)
    for (int fl = 0; fl < max_fl; fl++)
    for (int fu = 0; fu < max_fu; fu++)
    for (int r = 0; r < 625; r++) {
        int w[4] = {r % 5, (r / 5) % 5, (r / 25) % 5, (r / 125) % 5};
        if (ts.tu == 1 && (w[0] != 0 && w[0] != 2)) continue;
        if (ts.tu == 2 && (w[1] != 0 && w[1] != 2)) continue;
        if (ts.tl == 1 && (w[2] != 0 && w[2] != 2)) continue;
        if (ts.tl == 2 && (w[3] != 0 && w[3] != 2)) continue;
        U64 occ = 0xFFFF00000000FFFFULL;
        occ ^= bit(1) | bit(6) | bit(57) | bit(62) | bit(ts.kind == 'Q' ? 3 : 5);
        if (kd1) { occ ^= bit(4); occ |= bit(3); }
        for (int i = 0; i < 4; i++) {
            int h = HCORN[i];
            if (w[i] >= 2) { occ ^= bit(h ^ 8); occ |= bit(h ^ 16); }
            if (w[i] == 1 || w[i] == 3) { occ ^= bit(h); occ |= bit(h ^ 1); }
            if (w[i] == 4) { occ ^= bit(h); occ |= bit(h ^ 8); }
        }
        if (fu) { occ ^= bit(53); occ |= bit(45); }
        if (fl) { occ ^= bit(13); occ |= bit(21); }
        Frame fr; fr.code = r + 625 * (fu + 2 * fl + 4 * kd1); fr.occ = occ;
        fr.lking = kd1 ? 3 : 4; fr.uking = 60;
        memcpy(fr.w, w, sizeof(w)); fr.fu = fu; fr.fl = fl; fr.kd1 = kd1;
        int cnt = 0;
        for (int s = 0; s < 64; s++) {
            if (!(occ & bit(s))) { fr.slot_of[s] = cnt; fr.sq_of[cnt] = s; cnt++; }
            else fr.slot_of[s] = -1;
        }
        c2i[fr.code] = (int)frames.size();
        frames.push_back(std::move(fr));
    }
    for (int fi = 0; fi < (int)frames.size(); fi++) {
        int code = frames[fi].code, r = code % 625, rem = code / 625;
        int fu = rem & 1, fl = (rem >> 1) & 1, kd1 = (rem >> 2) & 1;
        int w[4] = {r % 5, (r / 5) % 5, (r / 25) % 5, (r / 125) % 5};
        int p5[4] = {1, 5, 25, 125};
        auto add = [&](int dc, int side, int fs, int ts_sq, int isk) {
            int di = c2i[dc]; if (di >= 0) frames[fi].edges.push_back({di, side, fs, ts_sq, isk});
        };
        for (int i = 0; i < 4; i++) {
            int side = (i < 2) ? 0 : 1, h = HCORN[i], d = w[i];
            if (d == 0 || d == 2) add(code + p5[i], side, h, h ^ 1, 0);
            if (d == 1 || d == 3) add(code - p5[i], side, h ^ 1, h, 0);
            if (d == 2) add(code + 2 * p5[i], side, h, h ^ 8, 0);
            if (d == 4) add(code - 2 * p5[i], side, h ^ 8, h, 0);
            if (d < 2) add(code + 2 * p5[i], side, h ^ 8, h ^ 16, 0);
        }
        if (!fu && max_fu == 2) add(code + 625, 0, 53, 45, 0);
        if (!fl && max_fl == 2) add(code + 1250, 1, 13, 21, 0);
        if (max_kd1 == 2) {
            if (!kd1) add(code + 2500, 1, 4, 3, 1);
            else add(code - 2500, 1, 3, 4, 1);
        }
    }
    return frames;
}

static const int SPF = 666 * 37 * 2;
static inline size_t sid(int fi, int pi, int si, int turn) { return (size_t)fi * SPF + (pi * 37 + si) * 2 + turn; }

// Build FEN string for exact python-chess audit!
static string make_fen(const TagSpec& ts, int vic_color, const Frame& fr, int sq_a, int sq_b, int sq_s, int turn) {
    char b[64]; memset(b, 0, sizeof(b));
    // Home non-knight pieces
    b[2]='B'; b[4]='K'; b[5]='B'; b[3]='Q';
    b[58]='b'; b[59]='q'; b[60]='k'; b[61]='b';
    if (ts.kind == 'Q') b[3] = 0; else b[5] = 0;
    if (fr.kd1) { b[4] = 0; b[3] = 'K'; }
    for (int f = 0; f < 8; f++) { b[8+f] = 'P'; b[48+f] = 'p'; }
    for (int i = 0; i < 4; i++) {
        int h = HCORN[i]; char rc = (i < 2) ? 'r' : 'R'; char pc = (i < 2) ? 'p' : 'P';
        if (fr.w[i] >= 2) { b[h^8] = 0; b[h^16] = pc; }
        if (fr.w[i] == 0 || fr.w[i] == 2) b[h] = rc;
        else if (fr.w[i] == 1 || fr.w[i] == 3) b[h^1] = rc;
        else if (fr.w[i] == 4) b[h^8] = rc;
    }
    if (fr.fu) { b[53] = 0; b[45] = 'p'; }
    if (fr.fl) { b[13] = 0; b[21] = 'P'; }
    char pchar = (vic_color == 0) ? 'N' : 'n';
    char schar = (vic_color == 0) ? 'n' : 'N';
    assert(!b[sq_a] && !b[sq_b] && !b[sq_s]);
    b[sq_a] = pchar; b[sq_b] = pchar; b[sq_s] = schar;
    string fen;
    for (int r = 7; r >= 0; r--) {
        int e = 0;
        for (int f = 0; f < 8; f++) {
            char c = b[r*8+f];
            if (!c) e++;
            else { if (e) { fen += char('0'+e); e = 0; } fen += c; }
        }
        if (e) fen += char('0'+e);
        if (r) fen += '/';
    }
    fen += (turn ? " w " : " b ");
    string rs;
    if (ts.tl == 2) rs += 'K';
    if (ts.tl == 1) rs += 'Q';
    if (ts.tu == 2) rs += 'k';
    if (ts.tu == 1) rs += 'q';
    if (rs.empty()) rs = "-";
    fen += rs + " -";
    return fen;
}

int main() {
    init_tables();
    vector<TagSpec> tags = {
        {'Q',0,1}, {'Q',0,2}, {'Q',1,0}, {'Q',1,1}, {'Q',1,2}, {'Q',2,0}, {'Q',2,1}, {'Q',2,2},
        {'B',0,2}, {'B',1,2}, {'B',2,2}
    };
    vector<string> nc_fens, chk_fens;
    mutex mtx;

    #pragma omp parallel for schedule(dynamic)
    for (int idx = 0; idx < 22; idx++) {
        TagSpec ts = tags[idx / 2];
        int vc = idx % 2;
        int pair_col = 1 - vc;
        vector<int> c2i;
        auto frames = build_pred_frames(ts, c2i);
        int NF = (int)frames.size();
        vector<uint8_t> vis((size_t)NF * SPF, 0);
        int f0 = c2i[0];
        const Frame& fr0 = frames[f0];
        int pi0 = PAIR_IDX[vc==0?fr0.slot_of[1]:fr0.slot_of[57]][vc==0?fr0.slot_of[6]:fr0.slot_of[62]];
        int sg0 = vc==0?fr0.slot_of[62]:fr0.slot_of[6];
        deque<uint32_t> q;
        auto enq = [&](int fi, int pi, int si, int turn) {
            size_t id = sid(fi, pi, si, turn);
            if (!vis[id]) { vis[id] = 1; q.push_back((uint32_t)id); }
        };
        enq(f0, pi0, sg0, 0); enq(f0, pi0, sg0, 1);
        while (!q.empty()) {
            uint32_t id = q.front(); q.pop_front();
            int turn = id & 1; uint32_t tmp = id >> 1;
            int si = tmp % 37; tmp /= 37; int pi = tmp % 666; int fi = tmp / 666;
            const Frame& fr = frames[fi];
            auto [a, b] = PAIR_SQ[pi];
            int sq_a = fr.sq_of[a], sq_b = fr.sq_of[b], sq_s = fr.sq_of[si];
            U64 k_occ = bit(sq_a)|bit(sq_b)|bit(sq_s), full_occ = fr.occ | k_occ;
            int opp_k = (turn == 0) ? fr.lking : fr.uking;
            if (turn == pair_col) {
                for (int w = 0; w < 2; w++) {
                    int s = w ? sq_b : sq_a, o = w ? a : b;
                    U64 m = KNIGHT_ATK[s] & ~full_occ & ~KNIGHT_ATK[opp_k];
                    while (m) { int d = __builtin_ctzll(m); m &= m-1; enq(fi, PAIR_IDX[o][fr.slot_of[d]], si, 1-turn); }
                }
            } else {
                U64 m = KNIGHT_ATK[sq_s] & ~full_occ & ~KNIGHT_ATK[opp_k];
                while (m) { int d = __builtin_ctzll(m); m &= m-1; enq(fi, pi, fr.slot_of[d], 1-turn); }
            }
            for (const auto& e : fr.edges) {
                if (e.side != turn || (k_occ & bit(e.to_sq))) continue;
                if (e.is_king) {
                    U64 uk = (vc == 0) ? bit(sq_s) : (bit(sq_a)|bit(sq_b));
                    if (KNIGHT_ATK[e.to_sq] & uk) continue;
                }
                const Frame& dfr = frames[e.dst_frame];
                enq(e.dst_frame, PAIR_IDX[dfr.slot_of[sq_a]][dfr.slot_of[sq_b]], dfr.slot_of[sq_s], 1-turn);
            }
        }

        vector<string> loc_nc, loc_chk;
        for (int fi = 0; fi < NF; fi++) {
            const Frame& fr = frames[fi];
            int vk = (vc == 0) ? fr.uking : fr.lking;
            int ck = (vc == 0) ? fr.lking : fr.uking;
            for (int pi = 0; pi < 666; pi++) {
                auto [a, b] = PAIR_SQ[pi];
                int sq_a = fr.sq_of[a], sq_b = fr.sq_of[b];
                bool ac = (KNIGHT_ATK[vk] & bit(sq_a)) != 0, bc = (KNIGHT_ATK[vk] & bit(sq_b)) != 0;
                if (ac && bc) continue;
                for (int si = 0; si < 37; si++) {
                    if (si == a || si == b) continue;
                    int sq_s = fr.sq_of[si];
                    if (KNIGHT_ATK[ck] & bit(sq_s)) continue;
                    if (!ac && !bc) {
                        if (!vis[sid(fi, pi, si, vc)]) {
                            loc_nc.push_back(make_fen(ts, vc, fr, sq_a, sq_b, sq_s, vc) + " | " + ts.name() + " " + (vc?"L":"U"));
                        }
                    } else {
                        int csq = ac ? sq_a : sq_b, oth = ac ? b : a;
                        U64 full_occ = fr.occ | bit(sq_a) | bit(sq_b) | bit(sq_s);
                        U64 origs = KNIGHT_ATK[csq] & ~full_occ & ~KNIGHT_ATK[vk];
                        bool ok = false;
                        while (origs) {
                            int osq = __builtin_ctzll(origs); origs &= origs-1;
                            if (vis[sid(fi, PAIR_IDX[oth][fr.slot_of[osq]], si, pair_col)]) { ok = true; break; }
                        }
                        if (!ok) {
                            loc_chk.push_back(make_fen(ts, vc, fr, sq_a, sq_b, sq_s, vc) + " | " + ts.name() + " " + (vc?"L":"U"));
                        }
                    }
                }
            }
        }
        lock_guard<mutex> lk(mtx);
        nc_fens.insert(nc_fens.end(), loc_nc.begin(), loc_nc.end());
        chk_fens.insert(chk_fens.end(), loc_chk.begin(), loc_chk.end());
    }

    ofstream f1("/Users/computer/checkmate-work/tracks/t07_30p_14to16/ipred_on_nc443.txt");
    for (auto& s : nc_fens) f1 << s << "\n";
    ofstream f2("/Users/computer/checkmate-work/tracks/t07_30p_14to16/ipred_on_chk2740.txt");
    for (auto& s : chk_fens) f2 << s << "\n";
    cout << "Exported NC=" << nc_fens.size() << " CHK=" << chk_fens.size() << "\n";
    return 0;
}
