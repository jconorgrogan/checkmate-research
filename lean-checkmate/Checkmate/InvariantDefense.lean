/-
  Checkmate/InvariantDefense.lean

  Wave-3 Formalization of Abstract Two-Player Infinite-Horizon Safety Games
  and Sound Abstract-Interpretation Invariant BFS Closure — the exact formal
  backbone of:
  - Track `t12` (`Three-Captures.md` + `Verify.py` + `verify_invariant.py`:
    `1,192,225` opening nodes -> `44` handoff shapes -> `730`-state abstract
    invariant BFS preventing checkmate at `32, 31, 30` men / draw at capture 3),
  - Track `t34` (`Four-Captures` + `verify4_abstract.cpp`: opening tree ->
    abstract invariant BFS preventing checkmate at `32, 31, 30, 29` men /
    draw at capture 4).

  Key theorems proved (pure Lean 4 core, 0 `sorry`, 0 custom axioms):
  1. Concrete Capture-Budget Safety Games (`SafetyGame`): models arbitrary
     two-player alternating chess-like games with monotone piece count `pieces`,
     capture-budget draw threshold `T` (`IsDrawExit T s := pieces s ≤ T`,
     immediate draw at the N-th capture even if that capture checkmates!), and
     defeat (`IsDefeat T s := T < pieces s ∧ isDefCheckmated s`).
  2. Finite-Horizon & Infinite-Horizon Safety (`SafeFromAtt`, `SafeFromDef`,
     `InfiniteHorizonSafeAtt`, `InfiniteHorizonSafeDef`) plus explicit
     adversarial win-tree negation (`¬ AttackerWinsAgainst T σ k s`), proving
     explicit strategy soundness implies game-theoretic infinite-horizon safety
     (`strategy_sound_imp_safeFromAtt`) and threshold monotonicity
     (`safeFromAtt_mono_threshold`: 4-Captures strictly implies 3-Captures!).
  3. Concrete Closed Invariant Theorem (`concreteInvariant_infinite_horizon`,
     `concretePolicyInvariant_strategy_sound`).
  4. Sound Abstract-Interpretation & Coarsening BFS Closure (`AbstractDomain`,
     `ClosedAbstractBFS`): proves that ANY finite list `states : List D.AState`
     closed under every legal Attacker move and Defender's abstract policy
     modulo sound coarsening (`γ a c → γ (coarsen a) c`, modeling dropping
     `forbid_black` constraints only strengthening the adversary!) implies
     infinite-horizon defeat avoidance for ALL finite horizons `k : Nat`
     (`abstractBFS_infinite_horizon` and `abstractBFS_stateful_strategy_sound`).
  5. Finite Opening Tree + Abstract Invariant Composition (`ValidOpeningAtt`,
     `ValidOpeningDef`, `opening_plus_abstractBFS_infinite_horizon_att`,
     `opening_plus_abstractBFS_infinite_horizon_def`): exact formal composition
     of a bounded-depth opening search (`Verify.py`, depth `≤ 16`) handing off
     to a closed finite abstract invariant BFS (`verify_invariant.py` /
     `verify4_abstract.cpp`).
  6. Mirror-Symmetry Both-Colors-Defending Transfer (`both_colors_defense_of_mirror`):
     exact formalization of `t12_audit_3cap.md` §1.2 (`start == '-'` +
     `start != '-'` certifies BOTH White defending and Black defending from the
     standard White-first starting position).
  7. Specializations for Three-Captures (`T = 29`) & Four-Captures (`T = 28`),
     plus an explicit inhabited finite witness (`toySafety_infinite_horizon_demo`).
-/

import Checkmate.Symmetry

namespace Checkmate

namespace InvariantDefense

/-!
### Part 1: Concrete Capture-Budget Two-Player Safety Game
-/

/-- Abstract concrete two-player alternating safety game with non-increasing
    material count `pieces` (counting kings).
    - `AttStep s s₁`: legal Attacker move from Attacker-to-move state `s` to
      Defender-to-move state `s₁`.
    - `DefStep s₁ s₂`: legal Defender move from Defender-to-move state `s₁` to
      Attacker-to-move state `s₂`.
    - `isDefCheckmated s₁`: Defender is checkmated at Defender-to-move state `s₁`. -/
