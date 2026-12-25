/-
  Checkmate/TreeCert.lean

  Formalization of verified finite continuation-tree certificates and their
  Meta-Soundness Theorems under full ordinary FIDE rules (75-move rule with
  mate precedence on ply 150, 5-fold repetition ban, dead-position exclusion).

  Every tree node specifies `(placement, turn, reserved, ep, starterNeeded, minClock)`:
  - Leaf `joined altMoves`: explicit opposite-starter prefix reaching matching
    `(placement, turn, ep)` with `reserved ≤ t.rights` and `altClock ≤ minClock`.
  - Leaf `captureExit`: node belongs to an external `CaptureExit` class.
  - Leaf `alreadyPaired`: node belongs to an external `AlreadyPaired` class.
  - Internal `branch children`: node is not already checkmate, and every legal
    reply compatible with the declared future castling rights `reserved` is
    covered by a valid child subtree.

  Includes:
  1. `certTree_sound`: Full FIDE Meta-Soundness Theorem for any finite tree.
  2. `root_family_sound`: Root-level coverage across all castling-rights subsets
     (formalizing `Mirror-Proof.md` lines 27-47).
  3. `certTree_exactRights_sound`: Refined exact-terminal-rights soundness
     (formalizing `Knight-Defense.md` lines 76-78).
  4. `ToyChess`: Concrete non-vacuity witness showing `ChessRules` and `ValidTree`
     are inhabited and sound on an actual finite game graph.

  Exact correspondence:
  - guide/04-Open.md (lines 7, 34)
  - proofs/Mirror-Proof.md (lines 27-47)
  - proofs/Knight-Defense.md (lines 76-78)
-/

import Checkmate.Splicing

namespace Checkmate

namespace ChessRules

variable (R : ChessRules)

/-- Node specification in a finite continuation-tree certificate. -/
structure NodeKey where
  placement : R.Placement
  turn : Color
  reserved : Rights
  ep : Option R.EP
  starterNeeded : Color
  minClock : Nat

/-- Finite continuation-tree certificate syntax. -/
inductive CertTree where
  | joined (altMoves : List R.Move)
  | captureExit
  | alreadyPaired
  | branch (children : List (R.Move × CertTree))

/-- Move `m` is compatible with declared exact future used rights `reserved`:
    it only uses rights in `reserved`, and does not destroy any other right in `reserved`. -/
def MoveCompatWithReserved (reserved : Rights) (m : R.Move) : Prop :=
  R.usedRights m ≤ reserved ∧ reserved ≤ Rights.union (R.usedRights m) (R.keepMask m)

