/-
  Checkmate/SingleFile.lean

  Formalization and exact combinatorial derivation of the single-file checkmate
  count from `proofs/Single-File-Proof.md`:
  - Explicit 8×8 board geometry (White king + 1 checking White pawn vs Black king
    + k Black pawns on a single file).
  - Proof that a checking pawn attacks none of the 8 neighbors of the checked king.
  - Proof that the Black king must lie on an edge file (`a` or `h`).
  - Exact geometric classification into the 4 Corner shapes (5 optional pawn ranks)
    and 6 Below-Corner shapes (3 optional pawn ranks), proving the local geometry
    count `GeomCount k = 4 * C(5, k-1) + 6 * C(3, k-2)` for all `k` (total 176).
  - Exact proof of the six-pawn capture-budget obstruction (`0+1+2+3+4+5 = 15 > 14`),
    ruling out `k = 6` and yielding the exact admissible formula:
      `N(k) = 4 * C(5, k-1) + 6 * C(3, k-2)` for `1 ≤ k ≤ 5`, and `0` otherwise,
    with `N(1)+N(2)+N(3)+N(4)+N(5)+N(6) = 172` per winner (`344` combined).

  Exact correspondence:
  - proofs/Single-File-Proof.md (lines 1-45)
  - Note: Attainability of all 344 placements by legal White-first games is
    certified externally by `Single-File-Mates.pgn` / `verify_stacks.py`.
-/

namespace Checkmate.SingleFile

/-- Standard binomial coefficient `C(n, k)` on natural numbers (`0` when `k > n`). -/
def choose : Nat → Nat → Nat
  | _, 0 => 1
  | 0, _ + 1 => 0
  | n + 1, k + 1 => choose n k + choose n (k + 1)

/-- Integer-indexed binomial coefficient returning `0` for negative or out-of-range `k`,
    matching `Single-File-Proof.md` line 11 ("An out-of-range binomial coefficient is zero"). -/
def binom (n : Nat) (k : Int) : Nat :=
  if k < 0 then 0 else choose n k.toNat

/-- Local-geometry closed formula `4 * C(5, k-1) + 6 * C(3, k-2)`. -/
def geomFormula (k : Nat) : Nat :=
  4 * binom 5 ((k : Int) - 1) + 6 * binom 3 ((k : Int) - 2)

/-- Exact admissible single-file checkmate count per winner (with `k = 6` excluded
    by the 15 > 14 capture-budget obstruction). -/
def N (k : Nat) : Nat :=
  if k ≤ 5 then geomFormula k else 0

theorem N_values :
    N 0 = 0 ∧ N 1 = 4 ∧ N 2 = 26 ∧ N 3 = 58 ∧ N 4 = 58 ∧ N 5 = 26 ∧ N 6 = 0 := by
  decide

theorem N_total_172 :
    N 1 + N 2 + N 3 + N 4 + N 5 + N 6 = 172 := by
  decide

theorem N_both_colors_344 :
    2 * (N 1 + N 2 + N 3 + N 4 + N 5 + N 6) = 344 := by
  decide

theorem geomFormula_total_176 :
    geomFormula 1 + geomFormula 2 + geomFormula 3 +
    geomFormula 4 + geomFormula 5 + geomFormula 6 = 176 := by
  decide

/-!
## Explicit 8×8 Chessboard & Local Single-File Checkmate Geometry
-/

/-- Square on an 8×8 chessboard: `file ∈ 0..7` (a..h), `rank ∈ 0..7` (ranks 1..8). -/
structure Sq where
  file : Fin 8
  rank : Fin 8
  deriving DecidableEq, Repr

theorem Sq.ext {a b : Sq} (hf : a.file.val = b.file.val) (hr : a.rank.val = b.rank.val) : a = b := by
  cases a; cases b
  exact (Sq.mk.injEq ..).mpr ⟨Fin.ext hf, Fin.ext hr⟩

def absDiff (a b : Nat) : Nat :=
  if a ≤ b then b - a else a - b

/-- King adjacency on an 8×8 board (Chebyshev distance 1, distinct squares). -/
def kingAdj (a b : Sq) : Bool :=
  a != b && absDiff a.file.val b.file.val ≤ 1 && absDiff a.rank.val b.rank.val ≤ 1

/-- White pawn at `wp` attacks `sq` diagonally upward (`rank + 1`, adjacent file). -/
def wpAttacks (wp sq : Sq) : Bool :=
  sq.rank.val == wp.rank.val + 1 && absDiff wp.file.val sq.file.val == 1

/-- Black pawn at `bp` attacks `sq` diagonally downward (`rank - 1`, adjacent file). -/
def bpAttacks (bp sq : Sq) : Bool :=
  bp.rank.val == sq.rank.val + 1 && absDiff bp.file.val sq.file.val == 1

/-- Subset of ranks 2..7 (0-indexed ranks 1..6) occupied by Black pawns on a single file.
    Pawns cannot stand on rank 1 (`0`) or rank 8 (`7`). -/
structure PawnMask where
  r2 : Bool  -- rank index 1 (chess rank 2)
  r3 : Bool  -- rank index 2 (chess rank 3)
  r4 : Bool  -- rank index 3 (chess rank 4)
  r5 : Bool  -- rank index 4 (chess rank 5)
  r6 : Bool  -- rank index 5 (chess rank 6)
  r7 : Bool  -- rank index 6 (chess rank 7)
  deriving DecidableEq, Repr

namespace PawnMask

def hasRank (m : PawnMask) (r : Fin 8) : Bool :=
  match r.val with
  | 1 => m.r2
  | 2 => m.r3
  | 3 => m.r4
  | 4 => m.r5
  | 5 => m.r6
  | 6 => m.r7
  | _ => false

def b2n (b : Bool) : Nat := if b then 1 else 0

theorem b2n_le_one (b : Bool) : b2n b ≤ 1 := by
  cases b <;> decide

def count (m : PawnMask) : Nat :=
  b2n m.r2 + b2n m.r3 + b2n m.r4 + b2n m.r5 + b2n m.r6 + b2n m.r7

theorem count_le_six (m : PawnMask) : m.count ≤ 6 := by
  unfold count
  have h2 := b2n_le_one m.r2
  have h3 := b2n_le_one m.r3
  have h4 := b2n_le_one m.r4
  have h5 := b2n_le_one m.r5
  have h6 := b2n_le_one m.r6
  have h7 := b2n_le_one m.r7
  omega

end PawnMask

def hasBlackPawn (pf : Fin 8) (m : PawnMask) (sq : Sq) : Bool :=
  sq.file == pf && m.hasRank sq.rank

/-- A single-file checkmate configuration (winner normalized to White):
    White King `wk`, checking White Pawn `wp`, Black King `bk`,
    and Black pawns on file `pf` with rank mask `pmask`. -/
structure SingleFileCfg where
  wk : Sq
  wp : Sq
  bk : Sq
  pf : Fin 8
  pmask : PawnMask
  deriving DecidableEq, Repr

/-- Exact local chess checkmate geometry on an 8×8 board:
    1. All pieces occupy distinct squares.
    2. Checking White pawn stands on rank 3..7 (`2 ≤ wp.rank ≤ 6`, since a pawn on rank 2
       cannot be the endpoint of a White pawn move, and pawns cannot sit on rank 1 or 8).
    3. Kings are not adjacent.
    4. White pawn gives check to Black king.
    5. Every square adjacent to Black king is either occupied by a Black pawn,
       attacked by White king, or attacked by White pawn (this also forces White king
       to defend White pawn so Black king cannot capture it).
    6. No Black pawn can capture the checking White pawn. -/
structure IsSingleFileMateGeom (cfg : SingleFileCfg) : Prop where
  wk_ne_wp : cfg.wk ≠ cfg.wp
  wk_ne_bk : cfg.wk ≠ cfg.bk
  wp_ne_bk : cfg.wp ≠ cfg.bk
  no_bp_on_wk : hasBlackPawn cfg.pf cfg.pmask cfg.wk = false
  no_bp_on_wp : hasBlackPawn cfg.pf cfg.pmask cfg.wp = false
  no_bp_on_bk : hasBlackPawn cfg.pf cfg.pmask cfg.bk = false
  wp_rank_ge_2 : 2 ≤ cfg.wp.rank.val
  wp_rank_le_6 : cfg.wp.rank.val ≤ 6
  kings_apart : kingAdj cfg.wk cfg.bk = false
  wp_checks_bk : wpAttacks cfg.wp cfg.bk = true
  no_king_escape : ∀ sq : Sq, kingAdj cfg.bk sq = true →
    hasBlackPawn cfg.pf cfg.pmask sq = true ∨
    kingAdj cfg.wk sq = true ∨
    wpAttacks cfg.wp sq = true
  no_bp_captures_wp : ∀ sq : Sq, hasBlackPawn cfg.pf cfg.pmask sq = true →
    bpAttacks sq cfg.wp = false

/-!
## Fundamental Geometric Lemmas (`Single-File-Proof.md` lines 25-33)
-/

private theorem absDiff_eq_one_iff {a b : Nat} :
    absDiff a b = 1 ↔ (a + 1 = b ∨ b + 1 = a) := by
  unfold absDiff
  split <;> omega

private theorem absDiff_le_one_iff {a b : Nat} :
    absDiff a b ≤ 1 ↔ (a ≤ b + 1 ∧ b ≤ a + 1) := by
  unfold absDiff
  split <;> omega

private theorem kingAdj_iff {a b : Sq} :
    kingAdj a b = true ↔
      a ≠ b ∧ (a.file.val ≤ b.file.val + 1 ∧ b.file.val ≤ a.file.val + 1) ∧
      (a.rank.val ≤ b.rank.val + 1 ∧ b.rank.val ≤ a.rank.val + 1) := by
  unfold kingAdj
  simp only [Bool.and_eq_true, bne_iff_ne, decide_eq_true_eq, absDiff_le_one_iff]
  constructor
  · rintro ⟨⟨hne, hf⟩, hr⟩; exact ⟨hne, hf, hr⟩
  · rintro ⟨hne, hf, hr⟩; exact ⟨⟨hne, hf⟩, hr⟩

