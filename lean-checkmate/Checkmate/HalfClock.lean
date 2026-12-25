/-
  Checkmate/HalfClock.lean

  Formalization of the Wave-2 FIDE 75-move lifting theorems:
  1. Quiet-Closed Region Splicing Theorem (1-ply quiet-closed: exact sharp
     `K ≤ 149` via last-state splicing before reset or mate, plus SA-18's
     `K ≤ 75` Half-Clock corollary).
  2. Two-Ply Quiet-Closed Splicing Theorem (closed under 2-ply quiet
     check-escape bridges: exact sharp `K ≤ 148`, plus SA-18's `K ≤ 73`
     Half-Clock corollary).
  3. Forced Early-Reset Splicing Theorem (SA-18 Theorem 3a).
  4. Quiet-Diameter / Quiet-Eccentricity FIDE Splicing Theorems (SA-6 / SA-5 /
     SA-18 Theorem 3b): replacing the first post-join quiet epoch by a short
     quiet path of length `≤ D_q` with `c_new + D_q ≤ 149` (or `≤ 150` at mate)
     plus global loop erasure yields an unconditional FIDE-legal twin mate for
     ALL original quiet epoch lengths `L ≤ 150`.

  Builds directly on `Checkmate.Splicing` (`ChessRules`, `Walk`, `FIDEMateGame`,
  `eraseAllLoops`), pure Lean 4 core, 0 `sorry`, 0 custom axioms.

  Exact correspondence:
  - reports/t18_fide_30p.md (Section 2, Theorems 2 & 3)
  - reports/t06_fide_lift.md (Quiet-Diameter FIDE Splicing)
-/

import Checkmate.Splicing

namespace Checkmate

namespace ChessRules

variable (R : ChessRules)

/-!
### Structural Walk Lemmas for Quiet Epochs
-/

namespace Walk

variable {R}

/-- Associativity of `Walk.append` preserves `ClockBound`. -/
theorem append_assoc_clockBound_hc {M₁ M₂ : Nat} {s₀ s₁ s₂ s₃ : R.State}
    (w₁ : R.Walk s₀ s₁) (w₂ : R.Walk s₁ s₂) (w₃ : R.Walk s₂ s₃) :
    ∀ c₀ : Nat,
      ClockBound M₁ M₂ c₀ (w₁.append (w₂.append w₃)) ↔
      ClockBound M₁ M₂ c₀ ((w₁.append w₂).append w₃) := by
  induction w₁ with
  | nil _ => intro _; exact Iff.rfl
  | cons m _ rest ih =>
    intro c₀
    simp only [append, ClockBound]
    exact and_congr_right (fun _ => ih w₂ (R.stepClock m c₀))

/-- `allQuiet` is equivalent to `firstResetDist = none`. -/
theorem allQuiet_iff_firstResetDist_none {s₁ s₂ : R.State} (w : R.Walk s₁ s₂) :
    w.allQuiet ↔ w.firstResetDist = none := by
  induction w with
  | nil _ => simp [allQuiet, firstResetDist]
  | cons m _ rest ih =>
    unfold allQuiet firstResetDist
    cases hres : R.isReset m with
    | true => simp
    | false =>
      simp only [Bool.false_eq_true, ↓reduceIte, true_and]
      cases hfr : rest.firstResetDist with
      | none =>
        simp [ih.mpr hfr]
      | some d =>
        simp only [reduceCtorEq, iff_false]
        intro hq
        have hnone := ih.mp hq
        rw [hfr] at hnone
        cases hnone

/-- `allQuiet` distributes over `Walk.append`. -/
theorem allQuiet_append_iff {s₁ s₂ s₃ : R.State}
    (w₁ : R.Walk s₁ s₂) (w₂ : R.Walk s₂ s₃) :
    (w₁.append w₂).allQuiet ↔ w₁.allQuiet ∧ w₂.allQuiet := by
  induction w₁ with
  | nil _ => simp [append, allQuiet]
  | cons m _ rest ih =>
    simp only [append, allQuiet, ih, and_assoc]

/-- If `q` is all-quiet and `m` is a reset move, `firstResetDist` of `q ++ (m :: rest)`
    equals `some q.length`. -/
theorem firstResetDist_append_reset {s₀ s₁ s₂ s_end : R.State}
    (q : R.Walk s₀ s₁) (m : R.Move) (hstep : R.LegalStep s₁ m s₂)
    (rest : R.Walk s₂ s_end)
    (hq : q.allQuiet) (hres : R.isReset m = true) :
    (q.append (cons m hstep rest)).firstResetDist = some q.length := by
  induction q with
  | nil _ =>
    simp [append, firstResetDist, hres, length]
  | cons m' _ rest' ih =>
    simp only [append, firstResetDist, hq.1, Bool.false_eq_true, ↓reduceIte, length]
    rw [ih hstep hq.2]

/-- An all-quiet walk starting at clock `c₀` with `c₀ + w.length ≤ 149`
    satisfies `ClockBound 149 149 c₀ w`. -/
theorem clockBound_149_of_allQuiet {s₁ s₂ : R.State} {c₀ : Nat}
    {w : R.Walk s₁ s₂} (hq : w.allQuiet) (hbd : c₀ + w.length ≤ 149) :
    ClockBound 149 149 c₀ w := by
  induction w generalizing c₀ with
  | nil _ =>
    simp only [length, Nat.add_zero] at hbd
    exact hbd
  | cons m _ rest ih =>
    simp only [length] at hbd
    refine ⟨by omega, ?_⟩
    unfold stepClock
    simp only [hq.1, Bool.false_eq_true, ↓reduceIte]
    exact ih hq.2 (by omega)