structure SafetyGame where
  CState : Type
  pieces : CState → Nat
  AttStep : CState → CState → Prop
  DefStep : CState → CState → Prop
  isDefCheckmated : CState → Prop
  att_pieces_noninc : ∀ {s s'}, AttStep s s' → pieces s' ≤ pieces s
  def_pieces_noninc : ∀ {s s'}, DefStep s s' → pieces s' ≤ pieces s
  defStep_not_checkmated : ∀ {s s'}, DefStep s s' → ¬ isDefCheckmated s

namespace SafetyGame

variable (G : SafetyGame)

/-- Immediate draw-exit zone once material drops to `≤ T` (e.g., `T = 29` for
    Three-Captures = draw at capture 3 even if that capture checkmates;
    `T = 28` for Four-Captures = draw at capture 4 even if that capture mates). -/
def IsDrawExit (T : Nat) (s : G.CState) : Prop :=
  G.pieces s ≤ T

/-- Defender defeat: Defender is checkmated STRICTLY BEFORE the draw threshold
    (`T < G.pieces s ∧ G.isDefCheckmated s`). -/
def IsDefeat (T : Nat) (s : G.CState) : Prop :=
  T < G.pieces s ∧ G.isDefCheckmated s

theorem not_isDefeat_of_drawExit {T : Nat} {s : G.CState}
    (h : G.IsDrawExit T s) : ¬ G.IsDefeat T s := by
  intro ⟨hgt, _⟩
  unfold IsDrawExit at h
  omega

theorem not_isDefeat_of_defStep {T : Nat} {s s' : G.CState}
    (h : G.DefStep s s') : ¬ G.IsDefeat T s :=
  fun ⟨_, hm⟩ => G.defStep_not_checkmated h hm

theorem drawExit_att_closed {T : Nat} {s s' : G.CState}
    (h : G.IsDrawExit T s) (hstep : G.AttStep s s') : G.IsDrawExit T s' :=
  Nat.le_trans (G.att_pieces_noninc hstep) h

theorem drawExit_def_closed {T : Nat} {s s' : G.CState}
    (h : G.IsDrawExit T s) (hstep : G.DefStep s s') : G.IsDrawExit T s' :=
  Nat.le_trans (G.def_pieces_noninc hstep) h

theorem drawExit_mono {T₁ T₂ : Nat} (hT : T₁ ≤ T₂) {s : G.CState}
    (h : G.IsDrawExit T₁ s) : G.IsDrawExit T₂ s :=
  Nat.le_trans h hT

theorem isDefeat_anti {T₁ T₂ : Nat} (hT : T₁ ≤ T₂) {s : G.CState}
    (h : G.IsDefeat T₂ s) : G.IsDefeat T₁ s :=
  ⟨Nat.lt_of_le_of_lt hT h.1, h.2⟩

/-!
### Part 2: Finite-Horizon & Infinite-Horizon Safety Semantics
-/

/-- Game-theoretic `k`-round safety from an **Attacker-to-move** state `s`:
    Defender has a response preventing defeat against ALL legal Attacker play
    for `k` full rounds (`2k` plies) under draw threshold `T`. -/
def SafeFromAtt (T : Nat) : Nat → G.CState → Prop
  | 0, _ => True
  | k + 1, s =>
      ∀ s₁, G.AttStep s s₁ →
        G.IsDrawExit T s₁ ∨
        (¬ G.IsDefeat T s₁ ∧ ∃ s₂, G.DefStep s₁ s₂ ∧
          (G.IsDrawExit T s₂ ∨ SafeFromAtt T k s₂))

/-- Game-theoretic safety from a **Defender-to-move** state `s` for `k` subsequent
    full rounds (`2k + 1` plies): either already in draw-exit, or Defender is not
    defeated and has a legal move reaching draw-exit or `SafeFromAtt T k`. -/
def SafeFromDef (T : Nat) (k : Nat) (s : G.CState) : Prop :=
  G.IsDrawExit T s ∨
  (¬ G.IsDefeat T s ∧ ∃ s₂, G.DefStep s s₂ ∧
    (G.IsDrawExit T s₂ ∨ G.SafeFromAtt T k s₂))

/-- Infinite-horizon safety from an Attacker-to-move state `s`:
    Defender avoids defeat for ALL finite horizons `k : Nat`. -/
def InfiniteHorizonSafeAtt (T : Nat) (s : G.CState) : Prop :=
  ∀ k : Nat, G.SafeFromAtt T k s

/-- Infinite-horizon safety from a Defender-to-move state `s`:
    Defender avoids defeat for ALL finite horizons `k : Nat`. -/
def InfiniteHorizonSafeDef (T : Nat) (s : G.CState) : Prop :=
  ∀ k : Nat, G.SafeFromDef T k s

/-- Any state already in the draw-exit zone is unconditionally infinite-horizon safe. -/
theorem infiniteHorizonSafeAtt_of_drawExit {T : Nat} {s : G.CState}
    (h : G.IsDrawExit T s) : G.InfiniteHorizonSafeAtt T s := by
  intro k
  cases k with
  | zero => trivial
  | succ k' =>
    intro s₁ hstep
    exact Or.inl (G.drawExit_att_closed h hstep)

theorem infiniteHorizonSafeDef_of_drawExit {T : Nat} {s : G.CState}
    (h : G.IsDrawExit T s) : G.InfiniteHorizonSafeDef T s :=
  fun _ => Or.inl h

/-- Monotonicity in horizon: `k₁ ≤ k₂ → SafeFromAtt T k₂ s → SafeFromAtt T k₁ s`. -/
theorem safeFromAtt_mono_horizon {T : Nat} :
    ∀ {k₁ k₂ : Nat}, k₁ ≤ k₂ → ∀ {s : G.CState},
      G.SafeFromAtt T k₂ s → G.SafeFromAtt T k₁ s
  | 0, _, _, _, _ => trivial
  | k₁ + 1, 0, hle, _, _ => by omega
  | k₁ + 1, k₂ + 1, hle, s, hsafe => by
    intro s₁ hstep
    rcases hsafe s₁ hstep with hdraw | ⟨hndef, s₂, hdef, hnext⟩
    · exact Or.inl hdraw
    · refine Or.inr ⟨hndef, s₂, hdef, ?_⟩
      rcases hnext with hdraw₂ | hsafe₂
      · exact Or.inl hdraw₂
      · exact Or.inr (safeFromAtt_mono_horizon (by omega) hsafe₂)

/-- Monotonicity in capture threshold: a stricter draw threshold `T₁ ≤ T₂`
    (e.g., 4-Captures `T₁ = 28` vs 3-Captures `T₂ = 29`) implies safety at `T₂`. -/
theorem safeFromAtt_mono_threshold {T₁ T₂ : Nat} (hT : T₁ ≤ T₂) :
    ∀ (k : Nat) {s : G.CState}, G.SafeFromAtt T₁ k s → G.SafeFromAtt T₂ k s
  | 0, _, _ => trivial
  | k + 1, s, hsafe => by
    intro s₁ hstep
    rcases hsafe s₁ hstep with hdraw | ⟨hndef, s₂, hdef, hnext⟩
    · exact Or.inl (G.drawExit_mono hT hdraw)
    · refine Or.inr ⟨fun hdef₂ => hndef (G.isDefeat_anti hT hdef₂), s₂, hdef, ?_⟩
      rcases hnext with hdraw₂ | hsafe₂
      · exact Or.inl (G.drawExit_mono hT hdraw₂)
      · exact Or.inr (safeFromAtt_mono_threshold hT k hsafe₂)

theorem infiniteHorizonSafeAtt_mono_threshold {T₁ T₂ : Nat} (hT : T₁ ≤ T₂)
    {s : G.CState} (h : G.InfiniteHorizonSafeAtt T₁ s) :
    G.InfiniteHorizonSafeAtt T₂ s :=
  fun k => G.safeFromAtt_mono_threshold hT k (h k)

theorem infiniteHorizonSafeDef_mono_threshold {T₁ T₂ : Nat} (hT : T₁ ≤ T₂)
    {s : G.CState} (h : G.InfiniteHorizonSafeDef T₁ s) :
    G.InfiniteHorizonSafeDef T₂ s := by
  intro k
  rcases h k with hdraw | ⟨hndef, s₂, hdef, hnext⟩
  · exact Or.inl (G.drawExit_mono hT hdraw)
  · refine Or.inr ⟨fun hdef₂ => hndef (G.isDefeat_anti hT hdef₂), s₂, hdef, ?_⟩
    rcases hnext with hdraw₂ | hsafe₂
    · exact Or.inl (G.drawExit_mono hT hdraw₂)
    · exact Or.inr (G.safeFromAtt_mono_threshold hT k hsafe₂)

/-!
### Part 2B: Explicit Concrete Defender Policy & Adversarial Win-Tree Negation
-/

/-- Explicit concrete memoryless Defender strategy mapping a Defender-to-move
    state to its prescribed reply (or `none` if undefined). -/
abbrev ConcretePolicy := G.CState → Option G.CState

/-- Inductive predicate: Attacker can defeat Defender's explicit policy `σ`
    (either by checkmating Defender before draw threshold `T`, OR by forcing `σ`
    into an undefined or illegal move) within `k` rounds from Attacker-to-move `s`. -/
def AttackerWinsAgainst (T : Nat) (σ : G.ConcretePolicy) : Nat → G.CState → Prop
  | 0, _ => False
  | k + 1, s =>
      ∃ s₁, G.AttStep s s₁ ∧ ¬ G.IsDrawExit T s₁ ∧
        (G.IsDefeat T s₁ ∨
          match σ s₁ with
          | none => True
          | some s₂ =>
              ¬ G.DefStep s₁ s₂ ∨
              (¬ G.IsDrawExit T s₂ ∧ AttackerWinsAgainst T σ k s₂))

/-- Soundness bridge: if Attacker can NEVER win against Defender's explicit
    policy `σ` within `k` rounds, then `SafeFromAtt T k s` holds. -/
theorem strategy_sound_imp_safeFromAtt {T : Nat} {σ : G.ConcretePolicy} :
    ∀ (k : Nat) {s : G.CState},
      ¬ G.AttackerWinsAgainst T σ k s → G.SafeFromAtt T k s
  | 0, _, _ => trivial
  | k + 1, s, hnowin => by
    intro s₁ hstep
    by_cases hdraw₁ : G.IsDrawExit T s₁
    · exact Or.inl hdraw₁
    · right
      have hndef : ¬ G.IsDefeat T s₁ := fun hdef =>
        hnowin ⟨s₁, hstep, hdraw₁, Or.inl hdef⟩
      cases hpol : σ s₁ with
      | none =>
        exfalso
        exact hnowin ⟨s₁, hstep, hdraw₁, Or.inr (by simp [hpol])⟩
      | some s₂ =>
        have hdef₂ : G.DefStep s₁ s₂ := by
          by_cases h : G.DefStep s₁ s₂
          · exact h
          · exfalso
            exact hnowin ⟨s₁, hstep, hdraw₁, Or.inr (by simp [hpol, h])⟩
        refine ⟨hndef, s₂, hdef₂, ?_⟩
        by_cases hdraw₂ : G.IsDrawExit T s₂
        · exact Or.inl hdraw₂
        · right
          apply strategy_sound_imp_safeFromAtt k
          intro hwin_next
          exact hnowin ⟨s₁, hstep, hdraw₁, Or.inr (by simp [hpol]; exact Or.inr ⟨hdraw₂, hwin_next⟩)⟩

theorem strategy_infinite_sound_imp_safe {T : Nat} {σ : G.ConcretePolicy} {s : G.CState}
    (h : ∀ k : Nat, ¬ G.AttackerWinsAgainst T σ k s) :
    G.InfiniteHorizonSafeAtt T s :=
  fun k => G.strategy_sound_imp_safeFromAtt k (h k)

/-!
### Part 3: Concrete Closed Invariant Theorems
-/

/-- A concrete closed safety invariant `I` on Attacker-to-move states:
    for every `s ∈ I` and every legal Attacker move `s → s₁`, either `s₁` hits
    the draw-exit threshold `T`, OR Defender is not checkmated at `s₁` and has
    a legal response `s₁ → s₂` hitting either `IsDrawExit T` or returning to `I`. -/
structure ConcreteInvariant (T : Nat) where
  I : G.CState → Prop
  closed : ∀ {s s₁ : G.CState},
    I s → G.AttStep s s₁ →
      G.IsDrawExit T s₁ ∨
      (¬ G.IsDefeat T s₁ ∧ ∃ s₂, G.DefStep s₁ s₂ ∧ (G.IsDrawExit T s₂ ∨ I s₂))

/-- **Concrete Closed Invariant Infinite-Horizon Theorem:**
    Every state in a closed concrete invariant `inv.I` avoids defeat for ALL
    finite horizons `k : Nat`. -/
theorem concreteInvariant_infinite_horizon {T : Nat} (inv : G.ConcreteInvariant T) :
    ∀ (k : Nat) {s : G.CState}, inv.I s → G.SafeFromAtt T k s
  | 0, _, _ => trivial
  | k + 1, s, hs => by
    intro s₁ hstep
    rcases inv.closed hs hstep with hdraw | ⟨hndef, s₂, hdef, hnext⟩
    · exact Or.inl hdraw
    · refine Or.inr ⟨hndef, s₂, hdef, ?_⟩
      rcases hnext with hdraw₂ | hs₂
      · exact Or.inl hdraw₂
      · exact Or.inr (concreteInvariant_infinite_horizon inv k hs₂)

/-- Policy-equipped concrete closed invariant (`σ : ConcretePolicy`). -/
structure ConcretePolicyInvariant (T : Nat) where
  I : G.CState → Prop
  σ : G.ConcretePolicy
  closed : ∀ {s s₁ : G.CState},
    I s → G.AttStep s s₁ →
      G.IsDrawExit T s₁ ∨
      (¬ G.IsDefeat T s₁ ∧ ∃ s₂, σ s₁ = some s₂ ∧ G.DefStep s₁ s₂ ∧
        (G.IsDrawExit T s₂ ∨ I s₂))

/-- Explicit policy soundness over ALL finite horizons `k : Nat`. -/
theorem concretePolicyInvariant_strategy_sound {T : Nat}
    (inv : G.ConcretePolicyInvariant T) :
    ∀ (k : Nat) {s : G.CState}, inv.I s → ¬ G.AttackerWinsAgainst T inv.σ k s
  | 0, _, _, h => h
  | k + 1, s, hs, ⟨s₁, hstep, hndraw₁, hbad⟩ => by
    rcases inv.closed hs hstep with hdraw₁ | ⟨hndef, s₂, hpol, hdef, hnext⟩
    · exact hndraw₁ hdraw₁
    · rcases hbad with hdefeat | hbad₂
      · exact hndef hdefeat
      · rw [hpol] at hbad₂
        rcases hbad₂ with hnotdef | ⟨hndraw₂, hwin₂⟩
        · exact hnotdef hdef
        · rcases hnext with hdraw₂ | hs₂
          · exact hndraw₂ hdraw₂
          · exact concretePolicyInvariant_strategy_sound inv k hs₂ hwin₂

end SafetyGame

/-!
### Part 4: Sound Abstract-Interpretation & Coarsening BFS Invariant
(Exact Formal Backbone of `t12` 730-State Three-Captures & `t34` Four-Captures)
-/

/-- Abstract interpretation domain over concrete game `G`:
    - `AState`: abstract defender state (e.g., `(men, white_pieces, must_black, forbid_black)`)
    - `γ a c`: concrete board `c` satisfies abstract constraints `a`
    - `coarsen a`: sound over-approximation (e.g., dropping `forbid_black` constraints,
      which ONLY enlarges `γ` and therefore ONLY strengthens the attacker!). -/
structure AbstractDomain (G : SafetyGame) where
  AState : Type
  γ : AState → G.CState → Prop
  coarsen : AState → AState
  coarsen_sound : ∀ a c, γ a c → γ (coarsen a) c

/-- Explicit monotonicity law: weakening constraints (`γ a ⊆ γ a'`) strictly
    strengthens the adversary (every concrete position & attacker move checked
    under `a'` automatically covers `a`). -/
theorem abstract_coarsening_strengthens_adversary
    {G : SafetyGame} (D : AbstractDomain G) {a a' : D.AState}
    (hsub : ∀ c, D.γ a c → D.γ a' c)
    {P : G.CState → Prop}
    (hstrong : ∀ c, D.γ a' c → P c) :
    ∀ c, D.γ a c → P c :=
  fun c hc => hstrong c (hsub c hc)

/-- **Finite Closed Abstract-Interpretation Invariant BFS Certificate (`t12` / `t34`):**
    Captures the EXACT structure verified by `verify_invariant.py` (`730` states in
    Mode 1, `0` failures across `1,450,955` transitions) and `verify4_abstract.cpp`:
    - `states : List D.AState`: explicit FINITE closed set `I` of abstract states.
    - `policy : D.AState → G.CState → Option G.CState`: Defender's response policy
      indexed by the current abstract state `a ∈ states`.
    - `closed`: for EVERY `a ∈ states`, EVERY concrete board `c` covered by `a`
      (`D.γ a c`), and EVERY legal Attacker move `G.AttStep c c₁`:
      either `c₁` exits into the capture-budget draw zone (`IsDrawExit T c₁`), OR
      Defender is not checkmated at `c₁` and `policy a c₁ = some c₂` is a legal
      Defender move `G.DefStep c₁ c₂` such that either `c₂` exits into `IsDrawExit T`
      (e.g., Defender captures to trigger immediate draw!) OR there exists a raw
      post-state `a_raw` covering `c₂` whose coarsening `D.coarsen a_raw` lies
      inside the finite closed list `states`! -/
structure ClosedAbstractBFS (G : SafetyGame) (D : AbstractDomain G) (T : Nat) where
  states : List D.AState
  policy : D.AState → G.CState → Option G.CState
  closed : ∀ {a : D.AState}, a ∈ states →
    ∀ {c c₁ : G.CState}, D.γ a c → G.AttStep c c₁ →
      G.IsDrawExit T c₁ ∨
      (¬ G.IsDefeat T c₁ ∧
        ∃ c₂, policy a c₁ = some c₂ ∧ G.DefStep c₁ c₂ ∧
          (G.IsDrawExit T c₂ ∨
            ∃ a_raw : D.AState, D.γ a_raw c₂ ∧ D.coarsen a_raw ∈ states))

/-- Any finite `ClosedAbstractBFS` induces a concrete closed invariant on the
    union `⋃_{a ∈ bfs.states} γ(a)`. -/
def ClosedAbstractBFS.toConcreteInvariant
    {G : SafetyGame} {D : AbstractDomain G} {T : Nat}
    (bfs : ClosedAbstractBFS G D T) : G.ConcreteInvariant T where
  I c := ∃ a ∈ bfs.states, D.γ a c
  closed := by
    rintro c c₁ ⟨a, ha_mem, hγ⟩ hstep
    rcases bfs.closed ha_mem hγ hstep with hdraw₁ | ⟨hndef, c₂, _, hdef, hnext⟩
    · exact Or.inl hdraw₁
    · refine Or.inr ⟨hndef, c₂, hdef, ?_⟩
      rcases hnext with hdraw₂ | ⟨a_raw, hγ_raw, hcoarse_mem⟩
      · exact Or.inl hdraw₂
      · exact Or.inr ⟨D.coarsen a_raw, hcoarse_mem, D.coarsen_sound a_raw c₂ hγ_raw⟩

/-- **Main Abstract Invariant BFS Infinite-Horizon Soundness Theorem (`t12` & `t34`):**
    If a finite list `bfs.states` of abstract states satisfies `ClosedAbstractBFS G D T`,
    then for EVERY abstract state `a ∈ bfs.states` and EVERY concrete board `c`
    matching `a` (`D.γ a c`), Defender avoids defeat for **ALL finite horizons `k : Nat`**! -/
theorem abstractBFS_infinite_horizon
    {G : SafetyGame} {D : AbstractDomain G} {T : Nat}
    (bfs : ClosedAbstractBFS G D T)
    {a : D.AState} (ha : a ∈ bfs.states)
    {c : G.CState} (hγ : D.γ a c) :
    G.InfiniteHorizonSafeAtt T c :=
  fun k => G.concreteInvariant_infinite_horizon bfs.toConcreteInvariant k ⟨a, ha, hγ⟩

/-- **Abstract-State-Guided Stateful Strategy Execution:**
    Attacker can defeat the explicit abstract-state-guided policy `bfs.policy`
    starting from `(a, c)` within `k` rounds (either by checkmating Defender,
    forcing an undefined/illegal reply, or escaping the closed invariant `bfs.states`). -/
def AttackerWinsAgainstBFS
    {G : SafetyGame} {D : AbstractDomain G} {T : Nat}
    (bfs : ClosedAbstractBFS G D T) : Nat → D.AState → G.CState → Prop
  | 0, _, _ => False
  | k + 1, a, c =>
      ∃ c₁, G.AttStep c c₁ ∧ ¬ G.IsDrawExit T c₁ ∧
        (G.IsDefeat T c₁ ∨
          match bfs.policy a c₁ with
          | none => True
          | some c₂ =>
              ¬ G.DefStep c₁ c₂ ∨
              (¬ G.IsDrawExit T c₂ ∧
                ∀ a' ∈ bfs.states, D.γ a' c₂ → AttackerWinsAgainstBFS bfs k a' c₂))

/-- **Explicit Abstract-Policy Soundness Over ALL Finite Horizons `k : Nat`:**
    Starting from ANY `a ∈ bfs.states` and concrete `c` with `D.γ a c`, Attacker
    can NEVER defeat `bfs.policy` at ANY horizon `k : Nat` (every legal non-draw-exit
    move receives a legal non-mated reply returning either to `IsDrawExit T` or to
    an abstract state `a' ∈ bfs.states` covering the concrete post-state!). -/
theorem abstractBFS_stateful_strategy_sound
    {G : SafetyGame} {D : AbstractDomain G} {T : Nat}
    (bfs : ClosedAbstractBFS G D T) :
    ∀ (k : Nat) {a : D.AState} {c : G.CState},
      a ∈ bfs.states → D.γ a c → ¬ AttackerWinsAgainstBFS bfs k a c
  | 0, _, _, _, _, h => h
  | k + 1, a, c, ha, hγ, ⟨c₁, hstep, hndraw₁, hbad⟩ => by
    rcases bfs.closed ha hγ hstep with hdraw₁ | ⟨hndef, c₂, hpol, hdef, hnext⟩
    · exact hndraw₁ hdraw₁
    · rcases hbad with hdefeat | hbad₂
      · exact hndef hdefeat
      · rw [hpol] at hbad₂
        rcases hbad₂ with hnotdef | ⟨hndraw₂, hall⟩
        · exact hnotdef hdef
        · rcases hnext with hdraw₂ | ⟨a_raw, hγ_raw, hcoarse_mem⟩
          · exact hndraw₂ hdraw₂
          · exact abstractBFS_stateful_strategy_sound bfs k hcoarse_mem
              (D.coarsen_sound a_raw c₂ hγ_raw)
              (hall (D.coarsen a_raw) hcoarse_mem (D.coarsen_sound a_raw c₂ hγ_raw))

/-!
### Part 5: Finite Opening Tree + Abstract Invariant BFS End-to-End Composition
(Exact Formal Backbone of `Verify.py` [depth `≤ 16`] + `verify_invariant.py` / `verify4_abstract.cpp`)
-/

/-- Bounded-depth opening certificate from an **Attacker-to-move** state `s`
    at remaining opening-tree depth `d : Nat`:
    - `drawExit`: capture budget already exhausted (`pieces s ≤ T`),
    - `handoff`: state matches a certified handoff shape `a ∈ bfs.states` (`D.γ a s`),
    - `branch`: at depth `d + 1`, every legal Attacker reply `s → s₁` either hits
      `IsDrawExit T` or receives a legal Defender reply landing in a valid
      depth-`d` subtree. -/
def ValidOpeningAtt
    (G : SafetyGame) (D : AbstractDomain G) (T : Nat)
    (bfs : ClosedAbstractBFS G D T) : Nat → G.CState → Prop
  | 0, s =>
      G.IsDrawExit T s ∨ (∃ a ∈ bfs.states, D.γ a s)
  | d + 1, s =>
      G.IsDrawExit T s ∨
      (∃ a ∈ bfs.states, D.γ a s) ∨
      (∀ s₁, G.AttStep s s₁ →
        G.IsDrawExit T s₁ ∨
        (¬ G.IsDefeat T s₁ ∧ ∃ s₂, G.DefStep s₁ s₂ ∧ ValidOpeningAtt G D T bfs d s₂))

/-- Bounded-depth opening certificate from a **Defender-to-move** state `s`
    at remaining opening-tree depth `d : Nat`:
    either already in `IsDrawExit T s`, OR Defender is not checkmated and plays
    a legal move `G.DefStep s s₂` reaching a valid `ValidOpeningAtt` state at depth `d`. -/
def ValidOpeningDef
    (G : SafetyGame) (D : AbstractDomain G) (T : Nat)
    (bfs : ClosedAbstractBFS G D T) (d : Nat) (s : G.CState) : Prop :=
  G.IsDrawExit T s ∨
  (¬ G.IsDefeat T s ∧ ∃ s₂, G.DefStep s s₂ ∧ ValidOpeningAtt G D T bfs d s₂)

/-- **End-to-End Opening Tree + Abstract Invariant BFS Soundness (Attacker-to-move):**
    Composing ANY finite-depth opening tree (`ValidOpeningAtt` of depth `d`) whose
    non-draw leaves hand off into a closed finite abstract invariant BFS
    (`ClosedAbstractBFS G D T`) yields **infinite-horizon safety** (`∀ k, SafeFromAtt T k s`)! -/
theorem opening_plus_abstractBFS_infinite_horizon_att
    {G : SafetyGame} {D : AbstractDomain G} {T : Nat}
    (bfs : ClosedAbstractBFS G D T) :
    ∀ (d : Nat) {s : G.CState},
      ValidOpeningAtt G D T bfs d s → G.InfiniteHorizonSafeAtt T s
  | 0, s, hval => by
    rcases hval with hdraw | ⟨a, ha, hγ⟩
    · exact G.infiniteHorizonSafeAtt_of_drawExit hdraw
    · exact abstractBFS_infinite_horizon bfs ha hγ
  | d + 1, s, hval => by
    rcases hval with hdraw | ⟨a, ha, hγ⟩ | hbranch
    · exact G.infiniteHorizonSafeAtt_of_drawExit hdraw
    · exact abstractBFS_infinite_horizon bfs ha hγ
    · intro k
      cases k with
      | zero => trivial
      | succ k' =>
        intro s₁ hstep
        rcases hbranch s₁ hstep with hdraw₁ | ⟨hndef, s₂, hdef, hsub⟩
        · exact Or.inl hdraw₁
        · refine Or.inr ⟨hndef, s₂, hdef, ?_⟩
          exact Or.inr (opening_plus_abstractBFS_infinite_horizon_att bfs d hsub k')

/-- **End-to-End Opening Tree + Abstract Invariant BFS Soundness (Defender-to-move):**
    Applies directly to White defending from the standard White-first starting position! -/
theorem opening_plus_abstractBFS_infinite_horizon_def
    {G : SafetyGame} {D : AbstractDomain G} {T : Nat}
    (bfs : ClosedAbstractBFS G D T)
    {d : Nat} {s : G.CState}
    (hval : ValidOpeningDef G D T bfs d s) :
    G.InfiniteHorizonSafeDef T s := by
  rcases hval with hdraw | ⟨hndef, s₂, hdef, hsub⟩
  · exact G.infiniteHorizonSafeDef_of_drawExit hdraw
  · intro k
    exact Or.inr ⟨hndef, s₂, hdef,
      Or.inr (opening_plus_abstractBFS_infinite_horizon_att bfs d hsub k)⟩

/-!
### Part 6: Color-Mirror Symmetry (`Verify.py` Both-Colors-Defending Transfer)
& Three-Captures (`T = 29`) / Four-Captures (`T = 28`) Specializations
-/

/-- Mirror symmetry connecting White-defending (`G_white`) and Black-defending
    (`G_black`) on the same underlying chess positions (`t12_audit_3cap.md` §1.2):
    a bijection `J : G_black.CState → G_white.CState` swapping colors preserves
    material count, legal moves, and checkmate, mapping standard White-first
    `startPos` (where White attacks Black) to `startBlack` (where Black attacks White). -/
structure DefenseSymmetry (G_white G_black : SafetyGame) where
  J : G_black.CState → G_white.CState
  J_inv : G_white.CState → G_black.CState
  J_left_inv : ∀ s, J_inv (J s) = s
  J_right_inv : ∀ s, J (J_inv s) = s
  J_pieces : ∀ s, G_white.pieces (J s) = G_black.pieces s
  J_attStep : ∀ {s s'}, G_black.AttStep s s' → G_white.AttStep (J s) (J s')
  J_defStep_inv : ∀ {s s'}, G_white.DefStep s s' → G_black.DefStep (J_inv s) (J_inv s')
  J_checkmate : ∀ s, G_white.isDefCheckmated (J s) ↔ G_black.isDefCheckmated s

/-- Mirror-transport lemma: infinite-horizon safety for `G_white` at `J s`
    transfers verbatim to infinite-horizon safety for `G_black` at `s`. -/
theorem mirror_transfer_safeFromAtt
    {G_white G_black : SafetyGame} (sym : DefenseSymmetry G_white G_black) {T : Nat} :
    ∀ (k : Nat) {s : G_black.CState},
      G_white.SafeFromAtt T k (sym.J s) → G_black.SafeFromAtt T k s
  | 0, _, _ => trivial
  | k + 1, s, hsafe => by
    intro s₁ hstep
    rcases hsafe (sym.J s₁) (sym.J_attStep hstep) with hdraw₁ | ⟨hndef, w₂, hdef, hnext⟩
    · left
      unfold SafetyGame.IsDrawExit at hdraw₁ ⊢
      rwa [sym.J_pieces] at hdraw₁
    · right
      have hndef_b : ¬ G_black.IsDefeat T s₁ := by
        intro ⟨hgt, hm⟩
        exact hndef ⟨by rw [sym.J_pieces]; exact hgt, (sym.J_checkmate s₁).mpr hm⟩
      have hdef_b : G_black.DefStep s₁ (sym.J_inv w₂) := by
        have h1 := sym.J_defStep_inv hdef
        rwa [sym.J_left_inv] at h1
      refine ⟨hndef_b, sym.J_inv w₂, hdef_b, ?_⟩
      rcases hnext with hdraw₂ | hsafe₂
      · left
        unfold SafetyGame.IsDrawExit at hdraw₂ ⊢
        have hp := sym.J_pieces (sym.J_inv w₂)
        rw [sym.J_right_inv] at hp
        omega
      · right
        apply mirror_transfer_safeFromAtt sym k
        rwa [sym.J_right_inv]

/-- **Both-Colors-Defending Transfer Theorem (`t12_audit_3cap.md` §1.2):**
    If White defending from standard White-first `startWhite` (`start == '-'`)
    AND White defending from mirrored Black-first `J(startPos)` (`start != '-'`)
    are BOTH certified by finite opening trees handing off to a closed finite
    abstract invariant BFS (`ClosedAbstractBFS G_white D T`), then from the
    standard White-first starting array:
    1. **White** avoids checkmate at `pieces > T` for ALL finite horizons `k : Nat`, AND
    2. **Black** avoids checkmate at `pieces > T` for ALL finite horizons `k : Nat`! -/
theorem both_colors_defense_of_mirror
    {G_white G_black : SafetyGame} (sym : DefenseSymmetry G_white G_black)
    {D : AbstractDomain G_white} {T : Nat}
    (bfs : ClosedAbstractBFS G_white D T)
    {d₁ d₂ : Nat} {startW : G_white.CState} {startB : G_black.CState}
    (hWhite : ValidOpeningDef G_white D T bfs d₁ startW)
    (hBlackMirrored : ValidOpeningAtt G_white D T bfs d₂ (sym.J startB)) :
    G_white.InfiniteHorizonSafeDef T startW ∧
    G_black.InfiniteHorizonSafeAtt T startB :=
  ⟨opening_plus_abstractBFS_infinite_horizon_def bfs hWhite,
   fun k => mirror_transfer_safeFromAtt sym k
     (opening_plus_abstractBFS_infinite_horizon_att bfs d₂ hBlackMirrored k)⟩

/-- **Three-Captures Formal Backbone (`T = 29`, `t12_audit_3cap.md`):**
    Prevents checkmate with `32, 31, 30` men left (immediate draw at capture 3 = `≤ 29` men)
    for ALL finite horizons `k : Nat`, for both colors. -/
theorem threeCaptures_both_colors_infinite_horizon
    {G_white G_black : SafetyGame} (sym : DefenseSymmetry G_white G_black)
    {D : AbstractDomain G_white}
    (bfs : ClosedAbstractBFS G_white D 29)
    {d₁ d₂ : Nat} {startW : G_white.CState} {startB : G_black.CState}
    (hWhite : ValidOpeningDef G_white D 29 bfs d₁ startW)
    (hBlackMirrored : ValidOpeningAtt G_white D 29 bfs d₂ (sym.J startB)) :
    G_white.InfiniteHorizonSafeDef 29 startW ∧
    G_black.InfiniteHorizonSafeAtt 29 startB :=
  both_colors_defense_of_mirror sym bfs hWhite hBlackMirrored

/-- **Four-Captures Formal Backbone (`T = 28`, `t34_four_captures`):**
    Prevents checkmate with `32, 31, 30, 29` men left (immediate draw at capture 4 = `≤ 28` men)
    for ALL finite horizons `k : Nat`, for both colors, AND strictly implies Three-Captures! -/
theorem fourCaptures_both_colors_and_implies_threeCaptures
    {G_white G_black : SafetyGame} (sym : DefenseSymmetry G_white G_black)
    {D : AbstractDomain G_white}
    (bfs : ClosedAbstractBFS G_white D 28)
    {d₁ d₂ : Nat} {startW : G_white.CState} {startB : G_black.CState}
    (hWhite : ValidOpeningDef G_white D 28 bfs d₁ startW)
    (hBlackMirrored : ValidOpeningAtt G_white D 28 bfs d₂ (sym.J startB)) :
    (G_white.InfiniteHorizonSafeDef 28 startW ∧ G_black.InfiniteHorizonSafeAtt 28 startB) ∧
    (G_white.InfiniteHorizonSafeDef 29 startW ∧ G_black.InfiniteHorizonSafeAtt 29 startB) := by
  have h4 := both_colors_defense_of_mirror sym bfs hWhite hBlackMirrored
  exact ⟨h4,
    G_white.infiniteHorizonSafeDef_mono_threshold (by decide) h4.1,
    G_black.infiniteHorizonSafeAtt_mono_threshold (by decide) h4.2⟩

/-!
### Part 7: Non-Vacuity Witness (Concrete Inhabited Safety Game & Closed Abstract BFS)
-/

section NonVacuityWitness

/-- Concrete states `(men, phase)` modeling a 32-to-29-man capture-budget shell:
    - `phase = 0`: start (32 men, Defender moves to shell `phase = 1`)
    - `phase = 1`: safe waiting shell (Defender's rook oscillates `1 ↔ 2` on quiet moves,
      or captures on `phase = 3` dropping `men` by 1)
    - `phase = 2`: alternate safe shell
    - `phase = 3`: attacker threat square (`men` unchanged, Defender captures back `men → men - 1`) -/
structure ToyState where
  men : Nat
  phase : Nat
  deriving DecidableEq, Repr

def toyAttStep (s s' : ToyState) : Prop :=
  (s.phase = 1 ∨ s.phase = 2) ∧
  ((s'.men = s.men ∧ (s'.phase = 1 ∨ s'.phase = 2 ∨ s'.phase = 3)) ∨
   (s'.men + 1 = s.men ∧ s'.phase = 1))

def toyDefStep (s s' : ToyState) : Prop :=
  (s.phase = 0 ∧ s'.men = s.men ∧ s'.phase = 1) ∨
  (s.phase = 1 ∧ s'.men = s.men ∧ s'.phase = 2) ∨
  (s.phase = 2 ∧ s'.men = s.men ∧ s'.phase = 1) ∨
  (s.phase = 3 ∧ s'.men + 1 = s.men ∧ s'.phase = 1)

def toySafetyGame : SafetyGame where
  CState := ToyState
  pieces := fun s => s.men
  AttStep := toyAttStep
  DefStep := toyDefStep
  isDefCheckmated := fun s => s.phase ≥ 4
  att_pieces_noninc := by
    intro s s' ⟨_, h⟩
    rcases h with ⟨hm, _⟩ | ⟨hm, _⟩ <;> omega
  def_pieces_noninc := by
    intro s s' h
    rcases h with ⟨_, hm, _⟩ | ⟨_, hm, _⟩ | ⟨_, hm, _⟩ | ⟨_, hm, _⟩ <;> omega
  defStep_not_checkmated := by
    intro s s' h hm
    rcases h with ⟨hp, _⟩ | ⟨hp, _⟩ | ⟨hp, _⟩ | ⟨hp, _⟩ <;> omega

/-- Abstract states forgetting `phase ∈ {1, 2}` and tracking only `men ∈ {32, 31, 30}`. -/
inductive ToyAbs where
  | m32
  | m31
  | m30
  deriving DecidableEq, Repr

def ToyAbs.toNat : ToyAbs → Nat
  | .m32 => 32
  | .m31 => 31
  | .m30 => 30

def toyDomain : AbstractDomain toySafetyGame where
  AState := ToyAbs
  γ := fun a s => s.men = a.toNat ∧ (s.phase = 1 ∨ s.phase = 2)
  coarsen := id
  coarsen_sound := fun _ _ h => h

def toyPolicy (_ : ToyAbs) (s : ToyState) : Option ToyState :=
  match s.phase with
  | 1 => some ⟨s.men, 2⟩
  | 2 => some ⟨s.men, 1⟩
  | 3 => some ⟨s.men - 1, 1⟩
  | _ => none

/-- Finite 3-state closed abstract BFS (`[m32, m31, m30]`) certifying Three-Captures (`T = 29`). -/
def toyBFS : ClosedAbstractBFS toySafetyGame toyDomain 29 where
  states := [ToyAbs.m32, ToyAbs.m31, ToyAbs.m30]
  policy := toyPolicy
  closed := by
    intro a ha c c₁ ⟨hmen, _⟩ ⟨_, hatt⟩
    rcases hatt with ⟨hm₁, hp₁⟩ | ⟨hm₁, hp₁⟩
    · right
      rcases hp₁ with hp1 | hp2 | hp3
      · refine ⟨by intro ⟨_, hm⟩; dsimp [toySafetyGame] at hm; omega,
                ⟨c₁.men, 2⟩, by dsimp [toyPolicy]; rw [hp1]; rfl,
                Or.inr (Or.inl ⟨hp1, rfl, rfl⟩),
                Or.inr ⟨a, ⟨by dsimp; omega, Or.inr rfl⟩, ha⟩⟩
      · refine ⟨by intro ⟨_, hm⟩; dsimp [toySafetyGame] at hm; omega,
                ⟨c₁.men, 1⟩, by dsimp [toyPolicy]; rw [hp2]; rfl,
                Or.inr (Or.inr (Or.inl ⟨hp2, rfl, rfl⟩)),
                Or.inr ⟨a, ⟨by dsimp; omega, Or.inl rfl⟩, ha⟩⟩
      · refine ⟨by intro ⟨_, hm⟩; dsimp [toySafetyGame] at hm; omega,
                ⟨c₁.men - 1, 1⟩, by dsimp [toyPolicy]; rw [hp3]; rfl,
                Or.inr (Or.inr (Or.inr ⟨hp3, by cases a <;> dsimp [ToyAbs.toNat] at hmen ⊢ <;> omega, rfl⟩)), ?_⟩
        cases a with
        | m32 => exact Or.inr ⟨ToyAbs.m31, ⟨by dsimp [ToyAbs.toNat] at hmen ⊢; omega, Or.inl rfl⟩,
                   List.mem_cons_of_mem _ (List.mem_cons_self ..)⟩
        | m31 => exact Or.inr ⟨ToyAbs.m30, ⟨by dsimp [ToyAbs.toNat] at hmen ⊢; omega, Or.inl rfl⟩,
                   List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_self ..))⟩
        | m30 => exact Or.inl (by unfold SafetyGame.IsDrawExit; dsimp [toySafetyGame, ToyAbs.toNat] at hmen ⊢; omega)
    · cases a with
      | m32 =>
        right
        refine ⟨by intro ⟨_, hm⟩; dsimp [toySafetyGame] at hm; omega,
                ⟨c₁.men, 2⟩, by dsimp [toyPolicy]; rw [hp₁]; rfl,
                Or.inr (Or.inl ⟨hp₁, rfl, rfl⟩),
                Or.inr ⟨ToyAbs.m31, ⟨by dsimp [ToyAbs.toNat] at hmen ⊢; omega, Or.inr rfl⟩,
                  List.mem_cons_of_mem _ (List.mem_cons_self ..)⟩⟩
      | m31 =>
        right
        refine ⟨by intro ⟨_, hm⟩; dsimp [toySafetyGame] at hm; omega,
                ⟨c₁.men, 2⟩, by dsimp [toyPolicy]; rw [hp₁]; rfl,
                Or.inr (Or.inl ⟨hp₁, rfl, rfl⟩),
                Or.inr ⟨ToyAbs.m30, ⟨by dsimp [ToyAbs.toNat] at hmen ⊢; omega, Or.inr rfl⟩,
                  List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_self ..))⟩⟩
      | m30 =>
        left
        unfold SafetyGame.IsDrawExit; dsimp [toySafetyGame, ToyAbs.toNat] at hmen ⊢; omega

/-- End-to-end non-vacuity demonstration: opening step `⟨32, 0⟩ → ⟨32, 1⟩` hands off
    into `toyBFS` (`[m32, m31, m30]`), proving infinite-horizon safety at `T = 29`! -/
theorem toySafety_infinite_horizon_demo :
    toySafetyGame.InfiniteHorizonSafeDef 29 ⟨32, 0⟩ := by
  have hopen : ValidOpeningDef toySafetyGame toyDomain 29 toyBFS 0 ⟨32, 0⟩ := by
    right
    refine ⟨by intro ⟨_, hm⟩; dsimp [toySafetyGame] at hm; omega,
            ⟨32, 1⟩, Or.inl ⟨rfl, rfl, rfl⟩,
            Or.inr ⟨ToyAbs.m32, List.mem_cons_self .., ⟨rfl, Or.inl rfl⟩⟩⟩
  exact opening_plus_abstractBFS_infinite_horizon_def toyBFS hopen

end NonVacuityWitness

end InvariantDefense

end Checkmate
