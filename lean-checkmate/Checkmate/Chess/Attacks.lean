/-
  Checkmate/Chess/Attacks.lean

  O(1) outward-ray attack geometry on the concrete 8×8 chessboard:
  - Pawn, knight, king, slider (rook/bishop/queen), combined square attack, and
    `inCheck` predicates (zero loops, structural bounded recursion, fast kernel evaluation).
  - Exact unconditional mirror-symmetry theorems (`*_mirror`) for `ChessRules`.
  - Exact equivalence between `inCheck` and `kingSq?` under `hasSingleKing`.
  - Reusable algebraic ray-blocking, pawn-wall, far-king, and attack-zone locality
    lemmas for downstream zero-mate and exit-taxonomy proofs.
-/

import Checkmate.Chess.Basic

namespace Checkmate.Chess

/-!
## 1. Atomic Offset Piece Check & Attack Predicates
-/

/-- True iff the square at offset `(df, dr)` from `sq` is on-board and holds piece `p`. -/
def hasPieceAt (b : Board) (sq : Sq) (df dr : Int) (p : Piece) : Bool :=
  match sq.offset? df dr with
  | some s' => b.get s' == some p
  | none => false

/-- Rank step from target square `sq` back to a pawn of color `att` attacking `sq`:
    White pawns attack upward (`r → r + 1`), so a White attacker sits at `r - 1` (`-1`).
    Black pawns attack downward (`r → r - 1`), so a Black attacker sits at `r + 1` (`+1`). -/
def pawnAttackDr : Color → Int
  | .white => -1
  | .black => 1

/-- True iff `sq` is attacked by a pawn of color `att`. -/
def pawnAttackedBy (b : Board) (sq : Sq) (att : Color) : Bool :=
  let dr := pawnAttackDr att
  let p : Piece := ⟨att, .pawn⟩
  hasPieceAt b sq (-1) dr p || hasPieceAt b sq 1 dr p

/-- True iff `sq` is attacked by a knight of color `att`. -/
def knightAttackedBy (b : Board) (sq : Sq) (att : Color) : Bool :=
  let p : Piece := ⟨att, .knight⟩
  (hasPieceAt b sq (-2) (-1) p || hasPieceAt b sq (-2) 1 p) ||
  (hasPieceAt b sq (-1) (-2) p || hasPieceAt b sq (-1) 2 p) ||
  (hasPieceAt b sq 1 (-2) p    || hasPieceAt b sq 1 2 p) ||
  (hasPieceAt b sq 2 (-1) p    || hasPieceAt b sq 2 1 p)

/-- True iff `sq` is attacked by a king of color `att`. -/
def kingAttackedBy (b : Board) (sq : Sq) (att : Color) : Bool :=
  let p : Piece := ⟨att, .king⟩
  (hasPieceAt b sq (-1) (-1) p || hasPieceAt b sq (-1) 1 p) ||
  (hasPieceAt b sq 0 (-1) p    || hasPieceAt b sq 0 1 p) ||
  (hasPieceAt b sq 1 (-1) p    || hasPieceAt b sq 1 1 p) ||
  hasPieceAt b sq (-1) 0 p     || hasPieceAt b sq 1 0 p

/-- True iff piece `p` is a slider of color `att` attacking along a diagonal (`diag = true`)
    or orthogonal (`diag = false`) ray. -/
def isSliderAttacker (att : Color) (diag : Bool) (p : Piece) : Bool :=
  (p.color == att) && (p.kind == .queen || p.kind == (if diag then .bishop else .rook))

/-- Structural outward ray scan with bounded `fuel` steps along `(df, dr)`.
    Stops at the first occupied square and tests `isSliderAttacker att diag`. -/
def rayAttackedByAux : Nat → Board → Sq → Int → Int → Color → Bool → Bool
  | 0, _, _, _, _, _, _ => false
  | fuel + 1, b, cur, df, dr, att, diag =>
    match cur.offset? df dr with
    | none => false
    | some nxt =>
      match b.get nxt with
      | none => rayAttackedByAux fuel b nxt df dr att diag
      | some p => isSliderAttacker att diag p

/-- True iff `sq` is attacked along the ray `(df, dr)` by an `att` slider
    (queen or bishop if `diag = true`; queen or rook if `diag = false`).
    `fuel = 7` is exact for an 8×8 board. -/
def rayAttackedBy (b : Board) (sq : Sq) (df dr : Int) (att : Color) (diag : Bool) : Bool :=
  rayAttackedByAux 7 b sq df dr att diag

/-- True iff `sq` is attacked by any queen, rook, or bishop of color `att`. -/
def sliderAttackedBy (b : Board) (sq : Sq) (att : Color) : Bool :=
  -- Orthogonal rays (diag = false)
  (rayAttackedBy b sq 0 (-1) att false || rayAttackedBy b sq 0 1 att false) ||
  rayAttackedBy b sq (-1) 0 att false ||
  rayAttackedBy b sq 1 0 att false ||
  -- Diagonal rays (diag = true)
  (rayAttackedBy b sq (-1) (-1) att true || rayAttackedBy b sq (-1) 1 att true) ||
  (rayAttackedBy b sq 1 (-1) att true    || rayAttackedBy b sq 1 1 att true)

/-- True iff square `sq` is attacked by any piece of color `att`. -/
def sqAttackedBy (b : Board) (sq : Sq) (att : Color) : Bool :=
  pawnAttackedBy b sq att ||
  knightAttackedBy b sq att ||
  kingAttackedBy b sq att ||
  sliderAttackedBy b sq att

/-- True iff some king of color `c` on board `b` is attacked by `c.flip`.
    Unconditionally mirror-symmetric on all boards, and provably equivalent to
    `sqAttackedBy b ksq c.flip` whenever `b.hasSingleKing c = true`. -/
def inCheck (b : Board) (c : Color) : Bool :=
  anySq (fun sq => (b.get sq == some ⟨c, .king⟩) && sqAttackedBy b sq c.flip)

/-!
## 2. Exact Unconditional Mirror-Symmetry Theorems
-/

