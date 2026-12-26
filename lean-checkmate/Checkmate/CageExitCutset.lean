/-
  Checkmate/CageExitCutset.lean

  Wave-4 Formalization of the Universal Cage-Exit Cutset Reduction Spine,
  Path-Level `noCastlingUsed` Sink Reduction (`R3` Gate-2 Lock), Bipartite
  Knight-Square-Color Parity Obstruction (including Chess960 `RKNNBBQR` 5-ply
  pure-castling vampire `P_1`), Klein Four-Group `K_4 = ⟨τ, ρ⟩` Shadow Collapse,
  and Vampire Conservation / Castling-Parity / `K_4 = ⟨τ, σ⟩` Mod-4 Laws.

  Exact correspondence:
  - `reports/math_pincer/m10_graph_parity_core.md` (Theorems 1.1-1.3, 2.1-2.2, 3.4-3.5)
  - `reports/math_pincer/m09_miniature_chess_parity.md` (Theorems 1.2, 5.1-5.3)
  - `reports/math_pincer/m04_vampire_architect.md` (Section 1, Refined Knight-Capture Parity)
  - `reports/math_pincer/m05_axiomatic_consequences.md` (Theorems 2.1, 2.9; Corollaries 2.2, 2.6)
  - Referee `R3` Gate-2 Lock:
    1. Any `SA-19` no-castling sink reduction explicitly requires `noCastlingUsed` along
       the prefix entering `cr = 0` (not merely terminal `cr = 0`), backed by a concrete
       separation witness (`terminal_crZero_not_sufficient_without_noCastlingUsed`).
    2. Castling-essential vampires in `vampire_conservation_and_mod2` are indexed by
       non-empty used-castling requirement (not merely terminal mask `cr ≠ 0`).

  Pure Lean 4 core (zero Mathlib, zero `sorry`, zero `native_decide`, zero custom axioms).
-/

import Checkmate.Symmetry

namespace Checkmate
namespace CageExitCutset

/-!
### Part 1: Explicit Bijection & Decidable Finite Cardinality Helpers
-/

/-- Explicit two-sided bijection between types (axiom-free). -/
structure Bijection (α β : Type) where
  toFun : α → β
  invFun : β → α
  left_inv : ∀ a, invFun (toFun a) = a
  right_inv : ∀ b, toFun (invFun b) = b

/-- Cardinality of a decidable predicate on a `FiniteType`. -/
def cardP {α : Type} (F : FiniteType α) (P : α → Prop) [DecidablePred P] : Nat :=
  F.card (fun x => decide (P x))

theorem cardP_congr {α : Type} (F : FiniteType α) {P Q : α → Prop}
    [DecidablePred P] [DecidablePred Q] (h : ∀ x, P x ↔ Q x) :
    cardP F P = cardP F Q := by
  unfold cardP
  apply F.card_congr
  intro x
  by_cases hp : P x
  · have hq : Q x := (h x).mp hp
    simp [hp, hq]
  · have hq : ¬ Q x := fun hq => hp ((h x).mpr hq)
    simp [hp, hq]

theorem cardP_involution {α : Type} (F : FiniteType α) (J : α → α)
    (hJ : ∀ x, J (J x) = x) (P : α → Prop) [DecidablePred P]
    [DecidablePred (fun x => P (J x))] :
    cardP F (fun x => P (J x)) = cardP F P := by
  unfold cardP
  have h1 := F.card_involution J hJ (fun x => decide (P x))
  rw [← h1]
  apply F.card_congr
  intro x
  by_cases h : P (J x) <;> simp [h]