/-- Decomposition of any walk at its first reset move (or witness that it is all-quiet). -/
inductive FirstResetSplit {s s_end : R.State} (w : R.Walk s s_end) where
  | allQuiet (hq : w.allQuiet)
  | hasReset {s_last s_after : R.State}
      (q : R.Walk s s_last) (m : R.Move) (hstep : R.LegalStep s_last m s_after)
      (rest : R.Walk s_after s_end)
      (hq : q.allQuiet) (hres : R.isReset m = true)
      (hdecomp : w = q.append (cons m hstep rest))

/-- Constructively split any walk at its first reset move. -/
def splitFirstReset {s s_end : R.State} : (w : R.Walk s s_end) → FirstResetSplit w
  | nil _ => FirstResetSplit.allQuiet trivial
  | cons m h rest =>
    match hm : R.isReset m with
    | true => FirstResetSplit.hasReset (nil _) m h rest trivial hm rfl
    | false =>
      match splitFirstReset rest with
      | FirstResetSplit.allQuiet hq =>
        FirstResetSplit.allQuiet ⟨hm, hq⟩
      | FirstResetSplit.hasReset q m' hstep' rest' hq' hres' hdecomp =>
        FirstResetSplit.hasReset (cons m h q) m' hstep' rest' ⟨hm, hq'⟩ hres' (by rw [hdecomp]; rfl)

/-- Decomposition of a walk by peeling off its last step (if nonempty). -/
inductive SnocSplit {s s_end : R.State} (w : R.Walk s s_end) where
  | isNil (hlen : w.length = 0)
  | snoc {s_prev : R.State}
      (q_prev : R.Walk s s_prev) (m_last : R.Move) (h_last : R.LegalStep s_prev m_last s_end)
      (hdecomp : w = q_prev.append (cons m_last h_last (nil s_end)))