theorem hasPieceAt_mirror (b : Board) (sq : Sq) (df dr : Int) (p : Piece) :
    hasPieceAt b.mirror sq.flipRank df (-dr) p.flip = hasPieceAt b sq df dr p := by
  unfold hasPieceAt
  rw [Sq.offset?_flipRank]
  cases sq.offset? df dr with
  | none => rfl
  | some s' =>
    simp only [Option.map_some, Board.get_mirror, Sq.flipRank_invol]
    exact optPiece_map_flip_beq_some (b.get s') p

theorem pawnAttackDr_flip (att : Color) :
    pawnAttackDr att.flip = -pawnAttackDr att := by
  cases att <;> rfl

theorem pawnAttackedBy_mirror (b : Board) (sq : Sq) (att : Color) :
    pawnAttackedBy b.mirror sq.flipRank att.flip = pawnAttackedBy b sq att := by
  unfold pawnAttackedBy
  dsimp only
  rw [pawnAttackDr_flip]
  have hp : (⟨att.flip, .pawn⟩ : Piece) = (⟨att, .pawn⟩ : Piece).flip := rfl
  rw [hp, hasPieceAt_mirror, hasPieceAt_mirror]

private theorem hasPieceAt_pair_mirror (b : Board) (sq : Sq) (df dr : Int) (p : Piece) :
    (hasPieceAt b.mirror sq.flipRank df (-dr) p.flip ||
     hasPieceAt b.mirror sq.flipRank df dr p.flip) =
    (hasPieceAt b sq df (-dr) p || hasPieceAt b sq df dr p) := by
  have h1 := hasPieceAt_mirror b sq df dr p
  have h2 := hasPieceAt_mirror b sq df (-dr) p
  rw [Int.neg_neg] at h2
  rw [h1, h2, Bool.or_comm]

theorem knightAttackedBy_mirror (b : Board) (sq : Sq) (att : Color) :
    knightAttackedBy b.mirror sq.flipRank att.flip = knightAttackedBy b sq att := by
  unfold knightAttackedBy
  dsimp only
  have hp : (⟨att.flip, .knight⟩ : Piece) = (⟨att, .knight⟩ : Piece).flip := rfl
  rw [hp]
  rw [hasPieceAt_pair_mirror b sq (-2) 1 ⟨att, .knight⟩,
      hasPieceAt_pair_mirror b sq (-1) 2 ⟨att, .knight⟩,
      hasPieceAt_pair_mirror b sq 1 2 ⟨att, .knight⟩,
      hasPieceAt_pair_mirror b sq 2 1 ⟨att, .knight⟩]

theorem kingAttackedBy_mirror (b : Board) (sq : Sq) (att : Color) :
    kingAttackedBy b.mirror sq.flipRank att.flip = kingAttackedBy b sq att := by
  unfold kingAttackedBy
  dsimp only
  have hp : (⟨att.flip, .king⟩ : Piece) = (⟨att, .king⟩ : Piece).flip := rfl
  rw [hp]
  have h0L := hasPieceAt_mirror b sq (-1) 0 ⟨att, .king⟩
  have h0R := hasPieceAt_mirror b sq 1 0 ⟨att, .king⟩
  rw [Int.neg_zero] at h0L h0R
  rw [hasPieceAt_pair_mirror b sq (-1) 1 ⟨att, .king⟩,
      hasPieceAt_pair_mirror b sq 0 1 ⟨att, .king⟩,
      hasPieceAt_pair_mirror b sq 1 1 ⟨att, .king⟩,
      h0L, h0R]

theorem isSliderAttacker_flip (att : Color) (diag : Bool) (p : Piece) :
    isSliderAttacker att.flip diag p.flip = isSliderAttacker att diag p := by
  cases att <;> cases diag <;> cases p with | mk c k => cases c <;> cases k <;> rfl

theorem rayAttackedByAux_mirror (fuel : Nat) (b : Board) (cur : Sq) (df dr : Int)
    (att : Color) (diag : Bool) :
    rayAttackedByAux fuel b.mirror cur.flipRank df (-dr) att.flip diag =
    rayAttackedByAux fuel b cur df dr att diag := by
  induction fuel generalizing cur with
  | zero => rfl
  | succ n ih =>
    unfold rayAttackedByAux
    rw [Sq.offset?_flipRank]
    cases cur.offset? df dr with
    | none => rfl
    | some nxt =>
      simp only [Option.map_some, Board.get_mirror, Sq.flipRank_invol]
      cases b.get nxt with
      | none => exact ih nxt
      | some p => exact isSliderAttacker_flip att diag p

theorem rayAttackedBy_mirror (b : Board) (sq : Sq) (df dr : Int)
    (att : Color) (diag : Bool) :
    rayAttackedBy b.mirror sq.flipRank df (-dr) att.flip diag =
    rayAttackedBy b sq df dr att diag :=
  rayAttackedByAux_mirror 7 b sq df dr att diag

private theorem rayAttackedBy_pair_mirror (b : Board) (sq : Sq) (df dr : Int)
    (att : Color) (diag : Bool) :
    (rayAttackedBy b.mirror sq.flipRank df (-dr) att.flip diag ||
     rayAttackedBy b.mirror sq.flipRank df dr att.flip diag) =
    (rayAttackedBy b sq df (-dr) att diag || rayAttackedBy b sq df dr att diag) := by
  have h1 := rayAttackedBy_mirror b sq df dr att diag
  have h2 := rayAttackedBy_mirror b sq df (-dr) att diag
  rw [Int.neg_neg] at h2
  rw [h1, h2, Bool.or_comm]

theorem sliderAttackedBy_mirror (b : Board) (sq : Sq) (att : Color) :
    sliderAttackedBy b.mirror sq.flipRank att.flip = sliderAttackedBy b sq att := by
  unfold sliderAttackedBy
  have hL := rayAttackedBy_mirror b sq (-1) 0 att false
  have hR := rayAttackedBy_mirror b sq 1 0 att false
  rw [Int.neg_zero] at hL hR
  rw [rayAttackedBy_pair_mirror b sq 0 1 att false,
      hL, hR,
      rayAttackedBy_pair_mirror b sq (-1) 1 att true,
      rayAttackedBy_pair_mirror b sq 1 1 att true]

theorem sqAttackedBy_mirror (b : Board) (sq : Sq) (att : Color) :
    sqAttackedBy b.mirror sq.flipRank att.flip = sqAttackedBy b sq att := by
  unfold sqAttackedBy
  rw [pawnAttackedBy_mirror, knightAttackedBy_mirror,
      kingAttackedBy_mirror, sliderAttackedBy_mirror]

theorem inCheck_mirror (b : Board) (c : Color) :
    inCheck b.mirror c.flip = inCheck b c := by
  unfold inCheck
  rw [← anySq_flipRank]
  apply anySq_congr
  intro sq
  rw [Board.get_mirror, Sq.flipRank_invol, Color.flip_flip]
  have hsq : sqAttackedBy b.mirror sq.flipRank c = sqAttackedBy b sq c.flip := by
    have h := sqAttackedBy_mirror b sq c.flip
    rwa [Color.flip_flip] at h
  rw [hsq]
  have hk : (⟨c.flip, .king⟩ : Piece) = (⟨c, .king⟩ : Piece).flip := rfl
  rw [hk, optPiece_map_flip_beq_some]

/-!
## 3. Exact Characterizations of `inCheck` and Equivalence with `kingSq?`
-/

theorem inCheck_eq_true_iff (b : Board) (c : Color) :
    inCheck b c = true ↔
      ∃ sq, b.get sq = some ⟨c, .king⟩ ∧ sqAttackedBy b sq c.flip = true := by
  unfold inCheck
  rw [anySq_eq_true_iff]
  constructor
  · rintro ⟨sq, h⟩
    have ⟨h1, h2⟩ := Bool.and_eq_true .. |>.mp h
    exact ⟨sq, beq_iff_eq.mp h1, h2⟩
  · rintro ⟨sq, h1, h2⟩
    exact ⟨sq, Bool.and_eq_true .. |>.mpr ⟨beq_iff_eq.mpr h1, h2⟩⟩

theorem inCheck_eq_false_iff (b : Board) (c : Color) :
    inCheck b c = false ↔
      ∀ sq, b.get sq = some ⟨c, .king⟩ → sqAttackedBy b sq c.flip = false := by
  constructor
  · intro h sq hget
    cases ha : sqAttackedBy b sq c.flip with
    | false => rfl
    | true =>
      have ht := (inCheck_eq_true_iff b c).mpr ⟨sq, hget, ha⟩
      rw [h] at ht; cases ht
  · intro hall
    cases h : inCheck b c with
    | false => rfl
    | true =>
      rcases (inCheck_eq_true_iff b c).mp h with ⟨sq, hget, ha⟩
      rw [hall sq hget] at ha; cases ha

theorem inCheck_eq_sqAttackedBy_of_unique_king {b : Board} {c : Color} {ksq : Sq}
    (hget : b.get ksq = some ⟨c, .king⟩)
    (huniq : ∀ s, b.get s = some ⟨c, .king⟩ → s = ksq) :
    inCheck b c = sqAttackedBy b ksq c.flip := by
  cases ha : sqAttackedBy b ksq c.flip with
  | true =>
    exact (inCheck_eq_true_iff b c).mpr ⟨ksq, hget, ha⟩
  | false =>
    apply (inCheck_eq_false_iff b c).mpr
    intro s hs
    rw [huniq s hs]
    exact ha

/-- Exact equivalence between `inCheck b c` and the `kingSq?` lookup formula
    whenever board `b` has a unique king of color `c`. -/
theorem inCheck_eq_kingSq?_of_hasSingleKing {b : Board} {c : Color}
    (h : b.hasSingleKing c = true) :
    inCheck b c =
      match b.kingSq? c with
      | some ksq => sqAttackedBy b ksq c.flip
      | none => false := by
  rcases b.kingSq?_some_of_hasSingleKing h with ⟨ksq, hksq, hget, huniq⟩
  rw [hksq]
  exact inCheck_eq_sqAttackedBy_of_unique_king hget huniq

/-!
## 4. Reusable Algebraic Ray-Blocking, Pawn-Wall, Knight & King Lemmas
-/

theorem hasPieceAt_eq_true_iff (b : Board) (sq : Sq) (df dr : Int) (p : Piece) :
    hasPieceAt b sq df dr p = true ↔
      ∃ s', sq.offset? df dr = some s' ∧ b.get s' = some p := by
  unfold hasPieceAt
  cases h : sq.offset? df dr with
  | none => simp
  | some s' =>
    simp only [Option.some.injEq, beq_iff_eq]
    constructor
    · intro hg; exact ⟨s', rfl, hg⟩
    · rintro ⟨s'', rfl, hg⟩; exact hg

theorem hasPieceAt_eq_false_iff (b : Board) (sq : Sq) (df dr : Int) (p : Piece) :
    hasPieceAt b sq df dr p = false ↔
      ∀ s', sq.offset? df dr = some s' → b.get s' ≠ some p := by
  constructor
  · intro h s' hs' hget
    have ht := (hasPieceAt_eq_true_iff b sq df dr p).mpr ⟨s', hs', hget⟩
    rw [h] at ht; cases ht
  · intro hall
    cases h : hasPieceAt b sq df dr p with
    | false => rfl
    | true =>
      rcases (hasPieceAt_eq_true_iff b sq df dr p).mp h with ⟨s', hs', hget⟩
      exact absurd hget (hall s' hs')

/-- If the first square along `(df, dr)` is off the board, the ray cannot attack `sq`. -/
theorem rayAttackedBy_offboard_step1 (b : Board) (sq : Sq) (df dr : Int)
    (att : Color) (diag : Bool)
    (hoff : sq.offset? df dr = none) :
    rayAttackedBy b sq df dr att diag = false := by
  unfold rayAttackedBy rayAttackedByAux
  rw [hoff]

/-- One-step ray blocking: if the immediate neighbor along `(df, dr)` is occupied by a piece
    that is not a matching `att` slider, `rayAttackedBy` is `false`. -/
theorem rayAttackedBy_blocked_step1 (b : Board) (sq : Sq) (df dr : Int)
    (att : Color) (diag : Bool) {s₁ : Sq} {p : Piece}
    (hstep : sq.offset? df dr = some s₁)
    (hocc : b.get s₁ = some p)
    (hnot : isSliderAttacker att diag p = false) :
    rayAttackedBy b sq df dr att diag = false := by
  unfold rayAttackedBy rayAttackedByAux
  simp only [hstep, hocc, hnot]

/-- One-step ray attack: if the immediate neighbor holds a matching `att` slider, `rayAttackedBy` is `true`. -/
theorem rayAttackedBy_step1_attacker (b : Board) (sq : Sq) (df dr : Int)
    (att : Color) (diag : Bool) {s₁ : Sq} {p : Piece}
    (hstep : sq.offset? df dr = some s₁)
    (hocc : b.get s₁ = some p)
    (hatt : isSliderAttacker att diag p = true) :
    rayAttackedBy b sq df dr att diag = true := by
  unfold rayAttackedBy rayAttackedByAux
  simp only [hstep, hocc, hatt]

/-- One-step ray unfolding across an empty neighbor. -/
theorem rayAttackedBy_step1_empty (b : Board) (sq : Sq) (df dr : Int)
    (att : Color) (diag : Bool) {s₁ : Sq}
    (hstep : sq.offset? df dr = some s₁)
    (hempty : b.get s₁ = none) :
    rayAttackedBy b sq df dr att diag = rayAttackedByAux 6 b s₁ df dr att diag := by
  unfold rayAttackedBy
  conv => lhs; unfold rayAttackedByAux
  simp only [hstep, hempty]

private theorem ray_mul_succ (k : Nat) (d : Int) :
    d + (k : Int) * d = ((k + 1 : Nat) : Int) * d := by
  rw [Int.natCast_add, Int.natCast_one, Int.add_mul, Int.one_mul, Int.add_comm]

/-- Exact characterization of `rayAttackedByAux`: true iff there is an attacking slider at
    distance `1 ≤ k ≤ fuel` along `(df, dr)` with all strictly nearer squares empty. -/
theorem rayAttackedByAux_eq_true_iff (fuel : Nat) (b : Board) (cur : Sq) (df dr : Int)
    (att : Color) (diag : Bool) :
    rayAttackedByAux fuel b cur df dr att diag = true ↔
      ∃ k : Nat, 1 ≤ k ∧ k ≤ fuel ∧
        (∃ s p, cur.offset? ((k : Int) * df) ((k : Int) * dr) = some s ∧
          b.get s = some p ∧ isSliderAttacker att diag p = true) ∧
        (∀ j : Nat, 1 ≤ j → j < k →
          ∃ t, cur.offset? ((j : Int) * df) ((j : Int) * dr) = some t ∧ b.get t = none) := by
  induction fuel generalizing cur with
  | zero =>
    simp only [rayAttackedByAux, Bool.false_eq_true, false_iff]
    rintro ⟨k, hk1, hk0, _⟩
    exact Nat.not_le.mpr Nat.zero_lt_one (Nat.le_trans hk1 hk0)
  | succ n ih =>
    unfold rayAttackedByAux
    cases hstep : cur.offset? df dr with
    | none =>
      dsimp only
      simp only [Bool.false_eq_true, false_iff]
      rintro ⟨k, hk1, _, ⟨s, p, hs, _⟩, hclr⟩
      cases k with
      | zero => exact Nat.not_le.mpr Nat.zero_lt_one hk1
      | succ k' =>
        cases k' with
        | zero =>
          change cur.offset? (1 * df) (1 * dr) = some s at hs
          rw [Int.one_mul, Int.one_mul] at hs
          rw [hstep] at hs; cases hs
        | succ k'' =>
          have h1lt : 1 < k'' + 2 := Nat.succ_lt_succ (Nat.zero_lt_succ k'')
          have ⟨t, ht, _⟩ := hclr 1 (Nat.le_refl 1) h1lt
          simp only [Int.natCast_one, Int.one_mul] at ht
          rw [hstep] at ht; cases ht
    | some nxt =>
      dsimp only
      cases hget : b.get nxt with
      | some p =>
        dsimp only
        constructor
        · intro hatt
          refine ⟨1, Nat.le_refl 1, Nat.succ_le_succ (Nat.zero_le n),
            ⟨nxt, p, by simpa using hstep, hget, hatt⟩,
            fun j hj1 hjlt => False.elim (Nat.not_lt.mpr hj1 hjlt)⟩
        · rintro ⟨k, hk1, _, ⟨s, p', hs, hgs, hatt⟩, hclr⟩
          cases k with
          | zero => exact False.elim (Nat.not_le.mpr Nat.zero_lt_one hk1)
          | succ k' =>
            cases k' with
            | zero =>
              change cur.offset? (1 * df) (1 * dr) = some s at hs
              rw [Int.one_mul, Int.one_mul] at hs
              rw [hstep] at hs; cases hs
              rw [hget] at hgs; cases hgs
              exact hatt
            | succ k'' =>
              have h1lt : 1 < k'' + 2 := Nat.succ_lt_succ (Nat.zero_lt_succ k'')
              have ⟨t, ht, htnone⟩ := hclr 1 (Nat.le_refl 1) h1lt
              simp only [Int.natCast_one, Int.one_mul] at ht
              rw [hstep] at ht; cases ht
              rw [hget] at htnone; cases htnone
      | none =>
        dsimp only
        rw [ih nxt]
        constructor
        · rintro ⟨k, hk1, hkn, ⟨s, p, hs, hgs, hatt⟩, hclr⟩
          refine ⟨k + 1, Nat.succ_le_succ (Nat.zero_le k), Nat.succ_le_succ hkn, ?_, ?_⟩
          · refine ⟨s, p, ?_, hgs, hatt⟩
            rw [Sq.offset?_add hstep, ray_mul_succ, ray_mul_succ] at hs
            exact hs
          · intro j hj1 hjlt
            cases j with
            | zero => exact False.elim (Nat.not_le.mpr Nat.zero_lt_one hj1)
            | succ j' =>
              cases j' with
              | zero => exact ⟨nxt, by simpa using hstep, hget⟩
              | succ j'' =>
                have h1j : 1 ≤ j'' + 1 := Nat.succ_le_succ (Nat.zero_le j'')
                have hjk : j'' + 1 < k := Nat.lt_of_succ_lt_succ hjlt
                have ⟨t, ht, htnone⟩ := hclr (j'' + 1) h1j hjk
                rw [Sq.offset?_add hstep, ray_mul_succ, ray_mul_succ] at ht
                exact ⟨t, ht, htnone⟩
        · rintro ⟨k, hk1, hkn, ⟨s, p, hs, hgs, hatt⟩, hclr⟩
          cases k with
          | zero => exact False.elim (Nat.not_le.mpr Nat.zero_lt_one hk1)
          | succ k' =>
            cases k' with
            | zero =>
              change cur.offset? (1 * df) (1 * dr) = some s at hs
              rw [Int.one_mul, Int.one_mul] at hs
              rw [hstep] at hs; cases hs
              rw [hget] at hgs; cases hgs
            | succ k'' =>
              refine ⟨k'' + 1, Nat.succ_le_succ (Nat.zero_le k''), Nat.le_of_succ_le_succ hkn, ?_, ?_⟩
              · refine ⟨s, p, ?_, hgs, hatt⟩
                rw [Sq.offset?_add hstep, ray_mul_succ, ray_mul_succ]
                exact hs
              · intro j hj1 hjlt
                have ⟨t, ht, htnone⟩ := hclr (j + 1)
                  (Nat.succ_le_succ (Nat.zero_le j)) (Nat.succ_lt_succ hjlt)
                refine ⟨t, ?_, htnone⟩
                rw [Sq.offset?_add hstep, ray_mul_succ, ray_mul_succ]
                exact ht

/-- Exact characterization of `rayAttackedBy` (with `fuel = 7`). -/
theorem rayAttackedBy_eq_true_iff (b : Board) (sq : Sq) (df dr : Int)
    (att : Color) (diag : Bool) :
    rayAttackedBy b sq df dr att diag = true ↔
      ∃ k : Nat, 1 ≤ k ∧ k ≤ 7 ∧
        (∃ s p, sq.offset? ((k : Int) * df) ((k : Int) * dr) = some s ∧
          b.get s = some p ∧ isSliderAttacker att diag p = true) ∧
        (∀ j : Nat, 1 ≤ j → j < k →
          ∃ t, sq.offset? ((j : Int) * df) ((j : Int) * dr) = some t ∧ b.get t = none) :=
  rayAttackedByAux_eq_true_iff 7 b sq df dr att diag

/-- Generalized multi-step ray blocking (pawn walls at any distance `k`):
    if step `k` (`1 ≤ k`) is either off-board or occupied by a non-attacker,
    and no strictly nearer step `1 ≤ j < k` holds an attacking slider, then the ray does not attack `sq`. -/
theorem rayAttackedBy_false_of_blocker (b : Board) (sq : Sq) (df dr : Int)
    (att : Color) (diag : Bool) {k : Nat} (hk1 : 1 ≤ k)
    (hblock : ∀ s, sq.offset? ((k : Int) * df) ((k : Int) * dr) = some s →
      ∃ p, b.get s = some p ∧ isSliderAttacker att diag p = false)
    (hnear : ∀ j : Nat, 1 ≤ j → j < k →
      ∀ s p, sq.offset? ((j : Int) * df) ((j : Int) * dr) = some s →
        b.get s = some p → isSliderAttacker att diag p = false) :
    rayAttackedBy b sq df dr att diag = false := by
  cases hr : rayAttackedBy b sq df dr att diag with
  | false => rfl
  | true =>
    rcases (rayAttackedBy_eq_true_iff b sq df dr att diag).mp hr with
      ⟨m, hm1, _, ⟨s, p, hs, hgs, hatt⟩, hclr⟩
    rcases Nat.lt_trichotomy m k with hlt | heq | hgt
    · have hfalse := hnear m hm1 hlt s p hs hgs
      rw [hfalse] at hatt; cases hatt
    · subst heq
      rcases hblock s hs with ⟨p', hgp', hnot⟩
      rw [hgs] at hgp'; cases hgp'
      rw [hnot] at hatt; cases hatt
    · rcases hclr k hk1 hgt with ⟨t, ht, htnone⟩
      rcases hblock t ht with ⟨p', hgp', _⟩
      rw [htnone] at hgp'; cases hgp'

/-- Explicit 2-square characterization of `pawnAttackedBy`. -/
theorem pawnAttackedBy_eq_true_iff (b : Board) (sq : Sq) (att : Color) :
    pawnAttackedBy b sq att = true ↔
      (∃ s, sq.offset? (-1) (pawnAttackDr att) = some s ∧ b.get s = some ⟨att, .pawn⟩) ∨
      (∃ s, sq.offset? 1 (pawnAttackDr att) = some s ∧ b.get s = some ⟨att, .pawn⟩) := by
  unfold pawnAttackedBy
  dsimp only
  rw [Bool.or_eq_true, hasPieceAt_eq_true_iff, hasPieceAt_eq_true_iff]

/-- Explicit 2-square refutation of `pawnAttackedBy`. -/
theorem not_pawnAttackedBy_of_squares (b : Board) (sq : Sq) (att : Color)
    (hL : ∀ s, sq.offset? (-1) (pawnAttackDr att) = some s → b.get s ≠ some ⟨att, .pawn⟩)
    (hR : ∀ s, sq.offset? 1 (pawnAttackDr att) = some s → b.get s ≠ some ⟨att, .pawn⟩) :
    pawnAttackedBy b sq att = false := by
  unfold pawnAttackedBy
  dsimp only
  rw [(hasPieceAt_eq_false_iff ..).mpr hL, (hasPieceAt_eq_false_iff ..).mpr hR]
  rfl

theorem pawnAttackedBy_white_r1 (b : Board) (f : File) :
    pawnAttackedBy b ⟨f, .r1⟩ .white = false := by
  apply not_pawnAttackedBy_of_squares
  · intro s hs
    have ⟨_, hr⟩ := Sq.offset?_eq_some_iff.mp hs
    change Int.ofNat s.rank.toNat = Int.negSucc 0 at hr
    cases hr
  · intro s hs
    have ⟨_, hr⟩ := Sq.offset?_eq_some_iff.mp hs
    change Int.ofNat s.rank.toNat = Int.negSucc 0 at hr
    cases hr

theorem pawnAttackedBy_black_r8 (b : Board) (f : File) :
    pawnAttackedBy b ⟨f, .r8⟩ .black = false := by
  apply not_pawnAttackedBy_of_squares
  · intro s hs
    have ⟨_, hr⟩ := Sq.offset?_eq_some_iff.mp hs
    have hlt := s.rank.toNat_lt
    change Int.ofNat s.rank.toNat = Int.ofNat 8 at hr
    have h8 := Int.ofNat.inj hr
    rw [h8] at hlt
    exact False.elim (Nat.lt_irrefl 8 hlt)
  · intro s hs
    have ⟨_, hr⟩ := Sq.offset?_eq_some_iff.mp hs
    have hlt := s.rank.toNat_lt
    change Int.ofNat s.rank.toNat = Int.ofNat 8 at hr
    have h8 := Int.ofNat.inj hr
    rw [h8] at hlt
    exact False.elim (Nat.lt_irrefl 8 hlt)

/-- Chebyshev (king-move) distance `max(|Δfile|, |Δrank|)` between two squares. -/
def chebyshevDist (s₁ s₂ : Sq) : Nat :=
  max (Int.natAbs ((s₁.file.toNat : Int) - (s₂.file.toNat : Int)))
      (Int.natAbs ((s₁.rank.toNat : Int) - (s₂.rank.toNat : Int)))

private theorem int_natAbs_sub_comm (a b : Int) :
    Int.natAbs (a - b) = Int.natAbs (b - a) := by
  rw [← Int.natAbs_neg, Int.neg_sub]

private theorem int_seven_sub_sub (a b : Int) :
    (7 - a) - (7 - b) = b - a := by
  rw [Int.sub_eq_add_neg, Int.sub_eq_add_neg, Int.sub_eq_add_neg, Int.sub_eq_add_neg,
      Int.neg_add, Int.neg_neg, Int.add_assoc, ← Int.add_assoc (-a), Int.add_comm (-a) (-7),
      Int.add_assoc (-7), ← Int.add_assoc 7 (-7), Int.add_right_neg, Int.zero_add, Int.add_comm]

private theorem int_add_sub_cancel_left (a b : Int) : (a + b) - a = b := by
  rw [Int.add_comm, Int.add_sub_cancel]

theorem chebyshevDist_comm (s₁ s₂ : Sq) : chebyshevDist s₁ s₂ = chebyshevDist s₂ s₁ := by
  unfold chebyshevDist
  have h1 := int_natAbs_sub_comm (s₁.file.toNat : Int) (s₂.file.toNat : Int)
  have h2 := int_natAbs_sub_comm (s₁.rank.toNat : Int) (s₂.rank.toNat : Int)
  rw [h1, h2]

theorem chebyshevDist_flipRank (s₁ s₂ : Sq) :
    chebyshevDist s₁.flipRank s₂.flipRank = chebyshevDist s₁ s₂ := by
  unfold chebyshevDist Sq.flipRank
  dsimp only
  have hr : Int.natAbs ((s₁.rank.flip.toNat : Int) - (s₂.rank.flip.toNat : Int)) =
            Int.natAbs ((s₁.rank.toNat : Int) - (s₂.rank.toNat : Int)) := by
    rw [Rank.toNat_flip_int, Rank.toNat_flip_int, int_seven_sub_sub, int_natAbs_sub_comm]
  rw [hr]

private theorem int_natAbs_sub_eq_zero {a b : Int} (h : Int.natAbs (a - b) = 0) :
    a = b + 0 := by
  have hsub : a - b = 0 := Int.natAbs_eq_zero.mp h
  rw [Int.sub_eq_zero.mp hsub, Int.add_zero]

private theorem int_natAbs_sub_eq_pos {a b : Int} {n : Nat} (h : Int.natAbs (a - b) = n) :
    a = b + (-(n : Int)) ∨ a = b + (n : Int) := by
  rcases Int.natAbs_eq (a - b) with h1 | h2
  · right
    rw [h] at h1
    rw [← Int.sub_add_cancel a b, h1, Int.add_comm]
  · left
    rw [h] at h2
    rw [← Int.sub_add_cancel a b, h2, Int.add_comm]

private theorem nat_max_eq_one {x y : Nat} (h : max x y = 1) :
    (x = 1 ∧ y = 0) ∨ (x = 0 ∧ y = 1) ∨ (x = 1 ∧ y = 1) := by
  cases x with
  | zero =>
    cases y with
    | zero => cases h
    | succ y' =>
      cases y' with
      | zero => exact Or.inr (Or.inl ⟨rfl, rfl⟩)
      | succ y'' =>
        have h1 : max 0 (y'' + 2) = y'' + 2 := Nat.max_eq_right (Nat.zero_le _)
        rw [h1] at h; cases h
  | succ x' =>
    cases x' with
    | zero =>
      cases y with
      | zero => exact Or.inl ⟨rfl, rfl⟩
      | succ y' =>
        cases y' with
        | zero => exact Or.inr (Or.inr ⟨rfl, rfl⟩)
        | succ y'' =>
          have h1 : max 1 (y'' + 2) = y'' + 2 :=
            Nat.max_eq_right (Nat.succ_le_succ (Nat.zero_le (y'' + 1)))
          rw [h1] at h; cases h
    | succ x'' =>
      have hge : x'' + 2 ≤ max (x'' + 2) y := Nat.le_max_left _ _
      rw [h] at hge
      have hbad : ¬ (x'' + 2 ≤ 1) := fun hl =>
        Nat.not_le.mpr (Nat.zero_lt_succ x'') (Nat.le_of_succ_le_succ hl)
      exact False.elim (hbad hge)

/-- Exact characterization of `kingAttackedBy` via Chebyshev distance `= 1`. -/
theorem kingAttackedBy_eq_true_iff (b : Board) (sq : Sq) (att : Color) :
    kingAttackedBy b sq att = true ↔
      ∃ s, b.get s = some ⟨att, .king⟩ ∧ chebyshevDist s sq = 1 := by
  unfold kingAttackedBy
  dsimp only
  simp only [Bool.or_eq_true, hasPieceAt_eq_true_iff]
  constructor
  · intro h
    rcases h with ((((⟨s, hs, hg⟩ | ⟨s, hs, hg⟩) | (⟨s, hs, hg⟩ | ⟨s, hs, hg⟩)) |
      (⟨s, hs, hg⟩ | ⟨s, hs, hg⟩)) | ⟨s, hs, hg⟩) | ⟨s, hs, hg⟩ <;>
    · have ⟨hf, hr⟩ := Sq.offset?_eq_some_iff.mp hs
      refine ⟨s, hg, ?_⟩
      unfold chebyshevDist
      rw [hf, hr, int_add_sub_cancel_left, int_add_sub_cancel_left]
      rfl
  · rintro ⟨s, hg, hdist⟩
    unfold chebyshevDist at hdist
    rcases nat_max_eq_one hdist with ⟨hdf, hdr⟩ | ⟨hdf, hdr⟩ | ⟨hdf, hdr⟩
    · have hr := int_natAbs_sub_eq_zero hdr
      rcases int_natAbs_sub_eq_pos hdf with hf | hf
      · exact Or.inl (Or.inr ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩)
      · exact Or.inr ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩
    · have hf := int_natAbs_sub_eq_zero hdf
      rcases int_natAbs_sub_eq_pos hdr with hr | hr
      · exact Or.inl (Or.inl (Or.inl (Or.inr (Or.inl ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩))))
      · exact Or.inl (Or.inl (Or.inl (Or.inr (Or.inr ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩))))
    · rcases int_natAbs_sub_eq_pos hdf with hf | hf <;>
      rcases int_natAbs_sub_eq_pos hdr with hr | hr
      · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩))))
      · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inr ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩))))
      · exact Or.inl (Or.inl (Or.inr (Or.inl ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩)))
      · exact Or.inl (Or.inl (Or.inr (Or.inr ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩)))

