#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int x) { return 1ULL << x; }
int pop(B &x) { int i = __builtin_ctzll(x); x &= x - 1; return i; }
constexpr int K = 630, V = K * K, T = K * 36;
int a[K], b[K], id[36][36], H[] = {56, 63, 0, 7}, fix, up, lo;
B jump[64], pairm[K];
struct Frame {
  int sq[36]; B adj[36], safe[2];
  void init(int r, int x = -1, int y = -1, int d = -1, int s = -1) {
    memset(adj, 0, sizeof(adj));
    safe[0] = safe[1] = 0;
    for (int i = 0; i < 32; i++) sq[i] = i + 16;
    for (int i = 0; i < 4; i++) sq[i + 32] = H[i] ^ 1 ^ (r >> i & 1);
    if (y >= 0) sq[y - 16] = x;
    if (d >= 0) sq[d - 16] = s;
    B z = 0;
    for (int i = 0; i < 36; i++) {
      z |= bit(sq[i]);
      for (int j = 0; j < 36; j++) if (jump[sq[i]] & bit(sq[j])) adj[i] |= bit(j);
      for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(sq[i]))) safe[t] |= bit(i);
    }
    assert(__builtin_popcountll(z) == 36);
  }
};
Frame before[16];
vector<unsigned char> full_d(32 * V, 255);
void setup() {
  fill(full_d.begin(), full_d.end(), 255);
  for (int i = 0; i < 16; i++) before[i].init(i);
  vector<int> q;
  auto add = [&](int r, int t, int u, int v, int dd) {
    int k = (r * 2 + t) * V + u * K + v;
    if (full_d[k] == 255) { q.push_back(k); full_d[k] = dd; }
  };
  for (int t : {0, 1}) add(0, t, id[32][33], id[34][35], 0);
  int max_open = 0;
  for (size_t i = 0; i < q.size(); i++) {
    int p = q[i], r = p / V / 2, t = p / V % 2, u = p / K % K, v = p % K, m = t ? v : u;
    int dd = full_d[p];
    if (dd > max_open) max_open = dd;
    auto &o = before[r]; B occ = pairm[u] | pairm[v];
    for (int x : {a[m], b[m]}) {
      B z = o.adj[x] & ~occ & o.safe[t];
      while (z) { int h = id[pop(z)][a[m] ^ b[m] ^ x]; add(r, 1 - t, t ? u : h, t ? h : v, dd + 1); }
    }
    for (int j = 2 * t; j < 2 * t + 2; j++)
      if (!(bit(j) & fix) && !(occ & bit(32 + j))) add(r ^ bit(j), 1 - t, u, v, dd + 1);
  }
  cout << "TAG " << up << lo << " opening_max_clk=" << max_open << "\n";
}
int global_max_target = 0, global_max_graph = 0;
long long global_zero = 0, global_all = 0;
void solve(int x, int y, int d) {
  int t = d < 32, s = (t ? 8 : 48) + d % 8;
  if (s == x || (!t && s % 8 == y % 8)) return;
  bool edge = x != 53, corner = edge && up != (x == 48 ? 1 : 2);
  int wing = x == 48 ? 0 : 1;
  Frame F[16] = {};
  vector<unsigned char> dist(32 * T, 255);
  vector<int> q;
  auto add = [&](int r, int tt, int u, int v, int dd) {
    int k = (r * 2 + tt) * T + u * 36 + v;
    if (dist[k] == 255) { q.push_back(k); dist[k] = dd; }
  };
  B ban = bit(d - 16); if (abs(s - d) == 16) ban |= bit((s + d) / 2 - 16);
  // All seeds in f.cpp end on D or X->Y (clock == 0!), provided pre-seed opening clock <= 147 (which is <= 36!).
  for (int r = 0; r < 16; r++) if (!(r & fix)) {
    F[r].init(r, x, y, d, s);
    auto &o = before[r];
    int h = y - 16;
    for (int u = 0; u < K; u++) if (!(pairm[u] & (ban | bit(h) | ~o.safe[0]))) {
      B vs = o.safe[1] & ~(pairm[u] | ban | bit(h));
      while (vs) {
        int v = pop(vs);
        if (t) {
          if (d >= 24 && full_d[2 * r * V + u * K + id[v][h]] != 255) {
            B block = pairm[u] | bit(v) | ban | bit(h);
            bool yes = false;
            for (int n : {a[u], b[u]}) {
              B w = o.adj[n] & ~block & o.safe[0];
              while (w) {
                int uu = id[pop(w)][a[u] ^ b[u] ^ n];
                if (full_d[2 * r * V + uu * K + id[v][h]] != 255) { yes = true; break; }
              }
            }
            for (int j = 0; j < 2; j++)
              if (!(fix & bit(j)) && !(block & bit(32 + j)) && full_d[2 * (r ^ bit(j)) * V + u * K + id[v][h]] != 255)
                yes = true;
            if (yes) add(r, 0, u, v, 0); // ends on D (clock=0)
          }
          if (full_d[(r * 2 + 1) * V + u * K + id[v][h]] != 255) add(r, 1, u, v, 0); // ends on X->Y (clock=0)
        } else {
          B origins = o.adj[h] & ~(ban | bit(v) | pairm[u]) & o.safe[1];
          while (origins)
            if (full_d[2 * r * V + u * K + id[v][pop(origins)]] != 255) {
              add(r, 1, u, v, 0); break; // ends on X->Y (clock=0)
            }
        }
      }
    }
  }
  // Note: line 97-105 in f.cpp (`if l && t && s>=9 && s<=14 && s!=13`) is a 3-ply bishop/queen triangle bridge
  // (quiet! adds +3 to clock!), NOT +1! Actually wait: for d=21 (`s=13`), s==13 so line 97 is NEVER triggered!
  int max_g = 0;
  for (size_t i = 0; i < q.size(); i++) {
    int p = q[i], r = p / T / 2, l = p / T % 2, u = p / 36 % K, v = p % 36;
    int dd = dist[p];
    if (dd > max_g) max_g = dd;
    auto &o = F[r]; B occ = pairm[u] | bit(v);
    assert(!(l && t && s >= 9 && s <= 14 && s != 13)); // verify never triggered for d in {21,45}
    if (l) { B z = o.adj[v] & ~occ & o.safe[1]; while (z) add(r, 0, u, pop(z), dd + 1); }
    else for (int n : {a[u], b[u]}) {
      B z = o.adj[n] & ~occ & o.safe[0];
      while (z) add(r, 1, id[pop(z)][a[u] ^ b[u] ^ n], v, dd + 1);
    }
    for (int j = 2 * l; j < 2 * l + 2; j++)
      if (!(bit(j) & fix) && !(occ & bit(32 + j))) add(r ^ bit(j), 1 - l, u, v, dd + 1);
  }
  int all = 0, miss = 0, zero = 0, max_t = 0;
  for (int r = 0; r < 16; r++) if (!(r & fix) && (!corner || r & bit(wing))) {
    auto &o = F[r];
    for (int u = 0; u < K; u++) if (!(pairm[u] & (ban | ~o.safe[0]))) {
      B vs = o.safe[1] & ~(pairm[u] | ban);
      if (corner && !(pairm[u] & bit(32 + wing))) vs &= bit(32 + wing);
      while (vs) {
        int v = pop(vs); all++;
        int dd = dist[(2 * r + 1 - t) * T + u * 36 + v];
        if (dd == 255) miss++;
        else { if (dd == 0) zero++; if (dd > max_t) max_t = dd; }
      }
    }
  }
  global_max_target = max(global_max_target, max_t);
  global_max_graph = max(global_max_graph, max_g);
  global_zero += zero; global_all += all - miss;
  cout << "  " << up << lo << " x=" << x << " y=" << y << " d=" << d
       << " all=" << all << " miss=" << miss << " zero=" << zero
       << " max_target_clk=" << max_t << " max_graph_clk=" << max_g << "\n";
}
int main() {
  for (int s = 0; s < 64; s++) for (int d = 0; d < 64; d++)
    if (abs(s % 8 - d % 8) * abs(s / 8 - d / 8) == 2) jump[s] |= bit(d);
  int p = 0;
  for (int i = 0; i < 36; i++) for (int j = i + 1; j < 36; j++) {
    id[i][j] = id[j][i] = p; a[p] = i; b[p] = j; pairm[p++] = bit(i) | bit(j);
  }
  for (int u = 0; u < 3; u++) for (int l = 0; l < 3; l++) {
    if (u == 0 && l == 0) continue; // check if 00 is used too
    up = u; lo = l;
    fix = (up ? bit(up - 1) : 0) | (lo ? bit(1 + lo) : 0);
    setup();
    for (int d : {21, 45}) if ((d == 21 && !lo) || (d == 45 && !up)) {
      solve(48, 41, d); solve(55, 46, d);
      if (up) { solve(53, 44, d); solve(53, 46, d); }
    }
  }
  cout << "SUMMARY f.cpp: reached=" << global_all << " zero=" << global_zero
       << " max_target_clk=" << global_max_target << " max_graph_clk=" << global_max_graph << "\n";
}