/-- Constructively peel off the final move of any nonempty walk. -/
def splitSnoc {s s_end : R.State} : (w : R.Walk s s_end) → SnocSplit w
  | nil _ => SnocSplit.isNil rfl
  | cons m h rest =>
    match rest with
    | nil _ => SnocSplit.snoc (nil _) m h rfl
    | cons m' h' rest' =>
      match splitSnoc (cons m' h' rest') with
      | SnocSplit.isNil hlen => by simp [length] at hlen
      | SnocSplit.snoc q_prev m_last h_last hdecomp =>
        SnocSplit.snoc (cons m h q_prev) m_last h_last (by rw [hdecomp]; rfl)

/-- Every state that has a nonempty walk out of it is not checkmate. -/
theorem not_isMate_of_nonempty {s s_end : R.State} (w : R.Walk s s_end) (hpos : 0 < w.length) :
    ¬ R.isMate s := by
  cases w with
  | nil _ => simp [length] at hpos
  | cons _ h _ => exact R.legal_step_not_mate h

end Walk

/-!
### Part 1: Quiet-Closed Region Splicing Theorems (`K ≤ 149` / `K ≤ 75` and 2-Ply `K ≤ 148` / `K ≤ 73`)
-/

/-- A set of states `G` is **1-ply quiet-closed** (on non-mate states) if no quiet
    legal move from a state in `G` can land on a non-mate state outside `G`. -/
def OnePlyQuietClosed (G : R.State → Prop) : Prop :=
  ∀ {s m s'}, G s → R.LegalStep s m s' → R.isReset m = false → ¬ R.isMate s' → G s'

/-- A set of states `G` is **2-ply quiet-closed** (closed under 1-ply quiet moves and
    2-ply quiet check-escape bridges, matching `t18_fide_30p.md` Theorem 2):
    from any `s ∈ G`, any quiet legal move to a non-mate state `s₁` either stays in `G`
    or guarantees that every subsequent quiet legal move to a non-mate state `s₂` returns to `G`. -/
def TwoPlyQuietClosed (G : R.State → Prop) : Prop :=
  ∀ {s m₁ s₁}, G s → R.LegalStep s m₁ s₁ → R.isReset m₁ = false → ¬ R.isMate s₁ →
    G s₁ ∨ (∀ {m₂ s₂}, R.LegalStep s₁ m₂ s₂ → R.isReset m₂ = false → ¬ R.isMate s₂ → G s₂)

/-- Every 1-ply quiet-closed region is automatically 2-ply quiet-closed. -/
theorem onePly_imp_twoPlyQuietClosed {G : R.State → Prop}
    (h : R.OnePlyQuietClosed G) : R.TwoPlyQuietClosed G :=
  fun hs hstep hq hnm => Or.inl (h hs hstep hq hnm)

/-- Opposite-starter prefix oracle for state `s` with quiet clock bounded by `K`:
    for every future castling-rights mask `res ≤ s.rights`, there is a FIDE-legal
    opposite-starter prefix reaching matching `(placement, turn, ep)` with `res ≤ t.rights`
    and terminal quiet clock `≤ K`. -/
def HasBoundedOppPrefix (starter : Color) (K : Nat) (s : R.State) : Prop :=
  ∀ res : Rights, res ≤ s.rights →
    ∃ (t : R.State) (altPrefix : R.Walk (R.startFor starter.flip) t),
      Walk.ClockBound 149 149 0 altPrefix ∧
      t.placement = s.placement ∧
      t.turn = s.turn ∧
      res ≤ t.rights ∧
      t.ep = s.ep ∧
      altPrefix.endClock 0 ≤ K

/-- Along any all-quiet walk inside a 1-ply quiet-closed region ending at a non-mate state,
    the endpoint stays in `G`. -/
theorem onePlyQuietClosed_walk {G : R.State → Prop} (hclosed : R.OnePlyQuietClosed G)
    {s₀ s_end : R.State} (q : R.Walk s₀ s_end)
    (hs₀ : G s₀) (hq : q.allQuiet) (hnm : ¬ R.isMate s_end) :
    G s_end := by
  induction q with
  | nil _ => exact hs₀
  | cons m hstep rest ih =>
    rename_i s s₁ s_e
    have hnm₁ : ¬ R.isMate s₁ := by
      cases rest with
      | nil _ => exact hnm
      | cons _ hnext _ => exact R.legal_step_not_mate hnext
    exact ih (hclosed hs₀ hstep hq.1 hnm₁) hq.2 hnm

/-- Auxiliary invariant for 2-ply quiet-closed walks: starting either directly in `G`
    or one quiet step past a state in `G` whose next quiet non-mate step returns to `G`,
    the endpoint either lies in `G` or its immediate predecessor along the walk lies in `G`. -/
private theorem twoPlyQuietClosed_walk_aux {G : R.State → Prop}
    (hclosed : R.TwoPlyQuietClosed G)
    {s_start s_cur s_end : R.State}
    (pref : R.Walk s_start s_cur) (q : R.Walk s_cur s_end)
    (hinv :
      G s_cur ∨
      (∃ (s_p : R.State) (p_prev : R.Walk s_start s_p) (m_p : R.Move)
         (h_p : R.LegalStep s_p m_p s_cur),
        G s_p ∧ R.isReset m_p = false ∧
        pref = p_prev.append (Walk.cons m_p h_p (Walk.nil s_cur)) ∧
        (∀ {m₂ s₂}, R.LegalStep s_cur m₂ s₂ → R.isReset m₂ = false → ¬ R.isMate s₂ → G s₂)))
    (hq : q.allQuiet) (hnm : ¬ R.isMate s_end) :
    G s_end ∨
    (∃ (s_prev : R.State) (q_prev : R.Walk s_start s_prev) (m_last : R.Move)
       (h_last : R.LegalStep s_prev m_last s_end),
      G s_prev ∧ R.isReset m_last = false ∧
      pref.append q = q_prev.append (Walk.cons m_last h_last (Walk.nil s_end))) := by
  induction q with
  | nil s =>
    rcases hinv with hG | ⟨s_p, p_prev, m_p, h_p, hGp, hqp, hdec, _⟩
    · exact Or.inl hG
    · refine Or.inr ⟨s_p, p_prev, m_p, h_p, hGp, hqp, ?_⟩
      have happ_nil : ∀ {a b : R.State} (w : R.Walk a b), w.append (Walk.nil b) = w := by
        intro a b w
        induction w with
        | nil _ => rfl
        | cons m' h' r' ihr => simp [Walk.append, ihr]
      rw [happ_nil, hdec]
  | cons m hstep rest ih =>
    rename_i s s₁ s_e
    have hnm₁ : ¬ R.isMate s₁ := by
      cases rest with
      | nil _ => exact hnm
      | cons _ hnext _ => exact R.legal_step_not_mate hnext
    let stepW : R.Walk s s₁ := Walk.cons m hstep (Walk.nil s₁)
    let pref' : R.Walk s_start s₁ := pref.append stepW
    have happ_assoc : ∀ {a b c d : R.State} (w₁ : R.Walk a b) (w₂ : R.Walk b c) (w₃ : R.Walk c d),
        w₁.append (w₂.append w₃) = (w₁.append w₂).append w₃ := by
      intro a b c d w₁ w₂ w₃
      induction w₁ with
      | nil _ => rfl
      | cons m' h' r' ihr => simp [Walk.append, ihr]
    have hpref_eq : pref.append (Walk.cons m hstep rest) = pref'.append rest := by
      change pref.append (stepW.append rest) = (pref.append stepW).append rest
      exact happ_assoc pref stepW rest
    rw [hpref_eq]
    rcases hinv with hG | ⟨_, _, _, _, _, _, _, hret⟩
    · rcases hclosed hG hstep hq.1 hnm₁ with hG₁ | hret₁
      · exact ih pref' (Or.inl hG₁) hq.2 hnm
      · exact ih pref' (Or.inr ⟨s, pref, m, hstep, hG, hq.1, rfl, hret₁⟩) hq.2 hnm
    · exact ih pref' (Or.inl (hret hstep hq.1 hnm₁)) hq.2 hnm

/-- Along any all-quiet walk starting in a 2-ply quiet-closed region `G` and ending
    at a non-mate state `s_end`, either `s_end ∈ G` OR the immediate predecessor
    `s_prev` (one quiet ply earlier) lies in `G`. -/
theorem twoPlyQuietClosed_walk {G : R.State → Prop} (hclosed : R.TwoPlyQuietClosed G)
    {s₀ s_end : R.State} (q : R.Walk s₀ s_end)
    (hs₀ : G s₀) (hq : q.allQuiet) (hnm : ¬ R.isMate s_end) :
    G s_end ∨
    (∃ (s_prev : R.State) (q_prev : R.Walk s₀ s_prev) (m_last : R.Move)
       (h_last : R.LegalStep s_prev m_last s_end),
      G s_prev ∧ R.isReset m_last = false ∧
      q = q_prev.append (Walk.cons m_last h_last (Walk.nil s_end))) :=
  R.twoPlyQuietClosed_walk_aux hclosed (Walk.nil s₀) q (Or.inl hs₀) hq hnm

/-- **Quiet-Closed Region Splicing Theorem (Sharp `K ≤ 149` via Last-State Splicing):**
    If `G` is 1-ply quiet-closed on non-mate states and every `s ∈ G` admits an
    opposite-starter FIDE-legal prefix of quiet clock `≤ K` with **`K ≤ 149`**,
    then EVERY FIDE-clock-valid game entering `G` and ending in checkmate `s_end`
    has a FIDE-legal twin game ending in `J(s_end.placement)` — unconditionally
    across ALL quiet epoch lengths `L ≤ 150`! -/
theorem quietClosed_splicing_149
    {starter : Color} {G : R.State → Prop} {K : Nat}
    (hK : K ≤ 149)
    (hclosed : R.OnePlyQuietClosed G)
    (horacle : ∀ s, G s → R.HasBoundedOppPrefix starter K s)
    {s₀ s_end : R.State}
    (origPrefix : R.Walk (R.startFor starter) s₀)
    (suf : R.Walk s₀ s_end)
    (hs₀ : G s₀)
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hmate : R.isMate s_end) :
    R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) := by
  match Walk.splitFirstReset suf with
  | Walk.FirstResetSplit.hasReset q m hstep rest hq hres hdecomp =>
    rename_i s_last s_after
    -- Splice at `s_last`, the last state before the reset move `m`!
    have hnm_last : ¬ R.isMate s_last := R.legal_step_not_mate hstep
    have hG_last : G s_last := R.onePlyQuietClosed_walk hclosed q hs₀ hq hnm_last
    let tail : R.Walk s_last s_end := Walk.cons m hstep rest
    have hres_le : tail.usedRights ≤ s_last.rights := tail.walk_rights.1
    rcases horacle s_last hG_last tail.usedRights hres_le with
      ⟨t, altPrefix, haltCb, htp, htt, htr, htep, haltClk⟩
    let origPrefix' : R.Walk (R.startFor starter) s_last := origPrefix.append q
    have horig' : Walk.ClockBound 149 150 0 (origPrefix'.append tail) := by
      rw [hdecomp] at horig
      exact (Walk.append_assoc_clockBound_hc origPrefix q tail 0).mp horig
    have hfr : tail.firstResetDist = some 0 := by
      simp [tail, Walk.firstResetDist, hres]
    have hadeq : R.ClockAdequate (origPrefix'.endClock 0) (altPrefix.endClock 0) tail :=
      Or.inr (Or.inl ⟨0, hfr, by omega⟩)
    exact R.fide_splicing_with_loop_erasure
      horig' hmate altPrefix haltCb htp htt htr (Walk.epCompat_of_eq tail htep) hadeq
  | Walk.FirstResetSplit.allQuiet hq_all =>
    -- Entire suffix `suf` is quiet to checkmate `s_end`.
    match Walk.splitSnoc suf with
    | Walk.SnocSplit.isNil hlen =>
      -- `suf` is empty (`s₀ = s_end`), splice directly at `s₀ ∈ G`.
      cases suf with
      | nil _ =>
        have hres_le : (Walk.nil s₀).usedRights ≤ s₀.rights := Rights.empty_sub _
        rcases horacle s₀ hs₀ (Walk.nil s₀).usedRights hres_le with
          ⟨t, altPrefix, haltCb, htp, htt, htr, htep, haltClk⟩
        have hadeq : R.ClockAdequate (origPrefix.endClock 0) (altPrefix.endClock 0) (Walk.nil s₀) :=
          Or.inr (Or.inr ⟨rfl, by simp [Walk.length]; omega⟩)
        exact R.fide_splicing_with_loop_erasure
          horig hmate altPrefix haltCb htp htt htr (Walk.epCompat_of_eq (Walk.nil s₀) htep) hadeq
      | cons _ _ _ => simp [Walk.length] at hlen
    | Walk.SnocSplit.snoc q_prev m_last h_last hdecomp =>
      rename_i s_prev
      -- Splice at `s_prev`, one quiet ply before checkmate!
      have hq_parts : q_prev.allQuiet ∧ (Walk.cons m_last h_last (Walk.nil s_end)).allQuiet := by
        rw [hdecomp] at hq_all
        exact (Walk.allQuiet_append_iff q_prev _).mp hq_all
      have hnm_prev : ¬ R.isMate s_prev := R.legal_step_not_mate h_last
      have hG_prev : G s_prev := R.onePlyQuietClosed_walk hclosed q_prev hs₀ hq_parts.1 hnm_prev
      let tail : R.Walk s_prev s_end := Walk.cons m_last h_last (Walk.nil s_end)
      have hres_le : tail.usedRights ≤ s_prev.rights := tail.walk_rights.1
      rcases horacle s_prev hG_prev tail.usedRights hres_le with
        ⟨t, altPrefix, haltCb, htp, htt, htr, htep, haltClk⟩
      let origPrefix' : R.Walk (R.startFor starter) s_prev := origPrefix.append q_prev
      have horig' : Walk.ClockBound 149 150 0 (origPrefix'.append tail) := by
        rw [hdecomp] at horig
        exact (Walk.append_assoc_clockBound_hc origPrefix q_prev tail 0).mp horig
      have hnone : tail.firstResetDist = none :=
        (Walk.allQuiet_iff_firstResetDist_none tail).mp hq_parts.2
      have hadeq : R.ClockAdequate (origPrefix'.endClock 0) (altPrefix.endClock 0) tail :=
        Or.inr (Or.inr ⟨hnone, by simp [tail, Walk.length]; omega⟩)
      exact R.fide_splicing_with_loop_erasure
        horig' hmate altPrefix haltCb htp htt htr (Walk.epCompat_of_eq tail htep) hadeq

/-- **SA-18 Half-Clock Corollary (`K ≤ 75`, 1-Ply Quiet-Closed):**
    Exact specialization of `quietClosed_splicing_149` to the `K ≤ 75` half-clock
    threshold (`t18_fide_30p.md` Theorem 2, boxed-in kings case). -/
theorem quietClosed_halfClock_75
    {starter : Color} {G : R.State → Prop} {K : Nat}
    (hK : K ≤ 75)
    (hclosed : R.OnePlyQuietClosed G)
    (horacle : ∀ s, G s → R.HasBoundedOppPrefix starter K s)
    {s₀ s_end : R.State}
    (origPrefix : R.Walk (R.startFor starter) s₀)
    (suf : R.Walk s₀ s_end)
    (hs₀ : G s₀)
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hmate : R.isMate s_end) :
    R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) :=
  R.quietClosed_splicing_149 (by omega) hclosed horacle origPrefix suf hs₀ horig hmate

