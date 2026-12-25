// Clock-instrumented audit of Four-Diagonals/wave4/late/valid.cpp!
// Measures exact quiet halfmove_clock distribution (dist[0..254]) across ALL targets for a given tag!
// Reads pre.bin from /Users/computer/checkmate-work/tracks/t62_qc_t51/tmp_valid_base/<tag>/pre.bin
// and excludes/seed from extracted/Knight-Defense/.../wave4/late/.
#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return B(1) << i; }
int pop(B &x) { int i = __builtin_ctzll(x); x &= x - 1; return i; }
constexpr int K = 630;
int a[K], b[K], id[36][36], H[] = {56, 63, 0, 7}, P[] = {1, 5, 25, 125}, idx[2500];
B pm[K], jump[64];
int dig(int m, int i) { return m / P[i] % 5; }
struct Case { int r; B upper; int lower; };
map<array<int, 4>, vector<Case>> banned;

struct State {
  int bridge = -1, end = -1, raw, mask = 0, init = 1, rook = 0;
  B adj[36] = {}, safe[2] = {}, ban = 0;
  int sq[36], ix[64];
  vector<pair<int, int>> next[2];
  // Track exact min quiet clock [0..254], 255 = unreached!
  uint8_t clk[2][K][36];
  State() { memset(clk, 255, sizeof(clk)); }
  B board(int u) { return bit(sq[a[u]]) | bit(sq[b[u]]); }
};

vector<unsigned char> pre;
int code[2500];
map<pair<int, int>, set<pair<B, B>>> excepts;
const string LATE_DIR = "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late/";

void setup(const string &tag) {
  int n = 0;
  for (int m = 0; m < 2500; m++) {
    bool valid = true;
    for (int j = 0; j < 2; j++) {
      int av = tag[j] - 48;
      if (!av) { if ((m / 625 >> j) & 1) valid = false; }
      else { int k = dig(m, j * 2 + av - 1); if (k != 0 && k != 2) valid = false; }
    }
    code[m] = valid ? n++ : -1;
  }
  pre.resize((size_t)n * 2 * K * K);
  ifstream f("/Users/computer/checkmate-work/tracks/t62_qc_t51/tmp_valid_base/" + tag + "/pre.bin", ios::binary);
  f.read((char *)pre.data(), pre.size()); assert(f);
  int t, d; B u, v;
  ifstream e(LATE_DIR + "excludes");
  while (e >> t >> d >> u >> v) excepts[{t, d}].emplace(u, v);
}

long long g_total = 0, g_miss = 0, g_zero = 0;
int g_max_clk = 0;
map<int, long long> g_hist;

