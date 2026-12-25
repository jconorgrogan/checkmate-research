/-
  Checkmate/CastlingNecessity.lean

  Wave-3 Formalization of the Global Castling-Necessity Bridge from
  `Checkmate.NoCastleDescent` (`W_0(n, p) = B_0(n, p)` and `U_0(n, p) = V_0(n, p) = 0`
  for all material counts `n` and pawn counts `p`) to the exact path-level
  corollary:

    Every unmatched checkmate placement in the chess move graph MUST execute
    at least one explicit castling move (`∃ m ∈ w.moves, R.IsCastlingMove m`,
    `0 < w.castleCount`, and an explicit walk split at a castling step) on
    EVERY legal path `w` from `startpos`.

  Key theorems proved (pure Lean 4 core, 0 `sorry`, 0 custom axioms):
  1. Path-Level Castling Execution Equivalences (`ChessRules.IsCastlingMove`,
     `Walk.ExecutesCastle`, `Walk.castleCount`, `Walk.HasCastlingSplit`):
     `walk_executesCastle_iff_usedRights_ne_empty`,
     `walk_executesCastle_iff_castleCount_pos`,
     `walk_executesCastle_iff_hasCastlingSplit`,
     `walk_not_executesCastle_iff_isNoCastle`.
  2. Doubly-Stratified `(n, p)` End-to-End Bridge from `NoCastleDescentSpec`
     and `SA19ClosureSpec` (`noCastle_descent_imp_all_n_p_equality`,
     `sa19_imp_all_n_p_equality`): derives `W_0(n, p) = B_0(n, p)` AND
     `U_0(n, p) = 0 ∧ V_0(n, p) = 0` for all `n, p : Nat`.
  3. Direct Path-Level Castling-Necessity Bridges:
     - `global_castling_necessity_from_stratified_noCastle`: directly from
       stratified `U_0(n, p) = 0 ∧ V_0(n, p) = 0` across all `(n, p)` to
       `w.ExecutesCastle ∧ 0 < w.castleCount ∧ w.HasCastlingSplit` on EVERY
       legal path `w` from `startpos` to any unmatched checkmate!
     - `noCastle_descent_path_castling_necessity`, `sa19_path_castling_necessity`,
       and `fide_path_castling_necessity` (ordinary `FIDEMateGame` corollary).
  4. Exact Move-Graph vs. Castling-Forced Accounting Decomposition (`M = M₀ ⊔ M_forced`):
     - `full_W_B_decompose`: `W = W_0 + W_forced` and `B = B_0 + B_forced`.
     - `asymmetry_reduces_to_castlingForced`: under `W_0 = B_0`,
       `W - B = W_forced - B_forced` and `ColorEquality M ↔ ColorEquality M_forced`.
     - `unmatched_implies_castlingForced` and `full_universalPairing_iff_castlingForced_paired`.
     - `stratum_asymmetry_reduces_to_castlingForced`: exact `(n, p)`-stratified reduction
       `W(n, p) - B(n, p) = W_forced(n, p) - B_forced(n, p)`.
  5. Formal Obstruction & Separation Witnesses (`t19_pairing_29p.md` Theorem 2):
     - `castlingForced_nonempty_compatible_with_universalPairing` (models the
       4-piece 0-pawn forced-`O-O#` mate & its `J`-twin: nonempty `M_forced`
       does not refute `UniversalPairing`), and
     - `noCastle_pairing_not_sufficient_for_full_colorEquality` (Gate-4 honesty:
       `W_0 = B_0` alone cannot force `W = B` without closing `M_forced`).

  Builds cleanly on `Checkmate.NoCastleDescent`, `Checkmate.Splicing`, and
  `Checkmate.Symmetry` without modifying Wave-1/Wave-2 files.
-/

import Checkmate.NoCastleDescent

namespace Checkmate

namespace ChessRules

variable (R : ChessRules)

/-!
### Part 1: Path-Level Castling Execution Predicates & Equivalences
-/

/-- A move `m` is an explicit **castling move** iff it exercises a nonempty
    castling-rights bit (`R.usedRights m ≠ Rights.empty`). -/
def IsCastlingMove (m : R.Move) : Prop :=
  R.usedRights m ≠ Rights.empty

/-- Boolean indicator for whether move `m` is a castling move. -/
def isCastlingMoveB (m : R.Move) : Bool :=
  decide (R.usedRights m ≠ Rights.empty)

theorem isCastlingMoveB_eq_true_iff (m : R.Move) :
    R.isCastlingMoveB m = true ↔ R.IsCastlingMove m :=
  decide_eq_true_iff

namespace Walk

variable {R}

/-- A legal walk `w` **executes at least one castling move** iff its concrete
    move list `w.moves` contains an explicit castling move `m`. -/
def ExecutesCastle {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) : Prop :=
  ∃ m ∈ w.moves, R.IsCastlingMove m

/-- Exact number of castling moves executed along the walk `w`. -/
def castleCount {s₁ s₂ : R.State} : R.Walk s₁ s₂ → Nat
  | nil _ => 0
  | cons m _ rest => (if R.isCastlingMoveB m then 1 else 0) + rest.castleCount

/-- Explicit structural witness that `w` factors through a castling step
    `a --(m)--> b` with `R.IsCastlingMove m`. -/