/-- **Two-Ply Quiet-Closed Region Splicing Theorem (Sharp `K ≤ 148` with Check-Escape Bridges):**
    If `G` is 2-ply quiet-closed (allowing 1-ply quiet check exits that return to `G`
    on the opponent's quiet check escape) and every `s ∈ G` admits an opposite-starter
    FIDE-legal prefix of quiet clock `≤ K` with **`K ≤ 148`**, then EVERY FIDE-clock-valid
    game entering `G` and ending in checkmate `s_end` has a FIDE-legal twin game ending
    in `J(s_end.placement)` — unconditionally across ALL quiet epoch lengths `L ≤ 150`! -/
theorem twoPlyQuietClosed_splicing_148
    {starter : Color} {G : R.State → Prop} {K : Nat}
    (hK : K ≤ 148)
    (hclosed : R.TwoPlyQuietClosed G)
    (horacle : ∀ s, G s → R.HasBoundedOppPrefix starter K s)
    {s₀ s_end : R.State}
    (origPrefix : R.Walk (R.startFor starter) s₀)
    (suf : R.Walk s₀ s_end)
    (hs₀ : G s₀)
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hmate : R.isMate s_end) :
    R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) := by
  match Walk.splitFirstReset suf with
  | Walk.FirstResetSplit.hasReset q m hstep rest hq hres hdecomp =>
    rename_i s_last s_after
    have hnm_last : ¬ R.isMate s_last := R.legal_step_not_mate hstep
    rcases R.twoPlyQuietClosed_walk hclosed q hs₀ hq hnm_last with
      hG_last | ⟨s_prev, q_prev, m_last, h_last, hG_prev, hq_last, hq_dec⟩
    · -- `s_last ∈ G`: splice directly before the reset move `m` (`firstResetDist = some 0`).
      let tail : R.Walk s_last s_end := Walk.cons m hstep rest
      rcases horacle s_last hG_last tail.usedRights tail.walk_rights.1 with
        ⟨t, altPrefix, haltCb, htp, htt, htr, htep, haltClk⟩
      let origPrefix' : R.Walk (R.startFor starter) s_last := origPrefix.append q
      have horig' : Walk.ClockBound 149 150 0 (origPrefix'.append tail) := by
        rw [hdecomp] at horig
        exact (Walk.append_assoc_clockBound_hc origPrefix q tail 0).mp horig
      have hfr : tail.firstResetDist = some 0 := by simp [tail, Walk.firstResetDist, hres]
      exact R.fide_splicing_with_loop_erasure
        horig' hmate altPrefix haltCb htp htt htr (Walk.epCompat_of_eq tail htep)
        (Or.inr (Or.inl ⟨0, hfr, by omega⟩))
    · -- `s_prev ∈ G` is 1 quiet ply before `s_last`: splice at `s_prev` (`firstResetDist = some 1`).
      let tail : R.Walk s_prev s_end := Walk.cons m_last h_last (Walk.cons m hstep rest)
      rcases horacle s_prev hG_prev tail.usedRights tail.walk_rights.1 with
        ⟨t, altPrefix, haltCb, htp, htt, htr, htep, haltClk⟩
      let origPrefix' : R.Walk (R.startFor starter) s_prev := origPrefix.append q_prev
      have hsuf_eq : suf = q_prev.append tail := by
        rw [hdecomp, hq_dec]
        have happ : ∀ {a b c d : R.State} (w₁ : R.Walk a b) (w₂ : R.Walk b c) (w₃ : R.Walk c d),
            (w₁.append w₂).append w₃ = w₁.append (w₂.append w₃) := by
          intro a b c d w₁ w₂ w₃
          induction w₁ with
          | nil _ => rfl
          | cons m' h' r' ihr => simp [Walk.append, ihr]
        rw [happ]
        rfl
      have horig' : Walk.ClockBound 149 150 0 (origPrefix'.append tail) := by
        rw [hsuf_eq] at horig
        exact (Walk.append_assoc_clockBound_hc origPrefix q_prev tail 0).mp horig
      have hfr : tail.firstResetDist = some 1 := by
        simp [tail, Walk.firstResetDist, hq_last, hres]
      exact R.fide_splicing_with_loop_erasure
        horig' hmate altPrefix haltCb htp htt htr (Walk.epCompat_of_eq tail htep)
        (Or.inr (Or.inl ⟨1, hfr, by omega⟩))
  | Walk.FirstResetSplit.allQuiet hq_all =>
    match Walk.splitSnoc suf with
    | Walk.SnocSplit.isNil hlen =>
      cases suf with
      | nil _ =>
        rcases horacle s₀ hs₀ (Walk.nil s₀).usedRights (Rights.empty_sub _) with
          ⟨t, altPrefix, haltCb, htp, htt, htr, htep, haltClk⟩
        exact R.fide_splicing_with_loop_erasure
          horig hmate altPrefix haltCb htp htt htr (Walk.epCompat_of_eq (Walk.nil s₀) htep)
          (Or.inr (Or.inr ⟨rfl, by simp [Walk.length]; omega⟩))
      | cons _ _ _ => simp [Walk.length] at hlen
    | Walk.SnocSplit.snoc q_prev m_mate h_mate hdecomp =>
      rename_i s_prev
      have hq_parts : q_prev.allQuiet ∧ (Walk.cons m_mate h_mate (Walk.nil s_end)).allQuiet := by
        rw [hdecomp] at hq_all
        exact (Walk.allQuiet_append_iff q_prev _).mp hq_all
      have hnm_prev : ¬ R.isMate s_prev := R.legal_step_not_mate h_mate
      rcases R.twoPlyQuietClosed_walk hclosed q_prev hs₀ hq_parts.1 hnm_prev with
        hG_prev | ⟨s_prev2, q_prev2, m_prev, h_prev, hG_prev2, hq_prev_m, hq_dec⟩
      · -- `s_prev ∈ G`: 1 quiet ply to mate (`K + 1 ≤ 149 ≤ 150`).
        let tail : R.Walk s_prev s_end := Walk.cons m_mate h_mate (Walk.nil s_end)
        rcases horacle s_prev hG_prev tail.usedRights tail.walk_rights.1 with
          ⟨t, altPrefix, haltCb, htp, htt, htr, htep, haltClk⟩
        let origPrefix' : R.Walk (R.startFor starter) s_prev := origPrefix.append q_prev
        have horig' : Walk.ClockBound 149 150 0 (origPrefix'.append tail) := by
          rw [hdecomp] at horig
          exact (Walk.append_assoc_clockBound_hc origPrefix q_prev tail 0).mp horig
        have hnone : tail.firstResetDist = none :=
          (Walk.allQuiet_iff_firstResetDist_none tail).mp hq_parts.2
        exact R.fide_splicing_with_loop_erasure
          horig' hmate altPrefix haltCb htp htt htr (Walk.epCompat_of_eq tail htep)
          (Or.inr (Or.inr ⟨hnone, by simp [tail, Walk.length]; omega⟩))
      · -- `s_prev2 ∈ G`: 2 quiet plies to mate (`K + 2 ≤ 150`).
        let tail : R.Walk s_prev2 s_end :=
          Walk.cons m_prev h_prev (Walk.cons m_mate h_mate (Walk.nil s_end))
        rcases horacle s_prev2 hG_prev2 tail.usedRights tail.walk_rights.1 with
          ⟨t, altPrefix, haltCb, htp, htt, htr, htep, haltClk⟩
        let origPrefix' : R.Walk (R.startFor starter) s_prev2 := origPrefix.append q_prev2
        have hsuf_eq : suf = q_prev2.append tail := by
          rw [hdecomp, hq_dec]
          have happ : ∀ {a b c d : R.State} (w₁ : R.Walk a b) (w₂ : R.Walk b c) (w₃ : R.Walk c d),
              (w₁.append w₂).append w₃ = w₁.append (w₂.append w₃) := by
            intro a b c d w₁ w₂ w₃
            induction w₁ with
            | nil _ => rfl
            | cons m' h' r' ihr => simp [Walk.append, ihr]
          rw [happ]
          rfl
        have horig' : Walk.ClockBound 149 150 0 (origPrefix'.append tail) := by
          rw [hsuf_eq] at horig
          exact (Walk.append_assoc_clockBound_hc origPrefix q_prev2 tail 0).mp horig
        have hnone : tail.firstResetDist = none :=
          (Walk.allQuiet_iff_firstResetDist_none tail).mp ⟨hq_prev_m, hq_parts.2⟩
        exact R.fide_splicing_with_loop_erasure
          horig' hmate altPrefix haltCb htp htt htr (Walk.epCompat_of_eq tail htep)
          (Or.inr (Or.inr ⟨hnone, by simp [tail, Walk.length]; omega⟩))