/-- If every `att` king is strictly farther than Chebyshev distance 1 from `sq`,
    then `kingAttackedBy b sq att = false`. -/
theorem not_kingAttackedBy_of_far (b : Board) (sq : Sq) (att : Color)
    (hfar : ∀ s, b.get s = some ⟨att, .king⟩ → 1 < chebyshevDist s sq) :
    kingAttackedBy b sq att = false := by
  cases hk : kingAttackedBy b sq att with
  | false => rfl
  | true =>
    rcases (kingAttackedBy_eq_true_iff b sq att).mp hk with ⟨s, hget, hdist⟩
    have hgt := hfar s hget
    rw [hdist] at hgt
    exact False.elim (Nat.lt_irrefl 1 hgt)

/-- Knight L-jump geometry relation between two squares. -/
def knightOffset (s₁ s₂ : Sq) : Prop :=
  let df := Int.natAbs ((s₁.file.toNat : Int) - (s₂.file.toNat : Int))
  let dr := Int.natAbs ((s₁.rank.toNat : Int) - (s₂.rank.toNat : Int))
  (df = 2 ∧ dr = 1) ∨ (df = 1 ∧ dr = 2)

theorem knightAttackedBy_eq_true_iff (b : Board) (sq : Sq) (att : Color) :
    knightAttackedBy b sq att = true ↔
      ∃ s, b.get s = some ⟨att, .knight⟩ ∧ knightOffset s sq := by
  unfold knightAttackedBy
  dsimp only
  simp only [Bool.or_eq_true, hasPieceAt_eq_true_iff]
  constructor
  · intro h
    rcases h with (((⟨s, hs, hg⟩ | ⟨s, hs, hg⟩) | (⟨s, hs, hg⟩ | ⟨s, hs, hg⟩)) |
      (⟨s, hs, hg⟩ | ⟨s, hs, hg⟩)) | (⟨s, hs, hg⟩ | ⟨s, hs, hg⟩) <;>
    · have ⟨hf, hr⟩ := Sq.offset?_eq_some_iff.mp hs
      refine ⟨s, hg, ?_⟩
      unfold knightOffset; dsimp only
      rw [hf, hr, int_add_sub_cancel_left, int_add_sub_cancel_left]
      decide
  · rintro ⟨s, hg, hkn⟩
    unfold knightOffset at hkn; dsimp only at hkn
    rcases hkn with ⟨hdf, hdr⟩ | ⟨hdf, hdr⟩
    · rcases int_natAbs_sub_eq_pos hdf with hf | hf <;>
      rcases int_natAbs_sub_eq_pos hdr with hr | hr
      · exact Or.inl (Or.inl (Or.inl (Or.inl ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩)))
      · exact Or.inl (Or.inl (Or.inl (Or.inr ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩)))
      · exact Or.inr (Or.inl ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩)
      · exact Or.inr (Or.inr ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩)
    · rcases int_natAbs_sub_eq_pos hdf with hf | hf <;>
      rcases int_natAbs_sub_eq_pos hdr with hr | hr
      · exact Or.inl (Or.inl (Or.inr (Or.inl ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩)))
      · exact Or.inl (Or.inl (Or.inr (Or.inr ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩)))
      · exact Or.inl (Or.inr (Or.inl ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩))
      · exact Or.inl (Or.inr (Or.inr ⟨s, Sq.offset?_eq_some_iff.mpr ⟨hf, hr⟩, hg⟩))

