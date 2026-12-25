/-
  Checkmate/NoCastleDescent.lean

  Formalization of SA-19's Universal All-n No-Castling Descent Meta-Theorem
  and its contrapositive Global Castling-Necessity Theorem:
  1. Well-founded lexicographic measure `LexLt` on `Nat × Nat` (representing
     `(queens, freeKnights)`), minimal base `(0, 0)`, and linear measure
     `2 * queens + freeKnights`.
  2. No-castling walks (`Walk.IsNoCastle`), preservation under `J`-mirroring
     and suffix transfer, and No-Castling Prefix Replacement.
  3. Well-founded Layered No-Castling Descent Theorem (`noCastle_layer_descent`):
     if every no-castling move from any layer `k` either stays in layer `k`,
     pairs directly, exits into a paired advance `D`, or strictly decreases
     `k` in `LexLt` (down to the base `(0, 0)` where no descent exists),
     then EVERY no-castling checkmate across ALL material counts `n` has a
     no-castling mirror twin (`noCastle_universal_pairing`).
  4. Stratified Color Equality (`∀ n, W_0(n) = B_0(n)` and `∀ n p, W_0(n,p) = B_0(n,p)`)
     connected directly to `Checkmate.Symmetry`'s `FiniteType` / `MateSystem`.
  5. Global Castling-Necessity Theorem (`global_castling_necessity` and
     `fide_global_castling_necessity`): any unmatched checkmate placement must
     use castling in EVERY legal history reaching it.
  6. Exact 9-Layer Instantiation (`SA19Node`: `Start → Q, C → QQ, QC, CC →
     QQC, QCC → QQCC`) proving every SA-19 capture transition strictly drops
     both `LexLt` and `2 * queens + freeKnights`.

  Exact scope (Gate 2 & Gate 4): matches `reports/t19_pairing_29p.md` Theorem 1
  in the legal move graph (omitting automatic draw adjudication).
-/

import Checkmate.Splicing

namespace Checkmate

/-!
### Part 1: Well-Founded Lexicographic Measure on `Nat × Nat`
-/

/-- Lexicographic strict order on `Nat × Nat` (e.g., `(queens, freeKnights)`). -/
def LexLt (a b : Nat × Nat) : Prop :=
  a.1 < b.1 ∨ (a.1 = b.1 ∧ a.2 < b.2)

/-- Linear resource measure `2 * queens + freeKnights`. -/
def linearMeasure (k : Nat × Nat) : Nat :=
  2 * k.1 + k.2

/-- Pure Lean 4 core proof that `LexLt` on `Nat × Nat` is well-founded. -/
theorem lexLt_wf : WellFounded LexLt := by
  constructor
  rintro ⟨a, b⟩
  induction a using Nat.strongRecOn generalizing b with
  | ind a iha =>
    induction b using Nat.strongRecOn with
    | ind b ihb =>
      constructor
      rintro ⟨a', b'⟩ hlt
      rcases hlt with h1 | ⟨hEq, h2⟩
      · exact iha a' h1 b'
      · dsimp at hEq h2
        subst hEq
        exact ihb b' h2

/-- `(0, 0)` is strictly minimal under `LexLt`: no descent transition is possible
    out of the base layer `(0, 0)` (e.g., `Q+Q+C+C`). -/
theorem lexLt_minimal_zero (k : Nat × Nat) : ¬ LexLt k (0, 0) := by
  rintro (h1 | ⟨_, h2⟩) <;> omega

/-- When `queens` drops (with non-increasing `freeKnights`) or `freeKnights` drops
    (with fixed `queens`), both `LexLt` and `2 * queens + freeKnights` strictly decrease. -/
theorem linearMeasure_strict_descent {a b : Nat × Nat}
    (h : (a.1 < b.1 ∧ a.2 ≤ b.2) ∨ (a.1 = b.1 ∧ a.2 < b.2)) :
    LexLt a b ∧ linearMeasure a < linearMeasure b := by
  rcases h with ⟨h1, h2⟩ | ⟨h1, h2⟩
  · exact ⟨Or.inl h1, by unfold linearMeasure; omega⟩
  · exact ⟨Or.inr ⟨h1, h2⟩, by unfold linearMeasure; omega⟩