/-- **SA-18 Half-Clock Corollary (`K ≤ 73`, 2-Ply Quiet Check-Escape Bridge):**
    Exact specialization of `twoPlyQuietClosed_splicing_148` to SA-18's `K ≤ 73`
    threshold (`t18_fide_30p.md` Theorem 2, `bothrooks`, `queenknight`, `erasure/second`). -/
theorem twoPlyQuietClosed_halfClock_73
    {starter : Color} {G : R.State → Prop} {K : Nat}
    (hK : K ≤ 73)
    (hclosed : R.TwoPlyQuietClosed G)
    (horacle : ∀ s, G s → R.HasBoundedOppPrefix starter K s)
    {s₀ s_end : R.State}
    (origPrefix : R.Walk (R.startFor starter) s₀)
    (suf : R.Walk s₀ s_end)
    (hs₀ : G s₀)
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hmate : R.isMate s_end) :
    R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) :=
  R.twoPlyQuietClosed_splicing_148 (by omega) hclosed horacle origPrefix suf hs₀ horig hmate

/-!
### Part 2: Forced Early-Reset & Quiet-Diameter FIDE Splicing Theorems (`t18_fide_30p.md` Thm 3, `SA-5`/`SA-6`)
-/

/-- **Forced Early-Reset FIDE Splicing Theorem (`t18_fide_30p.md` Theorem 3a):**
    If every all-quiet walk starting at `s` has length `≤ r` (e.g., `r = 0` when ply 1
    has zero legal quiet moves, or `r = 1` when ply 2 forces a reset), and an
    opposite-starter prefix `altPrefix` reaches `t` with `altPrefix.endClock 0 + r ≤ 149`,
    then splicing lifts unconditionally to full ordinary FIDE chess for ALL `L ≤ 150`. -/