theorem not_knightAttackedBy_of_squares (b : Board) (sq : Sq) (att : Color)
    (h : ∀ s, knightOffset s sq → b.get s ≠ some ⟨att, .knight⟩) :
    knightAttackedBy b sq att = false := by
  cases hk : knightAttackedBy b sq att with
  | false => rfl
  | true =>
    rcases (knightAttackedBy_eq_true_iff b sq att).mp hk with ⟨s, hget, hkn⟩
    exact absurd hget (h s hkn)

/-!
## 5. Attack-Zone Locality & Board-Update Invariance Lemmas
-/

/-- All squares on the 8×8 board that can possibly affect whether `sq` is attacked:
    squares `s ≠ sq` on the same file, same rank, same diagonal, or at a knight jump. -/
def inAttackZone (sq s : Sq) : Prop :=
  s ≠ sq ∧
    (s.file = sq.file ∨
     s.rank = sq.rank ∨
     Int.natAbs ((s.file.toNat : Int) - (sq.file.toNat : Int)) =
       Int.natAbs ((s.rank.toNat : Int) - (sq.rank.toNat : Int)) ∨
     knightOffset s sq)

theorem not_inAttackZone_self (sq : Sq) : ¬ inAttackZone sq sq :=
  fun h => h.1 rfl

