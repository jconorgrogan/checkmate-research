/-
  Checkmate/FideLoopErasure.lean

  Wave-3 Formalization of Full Ordinary FIDE Automatic Draw Rules,
  Checkmate Precedence at Ply 150, Zero-Reset Segment Decomposition,
  Strict Clock-Maximum Non-Increase under `eraseAllLoops`, and the
  Suffix + Global Loop-Erasure Splicing Theorems used in Tracks
  `t01`, `t02`, `t04`, `t18`, and `t29`.

  Key theorems proved (pure Lean 4 core, 0 `sorry`, 0 custom axioms):
  1. Explicit FIDE 75-move rule via `Walk.clocks`, `Walk.nonFinalClocks`,
     `Walk.maxNonFinalClock`, and `Walk.maxClock`, proving exact equivalence
     with `ClockBound 149 150 0` (`fide75_iff_explicit`), explicit checkmate
     precedence at ply 150 (`mate_precedence_at_ply_150`), and rejection of
     any non-final clock `≥ 150` (`nonFinal_150_violates_fide75`).
  2. Exact 5-fold repetition characterization via `Walk.maxRep`
     (`fiveFoldOk_iff_maxRep_lt_five`, `nodup_iff_maxRep_eq_one`).
  3. Zero-reset segment decomposition (`Walk.resetSegments`): proves states in
     distinct reset segments are pairwise disjoint (`disjoint_states_across_reset`),
     so global `Nodup` is equivalent to `Nodup` within every zero-reset segment
     (`nodup_iff_all_resetSegments_nodup`).
  4. Strengthened Global Loop Erasure (`eraseAllLoops`): proves strict
     non-increase of EVERY halfmove-clock ceiling (`maxNonFinalClock` and
     `maxClock`, not just `endClock`), preservation of legality/endpoints/mate/
     ply-150 checkmate precedence, strict length reduction whenever any duplicate
     exists (`eraseAllLoops_strictly_shorter_of_dup`), and `Nodup` within every
     zero-reset segment (`maxRep = 1`, unconditionally eliminating 5-fold draws).
  5. Suffix-Only Loop Erasure (`suffixLoopErase p q := p ++ (eraseAllLoops q).1`,
     exact formalization of the `t01`/`t02`/`t04`/`t23`/`t39` Lemma): keeps any
     prefix `p` with `p.maxRep ≤ 3` untouched and erases loops solely in the
     transferred suffix `q`, guaranteeing `maxRep ≤ p.maxRep + 1 ≤ 4 < 5`
     (`≤ 3 < 5` when `p.maxRep ≤ 2`) and full FIDE 75-move + mate-precedence
     soundness (`fide_suffix_loop_erasure_splicing`,
     `fide_suffix_loop_erasure_exactRights_splicing`).
  6. Full Global Splice-Plus-Loop-Erasure Theorem
     (`fide_global_loop_erasure_splicing_complete`): produces an explicit
     `FIDEMateGame` with `Nodup` states, `Nodup` zero-reset segments,
     `maxRep = 1`, `maxNonFinalClock ≤ 149`, `endClock ≤ 150`, and
     `length ≤ altPrefix.length + suf.length`.
  7. Concrete inhabited counterexample witness
     (`verbatim_splice_fivefold_counterexample`) demonstrating why verbatim
     `altPrefix ++ suf'` can trigger automatic 5-fold draw (`repCount = 5`)
     even when `altPrefix.maxRep = 1`, `altClock = origClock`, and the original
     game has `maxRep = 4 < 5`, whereas both suffix and global loop erasure
     succeed cleanly (formalizing the `SA-23` / `SA-39` / `SA-40` discovery).
     Also includes a concrete ply-150 checkmate precedence witness
     (`ply150_mate_precedence_witness`).

  Builds cleanly on `Checkmate.Splicing` without modifying Wave-1/Wave-2 files.
-/

import Checkmate.Splicing

namespace Checkmate

/-!
### Part 1: List Maximum Utilities (Pure Core Lean 4)
-/

/-- Maximum of a list of natural numbers (`0` for the empty list). -/
def listMax : List Nat → Nat
  | [] => 0
  | a :: t => max a (listMax t)

@[simp] theorem listMax_nil : listMax [] = 0 := rfl

@[simp] theorem listMax_cons (a : Nat) (t : List Nat) :
    listMax (a :: t) = max a (listMax t) := rfl

theorem le_listMax_of_mem {l : List Nat} {x : Nat} (hx : x ∈ l) : x ≤ listMax l := by
  induction l with
  | nil => cases hx
  | cons a t ih =>
    simp only [listMax_cons]
    rcases List.mem_cons.mp hx with rfl | hmem
    · exact Nat.le_max_left x (listMax t)
    · exact Nat.le_trans (ih hmem) (Nat.le_max_right a (listMax t))

theorem listMax_le_iff {l : List Nat} {M : Nat} :
    listMax l ≤ M ↔ ∀ x ∈ l, x ≤ M := by
  induction l with
  | nil => simp
  | cons a t ih =>
    simp only [listMax_cons, Nat.max_le, ih]
    constructor
    · rintro ⟨ha, ht⟩ x hx
      rcases List.mem_cons.mp hx with rfl | hmem
      · exact ha
      · exact ht x hmem
    · intro h
      exact ⟨h a (List.mem_cons_self ..), fun x hx => h x (List.mem_cons_of_mem a hx)⟩

theorem listMax_append (l₁ l₂ : List Nat) :
    listMax (l₁ ++ l₂) = max (listMax l₁) (listMax l₂) := by
  induction l₁ with
  | nil => simp
  | cons a t ih =>
    simp only [List.cons_append, listMax_cons, ih, Nat.max_assoc]

namespace ChessRules

variable (R : ChessRules)

namespace Walk

variable {R}

/-!
### Part 2: Explicit Halfmove-Clock Traces & Checkmate Precedence at Ply 150
-/

/-- Full trace of halfmove clocks along a walk starting from initial clock `c₀`
    (always nonempty: starts with `c₀`, ends with `w.endClock c₀`). -/
def clocks (c₀ : Nat) : {s₁ s₂ : R.State} → R.Walk s₁ s₂ → List Nat
  | _, _, nil _ => [c₀]
  | _, _, cons m _ rest => c₀ :: rest.clocks (R.stepClock m c₀)

/-- Trace of halfmove clocks at all NON-FINAL states along a walk starting from `c₀`.
    Under FIDE Article 9.6.2 (75-move rule with checkmate precedence), automatic
    75-move adjudication triggers iff any non-final state reaches `150` (or the
    final non-mating state reaches `150`); checkmate on ply `150` takes precedence. -/
def nonFinalClocks (c₀ : Nat) : {s₁ s₂ : R.State} → R.Walk s₁ s₂ → List Nat
  | _, _, nil _ => []
  | _, _, cons m _ rest => c₀ :: rest.nonFinalClocks (R.stepClock m c₀)

/-- Maximum halfmove clock across all non-final states of a walk. -/
def maxNonFinalClock (c₀ : Nat) {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) : Nat :=
  listMax (w.nonFinalClocks c₀)

/-- Maximum halfmove clock across ALL states (including the final state) of a walk. -/
def maxClock (c₀ : Nat) {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) : Nat :=
  listMax (w.clocks c₀)

theorem clocks_eq_nonFinalClocks_append_endClock {s₁ s₂ : R.State}
    (c₀ : Nat) (w : R.Walk s₁ s₂) :
    w.clocks c₀ = w.nonFinalClocks c₀ ++ [w.endClock c₀] := by
  induction w generalizing c₀ with
  | nil _ => rfl
  | cons m _ rest ih =>
    simp only [clocks, nonFinalClocks, endClock, List.cons_append, ih]

theorem maxClock_eq_max_nonFinal_end {s₁ s₂ : R.State} (c₀ : Nat) (w : R.Walk s₁ s₂) :
    w.maxClock c₀ = max (w.maxNonFinalClock c₀) (w.endClock c₀) := by
  unfold maxClock maxNonFinalClock
  rw [clocks_eq_nonFinalClocks_append_endClock, listMax_append]
  simp [listMax]

theorem nonFinalClocks_append {s₁ s₂ s₃ : R.State}
    (c₀ : Nat) (w₁ : R.Walk s₁ s₂) (w₂ : R.Walk s₂ s₃) :
    (w₁.append w₂).nonFinalClocks c₀ =
      w₁.nonFinalClocks c₀ ++ w₂.nonFinalClocks (w₁.endClock c₀) := by
  induction w₁ generalizing c₀ with
  | nil _ => rfl
  | cons m _ rest ih =>
    simp only [append, nonFinalClocks, endClock, List.cons_append, ih]

theorem maxNonFinalClock_append {s₁ s₂ s₃ : R.State}
    (c₀ : Nat) (w₁ : R.Walk s₁ s₂) (w₂ : R.Walk s₂ s₃) :
    (w₁.append w₂).maxNonFinalClock c₀ =
      max (w₁.maxNonFinalClock c₀) (w₂.maxNonFinalClock (w₁.endClock c₀)) := by
  unfold maxNonFinalClock
  rw [nonFinalClocks_append, listMax_append]

theorem maxNonFinalClock_mono {s₁ s₂ : R.State} {c₁ c₂ : Nat}
    (h : c₁ ≤ c₂) (w : R.Walk s₁ s₂) :
    w.maxNonFinalClock c₁ ≤ w.maxNonFinalClock c₂ := by
  induction w generalizing c₁ c₂ with
  | nil _ => exact Nat.le_refl 0
  | cons m _ rest ih =>
    unfold maxNonFinalClock nonFinalClocks
    simp only [listMax_cons]
    have hrest := ih (R.stepClock_mono (m := m) h)
    unfold maxNonFinalClock at hrest
    omega

theorem maxClock_mono {s₁ s₂ : R.State} {c₁ c₂ : Nat}
    (h : c₁ ≤ c₂) (w : R.Walk s₁ s₂) :
    w.maxClock c₁ ≤ w.maxClock c₂ := by
  rw [maxClock_eq_max_nonFinal_end, maxClock_eq_max_nonFinal_end]
  have h1 := maxNonFinalClock_mono h w
  have h2 := w.endClock_mono h
  omega

theorem maxNonFinalClock_mirror {s₁ s₂ : R.State} (c₀ : Nat) (w : R.Walk s₁ s₂) :
    w.mirror.maxNonFinalClock c₀ = w.maxNonFinalClock c₀ := by
  unfold maxNonFinalClock
  suffices h : w.mirror.nonFinalClocks c₀ = w.nonFinalClocks c₀ by rw [h]
  induction w generalizing c₀ with
  | nil _ => rfl
  | cons m _ rest ih =>
    simp only [mirror, nonFinalClocks, R.stepClock_mirror, ih]