private theorem wpAttacks_iff {wp sq : Sq} :
    wpAttacks wp sq = true ↔
      sq.rank.val = wp.rank.val + 1 ∧ (wp.file.val + 1 = sq.file.val ∨ sq.file.val + 1 = wp.file.val) := by
  unfold wpAttacks
  simp only [Bool.and_eq_true, beq_iff_eq, absDiff_eq_one_iff]

/-- **Checking-Pawn Neighborhood Lemma (`Single-File-Proof.md` line 25):**
    A checking White pawn attacks NONE of the squares adjacent to the checked Black king,
    because its other attack square lies two files away on the same rank. -/
theorem wp_attacks_no_bk_neighbor {wp bk sq : Sq}
    (hchk : wpAttacks wp bk = true) (hadj : kingAdj bk sq = true) :
    wpAttacks wp sq = false := by
  cases h : wpAttacks wp sq with
  | false => rfl
  | true =>
    exfalso
    rw [wpAttacks_iff] at hchk h
    rw [kingAdj_iff] at hadj
    have hrank : sq.rank = bk.rank := Fin.ext (by omega)
    have hfile_ne : sq.file.val ≠ bk.file.val := by
      intro hf
      apply hadj.1
      cases bk; cases sq
      simp only [Sq.mk.injEq] at *
      exact ⟨Fin.ext hf.symm, hrank.symm⟩
    omega

/-- Simplified neighbor coverage: every neighbor of `bk` is either occupied by a Black pawn
    or attacked by `wk`. -/
theorem neighbor_covered {cfg : SingleFileCfg} (h : IsSingleFileMateGeom cfg)
    {sq : Sq} (hadj : kingAdj cfg.bk sq = true) :
    hasBlackPawn cfg.pf cfg.pmask sq = true ∨ kingAdj cfg.wk sq = true := by
  rcases h.no_king_escape sq hadj with hbp | hwk | hwp
  · exact Or.inl hbp
  · exact Or.inr hwk
  · rw [wp_attacks_no_bk_neighbor h.wp_checks_bk hadj] at hwp
    contradiction

/-- The White king must defend the checking White pawn (`kingAdj wk wp = true`). -/
theorem wk_defends_wp {cfg : SingleFileCfg} (h : IsSingleFileMateGeom cfg) :
    kingAdj cfg.wk cfg.wp = true := by
  have hchk := wpAttacks_iff.mp h.wp_checks_bk
  have hadj : kingAdj cfg.bk cfg.wp = true := by
    rw [kingAdj_iff]
    exact ⟨h.wp_ne_bk.symm, by omega, by omega⟩
  rcases neighbor_covered h hadj with hbp | hwk
  · rw [h.no_bp_on_wp] at hbp; contradiction
  · exact hwk

/-- Helper: if two squares on distinct files are both neighbors of `bk` and neither is
    attacked by `wk`, we obtain a contradiction (since Black pawns lie on a single file `pf`). -/
private theorem two_uncovered_distinct_files_false {cfg : SingleFileCfg}
    (h : IsSingleFileMateGeom cfg) {s₁ s₂ : Sq}
    (ha₁ : kingAdj cfg.bk s₁ = true) (ha₂ : kingAdj cfg.bk s₂ = true)
    (hw₁ : kingAdj cfg.wk s₁ = false) (hw₂ : kingAdj cfg.wk s₂ = false)
    (hfile : s₁.file ≠ s₂.file) : False := by
  have hb₁ : hasBlackPawn cfg.pf cfg.pmask s₁ = true := by
    rcases neighbor_covered h ha₁ with h1 | h2
    · exact h1
    · rw [hw₁] at h2; contradiction
  have hb₂ : hasBlackPawn cfg.pf cfg.pmask s₂ = true := by
    rcases neighbor_covered h ha₂ with h1 | h2
    · exact h1
    · rw [hw₂] at h2; contradiction
  unfold hasBlackPawn at hb₁ hb₂
  simp only [Bool.and_eq_true, beq_iff_eq] at hb₁ hb₂
  exact hfile (hb₁.1.trans hb₂.1.symm)

/-- **Edge-File Lemma (`Single-File-Proof.md` line 27-29):**
    In every local single-file checkmate, the Black king stands on the a-file or h-file. -/