void solve(int t, int x, int y, int d) {
  int tag[2] = {t / 10, t % 10};
  int l = d < 32, s = (l ? 8 : 48) + d % 8;
  if (s == x || s == y + 8) return;
  if (abs(s - d) == 8 && ((s % 8 == 0 || s % 8 == 7) || (s % 8 == 5 && tag[l]))) return;
  int wing = x == 48 ? 0 : x == 55 ? 1 : -1;
  bool corner = wing >= 0 && tag[0] != wing + 1;
  vector<State> w; w.reserve(800);
  fill(idx, idx + 2500, -1);
  for (int m = 0; m < 2500; m++) {
    bool ok = 1;
    for (int j = 0; j < 4; j++) {
      int n = dig(m, j);
      if (tag[j / 2] == 1 + j % 2 && n != 0 && n != 2) ok = 0;
      if (wing == j && n != int(corner)) ok = 0;
      if ((H[j] ^ 8) == s && n < 2) ok = 0;
    }
    for (int j = 0; j < 2; j++)
      if ((m / 625 >> j) & 1)
        if (!tag[j] || (!j && x == 53) || s == (j ? 13 : 53)) ok = 0;
    if (ok) { idx[m] = w.size(); w.emplace_back(); w.back().raw = m; }
  }
  for (auto &v : w) {
    int m = v.raw;
    auto edge = [&](int j, int r, int slot) { assert(r >= 0 && r < 2500 && idx[r] >= 0); v.next[j].emplace_back(idx[r], slot); };
    for (int i = 0; i < 32; i++) v.sq[i] = 16 + i;
    v.sq[y - 16] = x; v.sq[d - 16] = s;
    v.ban = bit(d - 16); if (abs(s - d) == 16) v.ban |= bit((s + d) / 2 - 16);
    for (int j = 0; j < 4; j++) {
      int h = H[j], p = h ^ 8, n = dig(m, j), r = P[j], f = (h ^ 16) - 16;
      v.sq[j + 32] = h ^ 1;
      if (n == 1 || n == 3) { v.sq[j + 32] = h; v.rook |= 1 << j; }
      if (j == wing) continue;
      if (p == s) { v.ban = bit(f); f = d - 16; if (n == 4) v.init = 0; }
      else if (n >= 2) { v.sq[f] = p; v.mask |= 1 << j; v.init = 0; }
      else edge(j / 2, m + 2 * r, f);
      if (n == 4) v.sq[f] = h;
      if (tag[j / 2] == 1 + j % 2) continue;
      if (n == 0 || n == 2) edge(j / 2, m + r, 32 + j);
      if (n == 1 || n == 3) edge(j / 2, m - r, 32 + j);
      if (n == 2) edge(j / 2, m + 2 * r, f);
      if (n == 4) edge(j / 2, m - 2 * r, f);
    }
    for (int j = 0; j < 2; j++) {
      int p = j ? 13 : 53, f = (j ? 21 : 45) - 16;
      if (p == x || !tag[j]) continue;
      if (p == s) { assert(abs(s - d) == 16); v.ban = bit(f); continue; }
      if ((m / 625 >> j) & 1) { v.mask |= 16 << j; v.init = 0; v.sq[f] = p; }
      else edge(j, m + (625 << j), f);
    }
    B z = 0;
    for (int i = 0; i < 36; i++) {
      int p = v.sq[i]; v.ix[p] = i; z |= bit(p);
      for (int j = 0; j < 36; j++) if (jump[p] & bit(v.sq[j])) v.adj[i] |= bit(j);
      for (int j : {0, 1}) if (!(jump[j ? 60 : 4] & bit(p))) v.safe[j] |= bit(i);
    }
    assert(__builtin_popcountll(z) == 36);
    if (l && (s == 9 || s == 14)) {
      int j = s == 9 ? 2 : 3, n = dig(m, j);
      if (n == 3 || n == 4) { v.bridge = idx[m + (n == 3 ? 1 : -1) * P[j]]; assert(v.bridge >= 0); }
    }
    if (l && s >= 9 && s <= 14 && s != 13) {
      int sec = s == 9 ? 16 : s == 10 ? 17 : s == 11 ? 20 : s == 12 ? 21 : 23;
      if (z & bit(sec)) v.end = v.ix[sec];
    }
  }

  // Bucketed Dijkstra by quiet clock!
  // Note: Phase 1 seeds (`init` states) inherit the pre-edge-pawn 30p seed clock (which is <= 4 from f.cpp or 0 from D/X->Y — we track BOTH:
  //   init_clk = 0 to measure pure valid.cpp propagation overhead on top of init, AND we know pre.bin seeds ALWAYS end on D or X->Y -> clock == 0!).
  // Wait: in valid.cpp, `init` states for non-f-pawn `d` ALREADY come from `model4`/`sol44` or `f.cpp` (clock <= 4)!
  // Let's seed `init` at 0 (so any non-zero clock in valid.cpp is STRICTLY from quiet moves inside valid.cpp; plus at most +4 if via f.cpp!).
  vector<vector<int>> buckets(80);
  auto relax = [&](int m, int p, int u, int j, int nd) {
    if (nd < w[m].clk[p][u][j]) {
      w[m].clk[p][u][j] = (uint8_t)nd;
      assert(nd < 80);
      buckets[nd].push_back(((m * 2 + p) * K + u) * 36 + j);
    }
  };
  auto &ex = banned[{t, x, y, d}];
  for (int m = 0; m < (int)w.size(); m++) if (w[m].init) {
    auto &v = w[m]; B ban = v.ban | bit(d - 16);
    for (int u = 0; u < K; u++) if (!(pm[u] & (ban | ~v.safe[0]))) {
      B vs = v.safe[1] & ~(pm[u] | ban);
      if (corner && !(pm[u] & bit(32 + wing))) vs &= bit(32 + wing);
      for (auto e : ex) if (e.r == v.rook && e.upper == v.board(u)) vs ^= bit(v.ix[e.lower]);
      while (vs) relax(m, 1 - l, u, pop(vs), 0);
    }
  }
  // ALSO seed ALL Phase 2 pre.bin anchors at clock == 0 right away (since BOTH line 198 [D last] and line 227 [X->Y last] end on a pawn move/capture -> clock == 0!!)!
  auto &bad = excepts[{t, d}];
  for (int m = 0; m < (int)w.size(); m++) {
    auto &v = w[m]; int r = v.raw, h = y - 16;
    int rr = r;
    if (s % 8 == 5 && tag[l]) rr += 625 << l;
    int cp = code[rr]; assert(cp >= 0);
    if (l && d >= 24) {
      int z0 = r;
      if (s == 8 || s == 15) { int j = s == 8 ? 2 : 3; if (dig(r, j) == 4) z0 = -1; else z0 -= 2 * P[j]; }
      if (z0 >= 0) {
        B deny = bit(d - 16) | bit(h) | bit(d - 24);
        for (int u = 0; u < K; u++) if (!(pm[u] & (deny | ~v.safe[0]))) {
          B vs = v.safe[1] & ~(pm[u] | deny);
          while (vs) {
            int j = pop(vs), lpair = id[j][h];
            auto reached = [&](int raw, int up) { return pre[((size_t)code[raw] * 2 * K + up) * K + lpair] != 255; };
            if (!reached(z0, u)) continue;
            bool ok = false;
            for (int i : {a[u], b[u]}) {
              B moves = v.adj[i] & ~(deny | pm[u] | bit(j)) & v.safe[0];
              while (moves) if (reached(z0, id[pop(moves)][a[u] ^ b[u] ^ i])) { ok = true; break; }
            }
            for (auto [k, z] : v.next[0]) if (w[k].mask == v.mask && !(bit(z) & (pm[u] | bit(j))) && reached(z0 + w[k].raw - r, u)) ok = true;
            if (ok) relax(m, 0, u, j, 0);
          }
        }
      }
    }
    B omit = v.ban | bit(h);
    for (int u = 0; u < K; u++) if (!(pm[u] & (omit | ~v.safe[0]))) {
      B vs = v.safe[1] & ~(pm[u] | omit);
      while (vs) {
        int j = pop(vs);
        B src = l ? bit(h) : 0;
        if (!l) {
          for (int i = 0; i < 36; i++) if (jump[y] & bit(v.sq[i])) src |= bit(i);
          src &= v.safe[1] & ~(pm[u] | bit(j) | omit);
        }
        while (src) {
          int k = pop(src);
          auto remap = [&](int p) { return (p == d - 16 && !(v.ban & bit(d - 16))) ? (s + d) / 2 - 16 : p; };
          int A = id[remap(a[u])][remap(b[u])], Bidx = id[remap(j)][remap(k)];
          if (pre[(((size_t)cp * 2 + l) * K + A) * K + Bidx] == 255) continue;
          if (bad.count({v.board(u), bit(v.sq[j]) | bit(l ? y : v.sq[k])})) continue;
          relax(m, 1, u, j, 0); break;
        }
      }
    }
  }

  // Run multi-source Dijkstra (pawn pushes in v.next reset clock to 0! bridges/triangles add exact quiet plies: bridge=+3, end-triangle=+5)!
  // Note: in valid.cpp:
  //   - bridge (lines 132-143): 1 Lower rook/bishop move + 1 Upper wait + 1 Lower return? Wait: `bridge` moves Lower's `Ra1` or `Rh1` on rank 1 + Upper wait + Lower bishop/queen? Wait: lines 132-142 is a 3-ply quiet bridge (`+3` plies)!
  //   - end (lines 144-151): 3-ply bishop/queen triangle + 2 Upper waits = `+5` plies!
  //   - normal knight/rook move: `+1` ply!
  //   - pawn push (`w[r].mask != v.mask`): resets clock to `0`!
  // Wait: because pawn pushes reset clock to 0 (edge weight goes DOWN to 0!), do mask-by-mask topological order on `v.mask`?
  // Wait: `v.mask` ONLY increases on pawn pushes! So simple bucketed queue restarting from `cur=0` whenever a 0 is pushed handles resets exact-optimally!
  int cur = 0;
  while (true) {
    while (cur < 80 && buckets[cur].empty()) cur++;
    if (cur == 80) break;
    int idv = buckets[cur].back(); buckets[cur].pop_back();
    int j = idv % 36, rem = idv / 36, u = rem % K, p = (rem / K) % 2, m = (rem / K) / 2;
    auto &v = w[m];
    if (v.clk[p][u][j] != cur) continue;
    B occ = pm[u] | bit(j);
    int arm = s == 9 ? 2 : 3;
    B bridgeblock = bit(d - 16) | bit(dig(v.raw, arm) == 3 ? (H[arm] ^ 16) - 16 : 32 + arm);
    if (p && v.bridge >= 0 && !(occ & bridgeblock)) {
      auto &to = w[v.bridge];
      auto remap = [&](int pos) { return to.ix[v.sq[pos]]; };
      int nu = id[remap(a[u])][remap(b[u])], nj = remap(j);
      for (int i : {a[nu], b[nu]}) {
        B z = to.adj[i] & ~pm[nu] & to.safe[0] & ~bit(d - 16) & ~bit(nj);
        while (z) { int k = pop(z); relax(v.bridge, 0, id[k][a[nu] ^ b[nu] ^ i], nj, cur + 3); }
      }
      for (auto [r, z] : to.next[0]) if (w[r].mask == to.mask && !((pm[nu] | bit(nj)) & bit(z))) relax(r, 0, nu, nj, cur + 3);
    }
    if (p && v.end >= 0) {
      B block = bit(d - 16) | bit(v.end);
      if (!(block & occ)) {
        B wait = (v.adj[a[u]] | v.adj[b[u]]) & ~(occ | block) & v.safe[0];
        for (auto [r, z] : v.next[0]) if (w[r].mask == v.mask && !(occ & bit(z))) wait |= bit(z);
        if (wait) relax(m, 0, u, j, cur + 5);
      }
    }
    if (p) {
      B dst = v.adj[j] & ~pm[u] & v.safe[1];
      while (dst) relax(m, 0, u, pop(dst), cur + 1);
    } else {
      for (int i : {a[u], b[u]}) {
        B dst = v.adj[i] & ~occ & v.safe[0];
        while (dst) { int k = pop(dst); relax(m, 1, id[k][a[u] ^ b[u] ^ i], j, cur + 1); }
      }
    }
    for (auto [r, z] : v.next[p]) if (!(occ & bit(z))) {
      int nd = (w[r].mask != v.mask) ? 0 : cur + 1;
      relax(r, 1 - p, u, j, nd);
      if (nd == 0) cur = 0;
    }
  }

  for (auto &v : w) {
    for (int u = 0; u < K; u++) if (!(pm[u] & (v.ban | ~v.safe[0]))) {
      B vs = v.safe[1] & ~(pm[u] | v.ban);
      if (corner && !(pm[u] & bit(32 + wing))) vs &= bit(32 + wing);
      while (vs) {
        int j = pop(vs); g_total++;
        int c = v.clk[1 - l][u][j];
        if (c == 255) g_miss++;
        else { if (c == 0) g_zero++; g_max_clk = max(g_max_clk, c); g_hist[c]++; }
      }
    }
  }
}