/-- Child node key after playing a move `m` from `s` to `s'`. -/
def NodeKey.step {R : ChessRules} (key : R.NodeKey) (m : R.Move) (s' : R.State) : R.NodeKey where
  placement := s'.placement
  turn := s'.turn
  reserved := Rights.inter key.reserved (R.keepMask m)
  ep := s'.ep
  starterNeeded := key.starterNeeded
  minClock := R.stepClock m key.minClock

/-- Helper: associativity of `Walk.append` preserving `ClockBound` and `endClock`. -/
theorem append_assoc_clockBound {M₁ M₂ : Nat} {s₀ s₁ s₂ s₃ : R.State}
    (w₁ : R.Walk s₀ s₁) (w₂ : R.Walk s₁ s₂) (w₃ : R.Walk s₂ s₃) :
    ∀ c₀ : Nat,
      Walk.ClockBound M₁ M₂ c₀ (w₁.append (w₂.append w₃)) ↔
      Walk.ClockBound M₁ M₂ c₀ ((w₁.append w₂).append w₃) := by
  induction w₁ with
  | nil _ => intro _; exact Iff.rfl
  | cons m _ rest ih =>
    intro c₀
    simp only [Walk.append, Walk.ClockBound]
    exact and_congr_right (fun _ => ih w₂ (R.stepClock m c₀))

theorem Walk.castStart_endClock {R : ChessRules} {s₁ s₁' s₂ : R.State}
    (h : s₁ = s₁') (c₀ : Nat) (w : R.Walk s₁ s₂) :
    (w.castStart h).endClock c₀ = w.endClock c₀ := by
  cases h; rfl

/-- Inductive validity judgment for a finite continuation tree `CertTree`.
    Defined structurally on `CertTree` (guaranteed finite!). -/
def ValidTree
    (captureExitCls : R.State → Prop)
    (alreadyPairedCls : R.State → Prop)
    (key : R.NodeKey) : R.CertTree → Prop
  | CertTree.joined altMoves =>
      ∃ (t : R.State) (altPrefix : R.Walk (R.startFor key.starterNeeded) t),
        altPrefix.moves = altMoves ∧
        Walk.ClockBound 149 149 0 altPrefix ∧
        t.placement = key.placement ∧
        t.turn = key.turn ∧
        key.reserved ≤ t.rights ∧
        t.ep = key.ep ∧
        altPrefix.endClock 0 ≤ key.minClock
  | CertTree.captureExit =>
      ∀ s : R.State,
        s.placement = key.placement →
        s.turn = key.turn →
        key.reserved ≤ s.rights →
        s.ep = key.ep →
        captureExitCls s
  | CertTree.alreadyPaired =>
      ∀ s : R.State,
        s.placement = key.placement →
        s.turn = key.turn →
        key.reserved ≤ s.rights →
        s.ep = key.ep →
        alreadyPairedCls s
  | CertTree.branch children =>
      (∀ s : R.State,
        s.placement = key.placement →
        s.turn = key.turn →
        s.ep = key.ep →
        ¬ R.isMate s) ∧
      (∀ (s s' : R.State) (m : R.Move),
        s.placement = key.placement →
        s.turn = key.turn →
        key.reserved ≤ s.rights →
        s.ep = key.ep →
        R.LegalStep s m s' →
        R.MoveCompatWithReserved key.reserved m →
        ∃ (p : { e : R.Move × R.CertTree // e ∈ children }),
          p.1.1 = m ∧ ValidTree captureExitCls alreadyPairedCls (key.step m s') p.1.2)
termination_by t => sizeOf t
decreasing_by
  have hlt1 : sizeOf p.1.2 < sizeOf p.1 := by
    cases p.1; simp +arith
  have hlt2 : sizeOf p.1 < sizeOf children := List.sizeOf_lt_of_mem p.2
  simp +arith
  omega

/-- Key algebraic invariant for branching on any move (castling OR non-castling):
    if `reserved = (cons m h rest).usedRights`, then `m` is compatible with `reserved`
    and `reserved ∩ keepMask m = rest.usedRights`. -/
theorem step_reserved_invariant {s s₁ s_end : R.State}
    {m : R.Move} (hstep : R.LegalStep s m s₁) (rest : R.Walk s₁ s_end) :
    let res := (Walk.cons m hstep rest).usedRights
    R.MoveCompatWithReserved res m ∧
    Rights.inter res (R.keepMask m) = rest.usedRights := by
  intro res
  have hrest_le_keep : rest.usedRights ≤ R.keepMask m := by
    have ⟨h1, _⟩ := rest.walk_rights
    have ⟨_, h2⟩ := R.step_rights hstep
    rw [h2] at h1
    exact Rights.sub_trans h1 (Rights.inter_sub_right _ _)
  constructor
  · constructor
    · exact Rights.sub_union_left (R.usedRights m) rest.usedRights
    · exact Rights.union_sub
        (Rights.sub_union_left (R.usedRights m) (R.keepMask m))
        (Rights.sub_trans hrest_le_keep (Rights.sub_union_right (R.usedRights m) (R.keepMask m)))
  · dsimp only [res, Walk.usedRights]
    rw [Rights.inter_union_distrib_right, R.used_cleared m, Rights.union_empty_left]
    exact Rights.inter_eq_left_of_sub hrest_le_keep

/-- **Meta-Soundness Theorem for Verified Finite Continuation Trees (`Checkmate/TreeCert.lean`):**
    If a finite `CertTree` is valid for root `key` (with `key.starterNeeded = starter.flip`),
    then for EVERY FIDE-clock-valid game from `startFor starter` passing through a state `s`
    matching `(key.placement, key.turn, key.ep)` with quiet clock `≥ key.minClock`,
    and continuing via `suf` (with exact future used rights `suf.usedRights = key.reserved`)
    to a checkmate `s_end`:
    EITHER the continuation enters a certified `CaptureExit` or `AlreadyPaired` state,
    OR the reflected mating placement `J(s_end.placement)` is reachable by an ordinary
    FIDE-legal game starting from `startFor starter`! -/
theorem certTree_sound
    {captureExitCls alreadyPairedCls : R.State → Prop}
    {starter : Color}
    (tree : R.CertTree) :
    ∀ {key : R.NodeKey},
      key.starterNeeded = starter.flip →
      R.ValidTree captureExitCls alreadyPairedCls key tree →
      ∀ {s s_end : R.State}
        (origPrefix : R.Walk (R.startFor starter) s)
        (suf : R.Walk s s_end),
        Walk.ClockBound 149 150 0 (origPrefix.append suf) →
        R.isMate s_end →
        s.placement = key.placement →
        s.turn = key.turn →
        s.ep = key.ep →
        suf.usedRights = key.reserved →
        key.minClock ≤ origPrefix.endClock 0 →
        (∃ u ∈ suf.states, captureExitCls u ∨ alreadyPairedCls u) ∨
        R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) := by
  match tree with
  | CertTree.joined altMoves =>
    intro key hst hval s s_end origPrefix suf horig hmate hp ht hep hres hclk
    unfold ValidTree at hval
    rcases hval with ⟨t, altPrefix, _, haltCb, htp, htt, htr, htep, haltClk⟩
    right
    have hstartEq : R.startFor key.starterNeeded = R.startFor starter.flip := by rw [hst]
    let haltPrefix' : R.Walk (R.startFor starter.flip) t :=
      altPrefix.castStart hstartEq
    have haltCb' : Walk.ClockBound 149 149 0 haltPrefix' :=
      (Walk.castStart_clockBound hstartEq altPrefix).mpr haltCb
    have haltClk' : haltPrefix'.endClock 0 ≤ origPrefix.endClock 0 := by
      rw [Walk.castStart_endClock hstartEq 0 altPrefix]
      exact Nat.le_trans haltClk hclk
    exact R.fide_splicing_with_loop_erasure
      horig hmate haltPrefix' haltCb'
      (htp.trans hp.symm)
      (htt.trans ht.symm)
      (hres.symm ▸ htr)
      (Walk.epCompat_of_eq suf (htep.trans hep.symm))
      (Or.inl haltClk')
  | CertTree.captureExit =>
    intro key _ hval s s_end _ suf _ _ hp ht hep hres _
    unfold ValidTree at hval
    have hle : key.reserved ≤ s.rights := hres ▸ suf.walk_rights.1
    exact Or.inl ⟨s, suf.states_head_mem, Or.inl (hval s hp ht hle hep)⟩
  | CertTree.alreadyPaired =>
    intro key _ hval s s_end _ suf _ _ hp ht hep hres _
    unfold ValidTree at hval
    have hle : key.reserved ≤ s.rights := hres ▸ suf.walk_rights.1
    exact Or.inl ⟨s, suf.states_head_mem, Or.inr (hval s hp ht hle hep)⟩
  | CertTree.branch children =>
    intro key hst hval s s_end origPrefix suf horig hmate hp ht hep hres hclk
    unfold ValidTree at hval
    rcases hval with ⟨hnoMate, hcover⟩
    cases suf with
    | nil _ =>
      exact absurd hmate (hnoMate s hp ht hep)
    | cons m hstep rest =>
      rename_i s₁
      have hres_le : key.reserved ≤ s.rights := hres ▸ (Walk.cons m hstep rest).walk_rights.1
      have ⟨hcompat, hinter_eq⟩ := R.step_reserved_invariant hstep rest
      rw [hres] at hcompat hinter_eq
      rcases hcover s s₁ m hp ht hres_le hep hstep hcompat with ⟨⟨⟨m', child⟩, hmem⟩, hmEq, hchildVal⟩
      -- Extend `origPrefix` by one step `m` to `s₁`
      let stepWalk : R.Walk s s₁ := Walk.cons m hstep (Walk.nil s₁)
      let origPrefix' : R.Walk (R.startFor starter) s₁ := origPrefix.append stepWalk
      have horig' : Walk.ClockBound 149 150 0 (origPrefix'.append rest) :=
        (R.append_assoc_clockBound origPrefix stepWalk rest 0).mp horig
      have hclk' : (key.step m s₁).minClock ≤ origPrefix'.endClock 0 := by
        dsimp only [NodeKey.step, origPrefix', stepWalk]
        rw [Walk.append_endClock]
        exact R.stepClock_mono hclk
      have ih := certTree_sound child (key := key.step m s₁) hst hchildVal origPrefix' rest horig' hmate
        rfl rfl rfl hinter_eq.symm hclk'
      rcases ih with ⟨u, hu_mem, hu_cls⟩ | htwin
      · exact Or.inl ⟨u, List.mem_cons_of_mem s hu_mem, hu_cls⟩
      · exact Or.inr htwin
termination_by sizeOf tree
decreasing_by
  have hlt1 : sizeOf child < sizeOf (m', child) := by simp +arith
  have hlt2 : sizeOf (m', child) < sizeOf children := List.sizeOf_lt_of_mem hmem
  simp +arith
  omega

/-- **Unrestricted Root-Family Soundness (`proofs/Mirror-Proof.md` lines 27-47):**
    If for a root arrangement `(p, turn, ep)` and every subset `res ≤ possibleRights`
    there is a valid finite continuation tree (at `minClock = 0`, with no `CaptureExit`
    or `AlreadyPaired` escapes), then EVERY ordinary FIDE mating game from `startFor starter`
    passing through any state matching `(p, turn, ep)` with `s.rights ≤ possibleRights`
    has a FIDE-legal twin mate reaching `J(s_end.placement)`! -/
theorem root_family_sound
    {starter : Color}
    (p : R.Placement) (turn : Color) (ep : Option R.EP) (possibleRights : Rights)
    (hfamily : ∀ res : Rights, res ≤ possibleRights →
      ∃ tree : R.CertTree,
        R.ValidTree (fun _ => False) (fun _ => False)
          ⟨p, turn, res, ep, starter.flip, 0⟩ tree)
    {s s_end : R.State}
    (origPrefix : R.Walk (R.startFor starter) s)
    (suf : R.Walk s s_end)
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hmate : R.isMate s_end)
    (hp : s.placement = p) (ht : s.turn = turn) (hep : s.ep = ep)
    (hr_poss : s.rights ≤ possibleRights) :
    R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) := by
  have hres_le : suf.usedRights ≤ possibleRights :=
    Rights.sub_trans suf.walk_rights.1 hr_poss
  rcases hfamily suf.usedRights hres_le with ⟨tree, hval⟩
  rcases R.certTree_sound tree rfl hval origPrefix suf horig hmate hp ht hep rfl (Nat.zero_le _) with
    ⟨_, _, hFalse | hFalse⟩ | htwin
  · exact False.elim hFalse
  · exact False.elim hFalse
  · exact htwin

/-!
### Refined Exact-Terminal-Rights Continuation-Tree Soundness (`Knight-Defense.md` line 76)

When the reserved rights parameter `reserved` tracks `suf.usedRights ∪ s_end.rights`
(the union of rights eventually castled AND rights still present at mate), and each
`joined` leaf supplies an alternative prefix ending with EXACT rights `t.rights = reserved`,
the resulting FIDE twin matches the EXACT reflected full mating state `R.mirrorState s_end`!
-/

def ValidExactTree
    (captureExitCls : R.State → Prop)
    (alreadyPairedCls : R.State → Prop)
    (key : R.NodeKey) : R.CertTree → Prop
  | CertTree.joined altMoves =>
      ∃ (t : R.State) (altPrefix : R.Walk (R.startFor key.starterNeeded) t),
        altPrefix.moves = altMoves ∧
        Walk.ClockBound 149 149 0 altPrefix ∧
        t.placement = key.placement ∧
        t.turn = key.turn ∧
        t.rights = key.reserved ∧
        t.ep = key.ep ∧
        altPrefix.endClock 0 ≤ key.minClock
  | CertTree.captureExit =>
      ∀ s : R.State,
        s.placement = key.placement →
        s.turn = key.turn →
        key.reserved ≤ s.rights →
        s.ep = key.ep →
        captureExitCls s
  | CertTree.alreadyPaired =>
      ∀ s : R.State,
        s.placement = key.placement →
        s.turn = key.turn →
        key.reserved ≤ s.rights →
        s.ep = key.ep →
        alreadyPairedCls s
  | CertTree.branch children =>
      (∀ s : R.State,
        s.placement = key.placement →
        s.turn = key.turn →
        s.ep = key.ep →
        ¬ R.isMate s) ∧
      (∀ (s s' : R.State) (m : R.Move),
        s.placement = key.placement →
        s.turn = key.turn →
        key.reserved ≤ s.rights →
        s.ep = key.ep →
        R.LegalStep s m s' →
        R.MoveCompatWithReserved key.reserved m →
        ∃ (p : { e : R.Move × R.CertTree // e ∈ children }),
          p.1.1 = m ∧ ValidExactTree captureExitCls alreadyPairedCls (key.step m s') p.1.2)
termination_by t => sizeOf t
decreasing_by
  have hlt1 : sizeOf p.1.2 < sizeOf p.1 := by
    cases p.1; simp +arith
  have hlt2 : sizeOf p.1 < sizeOf children := List.sizeOf_lt_of_mem p.2
  simp +arith
  omega

/-- Exact-rights invariant across any legal step `m`:
    reserving `suf.usedRights ∪ s_end.rights` updates cleanly under `∩ keepMask m`. -/
theorem step_exact_reserved_invariant {s s₁ s_end : R.State}
    {m : R.Move} (hstep : R.LegalStep s m s₁) (rest : R.Walk s₁ s_end) :
    let res := Rights.union (Walk.cons m hstep rest).usedRights s_end.rights
    res ≤ s.rights ∧
    R.MoveCompatWithReserved res m ∧
    Rights.inter res (R.keepMask m) = Rights.union rest.usedRights s_end.rights := by
  intro res
  have ⟨h1_used, h1_end⟩ := (Walk.cons m hstep rest).walk_rights
  have ⟨hrest_used, hrest_end⟩ := rest.walk_rights
  have ⟨hm_used, hs1_r⟩ := R.step_rights hstep
  have hsend_le_s : s_end.rights ≤ s.rights := by
    rw [h1_end]; exact Rights.inter_sub_left _ _
  have hsend_le_keep : s_end.rights ≤ R.keepMask m := by
    rw [hrest_end, hs1_r]
    exact Rights.sub_trans (Rights.inter_sub_left _ _) (Rights.inter_sub_right _ _)
  have hrest_le_keep : rest.usedRights ≤ R.keepMask m := by
    rw [hs1_r] at hrest_used
    exact Rights.sub_trans hrest_used (Rights.inter_sub_right _ _)
  refine ⟨Rights.union_sub h1_used hsend_le_s, ?_, ?_⟩
  · constructor
    · exact Rights.sub_trans (Rights.sub_union_left _ _) (Rights.sub_union_left _ _)
    · apply Rights.union_sub
      · apply Rights.union_sub
        · exact Rights.sub_union_left _ _
        · exact Rights.sub_trans hrest_le_keep (Rights.sub_union_right _ _)
      · exact Rights.sub_trans hsend_le_keep (Rights.sub_union_right _ _)
  · dsimp only [res, Walk.usedRights]
    rw [Rights.inter_union_distrib_right, Rights.inter_union_distrib_right,
        R.used_cleared m, Rights.union_empty_left,
        Rights.inter_eq_left_of_sub hrest_le_keep,
        Rights.inter_eq_left_of_sub hsend_le_keep]

/-- **Exact-Terminal-Rights Meta-Soundness Theorem (`Knight-Defense.md` lines 76-78):**
    If `ValidExactTree` holds with `key.reserved = suf.usedRights ∪ s_end.rights`,
    then every continuation either enters `CaptureExit`/`AlreadyPaired` or yields a
    FIDE-legal twin ending at the EXACT reflected `FullState` `R.mirrorState s_end`! -/
theorem certTree_exactRights_sound
    {captureExitCls alreadyPairedCls : R.State → Prop}
    {starter : Color}
    (tree : R.CertTree) :
    ∀ {key : R.NodeKey},
      key.starterNeeded = starter.flip →
      R.ValidExactTree captureExitCls alreadyPairedCls key tree →
      ∀ {s s_end : R.State}
        (origPrefix : R.Walk (R.startFor starter) s)
        (suf : R.Walk s s_end),
        Walk.ClockBound 149 150 0 (origPrefix.append suf) →
        R.isMate s_end →
        s.placement = key.placement →
        s.turn = key.turn →
        s.ep = key.ep →
        Rights.union suf.usedRights s_end.rights = key.reserved →
        key.minClock ≤ origPrefix.endClock 0 →
        (∃ u ∈ suf.states, captureExitCls u ∨ alreadyPairedCls u) ∨
        R.FIDEFullMateReachable starter (R.mirrorState s_end) := by
  match tree with
  | CertTree.joined altMoves =>
    intro key hst hval s s_end origPrefix suf horig hmate hp ht hep hres hclk
    unfold ValidExactTree at hval
    rcases hval with ⟨t, altPrefix, _, haltCb, htp, htt, htr, htep, haltClk⟩
    right
    have hstartEq : R.startFor key.starterNeeded = R.startFor starter.flip := by rw [hst]
    let haltPrefix' : R.Walk (R.startFor starter.flip) t :=
      altPrefix.castStart hstartEq
    have haltCb' : Walk.ClockBound 149 149 0 haltPrefix' :=
      (Walk.castStart_clockBound hstartEq altPrefix).mpr haltCb
    have haltClk' : haltPrefix'.endClock 0 ≤ origPrefix.endClock 0 := by
      rw [Walk.castStart_endClock hstartEq 0 altPrefix]
      exact Nat.le_trans haltClk hclk
    exact R.fide_exact_rights_splicing
      horig hmate haltPrefix' haltCb'
      (htp.trans hp.symm)
      (htt.trans ht.symm)
      (htr.trans hres.symm)
      (Walk.epCompat_of_eq suf (htep.trans hep.symm))
      (Or.inl haltClk')
  | CertTree.captureExit =>
    intro key _ hval s s_end _ suf _ _ hp ht hep hres _
    unfold ValidExactTree at hval
    have hle : key.reserved ≤ s.rights := by
      rw [← hres]
      have ⟨hu, he⟩ := suf.walk_rights
      exact Rights.union_sub hu (he ▸ Rights.inter_sub_left _ _)
    exact Or.inl ⟨s, suf.states_head_mem, Or.inl (hval s hp ht hle hep)⟩
  | CertTree.alreadyPaired =>
    intro key _ hval s s_end _ suf _ _ hp ht hep hres _
    unfold ValidExactTree at hval
    have hle : key.reserved ≤ s.rights := by
      rw [← hres]
      have ⟨hu, he⟩ := suf.walk_rights
      exact Rights.union_sub hu (he ▸ Rights.inter_sub_left _ _)
    exact Or.inl ⟨s, suf.states_head_mem, Or.inr (hval s hp ht hle hep)⟩
  | CertTree.branch children =>
    intro key hst hval s s_end origPrefix suf horig hmate hp ht hep hres hclk
    unfold ValidExactTree at hval
    rcases hval with ⟨hnoMate, hcover⟩
    cases suf with
    | nil _ =>
      exact absurd hmate (hnoMate s hp ht hep)
    | cons m hstep rest =>
      rename_i s₁
      have ⟨hres_le, hcompat, hinter_eq⟩ := R.step_exact_reserved_invariant hstep rest
      rw [hres] at hres_le hcompat hinter_eq
      rcases hcover s s₁ m hp ht hres_le hep hstep hcompat with ⟨⟨⟨m', child⟩, hmem⟩, hmEq, hchildVal⟩
      let stepWalk : R.Walk s s₁ := Walk.cons m hstep (Walk.nil s₁)
      let origPrefix' : R.Walk (R.startFor starter) s₁ := origPrefix.append stepWalk
      have horig' : Walk.ClockBound 149 150 0 (origPrefix'.append rest) :=
        (R.append_assoc_clockBound origPrefix stepWalk rest 0).mp horig
      have hclk' : (key.step m s₁).minClock ≤ origPrefix'.endClock 0 := by
        dsimp only [NodeKey.step, origPrefix', stepWalk]
        rw [Walk.append_endClock]
        exact R.stepClock_mono hclk
      have ih := certTree_exactRights_sound child (key := key.step m s₁) hst hchildVal origPrefix' rest horig' hmate
        rfl rfl rfl hinter_eq.symm hclk'
      rcases ih with ⟨u, hu_mem, hu_cls⟩ | htwin
      · exact Or.inl ⟨u, List.mem_cons_of_mem s hu_mem, hu_cls⟩
      · exact Or.inr htwin
termination_by sizeOf tree
decreasing_by
  have hlt1 : sizeOf child < sizeOf (m', child) := by simp +arith
  have hlt2 : sizeOf (m', child) < sizeOf children := List.sizeOf_lt_of_mem hmem
  simp +arith
  omega

end ChessRules

/-!
## Non-Vacuity / Consistency Witness (`ToyRules`)

A minimal concrete finite instance of `ChessRules` proving that all axioms of
`ChessRules` and `ValidTree` are consistent and inhabited, with an end-to-end
verified instantiation of `certTree_sound`.
-/
section NonVacuity

inductive ToyPlacement where
  | start | midW | midB | mateW | mateB
  deriving DecidableEq, Repr

def ToyPlacement.mirror : ToyPlacement → ToyPlacement
  | start => start
  | midW  => midB
  | midB  => midW
  | mateW => mateB
  | mateB => mateW

inductive ToyMove where
  | openW | openB | finishW | finishB
  deriving DecidableEq, Repr

def ToyMove.mirror : ToyMove → ToyMove
  | openW   => openB
  | openB   => openW
  | finishW => finishB
  | finishB => finishW

def ToyLegalStep (s : FullState ToyPlacement Unit) (m : ToyMove) (s' : FullState ToyPlacement Unit) : Prop :=
  match s.placement, s.turn, m with
  | .start, .white, .openW   => s' = { placement := .midW,  turn := .black, rights := s.rights, ep := none }
  | .start, .black, .openB   => s' = { placement := .midB,  turn := .white, rights := s.rights, ep := none }
  | .midW,  .black, .finishW => s' = { placement := .mateW, turn := .white, rights := s.rights, ep := none }
  | .midB,  .white, .finishB => s' = { placement := .mateB, turn := .black, rights := s.rights, ep := none }
  | _, _, _ => False

def toyRules : ChessRules where
  Placement := ToyPlacement
  EP := Unit
  Move := ToyMove
  startWhite := { placement := .start, turn := .white, rights := Rights.all, ep := none }
  startWhite_turn := rfl
  mirrorPlacement := ToyPlacement.mirror
  mirrorEP := id
  mirrorMove := ToyMove.mirror
  mirrorPlacement_invol := fun p => by cases p <;> rfl
  mirrorEP_invol := fun _ => rfl
  mirrorMove_invol := fun m => by cases m <;> rfl
  LegalStep := ToyLegalStep
  isReset := fun _ => true
  isEpCapture := fun _ => false
  usedRights := fun _ => Rights.empty
  keepMask := fun _ => Rights.all
  isMate := fun s => s.placement = .mateW ∨ s.placement = .mateB
  progress := fun s => match s.placement with
    | .start => 0
    | .midW | .midB => 1
    | .mateW | .mateB => 2
  mirror_step := by
    intro s m s' h
    cases s with | mk p t r ep =>
    cases p <;> cases t <;> cases m <;> simp [ToyLegalStep] at h
    all_goals subst h; simp [ToyLegalStep, FullState.mirror, ToyPlacement.mirror, ToyMove.mirror, Color.flip]
  mirror_isReset := fun _ => rfl
  mirror_isMate := fun s => by
    cases s with | mk p _ _ _ =>
    cases p <;> simp [FullState.mirror, ToyPlacement.mirror]
  step_rights := by
    intro s m s' h
    cases s with | mk p t r ep =>
    cases p <;> cases t <;> cases m <;> simp [ToyLegalStep] at h
    all_goals subst h; exact ⟨Rights.empty_sub _, (Rights.inter_all_right _).symm⟩
  used_cleared := fun _ => Rights.inter_empty_left _
  step_transfer := by
    intro s s' t m h hp ht _ _
    cases s with | mk ps ts rs eps =>
    cases t with | mk pt tt rt ept =>
    dsimp at hp ht; subst hp; subst ht
    cases pt <;> cases tt <;> cases m <;> simp [ToyLegalStep] at h
    all_goals subst h; simp [ToyLegalStep, Rights.inter_all_right]
  legal_step_not_mate := by
    intro s m s' h
    cases s with | mk p t r ep =>
    cases p <;> cases t <;> cases m <;> simp [ToyLegalStep] at h ⊢
  mate_transfer := by
    intro s t hm hp _ _
    rw [hp]; exact hm
  progress_nondec := by
    intro s m s' h
    cases s with | mk p t r ep =>
    cases p <;> cases t <;> cases m <;> simp [ToyLegalStep] at h
    all_goals subst h; simp
  progress_reset_lt := by
    intro s m s' h _
    cases s with | mk p t r ep =>
    cases p <;> cases t <;> cases m <;> simp [ToyLegalStep] at h
    all_goals subst h; simp

/-- Non-vacuity check 1: `toyRules` admits an actual White-first `FIDEMateGame` ending at `mateW`. -/
theorem toyRules_inhabited_fide_mate :
    toyRules.FIDEMateReachable Color.white ToyPlacement.mateW := by
  let s1 : toyRules.State := { placement := .midW, turn := .black, rights := Rights.all, ep := none }
  let s2 : toyRules.State := { placement := .mateW, turn := .white, rights := Rights.all, ep := none }
  have h1 : toyRules.LegalStep toyRules.startWhite ToyMove.openW s1 := rfl
  have h2 : toyRules.LegalStep s1 ToyMove.finishW s2 := rfl
  let w : toyRules.Walk (toyRules.startFor Color.white) s2 :=
    ChessRules.Walk.cons ToyMove.openW h1 (ChessRules.Walk.cons ToyMove.finishW h2 (ChessRules.Walk.nil s2))
  refine ⟨s2, ⟨⟨w, Or.inl rfl, ?_, ?_⟩⟩, rfl⟩
  · exact ⟨by decide, by decide, by simp [ChessRules.Walk.ClockBound, toyRules, ChessRules.stepClock]⟩
  · apply ChessRules.Walk.fiveFoldOk_of_nodup
    simp [w, ChessRules.Walk.states, s1, s2, toyRules]

/-- Non-vacuity check 2: Concrete 1-ply `CertTree.branch` + `CertTree.alreadyPaired` tree
    verified via `ValidTree` and `certTree_sound` on `toyRules`. -/
theorem toyRules_certTree_demo :
    ∃ (tree : toyRules.CertTree),
      toyRules.ValidTree (fun _ => False) (fun s => s.placement = ToyPlacement.midW)
        ⟨ToyPlacement.start, Color.white, Rights.empty, none, Color.black, 0⟩ tree := by
  refine ⟨ChessRules.CertTree.branch [(ToyMove.openW, ChessRules.CertTree.alreadyPaired)], ?_⟩
  unfold ChessRules.ValidTree
  constructor
  · intro s hp _ _ hm
    rcases hm with h1 | h2
    · rw [hp] at h1; cases h1
    · rw [hp] at h2; cases h2
  · intro s s' m hp ht _ _ hstep _
    cases s with | mk ps ts rs eps =>
    dsimp at hp ht; subst hp; subst ht
    cases m with
    | openW =>
      dsimp [toyRules, ToyLegalStep] at hstep
      subst hstep
      refine ⟨⟨(ToyMove.openW, ChessRules.CertTree.alreadyPaired), List.mem_cons_self ..⟩, rfl, ?_⟩
      unfold ChessRules.ValidTree
      intro u hup _ _ _
      exact hup
    | openB => cases hstep
    | finishW => cases hstep
    | finishB => cases hstep

/-- End-to-end instantiation of `certTree_sound` on `toyRules`. -/
theorem toyRules_certTree_sound_demo :
    let s1 : toyRules.State := { placement := .midW, turn := .black, rights := Rights.all, ep := none }
    let s2 : toyRules.State := { placement := .mateW, turn := .white, rights := Rights.all, ep := none }
    let w : toyRules.Walk (toyRules.startFor Color.white) s2 :=
      ChessRules.Walk.cons ToyMove.openW (rfl : toyRules.LegalStep toyRules.startWhite ToyMove.openW s1)
        (ChessRules.Walk.cons ToyMove.finishW (rfl : toyRules.LegalStep s1 ToyMove.finishW s2)
          (ChessRules.Walk.nil s2))
    (∃ u ∈ w.states, False ∨ u.placement = ToyPlacement.midW) ∨
    toyRules.FIDEMateReachable Color.white (toyRules.mirrorPlacement s2.placement) := by
  intro s1 s2 w
  rcases toyRules_certTree_demo with ⟨tree, hval⟩
  exact toyRules.certTree_sound (starter := Color.white) tree rfl hval
    (ChessRules.Walk.nil (toyRules.startFor Color.white)) w
    ⟨by decide, by decide, by simp [ChessRules.Walk.ClockBound, toyRules, ChessRules.stepClock]⟩
    (Or.inl rfl) rfl rfl rfl rfl (Nat.le_refl 0)

end NonVacuity

end Checkmate
