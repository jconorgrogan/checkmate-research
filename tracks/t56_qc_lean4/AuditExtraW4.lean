import Checkmate

open Checkmate
open Checkmate.CageExitCutset
open Checkmate.FideEpochVacuity

namespace AuditW4

/-! ### 1. Kernel Proof of Vacuity of `SymGameGraph.cage_exit_cutset_imp_mateSystem` -/

/-- Exact hypotheses of `SymGameGraph.cage_exit_cutset_imp_mateSystem` (`CageExitCutset.lean:617-628`)
    unconditionally imply `False`! Zero graphs/cages satisfy them. -/
theorem cage_exit_cutset_imp_mateSystem_is_vacuous
    {V : Type} (G : SymGameGraph V)
    (_F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    [DecidablePred G.isMateW]
    [DecidablePred G.isMateB]
    (C Z : V → Prop)
    (hs0 : C G.s0)
    (hNoMate : ∀ v, C v → ¬ G.isMate v)
    (_hZ_closed : ∀ {u v}, Z u → G.Edge u v → Z v)
    (_hZ_vampFree : ∀ v, Z v → G.isMate v → G.Reach G.s0 v → G.Paired v)
    (_hExit : ∀ {u v}, G.Reach G.s0 u → C u → G.Edge u v → ¬ C v → G.Paired v ∨ Z v)
    (hAllMate : ∀ v : V, G.isMate v) :
    False :=
  hNoMate G.s0 hs0 (hAllMate G.s0)

/-! ### 2. Kernel Proof that `SplitMateSystem.admitsNoCastleHistory_J` + Soundness Already Forces `SA-19` -/

/-- Under the docstring semantics (`admitsNoCastleHistory x = true` means `x` admits at least one
    legal no-castling history from `s0`, which necessarily implies `base.reachable x = true`),
    the structure axiom `SplitMateSystem.admitsNoCastleHistory_J` ALREADY FORCES
    `S.sys0.UniversalPairing` (i.e. `SA-19`) and `S.sys0.W = S.sys0.B`! -/
theorem splitMateSystem_J_forces_SA19 {α : Type} (S : SplitMateSystem α)
    (hSound : ∀ x, S.admitsNoCastleHistory x = true → S.base.reachable x = true) :
    S.sys0.UniversalPairing ∧ S.sys0.W = S.sys0.B := by
  have hUP : S.sys0.UniversalPairing := by
    intro x hx
    dsimp only [SplitMateSystem.sys0] at hx ⊢
    have hnc : S.admitsNoCastleHistory x = true := by
      cases h1 : S.base.reachable x <;> cases h2 : S.admitsNoCastleHistory x <;> simp_all
    have hncJ : S.admitsNoCastleHistory (S.base.J x) = true := by
      rw [S.admitsNoCastleHistory_J x]; exact hnc
    have hrJ : S.base.reachable (S.base.J x) = true := hSound (S.base.J x) hncJ
    simp [hrJ, hncJ]
  exact ⟨hUP, S.sys0.universalPairing_imp_colorEquality hUP⟩

/-! ### 3. Concrete 4-State Counterexample: Without `admitsNoCastleHistory_J`, `U_decompose` Fails -/

inductive SplitCex where
  | xW | xB | yW | yB
  deriving DecidableEq, Repr

def splitCexFinite : FiniteType SplitCex where
  elems := [.xW, .xB, .yW, .yB]
  nodup := by decide
  complete := fun s => by cases s <;> decide

def splitCexBase : MateSystem SplitCex where
  finite := splitCexFinite
  winner := fun | .xW | .yW => .white | .xB | .yB => .black
  J := fun | .xW => .xB | .xB => .xW | .yW => .yB | .yB => .yW
  J_invol := fun s => by cases s <;> rfl
  J_winner := fun s => by cases s <;> rfl
  reachable := fun _ => true

def splitCexNoCastle : SplitCex → Bool
  | .xW | .yB => true
  | .xB | .yW => false

def splitCexSys0 : MateSystem SplitCex :=
  { splitCexBase with reachable := fun x => splitCexBase.reachable x && splitCexNoCastle x }

def splitCexSysCast : MateSystem SplitCex :=
  { splitCexBase with reachable := fun x => splitCexBase.reachable x && !splitCexNoCastle x }

/-- Even when `W = B` AND `W_0 = B_0` AND `admitsNoCastleHistory → base.reachable` all hold,
    dropping `admitsNoCastleHistory_J` breaks `base.U = sys0.U + sysCast.U` (`0 ≠ 1 + 1`)! -/
theorem splitMateSystem_U_decompose_fails_without_J :
    splitCexBase.W = splitCexBase.B ∧
    splitCexSys0.W = splitCexSys0.B ∧
    splitCexBase.U = 0 ∧
    splitCexSys0.U = 1 ∧
    splitCexSysCast.U = 1 ∧
    splitCexBase.U ≠ splitCexSys0.U + splitCexSysCast.U := by
  decide

/-! ### 4. Concrete Non-Vacuity Instantiation of `cage_exit_cutset_implies_wb_eq` and `cage_exit_cutset_noCastle_sink` -/

def toyFinite : FiniteType ToyNode where
  elems := [.s0W, .s0B, .pW, .pB, .mW, .mB]
  nodup := by decide
  complete := fun v => by cases v <;> decide

private def toyReachBool : ToyNode → Bool
  | .s0B => false
  | _ => true

private theorem toyReach_iff (v : ToyNode) :
    toySymGraph.Reach .s0W v ↔ toyReachBool v = true := by
  constructor
  · rintro ⟨w⟩
    have hAux : ∀ {a b : ToyNode}, toySymGraph.Walk a b → a ≠ .s0B → b ≠ .s0B := by
      intro a b w'
      induction w' with
      | nil _ => exact id
      | @cons u v _ h _ ih =>
        intro _
        apply ih
        cases u <;> cases v <;> first | exact False.elim h | decide
    have hne : v ≠ .s0B := hAux w (by decide)
    cases v <;> simp [toyReachBool] at hne ⊢
  · intro hv
    cases v with
    | s0W => exact toySymGraph.reach_refl .s0W
    | s0B => simp [toyReachBool] at hv
    | pW => exact toySymGraph.reach_step (u := .s0W) (v := .pW) trivial
    | pB =>
      exact ⟨SymGameGraph.Walk.cons (u := ToyNode.s0W) (v := ToyNode.pW) trivial
              (SymGameGraph.Walk.cons (u := ToyNode.pW) (v := ToyNode.pB) trivial
                (SymGameGraph.Walk.nil ToyNode.pB))⟩
    | mW =>
      exact ⟨SymGameGraph.Walk.cons (u := ToyNode.s0W) (v := ToyNode.pW) trivial
              (SymGameGraph.Walk.cons (u := ToyNode.pW) (v := ToyNode.mW) trivial
                (SymGameGraph.Walk.nil ToyNode.mW))⟩
    | mB =>
      exact ⟨SymGameGraph.Walk.cons (u := ToyNode.s0W) (v := ToyNode.pW) trivial
              (SymGameGraph.Walk.cons (u := ToyNode.pW) (v := ToyNode.pB) trivial
                (SymGameGraph.Walk.cons (u := ToyNode.pB) (v := ToyNode.mB) trivial
                  (SymGameGraph.Walk.nil ToyNode.mB)))⟩

instance : DecidablePred (toySymGraph.Reach toySymGraph.s0) :=
  fun v => decidable_of_iff (toyReachBool v = true) (toyReach_iff v).symm

instance : DecidablePred toySymGraph.isMateW :=
  fun v => inferInstanceAs (Decidable (v = .mW))

instance : DecidablePred toySymGraph.isMateB :=
  fun v => inferInstanceAs (Decidable (v = .mB))

theorem check_cage_exit_cutset_noCastle_sink_inhabited :
    cardP toyFinite (fun v => toySymGraph.isMateW v ∧ toySymGraph.Reach toySymGraph.s0 v) =
    cardP toyFinite (fun v => toySymGraph.isMateB v ∧ toySymGraph.Reach toySymGraph.s0 v) := by
  have hpW : toySymGraph.Paired .pW :=
    ⟨toySymGraph.reach_step (u := ToyNode.s0W) (v := ToyNode.pW) trivial,
     ⟨SymGameGraph.Walk.cons (u := ToyNode.s0B) (v := ToyNode.pB) trivial
       (SymGameGraph.Walk.cons (u := ToyNode.pB) (v := ToyNode.pW) trivial
         (SymGameGraph.Walk.nil ToyNode.pW))⟩⟩
  have h := toySymGraph.cage_exit_cutset_noCastle_sink toyFinite
    (fun v => v = .s0W) (fun _ => False) (fun _ _ => False)
    rfl
    (fun v hv hm => by subst hv; cases hm with | inl h => cases h | inr h => cases h)
    (fun _ _ _ hF => hF)
    (fun hF _ => False.elim hF)
    (fun hF _ => False.elim hF)
    (fun m hm ⟨w, _⟩ => by
      rcases Classical.em (toySymGraph.Reach .s0B m) with htau | hntau
      · exact ⟨⟨w⟩, htau⟩
      · exact False.elim (toy_cage_cutset_nonvacuity.2.1 m hm ⟨⟨w⟩, hntau⟩))
    (fun {u v} _ hu he _ => by
      subst hu
      cases v with
      | pW => exact Or.inl hpW
      | s0W | s0B | pB | mW | mB => exact False.elim he)
    (fun _ => ()) (fun _ => rfl)
  exact h.2.2.1

/-! ### 5. Verify `ply150MateWalk.length = 151` and `lastResetPly = 1` -/

theorem ply150Tail_length (side : Color) (k n : Nat) :
    (ply150Tail side k n).length = n := by
  induction n generalizing k with
  | zero => rfl
  | succ n ih =>
    unfold ply150Tail
    have hcast : ∀ {a b : Nat} (h : a = b) (w : ply150SymGraph.toEpochGraph.Walk ⟨side, k + 1⟩ ⟨side, a⟩),
        (h ▸ w).length = w.length := by
      intro a b h w; cases h; rfl
    rw [hcast]
    change (ply150Tail side (k + 1) n).length + 1 = n + 1
    rw [ih (k + 1)]

theorem ply150MateWalk_len_and_lastReset :
    ply150MateWalk.length = 151 ∧ ply150MateWalk.lastResetPly = 1 := by
  have hlen : ply150MateWalk.length = 151 := by
    unfold ply150MateWalk EpochGraph.Walk.length
    rw [ply150Tail_length]
  have hsum := ply150MateWalk.lastResetPly_add_endClock_zero
  have hend : ply150MateWalk.endClock 0 = 150 := demo_ply150_tau_symmetry_witness.2.1
  exact ⟨hlen, by omega⟩

end AuditW4

/-! ### 6. Axiom check on ALL 47 remaining public helper theorems in Wave 4 -/

#print axioms Checkmate.CageExitCutset.cardP_congr
#print axioms Checkmate.CageExitCutset.cardP_involution
#print axioms Checkmate.CageExitCutset.SymGameGraph.tau_edge_iff
#print axioms Checkmate.CageExitCutset.SymGameGraph.tau_mateB
#print axioms Checkmate.CageExitCutset.SymGameGraph.tau_mate
#print axioms Checkmate.CageExitCutset.SymGameGraph.Walk.noCastle_append
#print axioms Checkmate.CageExitCutset.SymGameGraph.Walk.start_mem_vertices
#print axioms Checkmate.CageExitCutset.SymGameGraph.Walk.end_mem_vertices
#print axioms Checkmate.CageExitCutset.SymGameGraph.reach_refl
#print axioms Checkmate.CageExitCutset.SymGameGraph.reach_step
#print axioms Checkmate.CageExitCutset.SymGameGraph.reach_trans
#print axioms Checkmate.CageExitCutset.SymGameGraph.reach_snoc
#print axioms Checkmate.CageExitCutset.SymGameGraph.reach_tau
#print axioms Checkmate.CageExitCutset.SymGameGraph.reach_tau_iff
#print axioms Checkmate.CageExitCutset.SymGameGraph.reach_tau_s0_iff
#print axioms Checkmate.CageExitCutset.SymGameGraph.walk_mem_reach_split
#print axioms Checkmate.CageExitCutset.SymGameGraph.paired_iff_tau_reach
#print axioms Checkmate.CageExitCutset.SymGameGraph.unpaired_iff_not_tau_reach
#print axioms Checkmate.CageExitCutset.SymGameGraph.paired_disjoint_unpaired
#print axioms Checkmate.CageExitCutset.SymGameGraph.paired_step
#print axioms Checkmate.CageExitCutset.SymGameGraph.paired_reach_closed
#print axioms Checkmate.CageExitCutset.SymGameGraph.paired_tau_iff
#print axioms Checkmate.CageExitCutset.SymGameGraph.forward_closed_reach
#print axioms Checkmate.CageExitCutset.SymGameGraph.walk_noCastle_of_inside
#print axioms Checkmate.CageExitCutset.SymGameGraph.walk_noCastle_of_forward_sink
#print axioms Checkmate.CageExitCutset.SymGameGraph.shadowReach_iff_tau_rho

#print axioms Checkmate.FideEpochVacuity.PointwiseLe.refl
#print axioms Checkmate.FideEpochVacuity.PointwiseLe.trans
#print axioms Checkmate.FideEpochVacuity.EpochGraph.Walk.epochLengths_ne_nil
#print axioms Checkmate.FideEpochVacuity.EpochGraph.Walk.append_length
#print axioms Checkmate.FideEpochVacuity.EpochGraph.Walk.vertices_append_suffix
#print axioms Checkmate.FideEpochVacuity.EpochGraph.Walk.nodup_append_right
#print axioms Checkmate.FideEpochVacuity.EpochGraph.Walk.lastResetPly_add_endClock
#print axioms Checkmate.FideEpochVacuity.EpochGraph.Walk.clockBound_iff_epochClockOkFrom
#print axioms Checkmate.FideEpochVacuity.EpochGraph.Walk.rank_le_along
#print axioms Checkmate.FideEpochVacuity.EpochGraph.Walk.rank_lt_of_hasReset
#print axioms Checkmate.FideEpochVacuity.EpochGraph.Walk.count_le_one_of_nodup
#print axioms Checkmate.FideEpochVacuity.SymEpochGraph.mapTau_length
#print axioms Checkmate.FideEpochVacuity.SymEpochGraph.mapTau_vertices
#print axioms Checkmate.FideEpochVacuity.SymEpochGraph.stepClock_tauE
#print axioms Checkmate.FideEpochVacuity.SymEpochGraph.mapTau_nonFinalClocks
#print axioms Checkmate.FideEpochVacuity.SymEpochGraph.mapTau_endClock
#print axioms Checkmate.FideEpochVacuity.SymEpochGraph.mapTau_resetIndicesFrom
#print axioms Checkmate.FideEpochVacuity.SymEpochGraph.mapTau_lastResetPlyFrom
#print axioms Checkmate.FideEpochVacuity.SymEpochGraph.mapTau_lastResetPly
#print axioms Checkmate.FideEpochVacuity.ply150Tail_endClock
#print axioms Checkmate.FideEpochVacuity.ply150Tail_epochLengths

/-! ### 7. `#check` headline Wave-4 theorem signatures -/
#check @Checkmate.CageExitCutset.SymGameGraph.cage_exit_cutset_implies_wb_eq
#check @Checkmate.CageExitCutset.SymGameGraph.cage_exit_cutset_noCastle_sink
#check @Checkmate.CageExitCutset.SymGameGraph.cage_exit_cutset_imp_mateSystem
#check @Checkmate.CageExitCutset.terminal_crZero_not_sufficient_without_noCastlingUsed
#check @Checkmate.CageExitCutset.chess960_rknnbbqr_P1_unpaired
#check @Checkmate.CageExitCutset.SymGameGraph.k4_shadow_collapse
#check @Checkmate.CageExitCutset.SplitMateSystem.vampire_conservation_and_mod2
#check @Checkmate.FideEpochVacuity.EpochGraph.Walk.simple_path_compression
#check @Checkmate.FideEpochVacuity.EpochGraph.fide_kfold_vacuity
#check @Checkmate.FideEpochVacuity.chessRules_fide_kfold_vacuity
#check @Checkmate.FideEpochVacuity.SymEpochGraph.post_reset_150_tau_symmetry
#check @Checkmate.FideEpochVacuity.chessPsi_m8_lemma31