theorem bk_on_edge_file {cfg : SingleFileCfg} (h : IsSingleFileMateGeom cfg) :
    cfg.bk.file.val = 0 ∨ cfg.bk.file.val = 7 := by
  if hedge : cfg.bk.file.val = 0 ∨ cfg.bk.file.val = 7 then exact hedge else
  exfalso
  have hbf_ge : 1 ≤ cfg.bk.file.val := by omega
  have hbf_le : cfg.bk.file.val ≤ 6 := by
    have := cfg.bk.file.isLt; omega
  have hchk := wpAttacks_iff.mp h.wp_checks_bk
  have hbr_ge : 3 ≤ cfg.bk.rank.val := by have := h.wp_rank_ge_2; omega
  have hbr_le : cfg.bk.rank.val ≤ 7 := by have := cfg.bk.rank.isLt; omega
  have hka : ¬ (cfg.wk.file.val ≤ cfg.bk.file.val + 1 ∧ cfg.bk.file.val ≤ cfg.wk.file.val + 1 ∧
                cfg.wk.rank.val ≤ cfg.bk.rank.val + 1 ∧ cfg.bk.rank.val ≤ cfg.wk.rank.val + 1) := by
    intro ⟨h1, h2, h3, h4⟩
    have htrue : kingAdj cfg.wk cfg.bk = true :=
      kingAdj_iff.mpr ⟨h.wk_ne_bk, ⟨h1, h2⟩, ⟨h3, h4⟩⟩
    rw [h.kings_apart] at htrue; contradiction
  -- Split on rank 8 (`bk.rank = 7`) vs below rank 8 (`bk.rank ≤ 6`).
  by_cases htop : cfg.bk.rank.val = 7
  · -- At rank 8, both `(f-1, 7)` and `(f+1, 7)` cannot hold Black pawns (rank 8),
    -- so `wk` must attack both, forcing `wk` adjacent to `bk`.
    let sL : Sq := ⟨⟨cfg.bk.file.val - 1, by omega⟩, ⟨7, by decide⟩⟩
    let sR : Sq := ⟨⟨cfg.bk.file.val + 1, by omega⟩, ⟨7, by decide⟩⟩
    have haL : kingAdj cfg.bk sL = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.file.val) heq; dsimp [sL] at this; omega, by dsimp [sL]; omega, by dsimp [sL]; omega⟩
    have haR : kingAdj cfg.bk sR = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.file.val) heq; dsimp [sR] at this; omega, by dsimp [sR]; omega, by dsimp [sR]; omega⟩
    have hnoL : hasBlackPawn cfg.pf cfg.pmask sL = false := by simp [hasBlackPawn, PawnMask.hasRank, sL]
    have hnoR : hasBlackPawn cfg.pf cfg.pmask sR = false := by simp [hasBlackPawn, PawnMask.hasRank, sR]
    have hwL : kingAdj cfg.wk sL = true := by
      rcases neighbor_covered h haL with h1 | h2
      · rw [hnoL] at h1; contradiction
      · exact h2
    have hwR : kingAdj cfg.wk sR = true := by
      rcases neighbor_covered h haR with h1 | h2
      · rw [hnoR] at h1; contradiction
      · exact h2
    have hL := kingAdj_iff.mp hwL
    have hR := kingAdj_iff.mp hwR
    dsimp [sL, sR] at hL hR
    exact hka ⟨by omega, by omega, by omega, by omega⟩
  · -- Below rank 8 (`3 ≤ r ≤ 6`), all six squares `(f-1..f+1, r±1)` are valid neighbors of `bk`.
    have hbr_le6 : cfg.bk.rank.val ≤ 6 := by omega
    let mkSq (df dr : Int) (hdf : 0 ≤ (cfg.bk.file.val : Int) + df ∧ (cfg.bk.file.val : Int) + df < 8)
        (hdr : 0 ≤ (cfg.bk.rank.val : Int) + dr ∧ (cfg.bk.rank.val : Int) + dr < 8) : Sq :=
      ⟨⟨((cfg.bk.file.val : Int) + df).toNat, by omega⟩,
       ⟨((cfg.bk.rank.val : Int) + dr).toNat, by omega⟩⟩
    -- Case split on `wk.rank` relative to `bk.rank`
    by_cases hwr_lt : cfg.wk.rank.val ≤ cfg.bk.rank.val - 1
    · -- `wk` cannot attack any square on row `bk.rank + 1`: `(f-1, r+1)` and `(f, r+1)` uncovered
      let s1 : Sq := ⟨⟨cfg.bk.file.val - 1, by omega⟩, ⟨cfg.bk.rank.val + 1, by omega⟩⟩
      let s2 : Sq := ⟨⟨cfg.bk.file.val, by omega⟩, ⟨cfg.bk.rank.val + 1, by omega⟩⟩
      have ha1 : kingAdj cfg.bk s1 = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [s1] at this; omega, by dsimp [s1]; omega, by dsimp [s1]; omega⟩
      have ha2 : kingAdj cfg.bk s2 = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [s2] at this; omega, by dsimp [s2]; omega, by dsimp [s2]; omega⟩
      have hw1 : kingAdj cfg.wk s1 = false := by
        cases h1 : kingAdj cfg.wk s1 with
        | false => rfl
        | true => exfalso; have := kingAdj_iff.mp h1; dsimp [s1] at this; omega
      have hw2 : kingAdj cfg.wk s2 = false := by
        cases h2 : kingAdj cfg.wk s2 with
        | false => rfl
        | true => exfalso; have := kingAdj_iff.mp h2; dsimp [s2] at this; omega
      exact two_uncovered_distinct_files_false h ha1 ha2 hw1 hw2 (by intro heq; have := congrArg Fin.val heq; dsimp [s1, s2] at this; omega)
    · by_cases hwr_gt : cfg.bk.rank.val + 1 ≤ cfg.wk.rank.val
      · -- `wk` cannot attack any square on row `bk.rank - 1`: `(f-1, r-1)` and `(f, r-1)` uncovered
        let s1 : Sq := ⟨⟨cfg.bk.file.val - 1, by omega⟩, ⟨cfg.bk.rank.val - 1, by omega⟩⟩
        let s2 : Sq := ⟨⟨cfg.bk.file.val, by omega⟩, ⟨cfg.bk.rank.val - 1, by omega⟩⟩
        have ha1 : kingAdj cfg.bk s1 = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [s1] at this; omega, by dsimp [s1]; omega, by dsimp [s1]; omega⟩
        have ha2 : kingAdj cfg.bk s2 = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [s2] at this; omega, by dsimp [s2]; omega, by dsimp [s2]; omega⟩
        have hw1 : kingAdj cfg.wk s1 = false := by
          cases h1 : kingAdj cfg.wk s1 with
          | false => rfl
          | true => exfalso; have := kingAdj_iff.mp h1; dsimp [s1] at this; omega
        have hw2 : kingAdj cfg.wk s2 = false := by
          cases h2 : kingAdj cfg.wk s2 with
          | false => rfl
          | true => exfalso; have := kingAdj_iff.mp h2; dsimp [s2] at this; omega
        exact two_uncovered_distinct_files_false h ha1 ha2 hw1 hw2 (by intro heq; have := congrArg Fin.val heq; dsimp [s1, s2] at this; omega)
      · -- `wk.rank = bk.rank`, so `|wk.file - bk.file| ≥ 2`
        have hwr_eq : cfg.wk.rank.val = cfg.bk.rank.val := by omega
        have hwf_far : cfg.wk.file.val + 2 ≤ cfg.bk.file.val ∨ cfg.bk.file.val + 2 ≤ cfg.wk.file.val := by
          if hfar : cfg.wk.file.val + 2 ≤ cfg.bk.file.val ∨ cfg.bk.file.val + 2 ≤ cfg.wk.file.val then
            exact hfar
          else
            exact absurd ⟨by omega, by omega, by omega, by omega⟩ hka
        rcases hwf_far with hleft | hright
        · -- `wk` is far left: `(f, r+1)` and `(f+1, r+1)` uncovered
          let s1 : Sq := ⟨⟨cfg.bk.file.val, by omega⟩, ⟨cfg.bk.rank.val + 1, by omega⟩⟩
          let s2 : Sq := ⟨⟨cfg.bk.file.val + 1, by omega⟩, ⟨cfg.bk.rank.val + 1, by omega⟩⟩
          have ha1 : kingAdj cfg.bk s1 = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [s1] at this; omega, by dsimp [s1]; omega, by dsimp [s1]; omega⟩
          have ha2 : kingAdj cfg.bk s2 = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [s2] at this; omega, by dsimp [s2]; omega, by dsimp [s2]; omega⟩
          have hw1 : kingAdj cfg.wk s1 = false := by
            cases h1 : kingAdj cfg.wk s1 with
            | false => rfl
            | true => exfalso; have := kingAdj_iff.mp h1; dsimp [s1] at this; omega
          have hw2 : kingAdj cfg.wk s2 = false := by
            cases h2 : kingAdj cfg.wk s2 with
            | false => rfl
            | true => exfalso; have := kingAdj_iff.mp h2; dsimp [s2] at this; omega
          exact two_uncovered_distinct_files_false h ha1 ha2 hw1 hw2 (by intro heq; have := congrArg Fin.val heq; dsimp [s1, s2] at this; omega)
        · -- `wk` is far right: `(f-1, r+1)` and `(f, r+1)` uncovered
          let s1 : Sq := ⟨⟨cfg.bk.file.val - 1, by omega⟩, ⟨cfg.bk.rank.val + 1, by omega⟩⟩
          let s2 : Sq := ⟨⟨cfg.bk.file.val, by omega⟩, ⟨cfg.bk.rank.val + 1, by omega⟩⟩
          have ha1 : kingAdj cfg.bk s1 = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [s1] at this; omega, by dsimp [s1]; omega, by dsimp [s1]; omega⟩
          have ha2 : kingAdj cfg.bk s2 = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [s2] at this; omega, by dsimp [s2]; omega, by dsimp [s2]; omega⟩
          have hw1 : kingAdj cfg.wk s1 = false := by
            cases h1 : kingAdj cfg.wk s1 with
            | false => rfl
            | true => exfalso; have := kingAdj_iff.mp h1; dsimp [s1] at this; omega
          have hw2 : kingAdj cfg.wk s2 = false := by
            cases h2 : kingAdj cfg.wk s2 with
            | false => rfl
            | true => exfalso; have := kingAdj_iff.mp h2; dsimp [s2] at this; omega
          exact two_uncovered_distinct_files_false h ha1 ha2 hw1 hw2 (by intro heq; have := congrArg Fin.val heq; dsimp [s1, s2] at this; omega)

/-!
## Horizontal Reflection & Exact Shape Classification (`Corner` vs `BelowCorner`)
-/

def flipFile (f : Fin 8) : Fin 8 := ⟨7 - f.val, by omega⟩
def flipSq (sq : Sq) : Sq := ⟨flipFile sq.file, sq.rank⟩
def flipCfg (cfg : SingleFileCfg) : SingleFileCfg :=
  ⟨flipSq cfg.wk, flipSq cfg.wp, flipSq cfg.bk, flipFile cfg.pf, cfg.pmask⟩

@[simp] theorem flipFile_flipFile (f : Fin 8) : flipFile (flipFile f) = f := by
  apply Fin.ext; dsimp [flipFile]; omega

@[simp] theorem flipSq_flipSq (sq : Sq) : flipSq (flipSq sq) = sq := by
  cases sq; simp [flipSq]

@[simp] theorem flipCfg_flipCfg (cfg : SingleFileCfg) : flipCfg (flipCfg cfg) = cfg := by
  cases cfg; simp [flipCfg]

private theorem absDiff_flipFile (a b : Fin 8) :
    absDiff (flipFile a).val (flipFile b).val = absDiff a.val b.val := by
  dsimp [flipFile, absDiff]
  have ha := a.isLt; have hb := b.isLt
  split <;> split <;> omega