/-!
### Part 2: No-Castling Walks, Symmetry, & Prefix Replacement
-/

namespace ChessRules

variable (R : ChessRules)

/-- Mirror symmetry preserves non-castling moves (`usedRights m = empty`). -/
def MirrorPreservesNoCastle : Prop :=
  ∀ m : R.Move, R.usedRights m = Rights.empty → R.usedRights (R.mirrorMove m) = Rights.empty

/-- Full rights-mirroring law implies `MirrorPreservesNoCastle`. -/
theorem mirrorPreservesNoCastle_of_eq
    (h : ∀ m : R.Move, R.usedRights (R.mirrorMove m) = (R.usedRights m).mirror) :
    R.MirrorPreservesNoCastle := by
  intro m hm
  rw [h m, hm]
  rfl

namespace Walk

variable {R}

/-- A walk is **no-castling** iff no move along it exercises any castling right. -/
def IsNoCastle {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) : Prop :=
  w.usedRights = Rights.empty

theorem isNoCastle_nil (s : R.State) : (Walk.nil s : R.Walk s s).IsNoCastle := rfl

theorem union_eq_empty_iff (a b : Rights) :
    Rights.union a b = Rights.empty ↔ a = Rights.empty ∧ b = Rights.empty := by
  cases a; cases b
  simp only [Rights.union, Rights.empty, Rights.mk.injEq, Bool.or_eq_false_iff]
  constructor
  · rintro ⟨⟨h1, h2⟩, ⟨h3, h4⟩, ⟨h5, h6⟩, h7, h8⟩
    exact ⟨⟨h1, h3, h5, h7⟩, ⟨h2, h4, h6, h8⟩⟩
  · rintro ⟨⟨h1, h3, h5, h7⟩, ⟨h2, h4, h6, h8⟩⟩
    exact ⟨⟨h1, h2⟩, ⟨h3, h4⟩, ⟨h5, h6⟩, h7, h8⟩

theorem isNoCastle_cons_iff {s s₁ s₂ : R.State} (m : R.Move)
    (h : R.LegalStep s m s₁) (rest : R.Walk s₁ s₂) :
    (Walk.cons m h rest).IsNoCastle ↔ R.usedRights m = Rights.empty ∧ rest.IsNoCastle :=
  union_eq_empty_iff (R.usedRights m) rest.usedRights

theorem usedRights_append {s₁ s₂ s₃ : R.State} (w₁ : R.Walk s₁ s₂) (w₂ : R.Walk s₂ s₃) :
    (w₁.append w₂).usedRights = Rights.union w₁.usedRights w₂.usedRights := by
  induction w₁ with
  | nil _ => simp [append, usedRights]
  | cons m _ rest ih =>
    simp only [append, usedRights, ih, Rights.union_assoc]

theorem isNoCastle_append_iff {s₁ s₂ s₃ : R.State} (w₁ : R.Walk s₁ s₂) (w₂ : R.Walk s₂ s₃) :
    (w₁.append w₂).IsNoCastle ↔ w₁.IsNoCastle ∧ w₂.IsNoCastle := by
  unfold IsNoCastle
  rw [usedRights_append]
  exact union_eq_empty_iff w₁.usedRights w₂.usedRights

theorem isNoCastle_castStart {s₁ s₁' s₂ : R.State} (h : s₁ = s₁') (w : R.Walk s₁ s₂) :
    (w.castStart h).IsNoCastle ↔ w.IsNoCastle := by
  cases h; exact Iff.rfl

theorem isNoCastle_mirror (hnc : R.MirrorPreservesNoCastle)
    {s₁ s₂ : R.State} {w : R.Walk s₁ s₂} (hw : w.IsNoCastle) :
    w.mirror.IsNoCastle := by
  induction w with
  | nil _ => rfl
  | cons m h rest ih =>
    have ⟨hm, hrest⟩ := (isNoCastle_cons_iff m h rest).mp hw
    exact (isNoCastle_cons_iff _ _ _).mpr ⟨hnc m hm, ih hrest⟩