@[simp] theorem castStart_maxNonFinalClock {s₁ s₁' s₂ : R.State}
    (h : s₁ = s₁') (c₀ : Nat) (w : R.Walk s₁ s₂) :
    (w.castStart h).maxNonFinalClock c₀ = w.maxNonFinalClock c₀ := by
  cases h; rfl

@[simp] theorem castStart_endClock_fide {s₁ s₁' s₂ : R.State}
    (h : s₁ = s₁') (c₀ : Nat) (w : R.Walk s₁ s₂) :
    (w.castStart h).endClock c₀ = w.endClock c₀ := by
  cases h; rfl

@[simp] theorem castStart_length {s₁ s₁' s₂ : R.State}
    (h : s₁ = s₁') (w : R.Walk s₁ s₂) :
    (w.castStart h).length = w.length := by
  cases h; rfl

@[simp] theorem castStart_states {s₁ s₁' s₂ : R.State}
    (h : s₁ = s₁') (w : R.Walk s₁ s₂) :
    (w.castStart h).states = w.states := by
  cases h; rfl

@[simp] theorem length_mirror {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.mirror.length = w.length := by
  induction w with
  | nil _ => rfl
  | cons _ _ _ ih => simp [mirror, length, ih]

/-- Exact characterization of `ClockBound M₁ M₂ c₀ w` in terms of every non-final
    halfmove clock and the terminal halfmove clock. -/
theorem clockBound_iff_clocks {M₁ M₂ c₀ : Nat} {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    ClockBound M₁ M₂ c₀ w ↔
      (∀ c ∈ w.nonFinalClocks c₀, c ≤ M₁) ∧ w.endClock c₀ ≤ M₂ := by
  induction w generalizing c₀ with
  | nil _ =>
    simp [ClockBound, nonFinalClocks, endClock]
  | cons m _ rest ih =>
    simp only [ClockBound, nonFinalClocks, endClock, ih]
    constructor
    · rintro ⟨hc₀, hrest, hend⟩
      refine ⟨?_, hend⟩
      intro c hc
      rcases List.mem_cons.mp hc with rfl | hmem
      · exact hc₀
      · exact hrest c hmem
    · rintro ⟨hall, hend⟩
      exact ⟨hall c₀ (List.mem_cons_self ..),
             fun c hc => hall c (List.mem_cons_of_mem c₀ hc), hend⟩

/-- Exact characterization of `ClockBound M₁ M₂ c₀ w` via `maxNonFinalClock` and `endClock`. -/
theorem clockBound_iff_maxNonFinal_and_end {M₁ M₂ c₀ : Nat} {s₁ s₂ : R.State}
    (w : R.Walk s₁ s₂) :
    ClockBound M₁ M₂ c₀ w ↔ w.maxNonFinalClock c₀ ≤ M₁ ∧ w.endClock c₀ ≤ M₂ := by
  rw [clockBound_iff_clocks, maxNonFinalClock, listMax_le_iff]

/-- Exact FIDE 75-move rule with checkmate precedence on ply 150:
    every non-final state has halfmove clock `≤ 149`, and the mating terminal
    state has halfmove clock `≤ 150`. -/
theorem fide75_iff_explicit {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    ClockBound 149 150 0 w ↔ w.maxNonFinalClock 0 ≤ 149 ∧ w.endClock 0 ≤ 150 :=
  clockBound_iff_maxNonFinal_and_end w

/-- Explicit Checkmate Precedence at Ply 150:
    a legal mating walk whose non-final halfmove clocks are all `≤ 149` and whose
    mating move lands on exact halfmove clock `150` (with `< 5` repetitions)
    IS a valid ordinary `FIDEMateGame`. -/
def mate_precedence_at_ply_150 {starter : Color} {s_end : R.State}
    (w : R.Walk (R.startFor starter) s_end)
    (hmate : R.isMate s_end)
    (hnonfinal : w.maxNonFinalClock 0 ≤ 149)
    (hply150 : w.endClock 0 = 150)
    (hrep : w.FiveFoldOk) :
    R.FIDEMateGame starter s_end where
  walk := w
  isMate_end := hmate
  seventyFive := (fide75_iff_explicit w).mpr ⟨hnonfinal, by omega⟩
  fiveFold := hrep

/-- Conversely, reaching halfmove clock `150` (or higher) at ANY non-final state
    triggers automatic FIDE 75-move draw and violates `ClockBound 149 150 0`. -/
theorem nonFinal_150_violates_fide75 {s₁ s₂ : R.State} (w : R.Walk s₁ s₂)
    {c : Nat} (hc_mem : c ∈ w.nonFinalClocks 0) (hc_ge : 150 ≤ c) :
    ¬ ClockBound 149 150 0 w := by
  intro hcb
  have ⟨hnonfinal, _⟩ := (clockBound_iff_clocks w).mp hcb
  have hle := hnonfinal c hc_mem
  omega

/-!
### Part 3: Maximum Repetition Multiplicity (`Walk.maxRep`) & Five-Fold Rule
-/

/-- Maximum number of occurrences of any full state `(placement, turn, rights, ep)`
    along a walk `w`. -/
def maxRep {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) : Nat :=
  listMax (w.states.map w.repCount)

theorem repCount_le_maxRep {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) (x : R.State) :
    w.repCount x ≤ w.maxRep := by
  by_cases hx : x ∈ w.states
  · exact le_listMax_of_mem (List.mem_map.mpr ⟨x, hx, rfl⟩)
  · have hzero : w.repCount x = 0 := List.count_eq_zero.mpr hx
    omega

theorem maxRep_le_iff {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) (k : Nat) :
    w.maxRep ≤ k ↔ ∀ x : R.State, w.repCount x ≤ k := by
  constructor
  · intro h x
    exact Nat.le_trans (w.repCount_le_maxRep x) h
  · intro h
    unfold maxRep
    rw [listMax_le_iff]
    intro n hn
    rcases List.mem_map.mp hn with ⟨x, _, rfl⟩
    exact h x

/-- Every walk visits at least its starting state once, so `1 ≤ w.maxRep`. -/
theorem maxRep_pos {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) : 1 ≤ w.maxRep := by
  have hmem : s₁ ∈ w.states := w.states_head_mem
  have hpos : 0 < w.repCount s₁ := List.count_pos_iff.mpr hmem
  have hle := w.repCount_le_maxRep s₁
  omega

/-- Exact equivalence: `FiveFoldOk` iff `w.maxRep < 5`. -/
theorem fiveFoldOk_iff_maxRep_lt_five {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.FiveFoldOk ↔ w.maxRep < 5 := by
  unfold FiveFoldOk
  constructor
  · intro h
    have hle : w.maxRep ≤ 4 := (w.maxRep_le_iff 4).mpr (fun x => by have := h x; omega)
    omega
  · intro h x
    have hle := w.repCount_le_maxRep x
    omega

/-- Exact equivalence: duplicate-free state trace iff `maxRep ≤ 1` iff `maxRep = 1`. -/
theorem nodup_iff_maxRep_le_one {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.states.Nodup ↔ w.maxRep ≤ 1 := by
  rw [maxRep_le_iff]
  constructor
  · intro hnd x
    exact count_le_one_of_nodup hnd x
  · intro hle
    suffices gen : ∀ (l : List R.State), (∀ x, l.count x ≤ 1) → l.Nodup by
      exact gen w.states hle
    intro l
    induction l with
    | nil => intro _; exact List.nodup_nil
    | cons a t ih =>
      intro hcnt
      refine List.nodup_cons.mpr ⟨?_, ih ?_⟩
      · intro ha_mem
        have hpos : 0 < t.count a := List.count_pos_iff.mpr ha_mem
        have ha1 := hcnt a
        rw [List.count_cons] at ha1
        simp only [beq_self_eq_true, ↓reduceIte] at ha1
        omega
      · intro x
        have hx := hcnt x
        rw [List.count_cons] at hx
        cases (a == x) <;> simp at hx <;> omega

theorem nodup_iff_maxRep_eq_one {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.states.Nodup ↔ w.maxRep = 1 := by
  have hpos := w.maxRep_pos
  rw [nodup_iff_maxRep_le_one]
  omega

theorem maxRep_mirror {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.mirror.maxRep = w.maxRep := by
  apply Nat.le_antisymm
  · rw [maxRep_le_iff]
    intro x
    have h1 := w.repCount_mirror (R.mirrorState x)
    rw [R.mirrorState_invol] at h1
    rw [h1]
    exact w.repCount_le_maxRep (R.mirrorState x)
  · rw [maxRep_le_iff]
    intro x
    rw [← w.repCount_mirror x]
    exact w.mirror.repCount_le_maxRep (R.mirrorState x)

@[simp] theorem castStart_maxRep {s₁ s₁' s₂ : R.State}
    (h : s₁ = s₁') (w : R.Walk s₁ s₂) :
    (w.castStart h).maxRep = w.maxRep := by
  cases h; rfl

/-!
### Part 4: Zero-Reset Segment Decomposition & Cross-Reset Disjointness
-/

/-- Partition of a walk's visited state trace into maximal zero-reset (all-quiet)
    segments separated by reset moves (`R.isReset m = true`, i.e., pawn moves
    and captures). Always nonempty; flattening recovers `w.states` verbatim. -/
def resetSegments : {s₁ s₂ : R.State} → R.Walk s₁ s₂ → List (List R.State)
  | _, _, nil s => [[s]]
  | _, _, cons (s := s) m _ rest =>
    if R.isReset m then
      [s] :: rest.resetSegments
    else
      match rest.resetSegments with
      | [] => [[s]]
      | seg :: segs => (s :: seg) :: segs

theorem resetSegments_ne_nil {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.resetSegments ≠ [] := by
  cases w with
  | nil _ => simp [resetSegments]
  | cons m _ rest =>
    unfold resetSegments
    cases R.isReset m with
    | true => simp
    | false =>
      simp only [Bool.false_eq_true, ↓reduceIte]
      cases rest.resetSegments <;> simp

theorem flatten_resetSegments {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.resetSegments.flatten = w.states := by
  induction w with
  | nil _ => rfl
  | cons m _ rest ih =>
    unfold resetSegments
    cases hres : R.isReset m with
    | true =>
      simp [states, ih]
    | false =>
      simp only [Bool.false_eq_true, ↓reduceIte]
      cases hseg : rest.resetSegments with
      | nil => exact absurd hseg rest.resetSegments_ne_nil
      | cons seg segs =>
        rw [hseg] at ih
        simp [states] at ih ⊢
        exact ih

/-- Every state in `w.states` has `progress` between `progress s₁` and `progress s₂`. -/
theorem progress_bounds_of_mem_states {s₁ s₂ : R.State} (w : R.Walk s₁ s₂)
    {x : R.State} (hx : x ∈ w.states) :
    R.progress s₁ ≤ R.progress x ∧ R.progress x ≤ R.progress s₂ := by
  induction w with
  | nil s =>
    have hEq : x = s := by simpa [states] using hx
    subst hEq
    exact ⟨Nat.le_refl _, Nat.le_refl _⟩
  | cons m h rest ih =>
    rcases List.mem_cons.mp hx with rfl | hmem
    · exact ⟨Nat.le_refl _, Nat.le_trans (R.progress_nondec h) rest.progress_le_along⟩
    · have ⟨h1, h2⟩ := ih hmem
      exact ⟨Nat.le_trans (R.progress_nondec h) h1, h2⟩

/-- **Cross-Reset Disjointness Theorem:**
    Across any reset move `m` (`R.isReset m = true`), no state visited before `m`
    can EVER occur again after `m` (because `progress` strictly increases on `m`). -/
theorem disjoint_states_across_reset {s₀ s₁ s₂ s₃ : R.State}
    (w₁ : R.Walk s₀ s₁) (m : R.Move) (hstep : R.LegalStep s₁ m s₂)
    (w₂ : R.Walk s₂ s₃) (hres : R.isReset m = true)
    {x : R.State} (hx₁ : x ∈ w₁.states) :
    x ∉ w₂.states := by
  intro hx₂
  have ⟨_, hle₁⟩ := w₁.progress_bounds_of_mem_states hx₁
  have ⟨hle₂, _⟩ := w₂.progress_bounds_of_mem_states hx₂
  have hlt := R.progress_reset_lt hstep hres
  omega

/-- Every zero-reset segment in `w.resetSegments` is nonempty. -/
theorem resetSegments_all_nonempty {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    ∀ seg ∈ w.resetSegments, seg ≠ [] := by
  induction w with
  | nil _ =>
    intro seg hseg
    simp only [resetSegments, List.mem_singleton] at hseg
    subst hseg; simp
  | cons m _ rest ih =>
    unfold resetSegments
    cases R.isReset m with
    | true =>
      simp only [↓reduceIte]
      intro seg hseg
      rcases List.mem_cons.mp hseg with rfl | hmem
      · simp
      · exact ih seg hmem
    | false =>
      simp only [Bool.false_eq_true, ↓reduceIte]
      cases hseg : rest.resetSegments with
      | nil => exact absurd hseg rest.resetSegments_ne_nil
      | cons seg₀ segs =>
        intro seg hmem
        rcases List.mem_cons.mp hmem with rfl | htail
        · simp
        · exact ih seg (by rw [hseg]; exact List.mem_cons_of_mem _ htail)

/-- Stronger, exact invariant for `resetSegments`:
    for every walk `w`, every element of the first segment `seg` is disjoint from
    every element of `segs.flatten` (all later zero-reset segments), AND every
    later segment has strictly greater `progress` than every element of `seg`. -/
private theorem resetSegments_head_lt_tail {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    ∃ p_max : Nat,
      match w.resetSegments with
      | [] => True
      | seg :: segs =>
        (∀ x ∈ seg, R.progress x ≤ p_max) ∧
        (∀ y ∈ segs.flatten, p_max < R.progress y) ∧
        (p_max ≤ R.progress s₂) := by
  induction w with
  | nil s =>
    refine ⟨R.progress s, ?_⟩
    simp only [resetSegments, List.flatten_nil]
    refine ⟨?_, ?_, Nat.le_refl _⟩
    · intro x hx
      have hEq : x = s := by simpa using hx
      subst hEq; exact Nat.le_refl _
    · intro y hy; cases hy
  | cons m h rest ih =>
    rename_i s s₁' s₂'
    unfold resetSegments
    cases hres : R.isReset m with
    | true =>
      simp only [↓reduceIte]
      refine ⟨R.progress s, ?_, ?_, Nat.le_trans (R.progress_nondec h) rest.progress_le_along⟩
      · intro x hx
        have hEq : x = s := by simpa using hx
        subst hEq; exact Nat.le_refl _
      · intro y hy
        rw [flatten_resetSegments] at hy
        have ⟨h1, _⟩ := rest.progress_bounds_of_mem_states hy
        have hlt := R.progress_reset_lt h hres
        omega
    | false =>
      simp only [Bool.false_eq_true, ↓reduceIte]
      rcases ih with ⟨p_max, hih⟩
      cases hseg : rest.resetSegments with
      | nil => exact absurd hseg rest.resetSegments_ne_nil
      | cons seg segs =>
        rw [hseg] at hih
        rcases hih with ⟨hseg_le, hsegs_gt, hp_le⟩
        have hseg_ne : seg ≠ [] :=
          rest.resetSegments_all_nonempty seg (by rw [hseg]; exact List.mem_cons_self ..)
        have hhead_mem : s₁' ∈ seg := by
          have hflat := rest.flatten_resetSegments
          rw [hseg, List.flatten_cons] at hflat
          cases seg with
          | nil => exact absurd rfl hseg_ne
          | cons a t =>
            cases rest with
            | nil _ =>
              simp only [states, List.cons_append, List.cons.injEq] at hflat
              rw [hflat.1]; exact List.mem_cons_self ..
            | cons _ _ _ =>
              simp only [states, List.cons_append, List.cons.injEq] at hflat
              rw [hflat.1]; exact List.mem_cons_self ..
        have hs_le_pmax : R.progress s ≤ p_max :=
          Nat.le_trans (R.progress_nondec h) (hseg_le s₁' hhead_mem)
        refine ⟨p_max, ?_, hsegs_gt, hp_le⟩
        intro x hx
        rcases List.mem_cons.mp hx with rfl | hmem
        · exact hs_le_pmax
        · exact hseg_le x hmem

/-- Exact Nodup-vs-Segments Equivalence:
    a walk has duplicate-free full states globally IF AND ONLY IF every
    zero-reset segment is duplicate-free! (Because distinct reset segments
    can NEVER share a state due to strict monotonicity of `progress` across
    every reset move.) -/
theorem nodup_iff_all_resetSegments_nodup {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.states.Nodup ↔ ∀ seg ∈ w.resetSegments, seg.Nodup := by
  constructor
  · intro hnd
    rw [← w.flatten_resetSegments] at hnd
    suffices gen : ∀ (L : List (List R.State)), L.flatten.Nodup → ∀ seg ∈ L, seg.Nodup by
      exact gen w.resetSegments hnd
    intro L
    induction L with
    | nil => intro _ seg h; cases h
    | cons a t ih =>
      intro hflat seg hmem
      simp only [List.flatten_cons] at hflat
      have hparts := List.nodup_append.mp hflat
      rcases List.mem_cons.mp hmem with rfl | htail
      · exact hparts.1
      · exact ih hparts.2.1 seg htail
  · intro hall
    induction w with
    | nil s => simp [states]
    | cons m h rest ih =>
      rename_i s s₁' s₂'
      unfold resetSegments at hall
      cases hres : R.isReset m with
      | true =>
        simp only [hres, ↓reduceIte] at hall
        have hrest_nd : rest.states.Nodup :=
          ih (fun seg hseg => hall seg (List.mem_cons_of_mem _ hseg))
        refine List.nodup_cons.mpr ⟨?_, hrest_nd⟩
        intro hmem
        have ⟨h1, _⟩ := rest.progress_bounds_of_mem_states hmem
        have hlt := R.progress_reset_lt h hres
        omega
      | false =>
        simp only [hres, Bool.false_eq_true, ↓reduceIte] at hall
        cases hseg : rest.resetSegments with
        | nil => exact absurd hseg rest.resetSegments_ne_nil
        | cons seg segs =>
          rw [hseg] at hall
          have hhead_nd : (s :: seg).Nodup := hall (s :: seg) (List.mem_cons_self ..)
          have ⟨hs_not_seg, hseg_nd⟩ := List.nodup_cons.mp hhead_nd
          have hrest_nd : rest.states.Nodup := by
            apply ih
            intro seg' hseg'
            rw [hseg] at hseg'
            rcases List.mem_cons.mp hseg' with rfl | htail
            · exact hseg_nd
            · exact hall seg' (List.mem_cons_of_mem _ htail)
          refine List.nodup_cons.mpr ⟨?_, hrest_nd⟩
          intro hmem
          rw [← rest.flatten_resetSegments, hseg, List.flatten_cons] at hmem
          rcases List.mem_append.mp hmem with hin_seg | hin_segs
          · exact hs_not_seg hin_seg
          · rcases rest.resetSegments_head_lt_tail with ⟨p_max, haux⟩
            rw [hseg] at haux
            rcases haux with ⟨hseg_le, hsegs_gt, _⟩
            have hseg_ne : seg ≠ [] :=
              rest.resetSegments_all_nonempty seg (by rw [hseg]; exact List.mem_cons_self ..)
            have hs₁_in_seg : s₁' ∈ seg := by
              have hflat := rest.flatten_resetSegments
              rw [hseg, List.flatten_cons] at hflat
              cases seg with
              | nil => exact absurd rfl hseg_ne
              | cons a t =>
                cases rest with
                | nil _ =>
                  simp only [states, List.cons_append, List.cons.injEq] at hflat
                  rw [hflat.1]; exact List.mem_cons_self ..
                | cons _ _ _ =>
                  simp only [states, List.cons_append, List.cons.injEq] at hflat
                  rw [hflat.1]; exact List.mem_cons_self ..
            have hs_le : R.progress s ≤ p_max :=
              Nat.le_trans (R.progress_nondec h) (hseg_le s₁' hs₁_in_seg)
            have hs_gt : p_max < R.progress s := hsegs_gt s hin_segs
            omega

/-!
### Part 5: Strengthened Properties of `eraseAllLoops`
(Pointwise Clock-Maximum Non-Increase, Strict Shortening on Loops, Segment `Nodup`)
-/

theorem maxNonFinalClock_le_cons {s s₁ s₂ : R.State} (m : R.Move)
    (h : R.LegalStep s m s₁) (rest : R.Walk s₁ s₂) (c₀ : Nat) :
    rest.maxNonFinalClock (R.stepClock m c₀) ≤ (cons m h rest).maxNonFinalClock c₀ :=
  Nat.le_max_right c₀ _

/-- Helper: `splitAtMem` preserves `maxNonFinalClock` bound (`w₂`'s non-final clocks
    are a suffix of `w`'s non-final clocks). -/
theorem splitAtMem_maxNonFinalClock_le {s₁ s₂ : R.State} (w : R.Walk s₁ s₂)
    (u : R.State) (hu : u ∈ w.states) (c₀ : Nat) :
    let sp := splitAtMem w u hu
    sp.2.1.maxNonFinalClock (sp.1.endClock c₀) ≤ w.maxNonFinalClock c₀ := by
  induction w generalizing c₀ with
  | nil s =>
    have hEq : u = s := by simpa [states] using hu
    subst hEq
    simp [splitAtMem, maxNonFinalClock, nonFinalClocks]
  | cons m h rest ih =>
    rename_i s s₁' s₂'
    by_cases hEq : u = s
    · subst hEq
      dsimp only [splitAtMem]
      rw [dite_eq_left rfl]
      exact Nat.le_refl _
    · have hu' : u ∈ rest.states := by
        rcases List.mem_cons.mp hu with h1 | h2
        · exact absurd h1 hEq
        · exact h2
      have hih := ih hu' (R.stepClock m c₀)
      dsimp only [splitAtMem]
      rw [dite_eq_right hEq]
      exact Nat.le_trans hih (maxNonFinalClock_le_cons m h rest c₀)

/-- **Global Loop-Erasure Clock-Maximum Non-Increase Theorem:**
    `eraseAllLoops w` NEVER increases the maximum non-final halfmove clock
    starting from ANY initial clock `c₀` (hence NEVER raises any halfmove clock
    ceiling along the walk). -/
theorem eraseAllLoops_maxNonFinalClock_le {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) (c₀ : Nat) :
    (eraseAllLoops w).1.maxNonFinalClock c₀ ≤ w.maxNonFinalClock c₀ := by
  induction w generalizing c₀ with
  | nil _ => exact Nat.le_refl 0
  | cons m h rest ih =>
    rename_i s s₁' s₂'
    by_cases hmem : s ∈ (eraseAllLoops rest).1.states
    · simp only [eraseAllLoops, hmem, ↓reduceDIte]
      let rest' := (eraseAllLoops rest).1
      let sp := splitAtMem rest' s hmem
      let cyc : R.Walk s s := cons m h sp.1
      have hcyc_ge : c₀ ≤ cyc.endClock c₀ := by
        rw [cycle_endClock]; omega
      have h1 : sp.2.1.maxNonFinalClock c₀ ≤ sp.2.1.maxNonFinalClock (cyc.endClock c₀) :=
        maxNonFinalClock_mono hcyc_ge sp.2.1
      have h2 : sp.2.1.maxNonFinalClock (sp.1.endClock (R.stepClock m c₀)) ≤
                rest'.maxNonFinalClock (R.stepClock m c₀) :=
        splitAtMem_maxNonFinalClock_le rest' s hmem (R.stepClock m c₀)
      have h3 : rest'.maxNonFinalClock (R.stepClock m c₀) ≤
                rest.maxNonFinalClock (R.stepClock m c₀) :=
        ih (R.stepClock m c₀)
      have h4 : rest.maxNonFinalClock (R.stepClock m c₀) ≤
                (cons m h rest).maxNonFinalClock c₀ :=
        maxNonFinalClock_le_cons m h rest c₀
      exact Nat.le_trans h1 (Nat.le_trans h2 (Nat.le_trans h3 h4))
    · simp only [eraseAllLoops, hmem, ↓reduceDIte]
      unfold maxNonFinalClock nonFinalClocks
      simp only [listMax_cons]
      have hih := ih (R.stepClock m c₀)
      unfold maxNonFinalClock at hih
      omega

/-- `eraseAllLoops w` NEVER increases the overall maximum halfmove clock (`maxClock`). -/
theorem eraseAllLoops_maxClock_le {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) (c₀ : Nat) :
    (eraseAllLoops w).1.maxClock c₀ ≤ w.maxClock c₀ := by
  rw [maxClock_eq_max_nonFinal_end, maxClock_eq_max_nonFinal_end]
  have h1 := eraseAllLoops_maxNonFinalClock_le w c₀
  have h2 := (eraseAllLoops w).2.2.2.1 c₀
  omega

/-- `eraseAllLoops w` produces `maxRep = 1` (hence `≤ 1 < 5`, unconditionally
    eliminating ALL 5-fold repetition draws) AND duplicate-free zero-reset segments. -/
theorem eraseAllLoops_maxRep_and_segments {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    let w' := (eraseAllLoops w).1
    w'.maxRep = 1 ∧
    w'.FiveFoldOk ∧
    (∀ seg ∈ w'.resetSegments, seg.Nodup) := by
  intro w'
  have hnd : w'.states.Nodup := (eraseAllLoops w).2.1
  refine ⟨(nodup_iff_maxRep_eq_one w').mp hnd,
          fiveFoldOk_of_nodup hnd,
          (nodup_iff_all_resetSegments_nodup w').mp hnd⟩

/-- If `w` contains ANY repeated full state (`¬ w.states.Nodup`), then `eraseAllLoops w`
    is STRICTLY shorter than `w`. -/
theorem eraseAllLoops_strictly_shorter_of_dup {s₁ s₂ : R.State} (w : R.Walk s₁ s₂)
    (hdup : ¬ w.states.Nodup) :
    (eraseAllLoops w).1.length < w.length := by
  induction w with
  | nil s =>
    exact absurd (by simp [states]) hdup
  | cons m h rest ih =>
    rename_i s s₁' s₂'
    by_cases hmem : s ∈ (eraseAllLoops rest).1.states
    · simp only [eraseAllLoops, hmem, ↓reduceDIte]
      have hlen_sp := ((eraseAllLoops rest).1.splitAtMem s hmem).2.2.1
      have hlen_rest' : (eraseAllLoops rest).1.length ≤ rest.length := (eraseAllLoops rest).2.2.1
      change ((eraseAllLoops rest).1.splitAtMem s hmem).2.1.length < rest.length + 1
      omega
    · simp only [eraseAllLoops, hmem, ↓reduceDIte]
      have hrest_dup : ¬ rest.states.Nodup := by
        intro hrest_nd
        by_cases hmem_s : s ∈ rest.states
        · have hsame : ∀ {a b : R.State} (v : R.Walk a b),
              v.states.Nodup → (eraseAllLoops v).1.states = v.states := by
            intro a b v
            induction v with
            | nil _ => intro _; rfl
            | cons m₀ h₀ r₀ ihr =>
              rename_i s₀ _ _
              intro hnd_v
              have ⟨hs₀, hr₀⟩ := List.nodup_cons.mp hnd_v
              have hreq := ihr hr₀
              have hnot : s₀ ∉ (eraseAllLoops r₀).1.states := by rw [hreq]; exact hs₀
              dsimp only [eraseAllLoops]
              rw [dite_eq_right hnot]
              simp only [states, hreq]
          rw [hsame rest hrest_nd] at hmem
          exact hmem hmem_s
        · exact hdup (List.nodup_cons.mpr ⟨hmem_s, hrest_nd⟩)
      have hlt := ih hrest_dup
      simp only [length]
      omega

/-- Master bundling theorem for `eraseAllLoops` on a single mating walk:
    transforms ANY FIDE 75-move-valid mating walk (even with arbitrary repetitions!)
    into an ordinary `FIDEMateGame` with identical endpoints, `Nodup` states,
    `Nodup` zero-reset segments, `maxRep = 1`, non-increasing length, and
    non-increasing `maxNonFinalClock` / `endClock` / `maxClock`. -/
theorem eraseAllLoops_fide_mate_game {starter : Color} {s_end : R.State}
    (w : R.Walk (R.startFor starter) s_end)
    (hmate : R.isMate s_end)
    (h75 : ClockBound 149 150 0 w) :
    ∃ G : R.FIDEMateGame starter s_end,
      G.walk.states.Nodup ∧
      (∀ seg ∈ G.walk.resetSegments, seg.Nodup) ∧
      G.walk.maxRep = 1 ∧
      G.walk.length ≤ w.length ∧
      G.walk.maxNonFinalClock 0 ≤ w.maxNonFinalClock 0 ∧
      G.walk.endClock 0 ≤ w.endClock 0 ∧
      G.walk.maxClock 0 ≤ w.maxClock 0 := by
  let er := eraseAllLoops w
  let G : R.FIDEMateGame starter s_end :=
    { walk := er.1
      isMate_end := hmate
      seventyFive := er.2.2.2.2 149 150 0 h75
      fiveFold := fiveFoldOk_of_nodup er.2.1 }
  have ⟨hmax1, _, hsegs⟩ := eraseAllLoops_maxRep_and_segments w
  exact ⟨G, er.2.1, hsegs, hmax1, er.2.2.1,
         eraseAllLoops_maxNonFinalClock_le w 0,
         er.2.2.2.1 0,
         eraseAllLoops_maxClock_le w 0⟩

/-!
### Part 6: Suffix-Only Loop Erasure (`t01`/`t02`/`t04`/`t23`/`t39` Lemma)
-/

/-- **Suffix-Only Loop Erasure (`G_alt + loop_erase(S)`):**
    Keeps the prefix `p` completely untouched and erases all cycles inside the
    suffix `q` (anchored at the join state `s`). -/
def suffixLoopErase {s₀ s s_end : R.State}
    (p : R.Walk s₀ s) (q : R.Walk s s_end) : R.Walk s₀ s_end :=
  p.append (eraseAllLoops q).1

/-- Exact properties of `suffixLoopErase p q`:
    1. `length ≤ p.length + q.length`
    2. `endClock c₀ ≤ (p ++ q).endClock c₀`
    3. `maxNonFinalClock c₀ ≤ (p ++ q).maxNonFinalClock c₀`
    4. Preserves ANY `ClockBound M₁ M₂ c₀` (including FIDE 75-move + ply-150 mate precedence!)
    5. Pointwise `repCount x ≤ p.repCount x + 1` and **`maxRep ≤ p.maxRep + 1`**!
    6. Every zero-reset segment inside the erased suffix is duplicate-free (`Nodup`). -/
theorem suffixLoopErase_properties {s₀ s s_end : R.State}
    (p : R.Walk s₀ s) (q : R.Walk s s_end) (c₀ : Nat) :
    let w := suffixLoopErase p q
    w.length ≤ (p.append q).length ∧
    w.endClock c₀ ≤ (p.append q).endClock c₀ ∧
    w.maxNonFinalClock c₀ ≤ (p.append q).maxNonFinalClock c₀ ∧
    (∀ M₁ M₂, ClockBound M₁ M₂ c₀ (p.append q) → ClockBound M₁ M₂ c₀ w) ∧
    (∀ x, w.repCount x ≤ p.repCount x + 1) ∧
    w.maxRep ≤ p.maxRep + 1 := by
  intro w
  have hnd_q' : (eraseAllLoops q).1.states.Nodup := (eraseAllLoops q).2.1
  have hlen_q' : (eraseAllLoops q).1.length ≤ q.length := (eraseAllLoops q).2.2.1
  have hclk_q' : ∀ c, (eraseAllLoops q).1.endClock c ≤ q.endClock c := (eraseAllLoops q).2.2.2.1
  have hcb_q' : ∀ M₁ M₂ c, ClockBound M₁ M₂ c q → ClockBound M₁ M₂ c (eraseAllLoops q).1 :=
    (eraseAllLoops q).2.2.2.2
  have hrep_le : ∀ x, w.repCount x ≤ p.repCount x + 1 := by
    intro x
    unfold w suffixLoopErase repCount
    rw [states_append, List.count_append]
    have htail : (eraseAllLoops q).1.states.tail.count x ≤ 1 := by
      cases hqst : (eraseAllLoops q).1.states with
      | nil => simp
      | cons a t =>
        rw [hqst] at hnd_q'
        exact count_le_one_of_nodup (List.nodup_cons.mp hnd_q').2 x
    omega
  refine ⟨?_, ?_, ?_, ?_, hrep_le, ?_⟩
  · simp only [w, suffixLoopErase, append_length]
    omega
  · simp only [w, suffixLoopErase, append_endClock]
    exact hclk_q' (p.endClock c₀)
  · simp only [w, suffixLoopErase, maxNonFinalClock_append]
    have hmnf := eraseAllLoops_maxNonFinalClock_le q (p.endClock c₀)
    omega
  · intro M₁ M₂ hcb
    have hq_cb := clockBound_split_right hcb
    exact clockBound_replace_tail hcb (hcb_q' M₁ M₂ (p.endClock c₀) hq_cb)
  · rw [maxRep_le_iff]
    intro x
    have h1 := hrep_le x
    have h2 := p.repCount_le_maxRep x
    omega

/-- In particular, whenever `p.maxRep ≤ 3` (which holds for all `t02`/`t04`
    certificates with `max_rep ≤ 2`, yielding `≤ 3 < 5`, and even for `max_rep = 3`,
    yielding `≤ 4 < 5`), `suffixLoopErase p q` is unconditionally `FiveFoldOk`! -/
theorem suffixLoopErase_fiveFoldOk {s₀ s s_end : R.State}
    (p : R.Walk s₀ s) (q : R.Walk s s_end) (hp_rep : p.maxRep ≤ 3) :
    (suffixLoopErase p q).FiveFoldOk := by
  rw [fiveFoldOk_iff_maxRep_lt_five]
  have hmax := (suffixLoopErase_properties p q 0).2.2.2.2.2
  omega

end Walk

/-!
### Part 7: Splice-Plus-Loop-Erasure Master Theorems (`t01`/`t02`/`t04`/`t18`/`t29`)
-/

theorem FIDEMateGame.mirror_length {starter : Color} {s_end : R.State}
    (G : R.FIDEMateGame starter s_end) :
    G.mirror.walk.length = G.walk.length := by
  unfold FIDEMateGame.mirror
  rw [Walk.castStart_length, Walk.length_mirror]

theorem FIDEMateGame.mirror_maxRep {starter : Color} {s_end : R.State}
    (G : R.FIDEMateGame starter s_end) :
    G.mirror.walk.maxRep = G.walk.maxRep := by
  unfold FIDEMateGame.mirror
  rw [Walk.castStart_maxRep, Walk.maxRep_mirror]

/-- **Suffix Loop-Erasure FIDE Splicing Theorem (Exact `t02`/`t04`/`t23`/`t39` Theorem):**
    Given ANY FIDE-legal mating game `origPrefix ++ suf` reaching mate `s_end`
    and an opposite-starter prefix `altPrefix` reaching `t` matching `(placement, turn)`
    with `suf.usedRights ≤ t.rights`, `suf.EpCompat t`, `ClockBound 149 149 0 altPrefix`,
    `ClockAdequate (origPrefix.endClock 0) (altPrefix.endClock 0) suf`, and
    **`altPrefix.maxRep ≤ 3`** (e.g. `≤ 2` in `t02`/`t04`):
    keeping `altPrefix` untouched and applying `eraseAllLoops` ONLY to the transferred
    suffix `suf'` yields an explicit ordinary `starter`-first `FIDEMateGame` ending at
    `J(s_end.placement)` with `maxRep ≤ altPrefix.maxRep + 1 ≤ 4 < 5` (hence `≤ 3` when
    `altPrefix.maxRep ≤ 2`) and full 75-move + ply-150 checkmate precedence! -/
theorem fide_suffix_loop_erasure_splicing
    {starter : Color} {s s_end t : R.State}
    {origPrefix : R.Walk (R.startFor starter) s}
    {suf : R.Walk s s_end}
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor starter.flip) t)
    (haltClock : Walk.ClockBound 149 149 0 altPrefix)
    (haltRep : altPrefix.maxRep ≤ 3)
    (hp : t.placement = s.placement)
    (ht : t.turn = s.turn)
    (hr : suf.usedRights ≤ t.rights)
    (hep : suf.EpCompat t)
    (hadeq : R.ClockAdequate (origPrefix.endClock 0) (altPrefix.endClock 0) suf) :
    ∃ (s_twin : R.State) (G : R.FIDEMateGame starter s_twin),
      s_twin.placement = R.mirrorPlacement s_end.placement ∧
      G.walk.maxRep ≤ altPrefix.maxRep + 1 ∧
      G.walk.length ≤ altPrefix.length + suf.length := by
  let tr := suf.transfer t hp ht hr hep
  let suf' := tr.1
  have horig_suf : Walk.ClockBound 149 150 (origPrefix.endClock 0) suf :=
    Walk.clockBound_split_right horig
  have hsuf_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf :=
    R.clockBound_of_clockAdequate horig_suf hadeq
  have hsuf'_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf' :=
    (tr.2.2.2.2.2 149 150 (altPrefix.endClock 0)).mp hsuf_new
  have hcb_spliced : Walk.ClockBound 149 150 0 (altPrefix.append suf') :=
    Walk.clockBound_append haltClock hsuf'_new
  let w_erased := Walk.suffixLoopErase altPrefix suf'
  have hprops := Walk.suffixLoopErase_properties altPrefix suf' 0
  let G_opp : R.FIDEMateGame starter.flip { s_end with rights := Rights.inter t.rights suf.keepMask } :=
    { walk := w_erased
      isMate_end := R.mate_transfer hm rfl rfl rfl
      seventyFive := hprops.2.2.2.1 149 150 hcb_spliced
      fiveFold := Walk.suffixLoopErase_fiveFoldOk altPrefix suf' haltRep }
  let G_mirror := G_opp.mirror
  have hflip : starter.flip.flip = starter := Color.flip_flip starter
  let G_final : R.FIDEMateGame starter (R.mirrorState { s_end with rights := Rights.inter t.rights suf.keepMask }) :=
    hflip ▸ G_mirror
  have hwalk_len : G_final.walk.length = w_erased.length := by
    have h1 : G_final.walk.length = G_mirror.walk.length := by cases starter <;> rfl
    exact h1.trans G_opp.mirror_length
  have hwalk_rep : G_final.walk.maxRep = w_erased.maxRep := by
    have h1 : G_final.walk.maxRep = G_mirror.walk.maxRep := by cases starter <;> rfl
    exact h1.trans G_opp.mirror_maxRep
  refine ⟨_, G_final, rfl, ?_, ?_⟩
  · rw [hwalk_rep]; exact hprops.2.2.2.2.2
  · rw [hwalk_len]
    have hlen1 := hprops.1
    rw [Walk.append_length, tr.2.2.1] at hlen1
    exact hlen1

/-- **Suffix Loop-Erasure Exact-Terminal-Rights Splicing Theorem:**
    Same as above, reserving `suf.usedRights ∪ s_end.rights`, yielding an ordinary
    `FIDEMateGame` ending at the EXACT reflected full state `R.mirrorState s_end`,
    with `G.walk.maxRep ≤ altPrefix.maxRep + 1` and
    `G.walk.length ≤ altPrefix.length + suf.length`. -/
theorem fide_suffix_loop_erasure_exactRights_splicing
    {starter : Color} {s s_end t : R.State}
    {origPrefix : R.Walk (R.startFor starter) s}
    {suf : R.Walk s s_end}
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor starter.flip) t)
    (haltClock : Walk.ClockBound 149 149 0 altPrefix)
    (haltRep : altPrefix.maxRep ≤ 3)
    (hp : t.placement = s.placement)
    (ht : t.turn = s.turn)
    (hres : t.rights = Rights.union suf.usedRights s_end.rights)
    (hep : suf.EpCompat t)
    (hadeq : R.ClockAdequate (origPrefix.endClock 0) (altPrefix.endClock 0) suf) :
    ∃ G : R.FIDEMateGame starter (R.mirrorState s_end),
      G.walk.maxRep ≤ altPrefix.maxRep + 1 ∧
      G.walk.length ≤ altPrefix.length + suf.length := by
  have hr : suf.usedRights ≤ t.rights := by
    rw [hres]; exact Rights.sub_union_left _ _
  let tr := suf.transfer t hp ht hr hep
  have ht_end_eq :
      { s_end with rights := Rights.inter t.rights suf.keepMask } = s_end := by
    cases s_end with
    | mk p turn r ep =>
      simp only [FullState.mk.injEq, true_and, and_true]
      rw [hres]
      exact R.exact_terminal_rights_eq suf
  let suf' : R.Walk t s_end := tr.1.castEnd ht_end_eq
  have horig_suf : Walk.ClockBound 149 150 (origPrefix.endClock 0) suf :=
    Walk.clockBound_split_right horig
  have hsuf_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf :=
    R.clockBound_of_clockAdequate horig_suf hadeq
  have hsuf'_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf' :=
    (Walk.castEnd_clockBound ht_end_eq tr.1).mpr
      ((tr.2.2.2.2.2 149 150 (altPrefix.endClock 0)).mp hsuf_new)
  have hcb_spliced : Walk.ClockBound 149 150 0 (altPrefix.append suf') :=
    Walk.clockBound_append haltClock hsuf'_new
  let w_erased := Walk.suffixLoopErase altPrefix suf'
  have hprops := Walk.suffixLoopErase_properties altPrefix suf' 0
  let G_opp : R.FIDEMateGame starter.flip s_end :=
    { walk := w_erased
      isMate_end := hm
      seventyFive := hprops.2.2.2.1 149 150 hcb_spliced
      fiveFold := Walk.suffixLoopErase_fiveFoldOk altPrefix suf' haltRep }
  let G_mirror := G_opp.mirror
  have hflip : starter.flip.flip = starter := Color.flip_flip starter
  let G_final : R.FIDEMateGame starter (R.mirrorState s_end) := hflip ▸ G_mirror
  have hwalk_rep : G_final.walk.maxRep = w_erased.maxRep := by
    have h1 : G_final.walk.maxRep = G_mirror.walk.maxRep := by cases starter <;> rfl
    exact h1.trans G_opp.mirror_maxRep
  have hwalk_len : G_final.walk.length = w_erased.length := by
    have h1 : G_final.walk.length = G_mirror.walk.length := by cases starter <;> rfl
    exact h1.trans G_opp.mirror_length
  have hcastLen : ∀ {a b b' : R.State} (he : b = b') (u : R.Walk a b),
      (u.castEnd he).length = u.length := by
    intro a b b' he u; cases he; rfl
  refine ⟨G_final, ?_, ?_⟩
  · rw [hwalk_rep]; exact hprops.2.2.2.2.2
  · rw [hwalk_len]
    have hlen1 := hprops.1
    rw [Walk.append_length, hcastLen ht_end_eq tr.1, tr.2.2.1] at hlen1
    exact hlen1

/-- **Complete Global Splice-Plus-Loop-Erasure Theorem (`t01`/`t02`/`t04`/`t18`/`t29`):**
    Requires ZERO repetition bound on `altPrefix` (even a 3- or 4-fold prefix such as
    the 134 high-rep prefixes in `t01_games.csv` is compressed cleanly!):
    applying `eraseAllLoops` globally to `altPrefix ++ suf'` yields an explicit
    ordinary `starter`-first `FIDEMateGame` ending at `J(s_end.placement)` with:
    - globally duplicate-free state trace (`Nodup`),
    - strictly duplicate-free zero-reset segments (`∀ seg ∈ resetSegments, seg.Nodup`),
    - exact repetition ceiling `maxRep = 1` (eliminating ALL 5-fold draws unconditionally),
    - explicit FIDE 75-move + ply-150 checkmate precedence (`maxNonFinalClock 0 ≤ 149`,
      `endClock 0 ≤ 150`), and
    - length `≤ altPrefix.length + suf.length`. -/
theorem fide_global_loop_erasure_splicing_complete
    {starter : Color} {s s_end t : R.State}
    {origPrefix : R.Walk (R.startFor starter) s}
    {suf : R.Walk s s_end}
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor starter.flip) t)
    (haltClock : Walk.ClockBound 149 149 0 altPrefix)
    (hp : t.placement = s.placement)
    (ht : t.turn = s.turn)
    (hr : suf.usedRights ≤ t.rights)
    (hep : suf.EpCompat t)
    (hadeq : R.ClockAdequate (origPrefix.endClock 0) (altPrefix.endClock 0) suf) :
    ∃ (s_twin : R.State) (G : R.FIDEMateGame starter s_twin),
      s_twin.placement = R.mirrorPlacement s_end.placement ∧
      G.walk.states.Nodup ∧
      (∀ seg ∈ G.walk.resetSegments, seg.Nodup) ∧
      G.walk.maxRep = 1 ∧
      G.walk.maxNonFinalClock 0 ≤ 149 ∧
      G.walk.endClock 0 ≤ 150 ∧
      G.walk.length ≤ altPrefix.length + suf.length := by
  let tr := suf.transfer t hp ht hr hep
  let suf' := tr.1
  have horig_suf : Walk.ClockBound 149 150 (origPrefix.endClock 0) suf :=
    Walk.clockBound_split_right horig
  have hsuf_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf :=
    R.clockBound_of_clockAdequate horig_suf hadeq
  have hsuf'_new : Walk.ClockBound 149 150 (altPrefix.endClock 0) suf' :=
    (tr.2.2.2.2.2 149 150 (altPrefix.endClock 0)).mp hsuf_new
  let spliced := altPrefix.append suf'
  have hcb_spliced : Walk.ClockBound 149 150 0 spliced :=
    Walk.clockBound_append haltClock hsuf'_new
  let er := Walk.eraseAllLoops spliced
  let G_opp : R.FIDEMateGame starter.flip { s_end with rights := Rights.inter t.rights suf.keepMask } :=
    { walk := er.1
      isMate_end := R.mate_transfer hm rfl rfl rfl
      seventyFive := er.2.2.2.2 149 150 0 hcb_spliced
      fiveFold := Walk.fiveFoldOk_of_nodup er.2.1 }
  let G_mirror := G_opp.mirror
  have hflip : starter.flip.flip = starter := Color.flip_flip starter
  let G_final : R.FIDEMateGame starter (R.mirrorState { s_end with rights := Rights.inter t.rights suf.keepMask }) :=
    hflip ▸ G_mirror
  have hrep1 : G_final.walk.maxRep = 1 := by
    have h1 : G_final.walk.maxRep = G_mirror.walk.maxRep := by cases starter <;> rfl
    have h2 : er.1.maxRep = 1 := (Walk.eraseAllLoops_maxRep_and_segments spliced).1
    exact (h1.trans G_opp.mirror_maxRep).trans h2
  have hnd_final : G_final.walk.states.Nodup :=
    (Walk.nodup_iff_maxRep_eq_one G_final.walk).mpr hrep1
  have hsegs_final : ∀ seg ∈ G_final.walk.resetSegments, seg.Nodup :=
    (Walk.nodup_iff_all_resetSegments_nodup G_final.walk).mp hnd_final
  have ⟨hmnf, hend⟩ := (Walk.fide75_iff_explicit G_final.walk).mp G_final.seventyFive
  have hlen_final : G_final.walk.length ≤ altPrefix.length + suf.length := by
    have h1 : G_final.walk.length = G_mirror.walk.length := by cases starter <;> rfl
    have hEq : G_final.walk.length = er.1.length := h1.trans G_opp.mirror_length
    have hle : er.1.length ≤ spliced.length := er.2.2.1
    have hsp : spliced.length = altPrefix.length + suf.length := by
      change (altPrefix.append suf').length = altPrefix.length + suf.length
      rw [Walk.append_length, tr.2.2.1]
    omega
  exact ⟨_, G_final, rfl, hnd_final, hsegs_final, hrep1, hmnf, hend, hlen_final⟩

end ChessRules

/-!
### Part 8: Concrete Separation Witnesses (Non-Vacuity + Verbatim 5-Fold CEX + Ply-150 Mate Precedence)

Constructs a minimal, 100% inhabited concrete `ChessRules` instance (`LoopDemoRules`)
demonstrating simultaneously:
1. **Verbatim Splice 5-Fold Failure (`verbatim_splice_fivefold_counterexample`):**
   There exist a valid 4-fold original FIDE mating game `origPrefix ++ suf`
   (`maxRep = 4 < 5`), a valid opposite-starter `altPrefix` with `altPrefix.maxRep = 1`
   and `altPrefix.endClock 0 = origPrefix.endClock 0 = 1`, whose **verbatim** splice
   `altPrefix ++ suf'` reaches `repCount = 5` (failing `FiveFoldOk`!), whereas BOTH
   `suffixLoopErase` (`maxRep = 2 < 5`) and global `eraseAllLoops` (`maxRep = 1 < 5`)
   produce valid `FIDEMateGame` twins! (Exact abstract counterpart of the `SA-23` /
   `SA-39` / `SA-40` verbatim 5-fold counterexamples!)
2. **Ply-150 Checkmate Precedence (`ply150_mate_precedence_witness`):**
   An explicit legal mating walk ending at exact halfmove clock `150` with all
   non-final clocks `≤ 149` IS a valid `FIDEMateGame`, whereas extending one quiet
   ply past `150` fails `ClockBound 149 150 0`.
-/
section ConcreteWitnesses

/-- Placements for `loopDemoRules`:
    - `init`: starting position (phase 0)
    - `reset`: post-reset entry state (phase 1)
    - `hubA`, `hubB`, `hubC`: quiet reversible hub states in phase 1
    - `mateW`, `mateB`: terminal checkmate states (phase 2, mirror images) -/
inductive DemoPlace where
  | init
  | prep
  | reset
  | hubA
  | hubB
  | hubC
  | mateW
  | mateB
  deriving DecidableEq, Repr

def DemoPlace.mirror : DemoPlace → DemoPlace
  | .init  => .init
  | .prep  => .prep
  | .reset => .reset
  | .hubA  => .hubA
  | .hubB  => .hubB
  | .hubC  => .hubC
  | .mateW => .mateB
  | .mateB => .mateW

@[simp] theorem DemoPlace.mirror_invol (p : DemoPlace) : p.mirror.mirror = p := by
  cases p <;> rfl

/-- Moves for `loopDemoRules`. -/
inductive DemoMove where
  | mPrep
  | mReset
  | mResetB
  | mToA
  | mToB
  | mToC
  | mMateW
  | mMateB
  deriving DecidableEq, Repr

def DemoMove.mirror : DemoMove → DemoMove
  | .mPrep   => .mPrep
  | .mReset  => .mReset
  | .mResetB => .mResetB
  | .mToA    => .mToA
  | .mToB    => .mToB
  | .mToC    => .mToC
  | .mMateW  => .mMateB
  | .mMateB  => .mMateW

@[simp] theorem DemoMove.mirror_invol (m : DemoMove) : m.mirror.mirror = m := by
  cases m <;> rfl

def DemoMove.isReset : DemoMove → Bool
  | .mReset  => true
  | .mResetB => true
  | _        => false

def DemoPlace.phase : DemoPlace → Nat
  | .init  => 0
  | .prep  => 0
  | .reset => 1
  | .hubA  => 1
  | .hubB  => 1
  | .hubC  => 1
  | .mateW => 2
  | .mateB => 2

/-- Legal transitions of `loopDemoRules` (strict turn alternation, no castling, no ep). -/
def DemoStep (s : FullState DemoPlace Unit) (m : DemoMove) (s' : FullState DemoPlace Unit) : Prop :=
  s'.ep = none ∧ s'.rights = s.rights ∧ s'.turn = s.turn.flip ∧
  match m with
  | .mPrep   => s.placement = .init  ∧ s'.placement = .prep
  | .mReset  => s.placement = .init  ∧ s'.placement = .reset
  | .mResetB => s.placement = .prep  ∧ s'.placement = .hubB
  | .mToA    => (s.placement = .reset ∨ s.placement = .hubB) ∧ s'.placement = .hubA
  | .mToB    => (s.placement = .hubA  ∨ s.placement = .hubC) ∧ s'.placement = .hubB
  | .mToC    => s.placement = .hubB  ∧ s'.placement = .hubC
  | .mMateW  => s.placement = .hubC  ∧ s.turn = Color.white ∧ s'.placement = .mateW
  | .mMateB  => s.placement = .hubC  ∧ s.turn = Color.black ∧ s'.placement = .mateB

/-- Concrete inhabited `ChessRules` witnessing verbatim 5-fold failure vs. suffix/global loop erasure. -/
def loopDemoRules : ChessRules where
  Placement := DemoPlace
  EP := Unit
  Move := DemoMove
  startWhite := ⟨.init, Color.white, Rights.empty, none⟩
  startWhite_turn := rfl
  mirrorPlacement := DemoPlace.mirror
  mirrorEP := id
  mirrorMove := DemoMove.mirror
  mirrorPlacement_invol := DemoPlace.mirror_invol
  mirrorEP_invol := fun _ => rfl
  mirrorMove_invol := DemoMove.mirror_invol
  LegalStep := DemoStep
  isReset := DemoMove.isReset
  isEpCapture := fun _ => false
  usedRights := fun _ => Rights.empty
  keepMask := fun _ => Rights.all
  isMate := fun s => s.placement = .mateW ∨ s.placement = .mateB
  progress := fun s => s.placement.phase
  mirror_step := by
    intro s m s' ⟨hep2, hr, ht, hm⟩
    refine ⟨?_, ?_, ?_, ?_⟩
    · simp [FullState.mirror, hep2]
    · simp [FullState.mirror, hr]
    · simp [FullState.mirror, ht]
    · cases m <;> simp only [DemoMove.mirror, FullState.mirror] at hm ⊢
      · exact ⟨by rw [hm.1]; rfl, by rw [hm.2]; rfl⟩
      · exact ⟨by rw [hm.1]; rfl, by rw [hm.2]; rfl⟩
      · exact ⟨by rw [hm.1]; rfl, by rw [hm.2]; rfl⟩
      · exact ⟨hm.1.elim (fun h => Or.inl (by rw [h]; rfl)) (fun h => Or.inr (by rw [h]; rfl)),
               by rw [hm.2]; rfl⟩
      · exact ⟨hm.1.elim (fun h => Or.inl (by rw [h]; rfl)) (fun h => Or.inr (by rw [h]; rfl)),
               by rw [hm.2]; rfl⟩
      · exact ⟨by rw [hm.1]; rfl, by rw [hm.2]; rfl⟩
      · exact ⟨by rw [hm.1]; rfl, by rw [hm.2.1]; rfl, by rw [hm.2.2]; rfl⟩
      · exact ⟨by rw [hm.1]; rfl, by rw [hm.2.1]; rfl, by rw [hm.2.2]; rfl⟩
  mirror_isReset := fun m => by cases m <;> rfl
  mirror_isMate := fun s => by
    cases s with
    | mk p _ _ _ => cases p <;> simp [FullState.mirror, DemoPlace.mirror]
  step_rights := fun ⟨_, hr, _, _⟩ =>
    ⟨Rights.empty_sub _, by rw [hr, Rights.inter_all_right]⟩
  used_cleared := fun _ => Rights.inter_empty_left _
  step_transfer := by
    intro s s' t m ⟨hep2, hr, ht_s, hm⟩ hpt htt _ _
    refine ⟨hep2, Rights.inter_all_right t.rights, by rw [htt]; exact ht_s, ?_⟩
    cases m <;> simpa only [hpt, htt] using hm
  legal_step_not_mate := by
    intro s m s' ⟨_, _, _, hm⟩ hmate
    cases m <;> rcases hmate with hw | hb <;> simp_all
  mate_transfer := by
    intro s t hm hp _ _
    rw [hp]; exact hm
  progress_nondec := by
    intro s m s' ⟨_, _, _, hm⟩
    cases m <;> simp only [DemoPlace.phase] at hm ⊢
    all_goals first
      | (rcases hm with ⟨h1, h2⟩; rw [h1, h2]; decide)
      | (rcases hm with ⟨h1 | h1, h2⟩ <;> (rw [h1, h2]; decide))
      | (rcases hm with ⟨h1, _, h2⟩; rw [h1, h2]; decide)
  progress_reset_lt := by
    intro s m s' ⟨_, _, _, hm⟩ hres
    cases m <;> simp [DemoMove.isReset] at hres
    all_goals (rcases hm with ⟨h1, h2⟩; rw [h1, h2]; decide)

private abbrev ds (p : DemoPlace) (c : Color) : loopDemoRules.State :=
  ⟨p, c, Rights.empty, none⟩

private def demoOrigPrefix :
    loopDemoRules.Walk (loopDemoRules.startFor Color.white) (ds .hubA .white) :=
  .cons (s₁ := ds .reset .black) .mReset ⟨rfl, rfl, rfl, rfl, rfl⟩
    (.cons (s₁ := ds .hubA .white) .mToA ⟨rfl, rfl, rfl, Or.inl rfl, rfl⟩
      (.nil (ds .hubA .white)))

private def demoAltPrefix :
    loopDemoRules.Walk (loopDemoRules.startFor Color.black) (ds .hubA .white) :=
  .cons (s₁ := ds .prep .white) .mPrep ⟨rfl, rfl, rfl, rfl, rfl⟩
    (.cons (s₁ := ds .hubB .black) .mResetB ⟨rfl, rfl, rfl, rfl, rfl⟩
      (.cons (s₁ := ds .hubA .white) .mToA ⟨rfl, rfl, rfl, Or.inr rfl, rfl⟩
        (.nil (ds .hubA .white))))

private def demoLoopBC :
    loopDemoRules.Walk (ds .hubB .black) (ds .hubB .black) :=
  .cons (s₁ := ds .hubC .white) .mToC ⟨rfl, rfl, rfl, rfl, rfl⟩
    (.cons (s₁ := ds .hubB .black) .mToB ⟨rfl, rfl, rfl, Or.inr rfl, rfl⟩
      (.nil (ds .hubB .black)))

private def demoSuf :
    loopDemoRules.Walk (ds .hubA .white) (ds .mateW .black) :=
  .cons (s₁ := ds .hubB .black) .mToB ⟨rfl, rfl, rfl, Or.inl rfl, rfl⟩
    (demoLoopBC.append
      (demoLoopBC.append
        (demoLoopBC.append
          (.cons (s₁ := ds .hubC .white) .mToC ⟨rfl, rfl, rfl, rfl, rfl⟩
            (.cons (s₁ := ds .mateW .black) .mMateW ⟨rfl, rfl, rfl, rfl, rfl, rfl⟩
              (.nil (ds .mateW .black)))))))

/-- **Concrete Verbatim-Splice 5-Fold Counterexample Theorem (`SA-23` / `SA-39` / `SA-40`):**
    Exhibits a concrete mating walk `orig := demoOrigPrefix ++ demoSuf` (with
    `isMate`, `ClockBound 149 150 0`, `maxRep = 4 < 5`, `FiveFoldOk`, hence an
    ordinary `FIDEMateGame`) and a valid opposite-starter `demoAltPrefix`
    (`ClockBound 149 149 0`, matching join state, `endClock 0 = 1 = demoOrigPrefix.endClock 0`,
    and `maxRep = 1`) such that:
    1. Verbatim concatenation `demoAltPrefix ++ demoSuf` VIOLATES FIDE 5-fold repetition
       (`repCount (hubB, black) = 5`, `¬ FiveFoldOk`),
    2. Suffix loop erasure `suffixLoopErase demoAltPrefix demoSuf` satisfies
       `ClockBound 149 150 0`, `maxRep = 2`, and `FiveFoldOk` (hence a valid `FIDEMateGame`), and
    3. Global loop erasure `(eraseAllLoops (demoAltPrefix ++ demoSuf)).1` satisfies
       `ClockBound 149 150 0`, `maxRep = 1`, and `FiveFoldOk` (hence a valid `FIDEMateGame`). -/
theorem verbatim_splice_fivefold_counterexample :
    let orig := demoOrigPrefix.append demoSuf
    let verbatim := demoAltPrefix.append demoSuf
    let sufErased := ChessRules.Walk.suffixLoopErase demoAltPrefix demoSuf
    let globErased := (ChessRules.Walk.eraseAllLoops verbatim).1
    -- Terminal state is checkmate
    loopDemoRules.isMate (ds .mateW .black) ∧
    -- Original game is a valid FIDE mate game with 4-fold repetition
    ChessRules.Walk.ClockBound 149 150 0 orig ∧
    orig.maxRep = 4 ∧
    orig.FiveFoldOk ∧
    -- Alternative prefix is FIDE-valid with identical clock (1) and maxRep = 1
    ChessRules.Walk.ClockBound 149 149 0 demoAltPrefix ∧
    demoAltPrefix.endClock 0 = 1 ∧
    demoOrigPrefix.endClock 0 = 1 ∧
    demoAltPrefix.maxRep = 1 ∧
    -- Verbatim splice FAILS 5-fold repetition!
    verbatim.repCount (ds .hubB .black) = 5 ∧
    ¬ verbatim.FiveFoldOk ∧
    -- Suffix loop erasure SUCCEEDS with maxRep = 2 < 5!
    ChessRules.Walk.ClockBound 149 150 0 sufErased ∧
    sufErased.maxRep = 2 ∧
    sufErased.FiveFoldOk ∧
    -- Global loop erasure SUCCEEDS with maxRep = 1 < 5!
    ChessRules.Walk.ClockBound 149 150 0 globErased ∧
    globErased.maxRep = 1 ∧
    globErased.FiveFoldOk := by
  refine ⟨Or.inl rfl, ?_, ?_, ?_, ?_, rfl, rfl, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · exact (ChessRules.Walk.fide75_iff_explicit _).mpr ⟨by decide, by decide⟩
  · decide
  · rw [ChessRules.Walk.fiveFoldOk_iff_maxRep_lt_five]; decide
  · exact (ChessRules.Walk.clockBound_iff_maxNonFinal_and_end _).mpr ⟨by decide, by decide⟩
  · decide
  · decide
  · intro hff
    have h5 := hff (ds .hubB .black)
    have heq : (demoAltPrefix.append demoSuf).repCount (ds .hubB .black) = 5 := by decide
    omega
  · exact (ChessRules.Walk.fide75_iff_explicit _).mpr ⟨by decide, by decide⟩
  · decide
  · rw [ChessRules.Walk.fiveFoldOk_iff_maxRep_lt_five]; decide
  · have hcb : ChessRules.Walk.ClockBound 149 150 0 (demoAltPrefix.append demoSuf) :=
      (ChessRules.Walk.fide75_iff_explicit _).mpr ⟨by decide, by decide⟩
    exact (ChessRules.Walk.eraseAllLoops _).2.2.2.2 149 150 0 hcb
  · exact (ChessRules.Walk.eraseAllLoops_maxRep_and_segments _).1
  · exact (ChessRules.Walk.eraseAllLoops_maxRep_and_segments _).2.1

/-- Linear `Nat`-indexed chain rules witnessing exact ply-150 checkmate precedence
    (every quiet step `k → k+1` visits a fresh state, so `maxRep = 1`, and mating on
    quiet ply `150` satisfies `ClockBound 149 150 0` while non-final ply `150` fails). -/
inductive ChainPlace where
  | pos (k : Nat)
  | mateW
  | mateB
  deriving DecidableEq, Repr

def ChainPlace.mirror : ChainPlace → ChainPlace
  | .pos k => .pos k
  | .mateW => .mateB
  | .mateB => .mateW

@[simp] theorem ChainPlace.mirror_invol (p : ChainPlace) : p.mirror.mirror = p := by
  cases p <;> rfl

inductive ChainMove where
  | advance
  | mateW
  | mateB
  deriving DecidableEq, Repr

def ChainMove.mirror : ChainMove → ChainMove
  | .advance => .advance
  | .mateW   => .mateB
  | .mateB   => .mateW

@[simp] theorem ChainMove.mirror_invol (m : ChainMove) : m.mirror.mirror = m := by
  cases m <;> rfl

def ChainStep (s : FullState ChainPlace Unit) (m : ChainMove) (s' : FullState ChainPlace Unit) : Prop :=
  s'.ep = none ∧ s'.rights = s.rights ∧ s'.turn = s.turn.flip ∧
  match m with
  | .advance => ∃ k : Nat, s.placement = .pos k ∧ s'.placement = .pos (k + 1)
  | .mateW   => s.placement = .pos 149 ∧ s.turn = Color.black ∧ s'.placement = .mateW
  | .mateB   => s.placement = .pos 149 ∧ s.turn = Color.white ∧ s'.placement = .mateB

def ply150ChainRules : ChessRules where
  Placement := ChainPlace
  EP := Unit
  Move := ChainMove
  startWhite := ⟨.pos 0, Color.white, Rights.empty, none⟩
  startWhite_turn := rfl
  mirrorPlacement := ChainPlace.mirror
  mirrorEP := id
  mirrorMove := ChainMove.mirror
  mirrorPlacement_invol := ChainPlace.mirror_invol
  mirrorEP_invol := fun _ => rfl
  mirrorMove_invol := ChainMove.mirror_invol
  LegalStep := ChainStep
  isReset := fun _ => false
  isEpCapture := fun _ => false
  usedRights := fun _ => Rights.empty
  keepMask := fun _ => Rights.all
  isMate := fun s => s.placement = .mateW ∨ s.placement = .mateB
  progress := fun _ => 0
  mirror_step := by
    intro s m s' ⟨hep2, hr, ht, hm⟩
    refine ⟨by simp [FullState.mirror, hep2], by simp [FullState.mirror, hr],
            by simp [FullState.mirror, ht], ?_⟩
    cases m <;> simp only [ChainMove.mirror, FullState.mirror] at hm ⊢
    · rcases hm with ⟨k, h1, h2⟩
      exact ⟨k, by rw [h1]; rfl, by rw [h2]; rfl⟩
    · exact ⟨by rw [hm.1]; rfl, by rw [hm.2.1]; rfl, by rw [hm.2.2]; rfl⟩
    · exact ⟨by rw [hm.1]; rfl, by rw [hm.2.1]; rfl, by rw [hm.2.2]; rfl⟩
  mirror_isReset := fun _ => rfl
  mirror_isMate := fun s => by
    cases s with
    | mk p _ _ _ => cases p <;> simp [FullState.mirror, ChainPlace.mirror]
  step_rights := fun ⟨_, hr, _, _⟩ =>
    ⟨Rights.empty_sub _, by rw [hr, Rights.inter_all_right]⟩
  used_cleared := fun _ => Rights.inter_empty_left _
  step_transfer := by
    intro s s' t m ⟨hep2, hr, ht_s, hm⟩ hpt htt _ _
    refine ⟨hep2, Rights.inter_all_right t.rights, by rw [htt]; exact ht_s, ?_⟩
    cases m <;> simpa only [hpt, htt] using hm
  legal_step_not_mate := by
    intro s m s' ⟨_, _, _, hm⟩ hmate
    cases m
    · rcases hm with ⟨k, hk, _⟩
      rcases hmate with h | h <;> rw [hk] at h <;> cases h
    · rcases hmate with h | h <;> rw [hm.1] at h <;> cases h
    · rcases hmate with h | h <;> rw [hm.1] at h <;> cases h
  mate_transfer := by intro s t hm hp _ _; rw [hp]; exact hm
  progress_nondec := fun _ => Nat.le_refl 0
  progress_reset_lt := fun _ h => by cases h

private def turnAt (k : Nat) : Color :=
  if k % 2 == 0 then Color.white else Color.black

private theorem turnAt_succ (k : Nat) : turnAt (k + 1) = (turnAt k).flip := by
  unfold turnAt
  have hmod : (k + 1) % 2 = 1 - k % 2 := by omega
  cases h : k % 2 with
  | zero =>
    have h1 : (k + 1) % 2 = 1 := by omega
    simp [h1]
  | succ m =>
    have hm : m = 0 := by omega
    subst hm
    have h1 : (k + 1) % 2 = 0 := by omega
    simp [h1]

private abbrev cs (k : Nat) : ply150ChainRules.State :=
  ⟨.pos k, turnAt k, Rights.empty, none⟩

private abbrev csMateW : ply150ChainRules.State :=
  ⟨.mateW, Color.white, Rights.empty, none⟩

private def chainWalkFrom (k : Nat) : (n : Nat) → ply150ChainRules.Walk (cs k) (cs (k + n))
  | 0 => .nil (cs k)
  | n + 1 =>
    have hstep : ply150ChainRules.LegalStep (cs k) .advance (cs (k + 1)) :=
      ⟨rfl, rfl, turnAt_succ k, k, rfl, rfl⟩
    let rest := (chainWalkFrom (k + 1) n).castEnd (by congr 1; omega)
    .cons .advance hstep rest

private theorem chainWalkFrom_allQuiet (k n : Nat) : (chainWalkFrom k n).allQuiet := by
  induction n generalizing k with
  | zero => trivial
  | succ n ih =>
    refine ⟨rfl, ?_⟩
    have h := ih (k + 1)
    suffices ∀ {a b b' : ply150ChainRules.State} (he : b = b') (w : ply150ChainRules.Walk a b),
        w.allQuiet → (w.castEnd he).allQuiet by
      exact this _ _ h
    intro a b b' he w hw; cases he; exact hw

private theorem chainWalkFrom_length (k n : Nat) : (chainWalkFrom k n).length = n := by
  induction n generalizing k with
  | zero => rfl
  | succ n ih =>
    simp only [chainWalkFrom, ChessRules.Walk.length, ChessRules.Walk.castEnd_length, ih]

private theorem chainWalkFrom_states_ge (k n : Nat) :
    ∀ x ∈ (chainWalkFrom k n).states, ∃ j, k ≤ j ∧ x.placement = .pos j := by
  induction n generalizing k with
  | zero =>
    intro x hx
    have hEq : x = cs k := by simpa [chainWalkFrom, ChessRules.Walk.states] using hx
    subst hEq
    exact ⟨k, Nat.le_refl k, rfl⟩
  | succ n ih =>
    intro x hx
    simp only [chainWalkFrom, ChessRules.Walk.states, List.mem_cons] at hx
    rcases hx with rfl | hmem
    · exact ⟨k, Nat.le_refl k, rfl⟩
    · have hcast : ∀ {a b b' : ply150ChainRules.State} (he : b = b')
          (w : ply150ChainRules.Walk a b), (w.castEnd he).states = w.states := by
        intro a b b' he w; cases he; rfl
      rw [hcast] at hmem
      rcases ih (k + 1) x hmem with ⟨j, hj, hp⟩
      exact ⟨j, by omega, hp⟩

private theorem chainWalkFrom_nodup (k n : Nat) : (chainWalkFrom k n).states.Nodup := by
  induction n generalizing k with
  | zero => simp [chainWalkFrom, ChessRules.Walk.states]
  | succ n ih =>
    simp only [chainWalkFrom, ChessRules.Walk.states]
    have hcast : ∀ {a b b' : ply150ChainRules.State} (he : b = b')
        (w : ply150ChainRules.Walk a b), (w.castEnd he).states = w.states := by
      intro a b b' he w; cases he; rfl
    rw [List.nodup_cons, hcast]
    refine ⟨?_, ih (k + 1)⟩
    intro hmem
    rcases chainWalkFrom_states_ge (k + 1) n (cs k) hmem with ⟨j, hj, hp⟩
    have hEq : k = j := ChainPlace.pos.inj hp
    omega

private theorem mem_chainWalkFrom_nonFinalClocks (k n c j : Nat) (hj : j < n) :
    c + j ∈ (chainWalkFrom k n).nonFinalClocks c := by
  induction n generalizing k c j with
  | zero => omega
  | succ n ih =>
    have hcast : ∀ {a b b' : ply150ChainRules.State} (he : b = b')
        (w : ply150ChainRules.Walk a b) (c₀ : Nat),
        (w.castEnd he).nonFinalClocks c₀ = w.nonFinalClocks c₀ := by
      intro a b b' he w c₀; cases he; rfl
    simp only [chainWalkFrom, ChessRules.Walk.nonFinalClocks, hcast]
    cases j with
    | zero => simp
    | succ j' =>
      apply List.mem_cons_of_mem
      have hstep : ply150ChainRules.stepClock .advance c = c + 1 := rfl
      rw [hstep]
      have hrec := ih (k + 1) (c + 1) j' (by omega)
      have hEq : (c + 1) + j' = c + (j' + 1) := by omega
      rwa [hEq] at hrec

/-- **Concrete Ply-150 Checkmate Precedence Witness Theorem:**
    In `ply150ChainRules`, there exists an explicit ordinary `FIDEMateGame` whose
    quiet mating walk lands on exact halfmove clock `150` (`endClock 0 = 150`,
    `maxNonFinalClock 0 = 149`, `maxRep = 1`), AND there exists a 151-ply
    non-mating walk (`w_bad.length = 151`, `¬ isMate s_bad`) reaching clock
    `150` at a non-final state (`150 ∈ w_bad.nonFinalClocks 0`) and violating
    `ClockBound 149 150 0`. -/
theorem ply150_mate_precedence_witness :
    (∃ (s_end : ply150ChainRules.State) (G : ply150ChainRules.FIDEMateGame Color.white s_end),
      G.walk.endClock 0 = 150 ∧
      G.walk.maxNonFinalClock 0 = 149 ∧
      G.walk.maxRep = 1) ∧
    (∃ (s_bad : ply150ChainRules.State) (w_bad : ply150ChainRules.Walk (ply150ChainRules.startFor Color.white) s_bad),
      w_bad.length = 151 ∧
      ¬ ply150ChainRules.isMate s_bad ∧
      150 ∈ w_bad.nonFinalClocks 0 ∧
      ¬ ChessRules.Walk.ClockBound 149 150 0 w_bad) := by
  constructor
  · let w149 : ply150ChainRules.Walk (cs 0) (cs 149) := chainWalkFrom 0 149
    have hmateStep : ply150ChainRules.LegalStep (cs 149) .mateW csMateW :=
      ⟨rfl, rfl, rfl, rfl, rfl, rfl⟩
    let wLast : ply150ChainRules.Walk (cs 149) csMateW := .cons .mateW hmateStep (.nil _)
    let w150 : ply150ChainRules.Walk (cs 0) csMateW := w149.append wLast
    have hq150 : w150.allQuiet := by
      suffices ∀ {a b c : ply150ChainRules.State} (u : ply150ChainRules.Walk a b)
          (v : ply150ChainRules.Walk b c), u.allQuiet → v.allQuiet → (u.append v).allQuiet by
        exact this w149 wLast (chainWalkFrom_allQuiet 0 149) ⟨rfl, trivial⟩
      intro a b c u v hu hv
      induction u with
      | nil _ => exact hv
      | cons _ _ _ ih => exact ⟨hu.1, ih v hu.2 hv⟩
    have hlen150 : w150.length = 150 := by
      have h1 := ChessRules.Walk.append_length w149 wLast
      have h2 := chainWalkFrom_length 0 149
      change w149.length = 149 at h2
      have h3 : wLast.length = 1 := rfl
      change (w149.append wLast).length = 150
      omega
    have hend150 : w150.endClock 0 = 150 := by
      rw [ChessRules.Walk.endClock_of_allQuiet hq150 0, hlen150]
    have hfr_none : w150.firstResetDist = none := by
      suffices ∀ {a b : ply150ChainRules.State} (u : ply150ChainRules.Walk a b),
          u.allQuiet → u.firstResetDist = none from this w150 hq150
      intro a b u hu
      induction u with
      | nil _ => rfl
      | cons m _ r ih =>
        simp [ChessRules.Walk.firstResetDist, hu.1, ih hu.2]
    have hcb150 : ChessRules.Walk.ClockBound 149 150 0 w150 :=
      ChessRules.Walk.clockBound_of_allQuiet hfr_none (by omega)
    have hnd150 : w150.states.Nodup := by
      have hst : w150.states = w149.states ++ [csMateW] := by
        change (w149.append wLast).states = w149.states ++ wLast.states.tail
        exact ChessRules.Walk.states_append w149 wLast
      rw [hst, List.nodup_append]
      refine ⟨chainWalkFrom_nodup 0 149, by simp, ?_⟩
      intro x hx y hy
      have hyEq : y = csMateW := by simpa using hy
      subst hyEq
      intro hxy
      subst hxy
      rcases chainWalkFrom_states_ge 0 149 csMateW hx with ⟨j, _, hp⟩
      cases hp
    have hmnf149_le : w150.maxNonFinalClock 0 ≤ 149 :=
      ((ChessRules.Walk.fide75_iff_explicit w150).mp hcb150).1
    have h149_end : w149.endClock 0 = 149 := by
      have h1 := ChessRules.Walk.endClock_of_allQuiet (chainWalkFrom_allQuiet 0 149) 0
      have h2 := chainWalkFrom_length 0 149
      change w149.endClock 0 = 0 + w149.length at h1
      change w149.length = 149 at h2
      omega
    have hmnf149_ge : 149 ≤ w150.maxNonFinalClock 0 := by
      have happ := ChessRules.Walk.maxNonFinalClock_append 0 w149 wLast
      change w150.maxNonFinalClock 0 =
        max (w149.maxNonFinalClock 0) (wLast.maxNonFinalClock (w149.endClock 0)) at happ
      rw [happ, h149_end]
      have hlast : wLast.maxNonFinalClock 149 = 149 := by
        simp [wLast, ChessRules.Walk.maxNonFinalClock, ChessRules.Walk.nonFinalClocks, listMax]
      rw [hlast]
      exact Nat.le_max_right _ _
    have hmnf149_eq : w150.maxNonFinalClock 0 = 149 := Nat.le_antisymm hmnf149_le hmnf149_ge
    let G : ply150ChainRules.FIDEMateGame Color.white csMateW :=
      ChessRules.Walk.mate_precedence_at_ply_150 w150 (Or.inl rfl) hmnf149_le hend150
        (ChessRules.Walk.fiveFoldOk_of_nodup hnd150)
    exact ⟨csMateW, G, hend150, hmnf149_eq, (ChessRules.Walk.nodup_iff_maxRep_eq_one w150).mp hnd150⟩
  · let w151 := chainWalkFrom 0 151
    have hlen151 : w151.length = 151 := chainWalkFrom_length 0 151
    have hnotmate : ¬ ply150ChainRules.isMate (cs 151) := by
      rintro (h | h) <;> cases h
    have hmem150 : 150 ∈ w151.nonFinalClocks 0 := by
      simpa using mem_chainWalkFrom_nonFinalClocks 0 151 0 150 (by omega)
    exact ⟨cs 151, w151, hlen151, hnotmate, hmem150,
      ChessRules.Walk.nonFinal_150_violates_fide75 w151 hmem150 (Nat.le_refl 150)⟩

end ConcreteWitnesses

end Checkmate