def HasCastlingSplit {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) : Prop :=
  ∃ (a b : R.State) (w₁ : R.Walk s₁ a) (m : R.Move) (hm : R.LegalStep a m b)
    (w₂ : R.Walk b s₂),
    R.IsCastlingMove m ∧ w.moves = (w₁.append (.cons m hm w₂)).moves

theorem isNoCastle_iff_forall_moves {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.IsNoCastle ↔ ∀ m ∈ w.moves, R.usedRights m = Rights.empty := by
  induction w with
  | nil _ =>
    simp [IsNoCastle, usedRights, moves]
  | cons m h rest ih =>
    rw [isNoCastle_cons_iff, ih]
    constructor
    · rintro ⟨hm, hrest⟩ m' hm'
      rcases List.mem_cons.mp hm' with rfl | hmem
      · exact hm
      · exact hrest m' hmem
    · intro hall
      exact ⟨hall m (List.mem_cons_self ..),
             fun m' hm' => hall m' (List.mem_cons_of_mem m hm')⟩

/-- **Exact Equivalence 1 (`ExecutesCastle ↔ usedRights ≠ empty`):**
    A walk exercises a nonempty castling-rights bit IF AND ONLY IF its move list
    explicitly executes at least one castling move `m ∈ w.moves`. -/