theorem usedRights_eq_of_moves_eq {a b c d : R.State}
    (w₁ : R.Walk a b) (w₂ : R.Walk c d) (hmv : w₁.moves = w₂.moves) :
    w₁.usedRights = w₂.usedRights := by
  induction w₁ generalizing c d with
  | nil _ =>
    cases w₂ with
    | nil _ => rfl
    | cons _ _ _ => simp [moves] at hmv
  | cons m₁ _ r₁ ih =>
    cases w₂ with
    | nil _ => simp [moves] at hmv
    | cons m₂ _ r₂ =>
      simp only [moves, List.cons.injEq] at hmv
      simp only [usedRights, hmv.1, ih r₂ hmv.2]

end Walk

/-- Move-graph checkmate reachability by a **no-castling** legal history
    (`w.usedRights = Rights.empty`). -/
def NoCastleMateReachable (starter : Color) (p : R.Placement) : Prop :=
  ∃ (s_end : R.State) (w : R.Walk (R.startFor starter) s_end),
    w.IsNoCastle ∧ R.isMate s_end ∧ s_end.placement = p

/-- Every no-castling reachable mate is in particular move-graph reachable. -/
theorem noCastleMateReachable_imp_moveGraph {starter : Color} {p : R.Placement}
    (h : R.NoCastleMateReachable starter p) : R.MoveGraphMateReachable starter p := by
  rcases h with ⟨s_end, w, _, hm, hp⟩
  exact ⟨s_end, ⟨w⟩, hm, hp⟩

/-- **No-Castling Prefix Replacement Lemma:**
    Replacing the prefix of a no-castling mating game with an opposite-starter
    no-castling prefix matching `(placement, turn)` and `EpCompat` (requiring ZERO
    castling-rights assumptions on `t.rights`, since `suf.usedRights = empty ≤ t.rights`!)
    and reflecting by `J` produces a **no-castling** twin mating game for `J(s_end.placement)`. -/
theorem noCastle_prefix_replacement
    (hnc : R.MirrorPreservesNoCastle)
    {starter : Color} {s s_end t : R.State}
    (suf : R.Walk s s_end) (hsuf_nc : suf.IsNoCastle) (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor starter.flip) t) (halt_nc : altPrefix.IsNoCastle)
    (hp : t.placement = s.placement)
    (ht : t.turn = s.turn)
    (hep : suf.EpCompat t) :
    R.NoCastleMateReachable starter (R.mirrorPlacement s_end.placement) := by
  have hr : suf.usedRights ≤ t.rights := by
    rw [hsuf_nc]; exact Rights.empty_sub t.rights
  let tr := suf.transfer t hp ht hr hep
  have hsuf'_nc : tr.1.IsNoCastle := by
    unfold Walk.IsNoCastle
    rw [Walk.usedRights_eq_of_moves_eq tr.1 suf tr.2.1]
    exact hsuf_nc
  let spliced := altPrefix.append tr.1
  have hspliced_nc : spliced.IsNoCastle :=
    (Walk.isNoCastle_append_iff altPrefix tr.1).mpr ⟨halt_nc, hsuf'_nc⟩
  have hstart : R.mirrorState (R.startFor starter.flip) = R.startFor starter := by
    rw [R.mirrorState_startFor, Color.flip_flip]
  let mirrored := spliced.mirror.castStart hstart
  have hmirrored_nc : mirrored.IsNoCastle :=
    (Walk.isNoCastle_castStart hstart _).mpr (Walk.isNoCastle_mirror hnc hspliced_nc)
  have hmate_t : R.isMate { s_end with rights := Rights.inter t.rights suf.keepMask } :=
    R.mate_transfer hm rfl rfl rfl
  exact ⟨_, mirrored, hmirrored_nc, (R.mirror_isMate _).mpr hmate_t, rfl⟩

/-!
### Part 3: Universal All-`n` No-Castling Well-Founded Descent Meta-Theorem
-/

/-- State `s` admits a direct opposite-starter no-castling join matching `(placement, turn, ep)`. -/
def NoCastleJoinable (starter : Color) (s : R.State) : Prop :=
  ∃ (t : R.State) (altPrefix : R.Walk (R.startFor starter.flip) t),
    altPrefix.IsNoCastle ∧
    t.placement = s.placement ∧
    t.turn = s.turn ∧
    t.ep = s.ep