theorem forcedEarlyReset_fide_splicing
    {starter : Color} {s s_end t : R.State} {r : Nat}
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
    (hforced : ∀ {u : R.State} (q : R.Walk s u), q.allQuiet → q.length ≤ r)
    (hbound : altPrefix.endClock 0 + r ≤ 149) :
    R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) := by
  have hadeq : R.ClockAdequate (origPrefix.endClock 0) (altPrefix.endClock 0) suf := by
    match Walk.splitFirstReset suf with
    | Walk.FirstResetSplit.allQuiet hq =>
      have hlen : suf.length ≤ r := hforced suf hq
      have hnone : suf.firstResetDist = none :=
        (Walk.allQuiet_iff_firstResetDist_none suf).mp hq
      exact Or.inr (Or.inr ⟨hnone, by omega⟩)
    | Walk.FirstResetSplit.hasReset q m hstep rest hq hres hdecomp =>
      have hlen : q.length ≤ r := hforced q hq
      have hfr : suf.firstResetDist = some q.length := by
        rw [hdecomp]
        exact Walk.firstResetDist_append_reset q m hstep rest hq hres
      exact Or.inr (Or.inl ⟨q.length, hfr, by omega⟩)
  exact R.fide_splicing_with_loop_erasure
    horig hm altPrefix haltClock hp ht hr hep hadeq