theorem walk_executesCastle_iff_usedRights_ne_empty {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.ExecutesCastle ↔ w.usedRights ≠ Rights.empty := by
  induction w with
  | nil _ =>
    simp [ExecutesCastle, moves, usedRights]
  | cons m h rest ih =>
    unfold ExecutesCastle
    rw [moves]
    have hunion : (cons m h rest).usedRights = Rights.empty ↔
                  R.usedRights m = Rights.empty ∧ rest.usedRights = Rights.empty :=
      isNoCastle_cons_iff m h rest
    constructor
    · rintro ⟨m', hm', hcast⟩ hzero
      have ⟨hm0, hr0⟩ := hunion.mp hzero
      rcases List.mem_cons.mp hm' with rfl | hmem
      · exact hcast hm0
      · exact (ih.mp ⟨m', hmem, hcast⟩) hr0
    · intro hne
      by_cases hm : R.usedRights m = Rights.empty
      · have hrest_ne : rest.usedRights ≠ Rights.empty := fun hr0 =>
          hne (hunion.mpr ⟨hm, hr0⟩)
        rcases ih.mpr hrest_ne with ⟨m', hm', hcast⟩
        exact ⟨m', List.mem_cons_of_mem m hm', hcast⟩
      · exact ⟨m, List.mem_cons_self .., hm⟩

/-- Negation equivalence: executing zero castling moves iff `w.IsNoCastle`. -/
theorem walk_not_executesCastle_iff_isNoCastle {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    ¬ w.ExecutesCastle ↔ w.IsNoCastle := by
  rw [walk_executesCastle_iff_usedRights_ne_empty]
  unfold IsNoCastle
  constructor
  · intro hnn
    by_cases h : w.usedRights = Rights.empty
    · exact h
    · exact absurd h hnn
  · intro h hne
    exact hne h

/-- **Exact Equivalence 2 (`ExecutesCastle ↔ 0 < castleCount`):**
    A walk executes a castling move iff its castling-move count is strictly positive. -/
theorem walk_executesCastle_iff_castleCount_pos {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.ExecutesCastle ↔ 0 < w.castleCount := by
  induction w with
  | nil _ =>
    simp [ExecutesCastle, moves, castleCount]
  | cons m h rest ih =>
    unfold ExecutesCastle castleCount
    rw [moves]
    cases hb : R.isCastlingMoveB m with
    | true =>
      have hm : R.IsCastlingMove m := (R.isCastlingMoveB_eq_true_iff m).mp hb
      simp only [↓reduceIte]
      exact ⟨fun _ => by omega, fun _ => ⟨m, List.mem_cons_self .., hm⟩⟩
    | false =>
      have hnm : ¬ R.IsCastlingMove m := fun hm => by
        have htr := (R.isCastlingMoveB_eq_true_iff m).mpr hm
        rw [htr] at hb; cases hb
      simp only [Bool.false_eq_true, ↓reduceIte, Nat.zero_add]
      constructor
      · rintro ⟨m', hm', hcast⟩
        rcases List.mem_cons.mp hm' with rfl | hmem
        · exact absurd hcast hnm
        · exact ih.mp ⟨m', hmem, hcast⟩
      · intro hpos
        rcases ih.mpr hpos with ⟨m', hm', hcast⟩
        exact ⟨m', List.mem_cons_of_mem m hm', hcast⟩

theorem moves_append {s₁ s₂ s₃ : R.State} (w₁ : R.Walk s₁ s₂) (w₂ : R.Walk s₂ s₃) :
    (w₁.append w₂).moves = w₁.moves ++ w₂.moves := by
  induction w₁ with
  | nil _ => rfl
  | cons m _ rest ih => simp [append, moves, ih]

/-- **Exact Equivalence 3 (`ExecutesCastle ↔ HasCastlingSplit`):**
    A walk executes a castling move iff it explicitly splits as `w₁ ++ (m :: w₂)`
    at a legal castling transition `a --(m)--> b`. -/
theorem walk_executesCastle_iff_hasCastlingSplit {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.ExecutesCastle ↔ w.HasCastlingSplit := by
  constructor
  · intro hex
    induction w with
    | nil _ =>
      rcases hex with ⟨_, hm, _⟩
      cases hm
    | cons m h rest ih =>
      rename_i s s₁' s₂'
      by_cases hm : R.IsCastlingMove m
      · exact ⟨s, s₁', .nil s, m, h, rest, hm, rfl⟩
      · have hrest : rest.ExecutesCastle := by
          rcases hex with ⟨m', hm', hcast⟩
          rcases List.mem_cons.mp hm' with rfl | hmem
          · exact absurd hcast hm
          · exact ⟨m', hmem, hcast⟩
        rcases ih hrest with ⟨a, b, w₁, mc, hmc, w₂, hcast, hmv⟩
        refine ⟨a, b, .cons m h w₁, mc, hmc, w₂, hcast, ?_⟩
        simp only [append, moves, hmv]
  · rintro ⟨a, b, w₁, m, hm, w₂, hcast, hmv⟩
    refine ⟨m, ?_, hcast⟩
    rw [hmv, moves_append]
    exact List.mem_append.mpr (Or.inr (List.mem_cons_self ..))

end Walk

/-- A checkmate placement `p` is **castling-forced** (for `starter`) iff it is
    reachable in the move graph AND EVERY legal path from `startFor starter`
    ending in checkmate at placement `p` executes at least one castling move! -/
def CastlingForcedPlacement (starter : Color) (p : R.Placement) : Prop :=
  R.MoveGraphMateReachable starter p ∧
  ∀ (s_end : R.State) (w : R.Walk (R.startFor starter) s_end),
    R.isMate s_end → s_end.placement = p → w.ExecutesCastle

end ChessRules

/-!
### Part 2: Doubly-Stratified `(n, p)` Bridge from `NoCastleDescent.lean`
(`∀ n p, W_0(n, p) = B_0(n, p)` and `U_0(n, p) = 0 ∧ V_0(n, p) = 0`)
-/

/-- **Doubly-Stratified `(n, p)` End-to-End Bridge from `NoCastleDescentSpec`:**
    Given `NoCastleDescentSpec` covering `startWhite` at `k₀` and `J`-invariant
    material count `pieces` and pawn count `pawns`, the induced no-castling
    `MateSystem` `M₀` satisfies for EVERY piece count `n` and EVERY pawn count `p`:
    1. `M₀.UniversalPairing`,
    2. `W_0(n, p) = B_0(n, p)` (`ColorEquality` on stratum `(n, p)`),
    3. `U_0(n, p) = 0 ∧ V_0(n, p) = 0` (zero unmatched no-castling mates on every `(n, p)`). -/
theorem noCastle_descent_imp_all_n_p_equality
    (R : ChessRules) (hnc : R.MirrorPreservesNoCastle)
    (spec : R.NoCastleDescentSpec Color.white)
    (k₀ : Nat × Nat) (hstart : spec.Layer k₀ R.startWhite)
    (F : FiniteType R.Placement)
    (winner : R.Placement → Color)
    (hJ_winner : ∀ x, winner (R.mirrorPlacement x) = (winner x).flip)
    (pieces pawns : R.Placement → Nat)
    (hJ_pieces : ∀ x, pieces (R.mirrorPlacement x) = pieces x)
    (hJ_pawns : ∀ x, pawns (R.mirrorPlacement x) = pawns x)
    (noCastleReach : R.Placement → Bool)
    (hreflect : ∀ x, noCastleReach x = true ↔ R.NoCastleMateReachable Color.white x) :
    let M₀ : MateSystem R.Placement :=
      { finite := F
        winner := winner
        J := R.mirrorPlacement
        J_invol := R.mirrorPlacement_invol
        J_winner := hJ_winner
        reachable := noCastleReach }
    M₀.UniversalPairing ∧
    (∀ n p : Nat,
      let S := M₀.restrictStratum (fun x => (pieces x == n) && (pawns x == p))
      S.W = S.B ∧ S.U = 0 ∧ S.V = 0) := by
  intro M₀
  have hup : M₀.UniversalPairing := by
    intro x hx
    have hreach : R.NoCastleMateReachable Color.white x := (hreflect x).mp hx
    have htwin := R.noCastle_universal_pairing hnc spec k₀ hstart x hreach
    exact (hreflect (R.mirrorPlacement x)).mpr htwin
  refine ⟨hup, ?_⟩
  intro n p S
  have hS_inv : ∀ x, ((pieces (M₀.J x) == n) && (pawns (M₀.J x) == p)) =
                     ((pieces x == n) && (pawns x == p)) := fun x => by
    change ((pieces (R.mirrorPlacement x) == n) && (pawns (R.mirrorPlacement x) == p)) = _
    rw [hJ_pieces x, hJ_pawns x]
  have ⟨hup_s, hce_s⟩ :=
    M₀.stratum_universalPairing_and_colorEquality hup
      (fun x => (pieces x == n) && (pawns x == p)) hS_inv
  have ⟨hU, hV⟩ := S.universalPairing_iff.mp hup_s
  exact ⟨hce_s, hU, hV⟩

/-- Direct instantiation for SA-19's 9-layer DAG (`SA19ClosureSpec`). -/
theorem sa19_imp_all_n_p_equality
    (R : ChessRules) (hnc : R.MirrorPreservesNoCastle)
    (S9 : SA19ClosureSpec R Color.white)
    (F : FiniteType R.Placement)
    (winner : R.Placement → Color)
    (hJ_winner : ∀ x, winner (R.mirrorPlacement x) = (winner x).flip)
    (pieces pawns : R.Placement → Nat)
    (hJ_pieces : ∀ x, pieces (R.mirrorPlacement x) = pieces x)
    (hJ_pawns : ∀ x, pawns (R.mirrorPlacement x) = pawns x)
    (noCastleReach : R.Placement → Bool)
    (hreflect : ∀ x, noCastleReach x = true ↔ R.NoCastleMateReachable Color.white x) :
    let M₀ : MateSystem R.Placement :=
      { finite := F
        winner := winner
        J := R.mirrorPlacement
        J_invol := R.mirrorPlacement_invol
        J_winner := hJ_winner
        reachable := noCastleReach }
    M₀.UniversalPairing ∧
    (∀ n p : Nat,
      let S := M₀.restrictStratum (fun x => (pieces x == n) && (pawns x == p))
      S.W = S.B ∧ S.U = 0 ∧ S.V = 0) :=
  noCastle_descent_imp_all_n_p_equality R hnc S9.toDescentSpec (2, 4)
    ⟨.start, rfl, S9.start_in_root⟩ F winner hJ_winner pieces pawns hJ_pieces hJ_pawns
    noCastleReach hreflect

/-!
### Part 3: Global Path-Level Castling-Necessity Corollaries
-/

/-- **Bridge from Stratified No-Castling Pairing (`∀ n p, U_0(n,p) = 0 ∧ V_0(n,p) = 0`)
    to Global Path-Level Castling Necessity:**
    If EVERY `(n, p)` stratum of the no-castling `MateSystem` `M₀` has zero
    unmatched mates (`U_0(n, p) = 0 ∧ V_0(n, p) = 0`, which strictly implies
    `W_0(n, p) = B_0(n, p)` for all `n, p`), then for EVERY legal walk `w` from
    `startWhite` to a checkmate state `s_end` whose mirror twin is unreachable in
    the legal move graph (`¬ R.MoveGraphMateReachable Color.white (R.mirrorPlacement s_end.placement)`):
    1. `w` MUST execute at least one explicit castling move (`w.ExecutesCastle`),
       with `0 < w.castleCount` and an explicit castling split `w.HasCastlingSplit`, AND
    2. `s_end.placement` is strictly `R.CastlingForcedPlacement Color.white s_end.placement`. -/
theorem global_castling_necessity_from_stratified_noCastle
    (R : ChessRules)
    (F : FiniteType R.Placement)
    (winner : R.Placement → Color)
    (hJ_winner : ∀ x, winner (R.mirrorPlacement x) = (winner x).flip)
    (pieces pawns : R.Placement → Nat)
    (noCastleReach : R.Placement → Bool)
    (hreflect : ∀ x, noCastleReach x = true ↔ R.NoCastleMateReachable Color.white x)
    (hstrata_paired :
      let M₀ : MateSystem R.Placement :=
        { finite := F
          winner := winner
          J := R.mirrorPlacement
          J_invol := R.mirrorPlacement_invol
          J_winner := hJ_winner
          reachable := noCastleReach }
      ∀ n p : Nat,
        let S := M₀.restrictStratum (fun x => (pieces x == n) && (pawns x == p))
        S.U = 0 ∧ S.V = 0)
    {s_end : R.State}
    (w : R.Walk R.startWhite s_end)
    (hmate : R.isMate s_end)
    (hunmatched : ¬ R.MoveGraphMateReachable Color.white (R.mirrorPlacement s_end.placement)) :
    w.ExecutesCastle ∧
    0 < w.castleCount ∧
    w.HasCastlingSplit ∧
    R.CastlingForcedPlacement Color.white s_end.placement := by
  let M₀ : MateSystem R.Placement :=
    { finite := F
      winner := winner
      J := R.mirrorPlacement
      J_invol := R.mirrorPlacement_invol
      J_winner := hJ_winner
      reachable := noCastleReach }
  have hex_any : ∀ {s' : R.State} (w' : R.Walk R.startWhite s'),
      R.isMate s' → s'.placement = s_end.placement → w'.ExecutesCastle := by
    intro s' w' hmate' hp'
    rw [ChessRules.Walk.walk_executesCastle_iff_usedRights_ne_empty]
    intro hno_castle
    have hreach₀ : R.NoCastleMateReachable Color.white s_end.placement :=
      ⟨s', w', hno_castle, hmate', hp'⟩
    have hbool : noCastleReach s_end.placement = true :=
      (hreflect s_end.placement).mpr hreach₀
    let n := pieces s_end.placement
    let p := pawns s_end.placement
    let S := M₀.restrictStratum (fun x => (pieces x == n) && (pawns x == p))
    have hup_s : S.UniversalPairing :=
      S.universalPairing_iff.mpr (hstrata_paired n p)
    have hs_mem : S.reachable s_end.placement = true := by
      change (noCastleReach s_end.placement && ((pieces s_end.placement == n) && (pawns s_end.placement == p))) = true
      simp [hbool, n, p]
    have htwin_s : S.reachable (R.mirrorPlacement s_end.placement) = true :=
      hup_s s_end.placement hs_mem
    have htwin_bool : noCastleReach (R.mirrorPlacement s_end.placement) = true := by
      change (noCastleReach (R.mirrorPlacement s_end.placement) && _) = true at htwin_s
      exact (Bool.and_eq_true_iff.mp htwin_s).1
    have htwin_nc : R.NoCastleMateReachable Color.white (R.mirrorPlacement s_end.placement) :=
      (hreflect (R.mirrorPlacement s_end.placement)).mp htwin_bool
    exact hunmatched (R.noCastleMateReachable_imp_moveGraph htwin_nc)
  have hex : w.ExecutesCastle := hex_any w hmate rfl
  refine ⟨hex,
          (ChessRules.Walk.walk_executesCastle_iff_castleCount_pos w).mp hex,
          (ChessRules.Walk.walk_executesCastle_iff_hasCastlingSplit w).mp hex,
          ⟨⟨s_end, ⟨w⟩, hmate, rfl⟩, ?_⟩⟩
  intro s_end' w' hmate' hp'
  exact hex_any w' hmate' hp'

/-- **Direct Path-Level Global Castling-Necessity Theorem (from `NoCastleDescentSpec`):**
    Under `NoCastleDescentSpec`, EVERY unmatched checkmate in the chess move graph
    executes at least one explicit castling move (`w.ExecutesCastle`, `0 < w.castleCount`,
    and `w.HasCastlingSplit`) on EVERY legal path `w` from `startFor starter`,
    and whenever reachable it is strictly `CastlingForcedPlacement`. -/
theorem noCastle_descent_path_castling_necessity
    (R : ChessRules) (hnc : R.MirrorPreservesNoCastle)
    {starter : Color}
    (spec : R.NoCastleDescentSpec starter)
    (k₀ : Nat × Nat) (hstart : spec.Layer k₀ (R.startFor starter))
    {s_end : R.State} (w : R.Walk (R.startFor starter) s_end)
    (hmate : R.isMate s_end)
    (hunmatched : ¬ R.MoveGraphMateReachable starter (R.mirrorPlacement s_end.placement)) :
    w.ExecutesCastle ∧
    0 < w.castleCount ∧
    w.HasCastlingSplit ∧
    R.CastlingForcedPlacement starter s_end.placement := by
  have hne : w.usedRights ≠ Rights.empty :=
    R.global_castling_necessity hnc spec k₀ hstart w hmate hunmatched
  have hex : w.ExecutesCastle :=
    (ChessRules.Walk.walk_executesCastle_iff_usedRights_ne_empty w).mpr hne
  refine ⟨hex,
          (ChessRules.Walk.walk_executesCastle_iff_castleCount_pos w).mp hex,
          (ChessRules.Walk.walk_executesCastle_iff_hasCastlingSplit w).mp hex,
          ⟨⟨s_end, ⟨w⟩, hmate, rfl⟩, ?_⟩⟩
  intro s_end' w' hmate' hp'
  rw [ChessRules.Walk.walk_executesCastle_iff_usedRights_ne_empty]
  have hunm' : ¬ R.MoveGraphMateReachable starter (R.mirrorPlacement s_end'.placement) := by
    rw [hp']; exact hunmatched
  exact R.global_castling_necessity hnc spec k₀ hstart w' hmate' hunm'

/-- **SA-19 9-Layer Path-Level Castling-Necessity Corollary:**
    Direct specialization of `noCastle_descent_path_castling_necessity` to
    SA-19's 9-layer termination DAG (`SA19ClosureSpec`). -/
theorem sa19_path_castling_necessity
    (R : ChessRules) (hnc : R.MirrorPreservesNoCastle)
    {starter : Color} (S9 : SA19ClosureSpec R starter)
    {s_end : R.State} (w : R.Walk (R.startFor starter) s_end)
    (hmate : R.isMate s_end)
    (hunmatched : ¬ R.MoveGraphMateReachable starter (R.mirrorPlacement s_end.placement)) :
    w.ExecutesCastle ∧
    0 < w.castleCount ∧
    w.HasCastlingSplit ∧
    R.CastlingForcedPlacement starter s_end.placement :=
  noCastle_descent_path_castling_necessity R hnc S9.toDescentSpec (2, 4)
    ⟨.start, rfl, S9.start_in_root⟩ w hmate hunmatched

/-- **FIDE Path-Level Castling-Necessity Corollary:**
    Every ordinary `FIDEMateGame` ending at a checkmate placement whose mirror
    twin is unreachable in the **legal move graph**
    (`¬ R.MoveGraphMateReachable starter (R.mirrorPlacement s_end.placement)`)
    must execute at least one explicit castling move
    (`G.walk.ExecutesCastle ∧ 0 < G.walk.castleCount ∧ G.walk.HasCastlingSplit`)
    and its terminal placement is `R.CastlingForcedPlacement starter s_end.placement`. -/
theorem fide_path_castling_necessity
    (R : ChessRules) (hnc : R.MirrorPreservesNoCastle)
    {starter : Color}
    (spec : R.NoCastleDescentSpec starter)
    (k₀ : Nat × Nat) (hstart : spec.Layer k₀ (R.startFor starter))
    {s_end : R.State} (G : R.FIDEMateGame starter s_end)
    (hunmatched : ¬ R.MoveGraphMateReachable starter (R.mirrorPlacement s_end.placement)) :
    G.walk.ExecutesCastle ∧
    0 < G.walk.castleCount ∧
    G.walk.HasCastlingSplit ∧
    R.CastlingForcedPlacement starter s_end.placement :=
  noCastle_descent_path_castling_necessity R hnc spec k₀ hstart
    G.walk G.isMate_end hunmatched

/-!
### Part 4: Exact Move-Graph vs. Castling-Forced Asymmetry Decomposition
(`M_full = M_noCastle ⊔ M_forced`)
-/

/-- Coupled finite mate system tracking BOTH full move-graph reachability
    (`reachFull`) and no-castling reachability (`reachNoCastle ⊆ reachFull`). -/
structure CoupledMateSystem (α : Type) where
  finite : FiniteType α
  winner : α → Color
  J : α → α
  J_invol : ∀ x, J (J x) = x
  J_winner : ∀ x, winner (J x) = (winner x).flip
  reachFull : α → Bool
  reachNoCastle : α → Bool
  noCastle_sub_full : ∀ x, reachNoCastle x = true → reachFull x = true

namespace CoupledMateSystem

variable {α : Type} (C : CoupledMateSystem α)

/-- Full move-graph `MateSystem` (castling allowed). -/
def fullSystem : MateSystem α where
  finite := C.finite
  winner := C.winner
  J := C.J
  J_invol := C.J_invol
  J_winner := C.J_winner
  reachable := C.reachFull

/-- No-castling `MateSystem` (`W_0`, `B_0`). -/
def noCastleSystem : MateSystem α where
  finite := C.finite
  winner := C.winner
  J := C.J
  J_invol := C.J_invol
  J_winner := C.J_winner
  reachable := C.reachNoCastle

/-- Castling-forced `MateSystem` (reachable ONLY via histories executing `≥ 1` castle). -/
def castlingForcedSystem : MateSystem α where
  finite := C.finite
  winner := C.winner
  J := C.J
  J_invol := C.J_invol
  J_winner := C.J_winner
  reachable := fun x => C.reachFull x && !C.reachNoCastle x

/-- Restrict a `CoupledMateSystem` to any `J`-invariant stratum `S` (e.g., `(n, p)`). -/
def restrictStratum (S : α → Bool) : CoupledMateSystem α where
  finite := C.finite
  winner := C.winner
  J := C.J
  J_invol := C.J_invol
  J_winner := C.J_winner
  reachFull := fun x => C.reachFull x && S x
  reachNoCastle := fun x => C.reachNoCastle x && S x
  noCastle_sub_full := fun x hx => by
    have ⟨h1, h2⟩ := Bool.and_eq_true_iff.mp hx
    exact Bool.and_eq_true_iff.mpr ⟨C.noCastle_sub_full x h1, h2⟩

/-- Exact additive decomposition: `W_full = W_0 + W_forced` and `B_full = B_0 + B_forced`. -/
theorem full_W_B_decompose :
    C.fullSystem.W = C.noCastleSystem.W + C.castlingForcedSystem.W ∧
    C.fullSystem.B = C.noCastleSystem.B + C.castlingForcedSystem.B := by
  constructor
  · unfold MateSystem.W fullSystem noCastleSystem castlingForcedSystem
    dsimp only
    rw [C.finite.card_split (fun x => C.reachFull x && (C.winner x == Color.white)) C.reachNoCastle]
    congr 1
    · apply C.finite.card_congr
      intro x
      cases hnc : C.reachNoCastle x with
      | false => cases C.reachFull x <;> cases C.winner x <;> rfl
      | true =>
        have hf := C.noCastle_sub_full x hnc
        rw [hf]; cases C.winner x <;> rfl
    · apply C.finite.card_congr
      intro x
      cases C.reachFull x <;> cases C.reachNoCastle x <;> cases C.winner x <;> rfl
  · unfold MateSystem.B fullSystem noCastleSystem castlingForcedSystem
    dsimp only
    rw [C.finite.card_split (fun x => C.reachFull x && (C.winner x == Color.black)) C.reachNoCastle]
    congr 1
    · apply C.finite.card_congr
      intro x
      cases hnc : C.reachNoCastle x with
      | false => cases C.reachFull x <;> cases C.winner x <;> rfl
      | true =>
        have hf := C.noCastle_sub_full x hnc
        rw [hf]; cases C.winner x <;> rfl
    · apply C.finite.card_congr
      intro x
      cases C.reachFull x <;> cases C.reachNoCastle x <;> cases C.winner x <;> rfl

/-- **Exact Asymmetry Reduction Theorem:**
    Whenever `W_0 = B_0` (`C.noCastleSystem.ColorEquality`), the ENTIRE color
    imbalance of the full move graph comes strictly from castling-forced checkmates:
      `(W_full : Int) - (B_full : Int) = (W_forced : Int) - (B_forced : Int)`
    and `C.fullSystem.ColorEquality ↔ C.castlingForcedSystem.ColorEquality`! -/
theorem asymmetry_reduces_to_castlingForced
    (h0 : C.noCastleSystem.ColorEquality) :
    ((C.fullSystem.W : Int) - (C.fullSystem.B : Int) =
      (C.castlingForcedSystem.W : Int) - (C.castlingForcedSystem.B : Int)) ∧
    (C.fullSystem.ColorEquality ↔ C.castlingForcedSystem.ColorEquality) := by
  have ⟨hW, hB⟩ := C.full_W_B_decompose
  unfold MateSystem.ColorEquality at h0 ⊢
  constructor
  · rw [hW, hB]; omega
  · rw [hW, hB]; omega

/-- Under universal no-castling pairing (`U_0 = 0 ∧ V_0 = 0`), EVERY unmatched
    checkmate in the full move graph belongs strictly to `castlingForcedSystem`. -/
theorem unmatched_implies_castlingForced
    (hup0 : C.noCastleSystem.UniversalPairing)
    {x : α} (hreach : C.reachFull x = true) (hunm : C.reachFull (C.J x) = false) :
    C.castlingForcedSystem.reachable x = true := by
  unfold castlingForcedSystem
  dsimp only
  cases hnc : C.reachNoCastle x with
  | false => simp [hreach]
  | true =>
    have htwin0 : C.reachNoCastle (C.J x) = true := hup0 x hnc
    have htwin_full : C.reachFull (C.J x) = true := C.noCastle_sub_full (C.J x) htwin0
    rw [htwin_full] at hunm
    cases hunm

/-- **Exact Universal-Pairing Reduction:**
    Under `C.noCastleSystem.UniversalPairing`, full move-graph `UniversalPairing`
    holds IF AND ONLY IF every castling-forced checkmate has a move-graph twin! -/
theorem full_universalPairing_iff_castlingForced_paired
    (hup0 : C.noCastleSystem.UniversalPairing) :
    C.fullSystem.UniversalPairing ↔
      ∀ x, C.castlingForcedSystem.reachable x = true → C.reachFull (C.J x) = true := by
  constructor
  · intro hup x hforced
    have hfull : C.reachFull x = true := by
      unfold castlingForcedSystem at hforced
      dsimp only at hforced
      exact (Bool.and_eq_true_iff.mp hforced).1
    exact hup x hfull
  · intro hcf x hfull
    cases hnc : C.reachNoCastle x with
    | true => exact C.noCastle_sub_full (C.J x) (hup0 x hnc)
    | false =>
      change C.reachFull x = true at hfull
      have hforced : C.castlingForcedSystem.reachable x = true := by
        unfold castlingForcedSystem; simp [hfull, hnc]
      exact hcf x hforced

/-- **Doubly-Stratified `(n, p)` Asymmetry Reduction Theorem:**
    Under universal no-castling pairing (`C.noCastleSystem.UniversalPairing`)
    with `J`-invariant `pieces` and `pawns`, for EVERY material count `n` and
    EVERY surviving pawn count `p`:
    1. `W_0(n, p) = B_0(n, p)`,
    2. `W(n, p) - B(n, p) = W_forced(n, p) - B_forced(n, p)`, and
    3. If `castlingForcedSystem` is empty on stratum `(n, p)`, then full
       move-graph `UniversalPairing` and `W(n, p) = B(n, p)` hold on `(n, p)`! -/
theorem stratum_asymmetry_reduces_to_castlingForced
    (hup0 : C.noCastleSystem.UniversalPairing)
    (pieces pawns : α → Nat)
    (hJ_pieces : ∀ x, pieces (C.J x) = pieces x)
    (hJ_pawns : ∀ x, pawns (C.J x) = pawns x) :
    ∀ n p : Nat,
      let Cs := C.restrictStratum (fun x => (pieces x == n) && (pawns x == p))
      Cs.noCastleSystem.W = Cs.noCastleSystem.B ∧
      ((Cs.fullSystem.W : Int) - (Cs.fullSystem.B : Int) =
        (Cs.castlingForcedSystem.W : Int) - (Cs.castlingForcedSystem.B : Int)) ∧
      ((∀ x, Cs.castlingForcedSystem.reachable x = false) →
        Cs.fullSystem.UniversalPairing ∧ Cs.fullSystem.W = Cs.fullSystem.B) := by
  intro n p Cs
  have hS : ∀ x, ((pieces (C.J x) == n) && (pawns (C.J x) == p)) =
                 ((pieces x == n) && (pawns x == p)) := fun x => by
    rw [hJ_pieces x, hJ_pawns x]
  have hup0_s : Cs.noCastleSystem.UniversalPairing := by
    intro x hx
    change (C.reachNoCastle x && ((pieces x == n) && (pawns x == p))) = true at hx
    have ⟨h1, h2⟩ := Bool.and_eq_true_iff.mp hx
    have h1' : C.reachNoCastle (C.J x) = true := hup0 x h1
    change (C.reachNoCastle (C.J x) && ((pieces (C.J x) == n) && (pawns (C.J x) == p))) = true
    rw [h1', hS x, h2]; rfl
  have hce0_s : Cs.noCastleSystem.ColorEquality :=
    Cs.noCastleSystem.universalPairing_imp_colorEquality hup0_s
  have hasym := Cs.asymmetry_reduces_to_castlingForced hce0_s
  refine ⟨hce0_s, hasym.1, ?_⟩
  intro hempty
  have hup_full : Cs.fullSystem.UniversalPairing :=
    (Cs.full_universalPairing_iff_castlingForced_paired hup0_s).mpr
      (fun x hx => by rw [hempty x] at hx; cases hx)
  exact ⟨hup_full, Cs.fullSystem.universalPairing_imp_colorEquality hup_full⟩

end CoupledMateSystem

/-!
### Part 5: Formal Obstruction & Separation Witnesses (`t19_pairing_29p.md` Theorem 2)
-/

section ObstructionWitnesses

private def fin4F : FiniteType (Fin 4) where
  elems := [⟨0, by decide⟩, ⟨1, by decide⟩, ⟨2, by decide⟩, ⟨3, by decide⟩]
  nodup := by decide
  complete := fun x => by
    rcases x with ⟨v, hv⟩
    match v, hv with
    | 0, _ => simp
    | 1, _ => simp
    | 2, _ => simp
    | 3, _ => simp

private def fin4J (i : Fin 4) : Fin 4 :=
  match i.val with
  | 0 => ⟨1, by decide⟩
  | 1 => ⟨0, by decide⟩
  | 2 => ⟨3, by decide⟩
  | _ => ⟨2, by decide⟩

private theorem fin4J_invol (i : Fin 4) : fin4J (fin4J i) = i := by
  rcases i with ⟨v, hv⟩
  match v, hv with
  | 0, _ => rfl
  | 1, _ => rfl
  | 2, _ => rfl
  | 3, _ => rfl

private def fin4Winner (i : Fin 4) : Color :=
  if i.val % 2 == 0 then Color.white else Color.black

private theorem fin4J_winner (i : Fin 4) : fin4Winner (fin4J i) = (fin4Winner i).flip := by
  rcases i with ⟨v, hv⟩
  match v, hv with
  | 0, _ => simp [fin4Winner, fin4J]
  | 1, _ => simp [fin4Winner, fin4J]
  | 2, _ => simp [fin4Winner, fin4J]; decide
  | 3, _ => simp [fin4Winner, fin4J]

/-- Witness modeling SA-19 Theorem 2 (the 4-piece 0-pawn forced-`O-O#` checkmate
    `8/8/8/8/8/8/5R2/k4RK1 b - -` and its Black `J`-twin):
    - `{0, 1}` is a paired no-castling twin pair;
    - `{2, 3}` is a paired **castling-forced** twin pair (`W_forced = 1, B_forced = 1`);
    - BOTH `noCastleSystem.UniversalPairing` AND `fullSystem.UniversalPairing` hold! -/
def witnessForcedOOMatePaired : CoupledMateSystem (Fin 4) where
  finite := fin4F
  winner := fin4Winner
  J := fin4J
  J_invol := fin4J_invol
  J_winner := fin4J_winner
  reachFull := fun _ => true
  reachNoCastle := fun i => i.val < 2
  noCastle_sub_full := fun _ _ => rfl

theorem castlingForced_nonempty_compatible_with_universalPairing :
    witnessForcedOOMatePaired.noCastleSystem.UniversalPairing ∧
    witnessForcedOOMatePaired.castlingForcedSystem.W = 1 ∧
    witnessForcedOOMatePaired.castlingForcedSystem.B = 1 ∧
    witnessForcedOOMatePaired.fullSystem.UniversalPairing := by
  refine ⟨?_, by decide, by decide, fun _ _ => rfl⟩
  intro x hx
  rcases x with ⟨v, hv⟩
  match v, hv with
  | 0, _ => rfl
  | 1, _ => rfl
  | 2, _ => cases hx
  | 3, _ => cases hx

/-- Gate-4 honesty separation witness: universal no-castling pairing (`W_0 = B_0`,
    `U_0 = V_0 = 0`) does NOT by itself imply full move-graph `ColorEquality` (`W = B`)
    when an unmatched castling-forced checkmate exists (`W_forced = 1, B_forced = 0`). -/
def witnessNoCastlePairedFullUnbalanced : CoupledMateSystem (Fin 4) where
  finite := fin4F
  winner := fin4Winner
  J := fin4J
  J_invol := fin4J_invol
  J_winner := fin4J_winner
  reachFull := fun i => i.val < 3
  reachNoCastle := fun i => i.val < 2
  noCastle_sub_full := fun i hi => by
    rcases i with ⟨v, hv⟩
    match v, hv with
    | 0, _ => rfl
    | 1, _ => rfl
    | 2, _ => cases hi
    | 3, _ => cases hi

theorem noCastle_pairing_not_sufficient_for_full_colorEquality :
    witnessNoCastlePairedFullUnbalanced.noCastleSystem.UniversalPairing ∧
    witnessNoCastlePairedFullUnbalanced.noCastleSystem.ColorEquality ∧
    ¬ witnessNoCastlePairedFullUnbalanced.fullSystem.ColorEquality := by
  refine ⟨?_, by unfold MateSystem.ColorEquality; decide, ?_⟩
  · intro x hx
    rcases x with ⟨v, hv⟩
    match v, hv with
    | 0, _ => rfl
    | 1, _ => rfl
    | 2, _ => cases hx
    | 3, _ => cases hx
  · unfold MateSystem.ColorEquality; decide

end ObstructionWitnesses

end Checkmate