int main(int argc, char **argv) {
  for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++)
    if (abs(i % 8 - j % 8) * abs(i / 8 - j / 8) == 2) jump[i] |= bit(j);
  int n = 0;
  for (int i = 0; i < 36; i++) for (int j = i + 1; j < 36; j++) { id[i][j] = id[j][i] = n; a[n] = i; b[n] = j; pm[n++] = bit(i) | bit(j); }
  ifstream sf(LATE_DIR + "seed");
  int t, x, y, d, r, v; B u;
  while (sf >> t >> x >> y >> d >> r >> u >> v) banned[{t, x, y, d}].push_back({r, u, v});
  string tag = argv[1];
  setup(tag); t = atoi(argv[1]);
  for (int dd = 16; dd < 48; dd++) {
    solve(t, 48, 41, dd); solve(t, 55, 46, dd);
    if (t >= 10) { solve(t, 53, 44, dd); solve(t, 53, 46, dd); }
  }
  cout << "VALID_CLK tag=" << tag << " total=" << g_total << " miss=" << g_miss
       << " zero=" << g_zero << " (" << fixed << setprecision(1) << (100.0 * g_zero / max(1LL, g_total - g_miss))
       << "%) MAX_CLK=" << g_max_clk << "\nHIST:";
  for (auto &[k, cnt] : g_hist) cout << " " << k << ":" << cnt;
  cout << "\n";
}