theorem hasPieceAt_local_eq {b₁ b₂ : Board} {sq : Sq} {df dr : Int} {p : Piece}
    (h : ∀ s, sq.offset? df dr = some s → b₁.get s = b₂.get s) :
    hasPieceAt b₁ sq df dr p = hasPieceAt b₂ sq df dr p := by
  unfold hasPieceAt
  cases hs : sq.offset? df dr with
  | none => rfl
  | some s => dsimp only; rw [h s hs]

theorem rayAttackedByAux_local_eq (fuel : Nat) {b₁ b₂ : Board} {cur : Sq} {df dr : Int}
    {att : Color} {diag : Bool}
    (h : ∀ k : Nat, 1 ≤ k → k ≤ fuel →
      ∀ s, cur.offset? ((k : Int) * df) ((k : Int) * dr) = some s → b₁.get s = b₂.get s) :
    rayAttackedByAux fuel b₁ cur df dr att diag =
    rayAttackedByAux fuel b₂ cur df dr att diag := by
  induction fuel generalizing cur with
  | zero => rfl
  | succ n ih =>
    unfold rayAttackedByAux
    cases hstep : cur.offset? df dr with
    | none => rfl
    | some nxt =>
      dsimp only
      have h1 : cur.offset? (((1 : Nat) : Int) * df) (((1 : Nat) : Int) * dr) = some nxt := by
        simpa using hstep
      rw [h 1 (Nat.le_refl 1) (Nat.succ_le_succ (Nat.zero_le n)) nxt h1]
      cases b₂.get nxt with
      | some p => rfl
      | none =>
        apply ih
        intro k hk1 hkn s hs
        rw [Sq.offset?_add hstep, ray_mul_succ, ray_mul_succ] at hs
        exact h (k + 1) (Nat.succ_le_succ (Nat.zero_le k)) (Nat.succ_le_succ hkn) s hs