/-- State `s` is **no-castling paired**: every no-castling legal continuation from `s`
    to a checkmate `s_end` guarantees that `J(s_end.placement)` is no-castling reachable
    from `startFor starter`. -/
def NoCastlePairedExit (starter : Color) (s : R.State) : Prop :=
  ∀ {s_end : R.State} (suf : R.Walk s s_end),
    suf.IsNoCastle → R.isMate s_end →
    R.NoCastleMateReachable starter (R.mirrorPlacement s_end.placement)

/-- Any directly joinable state is automatically a `NoCastlePairedExit`. -/
theorem noCastleJoinable_imp_pairedExit
    (hnc : R.MirrorPreservesNoCastle) {starter : Color} {s : R.State}
    (hj : R.NoCastleJoinable starter s) : R.NoCastlePairedExit starter s := by
  rcases hj with ⟨t, altPrefix, halt_nc, hp, ht, hep⟩
  intro s_end suf hsuf_nc hmate
  exact R.noCastle_prefix_replacement hnc suf hsuf_nc hmate altPrefix halt_nc hp ht
    (Walk.epCompat_of_eq suf hep)

/-- Layered no-castling opening descent specification indexed by `Nat × Nat`
    (e.g., `(queens, freeKnights)` ordered lexicographically by `LexLt`):
    1. No state in any restricted layer `Layer k` is already checkmate.
    2. Every legal non-castling step from `s ∈ Layer k` either:
       - remains in `Layer k` (intra-layer quiet shuffle),
       - lands in a directly joinable capture/state (`NoCastleJoinable`),
       - exits into an already-paired advance `D` or finite tree (`NoCastlePairedExit`), or
       - strictly descends to some smaller resource layer `k' <_{lex} k`. -/
