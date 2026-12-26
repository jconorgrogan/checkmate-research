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
  exact Nat.not_lt_of_ge h hgt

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

/-!
### Part 8. Conditional fortress safety for an abstract alternating game

The caller supplies the two step relations, defeat predicate, closed safe exits,
and clock resets. A `ClosedFortressCert` excludes every finite winning path
(and every history-dependent attacker strategy) against its policy from any
certified member state; explicit non-empty seed membership is carried separately
(e.g., via `SeededFortress`).

The guarded predicates `FideAttackerWins` and `FideAttackerWinsDef` impose
mandatory cutoffs on non-mating arrivals using one unified strictly-prior
history convention (`hist` lists strictly prior states newest-first, excluding
the current state; `FideAttackerWins` assumes the attacker root is live, while
`FideAttackerWinsDef` checks cutoffs on arrival at the defender root and records
it before continuing). Erasing these guards preserves a winning path; the
`(100, 3)` and `(150, 5)` clauses in `closedFortress_master_fide_safety` are
parameter settings. Optional draw-claim protocols, initial-history legality, and
formal links to `FideEpochVacuity`, `FideValueVacuity`, or `Checkmate.Chess.Rules`
are outside this module.

The executable example `miniKQvsKRP` is an abstract 7-vertex graph (not actual
chess positions) with a certified safe policy (`miniKQvsKRP_cert_valid`,
`miniKQvsKRP_master_safety`) and a legal two-ply blunder witness
(`miniKQvsKRP_bad_policy_loses`). Full-board move generation, seed membership,
and exported JSON fortress certificates require separate validation.

All explicitly authored Part 8 declarations and theorems (including
`SafetyGame.toDefeatFortressGame`) use zero axioms; compiler-generated `mk.injEq`
theorems use `propext`, and earlier Parts 1–7 use standard Lean axioms.
-/

section FideFortressCertificate

/-- General two-player alternating chess-like game with an abstract atomic safe-exit
    predicate `IsSafeExit` (e.g., `WhiteCheckmated ∨ Stalemate ∨ WhiteBareKing`)
    and a quiet-clock reset predicate `isReset` (pawn move or capture). -/