theorem rayAttackedBy_local_eq {b₁ b₂ : Board} {sq : Sq} {df dr : Int}
    {att : Color} {diag : Bool}
    (h : ∀ k : Nat, 1 ≤ k → k ≤ 7 →
      ∀ s, sq.offset? ((k : Int) * df) ((k : Int) * dr) = some s → b₁.get s = b₂.get s) :
    rayAttackedBy b₁ sq df dr att diag = rayAttackedBy b₂ sq df dr att diag :=
  rayAttackedByAux_local_eq 7 h

private theorem int_mul_sign_ne_zero {k : Nat} (hk : 1 ≤ k) {d : Int} (hd : d = -1 ∨ d = 1) :
    (k : Int) * d ≠ 0 := by
  intro h0
  cases k with
  | zero => exact Nat.not_le.mpr Nat.zero_lt_one hk
  | succ k' =>
    rcases hd with rfl | rfl
    · rw [Int.mul_neg_one] at h0
      have h1 : ((k' + 1 : Nat) : Int) = 0 := by
        have := congrArg Neg.neg h0
        simpa using this
      have := Int.ofNat.inj h1
      cases this
    · rw [Int.mul_one] at h0
      have := Int.ofNat.inj h0
      cases this

private theorem int_natAbs_mul_sign (k : Nat) {d : Int} (hd : d = -1 ∨ d = 1) :
    Int.natAbs ((k : Int) * d) = k := by
  rcases hd with rfl | rfl
  · rw [Int.mul_neg_one, Int.natAbs_neg, Int.natAbs_natCast]
  · rw [Int.mul_one, Int.natAbs_natCast]

private theorem inAttackZone_of_ray {sq s : Sq} {df dr : Int} {k : Nat}
    (hk : 1 ≤ k)
    (hdir : (df = 0 ∧ (dr = -1 ∨ dr = 1)) ∨
            ((df = -1 ∨ df = 1) ∧ dr = 0) ∨
            ((df = -1 ∨ df = 1) ∧ (dr = -1 ∨ dr = 1)))
    (hs : sq.offset? ((k : Int) * df) ((k : Int) * dr) = some s) :
    inAttackZone sq s := by
  have ⟨hf, hr⟩ := Sq.offset?_eq_some_iff.mp hs
  rcases hdir with ⟨rfl, hdr⟩ | ⟨hdf, rfl⟩ | ⟨hdf, hdr⟩
  · refine ⟨Sq.offset?_ne_self hs (Or.inr (int_mul_sign_ne_zero hk hdr)), Or.inl ?_⟩
    rw [Int.mul_zero, Int.add_zero] at hf
    exact File.toNat_inj (Int.ofNat.inj hf)
  · refine ⟨Sq.offset?_ne_self hs (Or.inl (int_mul_sign_ne_zero hk hdf)), Or.inr (Or.inl ?_)⟩
    rw [Int.mul_zero, Int.add_zero] at hr
    exact Rank.toNat_inj (Int.ofNat.inj hr)
  · refine ⟨Sq.offset?_ne_self hs (Or.inl (int_mul_sign_ne_zero hk hdf)), Or.inr (Or.inr (Or.inl ?_))⟩
    rw [hf, hr, int_add_sub_cancel_left, int_add_sub_cancel_left,
        int_natAbs_mul_sign k hdf, int_natAbs_mul_sign k hdr]

private theorem inAttackZone_of_knight {sq s : Sq} {df dr : Int}
    (hdir : ((df = -2 ∨ df = 2) ∧ (dr = -1 ∨ dr = 1)) ∨
            ((df = -1 ∨ df = 1) ∧ (dr = -2 ∨ dr = 2)))
    (hs : sq.offset? df dr = some s) :
    inAttackZone sq s := by
  have ⟨hf, hr⟩ := Sq.offset?_eq_some_iff.mp hs
  rcases hdir with ⟨hdf | hdf, hdr | hdr⟩ | ⟨hdf | hdf, hdr | hdr⟩ <;>
  · subst hdf; subst hdr
    refine ⟨Sq.offset?_ne_self hs (Or.inl (by decide)), Or.inr (Or.inr (Or.inr ?_))⟩
    unfold knightOffset; dsimp only
    rw [hf, hr, int_add_sub_cancel_left, int_add_sub_cancel_left]
    decide

/-- If two boards agree on every square in `inAttackZone sq`, then `sqAttackedBy` agrees. -/
theorem sqAttackedBy_local_eq {b₁ b₂ : Board} {sq : Sq} {att : Color}
    (h : ∀ s, inAttackZone sq s → b₁.get s = b₂.get s) :
    sqAttackedBy b₁ sq att = sqAttackedBy b₂ sq att := by
  have h1step : ∀ (df dr : Int),
      ((df = 0 ∧ (dr = -1 ∨ dr = 1)) ∨
       ((df = -1 ∨ df = 1) ∧ dr = 0) ∨
       ((df = -1 ∨ df = 1) ∧ (dr = -1 ∨ dr = 1))) →
      ∀ s, sq.offset? df dr = some s → b₁.get s = b₂.get s := by
    intro df dr hdir s hs
    exact h s (inAttackZone_of_ray (k := 1) (Nat.le_refl 1) hdir (by simpa using hs))
  have hray : ∀ (df dr : Int) (diag : Bool),
      ((df = 0 ∧ (dr = -1 ∨ dr = 1)) ∨
       ((df = -1 ∨ df = 1) ∧ dr = 0) ∨
       ((df = -1 ∨ df = 1) ∧ (dr = -1 ∨ dr = 1))) →
      rayAttackedBy b₁ sq df dr att diag = rayAttackedBy b₂ sq df dr att diag := by
    intro df dr diag hdir
    apply rayAttackedBy_local_eq
    intro k hk _ s hs
    exact h s (inAttackZone_of_ray hk hdir hs)
  have hkn : ∀ (df dr : Int),
      (((df = -2 ∨ df = 2) ∧ (dr = -1 ∨ dr = 1)) ∨
       ((df = -1 ∨ df = 1) ∧ (dr = -2 ∨ dr = 2))) →
      ∀ s, sq.offset? df dr = some s → b₁.get s = b₂.get s := by
    intro df dr hdir s hs
    exact h s (inAttackZone_of_knight hdir hs)
  unfold sqAttackedBy
  have hpawn : pawnAttackedBy b₁ sq att = pawnAttackedBy b₂ sq att := by
    unfold pawnAttackedBy; dsimp only
    have hdr : pawnAttackDr att = -1 ∨ pawnAttackDr att = 1 := by
      cases att <;> simp [pawnAttackDr]
    rw [hasPieceAt_local_eq (h1step (-1) (pawnAttackDr att) (Or.inr (Or.inr ⟨Or.inl rfl, hdr⟩))),
        hasPieceAt_local_eq (h1step 1 (pawnAttackDr att) (Or.inr (Or.inr ⟨Or.inr rfl, hdr⟩)))]
  have hknight : knightAttackedBy b₁ sq att = knightAttackedBy b₂ sq att := by
    unfold knightAttackedBy; dsimp only
    rw [hasPieceAt_local_eq (hkn (-2) (-1) (Or.inl ⟨Or.inl rfl, Or.inl rfl⟩)),
        hasPieceAt_local_eq (hkn (-2) 1    (Or.inl ⟨Or.inl rfl, Or.inr rfl⟩)),
        hasPieceAt_local_eq (hkn (-1) (-2) (Or.inr ⟨Or.inl rfl, Or.inl rfl⟩)),
        hasPieceAt_local_eq (hkn (-1) 2    (Or.inr ⟨Or.inl rfl, Or.inr rfl⟩)),
        hasPieceAt_local_eq (hkn 1 (-2)    (Or.inr ⟨Or.inr rfl, Or.inl rfl⟩)),
        hasPieceAt_local_eq (hkn 1 2       (Or.inr ⟨Or.inr rfl, Or.inr rfl⟩)),
        hasPieceAt_local_eq (hkn 2 (-1)    (Or.inl ⟨Or.inr rfl, Or.inl rfl⟩)),
        hasPieceAt_local_eq (hkn 2 1       (Or.inl ⟨Or.inr rfl, Or.inr rfl⟩))]
  have hking : kingAttackedBy b₁ sq att = kingAttackedBy b₂ sq att := by
    unfold kingAttackedBy; dsimp only
    rw [hasPieceAt_local_eq (h1step (-1) (-1) (Or.inr (Or.inr ⟨Or.inl rfl, Or.inl rfl⟩))),
        hasPieceAt_local_eq (h1step (-1) 1    (Or.inr (Or.inr ⟨Or.inl rfl, Or.inr rfl⟩))),
        hasPieceAt_local_eq (h1step 0 (-1)    (Or.inl ⟨rfl, Or.inl rfl⟩)),
        hasPieceAt_local_eq (h1step 0 1       (Or.inl ⟨rfl, Or.inr rfl⟩)),
        hasPieceAt_local_eq (h1step 1 (-1)    (Or.inr (Or.inr ⟨Or.inr rfl, Or.inl rfl⟩))),
        hasPieceAt_local_eq (h1step 1 1       (Or.inr (Or.inr ⟨Or.inr rfl, Or.inr rfl⟩))),
        hasPieceAt_local_eq (h1step (-1) 0    (Or.inr (Or.inl ⟨Or.inl rfl, rfl⟩))),
        hasPieceAt_local_eq (h1step 1 0       (Or.inr (Or.inl ⟨Or.inr rfl, rfl⟩)))]
  have hslider : sliderAttackedBy b₁ sq att = sliderAttackedBy b₂ sq att := by
    unfold sliderAttackedBy
    rw [hray 0 (-1) false (Or.inl ⟨rfl, Or.inl rfl⟩),
        hray 0 1    false (Or.inl ⟨rfl, Or.inr rfl⟩),
        hray (-1) 0 false (Or.inr (Or.inl ⟨Or.inl rfl, rfl⟩)),
        hray 1 0    false (Or.inr (Or.inl ⟨Or.inr rfl, rfl⟩)),
        hray (-1) (-1) true (Or.inr (Or.inr ⟨Or.inl rfl, Or.inl rfl⟩)),
        hray (-1) 1    true (Or.inr (Or.inr ⟨Or.inl rfl, Or.inr rfl⟩)),
        hray 1 (-1)    true (Or.inr (Or.inr ⟨Or.inr rfl, Or.inl rfl⟩)),
        hray 1 1       true (Or.inr (Or.inr ⟨Or.inr rfl, Or.inr rfl⟩))]
  rw [hpawn, hknight, hking, hslider]

/-- Modifying a square outside `inAttackZone sq` does not change `sqAttackedBy`. -/
theorem sqAttackedBy_set_outside (b : Board) {sq s : Sq} (p : Option Piece) (att : Color)
    (hout : ¬ inAttackZone sq s) :
    sqAttackedBy (b.set s p) sq att = sqAttackedBy b sq att := by
  apply sqAttackedBy_local_eq
  intro t ht
  have hne : s ≠ t := fun hEq => hout (hEq ▸ ht)
  exact Board.get_set_ne b hne p

/-- Modifying the piece sitting on `sq` itself never changes whether `sq` is attacked. -/
@[simp] theorem sqAttackedBy_set_self (b : Board) (sq : Sq) (p : Option Piece) (att : Color) :
    sqAttackedBy (b.set sq p) sq att = sqAttackedBy b sq att :=
  sqAttackedBy_set_outside b p att (not_inAttackZone_self sq)

/-!
## 6. Empty-Board and Starting-Position Sanity Checks
-/

theorem rayAttackedByAux_empty (fuel : Nat) (sq : Sq) (df dr : Int) (att : Color) (diag : Bool) :
    rayAttackedByAux fuel Board.empty sq df dr att diag = false := by
  induction fuel generalizing sq with
  | zero => rfl
  | succ n ih =>
    unfold rayAttackedByAux
    cases sq.offset? df dr with
    | none => rfl
    | some nxt =>
      dsimp only
      rw [Board.get_empty]
      exact ih nxt

theorem sqAttackedBy_empty (sq : Sq) (att : Color) :
    sqAttackedBy Board.empty sq att = false := by
  have hnone : ∀ df dr p, hasPieceAt Board.empty sq df dr p = false := by
    intro df dr p
    apply (hasPieceAt_eq_false_iff ..).mpr
    intro s _; simp
  unfold sqAttackedBy pawnAttackedBy knightAttackedBy kingAttackedBy sliderAttackedBy rayAttackedBy
  simp only [hnone, rayAttackedByAux_empty, Bool.or_self]

theorem inCheck_empty (c : Color) : inCheck Board.empty c = false := by
  apply (inCheck_eq_false_iff ..).mpr
  intro sq hget
  rw [Board.get_empty] at hget
  cases hget

theorem startBoard_not_inCheck (c : Color) : inCheck startBoard c = false := by
  cases c <;> decide

theorem startBoard_e3_attacked_white : sqAttackedBy startBoard Sq.e3 .white = true := by decide
theorem startBoard_e6_attacked_black : sqAttackedBy startBoard Sq.e6 .black = true := by decide
theorem startBoard_e4_not_attacked_white : sqAttackedBy startBoard Sq.e4 .white = false := by decide
theorem startBoard_e5_not_attacked_black : sqAttackedBy startBoard Sq.e5 .black = false := by decide

end Checkmate.Chess