structure NoCastleDescentSpec (starter : Color) where
  Layer : (Nat × Nat) → R.State → Prop
  no_mate_in_layer : ∀ k s, Layer k s → ¬ R.isMate s
  step_cases : ∀ {k s m s'},
    Layer k s →
    R.LegalStep s m s' →
    R.usedRights m = Rights.empty →
    Layer k s' ∨
    R.NoCastleJoinable starter s' ∨
    R.NoCastlePairedExit starter s' ∨
    (∃ k', LexLt k' k ∧ Layer k' s')

/-- At the base layer `(0, 0)`, the descent branch is vacuously impossible:
    every non-castling exit must either stay in `(0, 0)`, join directly, or exit to `PairedExit`. -/
theorem base_layer_no_descent {starter : Color} (spec : R.NoCastleDescentSpec starter)
    {s m s'} (hs : spec.Layer (0, 0) s) (hstep : R.LegalStep s m s')
    (hm_nc : R.usedRights m = Rights.empty) :
    spec.Layer (0, 0) s' ∨ R.NoCastleJoinable starter s' ∨ R.NoCastlePairedExit starter s' := by
  rcases spec.step_cases hs hstep hm_nc with h1 | h2 | h3 | ⟨k', hlt, _⟩
  · exact Or.inl h1
  · exact Or.inr (Or.inl h2)
  · exact Or.inr (Or.inr h3)
  · exact False.elim (lexLt_minimal_zero k' hlt)

/-- **Well-Founded No-Castling Layer Descent Theorem (`SA-19` Meta-Theorem):**
    Every state in EVERY restricted layer `k : Nat × Nat` is a `NoCastlePairedExit`!
    Proved by well-founded outer induction on `k` via `lexLt_wf` and structural
    inner induction on the remaining no-castling continuation `suf`. -/
theorem noCastle_layer_descent
    (hnc : R.MirrorPreservesNoCastle) {starter : Color}
    (spec : R.NoCastleDescentSpec starter) :
    ∀ (k : Nat × Nat) (s : R.State), spec.Layer k s → R.NoCastlePairedExit starter s := by
  intro k
  induction k using lexLt_wf.induction with
  | h k ih_layer =>
    intro s hs s_end suf hsuf_nc hmate
    induction suf with
    | nil s =>
      exact False.elim (spec.no_mate_in_layer k s hs hmate)
    | cons m hstep rest ih_walk =>
      rename_i s_cur s₁ s_e
      have ⟨hm_nc, hrest_nc⟩ := (Walk.isNoCastle_cons_iff m hstep rest).mp hsuf_nc
      rcases spec.step_cases hs hstep hm_nc with
        hsame | hjoin | hexit | ⟨k', hlt, hdown⟩
      · exact ih_walk hsame hrest_nc hmate
      · exact R.noCastleJoinable_imp_pairedExit hnc hjoin rest hrest_nc hmate
      · exact hexit rest hrest_nc hmate
      · exact ih_layer k' hlt s₁ hdown rest hrest_nc hmate

/-- **Universal All-`n` No-Castling Checkmate Pairing Theorem (`SA-19` Theorem 1):**
    If the starting position `startFor starter` lies in some initial layer `k₀`
    (e.g., `k₀ = (2, 4)` for 2 queens and 4 free knights) of a `NoCastleDescentSpec`,
    then **EVERY** checkmate placement `p` reachable by a no-castling history —
    across ALL material counts `n` and ALL pawn counts — has a mirror twin `J(p)`
    that is also reachable by a no-castling history! -/
theorem noCastle_universal_pairing
    (hnc : R.MirrorPreservesNoCastle) {starter : Color}
    (spec : R.NoCastleDescentSpec starter)
    (k₀ : Nat × Nat) (hstart : spec.Layer k₀ (R.startFor starter)) :
    ∀ p : R.Placement,
      R.NoCastleMateReachable starter p →
      R.NoCastleMateReachable starter (R.mirrorPlacement p) := by
  intro p ⟨s_end, w, hw_nc, hmate, hp⟩
  subst hp
  exact R.noCastle_layer_descent hnc spec k₀ (R.startFor starter) hstart w hw_nc hmate

/-- **Global Castling-Necessity Theorem (Contrapositive of `SA-19` Theorem 1):**
    Under the no-castling descent specification, ANY unmatched checkmate placement `p`
    (whose mirror twin `J(p)` is unreachable in the legal move graph, even with
    castling allowed!) MUST use castling (`w.usedRights ≠ Rights.empty`) in
    **EVERY** legal game `w` reaching `p`! -/
theorem global_castling_necessity
    (hnc : R.MirrorPreservesNoCastle) {starter : Color}
    (spec : R.NoCastleDescentSpec starter)
    (k₀ : Nat × Nat) (hstart : spec.Layer k₀ (R.startFor starter))
    {s_end : R.State} (w : R.Walk (R.startFor starter) s_end)
    (hmate : R.isMate s_end)
    (hunmatched : ¬ R.MoveGraphMateReachable starter (R.mirrorPlacement s_end.placement)) :
    w.usedRights ≠ Rights.empty := by
  intro hno_castle
  have htwin_nc : R.NoCastleMateReachable starter (R.mirrorPlacement s_end.placement) :=
    R.noCastle_universal_pairing hnc spec k₀ hstart s_end.placement
      ⟨s_end, w, hno_castle, hmate, rfl⟩
  exact hunmatched (R.noCastleMateReachable_imp_moveGraph htwin_nc)

/-- **FIDE Corollary of Global Castling-Necessity:**
    Every ordinary `FIDEMateGame` ending at a checkmate placement whose mirror twin
    has no legal move-graph history must use castling! -/
theorem fide_global_castling_necessity
    (hnc : R.MirrorPreservesNoCastle) {starter : Color}
    (spec : R.NoCastleDescentSpec starter)
    (k₀ : Nat × Nat) (hstart : spec.Layer k₀ (R.startFor starter))
    {s_end : R.State} (G : R.FIDEMateGame starter s_end)
    (hunmatched : ¬ R.MoveGraphMateReachable starter (R.mirrorPlacement s_end.placement)) :
    G.walk.usedRights ≠ Rights.empty :=
  R.global_castling_necessity hnc spec k₀ hstart G.walk G.isMate_end hunmatched

end ChessRules

/-!
### Part 4: Stratified All-`n` Color Equality (`∀ n, W_0(n) = B_0(n)` and `∀ n p, W_0(n,p) = B_0(n,p)`)

Connects `noCastle_universal_pairing` directly to `Checkmate.Symmetry`'s
`FiniteType` and `MateSystem` to derive exact numerical equality at every
piece count `n` and every `(piece count, pawn count)` pair `(n, p)`.
-/

namespace MateSystem

variable {α : Type} (M : MateSystem α)

/-- Stratified mate system restricting reachability to a `J`-invariant stratum predicate `S`
    (e.g., fixed material count `pieces x == n`, or fixed `(pieces x == n && pawns x == p)`). -/
def restrictStratum (S : α → Bool) : MateSystem α where
  finite := M.finite
  winner := M.winner
  J := M.J
  J_invol := M.J_invol
  J_winner := M.J_winner
  reachable := fun x => M.reachable x && S x

/-- If `M` satisfies `UniversalPairing`, then restricting `M` to ANY `J`-invariant
    stratum `S` preserves `UniversalPairing` and forces `W = B` on that stratum! -/
theorem stratum_universalPairing_and_colorEquality
    (hup : M.UniversalPairing) (S : α → Bool) (hS : ∀ x, S (M.J x) = S x) :
    (M.restrictStratum S).UniversalPairing ∧ (M.restrictStratum S).ColorEquality := by
  have hup_s : (M.restrictStratum S).UniversalPairing := by
    intro x hx
    dsimp only [restrictStratum] at hx ⊢
    have ⟨hr, hs⟩ := Bool.and_eq_true_iff.mp hx
    rw [hup x hr, hS x, hs]
    rfl
  exact ⟨hup_s, (M.restrictStratum S).universalPairing_imp_colorEquality hup_s⟩

/-- **Stratified All-`n` Color Equality (`∀ n, W_0(n) = B_0(n)`):**
    When universal no-castling pairing holds and `J` preserves piece count `pieces`,
    White and Black have equal numbers of no-castling reachable checkmates at
    EVERY material count `n`! -/
theorem all_n_colorEquality
    (hup : M.UniversalPairing)
    (pieces : α → Nat) (hJ_pieces : ∀ x, pieces (M.J x) = pieces x) :
    ∀ n : Nat,
      (M.restrictStratum (fun x => pieces x == n)).W =
      (M.restrictStratum (fun x => pieces x == n)).B := by
  intro n
  have hS : ∀ x, (pieces (M.J x) == n) = (pieces x == n) := fun x => by rw [hJ_pieces x]
  exact (M.stratum_universalPairing_and_colorEquality hup _ hS).2

/-- **Doubly Stratified Color Equality (`∀ n p, W_0(n, p) = B_0(n, p)`):**
    When universal no-castling pairing holds and `J` preserves both `pieces` and `pawns`,
    White and Black have equal numbers of no-castling reachable checkmates for
    EVERY piece count `n` and EVERY surviving pawn count `p`! -/
theorem all_n_p_colorEquality
    (hup : M.UniversalPairing)
    (pieces pawns : α → Nat)
    (hJ_pieces : ∀ x, pieces (M.J x) = pieces x)
    (hJ_pawns : ∀ x, pawns (M.J x) = pawns x) :
    ∀ n p : Nat,
      (M.restrictStratum (fun x => (pieces x == n) && (pawns x == p))).W =
      (M.restrictStratum (fun x => (pieces x == n) && (pawns x == p))).B := by
  intro n p
  have hS : ∀ x, ((pieces (M.J x) == n) && (pawns (M.J x) == p)) =
                 ((pieces x == n) && (pawns x == p)) := fun x => by
    rw [hJ_pieces x, hJ_pawns x]
  exact (M.stratum_universalPairing_and_colorEquality hup _ hS).2

end MateSystem

/-- **End-to-End Bridge from `ChessRules` No-Castling Descent to Stratified `∀ n, W_0(n) = B_0(n)`:**
    Given any `ChessRules` with `MirrorPreservesNoCastle`, a `NoCastleDescentSpec`
    covering `startWhite` at `k₀`, a `FiniteType R.Placement`, a winning-color map
    flipped by `J`, a piece-count map `pieces` preserved by `J`, and a boolean
    decision predicate `noCastleReach` reflecting `R.NoCastleMateReachable Color.white`,
    the induced `MateSystem` satisfies `W_0(n) = B_0(n)` for EVERY material count `n`! -/
theorem noCastle_descent_imp_all_n_colorEquality
    (R : ChessRules) (hnc : R.MirrorPreservesNoCastle)
    (spec : R.NoCastleDescentSpec Color.white)
    (k₀ : Nat × Nat) (hstart : spec.Layer k₀ R.startWhite)
    (F : FiniteType R.Placement)
    (winner : R.Placement → Color)
    (hJ_winner : ∀ p, winner (R.mirrorPlacement p) = (winner p).flip)
    (pieces : R.Placement → Nat)
    (hJ_pieces : ∀ p, pieces (R.mirrorPlacement p) = pieces p)
    (noCastleReach : R.Placement → Bool)
    (hreflect : ∀ p, noCastleReach p = true ↔ R.NoCastleMateReachable Color.white p) :
    let M : MateSystem R.Placement :=
      { finite := F
        winner := winner
        J := R.mirrorPlacement
        J_invol := R.mirrorPlacement_invol
        J_winner := hJ_winner
        reachable := noCastleReach }
    M.UniversalPairing ∧
    ∀ n : Nat,
      (M.restrictStratum (fun p => pieces p == n)).W =
      (M.restrictStratum (fun p => pieces p == n)).B := by
  intro M
  have hup : M.UniversalPairing := by
    intro p hp
    have hreach : R.NoCastleMateReachable Color.white p := (hreflect p).mp hp
    have htwin := R.noCastle_universal_pairing hnc spec k₀ hstart p hreach
    exact (hreflect (R.mirrorPlacement p)).mpr htwin
  exact ⟨hup, M.all_n_colorEquality hup pieces hJ_pieces⟩

/-!
### Part 5: Exact 9-Layer Instantiation of SA-19's Termination Tree (`t19_pairing_29p.md` §2.2)

Explicitly verifies that the 9 restricted no-castling layers:
`Start (2,4)`, `Q (1,4)`, `C (2,2)`, `Q+Q (0,4)`, `Q+C (1,2)`, `C+C (2,0)`,
`Q+Q+C (0,2)`, `Q+C+C (1,0)`, `Q+Q+C+C (0,0)`
with SA-19's exact capture transitions satisfy `NoCastleDescentSpec` and close
universal no-castling pairing across all material counts.
-/

/-- The 9 exact restricted opening nodes in SA-19's finite termination DAG. -/
inductive SA19Node where
  | start
  | Q
  | C
  | QQ
  | QC
  | CC
  | QQC
  | QCC
  | QQCC
  deriving DecidableEq, Repr

/-- Resource measure `(queens, freeKnights)` of each SA-19 node. -/
def SA19Node.measure : SA19Node → Nat × Nat
  | .start => (2, 4)
  | .Q     => (1, 4)
  | .C     => (2, 2)
  | .QQ    => (0, 4)
  | .QC    => (1, 2)
  | .CC    => (2, 0)
  | .QQC   => (0, 2)
  | .QCC   => (1, 0)
  | .QQCC  => (0, 0)

/-- The exact surviving capture edges in SA-19's termination tree (`t19_pairing_29p.md` §2.2).
    Notice `CC`, `QCC`, and `QQCC` have ZERO outgoing descent edges! -/
def SA19Edge : SA19Node → SA19Node → Prop
  | .start, .Q    => True
  | .start, .C    => True
  | .Q,     .QQ   => True
  | .Q,     .QC   => True
  | .C,     .QC   => True
  | .C,     .CC   => True
  | .QQ,    .QQC  => True
  | .QC,    .QQC  => True
  | .QC,    .QCC  => True
  | .QQC,   .QQCC => True
  | _,      _     => False

/-- Every surviving capture edge in SA-19's tree strictly decreases BOTH `LexLt`
    and the linear resource measure `2 * queens + freeKnights` (in fact by exactly 2!). -/
theorem sa19Edge_strict_descent {u v : SA19Node} (h : SA19Edge u v) :
    LexLt v.measure u.measure ∧ linearMeasure v.measure + 2 = linearMeasure u.measure := by
  cases u <;> cases v <;> simp [SA19Edge] at h
  all_goals exact ⟨by simp [LexLt, SA19Node.measure], by rfl⟩

/-- The 3 terminal layers (`C+C`, `Q+C+C`, `Q+Q+C+C`) have zero surviving descent edges. -/
theorem sa19_terminal_layers_empty :
    (∀ v, ¬ SA19Edge .CC v) ∧
    (∀ v, ¬ SA19Edge .QCC v) ∧
    (∀ v, ¬ SA19Edge .QQCC v) := by
  refine ⟨fun v => by cases v <;> simp [SA19Edge],
          fun v => by cases v <;> simp [SA19Edge],
          fun v => by cases v <;> simp [SA19Edge]⟩

/-- Concrete 9-node SA-19 opening closure specification on any `ChessRules`. -/
structure SA19ClosureSpec (R : ChessRules) (starter : Color) where
  InNode : SA19Node → R.State → Prop
  start_in_root : InNode .start (R.startFor starter)
  no_mate : ∀ u s, InNode u s → ¬ R.isMate s
  step_closed : ∀ {u s m s'},
    InNode u s →
    R.LegalStep s m s' →
    R.usedRights m = Rights.empty →
    InNode u s' ∨
    R.NoCastleJoinable starter s' ∨
    R.NoCastlePairedExit starter s' ∨
    (∃ v, SA19Edge u v ∧ InNode v s')

/-- Any `SA19ClosureSpec` compiles directly into a `NoCastleDescentSpec` on `Nat × Nat`. -/
def SA19ClosureSpec.toDescentSpec {R : ChessRules} {starter : Color}
    (S : SA19ClosureSpec R starter) : R.NoCastleDescentSpec starter where
  Layer k s := ∃ u : SA19Node, u.measure = k ∧ S.InNode u s
  no_mate_in_layer := by
    rintro k s ⟨u, _, hu⟩
    exact S.no_mate u s hu
  step_cases := by
    rintro k s m s' ⟨u, hmk, hu⟩ hstep hm_nc
    rcases S.step_closed hu hstep hm_nc with hsame | hjoin | hexit | ⟨v, hedge, hv⟩
    · exact Or.inl ⟨u, hmk, hsame⟩
    · exact Or.inr (Or.inl hjoin)
    · exact Or.inr (Or.inr (Or.inl hexit))
    · refine Or.inr (Or.inr (Or.inr ⟨v.measure, ?_, v, rfl, hv⟩))
      rw [← hmk]
      exact (sa19Edge_strict_descent hedge).1

/-- **SA-19 9-Layer Universal No-Castling Pairing Theorem:**
    Exhausting the 9 exact SA-19 layers closes universal no-castling pairing
    across ALL material counts `n`. -/
theorem sa19_universal_noCastle_pairing
    {R : ChessRules} (hnc : R.MirrorPreservesNoCastle) {starter : Color}
    (S : SA19ClosureSpec R starter) :
    ∀ p : R.Placement,
      R.NoCastleMateReachable starter p →
      R.NoCastleMateReachable starter (R.mirrorPlacement p) :=
  R.noCastle_universal_pairing hnc S.toDescentSpec (2, 4) ⟨.start, rfl, S.start_in_root⟩

/-- **SA-19 9-Layer Global Castling-Necessity Corollary:**
    Any unmatched checkmate placement under SA-19's 9-layer closure must use
    castling in EVERY legal history reaching it. -/
theorem sa19_global_castling_necessity
    {R : ChessRules} (hnc : R.MirrorPreservesNoCastle) {starter : Color}
    (S : SA19ClosureSpec R starter)
    {s_end : R.State} (w : R.Walk (R.startFor starter) s_end)
    (hmate : R.isMate s_end)
    (hunmatched : ¬ R.MoveGraphMateReachable starter (R.mirrorPlacement s_end.placement)) :
    w.usedRights ≠ Rights.empty :=
  R.global_castling_necessity hnc S.toDescentSpec (2, 4)
    ⟨.start, rfl, S.start_in_root⟩ w hmate hunmatched

end Checkmate
