/-
  Checkmate/FideCutset.lean

  Wave-5 Master FIDE 2023 (75-Move + k-Fold Repetition, for ALL k ≥ 2)
  Cage-Exit Cutset Formalization on any `R : ChessRules`, plus the Move-Graph
  `(B1 / B2 / B3-k)` Upgrade on `SymGameGraph` and a Complete Non-Vacuity
  Witness (`toyFideCutsetRules`) Exercising ALL Channels Simultaneously.

  Unifies Wave 1–4 modules (`Symmetry`, `Splicing`, `HalfClock`,
  `FideLoopErasure`, `CastlingNecessity`, `CageExitCutset`, `FideEpochVacuity`)
  as a conditional reduction for exact full states, including rights and EP.
  P2-11 B01 identifies why F4 does not discharge these hypotheses.
  No board quotient or unconditional standard-chess M11 is proved here.
  The arbitrary-cage proof uses classical excluded middle.

  1. Clock and repetition bounded walks (`FideReachW`, `FideReachB`,
     `FideReachW_75only`, `FideReachB_75only`), matching `FIDEMateGame`
     at a mate endpoint for `k = 5`, allowing ply 150 there, and bounding
     repetition (`maxRep < k`) for ALL `k ≥ 2`, with complete `k`-fold vacuity
     (`fide_reach_kfold_eq_75only`, `fide_reachB_kfold_eq_75only`, plus bridge
     to `FideEpochVacuity.chessRules_fide_kfold_vacuity`).
  2. Gate-1-Rigorous FIDE Forward-Closure Channels & Soundness Lemmas:
     - Channel `(B1a)` (`ChannelB1a`, `ChannelB1aZero`, `fide_channel_B1a_sound`):
       Clock-dominated / clock-0 splicing (`altPrefix.endClock 0 ≤ origPrefix.endClock 0`)
       + global loop erasure → FIDE `k`-fold pairing for ALL `k ≥ 2`.
     - Channel `(F-B4)` (`ChannelB4EpochEnd`, `fide_channel_B4_epochEnd_sound`):
       Exact endpoint replacement for every all-quiet walk, splitting a mating suffix at the
       end of the current quiet epoch (either a quiet-reachable checkmate `m`
       with any FIDE-75 walk `startB ~> m`, or the first reset `r : Q → y` after
       a quiet walk `v ~> Q` with any FIDE-75 non-terminal walk `startB ~> Q`
       having `endClock 0 ≤ 149`), then splices and applies `eraseAllLoops` for
       ALL `k ≥ 2`!
     - Channel `(B1b)` (`ChannelB1b`, `channelB1b_imp_channelB4EpochEnd`,
       `fide_channel_B1b_sound`):
       Local quiet-epoch eccentricity splicing (`c_0 + D_q ≤ 149` to every
       quiet-reachable reset-ready state, `c_0 + D_q_mate ≤ 150` to every
       quiet-reachable checkmate), derived as a direct corollary of `(F-B4)`.
     - Channel `(B2)` (`ChannelB2NoCastle`, `fide_channel_B2_noCastle_sound`,
       `fide_channel_B2_sink_sound`):
       Path-level castling-free FIDE sink (`origPrefix.IsNoCastle ∧ v.rights = empty`,
       enforcing Referee `R3` Gate-2 lock with ZERO smuggled `noCastling` assumption!)
       and general forward-closed FIDE-paired sink `Z`.
     - Channel `(B3-k)` (`ChannelB3`, `ChannelB3Any`, `fide_channel_B3_pocket_sound`):
       Strong induction on finite bounded-depth (`d < bound`) zero-mate pockets
       carrying the EXACT actual FIDE-valid prefix `origPrefix` with ZERO clock loss
       until forced exit into `(B1a) ∨ (B1b) ∨ (F-B4) ∨ (B2)`.
  3. Master FIDE Cutset Theorems:
     - `fide_cage_exit_cutset_pairing` gives conditional full-state pairing
       (`FideReachW R k m ↔ FideReachB R k m` and `FideReachW R k m ↔ FideReachW R k (R.mirrorState m)`).
     - `fide_cage_exit_cutset_implies_wb_eq`: explicit `mirrorState`-bijection,
       global and mirror-invariant layer equalities for starters and winners,
       including White-wins vs Black-wins counts from
       the single starting state `R.startWhite`.
     - `fide_cage_exit_cutset_imp_mateSystem`: canonical `MateSystem` on
       `{ m : R.State // R.isMate m }` with `UniversalPairing`, `ColorEquality`,
       `EvenTotal`, and exact `W`/`B` cardinality agreement.
  4. Move-Graph `(B1 / B2 / B3-k)` Upgrade on `SymGameGraph`:
     - `SymGameGraph.cage_exit_cutset_B3_implies_wb_eq` and
       `SymGameGraph.cage_exit_cutset_B3_imp_mateSystem`.
  5. Complete Concrete Non-Vacuity Witness (`toyFideCutsetRules : ChessRules`):
     - Exercises `(B1a)`, `(B1b)` (where `(B1a)` strictly fails), `(F-B4)` (where
       `(B1a)`, `(B1b)`, `(B2)` all fail and quiet cycles exist), `(B2)` (where
       `(B1a)`/`(B1b)` fail), `(B3-1)`, AND `(B3-2)` (where `(B1a)`/`(B1b)`/`(B2)`
       all fail) simultaneously, with real reachable White-win and Black-win mates
       (`M.W = 1`, `M.B = 1`), instantiating both `fide_cage_exit_cutset_implies_wb_eq`
       and `fide_cage_exit_cutset_imp_mateSystem`.

  Pure Lean 4 core (zero Mathlib, zero `sorry`, zero `native_decide`, zero custom axioms).
-/

import Checkmate.Symmetry
import Checkmate.Splicing
import Checkmate.HalfClock
import Checkmate.FideLoopErasure
import Checkmate.CastlingNecessity
import Checkmate.CageExitCutset
import Checkmate.FideEpochVacuity

namespace Checkmate

/-!
## Section A: Move-Graph `(B1 / B2 / B3-k)` Upgrade on `SymGameGraph`
-/

namespace CageExitCutset
namespace SymGameGraph

variable {V : Type} (G : SymGameGraph V)

/-- Channel `(B3-k)` on an abstract symmetric game graph `G`:
    vertex `v` sits inside a finite bounded-depth (`< bound`) zero-mate pocket
    whose every legal outgoing step either strictly decreases depth (`d' < d`)
    or exits directly into `P ∪ Z`. -/
def InZeroMatePocket (Z : V → Prop) (bound : Nat) (v : V) : Prop :=
  ∃ (Pocket : Nat → V → Prop) (d₀ : Nat),
    d₀ < bound ∧
    Pocket d₀ v ∧
    (∀ d x, d < bound → Pocket d x → ¬ G.isMate x) ∧
    (∀ d x y, d < bound → Pocket d x → G.Edge x y →
      (∃ d', d' < d ∧ Pocket d' y) ∨ G.Paired y ∨ Z y)

/-- Strong-induction soundness of bounded-depth zero-mate pocket discharge `(B3-k)`
    on any `SymGameGraph`: every walk from a reachable pocket vertex `v` to any
    checkmate `m` must exit the pocket into `P ∪ Z`, hence `m ∈ P`. -/
theorem pocket_mate_paired
    {Z : V → Prop} {bound : Nat}
    (hZ_closed : ∀ {u v}, Z u → G.Edge u v → Z v)
    (hZ_vampFree : ∀ v, Z v → G.isMate v → G.Reach G.s0 v → G.Paired v)
    {v m : V} (hrv : G.Reach G.s0 v) (hPok : G.InZeroMatePocket Z bound v)
    (w : G.Walk v m) (hm : G.isMate m) :
    G.Paired m := by
  rcases hPok with ⟨Pocket, d₀, hd₀, hPv, hNoMate, hStep⟩
  have hAux : ∀ (d : Nat), d < bound →
      ∀ {x : V}, G.Reach G.s0 x → Pocket d x → G.Walk x m → G.Paired m := by
    intro d
    induction d using Nat.strongRecOn with
    | ind d ih =>
      intro hd x hrx hPx wx
      cases wx with
      | nil =>
        exact False.elim (hNoMate d _ hd hPx hm)
      | @cons _ y _ he rest =>
        have hry : G.Reach G.s0 y := G.reach_snoc hrx he
        rcases hStep d x y hd hPx he with ⟨d', hd'_lt, hPy'⟩ | hPairY | hZY
        · exact ih d' hd'_lt (Nat.lt_trans hd'_lt hd) hry hPy' rest
        · exact G.paired_reach_closed hPairY ⟨rest⟩
        · have hZm : Z m := G.forward_closed_reach hZ_closed hZY ⟨rest⟩
          exact hZ_vampFree m hZm hm (G.reach_trans hry ⟨rest⟩)
  exact hAux d₀ hd₀ hrv hPv w

/-- **Move-Graph `(B1 / B2 / B3-k)` Master Cage-Exit Cutset Theorem:**
    Extends `SymGameGraph.cage_exit_cutset_implies_wb_eq` so that every cage exit
    `u -> v` (`u ∈ C ∩ R(s0), v ∉ C`) may discharge into ANY of:
      - `(B1)`: directly in the Paired Sea `G.Paired v`,
      - `(B2)`: a forward-closed vampire-free sink `Z v`, or
      - `(B3-k)`: a finite bounded-depth (`< bound`) zero-mate pocket exiting into `P ∪ Z`.
    Concludes `U ∩ M = ∅`, explicit `tau`-bijection, global `W = B`, and
    all-layer `W(ℓ) = B(ℓ)` across all `tau`-invariant strata. -/
theorem cage_exit_cutset_B3_implies_wb_eq
    {L : Type} [DecidableEq L]
    (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    [DecidablePred G.isMateW]
    [DecidablePred G.isMateB]
    (C Z : V → Prop)
    (hs0 : C G.s0)
    (hNoMate : ∀ v, C v → ¬ G.isMate v)
    (hZ_closed : ∀ {u v}, Z u → G.Edge u v → Z v)
    (hZ_vampFree : ∀ v, Z v → G.isMate v → G.Reach G.s0 v → G.Paired v)
    (hExit : ∀ {u v}, G.Reach G.s0 u → C u → G.Edge u v → ¬ C v →
      G.Paired v ∨ Z v ∨ ∃ bound : Nat, G.InZeroMatePocket Z bound v)
    (layer : V → L)
    (hlayer_tau : ∀ v, layer (G.tau v) = layer v) :
    (∀ m, G.isMate m → ¬ G.Unpaired m) ∧
    Nonempty (Bijection { m : V // G.isMateW m ∧ G.Reach G.s0 m }
                        { m : V // G.isMateB m ∧ G.Reach G.s0 m }) ∧
    cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v) =
      cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v) ∧
    (∀ ℓ : L,
      cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v ∧ layer v = ℓ) =
      cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v ∧ layer v = ℓ)) := by
  have hPaired : ∀ m, G.isMate m → G.Reach G.s0 m → G.Paired m := by
    intro m hm hreach
    have hnotC : ¬ C m := fun hCm => hNoMate m hCm hm
    rcases hreach with ⟨w⟩
    rcases G.walk_exit_cutset w hs0 hnotC with ⟨u, v, w₁, _, hCu, he, hnv, ⟨w₂⟩⟩
    have hrv : G.Reach G.s0 v := G.reach_snoc ⟨w₁⟩ he
    rcases hExit ⟨w₁⟩ hCu he hnv with hPv | hZv | ⟨bound, hPok⟩
    · exact G.paired_reach_closed hPv ⟨w₂⟩
    · have hZm : Z m := G.forward_closed_reach hZ_closed hZv ⟨w₂⟩
      exact hZ_vampFree m hZm hm ⟨w⟩
    · exact G.pocket_mate_paired hZ_closed hZ_vampFree hrv hPok w₂ hm
  exact G.wb_eq_of_all_mates_paired F hPaired layer hlayer_tau

/-- Companion `MateSystem` bridge for the `(B1 / B2 / B3-k)` move-graph cutset theorem. -/
theorem cage_exit_cutset_B3_imp_mateSystem
    (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    [DecidablePred G.isMateW]
    [DecidablePred G.isMateB]
    (C Z : V → Prop)
    (hs0 : C G.s0)
    (hNoMate : ∀ v, C v → ¬ G.isMate v)
    (hZ_closed : ∀ {u v}, Z u → G.Edge u v → Z v)
    (hZ_vampFree : ∀ v, Z v → G.isMate v → G.Reach G.s0 v → G.Paired v)
    (hExit : ∀ {u v}, G.Reach G.s0 u → C u → G.Edge u v → ¬ C v →
      G.Paired v ∨ Z v ∨ ∃ bound : Nat, G.InZeroMatePocket Z bound v) :
    let M := G.mateSystemOf F
    M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal ∧
    M.W = cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v) ∧
    M.B = cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v) := by
  intro M
  have hMain := G.cage_exit_cutset_B3_implies_wb_eq F C Z hs0 hNoMate hZ_closed hZ_vampFree hExit
    (fun _ => ()) (fun _ => rfl)
  have hUP : M.UniversalPairing := by
    rintro ⟨v, hv⟩ hrv
    have hr : G.Reach G.s0 v := of_decide_eq_true hrv
    have hnotU : ¬ G.Unpaired v := hMain.1 v hv
    have htau : G.Reach (G.tau G.s0) v := by
      rcases Classical.em (G.Reach (G.tau G.s0) v) with ht | hnt
      · exact ht
      · exact False.elim (hnotU ⟨hr, hnt⟩)
    exact decide_eq_true ((G.reach_tau_s0_iff v).mp htau)
  have hCE : M.ColorEquality := M.universalPairing_imp_colorEquality hUP
  have hET : M.EvenTotal := M.colorEquality_imp_evenTotal hCE
  have hW_eq : M.W = cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v) := by
    unfold MateSystem.W M mateSystemOf cardP
    dsimp only
    rw [card_finiteSubtype F G.isMate _ (fun v => decide (G.Reach G.s0 v) &&
        ((if G.isMateW v then Color.white else Color.black) == Color.white)) (fun _ _ => rfl)]
    apply F.card_congr
    intro v
    by_cases hW : G.isMateW v <;> by_cases hR : G.Reach G.s0 v
    · have hm : G.isMate v := Or.inl hW
      simp [hW, hR, hm]; decide
    · simp [hW, hR]
    · simp [hW, hR]; intro _; decide
    · simp [hW, hR]
  have hB_eq : M.B = cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v) := by
    unfold MateSystem.B M mateSystemOf cardP
    dsimp only
    rw [card_finiteSubtype F G.isMate _ (fun v => decide (G.Reach G.s0 v) &&
        ((if G.isMateW v then Color.white else Color.black) == Color.black)) (fun _ _ => rfl)]
    apply F.card_congr
    intro v
    by_cases hB : G.isMateB v <;> by_cases hR : G.Reach G.s0 v
    · have hm : G.isMate v := Or.inr hB
      have hnotW : ¬ G.isMateW v := fun hW => G.mate_disjoint v ⟨hW, hB⟩
      simp [hB, hR, hm, hnotW]; decide
    · simp [hB, hR]
    · by_cases hW : G.isMateW v
      · simp [hB, hR, hW]; intro _; decide
      · have hnotM : ¬ G.isMate v := fun hm => by
          cases hm with
          | inl h => exact hW h
          | inr h => exact hB h
        simp [hB, hR, hW, hnotM]
    · simp [hB, hR]
  exact ⟨hUP, hCE, hET, hW_eq, hB_eq⟩

end SymGameGraph
end CageExitCutset

/-!
## Section B: Master FIDE 2023 (75-Move + k-Fold) Cage-Exit Cutset Theory on `ChessRules`
-/

namespace FideCutset

open CageExitCutset

/-!
### Part 1: Walk Structural Helpers & Exact FIDE 75-Move + k-Fold Reachability
-/

/-- Associativity of `ChessRules.Walk.append`. -/
theorem walk_append_assoc {R : ChessRules} {s₀ s₁ s₂ s₃ : R.State}
    (w₁ : R.Walk s₀ s₁) (w₂ : R.Walk s₁ s₂) (w₃ : R.Walk s₂ s₃) :
    (w₁.append w₂).append w₃ = w₁.append (w₂.append w₃) := by
  induction w₁ with
  | nil _ => rfl
  | cons m h rest ih => simp only [ChessRules.Walk.append, ih]

/-- Pushing one step from the head of a suffix onto the end of a prefix yields
    an identical composite walk (zero clock loss, zero state loss). -/
theorem walk_append_cons_eq_snoc {R : ChessRules} {s₀ v y m : R.State}
    (pref : R.Walk s₀ v) (mv : R.Move) (hstep : R.LegalStep v mv y)
    (rest : R.Walk y m) :
    pref.append (.cons mv hstep rest) =
      (pref.append (.cons mv hstep (.nil y))).append rest :=
  (walk_append_assoc pref (.cons mv hstep (.nil y)) rest).symm

/-- Whenever `pref ++ (mv :: rest)` satisfies `ClockBound M₁ M₂ c₀`, the non-terminal
    prefix `pref` automatically satisfies `ClockBound M₁ M₁ c₀` (all clocks `≤ M₁`,
    in particular `≤ 149` at every state of `pref` including its endpoint `v`). -/
theorem clockBound_prefix_of_append_cons {R : ChessRules} {M₁ M₂ : Nat}
    {s₀ v y m : R.State} {c₀ : Nat}
    (pref : R.Walk s₀ v) (mv : R.Move) (hstep : R.LegalStep v mv y)
    (rest : R.Walk y m)
    (hcb : ChessRules.Walk.ClockBound M₁ M₂ c₀ (pref.append (.cons mv hstep rest))) :
    ChessRules.Walk.ClockBound M₁ M₁ c₀ pref := by
  induction pref generalizing c₀ with
  | nil _ => exact hcb.1
  | cons _ _ _ ih =>
    exact ⟨hcb.1, ih hstep hcb.2⟩