private def filterSubtype {α : Type} (P : α → Prop) [DecidablePred P] :
    List α → List { x : α // P x }
  | [] => []
  | a :: t => if h : P a then ⟨a, h⟩ :: filterSubtype P t else filterSubtype P t

private theorem mem_filterSubtype {α : Type} (P : α → Prop) [DecidablePred P]
    (l : List α) (y : { x : α // P x }) :
    y ∈ filterSubtype P l ↔ y.val ∈ l := by
  induction l with
  | nil => simp [filterSubtype]
  | cons a t ih =>
    unfold filterSubtype
    split
    · rename_i h
      constructor
      · intro hm
        cases hm with
        | head => exact List.mem_cons_self
        | tail _ hm' => exact List.mem_cons_of_mem a (ih.mp hm')
      · intro hm
        cases hm with
        | head => exact List.mem_cons_self
        | tail _ hm' => exact List.mem_cons_of_mem ⟨a, h⟩ (ih.mpr hm')
    · rename_i h
      constructor
      · intro hm; exact List.mem_cons_of_mem a (ih.mp hm)
      · intro hm
        cases hm with
        | head => exact absurd y.property h
        | tail _ hm' => exact ih.mpr hm'

private theorem nodup_filterSubtype {α : Type} (P : α → Prop) [DecidablePred P]
    {l : List α} (hnd : l.Nodup) : (filterSubtype P l).Nodup := by
  induction l with
  | nil => exact List.nodup_nil
  | cons a t ih =>
    have ⟨ha, hnd_t⟩ := List.nodup_cons.mp hnd
    unfold filterSubtype
    split
    · rename_i h
      refine List.nodup_cons.mpr ⟨?_, ih hnd_t⟩
      intro hmem
      exact ha ((mem_filterSubtype P t ⟨a, h⟩).mp hmem)
    · exact ih hnd_t

/-- Restrict a `FiniteType α` to the subtype `{ x : α // P x }` for any decidable predicate `P`. -/
def finiteSubtype {α : Type} (F : FiniteType α) (P : α → Prop) [DecidablePred P] :
    FiniteType { x : α // P x } where
  elems := filterSubtype P F.elems
  nodup := nodup_filterSubtype P F.nodup
  complete := fun y => (mem_filterSubtype P F.elems y).mpr (F.complete y.val)

theorem card_finiteSubtype {α : Type} (F : FiniteType α) (P : α → Prop) [DecidablePred P]
    (q : { x : α // P x } → Bool) (p : α → Bool)
    (hqp : ∀ x (hx : P x), q ⟨x, hx⟩ = p x) :
    (finiteSubtype F P).card q = F.card (fun x => decide (P x) && p x) := by
  unfold FiniteType.card finiteSubtype
  dsimp only
  generalize F.elems = l
  induction l with
  | nil => rfl
  | cons a t ih =>
    unfold filterSubtype
    by_cases h : P a
    · simp only [h, ↓reduceDIte]
      rw [List.filter_cons, List.filter_cons, hqp a h]
      cases p a <;> simp [h, ih]
    · simp only [h, ↓reduceDIte, decide_false, Bool.false_and, List.filter_cons]
      exact ih

/-!
### Part 2: Abstract Symmetric Game Graph, Paired Sea `P`, and Unpaired Core `U`
-/

/-- Abstract directed game graph `G = (V, Edge)` equipped with initial state `s0`,
    edge-equivariant color-flip involution `tau`, and disjoint checkmate sets
    `isMateW`, `isMateB` exchanged by `tau`. -/
structure SymGameGraph (V : Type) where
  Edge : V → V → Prop
  s0 : V
  tau : V → V
  tau_invol : ∀ v, tau (tau v) = v
  tau_edge : ∀ {u v}, Edge u v → Edge (tau u) (tau v)
  isMateW : V → Prop
  isMateB : V → Prop
  mate_disjoint : ∀ v, ¬ (isMateW v ∧ isMateB v)
  tau_mateW : ∀ v, isMateW (tau v) ↔ isMateB v

namespace SymGameGraph

variable {V : Type} (G : SymGameGraph V)

/-- Total checkmate predicate `M = M_W ⊔ M_B`. -/
def isMate (v : V) : Prop :=
  G.isMateW v ∨ G.isMateB v

instance instDecidableIsMate [DecidablePred G.isMateW] [DecidablePred G.isMateB] :
    DecidablePred G.isMate :=
  fun v => inferInstanceAs (Decidable (G.isMateW v ∨ G.isMateB v))

theorem tau_edge_iff {u v : V} : G.Edge (G.tau u) (G.tau v) ↔ G.Edge u v := by
  constructor
  · intro h
    have h' := G.tau_edge h
    rw [G.tau_invol u, G.tau_invol v] at h'
    exact h'
  · exact G.tau_edge

theorem tau_mateB (v : V) : G.isMateB (G.tau v) ↔ G.isMateW v := by
  have h := G.tau_mateW (G.tau v)
  rw [G.tau_invol v] at h
  exact h.symm

theorem tau_mate (v : V) : G.isMate (G.tau v) ↔ G.isMate v := by
  unfold isMate
  constructor
  · intro h
    cases h with
    | inl hW => exact Or.inr ((G.tau_mateW v).mp hW)
    | inr hB => exact Or.inl ((G.tau_mateB v).mp hB)
  · intro h
    cases h with
    | inl hW => exact Or.inr ((G.tau_mateB v).mpr hW)
    | inr hB => exact Or.inl ((G.tau_mateW v).mpr hB)

/-- Directed walk in `G` from `u` to `v`. -/
inductive Walk : V → V → Type where
  | nil (u : V) : Walk u u
  | cons {u v w : V} (h : G.Edge u v) (rest : Walk v w) : Walk u w

namespace Walk

variable {G}

def length {u v : V} : G.Walk u v → Nat
  | nil _ => 0
  | cons _ rest => rest.length + 1

/-- Ordered list of visited vertices along the walk (always nonempty). -/
def vertices {u v : V} : G.Walk u v → List V
  | nil u => [u]
  | cons (u := u) _ rest => u :: rest.vertices

def append {u v w : V} : G.Walk u v → G.Walk v w → G.Walk u w
  | nil _, w₂ => w₂
  | cons h rest, w₂ => cons h (rest.append w₂)

def mapTau {u v : V} : G.Walk u v → G.Walk (G.tau u) (G.tau v)
  | nil u => nil (G.tau u)
  | cons h rest => cons (G.tau_edge h) rest.mapTau

/-- Path-level `noCastlingUsed` predicate: zero edges along the walk satisfy `isCastle`. -/
def NoCastle (isCastle : V → V → Prop) : {u v : V} → G.Walk u v → Prop
  | _, _, nil _ => True
  | _, _, cons (u := u) (v := v) _ rest => ¬ isCastle u v ∧ rest.NoCastle isCastle

theorem noCastle_append {isCastle : V → V → Prop} {u v w : V}
    (w₁ : G.Walk u v) (w₂ : G.Walk v w)
    (h₁ : w₁.NoCastle isCastle) (h₂ : w₂.NoCastle isCastle) :
    (w₁.append w₂).NoCastle isCastle := by
  induction w₁ with
  | nil _ => exact h₂
  | cons _ _ ih => exact ⟨h₁.1, ih w₂ h₁.2 h₂⟩

theorem start_mem_vertices {u v : V} (w : G.Walk u v) : u ∈ w.vertices := by
  cases w with
  | nil _ => exact List.mem_cons_self
  | cons _ _ => exact List.mem_cons_self

theorem end_mem_vertices {u v : V} (w : G.Walk u v) : v ∈ w.vertices := by
  induction w with
  | nil _ => exact List.mem_cons_self
  | cons _ _ ih => exact List.mem_cons_of_mem _ ih

end Walk

/-- Directed reachability `u ~> v` in `G`. -/
def Reach (u v : V) : Prop :=
  Nonempty (G.Walk u v)

/-- Path-level no-castling reachability (`noCastlingUsed` on an entire walk `u ~> v`). -/
def NoCastleReach (isCastle : V → V → Prop) (u v : V) : Prop :=
  ∃ w : G.Walk u v, w.NoCastle isCastle

theorem reach_refl (u : V) : G.Reach u u :=
  ⟨Walk.nil u⟩

theorem reach_step {u v : V} (h : G.Edge u v) : G.Reach u v :=
  ⟨Walk.cons h (Walk.nil v)⟩

theorem reach_trans {u v w : V} (h₁ : G.Reach u v) (h₂ : G.Reach v w) : G.Reach u w := by
  rcases h₁ with ⟨w₁⟩
  rcases h₂ with ⟨w₂⟩
  exact ⟨w₁.append w₂⟩

theorem reach_snoc {u v w : V} (h₁ : G.Reach u v) (h₂ : G.Edge v w) : G.Reach u w :=
  G.reach_trans h₁ (G.reach_step h₂)

theorem reach_tau {u v : V} (h : G.Reach u v) : G.Reach (G.tau u) (G.tau v) := by
  rcases h with ⟨w⟩
  exact ⟨w.mapTau⟩

theorem reach_tau_iff {u v : V} : G.Reach (G.tau u) (G.tau v) ↔ G.Reach u v := by
  constructor
  · intro h
    have h' := G.reach_tau h
    rw [G.tau_invol u, G.tau_invol v] at h'
    exact h'
  · exact G.reach_tau

theorem reach_tau_s0_iff (v : V) : G.Reach (G.tau G.s0) v ↔ G.Reach G.s0 (G.tau v) := by
  have h := G.reach_tau_iff (u := G.s0) (v := G.tau v)
  rw [G.tau_invol v] at h
  exact h

/-- Splitting reachability at any vertex occurring along a concrete walk. -/
theorem walk_mem_reach_split {u v x : V} (w : G.Walk u v) (hx : x ∈ w.vertices) :
    G.Reach u x ∧ G.Reach x v := by
  induction w with
  | nil u =>
    cases hx with
    | head => exact ⟨G.reach_refl _, G.reach_refl _⟩
    | tail _ hnil => cases hnil
  | cons h rest ih =>
    cases hx with
    | head => exact ⟨G.reach_refl _, ⟨Walk.cons h rest⟩⟩
    | tail _ hmem =>
      have ⟨h₁, h₂⟩ := ih hmem
      rcases h₁ with ⟨w₁⟩
      exact ⟨⟨Walk.cons h w₁⟩, h₂⟩

/-- The **Paired Sea** `P := R(s0) ∩ R(tau s0)`. -/
def Paired (v : V) : Prop :=
  G.Reach G.s0 v ∧ G.Reach (G.tau G.s0) v

/-- The **Unpaired Core** `U := R(s0) \ R(tau s0)`. -/
def Unpaired (v : V) : Prop :=
  G.Reach G.s0 v ∧ ¬ G.Reach (G.tau G.s0) v

theorem paired_iff_tau_reach (v : V) :
    G.Paired v ↔ G.Reach G.s0 v ∧ G.Reach G.s0 (G.tau v) := by
  unfold Paired
  rw [G.reach_tau_s0_iff]

theorem unpaired_iff_not_tau_reach (v : V) :
    G.Unpaired v ↔ G.Reach G.s0 v ∧ ¬ G.Reach G.s0 (G.tau v) := by
  unfold Unpaired
  rw [G.reach_tau_s0_iff]

theorem paired_disjoint_unpaired {v : V} (hp : G.Paired v) (hu : G.Unpaired v) : False :=
  hu.2 hp.2

theorem paired_step {u v : V} (hu : G.Paired u) (he : G.Edge u v) : G.Paired v :=
  ⟨G.reach_snoc hu.1 he, G.reach_snoc hu.2 he⟩

theorem paired_reach_closed {u v : V} (hu : G.Paired u) (hr : G.Reach u v) : G.Paired v :=
  ⟨G.reach_trans hu.1 hr, G.reach_trans hu.2 hr⟩

theorem paired_tau_iff (v : V) : G.Paired v ↔ G.Paired (G.tau v) := by
  constructor
  · intro ⟨h1, h2⟩
    refine ⟨(G.reach_tau_s0_iff v).mp h2, (G.reach_tau_s0_iff (G.tau v)).mpr ?_⟩
    rw [G.tau_invol v]
    exact h1
  · intro ⟨h1, h2⟩
    have h2' := (G.reach_tau_s0_iff (G.tau v)).mp h2
    rw [G.tau_invol v] at h2'
    exact ⟨h2', (G.reach_tau_s0_iff v).mpr h1⟩

/-- **Theorem (`paired_forward_closed` — M10 Theorems 1.1 & 1.2(1)):**
    The Paired Sea `P` is forward-closed under all legal edges (`u ∈ P ∧ Edge u v → v ∈ P`)
    and strictly `tau`-invariant (`u ∈ P ↔ tau u ∈ P`). Completely axiom-free. -/
theorem paired_forward_closed :
    (∀ {u v : V}, G.Paired u → G.Edge u v → G.Paired v) ∧
    (∀ v : V, G.Paired v ↔ G.Paired (G.tau v)) :=
  ⟨fun hu he => G.paired_step hu he, fun v => G.paired_tau_iff v⟩

theorem unpaired_step_backward {u v : V}
    (hru : G.Reach G.s0 u) (he : G.Edge u v) (hv : G.Unpaired v) :
    G.Unpaired u :=
  ⟨hru, fun htau => hv.2 (G.reach_snoc htau he)⟩

/-- **Theorem (`unpaired_backward_closed` — M10 Theorem 1.2(3)):**
    Total Path-Confinement: EVERY directed walk `s0 ~> v` ending in the Unpaired Core
    `U` stays 100% inside `U` and never visits any vertex of the Paired Sea `P`.
    Completely axiom-free. -/
theorem unpaired_backward_closed {v : V} (w : G.Walk G.s0 v) (hv : G.Unpaired v) :
    ∀ x ∈ w.vertices, G.Unpaired x ∧ ¬ G.Paired x := by
  intro x hx
  have ⟨hux, hxv⟩ := G.walk_mem_reach_split w hx
  have hnotTau : ¬ G.Reach (G.tau G.s0) x := fun htau =>
    hv.2 (G.reach_trans htau hxv)
  exact ⟨⟨hux, hnotTau⟩, fun hp => hnotTau hp.2⟩

/-!
### Part 3: The Master Cage-Exit Cutset Reduction Theorem & Path-Level `noCastlingUsed` Sink
-/

/-- Constructive (axiom-free) first-exit edge extraction along any walk leaving a decidable
    cage `C` (`C a` and `¬ C b`), keeping the ENTIRE prefix `w₁` strictly inside `C`. -/
theorem walk_exit_cutset_dec {C : V → Prop} [DecidablePred C] {a b : V}
    (w : G.Walk a b) (ha : C a) (hb : ¬ C b) :
    ∃ (u v : V) (w₁ : G.Walk a u),
      (∀ x ∈ w₁.vertices, C x) ∧ C u ∧ G.Edge u v ∧ ¬ C v ∧ G.Reach v b := by
  induction w with
  | nil u =>
    exact absurd ha hb
  | cons h rest ih =>
    rename_i u v w_end
    by_cases hv : C v
    · rcases ih hv hb with ⟨u', v', w₁, hall, hCu', he, hnv', hvb⟩
      refine ⟨u', v', Walk.cons h w₁, ?_, hCu', he, hnv', hvb⟩
      intro x hx
      cases hx with
      | head => exact ha
      | tail _ hmem => exact hall x hmem
    · refine ⟨u, v, Walk.nil u, ?_, ha, h, hv, ⟨rest⟩⟩
      intro x hx
      cases hx with
      | head => exact ha
      | tail _ hnil => cases hnil

/-- Classical first-exit edge extraction for an arbitrary (possibly undecidable) cage `C`,
    keeping the ENTIRE prefix `w₁` strictly inside `C`. -/
theorem walk_exit_cutset {C : V → Prop} {a b : V}
    (w : G.Walk a b) (ha : C a) (hb : ¬ C b) :
    ∃ (u v : V) (w₁ : G.Walk a u),
      (∀ x ∈ w₁.vertices, C x) ∧ C u ∧ G.Edge u v ∧ ¬ C v ∧ G.Reach v b := by
  induction w with
  | nil u =>
    exact absurd ha hb
  | cons h rest ih =>
    rename_i u v w_end
    rcases Classical.em (C v) with hv | hv
    · rcases ih hv hb with ⟨u', v', w₁, hall, hCu', he, hnv', hvb⟩
      refine ⟨u', v', Walk.cons h w₁, ?_, hCu', he, hnv', hvb⟩
      intro x hx
      cases hx with
      | head => exact ha
      | tail _ hmem => exact hall x hmem
    · refine ⟨u, v, Walk.nil u, ?_, ha, h, hv, ⟨rest⟩⟩
      intro x hx
      cases hx with
      | head => exact ha
      | tail _ hnil => cases hnil

/-- Forward-closedness of a sink set `Z` lifts along arbitrary directed walks. -/
theorem forward_closed_reach {Z : V → Prop}
    (hZ : ∀ {u v}, Z u → G.Edge u v → Z v) {a b : V}
    (ha : Z a) (hr : G.Reach a b) : Z b := by
  rcases hr with ⟨w⟩
  induction w with
  | nil _ => exact ha
  | cons h _ ih => exact ih (hZ ha h)

/-- Any walk staying inside a set `S` whose internal edges forbid `isCastle` satisfies `NoCastle`. -/
theorem walk_noCastle_of_inside {S : V → Prop} {isCastle : V → V → Prop}
    (hNoCast : ∀ {u v}, S u → G.Edge u v → S v → ¬ isCastle u v)
    {a b : V} (w : G.Walk a b) (hall : ∀ x ∈ w.vertices, S x) :
    w.NoCastle isCastle := by
  induction w with
  | nil _ => trivial
  | cons h rest ih =>
    have hu : S _ := hall _ List.mem_cons_self
    have hv : S _ := hall _ (List.mem_cons_of_mem _ rest.start_mem_vertices)
    exact ⟨hNoCast hu h hv, ih (fun x hx => hall x (List.mem_cons_of_mem _ hx))⟩

/-- Any walk starting in a forward-closed set `crZero` that forbids castling satisfies `NoCastle`. -/
theorem walk_noCastle_of_forward_sink {crZero : V → Prop} {isCastle : V → V → Prop}
    (hClosed : ∀ {u v}, crZero u → G.Edge u v → crZero v)
    (hNoCast : ∀ {u v}, crZero u → G.Edge u v → ¬ isCastle u v)
    {a b : V} (ha : crZero a) (w : G.Walk a b) :
    w.NoCastle isCastle := by
  induction w with
  | nil _ => trivial
  | cons h _ ih => exact ⟨hNoCast ha h, ih (hClosed ha h)⟩

/-- Core Cage-Exit Cutset theorem (decidable cage, 100% axiom-free):
    if `s0 ∈ C`, `C ∩ M = ∅`, and every exit edge from a reachable vertex of `C`
    lands either in `P` or in a forward-closed vampire-free sink `Z`, then
    every reachable checkmate lies in `P` (`U ∩ M = ∅`). -/
theorem cage_exit_cutset_no_vampires_dec
    (C Z : V → Prop) [DecidablePred C]
    (hs0 : C G.s0)
    (hNoMate : ∀ v, C v → ¬ G.isMate v)
    (hZ_closed : ∀ {u v}, Z u → G.Edge u v → Z v)
    (hZ_vampFree : ∀ v, Z v → G.isMate v → G.Reach G.s0 v → G.Paired v)
    (hExit : ∀ {u v}, G.Reach G.s0 u → C u → G.Edge u v → ¬ C v → G.Paired v ∨ Z v) :
    (∀ m, G.isMate m → G.Reach G.s0 m → G.Paired m) ∧
    (∀ m, G.isMate m → ¬ G.Unpaired m) := by
  have hMain : ∀ m, G.isMate m → G.Reach G.s0 m → G.Paired m := by
    intro m hm hreach
    have hnotC : ¬ C m := fun hCm => hNoMate m hCm hm
    rcases hreach with ⟨w⟩
    rcases G.walk_exit_cutset_dec w hs0 hnotC with ⟨u, v, w₁, _, hCu, he, hnv, hvm⟩
    cases hExit ⟨w₁⟩ hCu he hnv with
    | inl hPv => exact G.paired_reach_closed hPv hvm
    | inr hZv =>
      have hZm : Z m := G.forward_closed_reach hZ_closed hZv hvm
      exact hZ_vampFree m hZm hm ⟨w⟩
  exact ⟨hMain, fun m hm hu => (hMain m hm hu.1) |> fun hp => hu.2 hp.2⟩

/-- Exact constructive `tau`-bijection between reachable White checkmates and
    reachable Black checkmates whenever `U ∩ M = ∅` (100% axiom-free). -/
def tauBijectionOfNoVampires
    (hPaired : ∀ m, G.isMate m → G.Reach G.s0 m → G.Paired m) :
    Bijection { m : V // G.isMateW m ∧ G.Reach G.s0 m }
              { m : V // G.isMateB m ∧ G.Reach G.s0 m } where
  toFun := fun ⟨m, hmW, hr⟩ =>
    let hp : G.Paired m := hPaired m (Or.inl hmW) hr
    ⟨G.tau m, (G.tau_mateB m).mpr hmW, (G.reach_tau_s0_iff m).mp hp.2⟩
  invFun := fun ⟨m, hmB, hr⟩ =>
    let hp : G.Paired m := hPaired m (Or.inr hmB) hr
    ⟨G.tau m, (G.tau_mateW m).mpr hmB, (G.reach_tau_s0_iff m).mp hp.2⟩
  left_inv := fun ⟨m, _, _⟩ => Subtype.ext (G.tau_invol m)
  right_inv := fun ⟨m, _, _⟩ => Subtype.ext (G.tau_invol m)

/-- Helper lifting pointwise pairing of all reachable checkmates to global AND
    all-layer finite cardinality equality `|M_W ∩ R(s0)| = |M_B ∩ R(s0)|`. -/
theorem wb_eq_of_all_mates_paired
    {L : Type} [DecidableEq L]
    (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    [DecidablePred G.isMateW]
    [DecidablePred G.isMateB]
    (hPaired : ∀ m, G.isMate m → G.Reach G.s0 m → G.Paired m)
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
  have hNoVamp : ∀ m, G.isMate m → ¬ G.Unpaired m :=
    fun m hm hu => hu.2 (hPaired m hm hu.1).2
  have hBij : Nonempty (Bijection { m : V // G.isMateW m ∧ G.Reach G.s0 m }
                                  { m : V // G.isMateB m ∧ G.Reach G.s0 m }) :=
    ⟨G.tauBijectionOfNoVampires hPaired⟩
  have hReachTauMate : ∀ v, G.isMate v → (G.Reach G.s0 (G.tau v) ↔ G.Reach G.s0 v) := by
    intro v hv
    constructor
    · intro hr
      have hv' : G.isMate (G.tau v) := (G.tau_mate v).mpr hv
      have hp' := hPaired (G.tau v) hv' hr
      have hr' := (G.reach_tau_s0_iff (G.tau v)).mp hp'.2
      rw [G.tau_invol v] at hr'
      exact hr'
    · intro hr
      exact (G.reach_tau_s0_iff v).mp (hPaired v hv hr).2
  have hGlobal :
      cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v) =
      cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v) := by
    have hinv := cardP_involution F G.tau G.tau_invol (fun v => G.isMateW v ∧ G.Reach G.s0 v)
    rw [← hinv]
    apply cardP_congr F
    intro v
    constructor
    · rintro ⟨hW, hR⟩
      have hB : G.isMateB v := (G.tau_mateW v).mp hW
      exact ⟨hB, (hReachTauMate v (Or.inr hB)).mp hR⟩
    · rintro ⟨hB, hR⟩
      exact ⟨(G.tau_mateW v).mpr hB, (hReachTauMate v (Or.inr hB)).mpr hR⟩
  have hStrat : ∀ ℓ : L,
      cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v ∧ layer v = ℓ) =
      cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v ∧ layer v = ℓ) := by
    intro ℓ
    have hinv := cardP_involution F G.tau G.tau_invol
      (fun v => G.isMateW v ∧ G.Reach G.s0 v ∧ layer v = ℓ)
    rw [← hinv]
    apply cardP_congr F
    intro v
    rw [hlayer_tau v]
    constructor
    · rintro ⟨hW, hR, hL⟩
      have hB : G.isMateB v := (G.tau_mateW v).mp hW
      exact ⟨hB, (hReachTauMate v (Or.inr hB)).mp hR, hL⟩
    · rintro ⟨hB, hR, hL⟩
      exact ⟨(G.tau_mateW v).mpr hB, (hReachTauMate v (Or.inr hB)).mpr hR, hL⟩
  exact ⟨hNoVamp, hBij, hGlobal, hStrat⟩

/-- **THE MASTER REDUCTION THEOREM (`cage_exit_cutset_implies_wb_eq`):**
    For ANY cage `C ⊆ V` containing `s0`, and ANY forward-closed vampire-free sink `Z ⊆ V`
    (taking `Z := fun _ => False` for a pure `P`-cutset):
    if (a) `C ∩ M = ∅` (zero checkmates inside the cage), AND
       (b) every exit edge `u -> v` (`u ∈ C ∩ R(s0), v ∉ C`) lands in `P ∪ Z`,
    then:
      1. `U ∩ M = ∅` (zero vampires anywhere in `G`),
      2. `tau` restricts to an explicit two-sided bijection between reachable White
         and Black checkmates (`{m // M_W m ∧ R(s0) m} ≃ {m // M_B m ∧ R(s0) m}`),
      3. Global cardinality equality: `|M_W ∩ R(s0)| = |M_B ∩ R(s0)|`, AND
      4. Universal layer-by-layer cardinality equality across ALL `tau`-invariant strata
         (e.g., all piece counts `n` and pawn counts `p` simultaneously!):
         `∀ ℓ : L, |M_W ∩ R(s0) ∩ layer⁻¹(ℓ)| = |M_B ∩ R(s0) ∩ layer⁻¹(ℓ)|`! -/
theorem cage_exit_cutset_implies_wb_eq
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
    (hExit : ∀ {u v}, G.Reach G.s0 u → C u → G.Edge u v → ¬ C v → G.Paired v ∨ Z v)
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
    rcases G.walk_exit_cutset w hs0 hnotC with ⟨u, v, w₁, _, hCu, he, hnv, hvm⟩
    cases hExit ⟨w₁⟩ hCu he hnv with
    | inl hPv => exact G.paired_reach_closed hPv hvm
    | inr hZv =>
      have hZm : Z m := G.forward_closed_reach hZ_closed hZv hvm
      exact hZ_vampFree m hZm hm ⟨w⟩
  exact G.wb_eq_of_all_mates_paired F hPaired layer hlayer_tau

/-- **Path-Level `noCastlingUsed` Sink Reduction (`cage_exit_cutset_noCastle_sink` — `R3` Gate-2 Lock):**
    Unlike a naive terminal `cr = 0` sink (which fails if `O-O`/`O-O-O` was played before reaching
    `cr = 0`!), this theorem explicitly enforces **`noCastlingUsed` along the ENTIRE prefix**
    entering `crZero`:
    - Inside cage `C`, zero castling moves occur (`hCage_noCastle`);
    - Once `crZero` is reached, `crZero` is forward-closed (`hCrZero_closed`) and forbids all
      subsequent castling moves (`hCrZero_noCastle`);
    - `SA-19` (`hSA19`): every checkmate reachable by a `noCastlingUsed` walk is paired (`∈ P`);
    - Every cage exit `u -> v` (from a `noCastlingUsed`-reachable `u ∈ C`) either lands directly
      in `P`, OR is a **non-castling exit (`¬ isCastle u v`)** into `crZero v`.
    Then `U ∩ M = ∅`, `tau` gives an explicit bijection, and `W(ℓ) = B(ℓ)` across ALL layers `ℓ`! -/
theorem cage_exit_cutset_noCastle_sink
    {L : Type} [DecidableEq L]
    (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    [DecidablePred G.isMateW]
    [DecidablePred G.isMateB]
    (C crZero : V → Prop)
    (isCastle : V → V → Prop)
    (hs0 : C G.s0)
    (hNoMate : ∀ v, C v → ¬ G.isMate v)
    (hCage_noCastle : ∀ {u v}, C u → G.Edge u v → C v → ¬ isCastle u v)
    (hCrZero_closed : ∀ {u v}, crZero u → G.Edge u v → crZero v)
    (hCrZero_noCastle : ∀ {u v}, crZero u → G.Edge u v → ¬ isCastle u v)
    (hSA19 : ∀ m, G.isMate m → G.NoCastleReach isCastle G.s0 m → G.Paired m)
    (hExit : ∀ {u v}, G.NoCastleReach isCastle G.s0 u → C u → G.Edge u v → ¬ C v →
      G.Paired v ∨ (¬ isCastle u v ∧ crZero v))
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
    rcases G.walk_exit_cutset w hs0 hnotC with ⟨u, v, w₁, hallC, hCu, he, hnv, ⟨w₂⟩⟩
    have hw₁_nc : w₁.NoCastle isCastle := G.walk_noCastle_of_inside hCage_noCastle w₁ hallC
    cases hExit ⟨w₁, hw₁_nc⟩ hCu he hnv with
    | inl hPv => exact G.paired_reach_closed hPv ⟨w₂⟩
    | inr hCr =>
      have hw₂_nc : w₂.NoCastle isCastle :=
        G.walk_noCastle_of_forward_sink hCrZero_closed hCrZero_noCastle hCr.2 w₂
      have hfull_nc : (w₁.append (Walk.cons he w₂)).NoCastle isCastle :=
        Walk.noCastle_append w₁ (Walk.cons he w₂) hw₁_nc ⟨hCr.1, hw₂_nc⟩
      exact hSA19 m hm ⟨w₁.append (Walk.cons he w₂), hfull_nc⟩
  exact G.wb_eq_of_all_mates_paired F hPaired layer hlayer_tau

/-- Pure `P`-cutset specialization (`Z = ∅`): every exit edge from cage `C` lands directly in `P`. -/
theorem cage_exit_cutset_pure_P
    (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    [DecidablePred G.isMateW]
    [DecidablePred G.isMateB]
    (C : V → Prop)
    (hs0 : C G.s0)
    (hNoMate : ∀ v, C v → ¬ G.isMate v)
    (hExit : ∀ {u v}, G.Reach G.s0 u → C u → G.Edge u v → ¬ C v → G.Paired v) :
    (∀ m, G.isMate m → ¬ G.Unpaired m) ∧
    cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v) =
      cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v) := by
  have h := G.cage_exit_cutset_implies_wb_eq F C (fun _ => False) hs0 hNoMate
    (fun hF _ => False.elim hF)
    (fun _ hF _ _ => False.elim hF)
    (fun hru hCu he hnv => Or.inl (hExit hru hCu he hnv))
    (fun _ => ()) (fun _ => rfl)
  exact ⟨h.1, h.2.2.1⟩

/-- **Separator Characterization (M10 Corollary 1.3(3)):**
    `U ∩ M = ∅` holds IF AND ONLY IF the Paired Sea `P` is a directed `(s0, M)`-vertex
    separator (every walk from `s0` to any checkmate visits `P`). -/
theorem separator_iff_no_vampires :
    (∀ m, G.isMate m → ¬ G.Unpaired m) ↔
    (∀ m, G.isMate m → ∀ w : G.Walk G.s0 m, ∃ x ∈ w.vertices, G.Paired x) := by
  constructor
  · intro hNoVamp m hm w
    refine ⟨m, w.end_mem_vertices, ⟨⟨w⟩, ?_⟩⟩
    rcases Classical.em (G.Reach (G.tau G.s0) m) with htau | hntau
    · exact htau
    · exact False.elim (hNoVamp m hm ⟨⟨w⟩, hntau⟩)
  · intro hSep m hm hu
    rcases hu.1 with ⟨w⟩
    rcases hSep m hm w with ⟨x, hx, hPx⟩
    have ⟨_, hxm⟩ := G.walk_mem_reach_split w hx
    exact hu.2 (G.paired_reach_closed hPx hxm).2

/-- Canonical `Checkmate.MateSystem` on the checkmate subtype `{ v : V // G.isMate v }`,
    requiring ZERO extra hypotheses on non-checkmate vertices. -/
def mateSystemOf
    (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    [DecidablePred G.isMateW]
    [DecidablePred G.isMateB] :
    MateSystem { v : V // G.isMate v } where
  finite := finiteSubtype F G.isMate
  winner := fun ⟨v, _⟩ => if G.isMateW v then Color.white else Color.black
  J := fun ⟨v, hv⟩ => ⟨G.tau v, (G.tau_mate v).mpr hv⟩
  J_invol := fun ⟨v, _⟩ => Subtype.ext (G.tau_invol v)
  J_winner := fun ⟨v, hv⟩ => by
    by_cases hW : G.isMateW v
    · have hB : G.isMateB (G.tau v) := (G.tau_mateB v).mpr hW
      have hnotW : ¬ G.isMateW (G.tau v) := fun hW' => G.mate_disjoint (G.tau v) ⟨hW', hB⟩
      simp [hW, hnotW]
    · have hB : G.isMateB v := by
        cases hv with
        | inl h => exact absurd h hW
        | inr h => exact h
      have hW' : G.isMateW (G.tau v) := (G.tau_mateW v).mpr hB
      simp [hW, hW']
  reachable := fun ⟨v, _⟩ => decide (G.Reach G.s0 v)

/-- Direct non-vacuous bridge from `cage_exit_cutset_implies_wb_eq` into Wave-1's
    `Checkmate.MateSystem` on `{ v : V // G.isMate v }`: proves `UniversalPairing`,
    `ColorEquality`, `EvenTotal`, and exact `W`/`B` cardinality agreement with `cardP`
    (with ZERO extra assumptions beyond the cage-exit hypotheses!). -/
theorem cage_exit_cutset_imp_mateSystem
    (F : FiniteType V)
    [DecidablePred (G.Reach G.s0)]
    [DecidablePred G.isMateW]
    [DecidablePred G.isMateB]
    (C Z : V → Prop)
    (hs0 : C G.s0)
    (hNoMate : ∀ v, C v → ¬ G.isMate v)
    (hZ_closed : ∀ {u v}, Z u → G.Edge u v → Z v)
    (hZ_vampFree : ∀ v, Z v → G.isMate v → G.Reach G.s0 v → G.Paired v)
    (hExit : ∀ {u v}, G.Reach G.s0 u → C u → G.Edge u v → ¬ C v → G.Paired v ∨ Z v) :
    let M := G.mateSystemOf F
    M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal ∧
    M.W = cardP F (fun v => G.isMateW v ∧ G.Reach G.s0 v) ∧
    M.B = cardP F (fun v => G.isMateB v ∧ G.Reach G.s0 v) := by
  intro M
  have hMain := G.cage_exit_cutset_implies_wb_eq F C Z hs0 hNoMate hZ_closed hZ_vampFree hExit
    (fun _ => ()) (fun _ => rfl)
  have hUP : M.UniversalPairing := by
    rintro ⟨v, hv⟩ hrv
    have hr : G.Reach G.s0 v := of_decide_eq_true hrv
    have hnotU : ¬ G.Unpaired v := hMain.1 v hv
    have htau : G.Reach (G.tau G.s0) v := by
      rcases Classical.em (G.Reach (G.tau G.s0) v) with ht | hnt
      · exact ht
      · exact False.elim (hnotU ⟨hr, hnt⟩)
    have hr' : G.Reach G.s0 (G.tau v) := (G.reach_tau_s0_iff v).mp htau
    exact decide_eq_true hr'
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

/-!
### Part 4: Klein Four-Group `K_4 = ⟨τ, ρ⟩` Shadow Collapse (M10 Theorems 3.4 & 3.5)
-/

/-- Tempo-shifted / shadow-reachable set `Q := {v ∈ R(s0) : ρ(v) ∈ R(τ(s0))}` (M10 §3.4). -/
def ShadowReach (rho : V → V) (v : V) : Prop :=
  G.Reach G.s0 v ∧ G.Reach (G.tau G.s0) (rho v)

/-- Board-symmetric locus `V_sym := Fix(τ ∘ ρ) = {v : τ(v) = ρ(v)}`. -/
def BoardSym (rho : V → V) (v : V) : Prop :=
  G.tau v = rho v

theorem shadowReach_iff_tau_rho (rho : V → V) (v : V) :
    G.ShadowReach rho v ↔ G.Reach G.s0 v ∧ G.Reach G.s0 (G.tau (rho v)) := by
  unfold ShadowReach
  rw [G.reach_tau_s0_iff (rho v)]

/-- Klein four-group involutive law for commuting involutions `tau, rho`. -/
theorem k4_composition_invol (rho : V → V)
    (hrho_invol : ∀ v, rho (rho v) = v)
    (hcomm : ∀ v, G.tau (rho v) = rho (G.tau v)) :
    ∀ v, G.tau (rho (G.tau (rho v))) = v := by
  intro v
  rw [hcomm (G.tau (rho v)), G.tau_invol (rho v), hrho_invol v]

/-- **Theorem (`k4_shadow_collapse` — M10 Theorem 3.4(1)):**
    Exact Quotient Criterion for `P`-Absorption: if `v ∈ Q` (`ShadowReach rho v`)
    AND there exists any directed turn-reversal walk `ρ(v) ~> v` in `G`, then
    `v ∈ P` (`Paired v`). Completely axiom-free! -/
theorem k4_shadow_collapse (rho : V → V) {v : V}
    (hQ : G.ShadowReach rho v) (hRev : G.Reach (rho v) v) :
    G.Paired v :=
  ⟨hQ.1, G.reach_trans hQ.2 hRev⟩

/-- **Symmetric-Hub Specialization (M10 Theorem 3.4(2)):**
    On the board-symmetric locus `V_sym` (`tau w = rho w`), `w ∈ R(s0)` automatically
    implies `w ∈ Q`, and any reachability `s0 ~> rho w` (in particular `w ~> rho w`)
    immediately forces `w ∈ P`. Completely axiom-free. -/
theorem k4_sym_hub_collapse (rho : V → V) {w : V}
    (hSym : G.BoardSym rho w) (hR : G.Reach G.s0 w) :
    G.ShadowReach rho w ∧ (G.Reach G.s0 (rho w) → G.Paired w) := by
  have hQ : G.ShadowReach rho w := by
    refine ⟨hR, (G.reach_tau_s0_iff (rho w)).mpr ?_⟩
    rw [← hSym, G.tau_invol w]
    exact hR
  refine ⟨hQ, fun hRrho => ⟨hR, (G.reach_tau_s0_iff w).mpr ?_⟩⟩
  rw [hSym]
  exact hRrho

/-- **Exact Regime A / Regime B Dichotomy (M10 Theorem 3.4(3)):**
    Every unpaired vertex `v ∈ U` falls into strictly one of two disjoint regimes:
    - **Regime A** (Parity-Locked Core): `v ∈ Q` and ZERO walks `ρ(v) ~> v` exist in `G`.
    - **Regime B** (Board-Asymmetric Core): neither `v` nor `ρ(v)` is reachable from `τ(s0)`. -/
theorem k4_regime_dichotomy (rho : V → V) {v : V} (hv : G.Unpaired v) :
    ((G.ShadowReach rho v ∧ ¬ G.Reach (rho v) v) ∨
     (¬ G.Reach (G.tau G.s0) v ∧ ¬ G.Reach (G.tau G.s0) (rho v))) ∧
    ¬ ((G.ShadowReach rho v ∧ ¬ G.Reach (rho v) v) ∧
       (¬ G.Reach (G.tau G.s0) v ∧ ¬ G.Reach (G.tau G.s0) (rho v))) := by
  constructor
  · rcases Classical.em (G.Reach (G.tau G.s0) (rho v)) with hrho | hrho
    · refine Or.inl ⟨⟨hv.1, hrho⟩, fun hrev => ?_⟩
      exact hv.2 (G.k4_shadow_collapse rho ⟨hv.1, hrho⟩ hrev).2
    · exact Or.inr ⟨hv.2, hrho⟩
  · rintro ⟨⟨⟨_, hrho⟩, _⟩, ⟨_, hnotRho⟩⟩
    exact hnotRho hrho

/-- **3-Ply Shuttle-Lift `Q`-Propagation (M10 Theorem 3.5(2)):**
    If `u ∈ Q`, `u -> v`, and a 3-ply commuting shuttle walk `ρ(u) -> x1 -> x2 -> ρ(v)`
    exists in `G`, then `v ∈ Q`. Completely axiom-free. -/
theorem k4_shuttle_lift (rho : V → V) {u v x1 x2 : V}
    (hu : G.ShadowReach rho u)
    (huv : G.Edge u v)
    (he1 : G.Edge (rho u) x1)
    (he2 : G.Edge x1 x2)
    (he3 : G.Edge x2 (rho v)) :
    G.ShadowReach rho v :=
  ⟨G.reach_snoc hu.1 huv,
   G.reach_trans hu.2 ⟨Walk.cons he1 (Walk.cons he2 (Walk.cons he3 (Walk.nil (rho v))))⟩⟩

/-!
### Part 5: General `Z/2Z` Bipartite Parity Cage Theorem (`bipartite_parity_cage_sound`)
-/

/-- **Theorem (`bipartite_parity_cage_sound` — General Graph Form, M10 Thms 2.1 & 4.4):**
    Suppose `K ⊆ V` is a backward-closed subgraph (`Edge u v → K v → K u`) carrying a
    `Z/2Z` parity invariant `phi : V → Bool` that is conserved along every edge inside `K`
    and takes opposite values on `s0` and `tau s0` (`phi (tau s0) = !(phi s0)`).
    Then:
      1. Every walk `s0 ~> v` ending in `K` satisfies `phi v = phi s0`,
      2. Every walk `tau s0 ~> v` ending in `K` satisfies `phi v = !(phi s0)`,
      3. `K ∩ P = ∅` and `K ∩ R(s0) ⊆ U`, and
      4. NO vertex `v ∈ K` with `phi v = phi s0` is reachable from `tau s0`!
    Completely axiom-free! -/
theorem bipartite_parity_cage_sound
    (K : V → Prop) (phi : V → Bool)
    (hK_back : ∀ {u v}, G.Edge u v → K v → K u)
    (hPhi_edge : ∀ {u v}, K u → K v → G.Edge u v → phi v = phi u)
    (hPhi_start : phi (G.tau G.s0) = !(phi G.s0)) :
    (∀ v, K v → G.Reach G.s0 v → phi v = phi G.s0) ∧
    (∀ v, K v → G.Reach (G.tau G.s0) v → phi v = !(phi G.s0)) ∧
    (∀ v, K v → ¬ G.Paired v) ∧
    (∀ v, K v → G.Reach G.s0 v → G.Unpaired v) ∧
    (∀ v, K v → phi v = phi G.s0 → ¬ G.Reach (G.tau G.s0) v) := by
  have hWalkPhi : ∀ {a b : V}, G.Walk a b → K b → phi b = phi a := by
    intro a b w
    induction w with
    | nil _ => intro _; rfl
    | cons h rest ih =>
      intro hKb
      have hBack : ∀ {x y : V}, G.Walk x y → K y → K x := by
        intro x y w'
        induction w' with
        | nil _ => intro hx; exact hx
        | cons h' _ ih' => intro hy; exact hK_back h' (ih' hy)
      have hKv : K _ := hBack rest hKb
      have hKu : K _ := hK_back h hKv
      rw [ih hKb, hPhi_edge hKu hKv h]
  have hFromS0 : ∀ v, K v → G.Reach G.s0 v → phi v = phi G.s0 := by
    intro v hKv ⟨w⟩; exact hWalkPhi w hKv
  have hFromTau : ∀ v, K v → G.Reach (G.tau G.s0) v → phi v = !(phi G.s0) := by
    intro v hKv ⟨w⟩
    rw [hWalkPhi w hKv, hPhi_start]
  have hNoBool : ∀ b : Bool, b ≠ !b := by
    intro b; cases b <;> decide
  have hNoP : ∀ v, K v → ¬ G.Paired v := by
    intro v hKv hp
    have h1 := hFromS0 v hKv hp.1
    have h2 := hFromTau v hKv hp.2
    rw [h1] at h2
    exact hNoBool (phi G.s0) h2
  have hSubU : ∀ v, K v → G.Reach G.s0 v → G.Unpaired v := by
    intro v hKv hr
    exact ⟨hr, fun htau => hNoP v hKv ⟨hr, htau⟩⟩
  have hUnreachTau : ∀ v, K v → phi v = phi G.s0 → ¬ G.Reach (G.tau G.s0) v := by
    intro v hKv hphi htau
    have h2 := hFromTau v hKv htau
    rw [hphi] at h2
    exact hNoBool (phi G.s0) h2
  exact ⟨hFromS0, hFromTau, hNoP, hSubU, hUnreachTau⟩

end SymGameGraph

/-!
### Part 6: Concrete 8×8 Knight-Square-Color Parity & Chess960 `RKNNBBQR` `P_1` Unreachability
(M4 §1, M9 Theorem 1.2 & Theorem 5.3)
-/

/-- 8×8 chessboard square `(file, rank)` with `a..h = 0..7`, `1..8 = 0..7`. -/
abbrev Square := Fin 8 × Fin 8

/-- Exact checkerboard square color parity `(file + rank) mod 2` (`false` = dark, `true` = light).
    E.g., `a1 = (0,0)` is dark (`false`), `b1 = (1,0)` is light (`true`), `c1 = (2,0)` is dark (`false`). -/
def sqColor (sq : Square) : Bool :=
  (sq.1.val + sq.2.val) % 2 == 1

/-- Exact 8×8 Knight move relation `(±1, ±2)` or `(±2, ±1)`. -/
def IsKnightMove (a b : Square) : Prop :=
  ((a.1.val + 1 = b.1.val ∨ b.1.val + 1 = a.1.val) ∧
   (a.2.val + 2 = b.2.val ∨ b.2.val + 2 = a.2.val)) ∨
  ((a.1.val + 2 = b.1.val ∨ b.1.val + 2 = a.1.val) ∧
   (a.2.val + 1 = b.2.val ∨ b.2.val + 1 = a.2.val))

/-- Every legal Knight move on the 8×8 board strictly flips checkerboard square color. -/
theorem knightMove_flips_sqColor {a b : Square} (h : IsKnightMove a b) :
    sqColor b = !(sqColor a) := by
  unfold sqColor
  rcases h with ⟨hf, hr⟩ | ⟨hf, hr⟩
  · rcases hf with hf | hf <;> rcases hr with hr | hr <;>
    · have hmod : (b.1.val + b.2.val) % 2 = 1 - (a.1.val + a.2.val) % 2 := by omega
      cases hm : (a.1.val + a.2.val) % 2 with
      | zero => rw [hmod, hm]; rfl
      | succ k =>
        have hk : k = 0 := by omega
        subst hk
        rw [hmod, hm]; rfl
  · rcases hf with hf | hf <;> rcases hr with hr | hr <;>
    · have hmod : (b.1.val + b.2.val) % 2 = 1 - (a.1.val + a.2.val) % 2 := by omega
      cases hm : (a.1.val + a.2.val) % 2 with
      | zero => rw [hmod, hm]; rfl
      | succ k =>
        have hk : k = 0 := by omega
        subst hk
        rw [hmod, hm]; rfl

/-- Symmetric `Z/2Z` square-color sum of two identical knights of the same color. -/
def knightPairParity (n1 n2 : Square) : Bool :=
  xor (sqColor n1) (sqColor n2)

/-- Swapping two identical knights leaves their `Z/2Z` color parity strictly invariant.
    (Resolves the M4/M9/M10 identical-knight permutation subtlety.) -/
theorem knightPairParity_swap (n1 n2 : Square) :
    knightPairParity n2 n1 = knightPairParity n1 n2 := by
  unfold knightPairParity
  cases sqColor n1 <;> cases sqColor n2 <;> rfl

/-- Any legal move of either knight in a pair — even composed with swapping the two
    identical knights' labels — strictly flips `knightPairParity`. -/
theorem knightPairParity_step {n1 n2 n1' n2' : Square}
    (h : (IsKnightMove n1 n1' ∧ n2' = n2) ∨
         (n1' = n1 ∧ IsKnightMove n2 n2') ∨
         (IsKnightMove n1 n2' ∧ n1' = n2) ∨
         (n2' = n1 ∧ IsKnightMove n2 n1')) :
    knightPairParity n1' n2' = !(knightPairParity n1 n2) := by
  unfold knightPairParity
  rcases h with ⟨hm, hEq⟩ | ⟨hEq, hm⟩ | ⟨hm, hEq⟩ | ⟨hEq, hm⟩
  · rw [hEq, knightMove_flips_sqColor hm]; cases sqColor n1 <;> cases sqColor n2 <;> rfl
  · rw [hEq, knightMove_flips_sqColor hm]; cases sqColor n1 <;> cases sqColor n2 <;> rfl
  · rw [hEq, knightMove_flips_sqColor hm]; cases sqColor n1 <;> cases sqColor n2 <;> rfl
  · rw [hEq, knightMove_flips_sqColor hm]; cases sqColor n1 <;> cases sqColor n2 <;> rfl

/-- Exact Chess960 `RKNNBBQR` parity-locked cage state (M9 Theorem 5.3):
    captures = 0, castling rights `{K, Q, k, q}` intact (freezing `Ra1, Kb1, Rh1, ra8, kb8, rh8`),
    all 15 non-`b7` pawns fixed (freezing all 6 sliders `Be1, Bf1, Qg1, be8, bf8, qg8`),
    tracking the 4 knights `(wN1, wN2, bN1, bN2)` (with full identical-knight swap freedom!),
    the single monotone push `b7 -> b6` (`b7Moved`), and side to move `turn`. -/
structure RKNNState where
  wN1 : Square
  wN2 : Square
  bN1 : Square
  bN2 : Square
  b7Moved : Bool
  turn : Color
  deriving DecidableEq, Repr

/-- Helper predicate for one legal step of an unordered knight pair (allowing identity swaps). -/
def KnightPairStep (n1 n2 n1' n2' : Square) : Prop :=
  (IsKnightMove n1 n1' ∧ n2' = n2) ∨
  (n1' = n1 ∧ IsKnightMove n2 n2') ∨
  (IsKnightMove n1 n2' ∧ n1' = n2) ∨
  (n2' = n1 ∧ IsKnightMove n2 n1')

/-- Legal parity-cage transitions in Chess960 `RKNNBBQR` (including arbitrary identical-knight
    permutations on every move and the unique 1-step pawn push `b7 -> b6`). -/
inductive RKNNStep : RKNNState → RKNNState → Prop where
  | whiteKnight {s s' : RKNNState}
      (hturn : s.turn = Color.white)
      (hturn' : s'.turn = Color.black)
      (hWN : KnightPairStep s.wN1 s.wN2 s'.wN1 s'.wN2)
      (hBN : s'.bN1 = s.bN1 ∧ s'.bN2 = s.bN2)
      (hB7 : s'.b7Moved = s.b7Moved) :
      RKNNStep s s'
  | blackKnight {s s' : RKNNState}
      (hturn : s.turn = Color.black)
      (hturn' : s'.turn = Color.white)
      (hWN : s'.wN1 = s.wN1 ∧ s'.wN2 = s.wN2)
      (hBN : KnightPairStep s.bN1 s.bN2 s'.bN1 s'.bN2)
      (hB7 : s'.b7Moved = s.b7Moved) :
      RKNNStep s s'
  | blackB7Push {s s' : RKNNState}
      (hturn : s.turn = Color.black)
      (hturn' : s'.turn = Color.white)
      (hWN : s'.wN1 = s.wN1 ∧ s'.wN2 = s.wN2)
      (hBN : s'.bN1 = s.bN1 ∧ s'.bN2 = s.bN2)
      (hB7_pre : s.b7Moved = false)
      (hB7_post : s'.b7Moved = true) :
      RKNNStep s s'

/-- Concrete directed walk in the Chess960 `RKNNBBQR` parity-locked cage. -/
inductive RKNNWalk : RKNNState → RKNNState → Type where
  | nil (s : RKNNState) : RKNNWalk s s
  | cons {s₁ s₂ s₃ : RKNNState} (h : RKNNStep s₁ s₂) (rest : RKNNWalk s₂ s₃) : RKNNWalk s₁ s₃

def RKNNWalk.length {s₁ s₂ : RKNNState} : RKNNWalk s₁ s₂ → Nat
  | .nil _ => 0
  | .cons _ rest => rest.length + 1

/-- Exact `Z/2Z` global parity potential for the `RKNNBBQR` parity cage:
    `Φ(s) = χ(wN1) ⊕ χ(wN2) ⊕ χ(bN1) ⊕ χ(bN2) ⊕ b7Moved ⊕ 1_{turn=B}`. -/
def rknnPhi (s : RKNNState) : Bool :=
  xor (knightPairParity s.wN1 s.wN2)
      (xor (knightPairParity s.bN1 s.bN2)
           (xor s.b7Moved (s.turn == Color.black)))

theorem rknnPhi_step_invariant {s₁ s₂ : RKNNState} (h : RKNNStep s₁ s₂) :
    rknnPhi s₂ = rknnPhi s₁ := by
  unfold rknnPhi
  cases h with
  | whiteKnight hturn hturn' hWN hBN hB7 =>
    have hflip := knightPairParity_step hWN
    rw [hflip, hBN.1, hBN.2, hB7, hturn, hturn']
    cases knightPairParity s₁.wN1 s₁.wN2 <;>
    cases knightPairParity s₁.bN1 s₁.bN2 <;>
    cases s₁.b7Moved <;> rfl
  | blackKnight hturn hturn' hWN hBN hB7 =>
    have hflip := knightPairParity_step hBN
    rw [hflip, hWN.1, hWN.2, hB7, hturn, hturn']
    cases knightPairParity s₁.wN1 s₁.wN2 <;>
    cases knightPairParity s₁.bN1 s₁.bN2 <;>
    cases s₁.b7Moved <;> rfl
  | blackB7Push hturn hturn' hWN hBN hB7_pre hB7_post =>
    rw [hWN.1, hWN.2, hBN.1, hBN.2, hB7_pre, hB7_post, hturn, hturn']
    cases knightPairParity s₁.wN1 s₁.wN2 <;>
    cases knightPairParity s₁.bN1 s₁.bN2 <;> rfl

theorem rknnPhi_walk_invariant {s₁ s₂ : RKNNState} (w : RKNNWalk s₁ s₂) :
    rknnPhi s₂ = rknnPhi s₁ := by
  induction w with
  | nil _ => rfl
  | cons h _ ih => rw [ih, rknnPhi_step_invariant h]

-- Named squares for Chess960 `RKNNBBQR` (`a=0..h=7`, `1=0..8=7`)
def sqC1 : Square := (⟨2, by decide⟩, ⟨0, by decide⟩)
def sqD1 : Square := (⟨3, by decide⟩, ⟨0, by decide⟩)
def sqC8 : Square := (⟨2, by decide⟩, ⟨7, by decide⟩)
def sqD8 : Square := (⟨3, by decide⟩, ⟨7, by decide⟩)
def sqB3 : Square := (⟨1, by decide⟩, ⟨2, by decide⟩)
def sqC5 : Square := (⟨2, by decide⟩, ⟨4, by decide⟩)
def sqB7 : Square := (⟨1, by decide⟩, ⟨6, by decide⟩)
def sqA6 : Square := (⟨0, by decide⟩, ⟨5, by decide⟩)

/-- Initial state `S_0` of Chess960 `RKNNBBQR` (White to move). -/
def rknnS0 : RKNNState :=
  ⟨sqC1, sqD1, sqC8, sqD8, false, Color.white⟩

/-- Mirrored start state `S_0' = τ(S_0)` of Chess960 `RKNNBBQR` (Black to move). -/
def rknnS0' : RKNNState :=
  ⟨sqC1, sqD1, sqC8, sqD8, false, Color.black⟩

/-- Target 5-ply pure-castling vampire `P_1` (`1.Nc1-b3 b7-b6 2.Nb3-c5 nd8-b7 3.Nc5-a6#`). -/
def rknnP1 : RKNNState :=
  ⟨sqA6, sqD1, sqC8, sqB7, true, Color.black⟩

/-- Explicit 5-ply legal walk from `S_0` to `P_1` in Chess960 `RKNNBBQR`. -/
def rknnWalk_S0_to_P1 : RKNNWalk rknnS0 rknnP1 :=
  let s1 : RKNNState := ⟨sqB3, sqD1, sqC8, sqD8, false, Color.black⟩
  let s2 : RKNNState := ⟨sqB3, sqD1, sqC8, sqD8, true,  Color.white⟩
  let s3 : RKNNState := ⟨sqC5, sqD1, sqC8, sqD8, true,  Color.black⟩
  let s4 : RKNNState := ⟨sqC5, sqD1, sqC8, sqB7, true,  Color.white⟩
  have h1 : RKNNStep rknnS0 s1 :=
    RKNNStep.whiteKnight rfl rfl
      (Or.inl ⟨Or.inl ⟨Or.inr rfl, Or.inl rfl⟩, rfl⟩)
      ⟨rfl, rfl⟩ rfl
  have h2 : RKNNStep s1 s2 :=
    RKNNStep.blackB7Push rfl rfl ⟨rfl, rfl⟩ ⟨rfl, rfl⟩ rfl rfl
  have h3 : RKNNStep s2 s3 :=
    RKNNStep.whiteKnight rfl rfl
      (Or.inl ⟨Or.inl ⟨Or.inl rfl, Or.inl rfl⟩, rfl⟩)
      ⟨rfl, rfl⟩ rfl
  have h4 : RKNNStep s3 s4 :=
    RKNNStep.blackKnight rfl rfl ⟨rfl, rfl⟩
      (Or.inr (Or.inl ⟨rfl, Or.inr ⟨Or.inr rfl, Or.inr rfl⟩⟩)) rfl
  have h5 : RKNNStep s4 rknnP1 :=
    RKNNStep.whiteKnight rfl rfl
      (Or.inl ⟨Or.inr ⟨Or.inr rfl, Or.inl rfl⟩, rfl⟩)
      ⟨rfl, rfl⟩ rfl
  RKNNWalk.cons h1 (RKNNWalk.cons h2 (RKNNWalk.cons h3 (RKNNWalk.cons h4
    (RKNNWalk.cons h5 (RKNNWalk.nil rknnP1)))))

/-- **Theorem (`chess960_rknnbbqr_P1_unpaired` — M9 Theorem 5.3):**
    In the Chess960 `RKNNBBQR` `{K,Q,k,q}`-intact parity cage (allowing arbitrary
    identical-knight swaps on every move):
      1. `P_1` is reachable from `S_0` in **exactly 5 plies**,
      2. `P_1` — and EVERY identical-knight permutation of `P_1`'s White/Black knight pairs —
         is **strictly unreachable from `S_0'`** along ANY legal walk of ANY length! -/
theorem chess960_rknnbbqr_P1_unpaired :
    rknnWalk_S0_to_P1.length = 5 ∧
    ∀ s : RKNNState,
      ((s.wN1 = sqA6 ∧ s.wN2 = sqD1) ∨ (s.wN1 = sqD1 ∧ s.wN2 = sqA6)) →
      ((s.bN1 = sqC8 ∧ s.bN2 = sqB7) ∨ (s.bN1 = sqB7 ∧ s.bN2 = sqC8)) →
      s.b7Moved = true →
      s.turn = Color.black →
      ¬ Nonempty (RKNNWalk rknnS0' s) := by
  refine ⟨rfl, ?_⟩
  intro s hw hb hb7 hturn ⟨w⟩
  have hinv := rknnPhi_walk_invariant w
  have hs0' : rknnPhi rknnS0' = true := by decide
  have hs : rknnPhi s = false := by
    unfold rknnPhi
    rcases hw with ⟨hw1, hw2⟩ | ⟨hw1, hw2⟩ <;>
    rcases hb with ⟨hb1, hb2⟩ | ⟨hb1, hb2⟩ <;>
    · rw [hw1, hw2, hb1, hb2, hb7, hturn]
      decide
  rw [hs, hs0'] at hinv
  cases hinv

/-!
### Part 7: Vampire Conservation, Castling-Requirement Indexing & `K_4 = ⟨τ, σ⟩` Mod-4 Laws
(M5 Theorems 2.1 & 2.9, Corollaries 2.2 & 2.6, with Referee `R3` Gate-2 Fix)
-/

/-- Partition of a `MateSystem` by **path-level castling essentiality** (NOT merely terminal
    mask `cr ≠ 0`!): `admitsNoCastleHistory x = true` iff `x` admits at least one legal
    `noCastlingUsed` history; `false` iff `x` is **castling-essential** (every legal history
    executes at least one castling move, even if terminal `cr = 0`).
    Carries ZERO symmetry assumptions on `admitsNoCastleHistory` (no smuggled `SA-19`!). -/
structure SplitMateSystem (α : Type) where
  base : MateSystem α
  admitsNoCastleHistory : α → Bool

namespace SplitMateSystem

variable {α : Type} (S : SplitMateSystem α)

/-- Induced no-castling `MateSystem` (`W_0, B_0, U_0, V_0`). -/
def sys0 : MateSystem α where
  finite := S.base.finite
  winner := S.base.winner
  J := S.base.J
  J_invol := S.base.J_invol
  J_winner := S.base.J_winner
  reachable := fun x => S.base.reachable x && S.admitsNoCastleHistory x

/-- Induced castling-essential `MateSystem` (`W_cast, B_cast, U_cast, V_cast`). -/
def sysCast : MateSystem α where
  finite := S.base.finite
  winner := S.base.winner
  J := S.base.J
  J_invol := S.base.J_invol
  J_winner := S.base.J_winner
  reachable := fun x => S.base.reachable x && !S.admitsNoCastleHistory x

theorem W_decompose : S.base.W = S.sys0.W + S.sysCast.W := by
  unfold MateSystem.W sys0 sysCast
  dsimp only
  have h := S.base.finite.card_split
    (fun x => S.base.reachable x && (S.base.winner x == Color.white))
    S.admitsNoCastleHistory
  rw [h]
  congr 1
  · apply S.base.finite.card_congr
    intro x
    cases S.base.reachable x <;> cases S.base.winner x <;> cases S.admitsNoCastleHistory x <;> rfl
  · apply S.base.finite.card_congr
    intro x
    cases S.base.reachable x <;> cases S.base.winner x <;> cases S.admitsNoCastleHistory x <;> rfl

theorem B_decompose : S.base.B = S.sys0.B + S.sysCast.B := by
  unfold MateSystem.B sys0 sysCast
  dsimp only
  have h := S.base.finite.card_split
    (fun x => S.base.reachable x && (S.base.winner x == Color.black))
    S.admitsNoCastleHistory
  rw [h]
  congr 1
  · apply S.base.finite.card_congr
    intro x
    cases S.base.reachable x <;> cases S.base.winner x <;> cases S.admitsNoCastleHistory x <;> rfl
  · apply S.base.finite.card_congr
    intro x
    cases S.base.reachable x <;> cases S.base.winner x <;> cases S.admitsNoCastleHistory x <;> rfl

/-- Conditional `U`-decomposition when `admitsNoCastleHistory` is explicitly `J`-invariant. -/
theorem U_decompose (hJ : ∀ x, S.admitsNoCastleHistory (S.base.J x) = S.admitsNoCastleHistory x) :
    S.base.U = S.sys0.U + S.sysCast.U := by
  unfold MateSystem.U sys0 sysCast
  dsimp only
  have h := S.base.finite.card_split
    (fun x => (S.base.winner x == Color.white) && S.base.reachable x && !S.base.reachable (S.base.J x))
    S.admitsNoCastleHistory
  rw [h]
  congr 1
  · apply S.base.finite.card_congr
    intro x
    rw [hJ x]
    cases S.base.winner x <;> cases S.base.reachable x <;>
    cases S.base.reachable (S.base.J x) <;> cases S.admitsNoCastleHistory x <;> rfl
  · apply S.base.finite.card_congr
    intro x
    rw [hJ x]
    cases S.base.winner x <;> cases S.base.reachable x <;>
    cases S.base.reachable (S.base.J x) <;> cases S.admitsNoCastleHistory x <;> rfl

/-- Conditional `V`-decomposition when `admitsNoCastleHistory` is explicitly `J`-invariant. -/
theorem V_decompose (hJ : ∀ x, S.admitsNoCastleHistory (S.base.J x) = S.admitsNoCastleHistory x) :
    S.base.V = S.sys0.V + S.sysCast.V := by
  unfold MateSystem.V sys0 sysCast
  dsimp only
  have h := S.base.finite.card_split
    (fun x => (S.base.winner x == Color.white) && !S.base.reachable x && S.base.reachable (S.base.J x))
    S.admitsNoCastleHistory
  rw [h]
  congr 1
  · apply S.base.finite.card_congr
    intro x
    rw [hJ x]
    cases S.base.winner x <;> cases S.base.reachable x <;>
    cases S.base.reachable (S.base.J x) <;> cases S.admitsNoCastleHistory x <;> rfl
  · apply S.base.finite.card_congr
    intro x
    rw [hJ x]
    cases S.base.winner x <;> cases S.base.reachable x <;>
    cases S.base.reachable (S.base.J x) <;> cases S.admitsNoCastleHistory x <;> rfl

/-- Helper: sum of filtered cardinalities over a `Nodup` list of disjoint buckets covering `P`. -/
private theorem sum_card_partition {Sig : Type} [DecidableEq Sig]
    (F : FiniteType α) (P : α → Bool) (f : α → Sig) (sigs : List Sig)
    (hnd : sigs.Nodup) (hcov : ∀ x, P x = true → f x ∈ sigs) :
    (sigs.map (fun s => F.card (fun x => P x && (f x == s)))).sum = F.card P := by
  induction sigs generalizing P with
  | nil =>
    simp only [List.map_nil, List.sum_nil]
    symm
    rw [F.card_eq_zero_iff]
    intro x
    cases hP : P x with
    | false => rfl
    | true => cases hcov x hP
  | cons s rest ih =>
    have ⟨hs_not_mem, hnd_rest⟩ := List.nodup_cons.mp hnd
    simp only [List.map_cons, List.sum_cons]
    have hsplit := F.card_split P (fun x => f x == s)
    rw [hsplit]
    congr 1
    have hih := ih (fun x => P x && !(f x == s)) hnd_rest (by
      intro x hx
      have hP : P x = true := by cases h1 : P x <;> simp_all
      have hne : f x ≠ s := by
        intro heq; rw [heq] at hx; simp at hx
      cases List.mem_cons.mp (hcov x hP) with
      | inl heq => exact absurd heq hne
      | inr hmem => exact hmem)
    rw [← hih]
    congr 1
    apply List.map_congr_left
    intro s' hs'
    apply F.card_congr
    intro x
    have hne : s' ≠ s := fun heq => hs_not_mem (heq ▸ hs')
    by_cases hfx : f x = s'
    · rw [hfx]
      have h1 : (s' == s) = false := beq_false_of_ne hne
      simp [h1]
    · have h2 : (f x == s') = false := beq_false_of_ne hfx
      simp [h2]

/-- **Theorem (`vampire_conservation_and_mod2` — Unconditional M5 Thms 2.1, 2.9(1) & Cor. 2.2):**
    With ZERO `J`-invariance assumptions on `admitsNoCastleHistory` (zero smuggled `SA-19`!),
    given ONLY `W = B` and `W_0 = B_0`, proves:
      1. Global Vampire Charge Neutrality: `|V_W| = |V_B|` (`S.base.U = S.base.V`),
      2. Castling-Essential Exact Balance: `W_cast = B_cast`,
      3. Castling-Parity Lock: `W_cast % 2 = B_cast % 2` and `2 ∣ (W_cast + B_cast)`,
      4. Antivampire Forcing: `0 < |V_W| → 0 < |V_B|`. -/
theorem vampire_conservation_and_mod2
    (hWB : S.base.W = S.base.B)
    (hW0B0 : S.sys0.W = S.sys0.B) :
    S.base.U = S.base.V ∧
    S.sysCast.W = S.sysCast.B ∧
    S.sysCast.W % 2 = S.sysCast.B % 2 ∧
    2 ∣ (S.sysCast.W + S.sysCast.B) ∧
    (0 < S.base.U → 0 < S.base.V) := by
  have hUV : S.base.U = S.base.V := (S.base.colorEquality_iff).mp hWB
  have hWdec := S.W_decompose
  have hBdec := S.B_decompose
  have hCastEq : S.sysCast.W = S.sysCast.B := by omega
  have hMod2 : S.sysCast.W % 2 = S.sysCast.B % 2 := by rw [hCastEq]
  have hEven : 2 ∣ (S.sysCast.W + S.sysCast.B) := ⟨S.sysCast.W, by omega⟩
  have hAnti : 0 < S.base.U → 0 < S.base.V := fun _ => by omega
  exact ⟨hUV, hCastEq, hMod2, hEven, hAnti⟩

/-- **Theorem (`vampire_conservation_indexed_by_castling_requirement` — `R3`-Locked M5 Thm 2.1):**
    Still with ZERO `admitsNoCastleHistory_J` smuggled into `SplitMateSystem`!
    Given explicit `hSA19 : S.sys0.UniversalPairing` (no-castling universal pairing) and
    `hWB : S.base.W = S.base.B`:
      1. Every true vampire of `S.base` (`reachable x ∧ ¬ reachable (J x)`) is automatically
         **castling-essential** (`admitsNoCastleHistory x = false`),
      2. `W_0 = B_0` and `W_cast = B_cast`,
      3. True castling-essential White/Black vampire counts equal `S.base.U` and `S.base.V`,
      4. Indexed by ANY `Nodup` list `nonEmptySigs` of non-empty **used-castling requirement**
         signatures (`reqSig : α → Sig` covering all castling-essential mates, NOT merely
         terminal mask `cr ≠ 0`), exact charge neutrality holds:
           `∑_{sig ∈ nonEmptySigs} |V_W^cast(sig)| = ∑_{sig ∈ nonEmptySigs} |V_B^cast(sig)|`! -/
theorem vampire_conservation_indexed_by_castling_requirement
    {Sig : Type} [DecidableEq Sig]
    (hWB : S.base.W = S.base.B)
    (hSA19 : S.sys0.UniversalPairing)
    (reqSig : α → Sig) (nonEmptySigs : List Sig) (hnd : nonEmptySigs.Nodup)
    (hcov : ∀ x, S.admitsNoCastleHistory x = false → reqSig x ∈ nonEmptySigs) :
    let castVampW : α → Bool := fun x =>
      (S.base.winner x == Color.white) && S.base.reachable x &&
      !S.base.reachable (S.base.J x) && !S.admitsNoCastleHistory x
    let castVampB : α → Bool := fun x =>
      (S.base.winner x == Color.black) && S.base.reachable x &&
      !S.base.reachable (S.base.J x) && !S.admitsNoCastleHistory x
    (∀ x, S.base.reachable x = true → S.base.reachable (S.base.J x) = false →
      S.admitsNoCastleHistory x = false) ∧
    S.sys0.W = S.sys0.B ∧
    S.sysCast.W = S.sysCast.B ∧
    S.base.finite.card castVampW = S.base.U ∧
    S.base.finite.card castVampB = S.base.V ∧
    (nonEmptySigs.map (fun sig =>
      S.base.finite.card (fun x => castVampW x && (reqSig x == sig)))).sum =
    (nonEmptySigs.map (fun sig =>
      S.base.finite.card (fun x => castVampB x && (reqSig x == sig)))).sum := by
  intro castVampW castVampB
  have hVampCast : ∀ x, S.base.reachable x = true → S.base.reachable (S.base.J x) = false →
      S.admitsNoCastleHistory x = false := by
    intro x hrx hnrJ
    cases hnc : S.admitsNoCastleHistory x with
    | false => rfl
    | true =>
      have hr0 : S.sys0.reachable x = true := by
        dsimp only [sys0]; rw [hrx, hnc]; rfl
      have hr0J := hSA19 x hr0
      dsimp only [sys0] at hr0J
      rw [hnrJ] at hr0J
      cases hr0J
  have hW0B0 : S.sys0.W = S.sys0.B := S.sys0.universalPairing_imp_colorEquality hSA19
  have hBase := S.vampire_conservation_and_mod2 hWB hW0B0
  have hCardW : S.base.finite.card castVampW = S.base.U := by
    unfold MateSystem.U
    apply S.base.finite.card_congr
    intro x
    dsimp only [castVampW]
    cases hrx : S.base.reachable x <;> cases hnrJ : S.base.reachable (S.base.J x)
    · simp
    · simp
    · rw [hVampCast x hrx hnrJ]; cases S.base.winner x <;> rfl
    · simp
  have hCardB : S.base.finite.card castVampB = S.base.V := by
    rw [S.base.V_eq_black_indexed]
    apply S.base.finite.card_congr
    intro x
    dsimp only [castVampB]
    cases hrx : S.base.reachable x <;> cases hnrJ : S.base.reachable (S.base.J x)
    · simp
    · simp
    · rw [hVampCast x hrx hnrJ]; cases S.base.winner x <;> rfl
    · simp
  have hSumW :
      (nonEmptySigs.map (fun sig =>
        S.base.finite.card (fun x => castVampW x && (reqSig x == sig)))).sum =
      S.base.finite.card castVampW := by
    apply sum_card_partition S.base.finite castVampW reqSig nonEmptySigs hnd
    intro x hx
    apply hcov x
    dsimp only [castVampW] at hx
    cases hnc : S.admitsNoCastleHistory x with
    | false => rfl
    | true => rw [hnc] at hx; simp at hx
  have hSumB :
      (nonEmptySigs.map (fun sig =>
        S.base.finite.card (fun x => castVampB x && (reqSig x == sig)))).sum =
      S.base.finite.card castVampB := by
    apply sum_card_partition S.base.finite castVampB reqSig nonEmptySigs hnd
    intro x hx
    apply hcov x
    dsimp only [castVampB] at hx
    cases hnc : S.admitsNoCastleHistory x with
    | false => rfl
    | true => rw [hnc] at hx; simp at hx
  exact ⟨hVampCast, hW0B0, hBase.2.1, hCardW, hCardB,
         by rw [hSumW, hSumB, hCardW, hCardB, hBase.1]⟩

end SplitMateSystem

/-!
### Part 8: Exact `σ`-Asymmetry & `K_4 = ⟨τ, σ⟩` Parity / Mod-4 Laws (M5 Cor. 2.6 & Thm 2.9)
-/

section K4SigmaLaws

variable {α : Type} [DecidableEq α] (M : MateSystem α)

/-- `σ`-asymmetric elements `A(S) := {x ∈ S : σ(x) ∉ S}` (M5 Corollary 2.6). -/
def sigmaAsym (sigma : α → α) (S : α → Bool) (x : α) : Bool :=
  S x && !S (sigma x)

/-- **M5 Corollary 2.6 (`sigma_parity_law`):**
    Under ANY fixed-point-free involution `σ`, `|S| ≡ |A(S)| (mod 2)`. -/
theorem sigma_parity_law
    (sigma : α → α)
    (h_invol : ∀ x, sigma (sigma x) = x)
    (h_fpf : ∀ x, sigma x ≠ x)
    (S : α → Bool) :
    ∃ k : Nat, M.finite.card S = 2 * k + M.finite.card (sigmaAsym sigma S) := by
  have hsplit := M.finite.card_split S (fun x => S (sigma x))
  have hclosed : ∀ x, (S (sigma x) && S (sigma (sigma x))) = (S x && S (sigma x)) := by
    intro x
    rw [h_invol x]
    cases S x <;> cases S (sigma x) <;> rfl
  have heven : 2 ∣ M.finite.card (fun x => S x && S (sigma x)) :=
    M.finite.even_card_of_fpf_involution sigma h_invol h_fpf
      (fun x => S x && S (sigma x)) hclosed
  rcases heven with ⟨k, hk⟩
  refine ⟨k, ?_⟩
  unfold sigmaAsym
  omega

/-- **M5 Theorem 2.9(2)-(3) (`k4_sigma_parity_and_mod4`):**
    For a second fixed-point-free involution `σ` commuting with `J` and preserving winner color
    (modeling left-right file reflection `a↔h` in chess):
      1. Under `ColorEquality` (`W = B`), `|A_W| ≡ |A_B| (mod 2)`.
      2. Under `UniversalPairing` (`U = V = 0`), `|A_W| = |A_B|` AND
         `(W + B) % 4 = (2 * |A_W|) % 4`! -/
theorem k4_sigma_parity_and_mod4
    (sigma : α → α)
    (h_invol : ∀ x, sigma (sigma x) = x)
    (h_fpf : ∀ x, sigma x ≠ x)
    (h_win : ∀ x, M.winner (sigma x) = M.winner x)
    (h_comm : ∀ x, M.J (sigma x) = sigma (M.J x)) :
    let setW : α → Bool := fun x => M.reachable x && (M.winner x == Color.white)
    let setB : α → Bool := fun x => M.reachable x && (M.winner x == Color.black)
    let cardAW : Nat := M.finite.card (sigmaAsym sigma setW)
    let cardAB : Nat := M.finite.card (sigmaAsym sigma setB)
    (M.ColorEquality → cardAW % 2 = cardAB % 2) ∧
    (M.UniversalPairing → cardAW = cardAB ∧ (M.W + M.B) % 4 = (2 * cardAW) % 4) := by
  intro setW setB cardAW cardAB
  have ⟨kW, hkW⟩ := sigma_parity_law M sigma h_invol h_fpf setW
  have ⟨kB, hkB⟩ := sigma_parity_law M sigma h_invol h_fpf setB
  have hW_eq : M.W = 2 * kW + cardAW := hkW
  have hB_eq : M.B = 2 * kB + cardAB := hkB
  constructor
  · intro hEq
    unfold MateSystem.ColorEquality at hEq
    omega
  · intro hUP
    have hReachJ : ∀ x, M.reachable (M.J x) = M.reachable x := by
      intro x
      cases hrx : M.reachable x with
      | true => exact hUP x hrx
      | false =>
        cases hJx : M.reachable (M.J x) with
        | false => rfl
        | true =>
          have hJJ := hUP (M.J x) hJx
          rw [M.J_invol, hrx] at hJJ
          cases hJJ
    have hAW_eq_AB : cardAW = cardAB := by
      dsimp only [cardAW, cardAB]
      rw [← M.finite.card_involution M.J M.J_invol]
      apply M.finite.card_congr
      intro x
      unfold sigmaAsym setW setB
      rw [hReachJ x, M.J_winner x, ← h_comm x, hReachJ (sigma x), M.J_winner (sigma x), h_win x]
      cases M.reachable x <;> cases M.reachable (sigma x) <;> cases M.winner x <;> rfl
    have hCE : M.W = M.B := M.universalPairing_imp_colorEquality hUP
    exact ⟨hAW_eq_AB, by omega⟩

end K4SigmaLaws

/-!
### Part 9: Concrete Non-Vacuity Witness & `R3` Gate-2 Separation Counterexample
-/

section CageWitness

/-- 6-vertex symmetric graph with nontrivial unpaired cage `{s0W}`, paired hub `{pW, pB}`,
    and checkmates `{mW, mB}`, witnessing `cage_exit_cutset_implies_wb_eq` constructively. -/
inductive ToyNode where
  | s0W | s0B
  | pW  | pB
  | mW  | mB
  deriving DecidableEq, Repr

private def toyTau : ToyNode → ToyNode
  | .s0W => .s0B | .s0B => .s0W
  | .pW  => .pB  | .pB  => .pW
  | .mW  => .mB  | .mB  => .mW

private def toyEdge : ToyNode → ToyNode → Prop
  | .s0W, .pW => True
  | .s0B, .pB => True
  | .pW,  .pB => True
  | .pB,  .pW => True
  | .pW,  .mW => True
  | .pB,  .mB => True
  | _,    _   => False

def toySymGraph : SymGameGraph ToyNode where
  Edge := toyEdge
  s0 := .s0W
  tau := toyTau
  tau_invol := fun v => by cases v <;> rfl
  tau_edge := fun {u v} h => by cases u <;> cases v <;> exact h
  isMateW := fun v => v = .mW
  isMateB := fun v => v = .mB
  mate_disjoint := fun v ⟨hW, hB⟩ => by rw [hW] at hB; cases hB
  tau_mateW := fun v => by cases v <;> simp [toyTau]

/-- Constructive non-vacuity witness: in `toySymGraph`, the cage `C = {s0W}` has zero
    checkmates, its unique exit `s0W -> pW` lands in `P`, and `cage_exit_cutset_no_vampires_dec`
    proves `U ∩ M = ∅` and constructs an explicit bijection `M_W ∩ R(s0) ≃ M_B ∩ R(s0)`
    while `s0W ∈ U` (so the unpaired core `U` is genuinely nonempty!). -/
theorem toy_cage_cutset_nonvacuity :
    toySymGraph.Unpaired .s0W ∧
    (∀ m, toySymGraph.isMate m → ¬ toySymGraph.Unpaired m) ∧
    Nonempty (Bijection { m : ToyNode // toySymGraph.isMateW m ∧ toySymGraph.Reach .s0W m }
                        { m : ToyNode // toySymGraph.isMateB m ∧ toySymGraph.Reach .s0W m }) := by
  have hNoTauS0 : ¬ toySymGraph.Reach .s0B .s0W := by
    rintro ⟨w⟩
    have hAux : ∀ {a b : ToyNode}, toySymGraph.Walk a b → a ≠ .s0W → b ≠ .s0W := by
      intro a b w'
      induction w' with
      | nil _ => intro h; exact h
      | @cons u v _ h _ ih =>
        intro _
        apply ih
        change toyEdge u v at h
        cases u <;> cases v <;> first | exact False.elim h | decide
    exact hAux w (by decide) rfl
  have hUnpS0 : toySymGraph.Unpaired .s0W := ⟨toySymGraph.reach_refl .s0W, hNoTauS0⟩
  have hpW : toySymGraph.Paired .pW :=
    ⟨toySymGraph.reach_step (u := ToyNode.s0W) (v := ToyNode.pW) trivial,
     ⟨SymGameGraph.Walk.cons (u := ToyNode.s0B) (v := ToyNode.pB) trivial
       (SymGameGraph.Walk.cons (u := ToyNode.pB) (v := ToyNode.pW) trivial
         (SymGameGraph.Walk.nil ToyNode.pW))⟩⟩
  have hCut := toySymGraph.cage_exit_cutset_no_vampires_dec
    (fun v => v = .s0W) (fun _ => False) rfl
    (fun v hv hm => by
      subst hv
      cases hm with
      | inl h => cases h
      | inr h => cases h)
    (fun hF _ => False.elim hF)
    (fun _ hF _ _ => False.elim hF)
    (fun {u v} _ hu he _ => by
      subst hu
      change toyEdge .s0W v at he
      cases v with
      | pW => exact Or.inl hpW
      | s0W | s0B | pB | mW | mB => exact False.elim he)
  exact ⟨hUnpS0, hCut.2, ⟨toySymGraph.tauBijectionOfNoVampires hCut.1⟩⟩

private def toyFinite : FiniteType ToyNode where
  elems := [.s0W, .s0B, .pW, .pB, .mW, .mB]
  nodup := by decide
  complete := fun x => by cases x <;> simp

private theorem toyReach_iff (v : ToyNode) :
    toySymGraph.Reach .s0W v ↔ v ≠ .s0B := by
  constructor
  · rintro ⟨w⟩ hEq
    subst hEq
    have hAux : ∀ {a b : ToyNode}, toySymGraph.Walk a b → a ≠ .s0B → b ≠ .s0B := by
      intro a b w'
      induction w' with
      | nil _ => intro h; exact h
      | @cons u v _ h _ ih =>
        intro _
        apply ih
        change toyEdge u v at h
        cases u <;> cases v <;> first | exact False.elim h | decide
    exact hAux w (by decide) rfl
  · intro hne
    cases v with
    | s0W => exact toySymGraph.reach_refl .s0W
    | s0B => exact absurd rfl hne
    | pW  => exact toySymGraph.reach_step (u := ToyNode.s0W) (v := ToyNode.pW) trivial
    | pB  => exact ⟨SymGameGraph.Walk.cons (u := ToyNode.s0W) (v := ToyNode.pW) trivial
                     (SymGameGraph.Walk.cons (u := ToyNode.pW) (v := ToyNode.pB) trivial
                       (SymGameGraph.Walk.nil ToyNode.pB))⟩
    | mW  => exact ⟨SymGameGraph.Walk.cons (u := ToyNode.s0W) (v := ToyNode.pW) trivial
                     (SymGameGraph.Walk.cons (u := ToyNode.pW) (v := ToyNode.mW) trivial
                       (SymGameGraph.Walk.nil ToyNode.mW))⟩
    | mB  => exact ⟨SymGameGraph.Walk.cons (u := ToyNode.s0W) (v := ToyNode.pW) trivial
                     (SymGameGraph.Walk.cons (u := ToyNode.pW) (v := ToyNode.pB) trivial
                       (SymGameGraph.Walk.cons (u := ToyNode.pB) (v := ToyNode.mB) trivial
                         (SymGameGraph.Walk.nil ToyNode.mB)))⟩

private instance toyMateWDec : DecidablePred toySymGraph.isMateW :=
  fun v => inferInstanceAs (Decidable (v = ToyNode.mW))

private instance toyMateBDec : DecidablePred toySymGraph.isMateB :=
  fun v => inferInstanceAs (Decidable (v = ToyNode.mB))

private instance toyReachDec : DecidablePred (toySymGraph.Reach toySymGraph.s0) := fun v =>
  if h : v ≠ .s0B then isTrue ((toyReach_iff v).mpr h)
  else isFalse (fun hr => h ((toyReach_iff v).mp hr))

/-- Concrete non-vacuity instantiation of `SymGameGraph.cage_exit_cutset_imp_mateSystem` on
    `toySymGraph`: certifies `M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal` with
    exact counts `M.W = 1` and `M.B = 1` (proving vacuity is kernel-impossible!). -/
theorem toy_cage_cutset_mateSystem_nonvacuity :
    let M := toySymGraph.mateSystemOf toyFinite
    M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal ∧ M.W = 1 ∧ M.B = 1 := by
  have hpW : toySymGraph.Paired .pW :=
    ⟨toySymGraph.reach_step (u := ToyNode.s0W) (v := ToyNode.pW) trivial,
     ⟨SymGameGraph.Walk.cons (u := ToyNode.s0B) (v := ToyNode.pB) trivial
       (SymGameGraph.Walk.cons (u := ToyNode.pB) (v := ToyNode.pW) trivial
         (SymGameGraph.Walk.nil ToyNode.pW))⟩⟩
  have hMS := toySymGraph.cage_exit_cutset_imp_mateSystem toyFinite
    (fun v => v = .s0W) (fun _ => False) rfl
    (fun v hv hm => by
      subst hv
      cases hm with
      | inl h => cases h
      | inr h => cases h)
    (fun hF _ => False.elim hF)
    (fun _ hF _ _ => False.elim hF)
    (fun {u v} _ hu he _ => by
      subst hu
      change toyEdge .s0W v at he
      cases v with
      | pW => exact Or.inl hpW
      | s0W | s0B | pB | mW | mB => exact False.elim he)
  have hW1 : cardP toyFinite (fun v => toySymGraph.isMateW v ∧ toySymGraph.Reach toySymGraph.s0 v) = 1 := by
    unfold cardP FiniteType.card toyFinite
    have hrmW : toySymGraph.Reach toySymGraph.s0 .mW := (toyReach_iff .mW).mpr (by decide)
    have h1 : ∀ v : ToyNode, decide (toySymGraph.isMateW v ∧ toySymGraph.Reach toySymGraph.s0 v) = (v == .mW) := by
      intro v
      cases v with
      | mW =>
        have hW : toySymGraph.isMateW .mW := rfl
        simp [hW, hrmW]
      | s0W | s0B | pW | pB | mB =>
        simp [toySymGraph]
    simp [h1]
  have hB1 : cardP toyFinite (fun v => toySymGraph.isMateB v ∧ toySymGraph.Reach toySymGraph.s0 v) = 1 := by
    unfold cardP FiniteType.card toyFinite
    have hrmB : toySymGraph.Reach toySymGraph.s0 .mB := (toyReach_iff .mB).mpr (by decide)
    have h1 : ∀ v : ToyNode, decide (toySymGraph.isMateB v ∧ toySymGraph.Reach toySymGraph.s0 v) = (v == .mB) := by
      intro v
      cases v with
      | mB =>
        have hB : toySymGraph.isMateB .mB := rfl
        simp [hB, hrmB]
      | s0W | s0B | pW | pB | mW =>
        simp [toySymGraph]
    simp [h1]
  exact ⟨hMS.1, hMS.2.1, hMS.2.2.1, hMS.2.2.2.1.trans hW1, hMS.2.2.2.2.trans hB1⟩

/-- **Referee `R3` Gate-2 Separation Counterexample (`terminal_crZero_not_sufficient_without_noCastlingUsed`):**
    Concrete 4-vertex `SymGameGraph` modeling a forced `O-O#` mate reaching terminal `cr = 0`:
    - `s0W --(castling)--> mW` and `s0B --(castling)--> mB`, with `crZero = {mW, mB}` forward-closed
      and forbidding all subsequent castling;
    - `SA-19` holds (`∀ m, isMate m → NoCastleReach s0W m → Paired m`);
    - Cage `C = {s0W}` has `s0W ∈ C`, `C ∩ M = ∅`, and EVERY exit lands in `crZero`;
    - YET dropping `noCastlingUsed` on the exit edge allows a genuine vampire `mW ∈ U ∩ M`! -/
inductive CastCexNode where
  | s0W | s0B | mW | mB
  deriving DecidableEq, Repr

private def castCexTau : CastCexNode → CastCexNode
  | .s0W => .s0B | .s0B => .s0W
  | .mW  => .mB  | .mB  => .mW

private def castCexEdge : CastCexNode → CastCexNode → Prop
  | .s0W, .mW => True
  | .s0B, .mB => True
  | _,    _   => False

def castCexGraph : SymGameGraph CastCexNode where
  Edge := castCexEdge
  s0 := .s0W
  tau := castCexTau
  tau_invol := fun v => by cases v <;> rfl
  tau_edge := fun {u v} h => by cases u <;> cases v <;> exact h
  isMateW := fun v => v = .mW
  isMateB := fun v => v = .mB
  mate_disjoint := fun v ⟨hW, hB⟩ => by rw [hW] at hB; cases hB
  tau_mateW := fun v => by cases v <;> simp [castCexTau]

theorem terminal_crZero_not_sufficient_without_noCastlingUsed :
    let crZero : CastCexNode → Prop := fun v => v = .mW ∨ v = .mB
    let isCastle : CastCexNode → CastCexNode → Prop := castCexEdge
    (∀ {u v}, crZero u → castCexGraph.Edge u v → crZero v) ∧
    (∀ {u v}, crZero u → castCexGraph.Edge u v → ¬ isCastle u v) ∧
    (∀ m, castCexGraph.isMate m → castCexGraph.NoCastleReach isCastle .s0W m →
      castCexGraph.Paired m) ∧
    (∀ {u v}, u = .s0W → castCexGraph.Edge u v → v ≠ .s0W → crZero v) ∧
    (castCexGraph.isMate .mW ∧ crZero .mW ∧ castCexGraph.Unpaired .mW) := by
  intro crZero isCastle
  refine ⟨?_, ?_, ?_, ?_, ?_⟩
  · intro u v hu he
    change castCexEdge u v at he
    cases hu with
    | inl h => subst h; cases v <;> exact False.elim he
    | inr h => subst h; cases v <;> exact False.elim he
  · intro u v hu he
    change castCexEdge u v at he
    cases hu with
    | inl h => subst h; cases v <;> exact False.elim he
    | inr h => subst h; cases v <;> exact False.elim he
  · intro m hm ⟨w, hnc⟩
    cases w with
    | nil _ =>
      cases hm with
      | inl h => cases h
      | inr h => cases h
    | cons he _ =>
      exact False.elim (hnc.1 he)
  · intro u v hu he _
    subst hu
    change castCexEdge .s0W v at he
    cases v with
    | mW => exact Or.inl rfl
    | s0W | s0B | mB => exact False.elim he
  · refine ⟨Or.inl rfl, Or.inl rfl,
            castCexGraph.reach_step (u := .s0W) (v := .mW) trivial, ?_⟩
    rintro ⟨w⟩
    cases w with
    | @cons _ v _ he rest =>
      change castCexEdge .s0B v at he
      cases v with
      | mB =>
        cases rest with
        | @cons _ v2 _ he2 _ =>
          change castCexEdge .mB v2 at he2
          cases v2 <;> exact False.elim he2
      | s0W | s0B | mW => exact False.elim he

end CageWitness

end CageExitCutset
end Checkmate
