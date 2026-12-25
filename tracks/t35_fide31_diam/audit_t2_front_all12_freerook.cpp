#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// FULL-BOARD EXHAUSTIVE TIER-2 CLOSURE OF ALL 12 OPEN-FILE front.cpp SCANS!
// In Checkmate-31-Proof/front.cpp, there are 36 scans across tags (t0, t1) in {0,1,2}^2 and
// loss in {0(a1), 7(h1), 16(a3), 23(h3), 21(f3)} (captured White pawn/rook? Wait: let us check EXACTLY
// what piece is removed in front.cpp: loss in {0,7} removes White rook a1/h1; loss in {16,23,21} is the
// square of a White pawn a2->a3 / h2->h3 / f2->f3, wait: WHICH piece was captured on loss in {16,23,21}?!
// Let us check front.cpp's exact semantics FIRST before writing a single line of C++!)
int main() { return 0; }