/-- Monotonicity of `ClockBound` in the terminal clock ceiling `M₂`. -/
theorem clockBound_mono_final {R : ChessRules} {M₁ M₂ M₂' c₀ : Nat}
    {s₁ s₂ : R.State} {w : R.Walk s₁ s₂}
    (hM : M₂ ≤ M₂') (hcb : ChessRules.Walk.ClockBound M₁ M₂ c₀ w) :
    ChessRules.Walk.ClockBound M₁ M₂' c₀ w := by
  induction w generalizing c₀ with
  | nil _ => exact Nat.le_trans hcb hM
  | cons _ _ _ ih => exact ⟨hcb.1, ih hcb.2⟩

/-- `k`-fold repetition avoidance on a `ChessRules.Walk` (`w.maxRep < k`,
    matching `FiveFoldOk` at `k = 5`, 3-fold at `k = 3`, strictly simple at `k = 2`). -/
def KFoldOk (R : ChessRules) (k : Nat) {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) : Prop :=
  w.maxRep < k

/-- Exact equivalence between `maxRep < k` and pointwise `∀ x, w.repCount x < k`
    (valid for ALL `k : Nat`, including `k = 0, 1, 2, 3, 5`). -/
theorem kFoldOk_iff_forall_repCount {R : ChessRules} {k : Nat}
    {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    KFoldOk R k w ↔ ∀ x : R.State, w.repCount x < k := by
  unfold KFoldOk
  constructor
  · intro hlt x
    exact Nat.lt_of_le_of_lt (w.repCount_le_maxRep x) hlt
  · intro hall
    cases k with
    | zero =>
      have h0 := hall s₁
      omega
    | succ k' =>
      have hle : w.maxRep ≤ k' :=
        (w.maxRep_le_iff k').mpr (fun x => Nat.le_of_lt_succ (hall x))
      exact Nat.lt_succ_of_le hle

/-- At `k = 5`, `KFoldOk R 5 w` is equivalent to `w.FiveFoldOk` (verbatim `Splicing.lean` /
    `FideLoopErasure.lean`). -/
theorem kFoldOk_five_iff_fiveFoldOk {R : ChessRules} {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    KFoldOk R 5 w ↔ w.FiveFoldOk :=
  (ChessRules.Walk.fiveFoldOk_iff_maxRep_lt_five w).symm

/-- White-delivered checkmate on `R : ChessRules`: Black is to move and checkmated. -/
def isMateW (R : ChessRules) (s : R.State) : Prop :=
  R.isMate s ∧ s.turn = Color.black

/-- Black-delivered checkmate on `R : ChessRules`: White is to move and checkmated. -/
def isMateB (R : ChessRules) (s : R.State) : Prop :=
  R.isMate s ∧ s.turn = Color.white

instance instDecidableIsMateW (R : ChessRules) [DecidablePred R.isMate] :
    DecidablePred (isMateW R) :=
  fun s => inferInstanceAs (Decidable (R.isMate s ∧ s.turn = Color.black))

instance instDecidableIsMateB (R : ChessRules) [DecidablePred R.isMate] :
    DecidablePred (isMateB R) :=
  fun s => inferInstanceAs (Decidable (R.isMate s ∧ s.turn = Color.white))

theorem isMateW_disjoint_isMateB (R : ChessRules) (s : R.State) :
    ¬ (isMateW R s ∧ isMateB R s) := by
  rintro ⟨⟨_, hb⟩, ⟨_, hw⟩⟩
  rw [hb] at hw
  cases hw

theorem isMate_iff_isMateW_or_isMateB (R : ChessRules) (s : R.State) :
    R.isMate s ↔ isMateW R s ∨ isMateB R s := by
  constructor
  · intro hm
    cases ht : s.turn with
    | black => exact Or.inl ⟨hm, ht⟩
    | white => exact Or.inr ⟨hm, ht⟩
  · rintro (⟨hm, _⟩ | ⟨hm, _⟩) <;> exact hm

theorem mirror_isMateW (R : ChessRules) (s : R.State) :
    isMateW R (R.mirrorState s) ↔ isMateB R s := by
  unfold isMateW isMateB
  rw [R.mirror_isMate s]
  change (R.isMate s ∧ s.turn.flip = Color.black) ↔ (R.isMate s ∧ s.turn = Color.white)
  cases s.turn <;> simp

theorem mirror_isMateB (R : ChessRules) (s : R.State) :
    isMateB R (R.mirrorState s) ↔ isMateW R s := by
  have h := mirror_isMateW R (R.mirrorState s)
  rw [R.mirrorState_invol s] at h
  exact h.symm

/-- FIDE 75-move-only reachability from `R.startFor starter` to exact full state `m`
    (with ply-150 checkmate precedence: `maxNonFinalClock 0 ≤ 149 ∧ endClock 0 ≤ 150`,
    matching `ChessRules.Walk.fide75_iff_explicit`). -/
def FideReach75 (R : ChessRules) (starter : Color) (m : R.State) : Prop :=
  ∃ w : R.Walk (R.startFor starter) m, ChessRules.Walk.ClockBound 149 150 0 w

/-- FIDE 75-move + `k`-fold repetition reachability from `R.startFor starter` to exact
    full state `m` (`maxNonFinalClock 0 ≤ 149 ∧ endClock 0 ≤ 150 ∧ maxRep < k`). -/
def FideReach (R : ChessRules) (starter : Color) (k : Nat) (m : R.State) : Prop :=
  ∃ w : R.Walk (R.startFor starter) m,
    ChessRules.Walk.ClockBound 149 150 0 w ∧ KFoldOk R k w

/-- FIDE 75-move-only reachability from standard White-first start `R.startWhite`. -/
def FideReachW_75only (R : ChessRules) (m : R.State) : Prop :=
  FideReach75 R Color.white m

/-- FIDE 75-move-only reachability from mirrored Black-first start `R.startBlack`. -/
def FideReachB_75only (R : ChessRules) (m : R.State) : Prop :=
  FideReach75 R Color.black m

/-- FIDE 75-move + `k`-fold reachability from standard White-first start `R.startWhite`. -/
def FideReachW (R : ChessRules) (k : Nat) (m : R.State) : Prop :=
  FideReach R Color.white k m

/-- FIDE 75-move + `k`-fold reachability from mirrored Black-first start `R.startBlack`. -/
def FideReachB (R : ChessRules) (k : Nat) (m : R.State) : Prop :=
  FideReach R Color.black k m

/-- Exact explicit-clock characterization of `FideReach` via `FideLoopErasure.fide75_iff_explicit`. -/
theorem fideReach_iff_explicit (R : ChessRules) (starter : Color) (k : Nat) (m : R.State) :
    FideReach R starter k m ↔
      ∃ w : R.Walk (R.startFor starter) m,
        w.maxNonFinalClock 0 ≤ 149 ∧ w.endClock 0 ≤ 150 ∧ w.maxRep < k := by
  unfold FideReach KFoldOk
  constructor
  · rintro ⟨w, hcb, hrep⟩
    have ⟨hmnf, hend⟩ := (ChessRules.Walk.fide75_iff_explicit w).mp hcb
    exact ⟨w, hmnf, hend, hrep⟩
  · rintro ⟨w, hmnf, hend, hrep⟩
    exact ⟨w, (ChessRules.Walk.fide75_iff_explicit w).mpr ⟨hmnf, hend⟩, hrep⟩

/-- Exact match between `FideReach R starter 5 m` and Wave-1's `R.FIDEFullMateReachable starter m`
    (`Nonempty (R.FIDEMateGame starter m)`) for every checkmate `m`. -/
theorem fideReach_five_iff_fideFullMateReachable (R : ChessRules) (starter : Color)
    {m : R.State} (hmate : R.isMate m) :
    FideReach R starter 5 m ↔ R.FIDEFullMateReachable starter m := by
  constructor
  · rintro ⟨w, h75, h5⟩
    exact ⟨{ walk := w, isMate_end := hmate, seventyFive := h75,
             fiveFold := (kFoldOk_five_iff_fiveFoldOk w).mp h5 }⟩
  · rintro ⟨G⟩
    exact ⟨G.walk, G.seventyFive, (kFoldOk_five_iff_fiveFoldOk G.walk).mpr G.fiveFold⟩

/-- General `k`-fold vacuity on `ChessRules` via `Walk.eraseAllLoops` (for ALL `k ≥ 2`,
    both starters, and every target state `m`). -/
theorem fide_reach_generic_kfold_eq_75only (R : ChessRules) (starter : Color)
    {k : Nat} (hk : 2 ≤ k) (m : R.State) :
    FideReach R starter k m ↔ FideReach75 R starter m := by
  constructor
  · rintro ⟨w, h75, _⟩
    exact ⟨w, h75⟩
  · rintro ⟨w, h75⟩
    let er := ChessRules.Walk.eraseAllLoops w
    have hcb : ChessRules.Walk.ClockBound 149 150 0 er.1 := er.2.2.2.2 149 150 0 h75
    have hmax1 : er.1.maxRep = 1 := (ChessRules.Walk.eraseAllLoops_maxRep_and_segments w).1
    exact ⟨er.1, hcb, by unfold KFoldOk; omega⟩

/-- **Headline `k`-Fold Vacuity Theorem (White-first):**
    For ALL `k ≥ 2` (including FIDE 5-fold `k = 5`, 3-fold `k = 3`, and strictly simple `k = 2`),
    `FideReachW R k m ↔ FideReachW_75only R m`. -/
theorem fide_reach_kfold_eq_75only (R : ChessRules) {k : Nat} (hk : 2 ≤ k) (m : R.State) :
    FideReachW R k m ↔ FideReachW_75only R m :=
  fide_reach_generic_kfold_eq_75only R Color.white hk m

/-- **Headline `k`-Fold Vacuity Theorem (Black-first):**
    For ALL `k ≥ 2`, `FideReachB R k m ↔ FideReachB_75only R m`. -/
theorem fide_reachB_kfold_eq_75only (R : ChessRules) {k : Nat} (hk : 2 ≤ k) (m : R.State) :
    FideReachB R k m ↔ FideReachB_75only R m :=
  fide_reach_generic_kfold_eq_75only R Color.black hk m

/-- Direct structural conversion between `ChessRules.Walk` and
    `(FideEpochVacuity.chessRulesEpochGraph R).Walk`, certifying exact agreement with
    Wave-4's `FideEpochVacuity.chessRules_fide_kfold_vacuity`. -/
private def walkToEpochWalk {R : ChessRules} {s₁ s₂ : R.State} :
    R.Walk s₁ s₂ → (FideEpochVacuity.chessRulesEpochGraph R).Walk s₁ s₂
  | .nil s => .nil s
  | .cons mv h rest => .cons mv h (walkToEpochWalk rest)

private def epochWalkToWalk {R : ChessRules} {s₁ s₂ : R.State} :
    (FideEpochVacuity.chessRulesEpochGraph R).Walk s₁ s₂ → R.Walk s₁ s₂
  | .nil s => .nil s
  | .cons mv h rest => .cons mv h (epochWalkToWalk rest)

private theorem walkToEpochWalk_clockBound {R : ChessRules} {B₁ B₂ : Nat}
    {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    ∀ c₀ : Nat,
      FideEpochVacuity.EpochGraph.Walk.ClockBound B₁ B₂ c₀ (walkToEpochWalk w) ↔
      ChessRules.Walk.ClockBound B₁ B₂ c₀ w := by
  induction w with
  | nil _ => intro _; exact Iff.rfl
  | cons mv _ _ ih =>
    intro c₀
    simp only [walkToEpochWalk, FideEpochVacuity.EpochGraph.Walk.ClockBound,
      ChessRules.Walk.ClockBound]
    have hsc : (FideEpochVacuity.chessRulesEpochGraph R).stepClock mv c₀ = R.stepClock mv c₀ := rfl
    rw [hsc]
    exact and_congr_right (fun _ => ih (R.stepClock mv c₀))

private theorem epochWalkToWalk_clockBound {R : ChessRules} {B₁ B₂ : Nat}
    {s₁ s₂ : R.State} (w : (FideEpochVacuity.chessRulesEpochGraph R).Walk s₁ s₂) :
    ∀ c₀ : Nat,
      ChessRules.Walk.ClockBound B₁ B₂ c₀ (epochWalkToWalk w) ↔
      FideEpochVacuity.EpochGraph.Walk.ClockBound B₁ B₂ c₀ w := by
  induction w with
  | nil _ => intro _; exact Iff.rfl
  | cons mv _ _ ih =>
    intro c₀
    simp only [epochWalkToWalk, FideEpochVacuity.EpochGraph.Walk.ClockBound,
      ChessRules.Walk.ClockBound]
    have hsc : (FideEpochVacuity.chessRulesEpochGraph R).stepClock mv c₀ = R.stepClock mv c₀ := rfl
    rw [hsc]
    exact and_congr_right (fun _ => ih (R.stepClock mv c₀))

private theorem walkToEpochWalk_vertices {R : ChessRules} {s₁ s₂ : R.State}
    (w : R.Walk s₁ s₂) :
    (walkToEpochWalk w).vertices = w.states := by
  induction w with
  | nil _ => rfl
  | cons _ _ _ ih => simp [walkToEpochWalk, FideEpochVacuity.EpochGraph.Walk.vertices,
      ChessRules.Walk.states, ih]

private theorem epochWalkToWalk_states {R : ChessRules} {s₁ s₂ : R.State}
    (w : (FideEpochVacuity.chessRulesEpochGraph R).Walk s₁ s₂) :
    (epochWalkToWalk w).states = w.vertices := by
  induction w with
  | nil _ => rfl
  | cons _ _ _ ih => simp [epochWalkToWalk, FideEpochVacuity.EpochGraph.Walk.vertices,
      ChessRules.Walk.states, ih]

/-- Exact equivalence between `FideReach R starter k m` and Wave-4's
    `(FideEpochVacuity.chessRulesEpochGraph R).ReachableFideKFold 149 150 k (R.startFor starter) m`. -/
theorem fideReach_iff_epochGraph_reach (R : ChessRules) (starter : Color)
    (k : Nat) (m : R.State) :
    FideReach R starter k m ↔
      (FideEpochVacuity.chessRulesEpochGraph R).ReachableFideKFold 149 150 k (R.startFor starter) m := by
  constructor
  · rintro ⟨w, hcb, hkfold⟩
    refine ⟨walkToEpochWalk w, ?_, ?_⟩
    · exact (FideEpochVacuity.EpochGraph.Walk.clockBound_iff_epochClockOk (by omega) _).mp
        ((walkToEpochWalk_clockBound w 0).mpr hcb)
    · intro x
      unfold FideEpochVacuity.EpochGraph.Walk.repCount
      rw [walkToEpochWalk_vertices w]
      exact (kFoldOk_iff_forall_repCount w).mp hkfold x
  · rintro ⟨w, hok, hkfold⟩
    refine ⟨epochWalkToWalk w, ?_, ?_⟩
    · exact (epochWalkToWalk_clockBound w 0).mpr
        ((FideEpochVacuity.EpochGraph.Walk.clockBound_iff_epochClockOk (by omega) w).mpr hok)
    · rw [kFoldOk_iff_forall_repCount]
      intro x
      unfold ChessRules.Walk.repCount
      rw [epochWalkToWalk_states w]
      exact hkfold x

/-- Exact `R.mirrorState` duality between opposite starters for FIDE-75 reachability. -/
theorem fideReach75_flip_iff_mirror (R : ChessRules) (starter : Color) (m : R.State) :
    FideReach75 R starter.flip m ↔ FideReach75 R starter (R.mirrorState m) := by
  constructor
  · rintro ⟨w, hcb⟩
    have hstart : R.mirrorState (R.startFor starter.flip) = R.startFor starter := by
      rw [R.mirrorState_startFor, Color.flip_flip]
    exact ⟨w.mirror.castStart hstart,
      (ChessRules.Walk.castStart_clockBound hstart _).mpr (ChessRules.Walk.clockBound_mirror hcb)⟩
  · rintro ⟨w, hcb⟩
    have hstart : R.mirrorState (R.startFor starter) = R.startFor starter.flip :=
      R.mirrorState_startFor starter
    let w' : R.Walk (R.startFor starter.flip) m :=
      (w.mirror.castStart hstart).castEnd (R.mirrorState_invol m)
    have hcb' : ChessRules.Walk.ClockBound 149 150 0 w' :=
      (ChessRules.Walk.castEnd_clockBound (R.mirrorState_invol m) _).mpr
        ((ChessRules.Walk.castStart_clockBound hstart _).mpr (ChessRules.Walk.clockBound_mirror hcb))
    exact ⟨w', hcb'⟩

/-- Exact `R.mirrorState` duality between opposite starters for FIDE-(75, k) reachability. -/
theorem fideReach_flip_iff_mirror (R : ChessRules) (starter : Color) (k : Nat) (m : R.State) :
    FideReach R starter.flip k m ↔ FideReach R starter k (R.mirrorState m) := by
  constructor
  · rintro ⟨w, hcb, hkfold⟩
    have hstart : R.mirrorState (R.startFor starter.flip) = R.startFor starter := by
      rw [R.mirrorState_startFor, Color.flip_flip]
    refine ⟨w.mirror.castStart hstart,
      (ChessRules.Walk.castStart_clockBound hstart _).mpr (ChessRules.Walk.clockBound_mirror hcb), ?_⟩
    unfold KFoldOk at hkfold ⊢
    rw [ChessRules.Walk.castStart_maxRep, ChessRules.Walk.maxRep_mirror]
    exact hkfold
  · rintro ⟨w, hcb, hkfold⟩
    have hstart : R.mirrorState (R.startFor starter) = R.startFor starter.flip :=
      R.mirrorState_startFor starter
    let w' : R.Walk (R.startFor starter.flip) m :=
      (w.mirror.castStart hstart).castEnd (R.mirrorState_invol m)
    have hcb' : ChessRules.Walk.ClockBound 149 150 0 w' :=
      (ChessRules.Walk.castEnd_clockBound (R.mirrorState_invol m) _).mpr
        ((ChessRules.Walk.castStart_clockBound hstart _).mpr (ChessRules.Walk.clockBound_mirror hcb))
    have hrep' : KFoldOk R k w' := by
      unfold KFoldOk at hkfold ⊢
      have hcastEndMax : ∀ {a b b' : R.State} (he : b = b') (u : R.Walk a b),
          (u.castEnd he).maxRep = u.maxRep := by
        intro a b b' he u; cases he; rfl
      dsimp only [w']
      rw [hcastEndMax, ChessRules.Walk.castStart_maxRep, ChessRules.Walk.maxRep_mirror]
      exact hkfold
    exact ⟨w', hcb', hrep'⟩

theorem fideReachB_iff_fideReachW_mirror (R : ChessRules) (k : Nat) (m : R.State) :
    FideReachB R k m ↔ FideReachW R k (R.mirrorState m) :=
  fideReach_flip_iff_mirror R Color.white k m

theorem fideReachB_75only_iff_fideReachW_75only_mirror (R : ChessRules) (m : R.State) :
    FideReachB_75only R m ↔ FideReachW_75only R (R.mirrorState m) :=
  fideReach75_flip_iff_mirror R Color.white m

/-!
### Part 2: Exact FIDE Forward-Closure Channels `(B1a)`, `(F-B4)`, `(B1b)`, `(B2)`, `(B3-k)`
-/

/-- A state `s` is **reset-ready** iff it admits at least one legal reset move
    (pawn move or capture). -/
def IsResetReady (R : ChessRules) (s : R.State) : Prop :=
  ∃ (mv : R.Move) (s' : R.State), R.LegalStep s mv s' ∧ R.isReset mv = true

/-- **Channel `(B1a)` — Clock-Dominated Splicing:**
    An opposite-starter FIDE-75 valid non-terminal prefix `altPrefix : startFor starter.flip ~> v`
    arrives at the exact full state `v` with halfmove clock `≤ c_orig`.
    Then ANY FIDE-75 valid suffix `suf : v ~> m` splices with ZERO clock inflation,
    and global loop erasure eliminates ALL `k`-fold repetitions (`k ≥ 2`) simultaneously! -/
def ChannelB1a (R : ChessRules) (starter : Color) (c_orig : Nat) (v : R.State) : Prop :=
  ∃ altPrefix : R.Walk (R.startFor starter.flip) v,
    ChessRules.Walk.ClockBound 149 149 0 altPrefix ∧
    altPrefix.endClock 0 ≤ c_orig

/-- **Clock-0 Special Case of `(B1a)`:** `altPrefix` ends at halfmove clock `0`
    (automatically satisfied whenever `altPrefix` ends on a pawn move or capture!). -/
def ChannelB1aZero (R : ChessRules) (starter : Color) (v : R.State) : Prop :=
  ∃ altPrefix : R.Walk (R.startFor starter.flip) v,
    ChessRules.Walk.ClockBound 149 149 0 altPrefix ∧
    altPrefix.endClock 0 = 0

theorem channelB1aZero_imp_channelB1a {R : ChessRules} {starter : Color}
    {v : R.State} (h0 : ChannelB1aZero R starter v) (c_orig : Nat) :
    ChannelB1a R starter c_orig v := by
  rcases h0 with ⟨altPrefix, hcb, hclk⟩
  exact ⟨altPrefix, hcb, by omega⟩

/-- Helper: any FIDE-75 non-terminal opposite-starter prefix ending on a reset move
    (`R.isReset mv = true`) automatically satisfies `ChannelB1aZero` (and hence `ChannelB1a`
    for EVERY `c_orig`). -/
theorem channelB1aZero_of_reset_end {R : ChessRules} {starter : Color}
    {u v : R.State} (p : R.Walk (R.startFor starter.flip) u)
    (mv : R.Move) (hstep : R.LegalStep u mv v)
    (hpCb : ChessRules.Walk.ClockBound 149 149 0 p)
    (hres : R.isReset mv = true) :
    ChannelB1aZero R starter v := by
  let altPrefix : R.Walk (R.startFor starter.flip) v := p.append (.cons mv hstep (.nil v))
  have hstepCb : ChessRules.Walk.ClockBound 149 149 (p.endClock 0) (.cons mv hstep (.nil v)) := by
    have hpEnd : p.endClock 0 ≤ 149 :=
      ((ChessRules.Walk.clockBound_iff_maxNonFinal_and_end p).mp hpCb).2
    refine ⟨hpEnd, ?_⟩
    simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, hres]
  refine ⟨altPrefix, ChessRules.Walk.clockBound_append hpCb hstepCb, ?_⟩
  dsimp only [altPrefix]
  rw [ChessRules.Walk.append_endClock]
  simp [ChessRules.Walk.endClock, ChessRules.stepClock, hres]

/-- **Soundness of Channel `(B1a)`:**
    Clock-dominated splicing + `eraseAllLoops` upgrades ANY FIDE-75 mating walk
    `origPrefix ++ suf` through `v` to an opposite-starter FIDE-(75, k) mating walk
    ending at the exact full state `m` for ALL `k ≥ 2`. -/
theorem fide_channel_B1a_sound (R : ChessRules) {starter : Color} {k : Nat} (hk : 2 ≤ k)
    {v m : R.State}
    (origPrefix : R.Walk (R.startFor starter) v)
    (suf : R.Walk v m)
    (hmate : R.isMate m)
    (horig : ChessRules.Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hB1a : ChannelB1a R starter (origPrefix.endClock 0) v) :
    FideReach R starter.flip k m := by
  rcases hB1a with ⟨altPrefix, haltCb, hclk⟩
  have hsuf_orig : ChessRules.Walk.ClockBound 149 150 (origPrefix.endClock 0) suf :=
    ChessRules.Walk.clockBound_split_right horig
  have hsuf_new : ChessRules.Walk.ClockBound 149 150 (altPrefix.endClock 0) suf :=
    ChessRules.Walk.clockBound_mono hclk hsuf_orig
  have hcb_spliced : ChessRules.Walk.ClockBound 149 150 0 (altPrefix.append suf) :=
    ChessRules.Walk.clockBound_append haltCb hsuf_new
  rcases ChessRules.Walk.eraseAllLoops_fide_mate_game (altPrefix.append suf) hmate hcb_spliced with
    ⟨G, _, _, hmax1, _, _, _, _⟩
  exact ⟨G.walk, G.seventyFive, by unfold KFoldOk; omega⟩

/-- **Channel (F-B4) — exact quiet-epoch endpoints.**
    B1b implies this condition. The original quiet walk has no clock or length bound.
    The reset clause covers even a zero-step walk at a reset-ready non-mate.
    The alternative must reach the same full endpoint. A suffix-specific rights
    relaxation or a route only to the eventual mate does not suffice for that clause.
    The soundness theorem decomposes any clock-bounded mating
    suffix `suf : v ~> m` at the **END of the current quiet epoch** starting at `v`:
    - **(Reset-terminated quiet epoch):** For every reset-ready state `Q` reachable from `v`
      by an all-quiet walk `qWalk : v ~> Q`, there exists ANY FIDE-75 non-terminal walk
      `alt : startFor starter.flip ~> Q` with `ClockBound 149 149 0 alt` (so `alt ++ [r] ++ tail`
      resets the clock to `0` at the first reset `r : Q → y` and replays `tail` verbatim!).
    - **(Mate-terminated quiet epoch):** For every checkmate `m` reachable from `v` by an
      all-quiet walk `qWalk : v ~> m`, there exists ANY FIDE-75 valid walk
      `alt : startFor starter.flip ~> m` with `ClockBound 149 150 0 alt` (including exact
      ply-150 checkmate precedence!).
    Note that `alt` need NOT pass through `v` and MAY use arbitrary resets along the way! -/
def ChannelB4EpochEnd (R : ChessRules) (starter : Color) (v : R.State) : Prop :=
  (∀ (Q : R.State) (qWalk : R.Walk v Q),
    qWalk.allQuiet → IsResetReady R Q →
    ∃ alt : R.Walk (R.startFor starter.flip) Q,
      ChessRules.Walk.ClockBound 149 149 0 alt) ∧
  (∀ (m : R.State) (qWalk : R.Walk v m),
    qWalk.allQuiet → R.isMate m →
    ∃ alt : R.Walk (R.startFor starter.flip) m,
      ChessRules.Walk.ClockBound 149 150 0 alt)

/-- **Soundness of Channel `(F-B4)` (Generalized Epoch-End Replacement):**
    Replaces the entire initial quiet epoch of `suf` (up to either the first reset `r : Q → y`
    or a quiet-reachable checkmate `m`), replays the post-reset `tail` verbatim at clock `0`,
    and applies `eraseAllLoops` to eliminate ALL `k`-fold repetitions for ALL `k ≥ 2`! -/
theorem fide_channel_B4_epochEnd_sound (R : ChessRules) {starter : Color} {k : Nat} (hk : 2 ≤ k)
    {v m : R.State}
    (origPrefix : R.Walk (R.startFor starter) v)
    (suf : R.Walk v m)
    (hmate : R.isMate m)
    (horig : ChessRules.Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hB4 : ChannelB4EpochEnd R starter v) :
    FideReach R starter.flip k m := by
  rcases hB4 with ⟨hResetEnd, hMateEnd⟩
  match ChessRules.Walk.splitFirstReset suf with
  | ChessRules.Walk.FirstResetSplit.hasReset qWalk r hstep tail hq hres hdecomp =>
    rename_i Q y
    rcases hResetEnd Q qWalk hq ⟨r, y, hstep, hres⟩ with ⟨alt, haltCb⟩
    have haltEnd : alt.endClock 0 ≤ 149 :=
      ((ChessRules.Walk.clockBound_iff_maxNonFinal_and_end alt).mp haltCb).2
    have htail_cb0 : ChessRules.Walk.ClockBound 149 150 0 tail := by
      rw [hdecomp] at horig
      have horig_assoc :=
        (ChessRules.Walk.append_assoc_clockBound_hc origPrefix qWalk (.cons r hstep tail) 0).mp horig
      have hrest_all := ChessRules.Walk.clockBound_split_right horig_assoc
      have hrest_step := hrest_all.2
      simp only [ChessRules.stepClock, hres, ↓reduceIte] at hrest_step
      exact hrest_step
    have htail_new :
        ChessRules.Walk.ClockBound 149 150 (alt.endClock 0) (.cons r hstep tail) := by
      refine ⟨haltEnd, ?_⟩
      simp only [ChessRules.stepClock, hres, ↓reduceIte]
      exact htail_cb0
    let w_spliced : R.Walk (R.startFor starter.flip) m :=
      alt.append (.cons r hstep tail)
    have hcb_spliced : ChessRules.Walk.ClockBound 149 150 0 w_spliced :=
      ChessRules.Walk.clockBound_append haltCb htail_new
    rcases ChessRules.Walk.eraseAllLoops_fide_mate_game w_spliced hmate hcb_spliced with
      ⟨G, _, _, hmax1, _, _, _, _⟩
    exact ⟨G.walk, G.seventyFive, by unfold KFoldOk; omega⟩
  | ChessRules.Walk.FirstResetSplit.allQuiet hq_all =>
    rcases hMateEnd m suf hq_all hmate with ⟨alt, haltCb⟩
    rcases ChessRules.Walk.eraseAllLoops_fide_mate_game alt hmate haltCb with
      ⟨G, _, _, hmax1, _, _, _, _⟩
    exact ⟨G.walk, G.seventyFive, by unfold KFoldOk; omega⟩

/-- **Channel `(B1b)` — Local Quiet-Epoch Eccentricity Splicing:**
    An opposite-starter FIDE-75 non-terminal prefix `altPrefix` reaches exact full state `v`
    with clock `c₀ := altPrefix.endClock 0`, AND `v` has local quiet-epoch eccentricity bounds
    `(D_q, D_q_mate)`:
    - `c₀ + D_q ≤ 149`, and every reset-ready state `s_last` quiet-reachable from `v`
      admits an all-quiet walk `q_short : v ~> s_last` of length `≤ D_q`;
    - `c₀ + D_q_mate ≤ 150`, and every checkmate `s_m` quiet-reachable from `v`
      admits an all-quiet walk `q_short : v ~> s_m` of length `≤ D_q_mate`.
    Directly subsumed by Generalized Epoch-End Replacement `(F-B4)`! -/
def ChannelB1b (R : ChessRules) (starter : Color) (v : R.State) : Prop :=
  ∃ (altPrefix : R.Walk (R.startFor starter.flip) v) (D_q D_q_mate : Nat),
    ChessRules.Walk.ClockBound 149 149 0 altPrefix ∧
    altPrefix.endClock 0 + D_q ≤ 149 ∧
    altPrefix.endClock 0 + D_q_mate ≤ 150 ∧
    (∀ (s_last : R.State) (q : R.Walk v s_last),
      q.allQuiet → IsResetReady R s_last →
      ∃ q_short : R.Walk v s_last, q_short.allQuiet ∧ q_short.length ≤ D_q) ∧
    (∀ (s_m : R.State) (q : R.Walk v s_m),
      q.allQuiet → R.isMate s_m →
      ∃ q_short : R.Walk v s_m, q_short.allQuiet ∧ q_short.length ≤ D_q_mate)

/-- Direct reduction: local quiet-epoch eccentricity `(B1b)` is a special case of
    Generalized Epoch-End Replacement `(F-B4)`. -/
theorem channelB1b_imp_channelB4EpochEnd {R : ChessRules} {starter : Color} {v : R.State}
    (hB1b : ChannelB1b R starter v) : ChannelB4EpochEnd R starter v := by
  rcases hB1b with ⟨altPrefix, D_q, D_q_mate, haltCb, hDq, hDq_mate, hshort_reset, hshort_mate⟩
  constructor
  · intro Q qWalk hq hrr
    rcases hshort_reset Q qWalk hq hrr with ⟨q_short, hqs_quiet, hqs_len⟩
    have hcb_qs : ChessRules.Walk.ClockBound 149 149 (altPrefix.endClock 0) q_short :=
      ChessRules.Walk.clockBound_149_of_allQuiet hqs_quiet (by omega)
    exact ⟨altPrefix.append q_short, ChessRules.Walk.clockBound_append haltCb hcb_qs⟩
  · intro m qWalk hq hm
    rcases hshort_mate m qWalk hq hm with ⟨q_short, hqs_quiet, hqs_len⟩
    have hnone_qs : q_short.firstResetDist = none :=
      (ChessRules.Walk.allQuiet_iff_firstResetDist_none q_short).mp hqs_quiet
    have hcb_qs : ChessRules.Walk.ClockBound 149 150 (altPrefix.endClock 0) q_short :=
      ChessRules.Walk.clockBound_of_allQuiet hnone_qs (by omega)
    exact ⟨altPrefix.append q_short, ChessRules.Walk.clockBound_append haltCb hcb_qs⟩

/-- Convenience constructor: uniform quiet-component eccentricity `ecc` with
    `altPrefix.endClock 0 + ecc ≤ 149` immediately certifies `ChannelB1b`
    (matching `HalfClock.quietEccentricity_fide_splicing`). -/
theorem channelB1b_of_uniform_ecc {R : ChessRules} {starter : Color}
    {v : R.State} {ecc : Nat}
    (altPrefix : R.Walk (R.startFor starter.flip) v)
    (haltCb : ChessRules.Walk.ClockBound 149 149 0 altPrefix)
    (hecc_bd : altPrefix.endClock 0 + ecc ≤ 149)
    (hecc : ∀ (u : R.State) (q : R.Walk v u),
      q.allQuiet → ∃ q_short : R.Walk v u, q_short.allQuiet ∧ q_short.length ≤ ecc) :
    ChannelB1b R starter v :=
  ⟨altPrefix, ecc, ecc, haltCb, hecc_bd, by omega,
   fun s_last q hq _ => hecc s_last q hq,
   fun s_m q hq _ => hecc s_m q hq⟩

/-- Convenience constructor: forced early reset within `r` quiet plies
    (`altPrefix.endClock 0 + r ≤ 149`, matching `HalfClock.forcedEarlyReset_fide_splicing`)
    immediately certifies `ChannelB1b`. -/
theorem channelB1b_of_forced_early_reset {R : ChessRules} {starter : Color}
    {v : R.State} {r : Nat}
    (altPrefix : R.Walk (R.startFor starter.flip) v)
    (haltCb : ChessRules.Walk.ClockBound 149 149 0 altPrefix)
    (hr_bd : altPrefix.endClock 0 + r ≤ 149)
    (hforced : ∀ {u : R.State} (q : R.Walk v u), q.allQuiet → q.length ≤ r) :
    ChannelB1b R starter v :=
  channelB1b_of_uniform_ecc altPrefix haltCb hr_bd (fun _ q hq => ⟨q, hq, hforced q hq⟩)

/-- **Soundness of Channel `(B1b)` (direct corollary of `fide_channel_B4_epochEnd_sound`):**
    Local quiet-epoch eccentricity splicing + `eraseAllLoops` upgrades ANY FIDE-75 mating walk
    `origPrefix ++ suf` through `v` to an opposite-starter FIDE-(75, k) mating walk ending
    at exact `m` for ALL `k ≥ 2`. -/
theorem fide_channel_B1b_sound (R : ChessRules) {starter : Color} {k : Nat} (hk : 2 ≤ k)
    {v m : R.State}
    (origPrefix : R.Walk (R.startFor starter) v)
    (suf : R.Walk v m)
    (hmate : R.isMate m)
    (horig : ChessRules.Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hB1b : ChannelB1b R starter v) :
    FideReach R starter.flip k m :=
  fide_channel_B4_epochEnd_sound R hk origPrefix suf hmate horig
    (channelB1b_imp_channelB4EpochEnd hB1b)

/-- FIDE 75-move no-castling reachability: there exists a FIDE-75 valid walk from
    `R.startFor starter` to `m` executing ZERO castling moves (`w.IsNoCastle`). -/
def FideNoCastleReach75 (R : ChessRules) (starter : Color) (m : R.State) : Prop :=
  ∃ w : R.Walk (R.startFor starter) m,
    w.IsNoCastle ∧ ChessRules.Walk.ClockBound 149 150 0 w

/-- Any legal walk starting from a state with `v.rights = Rights.empty` is
    automatically castling-free (`suf.IsNoCastle`), directly from `ChessRules.step_rights`. -/
theorem walk_isNoCastle_of_rights_empty {R : ChessRules} {v m : R.State}
    (hEmpty : v.rights = Rights.empty) (suf : R.Walk v m) :
    suf.IsNoCastle := by
  unfold ChessRules.Walk.IsNoCastle
  have hle : suf.usedRights ≤ Rights.empty := by
    rw [← hEmpty]
    exact suf.walk_rights.1
  exact Rights.sub_antisymm hle (Rights.empty_sub _)

/-- Any legal walk whose visited states stay inside a cage `C` whose internal edges
    forbid castling is automatically `IsNoCastle`. -/
theorem walk_isNoCastle_of_inside_cage {R : ChessRules} {C : R.State → Prop}
    (hCageNC : ∀ {u mv v}, C u → R.LegalStep u mv v → C v → R.usedRights mv = Rights.empty)
    {a b : R.State} (w : R.Walk a b) (hall : ∀ x ∈ w.states, C x) :
    w.IsNoCastle := by
  induction w with
  | nil _ => rfl
  | cons mv hstep rest ih =>
    rename_i u v _
    have hu : C u := hall u (List.mem_cons_self ..)
    have hv : C v := hall v (List.mem_cons_of_mem u rest.states_head_mem)
    exact (ChessRules.Walk.isNoCastle_cons_iff mv hstep rest).mpr
      ⟨hCageNC hu hstep hv, ih (fun x hx => hall x (List.mem_cons_of_mem u hx))⟩

/-- **Channel `(B2)` — Path-Level Castling-Free FIDE Sink (Referee `R3` Gate-2 Locked):**
    Requires all three conditions
    1. `origPrefix.IsNoCastle` (ZERO castling moves along the entire prefix entering `v`,
       matching `CageExitCutset.cage_exit_cutset_noCastle_sink` — NEVER merely terminal `cr = 0`!),
    2. `v.rights = Rights.empty` (forcing every future continuation `suf` to be `IsNoCastle`), AND
    3. an explicit FIDE no-castling pairing certificate on `R`. -/
def ChannelB2NoCastle (R : ChessRules) (starter : Color)
    {v : R.State} (origPrefix : R.Walk (R.startFor starter) v) : Prop :=
  origPrefix.IsNoCastle ∧
  v.rights = Rights.empty ∧
  (∀ m : R.State, R.isMate m →
    FideNoCastleReach75 R starter m → FideReach75 R starter.flip m)

/-- **Soundness of Channel `(B2)` (Path-Level Castling-Free FIDE Sink):**
    From `origPrefix.IsNoCastle`, `v.rights = Rights.empty`, and FIDE no-castling pairing,
    concludes `FideReach R starter.flip k m` for ALL `k ≥ 2` via `eraseAllLoops`. -/
theorem fide_channel_B2_noCastle_sound (R : ChessRules) {starter : Color} {k : Nat} (hk : 2 ≤ k)
    {v m : R.State}
    (origPrefix : R.Walk (R.startFor starter) v)
    (suf : R.Walk v m)
    (hmate : R.isMate m)
    (horig : ChessRules.Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hPrefixNC : origPrefix.IsNoCastle)
    (hRightsEmpty : v.rights = Rights.empty)
    (hNoCastlePaired : ∀ s : R.State, R.isMate s →
      FideNoCastleReach75 R starter s → FideReach75 R starter.flip s) :
    FideReach R starter.flip k m := by
  have hsuf_nc : suf.IsNoCastle := walk_isNoCastle_of_rights_empty hRightsEmpty suf
  have hfull_nc : (origPrefix.append suf).IsNoCastle :=
    (ChessRules.Walk.isNoCastle_append_iff origPrefix suf).mpr ⟨hPrefixNC, hsuf_nc⟩
  have h75_opp : FideReach75 R starter.flip m :=
    hNoCastlePaired m hmate ⟨origPrefix.append suf, hfull_nc, horig⟩
  exact (fide_reach_generic_kfold_eq_75only R starter.flip hk m).mpr h75_opp

/-- Forward closure of a general sink `Z` along any legal `ChessRules.Walk`. -/
theorem forward_closed_walk {R : ChessRules} {Z : R.State → Prop}
    (hZ_closed : ∀ {u mv v}, Z u → R.LegalStep u mv v → Z v)
    {a b : R.State} (ha : Z a) (w : R.Walk a b) : Z b := by
  induction w with
  | nil _ => exact ha
  | cons _ hstep _ ih => exact ih (hZ_closed ha hstep)

/-- **Soundness of Channel `(B2)` (General Forward-Closed FIDE-Paired Sink `Z`):** -/
theorem fide_channel_B2_sink_sound (R : ChessRules) {starter : Color} {k : Nat} (hk : 2 ≤ k)
    {Z : R.State → Prop}
    (hZ_closed : ∀ {u mv v}, Z u → R.LegalStep u mv v → Z v)
    (hZ_fide_paired : ∀ s : R.State, Z s → R.isMate s →
      FideReach75 R starter s → FideReach75 R starter.flip s)
    {v m : R.State}
    (origPrefix : R.Walk (R.startFor starter) v)
    (suf : R.Walk v m)
    (hmate : R.isMate m)
    (horig : ChessRules.Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hZv : Z v) :
    FideReach R starter.flip k m := by
  have hZm : Z m := forward_closed_walk hZ_closed hZv suf
  have h75_opp : FideReach75 R starter.flip m :=
    hZ_fide_paired m hZm hmate ⟨origPrefix.append suf, horig⟩
  exact (fide_reach_generic_kfold_eq_75only R starter.flip hk m).mpr h75_opp

/-- Combined direct discharge predicate
    `(B1a) ∨ (B1b) ∨ (F-B4) ∨ (B2_noCastle) ∨ (B2_sink Z)`
    evaluated at the exact actual prefix `pref : R.Walk (R.startFor starter) x`. -/
def DirectExitDischarged (R : ChessRules) (starter : Color) (Z : R.State → Prop)
    {x : R.State} (pref : R.Walk (R.startFor starter) x) : Prop :=
  ChannelB1a R starter (pref.endClock 0) x ∨
  ChannelB1b R starter x ∨
  ChannelB4EpochEnd R starter x ∨
  ChannelB2NoCastle R starter pref ∨
  Z x

/-- Combined soundness of all direct channels `(B1a) ∨ (B1b) ∨ (F-B4) ∨ (B2)`. -/
theorem fide_direct_exit_sound (R : ChessRules) {starter : Color} {k : Nat} (hk : 2 ≤ k)
    {Z : R.State → Prop}
    (hZ_closed : ∀ {u mv v}, Z u → R.LegalStep u mv v → Z v)
    (hZ_fide_paired : ∀ s : R.State, Z s → R.isMate s →
      FideReach75 R starter s → FideReach75 R starter.flip s)
    {v m : R.State}
    (origPrefix : R.Walk (R.startFor starter) v)
    (suf : R.Walk v m)
    (hmate : R.isMate m)
    (horig : ChessRules.Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hDirect : DirectExitDischarged R starter Z origPrefix) :
    FideReach R starter.flip k m := by
  rcases hDirect with hB1a | hB1b | hB4 | ⟨hNC, hEmpty, hPaired⟩ | hZv
  · exact fide_channel_B1a_sound R hk origPrefix suf hmate horig hB1a
  · exact fide_channel_B1b_sound R hk origPrefix suf hmate horig hB1b
  · exact fide_channel_B4_epochEnd_sound R hk origPrefix suf hmate horig hB4
  · exact fide_channel_B2_noCastle_sound R hk origPrefix suf hmate horig hNC hEmpty hPaired
  · exact fide_channel_B2_sink_sound R hk hZ_closed hZ_fide_paired origPrefix suf hmate horig hZv

/-- **Channel `(B3-bound)` — Finite Bounded-Depth Zero-Mate Pocket Induction (`bound : Nat`,
    simultaneously covering `B3-1`, `B3-2`, `B3-3`, `B3-6`, and any finite depth `bound`):**
    The prefix `origPrefix : R.Walk (R.startFor starter) v` sits at depth `d₀ < bound` in a
    zero-mate pocket `Pocket` carrying the exact actual FIDE-valid prefix (ZERO clock loss!):
    1. No state in the pocket is checkmate (`∀ d x pref, d < bound → Pocket d pref → ¬ R.isMate x`).
    2. Every legal step `x --(mv)--> y` from any FIDE-valid pocket prefix `pref`
       (`ClockBound 149 149 0 pref`) extends `pref` to `pref' := pref ++ [mv]` and EITHER
       strictly decreases depth (`d' < d`) OR exits the pocket directly into
       `(B1a) ∨ (B1b) ∨ (F-B4) ∨ (B2)`! -/
def ChannelB3 (R : ChessRules) (starter : Color) (Z : R.State → Prop) (bound : Nat)
    {v : R.State} (origPrefix : R.Walk (R.startFor starter) v) : Prop :=
  ∃ (Pocket : Nat → ∀ {x : R.State}, R.Walk (R.startFor starter) x → Prop) (d₀ : Nat),
    d₀ < bound ∧
    Pocket d₀ origPrefix ∧
    (∀ (d : Nat) (x : R.State) (pref : R.Walk (R.startFor starter) x),
      d < bound → Pocket d pref → ¬ R.isMate x) ∧
    (∀ (d : Nat) (x y : R.State) (pref : R.Walk (R.startFor starter) x)
       (mv : R.Move) (hstep : R.LegalStep x mv y),
      d < bound → Pocket d pref → ChessRules.Walk.ClockBound 149 149 0 pref →
      let pref' := pref.append (.cons mv hstep (.nil y))
      (∃ d', d' < d ∧ Pocket d' pref') ∨ DirectExitDischarged R starter Z pref')

/-- Existential wrapper allowing distinct cage exits to carry distinct finite pocket depths
    (`B3-1`, `B3-2`, `B3-3`, `B3-6`, ... simultaneously in one cutset!). -/
def ChannelB3Any (R : ChessRules) (starter : Color) (Z : R.State → Prop)
    {v : R.State} (origPrefix : R.Walk (R.startFor starter) v) : Prop :=
  ∃ bound : Nat, ChannelB3 R starter Z bound origPrefix

/-- Convenience constructor: any state-only depth-indexed zero-mate pocket
    `StatePocket : Nat → R.State → Prop` discharging every exit into clock-0 `(B1aZero)`,
    eccentricity `(B1b)`, epoch-end `(F-B4)`, or sink `Z` immediately certifies `ChannelB3`! -/
theorem channelB3_of_state_pocket {R : ChessRules} {starter : Color} {Z : R.State → Prop}
    {bound d₀ : Nat} {v : R.State}
    (origPrefix : R.Walk (R.startFor starter) v)
    (StatePocket : Nat → R.State → Prop)
    (hd₀ : d₀ < bound)
    (hv : StatePocket d₀ v)
    (hNoMate : ∀ d x, d < bound → StatePocket d x → ¬ R.isMate x)
    (hStep : ∀ (d : Nat) (x y : R.State) (mv : R.Move),
      d < bound → StatePocket d x → R.LegalStep x mv y →
      (∃ d', d' < d ∧ StatePocket d' y) ∨
      ChannelB1aZero R starter y ∨ ChannelB1b R starter y ∨
      ChannelB4EpochEnd R starter y ∨ Z y) :
    ChannelB3 R starter Z bound origPrefix := by
  refine ⟨fun d {x} _ => StatePocket d x, d₀, hd₀, hv,
          fun d x _ hd hP => hNoMate d x hd hP, ?_⟩
  intro d x y pref mv hstep hd hP _
  rcases hStep d x y mv hd hP hstep with ⟨d', hlt, hP'⟩ | hB1a0 | hB1b | hB4 | hZy
  · exact Or.inl ⟨d', hlt, hP'⟩
  · exact Or.inr (Or.inl (channelB1aZero_imp_channelB1a hB1a0 _))
  · exact Or.inr (Or.inr (Or.inl hB1b))
  · exact Or.inr (Or.inr (Or.inr (Or.inl hB4)))
  · exact Or.inr (Or.inr (Or.inr (Or.inr (Or.inr hZy))))

/-- Convenience constructor: any state-only depth-indexed zero-mate pocket whose internal steps
    forbid castling (`R.usedRights mv = Rights.empty`) automatically propagates
    `origPrefix.IsNoCastle` to every pocket exit, enabling clean discharge into
    `ChannelB2NoCastle` in addition to `(B1aZero)`, `(B1b)`, `(F-B4)`, and `Z`! -/
theorem channelB3_of_noCastle_state_pocket {R : ChessRules} {starter : Color} {Z : R.State → Prop}
    {bound d₀ : Nat} {v : R.State}
    (origPrefix : R.Walk (R.startFor starter) v)
    (hOrigNC : origPrefix.IsNoCastle)
    (StatePocket : Nat → R.State → Prop)
    (hd₀ : d₀ < bound)
    (hv : StatePocket d₀ v)
    (hNoMate : ∀ d x, d < bound → StatePocket d x → ¬ R.isMate x)
    (hStep : ∀ (d : Nat) (x y : R.State) (mv : R.Move),
      d < bound → StatePocket d x → R.LegalStep x mv y →
      (∃ d', d' < d ∧ StatePocket d' y ∧ R.usedRights mv = Rights.empty) ∨
      ChannelB1aZero R starter y ∨ ChannelB1b R starter y ∨
      ChannelB4EpochEnd R starter y ∨
      (R.usedRights mv = Rights.empty ∧ y.rights = Rights.empty ∧
        (∀ m : R.State, R.isMate m →
          FideNoCastleReach75 R starter m → FideReach75 R starter.flip m)) ∨
      Z y) :
    ChannelB3 R starter Z bound origPrefix := by
  refine ⟨fun d {x} pref => StatePocket d x ∧ pref.IsNoCastle,
          d₀, hd₀, ⟨hv, hOrigNC⟩,
          fun d x _ hd hP => hNoMate d x hd hP.1, ?_⟩
  intro d x y pref mv hstep hd ⟨hPx, hPrefNC⟩ _
  rcases hStep d x y mv hd hPx hstep with
    ⟨d', hlt, hPy', hmvNC⟩ | hB1a0 | hB1b | hB4 | ⟨hmvNC, hEmpty, hNCPaired⟩ | hZy
  · have hNextNC : (pref.append (.cons mv hstep (.nil y))).IsNoCastle :=
      (ChessRules.Walk.isNoCastle_append_iff pref (.cons mv hstep (.nil y))).mpr
        ⟨hPrefNC, (ChessRules.Walk.isNoCastle_cons_iff mv hstep (.nil y)).mpr ⟨hmvNC, rfl⟩⟩
    exact Or.inl ⟨d', hlt, hPy', hNextNC⟩
  · exact Or.inr (Or.inl (channelB1aZero_imp_channelB1a hB1a0 _))
  · exact Or.inr (Or.inr (Or.inl hB1b))
  · exact Or.inr (Or.inr (Or.inr (Or.inl hB4)))
  · have hNextNC : (pref.append (.cons mv hstep (.nil y))).IsNoCastle :=
      (ChessRules.Walk.isNoCastle_append_iff pref (.cons mv hstep (.nil y))).mpr
        ⟨hPrefNC, (ChessRules.Walk.isNoCastle_cons_iff mv hstep (.nil y)).mpr ⟨hmvNC, rfl⟩⟩
    exact Or.inr (Or.inr (Or.inr (Or.inr (Or.inl ⟨hNextNC, hEmpty, hNCPaired⟩))))
  · exact Or.inr (Or.inr (Or.inr (Or.inr (Or.inr hZy))))

/-- **Soundness of Channel `(B3-bound)` (Strong Induction on Pocket Depth with Exact Clock Carry):**
    Walking forward along the actual FIDE-75 valid game `w = origPrefix ++ suf` preserves
    the exact prefix `pref'` and exact halfmove clock with ZERO clock loss; strong induction
    on `d < bound` forces exit into `(B1a) ∨ (B1b) ∨ (F-B4) ∨ (B2)`, yielding
    `FideReach R starter.flip k m` for ALL `k ≥ 2`. -/
theorem fide_channel_B3_pocket_sound (R : ChessRules) {starter : Color} {k bound : Nat}
    (hk : 2 ≤ k)
    {Z : R.State → Prop}
    (hZ_closed : ∀ {u mv v}, Z u → R.LegalStep u mv v → Z v)
    (hZ_fide_paired : ∀ s : R.State, Z s → R.isMate s →
      FideReach75 R starter s → FideReach75 R starter.flip s)
    {v m : R.State}
    (origPrefix : R.Walk (R.startFor starter) v)
    (suf : R.Walk v m)
    (hmate : R.isMate m)
    (horig : ChessRules.Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hB3 : ChannelB3 R starter Z bound origPrefix) :
    FideReach R starter.flip k m := by
  rcases hB3 with ⟨Pocket, d₀, hd₀, hPok₀, hNoMate, hStep⟩
  have hAux : ∀ (d : Nat), d < bound →
      ∀ {x : R.State} (pref : R.Walk (R.startFor starter) x) (rem : R.Walk x m),
        ChessRules.Walk.ClockBound 149 150 0 (pref.append rem) →
        Pocket d pref →
        FideReach R starter.flip k m := by
    intro d
    induction d using Nat.strongRecOn with
    | ind d ih =>
      intro hd x pref rem hcb hPok
      cases rem with
      | nil =>
        exact False.elim (hNoMate d _ pref hd hPok hmate)
      | @cons _ y _ mv hstep rest =>
        have hprefCb : ChessRules.Walk.ClockBound 149 149 0 pref :=
          clockBound_prefix_of_append_cons pref mv hstep rest hcb
        let pref' : R.Walk (R.startFor starter) y := pref.append (.cons mv hstep (.nil y))
        have hcb' : ChessRules.Walk.ClockBound 149 150 0 (pref'.append rest) := by
          rw [← walk_append_cons_eq_snoc pref mv hstep rest]
          exact hcb
        rcases hStep d x y pref mv hstep hd hPok hprefCb with ⟨d', hd'_lt, hPok'⟩ | hDirect
        · exact ih d' hd'_lt (Nat.lt_trans hd'_lt hd) pref' rest hcb' hPok'
        · exact fide_direct_exit_sound R hk hZ_closed hZ_fide_paired pref' rest hmate hcb' hDirect
  exact hAux d₀ hd₀ origPrefix suf horig hPok₀

/-!
### Part 3: First-Exit Extraction Along a `ChessRules.Walk`
-/

/-- Choice-free first-exit extraction (`propext`) along any `ChessRules.Walk` leaving
    a decidable cage `C`, returning the exact walk factorization `w = w₁ ++ (mv :: w₂)`. -/
theorem walk_first_exit_chess_dec {R : ChessRules} {C : R.State → Prop} [DecidablePred C]
    {a b : R.State} (w : R.Walk a b) (ha : C a) (hb : ¬ C b) :
    ∃ (u v : R.State) (w₁ : R.Walk a u) (mv : R.Move) (hstep : R.LegalStep u mv v)
      (w₂ : R.Walk v b),
      (∀ x ∈ w₁.states, C x) ∧ C u ∧ ¬ C v ∧
      w = w₁.append (.cons mv hstep w₂) := by
  induction w with
  | nil _ => exact False.elim (hb ha)
  | @cons s s₁ _ mv hstep rest ih =>
    by_cases hs₁ : C s₁
    · rcases ih hs₁ hb with ⟨u, v, w₁, mv', hstep', w₂, hall, hCu, hnv, hdec⟩
      refine ⟨u, v, .cons mv hstep w₁, mv', hstep', w₂, ?_, hCu, hnv, ?_⟩
      · intro x hx
        rcases List.mem_cons.mp hx with rfl | hmem
        · exact ha
        · exact hall x hmem
      · simp only [ChessRules.Walk.append, hdec]
    · refine ⟨s, s₁, .nil s, mv, hstep, rest, ?_, ha, hs₁, rfl⟩
      intro x hx
      have hEq : x = s := by simpa [ChessRules.Walk.states] using hx
      subst hEq
      exact ha

/-- Classical first-exit extraction along any `ChessRules.Walk` leaving an arbitrary
    cage `C`, returning the exact walk factorization `w = w₁ ++ (mv :: w₂)`. -/
theorem walk_first_exit_chess {R : ChessRules} {C : R.State → Prop}
    {a b : R.State} (w : R.Walk a b) (ha : C a) (hb : ¬ C b) :
    ∃ (u v : R.State) (w₁ : R.Walk a u) (mv : R.Move) (hstep : R.LegalStep u mv v)
      (w₂ : R.Walk v b),
      (∀ x ∈ w₁.states, C x) ∧ C u ∧ ¬ C v ∧
      w = w₁.append (.cons mv hstep w₂) := by
  induction w with
  | nil _ => exact False.elim (hb ha)
  | @cons s s₁ _ mv hstep rest ih =>
    rcases Classical.em (C s₁) with hs₁ | hs₁
    · rcases ih hs₁ hb with ⟨u, v, w₁, mv', hstep', w₂, hall, hCu, hnv, hdec⟩
      refine ⟨u, v, .cons mv hstep w₁, mv', hstep', w₂, ?_, hCu, hnv, ?_⟩
      · intro x hx
        rcases List.mem_cons.mp hx with rfl | hmem
        · exact ha
        · exact hall x hmem
      · simp only [ChessRules.Walk.append, hdec]
    · refine ⟨s, s₁, .nil s, mv, hstep, rest, ?_, ha, hs₁, rfl⟩
      intro x hx
      have hEq : x = s := by simpa [ChessRules.Walk.states] using hx
      subst hEq
      exact ha

/-!
### Part 4: Master FIDE 2023 Cage-Exit Cutset Theorems
-/

/-- **Master Theorem 1 (`fide_cage_exit_cutset_pairing`):**
    On ANY `R : ChessRules` and ANY repetition threshold `k ≥ 2`:
    Given a cage `C : R.State → Prop` containing `R.startWhite` with zero checkmates inside `C`,
    a forward-closed FIDE-paired sink `Z` (taking `Z := fun _ => False` when unused), and an
    exit certificate discharging EVERY first exit `u --(mv)--> v` along any FIDE-75 valid
    prefix `w₁` inside `C` into:
      `(B1a) ∨ (B1b) ∨ (F-B4) ∨ (B2_noCastle) ∨ (B2_sink Z) ∨ (B3-bound)`,
    EVERY checkmate `m : R.State` is universally FIDE-paired:
      1. `FideReachW R k m ↔ FideReachB R k m`,
      2. `FideReachW R k m ↔ FideReachW R k (R.mirrorState m)`,
      3. `FideReachW_75only R m ↔ FideReachB_75only R m`, AND
      4. `R.FIDEFullMateReachable Color.white m ↔ R.FIDEFullMateReachable Color.black m`!
    (Notice `C` does NOT need `R.mirrorState`-invariance: one-way `W → B` on all mates
    automatically forces `B → W` via `R.mirrorState` duality!) -/
theorem fide_cage_exit_cutset_pairing
    (R : ChessRules) {k : Nat} (hk : 2 ≤ k)
    (C Z : R.State → Prop)
    (hStart : C R.startWhite)
    (hNoMate : ∀ s, C s → ¬ R.isMate s)
    (hZ_closed : ∀ {u mv v}, Z u → R.LegalStep u mv v → Z v)
    (hZ_fide_paired : ∀ m : R.State, Z m → R.isMate m →
      FideReachW_75only R m → FideReachB_75only R m)
    (hExit : ∀ {u v : R.State} (w₁ : R.Walk R.startWhite u)
       (mv : R.Move) (hstep : R.LegalStep u mv v),
      (∀ x ∈ w₁.states, C x) → C u → ¬ C v →
      ChessRules.Walk.ClockBound 149 149 0 w₁ →
      let origPrefix : R.Walk (R.startFor Color.white) v := w₁.append (.cons mv hstep (.nil v))
      DirectExitDischarged R Color.white Z origPrefix ∨
      ChannelB3Any R Color.white Z origPrefix) :
    ∀ m : R.State, R.isMate m →
      (FideReachW R k m ↔ FideReachB R k m) ∧
      (FideReachW R k m ↔ FideReachW R k (R.mirrorState m)) ∧
      (FideReachW_75only R m ↔ FideReachB_75only R m) ∧
      (R.FIDEFullMateReachable Color.white m ↔ R.FIDEFullMateReachable Color.black m) := by
  have hW_imp_B : ∀ m : R.State, R.isMate m → FideReachW R k m → FideReachB R k m := by
    intro m hm hW
    rcases hW with ⟨w, h75, _⟩
    have hnotC : ¬ C m := fun hCm => hNoMate m hCm hm
    rcases walk_first_exit_chess w hStart hnotC with
      ⟨u, v, w₁, mv, hstep, w₂, hall, hCu, hnv, hdec⟩
    rw [hdec] at h75
    have hw₁_cb : ChessRules.Walk.ClockBound 149 149 0 w₁ :=
      clockBound_prefix_of_append_cons w₁ mv hstep w₂ h75
    let origPrefix : R.Walk (R.startFor Color.white) v := w₁.append (.cons mv hstep (.nil v))
    have horig : ChessRules.Walk.ClockBound 149 150 0 (origPrefix.append w₂) := by
      rw [← walk_append_cons_eq_snoc w₁ mv hstep w₂]
      exact h75
    rcases hExit w₁ mv hstep hall hCu hnv hw₁_cb with hDirect | ⟨bound, hB3⟩
    · exact fide_direct_exit_sound R hk hZ_closed hZ_fide_paired origPrefix w₂ hm horig hDirect
    · exact fide_channel_B3_pocket_sound R hk hZ_closed hZ_fide_paired origPrefix w₂ hm horig hB3
  intro m hm
  have hWB : FideReachW R k m ↔ FideReachB R k m := by
    constructor
    · exact hW_imp_B m hm
    · intro hB
      have hWm' : FideReachW R k (R.mirrorState m) :=
        (fideReachB_iff_fideReachW_mirror R k m).mp hB
      have hm' : R.isMate (R.mirrorState m) := (R.mirror_isMate m).mpr hm
      have hBm' : FideReachB R k (R.mirrorState m) := hW_imp_B (R.mirrorState m) hm' hWm'
      have hWmm := (fideReachB_iff_fideReachW_mirror R k (R.mirrorState m)).mp hBm'
      rwa [R.mirrorState_invol m] at hWmm
  have hWM : FideReachW R k m ↔ FideReachW R k (R.mirrorState m) :=
    hWB.trans (fideReachB_iff_fideReachW_mirror R k m)
  have h75 : FideReachW_75only R m ↔ FideReachB_75only R m := by
    rw [← fide_reach_kfold_eq_75only R hk m, ← fide_reachB_kfold_eq_75only R hk m]
    exact hWB
  have hFull : R.FIDEFullMateReachable Color.white m ↔ R.FIDEFullMateReachable Color.black m := by
    rw [← fideReach_five_iff_fideFullMateReachable R Color.white hm,
        ← fideReach_five_iff_fideFullMateReachable R Color.black hm]
    change FideReachW R 5 m ↔ FideReachB R 5 m
    rw [fide_reach_kfold_eq_75only R (by decide) m, fide_reachB_kfold_eq_75only R (by decide) m]
    exact h75
  exact ⟨hWB, hWM, h75, hFull⟩

/-- Constructive `mirrorState`-bijection between FIDE-reachable White-win checkmates and
    FIDE-reachable Black-win checkmates from `R.startWhite`, given universal FIDE pairing. -/
def mirrorBijectionOfFidePairing (R : ChessRules) (k : Nat)
    (hPaired : ∀ m : R.State, R.isMate m → (FideReachW R k m ↔ FideReachW R k (R.mirrorState m))) :
    Bijection { m : R.State // isMateW R m ∧ FideReachW R k m }
              { m : R.State // isMateB R m ∧ FideReachW R k m } where
  toFun := fun ⟨m, hmW, hr⟩ =>
    ⟨R.mirrorState m, (mirror_isMateB R m).mpr hmW, (hPaired m hmW.1).mp hr⟩
  invFun := fun ⟨m, hmB, hr⟩ =>
    ⟨R.mirrorState m, (mirror_isMateW R m).mpr hmB, (hPaired m hmB.1).mp hr⟩
  left_inv := fun ⟨m, _, _⟩ => Subtype.ext (R.mirrorState_invol m)
  right_inv := fun ⟨m, _, _⟩ => Subtype.ext (R.mirrorState_invol m)

/-- **Master Theorem 2 (`fide_cage_exit_cutset_implies_wb_eq`):**
    On ANY `R : ChessRules` with finite state space `F : FiniteType R.State`, ANY
    `R.mirrorState`-invariant stratification `layer : R.State → L` (e.g., `(pieces, pawns)`),
    and ANY repetition threshold `k ≥ 2` (including FIDE 5-fold `k = 5`!):
    Under the FIDE `(B1a) ∨ (B1b) ∨ (F-B4) ∨ (B2) ∨ (B3)` cage-exit cutset hypotheses:
      1. Every checkmate `m` satisfies `FideReachW R k m ↔ FideReachB R k m`.
      2. Explicit two-sided `mirrorState`-bijection between White-win and Black-win
         FIDE-reachable checkmates from `R.startWhite`.
      3. Global & all-layer White-first vs Black-first FIDE cardinality equality:
         `∀ ℓ : L, cardP F (fun m => R.isMate m ∧ layer m = ℓ ∧ FideReachW R k m) =`
         `         cardP F (fun m => R.isMate m ∧ layer m = ℓ ∧ FideReachB R k m)`.
      4. Global & all-layer White-wins vs Black-wins FIDE cardinality equality from the
         SINGLE starting position `R.startWhite` (`W_FIDE = B_FIDE` and `W_FIDE(ℓ) = B_FIDE(ℓ)`):
         `∀ ℓ : L, cardP F (fun m => isMateW R m ∧ layer m = ℓ ∧ FideReachW R k m) =`
         `         cardP F (fun m => isMateB R m ∧ layer m = ℓ ∧ FideReachW R k m)`! -/
theorem fide_cage_exit_cutset_implies_wb_eq
    (R : ChessRules) {L : Type} [DecidableEq L] {k : Nat} (hk : 2 ≤ k)
    (F : FiniteType R.State)
    [DecidablePred R.isMate]
    [DecidablePred (FideReachW R k)]
    [DecidablePred (FideReachB R k)]
    (C Z : R.State → Prop)
    (hStart : C R.startWhite)
    (hNoMate : ∀ s, C s → ¬ R.isMate s)
    (hZ_closed : ∀ {u mv v}, Z u → R.LegalStep u mv v → Z v)
    (hZ_fide_paired : ∀ m : R.State, Z m → R.isMate m →
      FideReachW_75only R m → FideReachB_75only R m)
    (hExit : ∀ {u v : R.State} (w₁ : R.Walk R.startWhite u)
       (mv : R.Move) (hstep : R.LegalStep u mv v),
      (∀ x ∈ w₁.states, C x) → C u → ¬ C v →
      ChessRules.Walk.ClockBound 149 149 0 w₁ →
      let origPrefix : R.Walk (R.startFor Color.white) v := w₁.append (.cons mv hstep (.nil v))
      DirectExitDischarged R Color.white Z origPrefix ∨
      ChannelB3Any R Color.white Z origPrefix)
    (layer : R.State → L)
    (hlayer_mirror : ∀ s, layer (R.mirrorState s) = layer s) :
    (∀ m : R.State, R.isMate m → (FideReachW R k m ↔ FideReachB R k m)) ∧
    Nonempty (Bijection { m : R.State // isMateW R m ∧ FideReachW R k m }
                        { m : R.State // isMateB R m ∧ FideReachW R k m }) ∧
    cardP F (fun m => R.isMate m ∧ FideReachW R k m) =
      cardP F (fun m => R.isMate m ∧ FideReachB R k m) ∧
    (∀ ℓ : L,
      cardP F (fun m => R.isMate m ∧ layer m = ℓ ∧ FideReachW R k m) =
      cardP F (fun m => R.isMate m ∧ layer m = ℓ ∧ FideReachB R k m)) ∧
    cardP F (fun m => isMateW R m ∧ FideReachW R k m) =
      cardP F (fun m => isMateB R m ∧ FideReachW R k m) ∧
    (∀ ℓ : L,
      cardP F (fun m => isMateW R m ∧ layer m = ℓ ∧ FideReachW R k m) =
      cardP F (fun m => isMateB R m ∧ layer m = ℓ ∧ FideReachW R k m)) := by
  have hPairAll := fide_cage_exit_cutset_pairing R hk C Z hStart hNoMate
    hZ_closed hZ_fide_paired hExit
  have hWB_pt : ∀ m, R.isMate m → (FideReachW R k m ↔ FideReachB R k m) :=
    fun m hm => (hPairAll m hm).1
  have hWM_pt : ∀ m, R.isMate m → (FideReachW R k m ↔ FideReachW R k (R.mirrorState m)) :=
    fun m hm => (hPairAll m hm).2.1
  have hBij : Nonempty (Bijection { m : R.State // isMateW R m ∧ FideReachW R k m }
                                  { m : R.State // isMateB R m ∧ FideReachW R k m }) :=
    ⟨mirrorBijectionOfFidePairing R k hWM_pt⟩
  have hGlobal_WB_start :
      cardP F (fun m => R.isMate m ∧ FideReachW R k m) =
      cardP F (fun m => R.isMate m ∧ FideReachB R k m) := by
    apply cardP_congr F
    intro m
    exact ⟨fun ⟨hm, hW⟩ => ⟨hm, (hWB_pt m hm).mp hW⟩,
           fun ⟨hm, hB⟩ => ⟨hm, (hWB_pt m hm).mpr hB⟩⟩
  have hStrat_WB_start : ∀ ℓ : L,
      cardP F (fun m => R.isMate m ∧ layer m = ℓ ∧ FideReachW R k m) =
      cardP F (fun m => R.isMate m ∧ layer m = ℓ ∧ FideReachB R k m) := by
    intro ℓ
    apply cardP_congr F
    intro m
    exact ⟨fun ⟨hm, hL, hW⟩ => ⟨hm, hL, (hWB_pt m hm).mp hW⟩,
           fun ⟨hm, hL, hB⟩ => ⟨hm, hL, (hWB_pt m hm).mpr hB⟩⟩
  have hGlobal_win :
      cardP F (fun m => isMateW R m ∧ FideReachW R k m) =
      cardP F (fun m => isMateB R m ∧ FideReachW R k m) := by
    have hinv := cardP_involution F R.mirrorState R.mirrorState_invol
      (fun m => isMateW R m ∧ FideReachW R k m)
    rw [← hinv]
    apply cardP_congr F
    intro m
    constructor
    · rintro ⟨hWm, hRm⟩
      have hBm : isMateB R m := (mirror_isMateW R m).mp hWm
      exact ⟨hBm, (hWM_pt m hBm.1).mpr hRm⟩
    · rintro ⟨hBm, hRm⟩
      exact ⟨(mirror_isMateW R m).mpr hBm, (hWM_pt m hBm.1).mp hRm⟩
  have hStrat_win : ∀ ℓ : L,
      cardP F (fun m => isMateW R m ∧ layer m = ℓ ∧ FideReachW R k m) =
      cardP F (fun m => isMateB R m ∧ layer m = ℓ ∧ FideReachW R k m) := by
    intro ℓ
    have hinv := cardP_involution F R.mirrorState R.mirrorState_invol
      (fun m => isMateW R m ∧ layer m = ℓ ∧ FideReachW R k m)
    rw [← hinv]
    apply cardP_congr F
    intro m
    rw [hlayer_mirror m]
    constructor
    · rintro ⟨hWm, hL, hRm⟩
      have hBm : isMateB R m := (mirror_isMateW R m).mp hWm
      exact ⟨hBm, hL, (hWM_pt m hBm.1).mpr hRm⟩
    · rintro ⟨hBm, hL, hRm⟩
      exact ⟨(mirror_isMateW R m).mpr hBm, hL, (hWM_pt m hBm.1).mp hRm⟩
  exact ⟨hWB_pt, hBij, hGlobal_WB_start, hStrat_WB_start, hGlobal_win, hStrat_win⟩

/-- Canonical `Checkmate.MateSystem` on the checkmate subtype `{ m : R.State // R.isMate m }`
    for FIDE 75-move + `k`-fold reachability from `R.startWhite`, requiring ZERO extra
    hypotheses on non-checkmate states. -/
def fideMateSystemOf (R : ChessRules) (k : Nat)
    (F : FiniteType R.State)
    [DecidablePred R.isMate]
    [DecidablePred (FideReachW R k)] :
    MateSystem { m : R.State // R.isMate m } where
  finite := finiteSubtype F R.isMate
  winner := fun ⟨m, _⟩ => m.turn.flip
  J := fun ⟨m, hm⟩ => ⟨R.mirrorState m, (R.mirror_isMate m).mpr hm⟩
  J_invol := fun ⟨m, _⟩ => Subtype.ext (R.mirrorState_invol m)
  J_winner := fun ⟨m, _⟩ => by
    change (R.mirrorState m).turn.flip = m.turn.flip.flip
    simp [ChessRules.mirrorState, FullState.mirror]
  reachable := fun ⟨m, _⟩ => decide (FideReachW R k m)

/-- **Master Theorem 3 (`fide_cage_exit_cutset_imp_mateSystem`):**
    Non-vacuously constructs the canonical `MateSystem` on `{ m : R.State // R.isMate m }`
    and certifies:
      1. `M.UniversalPairing`,
      2. `M.ColorEquality` (`M.W = M.B`),
      3. `M.EvenTotal` (`2 ∣ (M.W + M.B)`), AND
      4. Exact agreement of `M.W` and `M.B` with `cardP F` on `isMateW`/`isMateB`! -/
theorem fide_cage_exit_cutset_imp_mateSystem
    (R : ChessRules) {k : Nat} (hk : 2 ≤ k)
    (F : FiniteType R.State)
    [DecidablePred R.isMate]
    [DecidablePred (FideReachW R k)]
    (C Z : R.State → Prop)
    (hStart : C R.startWhite)
    (hNoMate : ∀ s, C s → ¬ R.isMate s)
    (hZ_closed : ∀ {u mv v}, Z u → R.LegalStep u mv v → Z v)
    (hZ_fide_paired : ∀ m : R.State, Z m → R.isMate m →
      FideReachW_75only R m → FideReachB_75only R m)
    (hExit : ∀ {u v : R.State} (w₁ : R.Walk R.startWhite u)
       (mv : R.Move) (hstep : R.LegalStep u mv v),
      (∀ x ∈ w₁.states, C x) → C u → ¬ C v →
      ChessRules.Walk.ClockBound 149 149 0 w₁ →
      let origPrefix : R.Walk (R.startFor Color.white) v := w₁.append (.cons mv hstep (.nil v))
      DirectExitDischarged R Color.white Z origPrefix ∨
      ChannelB3Any R Color.white Z origPrefix) :
    let M := fideMateSystemOf R k F
    M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal ∧
    M.W = cardP F (fun m => isMateW R m ∧ FideReachW R k m) ∧
    M.B = cardP F (fun m => isMateB R m ∧ FideReachW R k m) := by
  intro M
  have hPairAll := fide_cage_exit_cutset_pairing R hk C Z hStart hNoMate
    hZ_closed hZ_fide_paired hExit
  have hUP : M.UniversalPairing := by
    rintro ⟨m, hm⟩ hrm
    have hr : FideReachW R k m := of_decide_eq_true hrm
    have hr' : FideReachW R k (R.mirrorState m) := (hPairAll m hm).2.1.mp hr
    exact decide_eq_true hr'
  have hCE : M.ColorEquality := M.universalPairing_imp_colorEquality hUP
  have hET : M.EvenTotal := M.colorEquality_imp_evenTotal hCE
  have hW_eq : M.W = cardP F (fun m => isMateW R m ∧ FideReachW R k m) := by
    unfold MateSystem.W M fideMateSystemOf cardP
    dsimp only
    rw [card_finiteSubtype F R.isMate _
      (fun m => decide (FideReachW R k m) && (m.turn.flip == Color.white)) (fun _ _ => rfl)]
    apply F.card_congr
    intro m
    cases m with
    | mk p t r ep =>
      unfold isMateW
      by_cases hm : R.isMate ⟨p, t, r, ep⟩ <;>
      by_cases hr : FideReachW R k ⟨p, t, r, ep⟩ <;>
      cases t <;> simp [hm, hr] <;> decide
  have hB_eq : M.B = cardP F (fun m => isMateB R m ∧ FideReachW R k m) := by
    unfold MateSystem.B M fideMateSystemOf cardP
    dsimp only
    rw [card_finiteSubtype F R.isMate _
      (fun m => decide (FideReachW R k m) && (m.turn.flip == Color.black)) (fun _ _ => rfl)]
    apply F.card_congr
    intro m
    cases m with
    | mk p t r ep =>
      unfold isMateB
      by_cases hm : R.isMate ⟨p, t, r, ep⟩ <;>
      by_cases hr : FideReachW R k ⟨p, t, r, ep⟩ <;>
      cases t <;> simp [hm, hr] <;> decide
  exact ⟨hUP, hCE, hET, hW_eq, hB_eq⟩

/-!
### Part 5: Complete Non-Vacuity Witness (`toyFideCutsetRules : ChessRules`)
Exercising ALL Channels `(B1a)`, `(B1b)`, `(F-B4)`, `(B2)`, `(B3-1)`, AND `(B3-2)` Simultaneously!
-/

section NonVacuityWitness

/-- Placements of `toyFideCutsetRules`:
    - `start`: initial cage state (`phase 0`)
    - `b1a`: Channel `(B1a)` clock-0 reset hub (`phase 1`)
    - `b1b`: Channel `(B1b)` 2-state quiet cycle with eccentricity `D_q = 1`, entered by
      `startWhite` at clock 1 and by `startBlack` at clock 2 (`> 1`, so `(B1a)` fails!) (`phase 0`)
    - `b4`: Channel `(F-B4)` generalized epoch-end exit, STRICTLY UNREACHABLE from `startBlack`
      (so BOTH `(B1a)` and `(B1b)` fail!), with `rights = all ≠ empty` (so `(B2)` fails!),
      stepping quietly into the cyclic `.b1b` quiet component whose reset-ready states are all
      FIDE-75 non-terminally reachable from `startBlack` (`phase 0`)
    - `b2`: Channel `(B2)` path-level castling-free `rights = empty` sink, strictly unreachable
      from `startBlack` (`phase 0`)
    - `prep`: depth-1 zero-mate pocket `(B3-1)` (`phase 0`)
    - `pok1`, `pok0`: depth-2 zero-mate pocket `(B3-2)`, strictly unreachable from `startBlack`
      and with `rights = all ≠ empty` (`phase 0`)
    - `mateW`, `mateB`: real reachable White-win and Black-win checkmates (`phase 2`). -/
inductive ToyPlace where
  | start
  | prep
  | b1b
  | b4
  | b2
  | pok1
  | pok0
  | b1a
  | mateW
  | mateB
  deriving DecidableEq, Repr

def ToyPlace.mirror : ToyPlace → ToyPlace
  | .start => .start
  | .prep  => .prep
  | .b1b   => .b1b
  | .b4    => .b4
  | .b2    => .b2
  | .pok1  => .pok1
  | .pok0  => .pok0
  | .b1a   => .b1a
  | .mateW => .mateB
  | .mateB => .mateW

@[simp] theorem ToyPlace.mirror_invol (p : ToyPlace) : p.mirror.mirror = p := by
  cases p <;> rfl

def ToyPlace.phase : ToyPlace → Nat
  | .start | .prep | .b1b | .b4 | .b2 | .pok1 | .pok0 => 0
  | .b1a => 1
  | .mateW | .mateB => 2

inductive ToyMove where
  | mResetA
  | mQuietB
  | mToB4
  | mDropRights
  | mPrep
  | mToPok1
  | mPrepResetA
  | mPrepQuietB
  | mB1bFlip
  | mB1bToA
  | mB4ToB1b
  | mB2ToA
  | mPok1To0
  | mPok0Exit
  | mAFlip
  | mMateW
  | mMateB
  deriving DecidableEq, Repr

def ToyMove.mirror : ToyMove → ToyMove
  | .mMateW => .mMateB
  | .mMateB => .mMateW
  | m => m

@[simp] theorem ToyMove.mirror_invol (m : ToyMove) : m.mirror.mirror = m := by
  cases m <;> rfl

def ToyMove.isReset : ToyMove → Bool
  | .mResetA | .mPrepResetA | .mB1bToA | .mB2ToA | .mPok0Exit | .mMateW | .mMateB => true
  | _ => false

def ToyMove.keepMask : ToyMove → Rights
  | .mDropRights | .mMateW | .mMateB => Rights.empty
  | _ => Rights.all

/-- Exact legal transition relation for `toyFideCutsetRules`. -/
def ToyStep (s : FullState ToyPlace Empty) (m : ToyMove) (s' : FullState ToyPlace Empty) : Prop :=
  s'.ep = none ∧
  s'.rights = Rights.inter s.rights m.keepMask ∧
  s'.turn = s.turn.flip ∧
  match m with
  | .mResetA     => s.placement = .start ∧ s'.placement = .b1a
  | .mQuietB     => s.placement = .start ∧ s'.placement = .b1b
  | .mToB4       => s.placement = .start ∧ s'.placement = .b4
  | .mDropRights => s.placement = .start ∧ s'.placement = .b2
  | .mPrep       => s.placement = .start ∧ s'.placement = .prep
  | .mToPok1     => s.placement = .start ∧ s'.placement = .pok1
  | .mPrepResetA => s.placement = .prep  ∧ s'.placement = .b1a
  | .mPrepQuietB => s.placement = .prep  ∧ s'.placement = .b1b
  | .mB1bFlip    => s.placement = .b1b   ∧ s'.placement = .b1b
  | .mB1bToA     => s.placement = .b1b   ∧ s'.placement = .b1a
  | .mB4ToB1b    => s.placement = .b4    ∧ s'.placement = .b1b
  | .mB2ToA      => s.placement = .b2    ∧ s'.placement = .b1a
  | .mPok1To0    => s.placement = .pok1  ∧ s'.placement = .pok0
  | .mPok0Exit   => s.placement = .pok0  ∧ s'.placement = .b1a
  | .mAFlip      => s.placement = .b1a   ∧ s'.placement = .b1a
  | .mMateW      => s.placement = .b1a   ∧ s.turn = Color.white ∧ s'.placement = .mateW
  | .mMateB      => s.placement = .b1a   ∧ s.turn = Color.black ∧ s'.placement = .mateB

private theorem keepMask_mirror_inter (r : Rights) (m : ToyMove) :
    (Rights.inter r m.keepMask).mirror = Rights.inter r.mirror m.mirror.keepMask := by
  cases m <;> cases r <;> rfl

/-- Concrete finite `ChessRules` instance exercising ALL channels
    `(B1a)`, `(B1b)`, `(F-B4)`, `(B2)`, `(B3-1)`, and `(B3-2)` simultaneously! -/
def toyFideCutsetRules : ChessRules where
  Placement := ToyPlace
  EP := Empty
  Move := ToyMove
  startWhite := ⟨.start, Color.white, Rights.all, none⟩
  startWhite_turn := rfl
  mirrorPlacement := ToyPlace.mirror
  mirrorEP := id
  mirrorMove := ToyMove.mirror
  mirrorPlacement_invol := ToyPlace.mirror_invol
  mirrorEP_invol := fun e => nomatch e
  mirrorMove_invol := ToyMove.mirror_invol
  LegalStep := ToyStep
  isReset := ToyMove.isReset
  isEpCapture := fun _ => false
  usedRights := fun _ => Rights.empty
  keepMask := ToyMove.keepMask
  isMate := fun s =>
    (s.placement = .mateW ∧ s.turn = Color.black) ∨
    (s.placement = .mateB ∧ s.turn = Color.white)
  progress := fun s => s.placement.phase
  mirror_step := by
    intro s m s' ⟨hep, hr, ht, hm⟩
    refine ⟨?_, ?_, ?_, ?_⟩
    · simp [FullState.mirror, hep]
    · simp only [FullState.mirror, hr, keepMask_mirror_inter]
    · simp [FullState.mirror, ht]
    · cases m <;> simp only [ToyMove.mirror, FullState.mirror] at hm ⊢
      all_goals first
        | exact ⟨by rw [hm.1]; rfl, by rw [hm.2]; rfl⟩
        | exact ⟨by rw [hm.1]; rfl, by rw [hm.2.1]; rfl, by rw [hm.2.2]; rfl⟩
  mirror_isReset := fun m => by cases m <;> rfl
  mirror_isMate := fun s => by
    cases s with
    | mk p t r ep =>
      cases p <;> cases t <;> simp [FullState.mirror, ToyPlace.mirror]
  step_rights := fun ⟨_, hr, _, _⟩ => ⟨Rights.empty_sub _, hr⟩
  used_cleared := fun _ => Rights.inter_empty_left _
  step_transfer := by
    intro s s' t m ⟨hep, _, ht, hm⟩ hpt htt _ _
    refine ⟨hep, rfl, by rw [htt]; exact ht, ?_⟩
    cases m <;> simpa only [hpt, htt] using hm
  legal_step_not_mate := by
    intro s m s' ⟨_, _, _, hm⟩ hmate
    cases m <;> rcases hmate with ⟨hp, _⟩ | ⟨hp, _⟩ <;> simp_all
  mate_transfer := by
    intro s t hm hp ht _
    rw [hp, ht]
    exact hm
  progress_nondec := by
    intro s m s' ⟨_, _, _, hm⟩
    cases m <;> simp only [ToyPlace.phase] at hm ⊢
    all_goals first
      | (rcases hm with ⟨h1, h2⟩; rw [h1, h2]; decide)
      | (rcases hm with ⟨h1, _, h2⟩; rw [h1, h2]; decide)
  progress_reset_lt := by
    intro s m s' ⟨_, _, _, hm⟩ hres
    cases m <;> simp [ToyMove.isReset] at hres
    all_goals first
      | (rcases hm with ⟨h1, h2⟩; rw [h1, h2]; decide)
      | (rcases hm with ⟨h1, _, h2⟩; rw [h1, h2]; decide)

private instance toyIsMateDec : DecidablePred toyFideCutsetRules.isMate :=
  fun s : FullState ToyPlace Empty =>
    inferInstanceAs (Decidable
      ((s.placement = ToyPlace.mateW ∧ s.turn = Color.black) ∨
       (s.placement = ToyPlace.mateB ∧ s.turn = Color.white)))

/-- Structural `FiniteType` product helper (instant kernel check, zero `decide` blowup). -/
private def finiteProduct {α β : Type} (Fα : FiniteType α) (Fβ : FiniteType β) :
    FiniteType (α × β) where
  elems := Fα.elems.flatMap (fun a => Fβ.elems.map (fun b => (a, b)))
  nodup := by
    have hnd : ∀ (l₁ : List α) (l₂ : List β), l₁.Nodup → l₂.Nodup →
        (l₁.flatMap (fun a => l₂.map (fun b => (a, b)))).Nodup := by
      intro l₁ l₂ h1 h2
      induction l₁ with
      | nil => exact List.nodup_nil
      | cons a t ih =>
        have ⟨ha, ht⟩ := List.nodup_cons.mp h1
        simp only [List.flatMap_cons]
        rw [List.nodup_append]
        refine ⟨List.Pairwise.map _ (fun _ _ hne hEq => hne (Prod.mk.inj hEq).2) h2,
                ih ht, ?_⟩
        intro x hx y hy hxy
        subst hxy
        rcases List.mem_map.mp hx with ⟨b, _, rfl⟩
        rcases List.mem_flatMap.mp hy with ⟨a', ha', hy'⟩
        rcases List.mem_map.mp hy' with ⟨b', _, hEq⟩
        exact ha ((Prod.mk.inj hEq).1 ▸ ha')
    exact hnd Fα.elems Fβ.elems Fα.nodup Fβ.nodup
  complete := fun ⟨a, b⟩ =>
    List.mem_flatMap.mpr ⟨a, Fα.complete a, List.mem_map.mpr ⟨b, Fβ.complete b, rfl⟩⟩

private def finiteBool : FiniteType Bool where
  elems := [false, true]
  nodup := by decide
  complete := fun b => by cases b <;> simp

private def finiteColor : FiniteType Color where
  elems := [Color.white, Color.black]
  nodup := by decide
  complete := fun c => by cases c <;> simp

private def finiteRights : FiniteType Rights :=
  let F4 := finiteProduct finiteBool (finiteProduct finiteBool (finiteProduct finiteBool finiteBool))
  let toR : Bool × Bool × Bool × Bool → Rights := fun ⟨a, b, c, d⟩ => ⟨a, b, c, d⟩
  { elems := F4.elems.map toR
    nodup := List.Pairwise.map toR (fun ⟨a1, b1, c1, d1⟩ ⟨a2, b2, c2, d2⟩ hne hEq => by
      have h := Rights.mk.inj hEq
      exact hne (by simp [h])) F4.nodup
    complete := fun ⟨a, b, c, d⟩ =>
      List.mem_map.mpr ⟨(a, b, c, d), F4.complete (a, b, c, d), rfl⟩ }

private def finiteToyPlace : FiniteType ToyPlace where
  elems := [.start, .prep, .b1b, .b4, .b2, .pok1, .pok0, .b1a, .mateW, .mateB]
  nodup := by decide
  complete := fun p => by cases p <;> simp

/-- Exact `FiniteType` for `toyFideCutsetRules.State` (`10 × 2 × 16 = 320` states,
    proved structurally in milliseconds!). -/
def toyFideFinite : FiniteType toyFideCutsetRules.State :=
  let F3 := finiteProduct finiteToyPlace (finiteProduct finiteColor finiteRights)
  let toS : ToyPlace × Color × Rights → toyFideCutsetRules.State :=
    fun ⟨p, t, r⟩ => ⟨p, t, r, none⟩
  { elems := F3.elems.map toS
    nodup := List.Pairwise.map toS (fun ⟨p1, t1, r1⟩ ⟨p2, t2, r2⟩ hne hEq => by
      have h := FullState.mk.inj hEq
      exact hne (by simp [h])) F3.nodup
    complete := fun ⟨p, t, r, ep⟩ => by
      cases ep with
      | none => exact List.mem_map.mpr ⟨(p, t, r), F3.complete (p, t, r), rfl⟩
      | some e => exact nomatch e }

private abbrev ts (p : ToyPlace) (c : Color) (r : Rights) : toyFideCutsetRules.State :=
  ⟨p, c, r, none⟩

/-- Exact reachability invariant from `toyFideCutsetRules.startWhite` (decidable). -/
private def ToyReachInvW (s : toyFideCutsetRules.State) : Prop :=
  match s.placement with
  | .start => s.turn = Color.white ∧ s.rights = Rights.all
  | .prep  => s.turn = Color.black ∧ s.rights = Rights.all
  | .b1b   => s.rights = Rights.all
  | .b4    => s.turn = Color.black ∧ s.rights = Rights.all
  | .b2    => s.turn = Color.black ∧ s.rights = Rights.empty
  | .pok1  => s.turn = Color.black ∧ s.rights = Rights.all
  | .pok0  => s.turn = Color.white ∧ s.rights = Rights.all
  | .b1a   => s.rights = Rights.all ∨ s.rights = Rights.empty
  | .mateW => s.turn = Color.black ∧ s.rights = Rights.empty
  | .mateB => s.turn = Color.white ∧ s.rights = Rights.empty

private instance toyReachInvWDec : DecidablePred ToyReachInvW := fun s => by
  unfold ToyReachInvW
  cases s.placement <;> infer_instance

private theorem toyReachInvW_step {s s' : toyFideCutsetRules.State} {m : ToyMove}
    (hs : ToyReachInvW s) (hstep : toyFideCutsetRules.LegalStep s m s') :
    ToyReachInvW s' := by
  rcases hstep with ⟨_, hr, ht, hm⟩
  cases s with
  | mk p t r ep =>
    cases s' with
    | mk p' t' r' ep' =>
      dsimp only at hr ht hm
      cases m <;> dsimp only [ToyMove.keepMask] at hr hm
      · -- mResetA: start -> b1a
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        rw [hr, hs.2, Rights.inter_all_right]; exact Or.inl rfl
      · -- mQuietB: start -> b1b
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        rw [hr, hs.2, Rights.inter_all_right]
      · -- mToB4: start -> b4
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        exact ⟨by rw [ht, hs.1]; rfl, by rw [hr, hs.2, Rights.inter_all_right]⟩
      · -- mDropRights: start -> b2
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        exact ⟨by rw [ht, hs.1]; rfl, by rw [hr, Rights.inter_empty_right]⟩
      · -- mPrep: start -> prep
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        exact ⟨by rw [ht, hs.1]; rfl, by rw [hr, hs.2, Rights.inter_all_right]⟩
      · -- mToPok1: start -> pok1
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        exact ⟨by rw [ht, hs.1]; rfl, by rw [hr, hs.2, Rights.inter_all_right]⟩
      · -- mPrepResetA: prep -> b1a
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        rw [hr, hs.2, Rights.inter_all_right]; exact Or.inl rfl
      · -- mPrepQuietB: prep -> b1b
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        rw [hr, hs.2, Rights.inter_all_right]
      · -- mB1bFlip: b1b -> b1b
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        rw [hr, hs, Rights.inter_all_right]
      · -- mB1bToA: b1b -> b1a
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        rw [hr, hs, Rights.inter_all_right]; exact Or.inl rfl
      · -- mB4ToB1b: b4 -> b1b
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        rw [hr, hs.2, Rights.inter_all_right]
      · -- mB2ToA: b2 -> b1a
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        rw [hr, hs.2, Rights.inter_all_right]; exact Or.inr rfl
      · -- mPok1To0: pok1 -> pok0
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        exact ⟨by rw [ht, hs.1]; rfl, by rw [hr, hs.2, Rights.inter_all_right]⟩
      · -- mPok0Exit: pok0 -> b1a
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        rw [hr, hs.2, Rights.inter_all_right]; exact Or.inl rfl
      · -- mAFlip: b1a -> b1a
        rcases hm with ⟨hp, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW] at hs ⊢
        rw [hr, Rights.inter_all_right]; exact hs
      · -- mMateW: (b1a, white) -> mateW
        rcases hm with ⟨hp, ht_w, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW]
        exact ⟨by rw [ht, ht_w]; rfl, by rw [hr, Rights.inter_empty_right]⟩
      · -- mMateB: (b1a, black) -> mateB
        rcases hm with ⟨hp, ht_b, hp'⟩; subst hp; subst hp'
        dsimp only [ToyReachInvW]
        exact ⟨by rw [ht, ht_b]; rfl, by rw [hr, Rights.inter_empty_right]⟩

private theorem toyReachInvW_walk {a b : toyFideCutsetRules.State}
    (w : toyFideCutsetRules.Walk a b) (ha : ToyReachInvW a) : ToyReachInvW b := by
  induction w with
  | nil _ => exact ha
  | cons _ hstep _ ih => exact ih (toyReachInvW_step ha hstep)

/-- Exact classification of FIDE-75 reachability from `startWhite` in `toyFideCutsetRules`. -/
private theorem toyFideReachW75_iff (s : toyFideCutsetRules.State) :
    FideReachW_75only toyFideCutsetRules s ↔ ToyReachInvW s := by
  constructor
  · rintro ⟨w, _⟩
    exact toyReachInvW_walk w ⟨rfl, rfl⟩
  · intro hinv
    cases s with
    | mk p t r ep =>
      cases ep with
      | some e => exact nomatch e
      | none =>
        cases p with
        | start =>
          rcases hinv with ⟨ht, hr⟩; subst ht; subst hr
          exact ⟨.nil _, by simp [ChessRules.Walk.ClockBound]⟩
        | prep =>
          rcases hinv with ⟨ht, hr⟩; subst ht; subst hr
          exact ⟨.cons .mPrep ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _), by
            simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
        | b1b =>
          dsimp only [ToyReachInvW] at hinv; subst hinv
          cases t with
          | black =>
            exact ⟨.cons .mQuietB ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _), by
              simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
          | white =>
            exact ⟨.cons (s₁ := ts .b1b .black Rights.all) .mQuietB ⟨rfl, rfl, rfl, rfl, rfl⟩
              (.cons .mB1bFlip ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _)), by
              simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
        | b4 =>
          rcases hinv with ⟨ht, hr⟩; subst ht; subst hr
          exact ⟨.cons .mToB4 ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _), by
            simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
        | b2 =>
          rcases hinv with ⟨ht, hr⟩; subst ht; subst hr
          exact ⟨.cons .mDropRights ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _), by
            simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
        | pok1 =>
          rcases hinv with ⟨ht, hr⟩; subst ht; subst hr
          exact ⟨.cons .mToPok1 ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _), by
            simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
        | pok0 =>
          rcases hinv with ⟨ht, hr⟩; subst ht; subst hr
          exact ⟨.cons (s₁ := ts .pok1 .black Rights.all) .mToPok1 ⟨rfl, rfl, rfl, rfl, rfl⟩
            (.cons .mPok1To0 ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _)), by
            simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
        | b1a =>
          rcases hinv with hr | hr
          · subst hr
            cases t with
            | black =>
              exact ⟨.cons .mResetA ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _), by
                simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
            | white =>
              exact ⟨.cons (s₁ := ts .b1a .black Rights.all) .mResetA ⟨rfl, rfl, rfl, rfl, rfl⟩
                (.cons .mAFlip ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _)), by
                simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
          · subst hr
            cases t with
            | black =>
              exact ⟨.cons (s₁ := ts .b2 .black Rights.empty) .mDropRights ⟨rfl, rfl, rfl, rfl, rfl⟩
                (.cons (s₁ := ts .b1a .white Rights.empty) .mB2ToA ⟨rfl, rfl, rfl, rfl, rfl⟩
                  (.cons .mAFlip ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _))), by
                simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
            | white =>
              exact ⟨.cons (s₁ := ts .b2 .black Rights.empty) .mDropRights ⟨rfl, rfl, rfl, rfl, rfl⟩
                (.cons .mB2ToA ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _)), by
                simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
        | mateW =>
          rcases hinv with ⟨ht, hr⟩; subst ht; subst hr
          exact ⟨.cons (s₁ := ts .b1a .black Rights.all) .mResetA ⟨rfl, rfl, rfl, rfl, rfl⟩
            (.cons (s₁ := ts .b1a .white Rights.all) .mAFlip ⟨rfl, rfl, rfl, rfl, rfl⟩
              (.cons .mMateW ⟨rfl, rfl, rfl, rfl, rfl, rfl⟩ (.nil _))), by
            simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
        | mateB =>
          rcases hinv with ⟨ht, hr⟩; subst ht; subst hr
          exact ⟨.cons (s₁ := ts .b1a .black Rights.all) .mResetA ⟨rfl, rfl, rfl, rfl, rfl⟩
            (.cons .mMateB ⟨rfl, rfl, rfl, rfl, rfl, rfl⟩ (.nil _)), by
            simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩

private theorem toyFideReachW_iff {k : Nat} (hk : 2 ≤ k) (s : toyFideCutsetRules.State) :
    FideReachW toyFideCutsetRules k s ↔ ToyReachInvW s :=
  (fide_reach_kfold_eq_75only toyFideCutsetRules hk s).trans (toyFideReachW75_iff s)

private theorem toyFideReachB_iff {k : Nat} (hk : 2 ≤ k) (s : toyFideCutsetRules.State) :
    FideReachB toyFideCutsetRules k s ↔ ToyReachInvW (toyFideCutsetRules.mirrorState s) :=
  (fideReachB_iff_fideReachW_mirror toyFideCutsetRules k s).trans
    (toyFideReachW_iff hk (toyFideCutsetRules.mirrorState s))

private instance decFideReachW5 : DecidablePred (FideReachW toyFideCutsetRules 5) := fun s =>
  if h : ToyReachInvW s then isTrue ((toyFideReachW_iff (by decide) s).mpr h)
  else isFalse (fun hr => h ((toyFideReachW_iff (by decide) s).mp hr))

private instance decFideReachB5 : DecidablePred (FideReachB toyFideCutsetRules 5) := fun s =>
  if h : ToyReachInvW (toyFideCutsetRules.mirrorState s) then
    isTrue ((toyFideReachB_iff (by decide) s).mpr h)
  else isFalse (fun hr => h ((toyFideReachB_iff (by decide) s).mp hr))

/-- Helper: any all-quiet walk in `toyFideCutsetRules` starting at `ts .b1b .black Rights.all`
    stays inside `{ts .b1b .black Rights.all, ts .b1b .white Rights.all}` and therefore has
    a quiet walk of length `≤ 1` (quiet eccentricity `D_q = 1`)! -/
private theorem toy_b1b_quiet_ecc :
    ∀ (u : toyFideCutsetRules.State)
      (q : toyFideCutsetRules.Walk (ts .b1b .black Rights.all) u),
      q.allQuiet →
      ∃ q_short : toyFideCutsetRules.Walk (ts .b1b .black Rights.all) u,
        q_short.allQuiet ∧ q_short.length ≤ 1 := by
  have hInv : ∀ {a b : toyFideCutsetRules.State} (w : toyFideCutsetRules.Walk a b),
      w.allQuiet → a.placement = .b1b → a.rights = Rights.all →
      b.placement = .b1b ∧ b.rights = Rights.all := by
    intro a b w
    induction w with
    | nil _ => intro _ hp hr; exact ⟨hp, hr⟩
    | @cons a₁ b₁ _ mv hstep rest ih =>
      intro hq hp hr
      rcases hstep with ⟨_, hsr, _, hm⟩
      cases mv with
      | mB1bFlip =>
        have hsr' : b₁.rights = Rights.all := by rw [hsr, hr]; rfl
        exact ih hq.2 hm.2 hsr'
      | mResetA | mPrepResetA | mB1bToA | mB2ToA | mPok0Exit | mMateW | mMateB =>
        cases hq.1
      | mQuietB | mToB4 | mDropRights | mPrep | mToPok1 | mPrepQuietB | mB4ToB1b | mPok1To0 | mAFlip =>
        have hsrc := hm.1
        rw [hp] at hsrc
        cases hsrc
  intro u q hq
  have ⟨hup, hur⟩ := hInv q hq rfl rfl
  cases u with
  | mk p t r ep =>
    cases ep with
    | some e => exact nomatch e
    | none =>
      dsimp only at hup hur
      subst hup; subst hur
      cases t with
      | black => exact ⟨.nil _, trivial, Nat.zero_le 1⟩
      | white =>
        exact ⟨.cons .mB1bFlip ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _),
          by simp [ChessRules.Walk.allQuiet, toyFideCutsetRules, ToyMove.isReset],
          by simp [ChessRules.Walk.length]⟩

/-- Helper: `ts .b4 .black Rights.all` satisfies Generalized Epoch-End Replacement `(F-B4)`
    even though `ts .b4 .black Rights.all` is strictly unreachable from `startBlack`! -/
private theorem toy_b4_epoch_end :
    ChannelB4EpochEnd toyFideCutsetRules Color.white (ts .b4 .black Rights.all) := by
  have hInv : ∀ {a b : toyFideCutsetRules.State} (w : toyFideCutsetRules.Walk a b),
      w.allQuiet → (a.placement = .b4 ∨ a.placement = .b1b) → a.rights = Rights.all →
      (b.placement = .b4 ∨ b.placement = .b1b) ∧ b.rights = Rights.all := by
    intro a b w
    induction w with
    | nil _ => intro _ hp hr; exact ⟨hp, hr⟩
    | @cons a₁ b₁ _ mv hstep rest ih =>
      intro hq hp hr
      rcases hstep with ⟨_, hsr, _, hm⟩
      cases mv with
      | mB4ToB1b =>
        have hsr' : b₁.rights = Rights.all := by rw [hsr, hr]; rfl
        exact ih hq.2 (Or.inr hm.2) hsr'
      | mB1bFlip =>
        have hsr' : b₁.rights = Rights.all := by rw [hsr, hr]; rfl
        exact ih hq.2 (Or.inr hm.2) hsr'
      | mResetA | mPrepResetA | mB1bToA | mB2ToA | mPok0Exit | mMateW | mMateB =>
        cases hq.1
      | mQuietB | mToB4 | mDropRights | mPrep | mToPok1 | mPrepQuietB | mPok1To0 | mAFlip =>
        have hsrc := hm.1
        rcases hp with h | h <;> (rw [h] at hsrc; cases hsrc)
  constructor
  · intro Q qWalk hq ⟨r, y, hstep, hres⟩
    have ⟨hQp, hQr⟩ := hInv qWalk hq (Or.inl rfl) rfl
    have hQ_ne_b4 : Q.placement ≠ .b4 := by
      intro hb4
      rcases hstep with ⟨_, _, _, hm⟩
      cases r with
      | mB4ToB1b => cases hres
      | mResetA | mQuietB | mToB4 | mDropRights | mPrep | mToPok1 | mPrepResetA | mPrepQuietB
        | mB1bFlip | mB1bToA | mB2ToA | mPok1To0 | mPok0Exit | mAFlip | mMateW | mMateB =>
        have hsrc := hm.1
        rw [hb4] at hsrc
        cases hsrc
    have hQ_b1b : Q.placement = .b1b := by
      rcases hQp with h | h
      · exact False.elim (hQ_ne_b4 h)
      · exact h
    cases Q with
    | mk qp qt qr qep =>
      cases qep with
      | some e => exact nomatch e
      | none =>
        dsimp only at hQ_b1b hQr
        subst hQ_b1b; subst hQr
        cases qt with
        | white =>
          exact ⟨.cons .mQuietB ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _), by
            simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
        | black =>
          exact ⟨.cons (s₁ := ts .prep .white Rights.all) .mPrep ⟨rfl, rfl, rfl, rfl, rfl⟩
            (.cons .mPrepQuietB ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _)), by
            simp [ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]⟩
  · intro m qWalk hq hm
    have ⟨hmp, _⟩ := hInv qWalk hq (Or.inl rfl) rfl
    rcases hm with ⟨h1, _⟩ | ⟨h1, _⟩ <;> rcases hmp with h2 | h2 <;> (rw [h1] at h2; cases h2)

/-- Helper: in `toyFideCutsetRules`, any walk staying in the singleton cage `{startWhite}`
    satisfies `IsNoCastle`. -/
private theorem toy_walk_in_start_cage {u : toyFideCutsetRules.State}
    (w₁ : toyFideCutsetRules.Walk toyFideCutsetRules.startWhite u)
    (hall : ∀ x ∈ w₁.states, x = toyFideCutsetRules.startWhite) :
    u = toyFideCutsetRules.startWhite ∧ w₁.IsNoCastle := by
  have hu : u = toyFideCutsetRules.startWhite := hall u w₁.states_last_mem
  have hnc : w₁.IsNoCastle :=
    walk_isNoCastle_of_inside_cage (C := fun _ => True) (fun _ _ _ => rfl) w₁ (fun _ _ => trivial)
  exact ⟨hu, hnc⟩

/-- Helper: cardinality of a unique singleton predicate on `FiniteType α` equals `1`. -/
private theorem cardP_singleton {α : Type} [DecidableEq α] (F : FiniteType α) (a : α)
    (P : α → Prop) [DecidablePred P] (hiff : ∀ x, P x ↔ x = a) :
    cardP F P = 1 := by
  have h1 : cardP F P = F.card (fun x => x == a) := by
    unfold cardP
    apply F.card_congr
    intro x
    by_cases hx : x = a
    · subst hx
      have hP : P x := (hiff x).mpr rfl
      simp [hP]
    · have hnotP : ¬ P x := fun hP => hx ((hiff x).mp hP)
      simp [hnotP, beq_false_of_ne hx]
  rw [h1]
  unfold FiniteType.card
  have hmem : a ∈ F.elems := F.complete a
  have hnd : F.elems.Nodup := F.nodup
  generalize F.elems = l at hmem hnd
  induction l with
  | nil => cases hmem
  | cons x t ih =>
    have ⟨hx_not, ht_nd⟩ := List.nodup_cons.mp hnd
    by_cases hxa : x = a
    · subst hxa
      simp only [List.filter_cons, beq_self_eq_true, ↓reduceIte, List.length_cons]
      have hnil : ∀ (l' : List α), x ∉ l' → l'.filter (fun y => y == x) = [] := by
        intro l'
        induction l' with
        | nil => intro _; rfl
        | cons y r ihr =>
          intro hnot
          have hne : y ≠ x := fun hEq => hnot (hEq ▸ List.mem_cons_self ..)
          have hnot_r : x ∉ r := fun hm => hnot (List.mem_cons_of_mem y hm)
          simp [beq_false_of_ne hne, ihr hnot_r]
      rw [hnil t hx_not]; rfl
    · have hmem_t : a ∈ t := by
        rcases List.mem_cons.mp hmem with hEq | hm
        · exact absurd hEq.symm hxa
        · exact hm
      simp [beq_false_of_ne hxa, ih hmem_t ht_nd]

/-- **Complete All-Channel Non-Vacuity Theorem (`toyFideCutset_all_channels_nonvacuity`):**
    Instantiates BOTH `fide_cage_exit_cutset_implies_wb_eq` AND
    `fide_cage_exit_cutset_imp_mateSystem` on `toyFideCutsetRules` at FIDE 5-fold (`k = 5`),
    simultaneously exercising ALL channels:
      - Channel `(B1a)` on exit `.mResetA` (clock 0),
      - Channel `(B1b)` on exit `.mQuietB` (eccentricity `D_q = 1`, where `altPrefix` has clock `2 > 1`
        so `(B1a)` STRICTLY FAILS on that witness!),
      - Channel `(F-B4)` on exit `.mToB4` (generalized epoch-end replacement, where the exit is
        strictly unreachable from `startBlack` so `(B1a)` and `(B1b)` BOTH fail, has `rights = all ≠ empty`
        so `(B2)` fails, and enters a cyclic quiet component!),
      - Channel `(B2)` on exit `.mDropRights` (path-level `IsNoCastle` + `rights = empty`, where
        the exit is strictly unreachable from `startBlack`, so `(B1a)` and `(B1b)` BOTH fail!),
      - Channel `(B3-1)` on exit `.mPrep` (depth-1 zero-mate pocket), AND
      - Channel `(B3-2)` on exit `.mToPok1` (depth-2 zero-mate pocket, where the exit is strictly
        unreachable from `startBlack` AND has `rights = all ≠ empty`, so `(B1a)/(B1b)/(B2)` ALL fail!),
    and proves:
      1. `startWhite`, `b4`, `b2`, `pok1` are all genuinely unreachable from `startBlack`,
      2. Real White-win mate `⟨.mateW, .black, empty, none⟩` and Black-win mate
         `⟨.mateB, .white, empty, none⟩` are BOTH FIDE-reachable,
      3. `M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal ∧ M.W = 1 ∧ M.B = 1`, AND
      4. `cardP` White-first = Black-first AND White-wins = Black-wins across ALL layers! -/
theorem toyFideCutset_all_channels_nonvacuity :
    let M := fideMateSystemOf toyFideCutsetRules 5 toyFideFinite
    -- 1. Non-trivial unpaired cage & strict channel separations:
    (¬ FideReachB toyFideCutsetRules 5 toyFideCutsetRules.startWhite) ∧
    (¬ FideReachB toyFideCutsetRules 5 (ts .b4 .black Rights.all)) ∧
    (¬ FideReachB toyFideCutsetRules 5 (ts .b2 .black Rights.empty)) ∧
    (¬ FideReachB toyFideCutsetRules 5 (ts .pok1 .black Rights.all)) ∧
    -- 2. Real reachable White-win and Black-win mates:
    (isMateW toyFideCutsetRules (ts .mateW .black Rights.empty) ∧
     FideReachW toyFideCutsetRules 5 (ts .mateW .black Rights.empty)) ∧
    (isMateB toyFideCutsetRules (ts .mateB .white Rights.empty) ∧
     FideReachW toyFideCutsetRules 5 (ts .mateB .white Rights.empty)) ∧
    -- 3. Full Master Cutset conclusions (MateSystem + stratified cardP equality):
    M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal ∧
    M.W = 1 ∧ M.B = 1 ∧
    cardP toyFideFinite (fun m => toyFideCutsetRules.isMate m ∧ FideReachW toyFideCutsetRules 5 m) =
      cardP toyFideFinite (fun m => toyFideCutsetRules.isMate m ∧ FideReachB toyFideCutsetRules 5 m) ∧
    (∀ ℓ : Nat,
      cardP toyFideFinite (fun m => isMateW toyFideCutsetRules m ∧ m.placement.phase = ℓ ∧
        FideReachW toyFideCutsetRules 5 m) =
      cardP toyFideFinite (fun m => isMateB toyFideCutsetRules m ∧ m.placement.phase = ℓ ∧
        FideReachW toyFideCutsetRules 5 m)) := by
  -- Shared Channel (B1aZero) witness for `ts .b1a .black Rights.all` (from startBlack via prep)
  have hB1a_black : ChannelB1aZero toyFideCutsetRules Color.white (ts .b1a .black Rights.all) := by
    let p : toyFideCutsetRules.Walk toyFideCutsetRules.startBlack (ts .prep .white Rights.all) :=
      .cons .mPrep ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _)
    exact channelB1aZero_of_reset_end p .mPrepResetA ⟨rfl, rfl, rfl, rfl, rfl⟩
      (by simp [p, ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]) rfl
  -- Shared Channel (B1aZero) witness for `ts .b1a .white Rights.all` (from startBlack directly)
  have hB1a_white : ChannelB1aZero toyFideCutsetRules Color.white (ts .b1a .white Rights.all) :=
    channelB1aZero_of_reset_end (.nil toyFideCutsetRules.startBlack)
      .mResetA ⟨rfl, rfl, rfl, rfl, rfl⟩ (by simp [ChessRules.Walk.ClockBound]) rfl
  -- Shared Channel (B1b) witness for `ts .b1b .black Rights.all` (altPrefix clock = 2 > 1, D_q = 1!)
  have hB1b_black : ChannelB1b toyFideCutsetRules Color.white (ts .b1b .black Rights.all) := by
    let altP : toyFideCutsetRules.Walk toyFideCutsetRules.startBlack (ts .b1b .black Rights.all) :=
      .cons (s₁ := ts .prep .white Rights.all) .mPrep ⟨rfl, rfl, rfl, rfl, rfl⟩
        (.cons .mPrepQuietB ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _))
    exact channelB1b_of_uniform_ecc altP
      (by simp [altP, ChessRules.Walk.ClockBound, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset])
      (by simp [altP, ChessRules.Walk.endClock, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset])
      toy_b1b_quiet_ecc
  -- Shared FIDE no-castling pairing certificate for Channel (B2)
  have hNoCastlePaired : ∀ m : toyFideCutsetRules.State, toyFideCutsetRules.isMate m →
      FideNoCastleReach75 toyFideCutsetRules Color.white m →
      FideReach75 toyFideCutsetRules Color.black m := by
    intro m hm ⟨w, _, h75⟩
    have hinv : ToyReachInvW m := (toyFideReachW75_iff m).mp ⟨w, h75⟩
    apply (fideReachB_75only_iff_fideReachW_75only_mirror toyFideCutsetRules m).mpr
    rw [toyFideReachW75_iff]
    cases m with
    | mk p t r ep =>
      rcases hm with ⟨hp, ht⟩ | ⟨hp, ht⟩ <;> subst hp <;> subst ht
      · dsimp only [ToyReachInvW] at hinv
        refine ⟨rfl, ?_⟩
        change r.mirror = Rights.empty
        rw [hinv.2]; rfl
      · dsimp only [ToyReachInvW] at hinv
        refine ⟨rfl, ?_⟩
        change r.mirror = Rights.empty
        rw [hinv.2]; rfl
  -- Unified cage `C := {startWhite}` and empty custom sink `Z := False`
  let C : toyFideCutsetRules.State → Prop := fun s => s = toyFideCutsetRules.startWhite
  let Z : toyFideCutsetRules.State → Prop := fun _ => False
  have hNoMateC : ∀ s, C s → ¬ toyFideCutsetRules.isMate s := by
    intro s hs hm; subst hs
    rcases hm with ⟨h, _⟩ | ⟨h, _⟩ <;> cases h
  -- Unified 6-exit discharge exercising ALL channels: `(B1a)`, `(B1b)`, `(F-B4)`, `(B2)`, `(B3-1)`, `(B3-2)`!
  have hExit : ∀ {u v : toyFideCutsetRules.State}
      (w₁ : toyFideCutsetRules.Walk toyFideCutsetRules.startWhite u)
      (mv : ToyMove) (hstep : toyFideCutsetRules.LegalStep u mv v),
      (∀ x ∈ w₁.states, C x) → C u → ¬ C v →
      ChessRules.Walk.ClockBound 149 149 0 w₁ →
      let origPrefix : toyFideCutsetRules.Walk (toyFideCutsetRules.startFor Color.white) v :=
        w₁.append (.cons mv hstep (.nil v))
      DirectExitDischarged toyFideCutsetRules Color.white Z origPrefix ∨
      ChannelB3Any toyFideCutsetRules Color.white Z origPrefix := by
    intro u v w₁ mv hstep hall hCu _ _
    dsimp only
    have ⟨_, hw₁_nc⟩ := toy_walk_in_start_cage w₁ hall
    subst hCu
    rcases hstep with ⟨hep, hr, ht, hm⟩
    cases v with
    | mk vp vt vr vep =>
      cases vep with
      | some e => exact nomatch e
      | none =>
        dsimp only at hr ht hm
        cases mv
        -- 1. `.mResetA` -> Channel (B1a) (clock-0 reset splicing!)
        · rcases hm with ⟨_, hvp⟩; subst hvp
          have hvt : vt = Color.black := ht
          have hvr : vr = Rights.all := hr
          subst hvt; subst hvr
          exact Or.inl (Or.inl (channelB1aZero_imp_channelB1a hB1a_black _))
        -- 2. `.mQuietB` -> Channel (B1b) (local quiet-epoch eccentricity D_q = 1!)
        · rcases hm with ⟨_, hvp⟩; subst hvp
          have hvt : vt = Color.black := ht
          have hvr : vr = Rights.all := hr
          subst hvt; subst hvr
          exact Or.inl (Or.inr (Or.inl hB1b_black))
        -- 3. `.mToB4` -> Channel (F-B4) (generalized epoch-end replacement!)
        · rcases hm with ⟨_, hvp⟩; subst hvp
          have hvt : vt = Color.black := ht
          have hvr : vr = Rights.all := hr
          subst hvt; subst hvr
          exact Or.inl (Or.inr (Or.inr (Or.inl toy_b4_epoch_end)))
        -- 4. `.mDropRights` -> Channel (B2) (path-level noCastlingUsed + rights = empty!)
        · rcases hm with ⟨_, hvp⟩; subst hvp
          have hvr : vr = Rights.empty := hr
          refine Or.inl (Or.inr (Or.inr (Or.inr (Or.inl ⟨?_, hvr, hNoCastlePaired⟩))))
          exact (ChessRules.Walk.isNoCastle_append_iff w₁ _).mpr ⟨hw₁_nc, rfl⟩
        -- 5. `.mPrep` -> Channel (B3-1) (depth-1 zero-mate pocket!)
        · rcases hm with ⟨_, hvp⟩; subst hvp
          have hvt : vt = Color.black := ht
          have hvr : vr = Rights.all := hr
          subst hvt; subst hvr
          refine Or.inr ⟨1, ?_⟩
          refine ⟨fun d {x} pref => d = 0 ∧ x = ts .prep .black Rights.all ∧ 1 ≤ pref.endClock 0,
                  0, Nat.zero_lt_one, ⟨rfl, rfl, ?_⟩, ?_, ?_⟩
          · have happ := ChessRules.Walk.append_endClock 0 w₁
              (.cons .mPrep ⟨hep, hr, ht, ⟨rfl, rfl⟩⟩ (.nil (ts .prep .black Rights.all)))
            change 1 ≤ (w₁.append (.cons .mPrep ⟨hep, hr, ht, ⟨rfl, rfl⟩⟩
              (.nil (ts .prep .black Rights.all)))).endClock 0
            rw [happ]
            simp [ChessRules.Walk.endClock, ChessRules.stepClock, toyFideCutsetRules, ToyMove.isReset]
          · intro d x _ _ ⟨_, hx, _⟩ hm'
            subst hx; rcases hm' with ⟨h, _⟩ | ⟨h, _⟩ <;> cases h
          · intro d x y pref mv' hstep' _ ⟨_, hx, hclk⟩ _
            subst hx
            rcases hstep' with ⟨_, hry, hty, hmy⟩
            cases y with
            | mk yp yt yr yep =>
              cases yep with
              | some e => exact nomatch e
              | none =>
                dsimp only at hry hty hmy
                cases mv' with
                | mPrepResetA =>
                  -- `.mPrepResetA` -> Channel (B1aZero)
                  rcases hmy with ⟨_, hyp⟩; subst hyp
                  have hyt : yt = Color.white := hty
                  have hyr : yr = Rights.all := hry
                  subst hyt; subst hyr
                  exact Or.inr (Or.inl (channelB1aZero_imp_channelB1a hB1a_white _))
                | mPrepQuietB =>
                  -- `.mPrepQuietB` -> Channel (B1a) with altClock = 1 ≤ pref'.endClock 0
                  rcases hmy with ⟨_, hyp⟩; subst hyp
                  have hyt : yt = Color.white := hty
                  have hyr : yr = Rights.all := hry
                  subst hyt; subst hyr
                  let altB : toyFideCutsetRules.Walk toyFideCutsetRules.startBlack
                      (ts .b1b .white Rights.all) :=
                    .cons .mQuietB ⟨rfl, rfl, rfl, rfl, rfl⟩ (.nil _)
                  refine Or.inr (Or.inl ⟨altB,
                    by simp [altB, ChessRules.Walk.ClockBound, ChessRules.stepClock,
                      toyFideCutsetRules, ToyMove.isReset], ?_⟩)
                  have happ := ChessRules.Walk.append_endClock 0 pref
                    (.cons .mPrepQuietB ⟨rfl, hry, hty, ⟨rfl, rfl⟩⟩ (.nil (ts .b1b .white Rights.all)))
                  change altB.endClock 0 ≤ (pref.append (.cons .mPrepQuietB ⟨rfl, hry, hty, ⟨rfl, rfl⟩⟩
                    (.nil (ts .b1b .white Rights.all)))).endClock 0
                  rw [happ]
                  simp [ChessRules.Walk.endClock, ChessRules.stepClock,
                    toyFideCutsetRules, ToyMove.isReset, altB]
                | mResetA | mQuietB | mToB4 | mDropRights | mPrep | mToPok1
                  | mB1bFlip | mB1bToA | mB4ToB1b | mB2ToA | mPok1To0 | mPok0Exit
                  | mAFlip | mMateW | mMateB =>
                  cases hmy.1
        -- 6. `.mToPok1` -> Channel (B3-2) (depth-2 zero-mate pocket!)
        · rcases hm with ⟨_, hvp⟩; subst hvp
          have hvt : vt = Color.black := ht
          have hvr : vr = Rights.all := hr
          subst hvt; subst hvr
          refine Or.inr ⟨2, channelB3_of_state_pocket _
            (fun d x => (d = 1 ∧ x = ts .pok1 .black Rights.all) ∨
                        (d = 0 ∧ x = ts .pok0 .white Rights.all))
            (by decide) (Or.inl ⟨rfl, rfl⟩) ?_ ?_⟩
          · intro d x _ hP hm'
            rcases hP with ⟨_, rfl⟩ | ⟨_, rfl⟩ <;>
              (rcases hm' with ⟨h, _⟩ | ⟨h, _⟩ <;> cases h)
          · intro d x y mv' _ hP hstep'
            rcases hstep' with ⟨_, hry, hty, hmy⟩
            cases y with
            | mk yp yt yr yep =>
              cases yep with
              | some e => exact nomatch e
              | none =>
                dsimp only at hry hty hmy
                rcases hP with ⟨hd1, hx⟩ | ⟨hd0, hx⟩
                · subst hd1; subst hx
                  cases mv' with
                  | mPok1To0 =>
                    -- Only `.mPok1To0`: pok1 (d=1) -> pok0 (d=0 < 1)
                    rcases hmy with ⟨_, hyp⟩; subst hyp
                    have hyt : yt = Color.white := hty
                    have hyr : yr = Rights.all := hry
                    subst hyt; subst hyr
                    exact Or.inl ⟨0, Nat.zero_lt_one, Or.inr ⟨rfl, rfl⟩⟩
                  | mResetA | mQuietB | mToB4 | mDropRights | mPrep | mToPok1
                    | mPrepResetA | mPrepQuietB | mB1bFlip | mB1bToA | mB4ToB1b
                    | mB2ToA | mPok0Exit | mAFlip | mMateW | mMateB =>
                    cases hmy.1
                · subst hd0; subst hx
                  cases mv' with
                  | mPok0Exit =>
                    -- Only `.mPok0Exit`: pok0 (d=0) -> b1a (Channel B1aZero!)
                    rcases hmy with ⟨_, hyp⟩; subst hyp
                    have hyt : yt = Color.black := hty
                    have hyr : yr = Rights.all := hry
                    subst hyt; subst hyr
                    exact Or.inr (Or.inl hB1a_black)
                  | mResetA | mQuietB | mToB4 | mDropRights | mPrep | mToPok1
                    | mPrepResetA | mPrepQuietB | mB1bFlip | mB1bToA | mB4ToB1b
                    | mB2ToA | mPok1To0 | mAFlip | mMateW | mMateB =>
                    cases hmy.1
        all_goals (rcases hm with ⟨hsrc, _⟩; cases hsrc)
  -- Invoke BOTH Master Theorems on `toyFideCutsetRules`!
  have hWB := fide_cage_exit_cutset_implies_wb_eq toyFideCutsetRules (L := Nat) (k := 5) (by decide)
    toyFideFinite C Z rfl hNoMateC (fun hF _ => False.elim hF) (fun _ hF _ _ => False.elim hF)
    hExit (fun s => s.placement.phase) (fun s => by
      cases s with
      | mk p _ _ _ => cases p <;> rfl)
  have hMS := fide_cage_exit_cutset_imp_mateSystem toyFideCutsetRules (k := 5) (by decide)
    toyFideFinite C Z rfl hNoMateC (fun hF _ => False.elim hF) (fun _ hF _ _ => False.elim hF)
    hExit
  -- Verify non-trivial unpaired states & exact counts `M.W = 1`, `M.B = 1`
  have hUnpStart : ¬ FideReachB toyFideCutsetRules 5 toyFideCutsetRules.startWhite := by
    rw [toyFideReachB_iff (by decide)]
    intro h; exact absurd h.1 (by decide)
  have hUnpB4 : ¬ FideReachB toyFideCutsetRules 5 (ts .b4 .black Rights.all) := by
    rw [toyFideReachB_iff (by decide)]
    intro h; exact absurd h.1 (by decide)
  have hUnpB2 : ¬ FideReachB toyFideCutsetRules 5 (ts .b2 .black Rights.empty) := by
    rw [toyFideReachB_iff (by decide)]
    intro h; exact absurd h.1 (by decide)
  have hUnpPok1 : ¬ FideReachB toyFideCutsetRules 5 (ts .pok1 .black Rights.all) := by
    rw [toyFideReachB_iff (by decide)]
    intro h; exact absurd h.1 (by decide)
  have hMateW_ok : isMateW toyFideCutsetRules (ts .mateW .black Rights.empty) ∧
      FideReachW toyFideCutsetRules 5 (ts .mateW .black Rights.empty) :=
    ⟨⟨Or.inl ⟨rfl, rfl⟩, rfl⟩, (toyFideReachW_iff (by decide) _).mpr ⟨rfl, rfl⟩⟩
  have hMateB_ok : isMateB toyFideCutsetRules (ts .mateB .white Rights.empty) ∧
      FideReachW toyFideCutsetRules 5 (ts .mateB .white Rights.empty) :=
    ⟨⟨Or.inr ⟨rfl, rfl⟩, rfl⟩, (toyFideReachW_iff (by decide) _).mpr ⟨rfl, rfl⟩⟩
  have hW1 : cardP toyFideFinite (fun m => isMateW toyFideCutsetRules m ∧
      FideReachW toyFideCutsetRules 5 m) = 1 := by
    apply cardP_singleton toyFideFinite (ts .mateW .black Rights.empty)
    intro m
    rw [toyFideReachW_iff (by decide)]
    constructor
    · rintro ⟨⟨hm, ht⟩, hinv⟩
      cases m with
      | mk p t r ep =>
        cases ep with
        | some e => exact nomatch e
        | none =>
          dsimp only at ht
          subst ht
          rcases hm with ⟨hp, _⟩ | ⟨_, hcontra⟩
          · subst hp
            dsimp only [ToyReachInvW] at hinv
            rw [hinv.2]
          · cases hcontra
    · rintro rfl
      exact ⟨⟨Or.inl ⟨rfl, rfl⟩, rfl⟩, ⟨rfl, rfl⟩⟩
  have hB1 : cardP toyFideFinite (fun m => isMateB toyFideCutsetRules m ∧
      FideReachW toyFideCutsetRules 5 m) = 1 := by
    apply cardP_singleton toyFideFinite (ts .mateB .white Rights.empty)
    intro m
    rw [toyFideReachW_iff (by decide)]
    constructor
    · rintro ⟨⟨hm, ht⟩, hinv⟩
      cases m with
      | mk p t r ep =>
        cases ep with
        | some e => exact nomatch e
        | none =>
          dsimp only at ht
          subst ht
          rcases hm with ⟨_, hcontra⟩ | ⟨hp, _⟩
          · cases hcontra
          · subst hp
            dsimp only [ToyReachInvW] at hinv
            rw [hinv.2]
    · rintro rfl
      exact ⟨⟨Or.inr ⟨rfl, rfl⟩, rfl⟩, ⟨rfl, rfl⟩⟩
  exact ⟨hUnpStart, hUnpB4, hUnpB2, hUnpPok1, hMateW_ok, hMateB_ok,
         hMS.1, hMS.2.1, hMS.2.2.1, hMS.2.2.2.1.trans hW1, hMS.2.2.2.2.trans hB1,
         hWB.2.2.1, hWB.2.2.2.2.2⟩

/-- **Strict Channel Separation Lemma:**
    In `toyFideCutsetRules`, NO opposite-starter walk of ANY length can reach
    `ts .b1b .black Rights.all` with halfmove clock `≤ 1` (`¬ ChannelB1a ... 1 ...`),
    proving that Channel `(B1b)` / `(F-B4)` is genuinely required on exit `.mQuietB`! -/
theorem toy_b1b_strictly_fails_B1a :
    ¬ ChannelB1a toyFideCutsetRules Color.white 1 (ts .b1b .black Rights.all) := by
  rintro ⟨alt, _, hclk⟩
  have hAllQuiet : ∀ {a b : toyFideCutsetRules.State} (w : toyFideCutsetRules.Walk a b),
      toyFideCutsetRules.progress b ≤ toyFideCutsetRules.progress a → w.allQuiet := by
    intro a b w
    induction w with
    | nil _ => intro _; trivial
    | cons mv hstep rest ih =>
      intro hle
      have hrest := rest.progress_le_along
      have hst := toyFideCutsetRules.progress_nondec hstep
      have hres : toyFideCutsetRules.isReset mv = false := by
        cases hm : toyFideCutsetRules.isReset mv with
        | false => rfl
        | true =>
          have hlt := toyFideCutsetRules.progress_reset_lt hstep hm
          omega
      exact ⟨hres, ih (by omega)⟩
  have hq : alt.allQuiet := hAllQuiet alt (Nat.le_refl 0)
  have hend : alt.endClock 0 = alt.length := by
    rw [ChessRules.Walk.endClock_of_allQuiet hq 0, Nat.zero_add]
  rw [hend] at hclk
  cases alt with
  | @cons _ s₁ _ mv₁ hstep₁ rest =>
    cases rest with
    | nil =>
      have ht : (ts .b1b .black Rights.all).turn = toyFideCutsetRules.startBlack.turn.flip :=
        hstep₁.2.2.1
      cases ht
    | cons _ _ _ =>
      simp [ChessRules.Walk.length] at hclk

/-- Concrete 10-vertex `SymGameGraph` exercising `SymGameGraph.cage_exit_cutset_B3_implies_wb_eq`
    and `SymGameGraph.cage_exit_cutset_B3_imp_mateSystem` via a genuine depth-2 zero-mate pocket
    `s0W -> pok1W -> pok0W -> hubW`! -/
inductive ToyB3Node where
  | s0W | s0B
  | pok1W | pok1B
  | pok0W | pok0B
  | hubW | hubB
  | mateW | mateB
  deriving DecidableEq, Repr

private def toyB3Tau : ToyB3Node → ToyB3Node
  | .s0W   => .s0B   | .s0B   => .s0W
  | .pok1W => .pok1B | .pok1B => .pok1W
  | .pok0W => .pok0B | .pok0B => .pok0W
  | .hubW  => .hubB  | .hubB  => .hubW
  | .mateW => .mateB | .mateB => .mateW

private def toyB3Edge : ToyB3Node → ToyB3Node → Prop
  | .s0W,   .pok1W => True
  | .s0B,   .pok1B => True
  | .pok1W, .pok0W => True
  | .pok1B, .pok0B => True
  | .pok0W, .hubW  => True
  | .pok0B, .hubB  => True
  | .hubW,  .hubB  => True
  | .hubB,  .hubW  => True
  | .hubW,  .mateW => True
  | .hubB,  .mateB => True
  | _,      _      => False

def toyB3SymGraph : SymGameGraph ToyB3Node where
  Edge := toyB3Edge
  s0 := .s0W
  tau := toyB3Tau
  tau_invol := fun v => by cases v <;> rfl
  tau_edge := fun {u v} h => by cases u <;> cases v <;> exact h
  isMateW := fun v => v = .mateW
  isMateB := fun v => v = .mateB
  mate_disjoint := fun v ⟨hW, hB⟩ => by rw [hW] at hB; cases hB
  tau_mateW := fun v => by cases v <;> simp [toyB3Tau]

private def toyB3Finite : FiniteType ToyB3Node where
  elems := [.s0W, .s0B, .pok1W, .pok1B, .pok0W, .pok0B, .hubW, .hubB, .mateW, .mateB]
  nodup := by decide
  complete := fun v => by cases v <;> simp

private def toyB3ReachablePred : ToyB3Node → Prop
  | .s0W | .pok1W | .pok0W | .hubW | .hubB | .mateW | .mateB => True
  | .s0B | .pok1B | .pok0B => False

private instance toyB3ReachablePredDec : DecidablePred toyB3ReachablePred := fun v => by
  cases v <;> unfold toyB3ReachablePred <;> infer_instance

private theorem toyB3Reach_iff (v : ToyB3Node) :
    toyB3SymGraph.Reach toyB3SymGraph.s0 v ↔ toyB3ReachablePred v := by
  constructor
  · rintro ⟨w⟩
    have hInv : ∀ {a b : ToyB3Node}, toyB3SymGraph.Walk a b →
        toyB3ReachablePred a → toyB3ReachablePred b := by
      intro a b w'
      induction w' with
      | nil _ => intro h; exact h
      | @cons u v' _ he _ ih =>
        intro hu
        apply ih
        change toyB3Edge u v' at he
        cases u <;> cases v' <;> first | exact False.elim he | exact False.elim hu | trivial
    exact hInv w trivial
  · intro hv
    cases v with
    | s0W   => exact toyB3SymGraph.reach_refl .s0W
    | pok1W => exact toyB3SymGraph.reach_step (u := ToyB3Node.s0W) (v := ToyB3Node.pok1W) trivial
    | pok0W =>
      exact toyB3SymGraph.reach_trans
        (toyB3SymGraph.reach_step (u := ToyB3Node.s0W) (v := ToyB3Node.pok1W) trivial)
        (toyB3SymGraph.reach_step (u := ToyB3Node.pok1W) (v := ToyB3Node.pok0W) trivial)
    | hubW =>
      exact toyB3SymGraph.reach_trans
        (toyB3SymGraph.reach_trans
          (toyB3SymGraph.reach_step (u := ToyB3Node.s0W) (v := ToyB3Node.pok1W) trivial)
          (toyB3SymGraph.reach_step (u := ToyB3Node.pok1W) (v := ToyB3Node.pok0W) trivial))
        (toyB3SymGraph.reach_step (u := ToyB3Node.pok0W) (v := ToyB3Node.hubW) trivial)
    | hubB =>
      exact toyB3SymGraph.reach_trans
        (toyB3SymGraph.reach_trans
          (toyB3SymGraph.reach_trans
            (toyB3SymGraph.reach_step (u := ToyB3Node.s0W) (v := ToyB3Node.pok1W) trivial)
            (toyB3SymGraph.reach_step (u := ToyB3Node.pok1W) (v := ToyB3Node.pok0W) trivial))
          (toyB3SymGraph.reach_step (u := ToyB3Node.pok0W) (v := ToyB3Node.hubW) trivial))
        (toyB3SymGraph.reach_step (u := ToyB3Node.hubW) (v := ToyB3Node.hubB) trivial)
    | mateW =>
      exact toyB3SymGraph.reach_trans
        (toyB3SymGraph.reach_trans
          (toyB3SymGraph.reach_trans
            (toyB3SymGraph.reach_step (u := ToyB3Node.s0W) (v := ToyB3Node.pok1W) trivial)
            (toyB3SymGraph.reach_step (u := ToyB3Node.pok1W) (v := ToyB3Node.pok0W) trivial))
          (toyB3SymGraph.reach_step (u := ToyB3Node.pok0W) (v := ToyB3Node.hubW) trivial))
        (toyB3SymGraph.reach_step (u := ToyB3Node.hubW) (v := ToyB3Node.mateW) trivial)
    | mateB =>
      exact toyB3SymGraph.reach_trans
        (toyB3SymGraph.reach_trans
          (toyB3SymGraph.reach_trans
            (toyB3SymGraph.reach_trans
              (toyB3SymGraph.reach_step (u := ToyB3Node.s0W) (v := ToyB3Node.pok1W) trivial)
              (toyB3SymGraph.reach_step (u := ToyB3Node.pok1W) (v := ToyB3Node.pok0W) trivial))
            (toyB3SymGraph.reach_step (u := ToyB3Node.pok0W) (v := ToyB3Node.hubW) trivial))
          (toyB3SymGraph.reach_step (u := ToyB3Node.hubW) (v := ToyB3Node.hubB) trivial))
        (toyB3SymGraph.reach_step (u := ToyB3Node.hubB) (v := ToyB3Node.mateB) trivial)
    | s0B | pok1B | pok0B => exact False.elim hv

private instance toyB3MateWDec : DecidablePred toyB3SymGraph.isMateW :=
  fun v => inferInstanceAs (Decidable (v = ToyB3Node.mateW))

private instance toyB3MateBDec : DecidablePred toyB3SymGraph.isMateB :=
  fun v => inferInstanceAs (Decidable (v = ToyB3Node.mateB))

private instance toyB3ReachDec : DecidablePred (toyB3SymGraph.Reach toyB3SymGraph.s0) := fun v =>
  if h : toyB3ReachablePred v then isTrue ((toyB3Reach_iff v).mpr h)
  else isFalse (fun hr => h ((toyB3Reach_iff v).mp hr))

/-- Non-vacuity witness for `SymGameGraph.cage_exit_cutset_B3_implies_wb_eq` and
    `SymGameGraph.cage_exit_cutset_B3_imp_mateSystem` exercising a genuine depth-2 pocket! -/
theorem toy_symGraph_B3_nonvacuity :
    let M := toyB3SymGraph.mateSystemOf toyB3Finite
    toyB3SymGraph.Unpaired .pok1W ∧
    toyB3SymGraph.Unpaired .pok0W ∧
    M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal ∧ M.W = 1 ∧ M.B = 1 := by
  have hHubPair : toyB3SymGraph.Paired .hubW :=
    ⟨(toyB3Reach_iff .hubW).mpr trivial,
     toyB3SymGraph.reach_trans
       (toyB3SymGraph.reach_trans
         (toyB3SymGraph.reach_trans
           (toyB3SymGraph.reach_step (u := ToyB3Node.s0B) (v := ToyB3Node.pok1B) trivial)
           (toyB3SymGraph.reach_step (u := ToyB3Node.pok1B) (v := ToyB3Node.pok0B) trivial))
         (toyB3SymGraph.reach_step (u := ToyB3Node.pok0B) (v := ToyB3Node.hubB) trivial))
       (toyB3SymGraph.reach_step (u := ToyB3Node.hubB) (v := ToyB3Node.hubW) trivial)⟩
  have hUnp1 : toyB3SymGraph.Unpaired .pok1W := by
    refine ⟨(toyB3Reach_iff .pok1W).mpr trivial, ?_⟩
    rw [toyB3SymGraph.reach_tau_s0_iff, toyB3Reach_iff]
    exact fun h => h
  have hUnp0 : toyB3SymGraph.Unpaired .pok0W := by
    refine ⟨(toyB3Reach_iff .pok0W).mpr trivial, ?_⟩
    rw [toyB3SymGraph.reach_tau_s0_iff, toyB3Reach_iff]
    exact fun h => h
  have hMS := toyB3SymGraph.cage_exit_cutset_B3_imp_mateSystem toyB3Finite
    (fun v => v = .s0W) (fun _ => False) rfl
    (fun v hv hm => by subst hv; rcases hm with h | h <;> cases h)
    (fun hF _ => False.elim hF)
    (fun _ hF _ _ => False.elim hF)
    (fun {u v} _ hu he _ => by
      subst hu
      change toyB3Edge .s0W v at he
      cases v with
      | pok1W =>
        refine Or.inr (Or.inr ⟨2,
          fun d x => (d = 1 ∧ x = .pok1W) ∨ (d = 0 ∧ x = .pok0W),
          1, by decide, Or.inl ⟨rfl, rfl⟩, ?_, ?_⟩)
        · intro d x _ hP hm
          rcases hP with ⟨_, rfl⟩ | ⟨_, rfl⟩ <;> rcases hm with h | h <;> cases h
        · intro d x y _ hP he'
          change toyB3Edge x y at he'
          rcases hP with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩
          · cases y with
            | pok0W => exact Or.inl ⟨0, Nat.zero_lt_one, Or.inr ⟨rfl, rfl⟩⟩
            | s0W | s0B | pok1W | pok1B | pok0B | hubW | hubB | mateW | mateB =>
              exact False.elim he'
          · cases y with
            | hubW => exact Or.inr (Or.inl hHubPair)
            | s0W | s0B | pok1W | pok1B | pok0W | pok0B | hubB | mateW | mateB =>
              exact False.elim he'
      | s0W | s0B | pok1B | pok0W | pok0B | hubW | hubB | mateW | mateB =>
        exact False.elim he)
  have hW1 : cardP toyB3Finite (fun v => toyB3SymGraph.isMateW v ∧
      toyB3SymGraph.Reach toyB3SymGraph.s0 v) = 1 := by
    apply cardP_singleton toyB3Finite .mateW
    intro v
    rw [toyB3Reach_iff]
    cases v <;> simp [toyB3SymGraph, toyB3ReachablePred]
  have hB1 : cardP toyB3Finite (fun v => toyB3SymGraph.isMateB v ∧
      toyB3SymGraph.Reach toyB3SymGraph.s0 v) = 1 := by
    apply cardP_singleton toyB3Finite .mateB
    intro v
    rw [toyB3Reach_iff]
    cases v <;> simp [toyB3SymGraph, toyB3ReachablePred]
  exact ⟨hUnp1, hUnp0, hMS.1, hMS.2.1, hMS.2.2.1, hMS.2.2.2.1.trans hW1, hMS.2.2.2.2.trans hB1⟩

end NonVacuityWitness

end FideCutset

end Checkmate