/-- **Quiet-Diameter FIDE Splicing Theorem (`SA-6` / `SA-5` / `t18_fide_30p.md` Theorem 3b):**
    Suppose an opposite-starter FIDE-legal prefix `altPrefix` reaches `t_join` with
    quiet clock `c_new = altPrefix.endClock 0`, and:
    - Every non-mate state `s_last` quiet-reachable from `s_join` (with any needed
      future castling rights `res ≤ s_last.rights`) admits a quiet walk `q_short`
      from `t_join` of length `≤ D_q` (with `c_new + D_q ≤ 149`) reaching matching
      `(placement, turn, ep)` and preserving `res`;
    - Every mate state `s_m` quiet-reachable from `s_join` admits a quiet walk `q_short`
      from `t_join` of length `≤ D_q_mate` (with `c_new + D_q_mate ≤ 150`) reaching
      matching `(placement, turn, ep)`.
    Then replacing the first post-join quiet epoch by `q_short` + global loop erasure
    produces an **unconditional FIDE-legal twin mate** ending in `J(s_end.placement)`
    for **ALL** original quiet epoch lengths `L ≤ 150`! -/
theorem quietDiameter_fide_splicing
    {starter : Color} {s_join s_end t_join : R.State} {D_q D_q_mate : Nat}
    {origPrefix : R.Walk (R.startFor starter) s_join}
    {suf : R.Walk s_join s_end}
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor starter.flip) t_join)
    (haltClock : Walk.ClockBound 149 149 0 altPrefix)
    (hD_nonmate : altPrefix.endClock 0 + D_q ≤ 149)
    (hD_mate : altPrefix.endClock 0 + D_q_mate ≤ 150)
    (hshort_nonmate : ∀ (s_last : R.State) (q : R.Walk s_join s_last),
      q.allQuiet → ¬ R.isMate s_last →
      ∀ (res : Rights), res ≤ s_last.rights →
        ∃ (t_last : R.State) (q_short : R.Walk t_join t_last),
          q_short.allQuiet ∧
          q_short.length ≤ D_q ∧
          t_last.placement = s_last.placement ∧
          t_last.turn = s_last.turn ∧
          res ≤ t_last.rights ∧
          t_last.ep = s_last.ep)
    (hshort_mate : ∀ (s_m : R.State) (q : R.Walk s_join s_m),
      q.allQuiet → R.isMate s_m →
        ∃ (t_m : R.State) (q_short : R.Walk t_join t_m),
          q_short.allQuiet ∧
          q_short.length ≤ D_q_mate ∧
          t_m.placement = s_m.placement ∧
          t_m.turn = s_m.turn ∧
          t_m.ep = s_m.ep) :
    R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) := by
  match Walk.splitFirstReset suf with
  | Walk.FirstResetSplit.hasReset q m hstep rest hq hres hdecomp =>
    rename_i s_last s_after
    let tail : R.Walk s_last s_end := Walk.cons m hstep rest
    have hnm_last : ¬ R.isMate s_last := R.legal_step_not_mate hstep
    rcases hshort_nonmate s_last q hq hnm_last tail.usedRights tail.walk_rights.1 with
      ⟨t_last, q_short, hqs_quiet, hqs_len, htp, htt, htr, htep⟩
    -- Build new opposite-starter prefix `altPrefix ++ q_short` ending at `t_last`.
    let altPrefix' : R.Walk (R.startFor starter.flip) t_last := altPrefix.append q_short
    have hcb_qs : Walk.ClockBound 149 149 (altPrefix.endClock 0) q_short :=
      Walk.clockBound_149_of_allQuiet hqs_quiet (by omega)
    have haltClock' : Walk.ClockBound 149 149 0 altPrefix' :=
      Walk.clockBound_append haltClock hcb_qs
    have haltClk_end : altPrefix'.endClock 0 ≤ 149 := by
      dsimp only [altPrefix']
      rw [Walk.append_endClock, Walk.endClock_of_allQuiet hqs_quiet]
      omega
    -- Shift original split point from `s_join` to `s_last` and splice!
    let origPrefix' : R.Walk (R.startFor starter) s_last := origPrefix.append q
    have horig' : Walk.ClockBound 149 150 0 (origPrefix'.append tail) := by
      rw [hdecomp] at horig
      exact (Walk.append_assoc_clockBound_hc origPrefix q tail 0).mp horig
    have hfr : tail.firstResetDist = some 0 := by
      simp [tail, Walk.firstResetDist, hres]
    exact R.fide_splicing_with_loop_erasure
      horig' hm altPrefix' haltClock' htp htt htr (Walk.epCompat_of_eq tail htep)
      (Or.inr (Or.inl ⟨0, hfr, by omega⟩))
  | Walk.FirstResetSplit.allQuiet hq_all =>
    -- Entire post-join suffix `suf` is quiet to checkmate `s_end`.
    rcases hshort_mate s_end suf hq_all hm with
      ⟨t_m, q_short, hqs_quiet, hqs_len, htp, htt, htep⟩
    have hnone_qs : q_short.firstResetDist = none :=
      (Walk.allQuiet_iff_firstResetDist_none q_short).mp hqs_quiet
    have hcb_qs : Walk.ClockBound 149 150 (altPrefix.endClock 0) q_short :=
      Walk.clockBound_of_allQuiet hnone_qs (by omega)
    let spliced : R.Walk (R.startFor starter.flip) t_m := altPrefix.append q_short
    have hcb_spliced : Walk.ClockBound 149 150 0 spliced :=
      Walk.clockBound_append haltClock hcb_qs
    let ⟨simple, hnd, _, _, hcb_simple⟩ := Walk.eraseAllLoops spliced
    let G_opp : R.FIDEMateGame starter.flip t_m :=
      { walk := simple
        isMate_end := R.mate_transfer hm htp htt htep
        seventyFive := hcb_simple 149 150 0 hcb_spliced
        fiveFold := Walk.fiveFoldOk_of_nodup hnd }
    let G_mirror := G_opp.mirror
    have hflip : starter.flip.flip = starter := Color.flip_flip starter
    refine ⟨_, ⟨hflip ▸ G_mirror⟩, ?_⟩
    cases starter <;> simp [mirrorState, FullState.mirror, htp]