structure FortressGame where
  State : Type
  AttStep : State → State → Prop
  DefStep : State → State → Prop
  isDefCheckmated : State → Prop
  IsSafeExit : State → Prop
  isReset : State → State → Bool
  safeExit_not_checkmated : ∀ {s}, IsSafeExit s → ¬ isDefCheckmated s
  safeExit_att_closed : ∀ {s s'}, IsSafeExit s → AttStep s s' → IsSafeExit s'
  safeExit_def_closed : ∀ {s s'}, IsSafeExit s → DefStep s s' → IsSafeExit s'
  defStep_not_checkmated : ∀ {s s'}, DefStep s s' → ¬ isDefCheckmated s

/-- Exact clean embedding of Wave-3 capture-budget `SafetyGame` at threshold `T` into
    `FortressGame` (`IsSafeExit := IsDrawExit T`, defeat := `IsDefeat T`, reset iff piece count drops),
    so `IsDrawExit T` unconditionally excludes defeat with zero extra hypotheses! -/
def SafetyGame.toDefeatFortressGame (G : SafetyGame) (T : Nat) : FortressGame where
  State := G.CState
  AttStep := G.AttStep
  DefStep := G.DefStep
  isDefCheckmated := G.IsDefeat T
  IsSafeExit := G.IsDrawExit T
  isReset := fun s s' => decide (G.pieces s' < G.pieces s)
  safeExit_not_checkmated := fun h => G.not_isDefeat_of_drawExit h
  safeExit_att_closed := fun h hstep => G.drawExit_att_closed h hstep
  safeExit_def_closed := fun h hstep => G.drawExit_def_closed h hstep
  defStep_not_checkmated := fun h => G.not_isDefeat_of_defStep h

/-- **Co-Inductive Closed Defensive Fortress Certificate `(S_att, S_def, π)`:**
    Abstract closure obligations. The correspondence to any chess verifier is external.
    - `no_defeat_att` / `no_defeat_def`: no state in `S_att ∪ S_def` is Defender-checkmated;
    - `att_closed`: from every `s ∈ S_att` and EVERY legal Attacker move `s → s₁`,
      `s₁` either hits `IsSafeExit` or lies in `S_def`;
    - `def_closed`: from every `s ∈ S_def`, the explicit defensive move `π s = some s₂`
      is legal (`DefStep s s₂`) and lands in `IsSafeExit ∨ S_att`. -/
structure ClosedFortressCert (G : FortressGame) where
  S_att : G.State → Prop
  S_def : G.State → Prop
  π : G.State → Option G.State
  no_defeat_att : ∀ {s}, S_att s → ¬ G.isDefCheckmated s
  no_defeat_def : ∀ {s}, S_def s → ¬ G.isDefCheckmated s
  att_closed : ∀ {s s₁}, S_att s → G.AttStep s s₁ → G.IsSafeExit s₁ ∨ S_def s₁
  def_closed : ∀ {s}, S_def s →
    ∃ s₂, π s = some s₂ ∧ G.DefStep s s₂ ∧ (G.IsSafeExit s₂ ∨ S_att s₂)

/-- Non-vacuous wrapper pairing a `ClosedFortressCert` with an explicit non-empty
    seed list covered by `cert.S_att`. -/
structure SeededFortress (G : FortressGame) where
  cert : ClosedFortressCert G
  seeds : List G.State
  nonempty : seeds ≠ []
  covered : ∀ s, s ∈ seeds → cert.S_att s

/-!
#### Part 8A: Infinite-Horizon Safety & Universal Negation of Attacker Winning Strategies
-/

/-- Game-theoretic `k`-round safety from an Attacker-to-move state `s` in `FortressGame`. -/
def FortressSafeFromAtt (G : FortressGame) : Nat → G.State → Prop
  | 0, _ => True
  | k + 1, s =>
      ∀ s₁, G.AttStep s s₁ →
        G.IsSafeExit s₁ ∨
        (¬ G.isDefCheckmated s₁ ∧ ∃ s₂, G.DefStep s₁ s₂ ∧
          (G.IsSafeExit s₂ ∨ FortressSafeFromAtt G k s₂))

/-- Game-theoretic safety from a Defender-to-move state `s` for `k` subsequent rounds. -/
def FortressSafeFromDef (G : FortressGame) (k : Nat) (s : G.State) : Prop :=
  G.IsSafeExit s ∨
  (¬ G.isDefCheckmated s ∧ ∃ s₂, G.DefStep s s₂ ∧
    (G.IsSafeExit s₂ ∨ FortressSafeFromAtt G k s₂))

def FortressInfiniteHorizonSafeAtt (G : FortressGame) (s : G.State) : Prop :=
  ∀ k : Nat, FortressSafeFromAtt G k s

def FortressInfiniteHorizonSafeDef (G : FortressGame) (s : G.State) : Prop :=
  ∀ k : Nat, FortressSafeFromDef G k s

/-- Attacker can defeat Defender's explicit policy `π` within `k` rounds in infinite-horizon
    clock-free chess starting from an **Attacker-to-move** state `s`. -/
def FortressAttackerWinsInf (G : FortressGame) (π : G.State → Option G.State) :
    Nat → G.State → Prop
  | 0, _ => False
  | k + 1, s =>
      ∃ s₁, G.AttStep s s₁ ∧ ¬ G.IsSafeExit s₁ ∧
        (G.isDefCheckmated s₁ ∨
          match π s₁ with
          | none => True
          | some s₂ =>
              ¬ G.DefStep s₁ s₂ ∨
              (¬ G.IsSafeExit s₂ ∧ FortressAttackerWinsInf G π k s₂))

/-- Attacker can defeat Defender's explicit policy `π` within `k` subsequent rounds
    starting from a **Defender-to-move** state `s`. -/
def FortressAttackerWinsInfDef (G : FortressGame) (π : G.State → Option G.State)
    (k : Nat) (s : G.State) : Prop :=
  ¬ G.IsSafeExit s ∧
  (G.isDefCheckmated s ∨
    match π s with
    | none => True
    | some s₂ =>
        ¬ G.DefStep s s₂ ∨
        (¬ G.IsSafeExit s₂ ∧ FortressAttackerWinsInf G π k s₂))

/-- Arbitrary history-dependent Attacker strategy `τ` forces victory against `π`
    within `k` rounds from `(hist, s)`. -/
def AttackerStrategyWinsInf (G : FortressGame)
    (τ : List G.State → G.State → Option G.State)
    (π : G.State → Option G.State) : Nat → List G.State → G.State → Prop
  | 0, _, _ => False
  | k + 1, hist, s =>
      match τ hist s with
      | none => False
      | some s₁ =>
          G.AttStep s s₁ ∧ ¬ G.IsSafeExit s₁ ∧
          (G.isDefCheckmated s₁ ∨
            match π s₁ with
            | none => True
            | some s₂ =>
                ¬ G.DefStep s₁ s₂ ∨
                (¬ G.IsSafeExit s₂ ∧ AttackerStrategyWinsInf G τ π k (s₂ :: s₁ :: hist) s₂))

/-- Any winning history-dependent Attacker strategy `τ` induces `FortressAttackerWinsInf`. -/
theorem attackerStrategyWinsInf_imp_winsInf {G : FortressGame}
    {τ : List G.State → G.State → Option G.State}
    {π : G.State → Option G.State} :
    ∀ (k : Nat) (hist : List G.State) {s : G.State},
      AttackerStrategyWinsInf G τ π k hist s → FortressAttackerWinsInf G π k s
  | 0, _, _, h => h
  | k + 1, hist, s, h => by
    unfold AttackerStrategyWinsInf at h
    cases hτ : τ hist s with
    | none => rw [hτ] at h; exact False.elim h
    | some s₁ =>
      rw [hτ] at h
      rcases h with ⟨hstep, hnex₁, hbad⟩
      refine ⟨s₁, hstep, hnex₁, ?_⟩
      rcases hbad with hmate | hbad₂
      · exact Or.inl hmate
      · right
        cases hπ : π s₁ with
        | none => trivial
        | some s₂ =>
          rw [hπ] at hbad₂
          rcases hbad₂ with hndef | ⟨hnex₂, hwin₂⟩
          · exact Or.inl hndef
          · exact Or.inr ⟨hnex₂, attackerStrategyWinsInf_imp_winsInf k (s₂ :: s₁ :: hist) hwin₂⟩

/-- **Theorem 8.1A (Infinite-Horizon Policy Soundness — `S_att`, Zero `Classical.choice`):**
    From every `s ∈ C.S_att`, Attacker CANNOT defeat `C.π` at ANY finite horizon `k : Nat`. -/
theorem closedFortress_no_attacker_win_inf {G : FortressGame} (C : ClosedFortressCert G) :
    ∀ (k : Nat) {s : G.State}, C.S_att s → ¬ FortressAttackerWinsInf G C.π k s
  | 0, _, _, h => h
  | k + 1, s, hs, ⟨s₁, hstep, hnex₁, hbad⟩ => by
    rcases C.att_closed hs hstep with hex₁ | hs₁
    · exact hnex₁ hex₁
    · rcases C.def_closed hs₁ with ⟨s₂, hpol, hdef, hnext⟩
      rcases hbad with hmate | hbad₂
      · exact C.no_defeat_def hs₁ hmate
      · rw [hpol] at hbad₂
        rcases hbad₂ with hndef | ⟨hnex₂, hwin₂⟩
        · exact hndef hdef
        · rcases hnext with hex₂ | hs₂
          · exact hnex₂ hex₂
          · exact closedFortress_no_attacker_win_inf C k hs₂ hwin₂

/-- **Theorem 8.1B (Infinite-Horizon Policy Soundness — `S_def`, Zero `Classical.choice`):**
    From every `s ∈ C.S_def`, Attacker CANNOT defeat `C.π` at ANY finite horizon `k : Nat`. -/
theorem closedFortress_no_attacker_win_inf_def {G : FortressGame} (C : ClosedFortressCert G)
    (k : Nat) {s : G.State} (hs : C.S_def s) :
    ¬ FortressAttackerWinsInfDef G C.π k s := by
  rintro ⟨_, hbad⟩
  rcases C.def_closed hs with ⟨s₂, hpol, hdef, hnext⟩
  rcases hbad with hmate | hbad₂
  · exact C.no_defeat_def hs hmate
  · rw [hpol] at hbad₂
    rcases hbad₂ with hndef | ⟨hnex₂, hwin₂⟩
    · exact hndef hdef
    · rcases hnext with hex₂ | hs₂
      · exact hnex₂ hex₂
      · exact closedFortress_no_attacker_win_inf C k hs₂ hwin₂

/-- **Theorem 8.1C (No History-Dependent Attacker Winning Strategy, Zero `Classical.choice`):**
    From every `s ∈ C.S_att`, NO history-dependent Attacker strategy `τ` can win against `C.π`
    at ANY finite horizon `k : Nat`. -/
theorem closedFortress_no_attacker_strategy_inf {G : FortressGame} (C : ClosedFortressCert G)
    (τ : List G.State → G.State → Option G.State) (hist : List G.State) (k : Nat)
    {s : G.State} (hs : C.S_att s) :
    ¬ AttackerStrategyWinsInf G τ C.π k hist s :=
  fun h => closedFortress_no_attacker_win_inf C k hs (attackerStrategyWinsInf_imp_winsInf k hist h)

/-- **Theorem 8.1D (Game-Theoretic Infinite-Horizon Safety, Zero `Classical.choice`):**
    Every `s ∈ C.S_att` satisfies `FortressInfiniteHorizonSafeAtt G s` and every
    `s ∈ C.S_def` satisfies `FortressInfiniteHorizonSafeDef G s`. -/
theorem closedFortress_infinite_horizon_safe_att {G : FortressGame} (C : ClosedFortressCert G) :
    ∀ (k : Nat) {s : G.State}, C.S_att s → FortressSafeFromAtt G k s
  | 0, _, _ => trivial
  | k + 1, s, hs => by
    intro s₁ hstep
    rcases C.att_closed hs hstep with hex₁ | hs₁
    · exact Or.inl hex₁
    · rcases C.def_closed hs₁ with ⟨s₂, _, hdef, hnext⟩
      refine Or.inr ⟨C.no_defeat_def hs₁, s₂, hdef, ?_⟩
      rcases hnext with hex₂ | hs₂
      · exact Or.inl hex₂
      · exact Or.inr (closedFortress_infinite_horizon_safe_att C k hs₂)

theorem closedFortress_infinite_horizon_safe_def {G : FortressGame} (C : ClosedFortressCert G)
    {s : G.State} (hs : C.S_def s) : FortressInfiniteHorizonSafeDef G s := by
  intro k
  rcases C.def_closed hs with ⟨s₂, _, hdef, hnext⟩
  refine Or.inr ⟨C.no_defeat_def hs, s₂, hdef, ?_⟩
  rcases hnext with hex₂ | hs₂
  · exact Or.inl hex₂
  · exact Or.inr (closedFortress_infinite_horizon_safe_att C k hs₂)

/-!
#### Part 8B: Mandatory Clock and Repetition Cutoff Guards
-/

/-- Reset on edges flagged by G.isReset, increment otherwise. -/
def fideNextClock (G : FortressGame) (clk : Nat) (u v : G.State) : Nat :=
  if G.isReset u v then 0 else clk + 1

/-- Exact count of occurrences of key `k` in history list `hist` (for `k`-fold repetition). -/
def countKey {α : Type} (eqb : α → α → Bool) (target : α) : List α → Nat
  | [] => 0
  | x :: xs => (if eqb x target then 1 else 0) + countKey eqb target xs

/-- Count a new arrival against prior keys using caller-supplied Boolean equality. -/
def kFoldTriggered {State Key : Type} (key : State → Key) (eqb : Key → Key → Bool)
    (r : Nat) (hist : List State) (s : State) : Prop :=
  r ≤ countKey eqb (key s) (hist.map key) + 1

/-- Bounded win against a fixed policy with mandatory cutoffs on arrival.
    Uses newest-first strictly-prior history `hist` (excluding current state `s`).
    The attacker root `s` is assumed live (no initial cutoff check at `s`);
    defender mate after an attack takes priority over cutoff checks.
    Missing or illegal policy replies count as failures. -/
def FideAttackerWins (G : FortressGame) (K : Nat)
    (repTrig : List G.State → G.State → Prop)
    (π : G.State → Option G.State) :
    Nat → List G.State → Nat → G.State → Prop
  | 0, _, _, _ => False
  | k + 1, hist, clk, s =>
      ∃ s₁, G.AttStep s s₁ ∧ ¬ G.IsSafeExit s₁ ∧
        let clk₁ := fideNextClock G clk s s₁
        let hist₁ := s :: hist
        (G.isDefCheckmated s₁ ∨
          (clk₁ < K ∧ ¬ repTrig hist₁ s₁ ∧
            match π s₁ with
            | none => True
            | some s₂ =>
                ¬ G.DefStep s₁ s₂ ∨
                let clk₂ := fideNextClock G clk₁ s₁ s₂
                let hist₂ := s₁ :: hist₁
                (¬ G.IsSafeExit s₂ ∧ clk₂ < K ∧ ¬ repTrig hist₂ s₂ ∧
                  FideAttackerWins G K repTrig π k hist₂ clk₂ s₂)))

/-- Defender-root variant using the same newest-first strictly-prior history
    convention (`hist` excludes current defender state `s`). Checks cutoffs on
    arrival at `s` against `hist`, then records `s` into `hist₂ := s :: hist`
    before checking arrival at `s₂` and recursing to `FideAttackerWins`. -/
def FideAttackerWinsDef (G : FortressGame) (K : Nat)
    (repTrig : List G.State → G.State → Prop)
    (π : G.State → Option G.State)
    (k : Nat) (hist : List G.State) (clk : Nat) (s : G.State) : Prop :=
  ¬ G.IsSafeExit s ∧
  (G.isDefCheckmated s ∨
    (clk < K ∧ ¬ repTrig hist s ∧
      match π s with
      | none => True
      | some s₂ =>
          ¬ G.DefStep s s₂ ∨
          let clk₂ := fideNextClock G clk s s₂
          let hist₂ := s :: hist
          (¬ G.IsSafeExit s₂ ∧ clk₂ < K ∧ ¬ repTrig hist₂ s₂ ∧
            FideAttackerWins G K repTrig π k hist₂ clk₂ s₂)))

/-- **Theorem 8.2A (Cutoff-Guarded to Infinite-Horizon Monotonicity):**
    For ANY clock cap `K : Nat`, ANY repetition trigger `repTrig`, ANY prior
    history `hist`, ANY clock `clk`, and ANY policy `π`, an Attacker win under
    mandatory cutoff guards implies an unguarded infinite-horizon Attacker win.
    Adding cutoff guards can never create a winning path. (Zero axioms.) -/
theorem fideAttackerWins_imp_inf {G : FortressGame} {K : Nat}
    {repTrig : List G.State → G.State → Prop}
    {π : G.State → Option G.State} :
    ∀ (k : Nat) (hist : List G.State) (clk : Nat) {s : G.State},
      FideAttackerWins G K repTrig π k hist clk s →
      FortressAttackerWinsInf G π k s
  | 0, _, _, _, h => h
  | k + 1, hist, clk, s, ⟨s₁, hstep, hnex₁, hbad⟩ => by
    refine ⟨s₁, hstep, hnex₁, ?_⟩
    rcases hbad with hmate | ⟨_, _, hpol⟩
    · exact Or.inl hmate
    · right
      cases hπ : π s₁ with
      | none => trivial
      | some s₂ =>
        rw [hπ] at hpol
        rcases hpol with hndef | ⟨hnex₂, _, _, hwin₂⟩
        · exact Or.inl hndef
        · exact Or.inr ⟨hnex₂, fideAttackerWins_imp_inf k (s₁ :: s :: hist)
            (fideNextClock G (fideNextClock G clk s s₁) s₁ s₂) hwin₂⟩

theorem fideAttackerWinsDef_imp_infDef {G : FortressGame} {K : Nat}
    {repTrig : List G.State → G.State → Prop}
    {π : G.State → Option G.State}
    {k : Nat} {hist : List G.State} {clk : Nat} {s : G.State}
    (h : FideAttackerWinsDef G K repTrig π k hist clk s) :
    FortressAttackerWinsInfDef G π k s := by
  rcases h with ⟨hnex, hbad⟩
  refine ⟨hnex, ?_⟩
  rcases hbad with hmate | ⟨_, _, hpol⟩
  · exact Or.inl hmate
  · right
    cases hπ : π s with
    | none => trivial
    | some s₂ =>
      rw [hπ] at hpol
      rcases hpol with hndef | ⟨hnex₂, _, _, hwin₂⟩
      · exact Or.inl hndef
      · exact Or.inr ⟨hnex₂, fideAttackerWins_imp_inf k (s :: hist)
          (fideNextClock G clk s s₂) hwin₂⟩

/-- **Theorem 8.2B (Cutoff-Guarded Fortress Soundness — `S_att` & `S_def`):**
    From every `s ∈ C.S_att` (resp. `s ∈ C.S_def`), Attacker has no finite winning
    path against `C.π` under any clock cap `K`, repetition trigger `repTrig`,
    prior history `hist`, initial clock `clk`, and horizon `k`. -/
theorem closedFortress_no_attacker_win_fide {G : FortressGame} (C : ClosedFortressCert G)
    (K : Nat) (repTrig : List G.State → G.State → Prop)
    (hist : List G.State) (clk k : Nat) {s : G.State} (hs : C.S_att s) :
    ¬ FideAttackerWins G K repTrig C.π k hist clk s :=
  fun h => closedFortress_no_attacker_win_inf C k hs (fideAttackerWins_imp_inf k hist clk h)

theorem closedFortress_no_attacker_win_fide_def {G : FortressGame} (C : ClosedFortressCert G)
    (K : Nat) (repTrig : List G.State → G.State → Prop)
    (hist : List G.State) (clk k : Nat) {s : G.State} (hs : C.S_def s) :
    ¬ FideAttackerWinsDef G K repTrig C.π k hist clk s :=
  fun h => closedFortress_no_attacker_win_inf_def C k hs (fideAttackerWinsDef_imp_infDef h)

/-- For certified attacker roots, no finite winning horizon against the policy,
    safety at every horizon and non-winning under mandatory (100,3) and (150,5)
    cutoffs for the supplied key and comparison. -/
theorem closedFortress_master_fide_safety {G : FortressGame} {Key : Type}
    (key : G.State → Key) (eqb : Key → Key → Bool)
    (C : ClosedFortressCert G) {s : G.State} (hs : C.S_att s) :
    (∀ k, ¬ FortressAttackerWinsInf G C.π k s) ∧
    FortressInfiniteHorizonSafeAtt G s ∧
    (∀ hist clk k, ¬ FideAttackerWins G 100 (kFoldTriggered key eqb 3) C.π k hist clk s) ∧
    (∀ hist clk k, ¬ FideAttackerWins G 150 (kFoldTriggered key eqb 5) C.π k hist clk s) :=
  ⟨fun k => closedFortress_no_attacker_win_inf C k hs,
   fun k => closedFortress_infinite_horizon_safe_att C k hs,
   fun hist clk k => closedFortress_no_attacker_win_fide C 100 (kFoldTriggered key eqb 3) hist clk k hs,
   fun hist clk k => closedFortress_no_attacker_win_fide C 150 (kFoldTriggered key eqb 5) hist clk k hs⟩

/-!
#### Part 8C: Verified Executable Finite-Witness Checker & `by decide` Concrete Fortress Instance
-/

/-- Computable finite game over `Fin n` with explicit legal move lists and Boolean predicates. -/
structure FinFortressGame (n : Nat) where
  attMoves : Fin n → List (Fin n)
  defMoves : Fin n → List (Fin n)
  isDefMate : Fin n → Bool
  isSafeExit : Fin n → Bool
  isReset : Fin n → Fin n → Bool
  safeExit_not_mate : ∀ s : Fin n, isSafeExit s = true → isDefMate s = false
  safeExit_att_closed : ∀ s s' : Fin n, isSafeExit s = true → s' ∈ attMoves s → isSafeExit s' = true
  safeExit_def_closed : ∀ s s' : Fin n, isSafeExit s = true → s' ∈ defMoves s → isSafeExit s' = true
  defMove_not_mate : ∀ s s' : Fin n, s' ∈ defMoves s → isDefMate s = false

def FinFortressGame.toFortressGame {n : Nat} (F : FinFortressGame n) : FortressGame where
  State := Fin n
  AttStep := fun s s' => s' ∈ F.attMoves s
  DefStep := fun s s' => s' ∈ F.defMoves s
  isDefCheckmated := fun s => F.isDefMate s = true
  IsSafeExit := fun s => F.isSafeExit s = true
  isReset := F.isReset
  safeExit_not_checkmated := fun hex hm => by
    have hf := F.safeExit_not_mate _ hex
    rw [hf] at hm
    cases hm
  safeExit_att_closed := fun hex hstep => F.safeExit_att_closed _ _ hex hstep
  safeExit_def_closed := fun hex hstep => F.safeExit_def_closed _ _ hex hstep
  defStep_not_checkmated := fun hstep hm => by
    have hf := F.defMove_not_mate _ _ hstep
    rw [hf] at hm
    cases hm

/-- Pure constructive Boolean list quantifier (zero `Classical.choice`, zero stdlib axioms). -/
def listAllBool {α : Type} (p : α → Bool) : List α → Bool
  | [] => true
  | x :: xs => p x && listAllBool p xs

theorem listAllBool_mem {α : Type} {p : α → Bool} :
    ∀ {xs : List α}, listAllBool p xs = true → ∀ {x : α}, x ∈ xs → p x = true
  | [], _, _, hx => nomatch hx
  | a :: xs, hall, x, hx => by
    unfold listAllBool at hall
    cases hpa : p a with
    | false => rw [hpa] at hall; cases hall
    | true =>
      rw [hpa] at hall
      cases hx with
      | head => exact hpa
      | tail _ hmem => exact listAllBool_mem hall hmem

/-- Pure constructive `Fin n` list membership test by `val` equality (`0` axioms). -/
def finListMem {n : Nat} (target : Fin n) : List (Fin n) → Bool
  | [] => false
  | x :: xs => (x.val == target.val) || finListMem target xs

theorem finListMem_imp_mem {n : Nat} {target : Fin n} :
    ∀ {xs : List (Fin n)}, finListMem target xs = true → target ∈ xs
  | [], h => by cases h
  | x :: xs, h => by
    unfold finListMem at h
    cases heq : (x.val == target.val) with
    | true =>
      have hv : x.val = target.val := Nat.eq_of_beq_eq_true heq
      have hfin : x = target := Fin.ext hv
      cases hfin
      exact List.Mem.head xs
    | false =>
      rw [heq] at h
      exact List.Mem.tail x (finListMem_imp_mem h)

/-- Pure constructive universal check over all `k : Nat` with `k < n` (`0` axioms). -/
def finAllAux {n : Nat} (p : Fin n → Bool) : (k : Nat) → k ≤ n → Bool
  | 0, _ => true
  | k + 1, hk => p ⟨k, hk⟩ && finAllAux p k (Nat.le_of_succ_le hk)

theorem finAllAux_spec {n : Nat} {p : Fin n → Bool} :
    ∀ (k : Nat) (hk : k ≤ n), finAllAux p k hk = true →
      ∀ (i : Fin n), i.val < k → p i = true
  | 0, _, _, _, hlt => nomatch hlt
  | k + 1, hk, hall, ⟨v, hv⟩, hlt => by
    unfold finAllAux at hall
    cases hpk : p ⟨k, hk⟩ with
    | false => rw [hpk] at hall; cases hall
    | true =>
      rw [hpk] at hall
      cases Nat.lt_or_eq_of_le (Nat.le_of_lt_succ hlt) with
      | inl hlt' => exact finAllAux_spec k (Nat.le_of_succ_le hk) hall ⟨v, hv⟩ hlt'
      | inr heq =>
        cases heq
        exact hpk

def finAllBool {n : Nat} (p : Fin n → Bool) : Bool :=
  finAllAux p n (Nat.le_refl n)

theorem finAllBool_spec {n : Nat} {p : Fin n → Bool}
    (h : finAllBool p = true) (i : Fin n) : p i = true :=
  finAllAux_spec n (Nat.le_refl n) h i i.isLt

/-- Computable Boolean certificate verifier over `Fin n` (kernel-checkable via `decide`,
    zero axioms). -/
def verifyFinFortressCert {n : Nat} (F : FinFortressGame n)
    (sAtt sDef : Fin n → Bool) (π : Fin n → Option (Fin n)) : Bool :=
  finAllBool (fun s =>
    (!sAtt s || (!F.isDefMate s &&
      listAllBool (fun s₁ => F.isSafeExit s₁ || sDef s₁) (F.attMoves s))) &&
    (!sDef s || (!F.isDefMate s &&
      match π s with
      | none => false
      | some s₂ => finListMem s₂ (F.defMoves s) && (F.isSafeExit s₂ || sAtt s₂))))

private theorem bool_and_left {a b : Bool} (h : (a && b) = true) : a = true := by
  cases a <;> cases b <;> first | rfl | cases h

private theorem bool_and_right {a b : Bool} (h : (a && b) = true) : b = true := by
  cases a <;> cases b <;> first | rfl | cases h

private theorem bool_or_elim {a b : Bool} (h : (a || b) = true) : a = true ∨ b = true := by
  cases a with
  | true => exact Or.inl rfl
  | false => exact Or.inr h

/-- **Soundness Constructor (zero axioms):**
    If `verifyFinFortressCert F sAtt sDef π = true`, constructs a valid
    `ClosedFortressCert F.toFortressGame`. -/
def verifyFinFortressCert_sound {n : Nat} (F : FinFortressGame n)
    (sAtt sDef : Fin n → Bool) (π : Fin n → Option (Fin n))
    (hcert : verifyFinFortressCert F sAtt sDef π = true) :
    ClosedFortressCert F.toFortressGame where
  S_att := fun s => sAtt s = true
  S_def := fun s => sDef s = true
  π := π
  no_defeat_att := by
    intro s hs hm
    have hall := finAllBool_spec hcert s
    have h1 := bool_and_left hall
    rw [hs] at h1
    have hnm := bool_and_left h1
    rw [hm] at hnm
    cases hnm
  no_defeat_def := by
    intro s hs hm
    have hall := finAllBool_spec hcert s
    have h2 := bool_and_right hall
    rw [hs] at h2
    have hnm := bool_and_left h2
    rw [hm] at hnm
    cases hnm
  att_closed := by
    intro s s₁ hs hstep
    have hall := finAllBool_spec hcert s
    have h1 := bool_and_left hall
    rw [hs] at h1
    have hmoves := bool_and_right h1
    exact bool_or_elim (listAllBool_mem hmoves hstep)
  def_closed := by
    intro s hs
    have hall := finAllBool_spec hcert s
    have h2 := bool_and_right hall
    rw [hs] at h2
    have hpol := bool_and_right h2
    cases hπ : π s with
    | none =>
      rw [hπ] at hpol
      cases hpol
    | some s₂ =>
      rw [hπ] at hpol
      have hmem : s₂ ∈ F.defMoves s := finListMem_imp_mem (bool_and_left hpol)
      exact ⟨s₂, rfl, hmem, bool_or_elim (bool_and_right hpol)⟩

private theorem fin7_lt_of_val {v : Nat} (h : Nat.ble (v + 1) 7 = true) : v < 7 :=
  Nat.le_of_ble_eq_true h

/-- Abstract seven-vertex graph inspired by a fortress (does not encode actual chess positions):
    - `0`, `1`: certified attacker roots (`0, 1 → 2` or reset edge `→ 4`).
    - `2`, `4`: certified defender states; the policy selects `2 → 1` and `4 → 5`.
    - `5`: absorbing safe exit.
    - `3`: uncertified attacker-turn blunder target (`2 → 3` is a legal non-policy reply);
           from `3`, attacker immediately mates via `3 → 6` (`isDefMate 6 = true`). -/
def miniKQvsKRP : FinFortressGame 7 where
  attMoves := fun s =>
    match s.val with
    | 0 => [⟨2, fin7_lt_of_val rfl⟩, ⟨4, fin7_lt_of_val rfl⟩]
    | 1 => [⟨2, fin7_lt_of_val rfl⟩, ⟨4, fin7_lt_of_val rfl⟩]
    | 3 => [⟨6, fin7_lt_of_val rfl⟩]
    | 5 => [⟨5, fin7_lt_of_val rfl⟩]
    | _ => []
  defMoves := fun s =>
    match s.val with
    | 2 => [⟨1, fin7_lt_of_val rfl⟩, ⟨3, fin7_lt_of_val rfl⟩]
    | 4 => [⟨5, fin7_lt_of_val rfl⟩]
    | 5 => [⟨5, fin7_lt_of_val rfl⟩]
    | _ => []
  isDefMate := fun s => s.val == 6
  isSafeExit := fun s => s.val == 5
  isReset := fun u v => (v.val == 4) || (u.val == 4 && v.val == 5)
  safeExit_not_mate := by
    rintro ⟨v, hv⟩ hex
    have h5 : v = 5 := Nat.eq_of_beq_eq_true hex
    cases h5; rfl
  safeExit_att_closed := by
    rintro ⟨v, hv⟩ s' hex hmem
    have h5 : v = 5 := Nat.eq_of_beq_eq_true hex
    cases h5
    cases hmem with
    | head => rfl
    | tail _ h => cases h
  safeExit_def_closed := by
    rintro ⟨v, hv⟩ s' hex hmem
    have h5 : v = 5 := Nat.eq_of_beq_eq_true hex
    cases h5
    cases hmem with
    | head => rfl
    | tail _ h => cases h
  defMove_not_mate := by
    rintro ⟨v, hv⟩ s' hmem
    match v with
    | 0 => cases hmem
    | 1 => cases hmem
    | 2 => rfl
    | 3 => cases hmem
    | 4 => rfl
    | 5 => rfl
    | 6 => cases hmem
    | v' + 7 => exact nomatch Nat.not_lt_zero v' (Nat.lt_of_add_lt_add_right hv)

def miniKQvsKRP_sAtt : Fin 7 → Bool := fun s => s.val == 0 || s.val == 1
def miniKQvsKRP_sDef : Fin 7 → Bool := fun s => s.val == 2 || s.val == 4
def miniKQvsKRP_policy : Fin 7 → Option (Fin 7) := fun s =>
  match s.val with
  | 2 => some ⟨1, fin7_lt_of_val rfl⟩
  | 4 => some ⟨5, fin7_lt_of_val rfl⟩
  | _ => none

/-- Computable checker discharges all closure obligations of `miniKQvsKRP` via `by decide`
    (zero axioms). -/
theorem miniKQvsKRP_cert_valid :
    verifyFinFortressCert miniKQvsKRP miniKQvsKRP_sAtt miniKQvsKRP_sDef miniKQvsKRP_policy = true := by
  decide

def miniKQvsKRP_cert : ClosedFortressCert miniKQvsKRP.toFortressGame :=
  verifyFinFortressCert_sound miniKQvsKRP miniKQvsKRP_sAtt miniKQvsKRP_sDef
    miniKQvsKRP_policy miniKQvsKRP_cert_valid

/-- Positive non-vacuity control on `miniKQvsKRP`: the alternative reply `2 → 3` is a
    legal defender move, and any policy playing `3` loses in two rounds (`0 → 2 → 3 → 6`). -/
theorem miniKQvsKRP_bad_policy_loses :
    (⟨3, fin7_lt_of_val rfl⟩ : Fin 7) ∈ miniKQvsKRP.defMoves ⟨2, fin7_lt_of_val rfl⟩ ∧
    FortressAttackerWinsInf miniKQvsKRP.toFortressGame
      (fun _ => some (⟨3, fin7_lt_of_val rfl⟩ : Fin 7)) 2 ⟨0, fin7_lt_of_val rfl⟩ := by
  refine ⟨List.Mem.tail _ (List.Mem.head _), ?_⟩
  refine ⟨⟨2, fin7_lt_of_val rfl⟩, List.Mem.head _, (fun h => nomatch h), Or.inr ?_⟩
  refine Or.inr ⟨(fun h => nomatch h), ?_⟩
  exact ⟨⟨6, fin7_lt_of_val rfl⟩, List.Mem.head _, (fun h => nomatch h), Or.inl rfl⟩

/-- Abstract safety at toy vertices 0 and 1, with and without the two mandatory cutoffs. -/
theorem miniKQvsKRP_master_safety :
    let G := miniKQvsKRP.toFortressGame
    let C := miniKQvsKRP_cert
    let finEq : Fin 7 → Fin 7 → Bool := fun a b => a.val == b.val
    let s0 : Fin 7 := ⟨0, fin7_lt_of_val rfl⟩
    let s1 : Fin 7 := ⟨1, fin7_lt_of_val rfl⟩
    ((∀ k, ¬ FortressAttackerWinsInf G C.π k s0) ∧
     FortressInfiniteHorizonSafeAtt G s0 ∧
     (∀ hist clk k, ¬ FideAttackerWins G 100 (kFoldTriggered (id : Fin 7 → Fin 7) finEq 3) C.π k hist clk s0) ∧
     (∀ hist clk k, ¬ FideAttackerWins G 150 (kFoldTriggered (id : Fin 7 → Fin 7) finEq 5) C.π k hist clk s0)) ∧
    ((∀ k, ¬ FortressAttackerWinsInf G C.π k s1) ∧
     FortressInfiniteHorizonSafeAtt G s1 ∧
     (∀ hist clk k, ¬ FideAttackerWins G 100 (kFoldTriggered (id : Fin 7 → Fin 7) finEq 3) C.π k hist clk s1) ∧
     (∀ hist clk k, ¬ FideAttackerWins G 150 (kFoldTriggered (id : Fin 7 → Fin 7) finEq 5) C.π k hist clk s1)) :=
  ⟨closedFortress_master_fide_safety (id : Fin 7 → Fin 7) (fun a b : Fin 7 => a.val == b.val)
     miniKQvsKRP_cert (show miniKQvsKRP_sAtt ⟨0, fin7_lt_of_val rfl⟩ = true from rfl),
   closedFortress_master_fide_safety (id : Fin 7 → Fin 7) (fun a b : Fin 7 => a.val == b.val)
     miniKQvsKRP_cert (show miniKQvsKRP_sAtt ⟨1, fin7_lt_of_val rfl⟩ = true from rfl)⟩

end FideFortressCertificate

end InvariantDefense

end Checkmate