private theorem kingAdj_flipSq (a b : Sq) : kingAdj (flipSq a) (flipSq b) = kingAdj a b := by
  have hne : (flipSq a != flipSq b) = (a != b) := by
    by_cases h : a = b
    · subst h; simp
    · have h' : flipSq a ≠ flipSq b := fun heq => h (by simpa using congrArg flipSq heq)
      simp only [bne, beq_false_of_ne h, beq_false_of_ne h']
  unfold kingAdj
  rw [hne]
  dsimp only [flipSq]
  simp only [absDiff_flipFile]
  rfl

private theorem wpAttacks_flipSq (wp sq : Sq) : wpAttacks (flipSq wp) (flipSq sq) = wpAttacks wp sq := by
  simp only [wpAttacks, flipSq, absDiff_flipFile]

private theorem bpAttacks_flipSq (bp sq : Sq) : bpAttacks (flipSq bp) (flipSq sq) = bpAttacks bp sq := by
  simp only [bpAttacks, flipSq, absDiff_flipFile]

private theorem hasBlackPawn_flipSq (pf : Fin 8) (m : PawnMask) (sq : Sq) :
    hasBlackPawn (flipFile pf) m (flipSq sq) = hasBlackPawn pf m sq := by
  have h : (flipFile sq.file == flipFile pf) = (sq.file == pf) := by
    by_cases heq : sq.file = pf
    · subst heq; simp
    · have h' : flipFile sq.file ≠ flipFile pf := fun h1 => heq (by simpa using congrArg flipFile h1)
      have h1 : (flipFile sq.file == flipFile pf) = false := beq_false_of_ne h'
      have h2 : (sq.file == pf) = false := beq_false_of_ne heq
      rw [h1, h2]
  simp only [hasBlackPawn, flipSq, h]

theorem isSingleFileMateGeom_flip {cfg : SingleFileCfg} (h : IsSingleFileMateGeom cfg) :
    IsSingleFileMateGeom (flipCfg cfg) where
  wk_ne_wp := fun heq => h.wk_ne_wp (by simpa [flipCfg] using congrArg flipSq heq)
  wk_ne_bk := fun heq => h.wk_ne_bk (by simpa [flipCfg] using congrArg flipSq heq)
  wp_ne_bk := fun heq => h.wp_ne_bk (by simpa [flipCfg] using congrArg flipSq heq)
  no_bp_on_wk := by simpa [flipCfg, hasBlackPawn_flipSq] using h.no_bp_on_wk
  no_bp_on_wp := by simpa [flipCfg, hasBlackPawn_flipSq] using h.no_bp_on_wp
  no_bp_on_bk := by simpa [flipCfg, hasBlackPawn_flipSq] using h.no_bp_on_bk
  wp_rank_ge_2 := h.wp_rank_ge_2
  wp_rank_le_6 := h.wp_rank_le_6
  kings_apart := by simpa [flipCfg, kingAdj_flipSq] using h.kings_apart
  wp_checks_bk := by simpa [flipCfg, wpAttacks_flipSq] using h.wp_checks_bk
  no_king_escape := fun sq hadj => by
    have hadj' : kingAdj cfg.bk (flipSq sq) = true := by
      have h1 := kingAdj_flipSq cfg.bk (flipSq sq)
      rw [flipSq_flipSq] at h1
      rw [← h1]; exact hadj
    rcases h.no_king_escape (flipSq sq) hadj' with h1 | h2 | h3
    · left
      have heq := hasBlackPawn_flipSq cfg.pf cfg.pmask (flipSq sq)
      rw [flipSq_flipSq] at heq; dsimp [flipCfg]; rw [heq]; exact h1
    · right; left
      have heq := kingAdj_flipSq cfg.wk (flipSq sq)
      rw [flipSq_flipSq] at heq; dsimp [flipCfg]; rw [heq]; exact h2
    · right; right
      have heq := wpAttacks_flipSq cfg.wp (flipSq sq)
      rw [flipSq_flipSq] at heq; dsimp [flipCfg]; rw [heq]; exact h3
  no_bp_captures_wp := fun sq hbp => by
    have hbp' : hasBlackPawn cfg.pf cfg.pmask (flipSq sq) = true := by
      have heq := hasBlackPawn_flipSq cfg.pf cfg.pmask (flipSq sq)
      rw [flipSq_flipSq] at heq; rw [← heq]; exact hbp
    have heq := bpAttacks_flipSq (flipSq sq) cfg.wp
    rw [flipSq_flipSq] at heq
    dsimp [flipCfg]; rw [heq]
    exact h.no_bp_captures_wp (flipSq sq) hbp'

/-- Helper square constructor from literal coordinates `< 8`. -/
abbrev mkSq (f r : Nat) (hf : f < 8 := by decide) (hr : r < 8 := by decide) : Sq :=
  ⟨⟨f, hf⟩, ⟨r, hr⟩⟩

/-- **Shape 1 (Corner, a-file):** `Ka8`, `wp = b7`, `wk ∈ {c7, c8}`, `pf = a`, `a7` occupied. -/
def IsCornerA (cfg : SingleFileCfg) : Prop :=
  cfg.bk = mkSq 0 7 ∧
  cfg.wp = mkSq 1 6 ∧
  (cfg.wk = mkSq 2 6 ∨ cfg.wk = mkSq 2 7) ∧
  cfg.pf = ⟨0, by decide⟩ ∧
  cfg.pmask.r7 = true

/-- **Shape 2 (Below-Corner, a-file):** `K` on `a4/a5/a6` (`r ∈ {3,4,5}`),
    `wp = (b, r-1)`, `wk = (c, r)`, `pf = a`, Black pawns on `(a, r-1)` and `(a, r+1)`,
    and no Black pawn on `(a, r)`. -/
def IsBelowCornerA (cfg : SingleFileCfg) : Prop :=
  cfg.pf = ⟨0, by decide⟩ ∧
  ((cfg.bk = mkSq 0 3 ∧ cfg.wp = mkSq 1 2 ∧ cfg.wk = mkSq 2 3 ∧
      cfg.pmask.r3 = true ∧ cfg.pmask.r4 = false ∧ cfg.pmask.r5 = true) ∨
   (cfg.bk = mkSq 0 4 ∧ cfg.wp = mkSq 1 3 ∧ cfg.wk = mkSq 2 4 ∧
      cfg.pmask.r4 = true ∧ cfg.pmask.r5 = false ∧ cfg.pmask.r6 = true) ∨
   (cfg.bk = mkSq 0 5 ∧ cfg.wp = mkSq 1 4 ∧ cfg.wk = mkSq 2 5 ∧
      cfg.pmask.r5 = true ∧ cfg.pmask.r6 = false ∧ cfg.pmask.r7 = true))

/-- Complete classification on the a-file (`bk.file = 0`). -/
theorem aFile_classification {cfg : SingleFileCfg}
    (h : IsSingleFileMateGeom cfg) (ha : cfg.bk.file.val = 0) :
    IsCornerA cfg ∨ IsBelowCornerA cfg := by
  have hchk := wpAttacks_iff.mp h.wp_checks_bk
  have hdef := kingAdj_iff.mp (wk_defends_wp h)
  have hwp_file : cfg.wp.file.val = 1 := by omega
  have hka : ¬ (cfg.wk.file.val ≤ 1 ∧
                cfg.wk.rank.val ≤ cfg.bk.rank.val + 1 ∧ cfg.bk.rank.val ≤ cfg.wk.rank.val + 1) := by
    intro ⟨h1, h2, h3⟩
    have htrue : kingAdj cfg.wk cfg.bk = true :=
      kingAdj_iff.mpr ⟨h.wk_ne_bk, ⟨by omega, by omega⟩, ⟨h2, h3⟩⟩
    rw [h.kings_apart] at htrue; contradiction
  by_cases htop : cfg.bk.rank.val = 7
  · -- Corner: `bk = a8`, `wp = b7`
    left
    have hbk_eq : cfg.bk = mkSq 0 7 := Sq.ext ha htop
    have hwp_eq : cfg.wp = mkSq 1 6 := Sq.ext hwp_file (by dsimp [mkSq]; omega)
    -- `b8` cannot hold a Black pawn, so `wk` must attack `b8`
    have hab8 : kingAdj cfg.bk (mkSq 1 7) = true := by rw [hbk_eq]; decide
    have hnob8 : hasBlackPawn cfg.pf cfg.pmask (mkSq 1 7) = false := by
      simp [hasBlackPawn, PawnMask.hasRank]
    have hwb8 : kingAdj cfg.wk (mkSq 1 7) = true := by
      rcases neighbor_covered h hab8 with h1 | h2
      · rw [hnob8] at h1; contradiction
      · exact h2
    have hb8 := kingAdj_iff.mp hwb8
    dsimp [mkSq] at hb8
    have hwk_f : cfg.wk.file.val = 2 := by omega
    have hwk_r : cfg.wk.rank.val = 6 ∨ cfg.wk.rank.val = 7 := by
      have := cfg.wk.rank.isLt; omega
    have hwk_eq : cfg.wk = mkSq 2 6 ∨ cfg.wk = mkSq 2 7 := by
      rcases hwk_r with hr6 | hr7
      · exact Or.inl (Sq.ext hwk_f hr6)
      · exact Or.inr (Sq.ext hwk_f hr7)
    -- `a7` is not attacked by `wk` (`file = 2`), so it MUST hold a Black pawn
    have haa7 : kingAdj cfg.bk (mkSq 0 6) = true := by rw [hbk_eq]; decide
    have hwa7 : kingAdj cfg.wk (mkSq 0 6) = false := by
      rcases hwk_eq with h1 | h2
      · rw [h1]; decide
      · rw [h2]; decide
    have hbpa7 : hasBlackPawn cfg.pf cfg.pmask (mkSq 0 6) = true := by
      rcases neighbor_covered h haa7 with h1 | h2
      · exact h1
      · rw [hwa7] at h2; contradiction
    unfold hasBlackPawn PawnMask.hasRank at hbpa7
    simp only [Bool.and_eq_true, beq_iff_eq] at hbpa7
    exact ⟨hbk_eq, hwp_eq, hwk_eq, hbpa7.1.symm, hbpa7.2⟩
  · -- Below the corner: `3 ≤ bk.rank ≤ 6`, `wp = (1, r - 1)`
    right
    have hbr_ge : 3 ≤ cfg.bk.rank.val := by have := h.wp_rank_ge_2; omega
    have hbr_le : cfg.bk.rank.val ≤ 6 := by have := cfg.bk.rank.isLt; omega
    -- If `wk.rank ≤ bk.rank - 1`, then `(0, r+1)` and `(1, r+1)` are both uncovered -> contradiction!
    have hwk_r_ge : cfg.bk.rank.val ≤ cfg.wk.rank.val := by
      if hge : cfg.bk.rank.val ≤ cfg.wk.rank.val then exact hge else
      exfalso
      let s1 : Sq := ⟨⟨0, by decide⟩, ⟨cfg.bk.rank.val + 1, by omega⟩⟩
      let s2 : Sq := ⟨⟨1, by decide⟩, ⟨cfg.bk.rank.val + 1, by omega⟩⟩
      have ha1 : kingAdj cfg.bk s1 = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [s1] at this; omega, by dsimp [s1]; omega, by dsimp [s1]; omega⟩
      have ha2 : kingAdj cfg.bk s2 = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [s2] at this; omega, by dsimp [s2]; omega, by dsimp [s2]; omega⟩
      have hw1 : kingAdj cfg.wk s1 = false := by
        cases h1 : kingAdj cfg.wk s1 with
        | false => rfl
        | true => exfalso; have := kingAdj_iff.mp h1; dsimp [s1] at this; omega
      have hw2 : kingAdj cfg.wk s2 = false := by
        cases h2 : kingAdj cfg.wk s2 with
        | false => rfl
        | true => exfalso; have := kingAdj_iff.mp h2; dsimp [s2] at this; omega
      exact two_uncovered_distinct_files_false h ha1 ha2 hw1 hw2 (by dsimp [s1, s2]; decide)
    -- Since `wk` defends `wp` (on rank `r - 1`), `wk.rank ≤ r`; hence `wk.rank = r` and `wk.file = 2`!
    have hwk_r_eq : cfg.wk.rank.val = cfg.bk.rank.val := by omega
    have hwk_f_eq : cfg.wk.file.val = 2 := by
      have hnotle1 : ¬ cfg.wk.file.val ≤ 1 := fun h1 => hka ⟨h1, by omega, by omega⟩
      omega
    -- Both `(0, r-1)` and `(0, r+1)` are uncovered by `wk = (2, r)`, so both hold Black pawns!
    let sLo : Sq := ⟨⟨0, by decide⟩, ⟨cfg.bk.rank.val - 1, by omega⟩⟩
    let sHi : Sq := ⟨⟨0, by decide⟩, ⟨cfg.bk.rank.val + 1, by omega⟩⟩
    have haLo : kingAdj cfg.bk sLo = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [sLo] at this; omega, by dsimp [sLo]; omega, by dsimp [sLo]; omega⟩
    have haHi : kingAdj cfg.bk sHi = true := kingAdj_iff.mpr ⟨by intro heq; have := congrArg (fun s => s.rank.val) heq; dsimp [sHi] at this; omega, by dsimp [sHi]; omega, by dsimp [sHi]; omega⟩
    have hwLo : kingAdj cfg.wk sLo = false := by
      cases h1 : kingAdj cfg.wk sLo with
      | false => rfl
      | true => exfalso; have := kingAdj_iff.mp h1; dsimp [sLo] at this; omega
    have hwHi : kingAdj cfg.wk sHi = false := by
      cases h1 : kingAdj cfg.wk sHi with
      | false => rfl
      | true => exfalso; have := kingAdj_iff.mp h1; dsimp [sHi] at this; omega
    have hbpLo : hasBlackPawn cfg.pf cfg.pmask sLo = true := by
      rcases neighbor_covered h haLo with h1 | h2
      · exact h1
      · rw [hwLo] at h2; contradiction
    have hbpHi : hasBlackPawn cfg.pf cfg.pmask sHi = true := by
      rcases neighbor_covered h haHi with h1 | h2
      · exact h1
      · rw [hwHi] at h2; contradiction
    unfold hasBlackPawn at hbpLo hbpHi
    simp only [Bool.and_eq_true, beq_iff_eq] at hbpLo hbpHi
    have hpf0 : cfg.pf = ⟨0, by decide⟩ := hbpLo.1.symm
    have hnobk := h.no_bp_on_bk
    unfold hasBlackPawn at hnobk
    have hbkf0 : cfg.bk.file = ⟨0, by decide⟩ := Fin.ext ha
    rw [hbkf0, hpf0] at hnobk
    simp only [beq_self_eq_true, Bool.true_and] at hnobk
    -- `bk.rank` cannot be 6 because `sHi` would be rank index 7 (`hasRank 7 = false`)
    have hbr_cases : cfg.bk.rank.val = 3 ∨ cfg.bk.rank.val = 4 ∨ cfg.bk.rank.val = 5 := by
      by_cases h6 : cfg.bk.rank.val = 6
      · exfalso
        have hhi7 : sHi.rank.val = 7 := by dsimp [sHi]; omega
        have hfalse : cfg.pmask.hasRank sHi.rank = false := by
          unfold PawnMask.hasRank; rw [hhi7]; rfl
        rw [hfalse] at hbpHi; exact absurd hbpHi.2 (by decide)
      · omega
    refine ⟨hpf0, ?_⟩
    rcases hbr_cases with hr3 | hr4 | hr5
    · left
      refine ⟨Sq.ext ha hr3, Sq.ext hwp_file (by dsimp [mkSq]; omega), Sq.ext hwk_f_eq (by dsimp [mkSq]; omega), ?_, ?_, ?_⟩
      · have h2 : sLo.rank.val = 2 := by dsimp [sLo]; omega
        simpa [PawnMask.hasRank, h2] using hbpLo.2
      · simpa [PawnMask.hasRank, hr3] using hnobk
      · have h4 : sHi.rank.val = 4 := by dsimp [sHi]; omega
        simpa [PawnMask.hasRank, h4] using hbpHi.2
    · right; left
      refine ⟨Sq.ext ha hr4, Sq.ext hwp_file (by dsimp [mkSq]; omega), Sq.ext hwk_f_eq (by dsimp [mkSq]; omega), ?_, ?_, ?_⟩
      · have h3 : sLo.rank.val = 3 := by dsimp [sLo]; omega
        simpa [PawnMask.hasRank, h3] using hbpLo.2
      · simpa [PawnMask.hasRank, hr4] using hnobk
      · have h5 : sHi.rank.val = 5 := by dsimp [sHi]; omega
        simpa [PawnMask.hasRank, h5] using hbpHi.2
    · right; right
      refine ⟨Sq.ext ha hr5, Sq.ext hwp_file (by dsimp [mkSq]; omega), Sq.ext hwk_f_eq (by dsimp [mkSq]; omega), ?_, ?_, ?_⟩
      · have h4 : sLo.rank.val = 4 := by dsimp [sLo]; omega
        simpa [PawnMask.hasRank, h4] using hbpLo.2
      · simpa [PawnMask.hasRank, hr5] using hnobk
      · have h6 : sHi.rank.val = 6 := by dsimp [sHi]; omega
        simpa [PawnMask.hasRank, h6] using hbpHi.2

/-!
## Explicit Enumeration of All 176 Local-Geometry Configurations & Exact Formula Proof
-/

/-- Enumerate all 32 five-bit combinations `(r2, r3, r4, r5, r6)` for the Corner shape. -/
def cornerMasks : List PawnMask :=
  [false, true].flatMap fun b2 =>
  [false, true].flatMap fun b3 =>
  [false, true].flatMap fun b4 =>
  [false, true].flatMap fun b5 =>
  [false, true].map     fun b6 =>
    ⟨b2, b3, b4, b5, b6, true⟩

/-- Enumerate all 8 three-bit combinations for each Below-Corner rank (`r ∈ {3, 4, 5}`). -/
def belowMasksR3 : List PawnMask :=
  [false, true].flatMap fun b2 =>
  [false, true].flatMap fun b6 =>
  [false, true].map     fun b7 =>
    ⟨b2, true, false, true, b6, b7⟩

def belowMasksR4 : List PawnMask :=
  [false, true].flatMap fun b2 =>
  [false, true].flatMap fun b3 =>
  [false, true].map     fun b7 =>
    ⟨b2, b3, true, false, true, b7⟩

def belowMasksR5 : List PawnMask :=
  [false, true].flatMap fun b2 =>
  [false, true].flatMap fun b3 =>
  [false, true].map     fun b4 =>
    ⟨b2, b3, b4, true, false, true⟩

/-- All 88 a-file local-geometry checkmates (`2 × 32 + 3 × 8 = 88`). -/
def aFileGeomMates : List SingleFileCfg :=
  (cornerMasks.map fun m => ⟨mkSq 2 6, mkSq 1 6, mkSq 0 7, ⟨0, by decide⟩, m⟩) ++
  (cornerMasks.map fun m => ⟨mkSq 2 7, mkSq 1 6, mkSq 0 7, ⟨0, by decide⟩, m⟩) ++
  (belowMasksR3.map fun m => ⟨mkSq 2 3, mkSq 1 2, mkSq 0 3, ⟨0, by decide⟩, m⟩) ++
  (belowMasksR4.map fun m => ⟨mkSq 2 4, mkSq 1 3, mkSq 0 4, ⟨0, by decide⟩, m⟩) ++
  (belowMasksR5.map fun m => ⟨mkSq 2 5, mkSq 1 4, mkSq 0 5, ⟨0, by decide⟩, m⟩)

/-- All 176 local-geometry checkmates on the full 8×8 board (a-file + h-file mirror). -/
def allGeomMates : List SingleFileCfg :=
  aFileGeomMates ++ aFileGeomMates.map flipCfg

/-- Decidable check for `IsSingleFileMateGeom` on a concrete configuration. -/
def allSquares : List Sq :=
  (List.finRange 8).flatMap fun f => (List.finRange 8).map fun r => ⟨f, r⟩

theorem mem_allSquares (sq : Sq) : sq ∈ allSquares := by
  cases sq with | mk f r =>
  unfold allSquares
  refine List.mem_flatMap.mpr ⟨f, List.mem_finRange f, List.mem_map.mpr ⟨r, List.mem_finRange r, rfl⟩⟩

def checkGeomBool (cfg : SingleFileCfg) : Bool :=
  (cfg.wk != cfg.wp) &&
  (cfg.wk != cfg.bk) &&
  (cfg.wp != cfg.bk) &&
  !(hasBlackPawn cfg.pf cfg.pmask cfg.wk) &&
  !(hasBlackPawn cfg.pf cfg.pmask cfg.wp) &&
  !(hasBlackPawn cfg.pf cfg.pmask cfg.bk) &&
  (2 ≤ cfg.wp.rank.val) &&
  (cfg.wp.rank.val ≤ 6) &&
  !(kingAdj cfg.wk cfg.bk) &&
  wpAttacks cfg.wp cfg.bk &&
  allSquares.all (fun sq =>
    !kingAdj cfg.bk sq || hasBlackPawn cfg.pf cfg.pmask sq ||
    kingAdj cfg.wk sq || wpAttacks cfg.wp sq) &&
  allSquares.all (fun sq =>
    !hasBlackPawn cfg.pf cfg.pmask sq || !bpAttacks sq cfg.wp)

theorem isSingleFileMateGeom_of_checkGeomBool {cfg : SingleFileCfg}
    (h : checkGeomBool cfg = true) : IsSingleFileMateGeom cfg := by
  unfold checkGeomBool at h
  simp only [Bool.and_eq_true, Bool.not_eq_true', bne_iff_ne, decide_eq_true_eq,
             List.all_eq_true, Bool.or_eq_true] at h
  obtain ⟨⟨⟨⟨⟨⟨⟨⟨⟨⟨⟨h1, h2⟩, h3⟩, h4⟩, h5⟩, h6⟩, h7⟩, h8⟩, h9⟩, h10⟩, h11⟩, h12⟩ := h
  refine ⟨h1, h2, h3, h4, h5, h6, h7, h8, h9, h10, ?_, ?_⟩
  · intro sq hadj
    have hsq := h11 sq (mem_allSquares sq)
    rcases hsq with ((hno | hbp) | hwk) | hwp
    · rw [hadj] at hno; contradiction
    · exact Or.inl hbp
    · exact Or.inr (Or.inl hwk)
    · exact Or.inr (Or.inr hwp)
  · intro sq hbp
    have hsq := h12 sq (mem_allSquares sq)
    rcases hsq with hno | hnbp
    · rw [hbp] at hno; contradiction
    · exact hnbp

private theorem all_aFile_valid : aFileGeomMates.all checkGeomBool = true := by
  decide

private theorem mem_cornerMasks {m : PawnMask} (h : m.r7 = true) : m ∈ cornerMasks := by
  cases m with | mk b2 b3 b4 b5 b6 b7 =>
  dsimp at h; subst h
  unfold cornerMasks
  simp only [List.mem_flatMap, List.mem_map]
  exact ⟨b2, by cases b2 <;> simp, b3, by cases b3 <;> simp,
         b4, by cases b4 <;> simp, b5, by cases b5 <;> simp,
         b6, by cases b6 <;> simp, rfl⟩

private theorem mem_belowMasksR3 {m : PawnMask}
    (h1 : m.r3 = true) (h2 : m.r4 = false) (h3 : m.r5 = true) : m ∈ belowMasksR3 := by
  cases m with | mk b2 b3 b4 b5 b6 b7 =>
  dsimp at h1 h2 h3; subst h1; subst h2; subst h3
  unfold belowMasksR3
  simp only [List.mem_flatMap, List.mem_map]
  exact ⟨b2, by cases b2 <;> simp, b6, by cases b6 <;> simp, b7, by cases b7 <;> simp, rfl⟩

private theorem mem_belowMasksR4 {m : PawnMask}
    (h1 : m.r4 = true) (h2 : m.r5 = false) (h3 : m.r6 = true) : m ∈ belowMasksR4 := by
  cases m with | mk b2 b3 b4 b5 b6 b7 =>
  dsimp at h1 h2 h3; subst h1; subst h2; subst h3
  unfold belowMasksR4
  simp only [List.mem_flatMap, List.mem_map]
  exact ⟨b2, by cases b2 <;> simp, b3, by cases b3 <;> simp, b7, by cases b7 <;> simp, rfl⟩

private theorem mem_belowMasksR5 {m : PawnMask}
    (h1 : m.r5 = true) (h2 : m.r6 = false) (h3 : m.r7 = true) : m ∈ belowMasksR5 := by
  cases m with | mk b2 b3 b4 b5 b6 b7 =>
  dsimp at h1 h2 h3; subst h1; subst h2; subst h3
  unfold belowMasksR5
  simp only [List.mem_flatMap, List.mem_map]
  exact ⟨b2, by cases b2 <;> simp, b3, by cases b3 <;> simp, b4, by cases b4 <;> simp, rfl⟩

private theorem mem_aFileGeomMates_of_class {cfg : SingleFileCfg}
    (h : IsCornerA cfg ∨ IsBelowCornerA cfg) : cfg ∈ aFileGeomMates := by
  cases cfg with | mk wk wp bk pf pmask =>
  unfold aFileGeomMates
  rcases h with ⟨hbk, hwp, hwk, hpf, hr7⟩ | ⟨hpf, hc⟩
  · dsimp at hbk hwp hwk hpf hr7; subst hbk; subst hwp; subst hpf
    have hm := mem_cornerMasks hr7
    rcases hwk with hwk1 | hwk2
    · subst hwk1
      simp only [List.mem_append, List.mem_map]
      exact Or.inl (Or.inl (Or.inl (Or.inl ⟨pmask, hm, rfl⟩)))
    · subst hwk2
      simp only [List.mem_append, List.mem_map]
      exact Or.inl (Or.inl (Or.inl (Or.inr ⟨pmask, hm, rfl⟩)))
  · dsimp at hpf hc; subst hpf
    rcases hc with ⟨hbk, hwp, hwk, h1, h2, h3⟩ | ⟨hbk, hwp, hwk, h1, h2, h3⟩ | ⟨hbk, hwp, hwk, h1, h2, h3⟩
    · subst hbk; subst hwp; subst hwk
      simp only [List.mem_append, List.mem_map]
      exact Or.inl (Or.inl (Or.inr ⟨pmask, mem_belowMasksR3 h1 h2 h3, rfl⟩))
    · subst hbk; subst hwp; subst hwk
      simp only [List.mem_append, List.mem_map]
      exact Or.inl (Or.inr ⟨pmask, mem_belowMasksR4 h1 h2 h3, rfl⟩)
    · subst hbk; subst hwp; subst hwk
      simp only [List.mem_append, List.mem_map]
      exact Or.inr ⟨pmask, mem_belowMasksR5 h1 h2 h3, rfl⟩

/-- **Exact Exhaustiveness & Soundness of `allGeomMates`:**
    A configuration satisfies the 8×8 local single-file checkmate geometry iff
    it appears in the duplicate-free list `allGeomMates` (176 configurations). -/
theorem mem_allGeomMates_iff (cfg : SingleFileCfg) :
    cfg ∈ allGeomMates ↔ IsSingleFileMateGeom cfg := by
  constructor
  · intro hmem
    unfold allGeomMates at hmem
    rcases List.mem_append.mp hmem with ha | hb
    · exact isSingleFileMateGeom_of_checkGeomBool (List.all_eq_true.mp all_aFile_valid cfg ha)
    · rcases List.mem_map.mp hb with ⟨c, hc, rfl⟩
      exact isSingleFileMateGeom_flip
        (isSingleFileMateGeom_of_checkGeomBool (List.all_eq_true.mp all_aFile_valid c hc))
  · intro hgeom
    unfold allGeomMates
    rcases bk_on_edge_file hgeom with ha | hh
    · exact List.mem_append_left _ (mem_aFileGeomMates_of_class (aFile_classification hgeom ha))
    · apply List.mem_append_right
      have hflip := isSingleFileMateGeom_flip hgeom
      have ha' : (flipCfg cfg).bk.file.val = 0 := by
        dsimp [flipCfg, flipSq, flipFile]; omega
      have hmem' : flipCfg cfg ∈ aFileGeomMates :=
        mem_aFileGeomMates_of_class (aFile_classification hflip ha')
      exact List.mem_map.mpr ⟨flipCfg cfg, hmem', flipCfg_flipCfg cfg⟩

private theorem cornerMasks_nodup : cornerMasks.Nodup := by decide
private theorem belowMasksR3_nodup : belowMasksR3.Nodup := by decide
private theorem belowMasksR4_nodup : belowMasksR4.Nodup := by decide
private theorem belowMasksR5_nodup : belowMasksR5.Nodup := by decide

private theorem aFileGeomMates_bk_file {c : SingleFileCfg} (h : c ∈ aFileGeomMates) :
    c.bk.file.val = 0 := by
  unfold aFileGeomMates at h
  simp only [List.mem_append, List.mem_map] at h
  rcases h with (((⟨_, _, rfl⟩ | ⟨_, _, rfl⟩) | ⟨_, _, rfl⟩) | ⟨_, _, rfl⟩) | ⟨_, _, rfl⟩ <;> rfl

private theorem aFileGeomMates_nodup : aFileGeomMates.Nodup := by
  unfold aFileGeomMates
  have h1 : (cornerMasks.map fun m => SingleFileCfg.mk (mkSq 2 6) (mkSq 1 6) (mkSq 0 7) ⟨0, by decide⟩ m).Nodup :=
    List.Pairwise.map _ (fun _ _ hne heq => hne (by cases heq; rfl)) cornerMasks_nodup
  have h2 : (cornerMasks.map fun m => SingleFileCfg.mk (mkSq 2 7) (mkSq 1 6) (mkSq 0 7) ⟨0, by decide⟩ m).Nodup :=
    List.Pairwise.map _ (fun _ _ hne heq => hne (by cases heq; rfl)) cornerMasks_nodup
  have h3 : (belowMasksR3.map fun m => SingleFileCfg.mk (mkSq 2 3) (mkSq 1 2) (mkSq 0 3) ⟨0, by decide⟩ m).Nodup :=
    List.Pairwise.map _ (fun _ _ hne heq => hne (by cases heq; rfl)) belowMasksR3_nodup
  have h4 : (belowMasksR4.map fun m => SingleFileCfg.mk (mkSq 2 4) (mkSq 1 3) (mkSq 0 4) ⟨0, by decide⟩ m).Nodup :=
    List.Pairwise.map _ (fun _ _ hne heq => hne (by cases heq; rfl)) belowMasksR4_nodup
  have h5 : (belowMasksR5.map fun m => SingleFileCfg.mk (mkSq 2 5) (mkSq 1 4) (mkSq 0 5) ⟨0, by decide⟩ m).Nodup :=
    List.Pairwise.map _ (fun _ _ hne heq => hne (by cases heq; rfl)) belowMasksR5_nodup
  refine List.nodup_append.mpr ⟨List.nodup_append.mpr ⟨List.nodup_append.mpr ⟨List.nodup_append.mpr ⟨h1, h2, ?_⟩, h3, ?_⟩, h4, ?_⟩, h5, ?_⟩
  · intro a ha b hb heq
    rcases List.mem_map.mp ha with ⟨_, _, rfl⟩
    rcases List.mem_map.mp hb with ⟨_, _, rfl⟩
    cases heq
  · intro a ha b hb heq
    simp only [List.mem_append, List.mem_map] at ha hb
    rcases hb with ⟨_, _, rfl⟩
    rcases ha with (⟨_, _, rfl⟩ | ⟨_, _, rfl⟩) <;> cases heq
  · intro a ha b hb heq
    simp only [List.mem_append, List.mem_map] at ha hb
    rcases hb with ⟨_, _, rfl⟩
    rcases ha with ((⟨_, _, rfl⟩ | ⟨_, _, rfl⟩) | ⟨_, _, rfl⟩) <;> cases heq
  · intro a ha b hb heq
    simp only [List.mem_append, List.mem_map] at ha hb
    rcases hb with ⟨_, _, rfl⟩
    rcases ha with (((⟨_, _, rfl⟩ | ⟨_, _, rfl⟩) | ⟨_, _, rfl⟩) | ⟨_, _, rfl⟩) <;> cases heq

theorem allGeomMates_nodup : allGeomMates.Nodup := by
  unfold allGeomMates
  refine List.nodup_append.mpr ⟨aFileGeomMates_nodup, ?_, ?_⟩
  · exact List.Pairwise.map flipCfg
      (fun a b hne heq => hne (by simpa using congrArg flipCfg heq)) aFileGeomMates_nodup
  · intro a ha b hb heq
    rcases List.mem_map.mp hb with ⟨c, hc, rfl⟩
    have ha0 := aFileGeomMates_bk_file ha
    have hc0 := aFileGeomMates_bk_file hc
    have h7 : (flipCfg c).bk.file.val = 7 := by dsimp [flipCfg, flipSq, flipFile]; omega
    rw [heq] at ha0
    omega

theorem allGeomMates_length : allGeomMates.length = 176 := by
  unfold allGeomMates aFileGeomMates
  simp only [List.length_append, List.length_map]
  have h1 : cornerMasks.length = 32 := by decide
  have h2 : belowMasksR3.length = 8 := by decide
  have h3 : belowMasksR4.length = 8 := by decide
  have h4 : belowMasksR5.length = 8 := by decide
  omega

/-- **Exact Closed Formula for Local Single-File Checkmate Geometry (`∀ k : Nat`):**
    The number of distinct 8×8 single-file checkmate geometries with `k` defending pawns is
    `4 * C(5, k-1) + 6 * C(3, k-2)` for every `k : Nat` (0 at `k = 0` and `k ≥ 7`, 4 at `k = 6`). -/
theorem geomCount_eq_formula (k : Nat) :
    (allGeomMates.filter (fun c => c.pmask.count == k)).length = geomFormula k := by
  match k with
  | 0 => decide
  | 1 => decide
  | 2 => decide
  | 3 => decide
  | 4 => decide
  | 5 => decide
  | 6 => decide
  | k + 7 =>
    have hzero_rhs : geomFormula (k + 7) = 0 := by
      unfold geomFormula binom
      have h1 : ¬ ((k + 7 : Nat) : Int) - 1 < 0 := by omega
      have h2 : ¬ ((k + 7 : Nat) : Int) - 2 < 0 := by omega
      have ht1 : (((k + 7 : Nat) : Int) - 1).toNat = k + 6 := by omega
      have ht2 : (((k + 7 : Nat) : Int) - 2).toNat = k + 5 := by omega
      simp only [h1, h2, ↓reduceIte, ht1, ht2]
      have hc5 : ∀ m, choose 5 (m + 6) = 0 := fun _ => rfl
      have hc3 : ∀ m, choose 3 (m + 5) = 0 := fun _ => rfl
      rw [hc5, hc3]
    rw [hzero_rhs]
    suffices hnil : allGeomMates.filter (fun c => c.pmask.count == k + 7) = [] by simp [hnil]
    apply List.filter_eq_nil_iff.mpr
    intro c _
    have hle := c.pmask.count_le_six
    simp only [beq_iff_eq]
    omega

/-!
## Six-Pawn Capture-Budget Obstruction (`Single-File-Proof.md` lines 35-37)

Every surviving Black pawn started on a distinct file in `0..7`. Each file change
requires a capture of a White piece. Moving `k` pawns from distinct starting files
onto a single edge file (`a` or `h`) requires at least `0 + 1 + ... + (k-1) = k*(k-1)/2`
captures. Since White starts with 16 pieces, retains 2 (king + pawn), and promotion
never increases total piece count, at most `16 - 2 = 14` captures are available.
For `k = 6`, `15 > 14`, ruling out all 4 corner diagrams at `k = 6`.
-/

/-- Pigeonhole lemma for `Nodup` lists bounded below `n`. -/
theorem nodup_length_le_of_lt :
    ∀ (n : Nat) (l : List Nat), l.Nodup → (∀ x ∈ l, x < n) → l.length ≤ n := by
  intro n
  induction n with
  | zero =>
    intro l _ hlt
    cases l with
    | nil => exact Nat.le_refl 0
    | cons a _ => exact absurd (hlt a (List.mem_cons_self ..)) (Nat.not_lt_zero a)
  | succ n ih =>
    intro l hnd hlt
    by_cases hmem : n ∈ l
    · let l' := l.erase n
      have hnd' : l'.Nodup := hnd.erase n
      have hlt' : ∀ x ∈ l', x < n := by
        intro x hx
        have hmem_l : x ∈ l := List.mem_of_mem_erase hx
        have hne : x ≠ n := ((List.Nodup.mem_erase_iff hnd).mp hx).1
        have hlt_s := hlt x hmem_l
        omega
      have hle' := ih l' hnd' hlt'
      have hlen : l'.length + 1 = l.length := by
        dsimp only [l']
        rw [List.length_erase_of_mem hmem]
        have hpos := List.length_pos_of_mem hmem
        omega
      omega
    · have hlt' : ∀ x ∈ l, x < n := by
        intro x hx
        have hne : x ≠ n := fun heq => hmem (heq ▸ hx)
        have hlt_s := hlt x hx
        omega
      have hle := ih l hnd hlt'
      omega

private theorem sum_eq_add_erase (l : List Nat) (m : Nat) (hm : m ∈ l) :
    l.sum = m + (l.erase m).sum := by
  induction l with
  | nil => cases hm
  | cons a t ih =>
    by_cases ham : a = m
    · subst ham
      simp [List.erase_cons_head]
    · have hmem' : m ∈ t := by
        rcases List.mem_cons.mp hm with h1 | h2
        · exact absurd h1.symm ham
        · exact h2
      have hbeq : (a == m) = false := beq_false_of_ne ham
      simp only [List.erase_cons, hbeq, Bool.false_eq_true, ↓reduceIte, List.sum_cons]
      have hrec := ih hmem'
      omega

/-- Sum of `k` distinct natural numbers is at least `k * (k - 1) / 2`
    (stated cleanly as `k * (k - 1) ≤ 2 * l.sum`). -/
theorem sum_ge_triangular_of_nodup :
    ∀ (k : Nat) (l : List Nat), l.length = k → l.Nodup → k * (k - 1) ≤ 2 * l.sum := by
  intro k
  induction k with
  | zero => intro l _ _; simp
  | succ k ih =>
    intro l hlen hnd
    -- By pigeonhole, some element `m ∈ l` satisfies `m ≥ k`.
    have hex : ∃ m ∈ l, k ≤ m := by
      if h : ∃ m ∈ l, k ≤ m then exact h else
      exfalso
      have hall : ∀ x ∈ l, x < k := by
        intro x hx
        if hlt : x < k then exact hlt else exact absurd ⟨x, hx, by omega⟩ h
      have hle := nodup_length_le_of_lt k l hnd hall
      omega
    rcases hex with ⟨m, hm_mem, hm_ge⟩
    let l' := l.erase m
    have hnd' : l'.Nodup := hnd.erase m
    have hlen' : l'.length = k := by
      dsimp only [l']
      rw [List.length_erase_of_mem hm_mem]
      omega
    have hsum : l.sum = m + l'.sum := sum_eq_add_erase l m hm_mem
    have hih := ih l' hlen' hnd'
    have hstep_nat : (k + 1) * (k + 1 - 1) = k * (k - 1) + 2 * k := by
      cases k with
      | zero => rfl
      | succ j =>
        simp only [Nat.add_sub_cancel]
        rw [Nat.add_mul, Nat.mul_add, Nat.mul_one, Nat.one_mul, Nat.two_mul]
        omega
    rw [hstep_nat, hsum]
    omega

/-- Total file-change captures required to move pawns from distinct starting files `origFiles`
    onto an edge file (`0` = a-file or `7` = h-file). -/
def edgeFileCaptures (target : Fin 8) (origFiles : List (Fin 8)) : Nat :=
  (origFiles.map (fun f => absDiff f.val target.val)).sum

/-- **Edge-File Capture Lower Bound:**
    Moving `k` pawns from `k` distinct starting files onto either edge file (`0` or `7`)
    requires at least `k * (k - 1) / 2` captures (`k * (k - 1) ≤ 2 * captures`). -/
theorem edgeFileCaptures_lower_bound (target : Fin 8)
    (htarget : target.val = 0 ∨ target.val = 7)
    (origFiles : List (Fin 8)) (hnd : origFiles.Nodup) :
    origFiles.length * (origFiles.length - 1) ≤ 2 * edgeFileCaptures target origFiles := by
  unfold edgeFileCaptures
  let vals := origFiles.map (fun f => absDiff f.val target.val)
  have hlen : vals.length = origFiles.length := List.length_map ..
  have hnd_vals : vals.Nodup := by
    apply List.Pairwise.map (fun f : Fin 8 => absDiff f.val target.val) _ hnd
    intro a b hne heq
    apply hne
    apply Fin.ext
    have ha := a.isLt; have hb := b.isLt
    rcases htarget with h0 | h7
    · simp only [h0, absDiff] at heq; split at heq <;> split at heq <;> omega
    · simp only [h7, absDiff] at heq; split at heq <;> split at heq <;> omega
  simpa [hlen] using sum_ge_triangular_of_nodup vals.length vals rfl hnd_vals

/-- **Six-Pawn Obstruction Theorem (`Single-File-Proof.md` line 37):**
    Moving 6 pawns from 6 distinct starting files onto an edge file requires at least
    `0 + 1 + 2 + 3 + 4 + 5 = 15` captures, exceeding the `16 - 2 = 14` available
    attacker captures (promotion preserves piece count). -/
theorem six_pawn_capture_obstruction (target : Fin 8)
    (htarget : target.val = 0 ∨ target.val = 7)
    (origFiles : List (Fin 8)) (hnd : origFiles.Nodup) (hlen : origFiles.length = 6) :
    15 ≤ edgeFileCaptures target origFiles := by
  have h := edgeFileCaptures_lower_bound target htarget origFiles hnd
  rw [hlen] at h
  omega

theorem six_pawn_exceeds_budget (target : Fin 8)
    (htarget : target.val = 0 ∨ target.val = 7)
    (origFiles : List (Fin 8)) (hnd : origFiles.Nodup) (hlen : origFiles.length = 6)
    (hbudget : edgeFileCaptures target origFiles ≤ 16 - 2) : False := by
  have h15 := six_pawn_capture_obstruction target htarget origFiles hnd hlen
  omega

/-!
## Exact Admissible Count (`N(k)` and Total `172` / `344`)
-/

/-- Admissible single-file checkmate: local 8×8 geometry PLUS capture-budget feasibility
    (`k*(k-1)/2 ≤ 14`, i.e., attacker's 14 lost pieces suffice to move `k` pawns to one edge file). -/
def IsAdmissibleSingleFileMate (cfg : SingleFileCfg) : Prop :=
  IsSingleFileMateGeom cfg ∧ cfg.pmask.count * (cfg.pmask.count - 1) ≤ 2 * (16 - 2)

def allAdmissibleMates : List SingleFileCfg :=
  allGeomMates.filter (fun c => c.pmask.count ≤ 5)

theorem mem_allAdmissibleMates_iff (cfg : SingleFileCfg) :
    cfg ∈ allAdmissibleMates ↔ IsAdmissibleSingleFileMate cfg := by
  unfold allAdmissibleMates IsAdmissibleSingleFileMate
  rw [List.mem_filter, mem_allGeomMates_iff]
  simp only [decide_eq_true_eq]
  have hle6 := cfg.pmask.count_le_six
  constructor
  · rintro ⟨hg, hk⟩
    refine ⟨hg, ?_⟩
    have : cfg.pmask.count = 0 ∨ cfg.pmask.count = 1 ∨ cfg.pmask.count = 2 ∨
           cfg.pmask.count = 3 ∨ cfg.pmask.count = 4 ∨ cfg.pmask.count = 5 := by omega
    rcases this with h | h | h | h | h | h <;> rw [h] <;> decide
  · rintro ⟨hg, hcap⟩
    refine ⟨hg, ?_⟩
    if h5 : cfg.pmask.count ≤ 5 then exact h5 else
    exfalso
    have h6 : cfg.pmask.count = 6 := by omega
    rw [h6] at hcap
    omega

theorem allAdmissibleMates_nodup : allAdmissibleMates.Nodup :=
  allGeomMates_nodup.filter _

/-- **Main Combinatorial Count Theorem (`Single-File-Proof.md` lines 5-21):**
    For every `k : Nat`, the exact number of admissible single-file checkmate placements
    (local 8×8 geometry + capture budget) with `k` defending pawns equals `N(k)`,
    with `N(k) = 4 * C(5, k-1) + 6 * C(3, k-2)` for `1 ≤ k ≤ 5` and `0` otherwise. -/
theorem admissibleCount_eq_N (k : Nat) :
    (allAdmissibleMates.filter (fun c => c.pmask.count == k)).length = N k := by
  unfold allAdmissibleMates N
  by_cases hk : k ≤ 5
  · simp only [hk, ↓reduceIte]
    have hfilt :
        (allGeomMates.filter (fun c => c.pmask.count ≤ 5)).filter (fun c => c.pmask.count == k) =
        allGeomMates.filter (fun c => c.pmask.count == k) := by
      rw [List.filter_filter]
      generalize allGeomMates = l
      induction l with
      | nil => rfl
      | cons a t ih =>
        by_cases ha : a.pmask.count = k
        · have hd : decide (k ≤ 5) = true := decide_eq_true hk
          simp only [List.filter_cons, ha, beq_self_eq_true, hd, Bool.true_and, ↓reduceIte, ih]
        · have hne : (a.pmask.count == k) = false := beq_false_of_ne ha
          simp only [List.filter_cons, hne, Bool.false_and, Bool.false_eq_true, ↓reduceIte, ih]
    rw [hfilt]
    exact geomCount_eq_formula k
  · simp only [hk, ↓reduceIte]
    suffices hnil :
        (allGeomMates.filter (fun c => c.pmask.count ≤ 5)).filter (fun c => c.pmask.count == k) = [] by
      simp [hnil]
    apply List.filter_eq_nil_iff.mpr
    intro c hc
    have hle : c.pmask.count ≤ 5 := by
      have := (List.mem_filter.mp hc).2
      simpa using this
    simp only [beq_iff_eq]
    omega

private theorem filter_map_singleFile {α β : Type} (l : List α) (f : α → β) (p : β → Bool) :
    (l.map f).filter p = (l.filter (fun x => p (f x))).map f := by
  induction l with
  | nil => rfl
  | cons a t ih =>
    cases h : p (f a) <;> simp [h, ih]

/-- Total admissible single-file checkmate placements per winner is exactly `172`. -/
theorem allAdmissibleMates_length : allAdmissibleMates.length = 172 := by
  unfold allAdmissibleMates allGeomMates
  rw [List.filter_append, List.length_append, filter_map_singleFile, List.length_map]
  have hsame : aFileGeomMates.filter (fun x => decide ((flipCfg x).pmask.count ≤ 5)) =
               aFileGeomMates.filter (fun x => decide (x.pmask.count ≤ 5)) := rfl
  rw [hsame]
  unfold aFileGeomMates
  simp only [List.filter_append, List.length_append, filter_map_singleFile, List.length_map]
  have h1 : (cornerMasks.filter (fun m => decide (m.count ≤ 5))).length = 31 := by decide
  have h2 : (belowMasksR3.filter (fun m => decide (m.count ≤ 5))).length = 8 := by decide
  have h3 : (belowMasksR4.filter (fun m => decide (m.count ≤ 5))).length = 8 := by decide
  have h4 : (belowMasksR5.filter (fun m => decide (m.count ≤ 5))).length = 8 := by decide
  omega

/-- Combined admissible single-file checkmate placements across both winners is `344`. -/
theorem bothWinners_admissible_total : 2 * allAdmissibleMates.length = 344 := by
  rw [allAdmissibleMates_length]

/-- Every local single-file checkmate automatically has at least 1 Black pawn
    (so the single pawn file `pf` is uniquely determined by the piece placement,
    with zero overcounting of 0-pawn boards). -/
theorem geom_count_pos {cfg : SingleFileCfg} (h : IsSingleFileMateGeom cfg) :
    1 ≤ cfg.pmask.count := by
  have hmem : cfg ∈ allGeomMates := (mem_allGeomMates_iff cfg).mpr h
  have h0 : (allGeomMates.filter (fun c => c.pmask.count == 0)).length = 0 :=
    geomCount_eq_formula 0
  have hnil : allGeomMates.filter (fun c => c.pmask.count == 0) = [] :=
    List.eq_nil_of_length_eq_zero h0
  if hpos : 1 ≤ cfg.pmask.count then exact hpos else
  exfalso
  have hzero : cfg.pmask.count = 0 := by omega
  have hfm : cfg ∈ allGeomMates.filter (fun c => c.pmask.count == 0) :=
    List.mem_filter.mpr ⟨hmem, by simp [hzero]⟩
  rw [hnil] at hfm
  cases hfm

/-- In every local single-file checkmate, the White king stands two files away from
    the Black pawn file (`c`-file vs `a`-file, or `f`-file vs `h`-file), so White's king
    is never in check from any Black pawn. -/
theorem wk_not_checked_by_bp {cfg : SingleFileCfg} (h : IsSingleFileMateGeom cfg) :
    ∀ sq : Sq, hasBlackPawn cfg.pf cfg.pmask sq = true → bpAttacks sq cfg.wk = false := by
  have hdist : absDiff cfg.pf.val cfg.wk.file.val = 2 := by
    rcases bk_on_edge_file h with ha | hh
    · rcases aFile_classification h ha with
        ⟨_, _, hwk, hpf, _⟩ | ⟨hpf, ⟨_, _, hwk, _⟩ | ⟨_, _, hwk, _⟩ | ⟨_, _, hwk, _⟩⟩
      · rcases hwk with hwk1 | hwk2
        · rw [hwk1, hpf]; decide
        · rw [hwk2, hpf]; decide
      · rw [hwk, hpf]; decide
      · rw [hwk, hpf]; decide
      · rw [hwk, hpf]; decide
    · have hflip := isSingleFileMateGeom_flip h
      have ha' : (flipCfg cfg).bk.file.val = 0 := by dsimp [flipCfg, flipSq, flipFile]; omega
      have hflip_dist : absDiff (flipCfg cfg).pf.val (flipCfg cfg).wk.file.val = 2 := by
        rcases aFile_classification hflip ha' with
          ⟨_, _, hwk, hpf, _⟩ | ⟨hpf, ⟨_, _, hwk, _⟩ | ⟨_, _, hwk, _⟩ | ⟨_, _, hwk, _⟩⟩
        · rcases hwk with hwk1 | hwk2
          · rw [hwk1, hpf]; decide
          · rw [hwk2, hpf]; decide
        · rw [hwk, hpf]; decide
        · rw [hwk, hpf]; decide
        · rw [hwk, hpf]; decide
      simpa [flipCfg, flipSq, absDiff_flipFile] using hflip_dist
  intro sq hbp
  unfold hasBlackPawn at hbp
  simp only [Bool.and_eq_true, beq_iff_eq] at hbp
  unfold bpAttacks
  rw [hbp.1, hdist]
  simp

end Checkmate.SingleFile