/-- **Uniform Quiet-Diameter FIDE Splicing Corollary:**
    Single quiet-diameter bound `D_q` with `altPrefix.endClock 0 + D_q ≤ 149`
    handling both reset-terminated and mate-terminated quiet epochs uniformly. -/
theorem quietDiameter_uniform_fide_splicing
    {starter : Color} {s_join s_end t_join : R.State} {D_q : Nat}
    {origPrefix : R.Walk (R.startFor starter) s_join}
    {suf : R.Walk s_join s_end}
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor starter.flip) t_join)
    (haltClock : Walk.ClockBound 149 149 0 altPrefix)
    (hD : altPrefix.endClock 0 + D_q ≤ 149)
    (hshort : ∀ (s_u : R.State) (q : R.Walk s_join s_u),
      q.allQuiet →
      ∀ (res : Rights), res ≤ s_u.rights →
        ∃ (t_u : R.State) (q_short : R.Walk t_join t_u),
          q_short.allQuiet ∧
          q_short.length ≤ D_q ∧
          t_u.placement = s_u.placement ∧
          t_u.turn = s_u.turn ∧
          res ≤ t_u.rights ∧
          t_u.ep = s_u.ep) :
    R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) :=
  R.quietDiameter_fide_splicing (D_q := D_q) (D_q_mate := D_q) horig hm altPrefix haltClock hD (by omega)
    (fun s_last q hq _ res hres => hshort s_last q hq res hres)
    (fun s_m q hq _ => by
      rcases hshort s_m q hq Rights.empty (Rights.empty_sub _) with
        ⟨t_m, q_short, h1, h2, h3, h4, _, h6⟩
      exact ⟨t_m, q_short, h1, h2, h3, h4, h6⟩)

/-- **Exact Quiet-Eccentricity FIDE Splicing Theorem (`t18_fide_30p.md` Theorem 3b):**
    When `altPrefix` reaches `t_join` with the exact same `FullState` as `s_join`
    (or matching `(placement, turn, ep)` and `s_join.rights ≤ t_join.rights`) and
    every state `u` reachable from `t_join` by a quiet walk has a quiet walk from
    `t_join` to `u` of length `≤ ecc` with `altPrefix.endClock 0 + ecc ≤ 149`,
    then replacing the first post-join quiet epoch yields an unconditional FIDE twin! -/
theorem quietEccentricity_fide_splicing
    {starter : Color} {s_join s_end t_join : R.State} {ecc : Nat}
    {origPrefix : R.Walk (R.startFor starter) s_join}
    {suf : R.Walk s_join s_end}
    (horig : Walk.ClockBound 149 150 0 (origPrefix.append suf))
    (hm : R.isMate s_end)
    (altPrefix : R.Walk (R.startFor starter.flip) t_join)
    (haltClock : Walk.ClockBound 149 149 0 altPrefix)
    (hp : t_join.placement = s_join.placement)
    (ht : t_join.turn = s_join.turn)
    (hr : s_join.rights ≤ t_join.rights)
    (hep : t_join.ep = s_join.ep)
    (hecc_bd : altPrefix.endClock 0 + ecc ≤ 149)
    (hecc : ∀ (u : R.State) (q : R.Walk t_join u),
      q.allQuiet →
      ∃ (q_short : R.Walk t_join u), q_short.allQuiet ∧ q_short.length ≤ ecc) :
    R.FIDEMateReachable starter (R.mirrorPlacement s_end.placement) := by
  have allQuiet_of_moves_eq : ∀ {a b : R.State} (w₁ : R.Walk a b) {c d : R.State} (w₂ : R.Walk c d),
      w₂.moves = w₁.moves → w₁.allQuiet → w₂.allQuiet := by
    intro a b w₁
    induction w₁ with
    | nil _ =>
      intro c d w₂ hmv _
      cases w₂ with
      | nil _ => trivial
      | cons _ _ _ => simp [Walk.moves] at hmv
    | cons m₁ _ r₁ ih =>
      intro c d w₂ hmv hq
      cases w₂ with
      | nil _ => simp [Walk.moves] at hmv
      | cons m₂ _ r₂ =>
        simp only [Walk.moves, List.cons.injEq] at hmv
        exact ⟨hmv.1 ▸ hq.1, ih r₂ hmv.2 hq.2⟩
  apply R.quietDiameter_uniform_fide_splicing horig hm altPrefix haltClock hecc_bd
  intro s_u q hq res hres
  have hqused : q.usedRights ≤ t_join.rights := Rights.sub_trans q.walk_rights.1 hr
  let tr := q.transfer t_join hp ht hqused (Walk.epCompat_of_eq q hep)
  have htr_quiet : tr.1.allQuiet := allQuiet_of_moves_eq q tr.1 tr.2.1 hq
  rcases hecc _ tr.1 htr_quiet with ⟨q_short, hqs_q, hqs_len⟩
  have hres_t : res ≤ Rights.inter t_join.rights q.keepMask := by
    have hsu_r : s_u.rights = Rights.inter s_join.rights q.keepMask := q.walk_rights.2
    rw [hsu_r] at hres
    exact Rights.sub_trans hres (Rights.inter_mono hr (Rights.sub_refl _))
  exact ⟨{ s_u with rights := Rights.inter t_join.rights q.keepMask },
    q_short, hqs_q, hqs_len, rfl, rfl, hres_t, rfl⟩

end ChessRules

end Checkmate
