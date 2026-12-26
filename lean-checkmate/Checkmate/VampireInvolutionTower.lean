/-
  Checkmate/VampireInvolutionTower.lean

  Phase-2 Pure Lean 4 Formalization of:
  1. Combinatorial Binomial / Lucas Mod-2 & Subset-Parity Lemmas (zero-axiom, pure Lean 4 core):
     - `card_subsets_1_even`: `choose (2 * k) 1 % 2 = 0`,
     - `card_subsets_2_parity`: `choose (2 * k) 2 % 2 = k % 2` (with concrete instantiations
       `m = 26 -> k = 13 -> 325 % 2 = 1` and `m = 24 -> k = 12 -> 276 % 2 = 0`),
     - Finite-set cardinality bridge (`cardP_subsets_1_even`, `cardP_subsets_2_parity`),
     - Binary Lucas step mod 2 (`lucas_step_mod2`) and `V10`'s complete 9-row `c_W = c_B = 2`
       knight-placement mod-2 table (`v10_lucas_knight_table_c2`, proving `(1,1) ≡ 0` and `(2,2) ≡ 1`).
  2. Reusable `InvolutionTower` / `FixedPointCascade` Framework & Airtight `I1` Sequential
     Castling-Hypercube Matching (`V10` Thm V10-1):
     - Staged involution cascade (`cardP_mod2_involutionTower`),
     - Commuting involution family (`cardP_mod2_commutingTower`),
     - Exact 4-stage sequential hypercube matching on `α × Rights` (`seq_castle_hypercube_mod2`),
       Cartesian product fiber factorization (`seq_castle_product_fiber_parity`),
       and the Gate-1 counterexample (`naive_min_toggle_not_invol`) proving naive `min T(u)`
       fails to be an involution on `{000, 100, 010, 011}`.
  3. Exact Finite Combinatorial Model of `V6`'s `C_0^{W1}` (`cr = 0`) Cage (`480` strata,
     `16,875` frames, 64-square concrete geometry on `Checkmate.Chess.Sq`, exact `Φ_0^{W1}`
     parity lock, check-free + single-knight-check legality, double-knight-check exclusion,
     and exact depth-1 zero-predecessor Garden-of-Eden predicate `C0IsGoE`).
  4. The V6 25-state queen-alive core and the separate V10 staged
     reduction of the 75-state core by I5 and I7 to the unique
     survivor `uStarW1` (`r1bk1b1r/1pppppp1/p1n1n2p/8/8/P1N1N2P/1PPPPPP1/R1BK1B1R w - -`),
     plus `V10`'s 5-frame irreducible core cancellation (`F1 ↔ F2`, `F3 ↔ F4`).
  5. Exact fixed-point-free involution `goeInvolution` proving `C0IsGoE` is strictly EVEN on
     WTM, BTM, total, and every `(wN, bN)` slice, yielding the Master Theorem:
       `c0_w1_parity_odd : cardP finiteTypeC0State C0ReachModel % 2 = 1`
     together with concrete `Checkmate.Chess.Board` realization of `uStarW1` and a non-vacuity
     `SymGameGraph` instantiation.

  GATE-2 PROSE-TO-THEOREM HONESTY LOCK:
  - Proved unconditionally in Lean 4 core (zero `sorry`, zero `admit`, zero custom axioms,
    zero `native_decide`, zero `Classical.choice`; relying only on constructive Lean 4 core
    `propext` and `Quot.sound` via `funext` in `List.mem_map`/`Checkmate.Chess.finiteTypeSq`):
    all combinatorial Lucas/subset-parity theorems,
    the `InvolutionTower` and `I1` sequential hypercube framework, the exact `480`-stratum /
    `16,875`-frame `C_0^{W1}` combinatorial state model (`C0Legal`), the exact depth-1 zero-
    predecessor predicate (`C0IsGoE`) and its parity annihilation, the collapse to both `V6`'s
    `25`-state core and `V10`'s unique survivor `uStarW1`, and `c0_w1_parity_odd` for the
    modeled reachable set `C0ReachModel := C0Legal ∧ ¬ C0IsGoE`.
  - External to this Lean module (not re-proved from a full FIDE legal-move generator here):
    the bridge `R_chess(s_0) ∩ C_0^{W1} = C0ReachModel` (established by `V6`'s 2.327B-state
    full-graph BFS proving zero depth ≥ 2 Garden-of-Eden states, plus `V6`/`M8` backward-closure
    and `cr = 0` maximality).

  Pure Lean 4 core (zero Mathlib/Batteries, zero `sorry`, zero `admit`, zero `native_decide`,
  zero custom axioms, zero `set_option`, zero `Classical.choice`).
-/

import Checkmate.VampireParity
import Checkmate.Chess.Attacks

namespace Checkmate
namespace VampireInvolutionTower

open Checkmate
open Checkmate.CageExitCutset
open Checkmate.VampireParity
open Checkmate.Chess

/-!
### Section 1: Pure Zero-Axiom Constructive Helpers & Finite-Set Arithmetic
-/

private theorem two_mul_add_mod_two (k m : Nat) : (2 * k + m) % 2 = m % 2 :=
  Nat.mul_add_mod 2 k m

private theorem congrArg2 {α β γ : Type} (f : α → β → γ) {a₁ a₂ : α} {b₁ b₂ : β}
    (ha : a₁ = a₂) (hb : b₁ = b₂) : f a₁ b₁ = f a₂ b₂ := by
  cases ha; cases hb; rfl

private theorem sum_map_flatMap {α β : Type} (l : List α) (g : α → List β) (f : β → Nat) :
    ((l.flatMap g).map f).sum = (l.map (fun a => ((g a).map f).sum)).sum := by
  induction l with
  | nil => rfl
  | cons a t ih =>
    rw [List.flatMap_cons, List.map_append, List.sum_append, ih]
    rfl

private theorem sum_map_prod {α β : Type} (F : FiniteType α) (G : FiniteType β) (f : α × β → Nat) :
    ((finiteTypeProd F G).elems.map f).sum =
    (F.elems.map (fun a => (G.elems.map (fun b => f (a, b))).sum)).sum := by
  unfold finiteTypeProd
  dsimp only
  rw [sum_map_flatMap]
  have hcongr : ∀ (l : List α),
      l.map (fun a => ((G.elems.map (fun b => (a, b))).map f).sum) =
      l.map (fun a => (G.elems.map (fun b => f (a, b))).sum) := by
    intro l; induction l with
    | nil => rfl
    | cons a t ih =>
      exact congrArg2 List.cons (congrArg List.sum List.map_map) ih
  rw [hcongr]

private theorem list_map_congr {α β : Type} (l : List α) {f g : α → β}
    (h : ∀ a, a ∈ l → f a = g a) : l.map f = l.map g := by
  induction l with
  | nil => rfl
  | cons a t ih =>
    exact congrArg2 List.cons (h a (List.Mem.head t)) (ih (fun x hx => h x (List.Mem.tail a hx)))

private theorem sum_map_prod3 {α β γ : Type}
    (F : FiniteType α) (G : FiniteType β) (H : FiniteType γ) (f : (α × β) × γ → Nat) :
    ((finiteTypeProd (finiteTypeProd F G) H).elems.map f).sum =
      (F.elems.map (fun a => (G.elems.map (fun b => (H.elems.map (fun c => f ((a, b), c))).sum)).sum)).sum := by
  rw [sum_map_prod (finiteTypeProd F G) H, sum_map_prod F G]

private theorem sum_map_prod4 {α : Type} (F : FiniteType α) (f : ((α × α) × (α × α)) → Nat) :
    ((finiteTypeProd (finiteTypeProd F F) (finiteTypeProd F F)).elems.map f).sum =
      (F.elems.map (fun p0 =>
        (F.elems.map (fun p1 =>
          (F.elems.map (fun p2 =>
            (F.elems.map (fun p3 => f ((p0, p1), (p2, p3)))).sum)).sum)).sum)).sum := by
  rw [sum_map_prod (finiteTypeProd F F) (finiteTypeProd F F)]
  rw [sum_map_prod F F]
  apply congrArg List.sum
  apply list_map_congr F.elems
  intro p0 _
  apply congrArg List.sum
  apply list_map_congr F.elems
  intro p1 _
  exact sum_map_prod F F (fun b => f ((p0, p1), b))

private theorem mod_two_lt (n : Nat) : n % 2 < 2 :=
  Nat.mod_lt n (by decide)

private theorem mod_two_eq_zero_or_one (n : Nat) : n % 2 = 0 ∨ n % 2 = 1 := by
  have h := mod_two_lt n
  match hm : n % 2 with
  | 0 => exact Or.inl rfl
  | 1 => exact Or.inr rfl
  | k + 2 =>
    rw [hm] at h
    exact nomatch (Nat.not_lt_zero k (Nat.lt_of_succ_lt_succ (Nat.lt_of_succ_lt_succ h)))

private theorem add_mod_two_of_even_right {a b : Nat} (hb : b % 2 = 0) :
    (a + b) % 2 = a % 2 := by
  rw [Nat.add_mod, hb, Nat.add_zero, Nat.mod_mod]

private theorem add_mod_two_of_even_left {a b : Nat} (ha : a % 2 = 0) :
    (a + b) % 2 = b % 2 := by
  rw [Nat.add_comm]
  exact add_mod_two_of_even_right ha

private theorem mod_two_eq_of_add_even {a b c : Nat} (h : a = b + c) (hc : c % 2 = 0) :
    b % 2 = a % 2 := by
  rw [h, add_mod_two_of_even_right hc]

private theorem even_of_exists_two_mul {n : Nat} (h : ∃ k, n = 2 * k) : n % 2 = 0 := by
  rcases h with ⟨k, rfl⟩
  exact Nat.mul_mod_right 2 k

private theorem decide_of_pos {p : Prop} [d : Decidable p] (h : p) : decide p = true := by
  cases d with
  | isTrue _ => rfl
  | isFalse hn => exact absurd h hn

private theorem decide_of_neg {p : Prop} [d : Decidable p] (h : ¬ p) : decide p = false := by
  cases d with
  | isTrue hp => exact absurd hp h
  | isFalse _ => rfl

private theorem of_decide_true {p : Prop} [d : Decidable p] (h : decide p = true) : p := by
  cases d with
  | isTrue hp => exact hp
  | isFalse _ => cases h

private theorem ite_pos {α : Type} {c : Prop} [Decidable c] {a b : α} (h : c) :
    (if c then a else b) = a := by
  split
  · rfl
  · rename_i hn; exact absurd h hn

private theorem ite_neg {α : Type} {c : Prop} [Decidable c] {a b : α} (h : ¬ c) :
    (if c then a else b) = b := by
  split
  · rename_i hp; exact absurd hp h
  · rfl

private theorem cardP_eq_sum_ite {α : Type} (F : FiniteType α) (P : α → Prop) [DecidablePred P] :
    cardP F P = (F.elems.map (fun a => if P a then 1 else 0)).sum := by
  unfold cardP FiniteType.card
  induction F.elems with
  | nil => rfl
  | cons a t ih =>
    by_cases h : P a
    · rw [List.filter_cons, decide_of_pos h, ite_pos rfl, List.length_cons,
          List.map_cons, List.sum_cons, ite_pos h, ih, Nat.add_comm]
    · rw [List.filter_cons, decide_of_neg h, ite_neg (by decide),
          List.map_cons, List.sum_cons, ite_neg h, Nat.zero_add]
      exact ih

private theorem dite_pos {α : Type} {c : Prop} [Decidable c] {a : c → α} {b : ¬ c → α} (h : c) :
    (if hc : c then a hc else b hc) = a h := by
  split
  · rfl
  · rename_i hn; exact absurd h hn

private theorem dite_neg {α : Type} {c : Prop} [Decidable c] {a : c → α} {b : ¬ c → α} (h : ¬ c) :
    (if hc : c then a hc else b hc) = b h := by
  split
  · rename_i hp; exact absurd hp h
  · rfl

private theorem mem_cons_elim {α : Type} {x a : α} {t : List α} (h : x ∈ a :: t) :
    x = a ∨ x ∈ t := by
  cases h with
  | head => exact Or.inl rfl
  | tail _ hm => exact Or.inr hm

private theorem nodup_cons_elim {α : Type} {a : α} {t : List α} (h : (a :: t).Nodup) :
    a ∉ t ∧ t.Nodup := by
  cases h with
  | cons h1 h2 => exact ⟨fun hm => h1 a hm rfl, h2⟩

private theorem nodup_cons_intro {α : Type} {a : α} {t : List α} (ha : a ∉ t) (ht : t.Nodup) :
    (a :: t).Nodup :=
  List.Pairwise.cons (fun _ hx hEq => ha (hEq ▸ hx)) ht

private def removeOne {α : Type} [DecidableEq α] (a : α) : List α → List α
  | [] => []
  | b :: t => if b = a then t else b :: removeOne a t

private theorem length_removeOne_of_mem {α : Type} [DecidableEq α] {a : α} :
    ∀ {l : List α}, a ∈ l → (removeOne a l).length + 1 = l.length
  | [], h => nomatch h
  | b :: t, h => by
    unfold removeOne
    split
    · rfl
    · rename_i hba
      cases h with
      | head => exact absurd rfl hba
      | tail _ ht =>
        change (removeOne a t).length + 1 + 1 = t.length + 1
        rw [length_removeOne_of_mem ht]

private theorem mem_removeOne_of_ne {α : Type} [DecidableEq α] {a x : α} :
    ∀ {l : List α}, x ≠ a → x ∈ l → x ∈ removeOne a l
  | [], _, h => nomatch h
  | b :: t, hne, h => by
    unfold removeOne
    split
    · rename_i hba
      subst hba
      cases h with
      | head => exact absurd rfl hne
      | tail _ ht => exact ht
    · cases h with
      | head => exact List.Mem.head _
      | tail _ ht => exact List.Mem.tail b (mem_removeOne_of_ne hne ht)

/-- Constructive zero-axiom finite pigeonhole principle on lists:
    if `xs` has no duplicates and every element of `xs` lies in `ys`, then `xs.length ≤ ys.length`. -/
theorem pigeonhole_list {α : Type} [DecidableEq α] :
    ∀ {xs ys : List α}, xs.Nodup → (∀ x, x ∈ xs → x ∈ ys) → xs.length ≤ ys.length
  | [], _, _, _ => Nat.zero_le _
  | a :: t, ys, hnd, hsub => by
    have ⟨ha_not, hnd_t⟩ := nodup_cons_elim hnd
    have ha_ys : a ∈ ys := hsub a (List.Mem.head t)
    have hsub' : ∀ x, x ∈ t → x ∈ removeOne a ys := by
      intro x hxt
      have hne : x ≠ a := fun hEq => ha_not (hEq ▸ hxt)
      exact mem_removeOne_of_ne hne (hsub x (List.Mem.tail a hxt))
    have hle := pigeonhole_list hnd_t hsub'
    have hlen := length_removeOne_of_mem ha_ys
    rw [← hlen]
    exact Nat.succ_le_succ hle

/-- Constructive zero-axiom subtraction of an even subset preserves parity mod 2. -/
theorem cardP_sub_even_mod2 {α : Type} (F : FiniteType α) (S G : α → Prop)
    [DecidablePred S] [DecidablePred G]
    (hSub : ∀ x, G x → S x)
    (hEven : cardP F G % 2 = 0) :
    cardP F (fun x => S x ∧ ¬ G x) % 2 = cardP F S % 2 := by
  have hSplit := cardP_split F S G
  have hEqG : cardP F (fun x => S x ∧ G x) = cardP F G :=
    cardP_congr_iff F (fun x => ⟨fun p => p.2, fun hg => ⟨hSub x hg, hg⟩⟩)
  rw [hEqG, Nat.add_comm] at hSplit
  exact mod_two_eq_of_add_even hSplit hEven

private theorem length_filter_flatMap_prod {α β : Type}
    (l₁ : List α) (l₂ : List β) (p : α → Bool) (q : β → Bool) :
    ((l₁.flatMap (fun a => l₂.map (fun b => (a, b)))).filter (fun x => p x.1 && q x.2)).length =
      (l₁.filter p).length * (l₂.filter q).length := by
  induction l₁ with
  | nil =>
    change 0 = 0 * (l₂.filter q).length
    rw [Nat.zero_mul]
  | cons a t ih =>
    rw [List.flatMap_cons, List.filter_append, List.length_append, ih]
    have hmap :
        ((l₂.map (fun b => (a, b))).filter (fun x => p x.1 && q x.2)).length =
          if p a = true then (l₂.filter q).length else 0 := by
      cases hpa : p a with
      | false =>
        have hnil : (l₂.map (fun b => (a, b))).filter (fun x => p x.1 && q x.2) = [] := by
          clear ih
          induction l₂ with
          | nil => rfl
          | cons b tb ihb =>
            change (match p a && q b with
                    | true => (a, b) :: (tb.map (fun b' => (a, b'))).filter _
                    | false => (tb.map (fun b' => (a, b'))).filter _) = []
            rw [hpa]
            exact ihb
        rw [hnil]; rfl
      | true =>
        have hlen :
            ((l₂.map (fun b => (a, b))).filter (fun x => p x.1 && q x.2)).length =
              (l₂.filter q).length := by
          clear ih
          induction l₂ with
          | nil => rfl
          | cons b tb ihb =>
            change (match p a && q b with
                    | true => (a, b) :: (tb.map (fun b' => (a, b'))).filter _
                    | false => (tb.map (fun b' => (a, b'))).filter _).length =
                   (match q b with
                    | true => b :: tb.filter q
                    | false => tb.filter q).length
            rw [hpa]
            cases q b with
            | false => exact ihb
            | true => exact congrArg Nat.succ ihb
        exact hlen
    rw [hmap]
    change (if p a = true then (l₂.filter q).length else 0) + (t.filter p).length * (l₂.filter q).length =
           (match p a with | true => a :: t.filter p | false => t.filter p).length * (l₂.filter q).length
    cases p a with
    | false =>
      change 0 + (t.filter p).length * (l₂.filter q).length = (t.filter p).length * (l₂.filter q).length
      rw [Nat.zero_add]
    | true =>
      change (l₂.filter q).length + (t.filter p).length * (l₂.filter q).length =
             ((t.filter p).length + 1) * (l₂.filter q).length
      rw [Nat.succ_mul, Nat.add_comm]

/-- Exact product cardinality formula for `cardP` on `finiteTypeProd`. -/
theorem cardP_prod {α β : Type} (F : FiniteType α) (G : FiniteType β)
    (P : α → Prop) (Q : β → Prop) [DecidablePred P] [DecidablePred Q] :
    cardP (finiteTypeProd F G) (fun x => P x.1 ∧ Q x.2) = cardP F P * cardP G Q := by
  unfold cardP FiniteType.card finiteTypeProd
  dsimp only
  have hcongr :
      (F.elems.flatMap (fun a => G.elems.map (fun b => (a, b)))).filter
        (fun x => decide (P x.1 ∧ Q x.2)) =
      (F.elems.flatMap (fun a => G.elems.map (fun b => (a, b)))).filter
        (fun x => decide (P x.1) && decide (Q x.2)) := by
    have haux : ∀ (l : List (α × β)),
        l.filter (fun x => decide (P x.1 ∧ Q x.2)) =
        l.filter (fun x => decide (P x.1) && decide (Q x.2)) := by
      intro l
      induction l with
      | nil => rfl
      | cons x t ih =>
        have hx : decide (P x.1 ∧ Q x.2) = (decide (P x.1) && decide (Q x.2)) := by
          by_cases h1 : P x.1 <;> by_cases h2 : Q x.2
          · rw [decide_of_pos ⟨h1, h2⟩, decide_of_pos h1, decide_of_pos h2]; rfl
          · rw [decide_of_neg (fun h => h2 h.2), decide_of_pos h1, decide_of_neg h2]; rfl
          · rw [decide_of_neg (fun h => h1 h.1), decide_of_neg h1, decide_of_pos h2]; rfl
          · rw [decide_of_neg (fun h => h1 h.1), decide_of_neg h1, decide_of_neg h2]; rfl
        change (match decide (P x.1 ∧ Q x.2) with | true => x :: _ | false => _) =
               (match decide (P x.1) && decide (Q x.2) with | true => x :: _ | false => _)
        rw [hx, ih]
    exact haux _
  rw [hcongr]
  exact length_filter_flatMap_prod F.elems G.elems (fun a => decide (P a)) (fun b => decide (Q b))

/-- Exact `cardP` invariance under equivalence (`finiteTypeOfEquiv`). -/
theorem cardP_ofEquiv {α β : Type} (F : FiniteType α)
    (toFun : α → β) (invFun : β → α)
    (left_inv : ∀ a, invFun (toFun a) = a)
    (right_inv : ∀ b, toFun (invFun b) = b)
    (P : β → Prop) [DecidablePred P] :
    cardP (finiteTypeOfEquiv F toFun invFun left_inv right_inv) P =
      cardP F (fun a => P (toFun a)) := by
  unfold cardP FiniteType.card finiteTypeOfEquiv
  dsimp only
  have haux : ∀ (l : List α),
      ((l.map toFun).filter (fun b => decide (P b))).length =
      (l.filter (fun a => decide (P (toFun a)))).length := by
    intro l
    induction l with
    | nil => rfl
    | cons a t ih =>
      change (match decide (P (toFun a)) with
              | true => toFun a :: (t.map toFun).filter (fun b => decide (P b))
              | false => (t.map toFun).filter (fun b => decide (P b))).length =
             (match decide (P (toFun a)) with
              | true => a :: t.filter (fun a => decide (P (toFun a)))
              | false => t.filter (fun a => decide (P (toFun a)))).length
      cases decide (P (toFun a)) with
      | false => exact ih
      | true => exact congrArg Nat.succ ih
  exact haux F.elems

/-- Exact `cardP` of a singleton predicate `{u}` is `1`. -/
theorem cardP_eq_one_of_unique {α : Type} [DecidableEq α] (F : FiniteType α)
    (P : α → Prop) [DecidablePred P] (u : α)
    (hUniq : ∀ x, P x ↔ x = u) :
    cardP F P = 1 := by
  have hcongr : cardP F P = cardP F (fun x => x = u) := cardP_congr_iff F hUniq
  rw [hcongr]
  unfold cardP FiniteType.card
  have haux : ∀ (l : List α), l.Nodup → u ∈ l → (l.filter (fun x => decide (x = u))).length = 1 := by
    intro l
    induction l with
    | nil => intro _ hm; cases hm
    | cons a t ih =>
      intro hnd hm
      have ⟨ha_not, hnd_t⟩ := nodup_cons_elim hnd
      change (match decide (a = u) with | true => a :: t.filter _ | false => t.filter _).length = 1
      by_cases hau : a = u
      · subst hau
        rw [decide_of_pos rfl]
        have hnil : t.filter (fun x => decide (x = a)) = [] := by
          clear ih hnd hnd_t hm
          induction t with
          | nil => rfl
          | cons b rest ihr =>
            have hba : b ≠ a := fun hEq => ha_not (hEq ▸ List.Mem.head rest)
            have hanot' : a ∉ rest := fun h => ha_not (List.Mem.tail b h)
            change (match decide (b = a) with | true => b :: rest.filter _ | false => rest.filter _) = []
            rw [decide_of_neg hba]
            exact ihr hanot'
        change (a :: t.filter (fun x => decide (x = a))).length = 1
        rw [hnil]; rfl
      · rw [decide_of_neg hau]
        cases hm with
        | head => exact absurd rfl hau
        | tail _ ht => exact ih hnd_t ht
  exact haux F.elems F.nodup (F.complete u)

/-- Exact `cardP` of `True` on `F` equals `F.elems.length`. -/
theorem cardP_true_eq_length {α : Type} (F : FiniteType α) :
    cardP F (fun _ => True) = F.elems.length := by
  unfold cardP FiniteType.card
  have haux : ∀ (l : List α), (l.filter (fun _ => decide True)).length = l.length := by
    intro l
    induction l with
    | nil => rfl
    | cons _ t ih => exact congrArg Nat.succ ih
  exact haux F.elems

/-- Enumeration of `Fin n`. The length theorem uses `propext`. -/
def finElems : (n : Nat) → List (Fin n)
  | 0 => []
  | n + 1 => ⟨0, Nat.zero_lt_succ n⟩ :: (finElems n).map Fin.succ

private theorem mem_finElems : ∀ {n : Nat} (i : Fin n), i ∈ finElems n
  | 0, i => nomatch i.isLt
  | n + 1, ⟨0, _⟩ => List.Mem.head _
  | n + 1, ⟨k + 1, hk⟩ => by
    unfold finElems
    apply List.Mem.tail
    exact List.mem_map.mpr ⟨⟨k, Nat.lt_of_succ_lt_succ hk⟩, mem_finElems _, rfl⟩

private theorem nodup_finElems : ∀ (n : Nat), (finElems n).Nodup
  | 0 => List.Pairwise.nil
  | n + 1 => by
    unfold finElems
    refine nodup_cons_intro ?_ ?_
    · intro hmem
      rcases List.mem_map.mp hmem with ⟨j, _, hEq⟩
      have hv : j.val + 1 = 0 := congrArg Fin.val hEq
      cases hv
    · exact List.Pairwise.map Fin.succ (fun a b hne hEq => hne (Fin.ext (Nat.succ.inj (congrArg Fin.val hEq)))) (nodup_finElems n)

theorem finElems_length : ∀ (n : Nat), (finElems n).length = n
  | 0 => rfl
  | n + 1 => by
    unfold finElems
    change ((finElems n).map Fin.succ).length + 1 = n + 1
    rw [List.length_map, finElems_length n]

def finiteTypeFin (n : Nat) : FiniteType (Fin n) where
  elems := finElems n
  nodup := nodup_finElems n
  complete := mem_finElems

/-!
### Section 2: Combinatorial Binomial / Lucas Mod-2 & Subset-Parity Lemmas
-/

/-- Pure constructive binomial coefficient `C(n, k)` via Pascal's recursion. -/
def choose : Nat → Nat → Nat
  | _, 0 => 1
  | 0, _ + 1 => 0
  | n + 1, k + 1 => choose n k + choose n (k + 1)

@[simp] theorem choose_zero_right (n : Nat) : choose n 0 = 1 := by
  cases n <;> rfl

@[simp] theorem choose_zero_succ (k : Nat) : choose 0 (k + 1) = 0 := rfl

theorem choose_succ_succ (n k : Nat) : choose (n + 1) (k + 1) = choose n k + choose n (k + 1) := rfl

theorem choose_one_right : ∀ (n : Nat), choose n 1 = n
  | 0 => rfl
  | n + 1 => by
    rw [choose_succ_succ, choose_zero_right, choose_one_right n, Nat.add_comm]

theorem choose_two_succ (n : Nat) : choose (n + 1) 2 = n + choose n 2 := by
  rw [choose_succ_succ, choose_one_right]

theorem choose_two_double : ∀ (n : Nat), 2 * choose n 2 = n * (n - 1)
  | 0 => rfl
  | 1 => rfl
  | n + 2 => by
    rw [choose_two_succ (n + 1), Nat.mul_add, choose_two_double (n + 1)]
    have hsub1 : n + 1 - 1 = n := Nat.add_sub_cancel n 1
    have hsub2 : n + 2 - 1 = n + 1 := Nat.add_sub_cancel (n + 1) 1
    rw [hsub1, hsub2]
    calc
      2 * (n + 1) + (n + 1) * n
          = (n + 1) * 2 + (n + 1) * n := by rw [Nat.mul_comm 2 (n + 1)]
      _   = (n + 1) * (2 + n) := (Nat.mul_add (n + 1) 2 n).symm
      _   = (n + 2) * (n + 1) := by rw [Nat.add_comm 2 n, Nat.mul_comm]

theorem choose_two_eq (n : Nat) : choose n 2 = n * (n - 1) / 2 := by
  have h := choose_two_double n
  rw [← h, Nat.mul_div_right _ (by decide : 0 < 2)]

/-- **Subset-Parity Lemma 1 (`card_subsets_1_even`):**
    On any even-sized `2k`-square board, the count of 1-element placements `C(2k, 1)` is even. -/
theorem card_subsets_1_even (k : Nat) : choose (2 * k) 1 % 2 = 0 := by
  rw [choose_one_right]
  exact Nat.mul_mod_right 2 k

/-- **Subset-Parity Lemma 2 (`card_subsets_2_parity`):**
    On any even-sized `2k`-square board, `C(2k, 2) ≡ k (mod 2)`.
    In particular `m = 26 (k = 13)` is odd (`325 ≡ 1 mod 2`) and `m = 24 (k = 12)` is even (`276 ≡ 0 mod 2`). -/
theorem card_subsets_2_parity (k : Nat) : choose (2 * k) 2 % 2 = k % 2 := by
  cases k with
  | zero => rfl
  | succ m =>
    have h2 : choose (2 * (m + 1)) 2 = (m + 1) * (2 * m + 1) := by
      have hd := choose_two_double (2 * (m + 1))
      have hsub : 2 * (m + 1) - 1 = 2 * m + 1 := by
        rw [Nat.mul_succ]; rfl
      rw [hsub] at hd
      have hr : 2 * (m + 1) * (2 * m + 1) = 2 * ((m + 1) * (2 * m + 1)) := Nat.mul_assoc 2 (m + 1) (2 * m + 1)
      rw [hr] at hd
      have hdiv := congrArg (· / 2) hd
      rw [Nat.mul_div_right _ (by decide : 0 < 2), Nat.mul_div_right _ (by decide : 0 < 2)] at hdiv
      exact hdiv
    rw [h2, Nat.mul_mod, Nat.mul_add_mod]
    change ((m + 1) % 2 * 1) % 2 = (m + 1) % 2
    rw [Nat.mul_one, Nat.mod_mod]

/-- Concrete verification of `card_subsets_2_parity` at `m = 26, 24, 36, 34`. -/
theorem choose_concrete_parities :
    (choose 26 2 = 325 ∧ choose 26 2 % 2 = 1) ∧
    (choose 24 2 = 276 ∧ choose 24 2 % 2 = 0) ∧
    (choose 36 2 = 630 ∧ choose 36 2 % 2 = 0) ∧
    (choose 34 2 = 561 ∧ choose 34 2 % 2 = 1) := by
  exact ⟨⟨rfl, rfl⟩, ⟨rfl, rfl⟩, ⟨rfl, rfl⟩, ⟨rfl, rfl⟩⟩

/-- Exact finite-set cardinality of 1-element subsets of `Fin n` equals `choose n 1`. -/
theorem cardP_subsets_1_eq (n : Nat) :
    cardP (finiteTypeFin n) (fun _ => True) = choose n 1 := by
  rw [cardP_true_eq_length, choose_one_right]
  exact finElems_length n

/-- Exact finite-set parity of 1-element subsets of `Fin (2 * k)` is `0 (mod 2)`. -/
theorem cardP_subsets_1_even (k : Nat) :
    cardP (finiteTypeFin (2 * k)) (fun _ => True) % 2 = 0 := by
  rw [cardP_subsets_1_eq]
  exact card_subsets_1_even k

private theorem cardP_lt_fin :
    ∀ (n : Nat) (j : Nat), j ≤ n →
      ((finElems n).filter (fun i : Fin n => decide (i.val < j))).length = j
  | 0, 0, _ => rfl
  | 0, j + 1, h => nomatch h
  | n + 1, 0, _ => by
    have hnil : ∀ (l : List (Fin (n + 1))), l.filter (fun i => decide (i.val < 0)) = [] := by
      intro l
      induction l with
      | nil => rfl
      | cons a t ih =>
        have hf : decide (a.val < 0) = false := decide_of_neg (Nat.not_lt_zero a.val)
        simp only [List.filter_cons, hf]
        exact ih
    rw [hnil]; rfl
  | n + 1, j + 1, hle => by
    unfold finElems
    have h0 : decide ((⟨0, Nat.zero_lt_succ n⟩ : Fin (n + 1)).val < j + 1) = true :=
      decide_of_pos (Nat.zero_lt_succ j)
    simp only [List.filter_cons, h0]
    apply congrArg Nat.succ
    have hmap : ∀ (l : List (Fin n)),
        ((l.map Fin.succ).filter (fun i : Fin (n + 1) => decide (i.val < j + 1))).length =
        (l.filter (fun i : Fin n => decide (i.val < j))).length := by
      intro l
      induction l with
      | nil => rfl
      | cons a t ih =>
        have heq : decide (a.val + 1 < j + 1) = decide (a.val < j) := by
          by_cases hlt : a.val < j
          · rw [decide_of_pos (Nat.succ_lt_succ hlt), decide_of_pos hlt]
          · rw [decide_of_neg (fun hs => hlt (Nat.lt_of_succ_lt_succ hs)), decide_of_neg hlt]
        simp only [List.map_cons, List.filter_cons, Fin.val_succ, heq]
        cases decide (a.val < j) with
        | false => exact ih
        | true => exact congrArg Nat.succ ih
    rw [hmap (finElems n)]
    exact cardP_lt_fin n j (Nat.le_of_succ_le_succ hle)

private theorem length_filter_pairs_lt (n : Nat) :
    (((finElems n).flatMap (fun j => (finElems n).map (fun i => (i, j)))).filter
      (fun p => decide (p.1.val < p.2.val))).length = choose n 2 := by
  have hsum : ∀ (l : List (Fin n)),
      ((l.flatMap (fun j => (finElems n).map (fun i => (i, j)))).filter
        (fun p => decide (p.1.val < p.2.val))).length =
      (l.map (fun j => j.val)).sum := by
    intro l
    induction l with
    | nil => rfl
    | cons j t ih =>
      rw [List.flatMap_cons, List.filter_append, List.length_append, ih]
      change (((finElems n).map (fun i => (i, j))).filter (fun p => decide (p.1.val < p.2.val))).length +
             (t.map (fun j' => j'.val)).sum =
             j.val + (t.map (fun j' => j'.val)).sum
      apply congrArg (· + (t.map (fun j' => j'.val)).sum)
      have hmap : ∀ (li : List (Fin n)),
          ((li.map (fun i => (i, j))).filter (fun p => decide (p.1.val < p.2.val))).length =
          (li.filter (fun i => decide (i.val < j.val))).length := by
        intro li
        induction li with
        | nil => rfl
        | cons i ti ihi =>
          change (match decide (i.val < j.val) with
                  | true => (i, j) :: (ti.map _).filter _
                  | false => (ti.map _).filter _).length =
                 (match decide (i.val < j.val) with
                  | true => i :: ti.filter _
                  | false => ti.filter _).length
          cases decide (i.val < j.val) with
          | false => exact ihi
          | true => exact congrArg Nat.succ ihi
      rw [hmap (finElems n)]
      exact cardP_lt_fin n j.val (Nat.le_of_lt j.isLt)
  rw [hsum (finElems n)]
  clear hsum
  induction n with
  | zero => rfl
  | succ m ih =>
    unfold finElems
    change 0 + (((finElems m).map Fin.succ).map (fun j => j.val)).sum = choose (m + 1) 2
    rw [Nat.zero_add, choose_two_succ]
    have hshift : ∀ (l : List (Fin m)),
        ((l.map Fin.succ).map (fun j => j.val)).sum = l.length + (l.map (fun j => j.val)).sum := by
      intro l
      induction l with
      | nil => rfl
      | cons a t ihl =>
        change (a.val + 1) + ((t.map Fin.succ).map (fun j => j.val)).sum =
               (t.length + 1) + (a.val + (t.map (fun j => j.val)).sum)
        rw [ihl]
        calc
          a.val + 1 + (t.length + (t.map (fun j => j.val)).sum)
              = 1 + (a.val + (t.length + (t.map (fun j => j.val)).sum)) := by
                  rw [Nat.add_comm a.val 1, Nat.add_assoc]
          _   = 1 + (t.length + (a.val + (t.map (fun j => j.val)).sum)) := by
                  rw [Nat.add_left_comm a.val t.length]
          _   = (t.length + 1) + (a.val + (t.map (fun j => j.val)).sum) := by
                  rw [← Nat.add_assoc, Nat.add_comm 1 t.length]
    rw [hshift (finElems m), finElems_length m, ih]

/-- Exact finite-set cardinality of 2-element unordered subsets `{(i, j) | i < j}` of `Fin n`
    equals `choose n 2`. -/
theorem cardP_subsets_2_eq (n : Nat) :
    cardP (finiteTypeProd (finiteTypeFin n) (finiteTypeFin n))
      (fun p => p.1.val < p.2.val) = choose n 2 := by
  let Fswap : FiniteType (Fin n × Fin n) :=
    finiteTypeOfEquiv (finiteTypeProd (finiteTypeFin n) (finiteTypeFin n))
      (fun p => (p.2, p.1)) (fun p => (p.2, p.1))
      (fun ⟨_, _⟩ => rfl) (fun ⟨_, _⟩ => rfl)
  rw [cardP_finiteType_independent (finiteTypeProd (finiteTypeFin n) (finiteTypeFin n)) Fswap]
  unfold cardP FiniteType.card Fswap finiteTypeOfEquiv finiteTypeProd finiteTypeFin
  dsimp only
  have hmap :
      (((finElems n).flatMap (fun a => (finElems n).map (fun b => (a, b)))).map
        (fun p => (p.2, p.1))) =
      (finElems n).flatMap (fun j => (finElems n).map (fun i => (i, j))) := by
    have haux : ∀ (l₁ l₂ : List (Fin n)),
        (l₁.flatMap (fun a => l₂.map (fun b => (a, b)))).map (fun p => (p.2, p.1)) =
        l₁.flatMap (fun a => l₂.map (fun b => (b, a))) := by
      intro l₁ l₂
      induction l₁ with
      | nil => rfl
      | cons a t ih =>
        rw [List.flatMap_cons, List.map_append, List.flatMap_cons, ih]
        congr 1
        clear ih
        induction l₂ with
        | nil => rfl
        | cons b tb ihb =>
          change (b, a) :: (tb.map (fun b' => (a, b'))).map (fun p => (p.2, p.1)) =
                 (b, a) :: tb.map (fun b' => (b', a))
          exact congrArg (List.cons (b, a)) ihb
    exact haux (finElems n) (finElems n)
  rw [hmap]
  exact length_filter_pairs_lt n

/-- Exact finite-set parity of 2-element subsets of `Fin (2 * k)` equals `k % 2`. -/
theorem cardP_subsets_2_parity (k : Nat) :
    cardP (finiteTypeProd (finiteTypeFin (2 * k)) (finiteTypeFin (2 * k)))
      (fun p => p.1.val < p.2.val) % 2 = k % 2 := by
  rw [cardP_subsets_2_eq]
  exact card_subsets_2_parity k

/-! #### Lucas's Theorem Mod 2 & `V10`'s Complete 9-Row Knight-Placement Mod-2 Table (`c_W = c_B = 2`) -/

theorem choose_mod2_0 (n : Nat) : choose n 0 % 2 = 1 := by
  rw [choose_zero_right]

theorem choose_mod2_1 (n : Nat) : choose n 1 % 2 = n % 2 := by
  rw [choose_one_right]

theorem choose_mod2_2 (n : Nat) : choose n 2 % 2 = (n / 2) % 2 := by
  have hdiv : n = 2 * (n / 2) + n % 2 := (Nat.div_add_mod n 2).symm
  cases mod_two_eq_zero_or_one n with
  | inl h0 =>
    generalize n / 2 = q at hdiv ⊢
    rw [h0, Nat.add_zero] at hdiv
    rw [hdiv]
    exact card_subsets_2_parity q
  | inr h1 =>
    generalize n / 2 = q at hdiv ⊢
    rw [h1] at hdiv
    rw [hdiv, choose_two_succ, Nat.add_mod, Nat.mul_mod_right, Nat.zero_add, Nat.mod_mod]
    exact card_subsets_2_parity q

/-- Binary Pascal mod-2 identity: `C(n + 2, k + 2) ≡ C(n, k) + C(n, k + 2) (mod 2)`. -/
theorem choose_add_two_mod2 (n k : Nat) :
    choose (n + 2) (k + 2) % 2 = (choose n k + choose n (k + 2)) % 2 := by
  rw [choose_succ_succ (n + 1) (k + 1), choose_succ_succ n k, choose_succ_succ n (k + 1)]
  have hrearr :
      (choose n k + choose n (k + 1)) + (choose n (k + 1) + choose n (k + 2)) =
      2 * choose n (k + 1) + (choose n k + choose n (k + 2)) := by
    rw [Nat.two_mul]
    calc
      (choose n k + choose n (k + 1)) + (choose n (k + 1) + choose n (k + 2))
          = choose n k + (choose n (k + 1) + (choose n (k + 1) + choose n (k + 2))) := Nat.add_assoc _ _ _
      _   = choose n k + ((choose n (k + 1) + choose n (k + 1)) + choose n (k + 2)) := by rw [Nat.add_assoc]
      _   = (choose n (k + 1) + choose n (k + 1)) + (choose n k + choose n (k + 2)) := Nat.add_left_comm _ _ _
  rw [hrearr, two_mul_add_mod_two]

/-- **Lucas's Theorem Binary Step Mod 2 (`lucas_step_mod2`):**
    For all `n, k` and bits `b₁, b₂ ∈ {0, 1}`:
    `choose (2 * n + b₁) (2 * k + b₂) % 2 = (choose n k * choose b₁ b₂) % 2`. -/
theorem lucas_step_mod2 :
    ∀ (n k : Nat),
      choose (2 * n) (2 * k) % 2 = choose n k % 2 ∧
      choose (2 * n) (2 * k + 1) % 2 = 0 ∧
      choose (2 * n + 1) (2 * k) % 2 = choose n k % 2 ∧
      choose (2 * n + 1) (2 * k + 1) % 2 = choose n k % 2
  | 0, k => by
    cases k with
    | zero => exact ⟨rfl, rfl, rfl, rfl⟩
    | succ m =>
      have h0 : 2 * (m + 1) = (2 * m + 1) + 1 := by rw [Nat.mul_succ]
      rw [h0]
      exact ⟨rfl, rfl, rfl, rfl⟩
  | n + 1, k => by
    have h2n : 2 * (n + 1) = 2 * n + 2 := Nat.mul_succ 2 n
    cases k with
    | zero =>
      have h1 : choose (2 * (n + 1)) 1 % 2 = 0 := card_subsets_1_even (n + 1)
      have h3 : choose (2 * (n + 1) + 1) 1 % 2 = choose (n + 1) 0 % 2 := by
        rw [choose_one_right, choose_zero_right, Nat.mul_add_mod]
      exact ⟨rfl, h1, rfl, h3⟩
    | succ m =>
      have h2m : 2 * (m + 1) = 2 * m + 2 := Nat.mul_succ 2 m
      have h2m1 : 2 * m + 1 + 2 = 2 * (m + 1) + 1 := by rw [Nat.mul_succ, Nat.add_right_comm]
      have ih1 := lucas_step_mod2 n m
      have ih2 := lucas_step_mod2 n (m + 1)
      have hEE : choose (2 * (n + 1)) (2 * (m + 1)) % 2 = choose (n + 1) (m + 1) % 2 := by
        rw [h2n, h2m, choose_add_two_mod2, Nat.add_mod, ih1.1, ← h2m, ih2.1, ← Nat.add_mod]
        rfl
      have hEO : choose (2 * (n + 1)) (2 * (m + 1) + 1) % 2 = 0 := by
        rw [h2n, ← h2m1, choose_add_two_mod2 (2 * n) (2 * m + 1), Nat.add_mod, ih1.2.1, h2m1, ih2.2.1]
      have hOE : choose (2 * (n + 1) + 1) (2 * (m + 1)) % 2 = choose (n + 1) (m + 1) % 2 := by
        have hstep : choose (2 * (n + 1) + 1) (2 * (m + 1)) =
                     choose (2 * (n + 1)) (2 * m + 1) + choose (2 * (n + 1)) (2 * (m + 1)) := by
          rw [h2m]; rfl
        have hprev0 : choose (2 * (n + 1)) (2 * m + 1) % 2 = 0 := by
          cases m with
          | zero => exact card_subsets_1_even (n + 1)
          | succ m' =>
            have ih' := lucas_step_mod2 n m'
            have ih'' := lucas_step_mod2 n (m' + 1)
            have h2m'1 : 2 * m' + 1 + 2 = 2 * (m' + 1) + 1 := by rw [Nat.mul_succ, Nat.add_right_comm]
            rw [h2n, ← h2m'1, choose_add_two_mod2 (2 * n) (2 * m' + 1), Nat.add_mod,
                ih'.2.1, h2m'1, ih''.2.1]
        rw [hstep, Nat.add_mod, hprev0, hEE, Nat.zero_add, Nat.mod_mod]
      have hOO : choose (2 * (n + 1) + 1) (2 * (m + 1) + 1) % 2 = choose (n + 1) (m + 1) % 2 := by
        rw [choose_succ_succ, Nat.add_mod, hEE, hEO, Nat.add_zero, Nat.mod_mod]
      exact ⟨hEE, hEO, hOE, hOO⟩

/-- Exact non-checking combinatorial count `A_tot(0, 0)` from `V10` Thm V10-2 for `c_W = c_B = 2`
    on an `M`-square free board (`M ≥ 4`) with `(kW, kB) ∈ {0,1,2}^2` free knights. -/
def aTot00_c2 (M kW kB : Nat) : Nat :=
  choose 2 0 * choose (M - 4) kW * choose (M - 2 - kW) kB +
  (if 1 ≤ kW then choose 2 1 * choose (M - 4) (kW - 1) * choose (M - 2 - kW + 1) kB else 0) +
  (if 2 ≤ kW then choose 2 2 * choose (M - 4) (kW - 2) * choose (M - 2 - kW + 2) kB else 0)

private theorem nat_sub_4_mod2 (m : Nat) : (m + 4 - 4) % 2 = m % 2 := by
  rw [Nat.add_sub_cancel]

private theorem nat_add_4_div2_mod2 (m : Nat) : ((m + 4) / 2) % 2 = (m / 2) % 2 := by
  have h1 : (m + 4) / 2 = m / 2 + 2 := by
    have h4 : m + 4 = (m + 2) + 2 := rfl
    rw [h4, Nat.add_div_right (m + 2) (by decide : 0 < 2), Nat.add_div_right m (by decide : 0 < 2)]
  rw [h1, Nat.add_mod]
  change (m / 2 % 2 + 0) % 2 = m / 2 % 2
  rw [Nat.add_zero, Nat.mod_mod]

private theorem nat_add_2_div2_mod2 (m : Nat) : ((m + 2) / 2) % 2 = (1 + m / 2) % 2 := by
  rw [Nat.add_div_right m (by decide : 0 < 2), Nat.add_comm]

private theorem nat_add_2_mod2 (m : Nat) : (m + 2) % 2 = m % 2 := by
  rw [Nat.add_mod]
  change (m % 2 + 0) % 2 = m % 2
  rw [Nat.add_zero, Nat.mod_mod]

private theorem nat_add_4_mod2 (m : Nat) : (m + 4) % 2 = m % 2 := by
  rw [Nat.add_mod]
  change (m % 2 + 0) % 2 = m % 2
  rw [Nat.add_zero, Nat.mod_mod]

/-- **`V10` Theorem V10-2 (`v10_lucas_knight_table_c2`):**
    Complete 9-row closed-form Lucas mod-2 parity table for `c_W = c_B = 2` and ALL `M ≥ 4`:
    - `(0, 0) ↦ 1`,
    - `(1, 0), (0, 1) ↦ M % 2`,
    - `(2, 0), (0, 2) ↦ (1 + M / 2) % 2`,
    - **`(1, 1) ↦ 0` (IDENTICAL MOD-2 ANNIHILATION!)**,
    - `(2, 1), (1, 2) ↦ (M % 2 * ((1 + M / 2) % 2)) % 2`,
    - **`(2, 2) ↦ 1` (CONSTANT ODD FOR EVERY `M ≥ 4`!)**. -/
theorem v10_lucas_knight_table_c2 (m : Nat) :
    let M := m + 4
    aTot00_c2 M 0 0 % 2 = 1 ∧
    aTot00_c2 M 1 0 % 2 = M % 2 ∧
    aTot00_c2 M 0 1 % 2 = M % 2 ∧
    aTot00_c2 M 2 0 % 2 = (1 + M / 2) % 2 ∧
    aTot00_c2 M 0 2 % 2 = (1 + M / 2) % 2 ∧
    aTot00_c2 M 1 1 % 2 = 0 ∧
    aTot00_c2 M 2 1 % 2 = (M % 2 * ((1 + M / 2) % 2)) % 2 ∧
    aTot00_c2 M 1 2 % 2 = (M % 2 * ((1 + M / 2) % 2)) % 2 ∧
    aTot00_c2 M 2 2 % 2 = 1 := by
  intro M
  have hM4 : M - 4 = m := Nat.add_sub_cancel m 4
  have hM2 : M - 2 = m + 2 := by
    change (m + 2) + 2 - 2 = m + 2
    exact Nat.add_sub_cancel (m + 2) 2
  have hM3 : M - 2 - 1 = m + 1 := by
    rw [hM2]; exact Nat.add_sub_cancel (m + 1) 1
  have hM22 : M - 2 - 2 = m := by
    rw [hM2]; exact Nat.add_sub_cancel m 2
  have hMmod : M % 2 = m % 2 := nat_add_4_mod2 m
  have hMdiv : (M / 2) % 2 = (m / 2) % 2 := nat_add_4_div2_mod2 m
  have hc20 : choose 2 0 = 1 := rfl
  have hc21 : choose 2 1 = 2 := rfl
  have hc22 : choose 2 2 = 1 := rfl
  have h_00 : aTot00_c2 M 0 0 % 2 = 1 := by
    unfold aTot00_c2
    rw [ite_neg (by decide), ite_neg (by decide), choose_zero_right, choose_zero_right]
    rfl
  have h_10 : aTot00_c2 M 1 0 % 2 = M % 2 := by
    unfold aTot00_c2
    rw [ite_pos (by decide), ite_neg (by decide), hc20, hc21, choose_zero_right, choose_zero_right,
        choose_zero_right, hM4, choose_one_right, Nat.one_mul, Nat.mul_one, Nat.mul_one, Nat.mul_one,
        Nat.add_zero, nat_add_2_mod2, hMmod]
  have h_01 : aTot00_c2 M 0 1 % 2 = M % 2 := by
    unfold aTot00_c2
    rw [ite_neg (by decide), ite_neg (by decide), hc20, choose_zero_right, Nat.sub_zero, hM2,
        choose_one_right, Nat.one_mul, Nat.add_zero, Nat.add_zero,
        nat_add_2_mod2, hMmod]
  have h_20 : aTot00_c2 M 2 0 % 2 = (1 + M / 2) % 2 := by
    unfold aTot00_c2
    rw [ite_pos (by decide), ite_pos (by decide), hc20, hc21, hc22, choose_zero_right,
        choose_zero_right, choose_zero_right, hM4]
    have hz : choose (M - 2 - 2 + 2) 0 = 1 := choose_zero_right _
    rw [hz]
    change (1 * choose m 2 * 1 + 2 * choose m 1 * 1 + 1 * 1 * 1) % 2 = (1 + M / 2) % 2
    rw [Nat.one_mul, Nat.mul_one, Nat.mul_one, Nat.mul_one,
        Nat.add_right_comm, Nat.add_comm (choose m 2 + 1) (2 * choose m 1),
        two_mul_add_mod_two, Nat.add_mod, choose_mod2_2 m, Nat.add_comm _ (1 % 2),
        Nat.add_mod 1 (M / 2) 2, hMdiv]
  have h_02 : aTot00_c2 M 0 2 % 2 = (1 + M / 2) % 2 := by
    unfold aTot00_c2
    rw [ite_neg (by decide), ite_neg (by decide), hc20, choose_zero_right, Nat.sub_zero, hM2,
        Nat.one_mul, Nat.add_zero, Nat.add_zero,
        choose_mod2_2 (m + 2), nat_add_2_div2_mod2 m,
        Nat.add_mod 1 (m / 2) 2, Nat.add_mod 1 (M / 2) 2, hMdiv]
  have h_11 : aTot00_c2 M 1 1 % 2 = 0 := by
    unfold aTot00_c2
    rw [ite_pos (by decide), ite_neg (by decide), hc20, hc21, hM4, hM3, choose_one_right,
        choose_one_right, choose_zero_right]
    change (1 * m * (m + 1) + 2 * 1 * choose (m + 1 + 1) 1 + 0) % 2 = 0
    rw [Nat.one_mul, Nat.add_zero, Nat.mul_assoc 2, Nat.add_comm _ (2 * _), two_mul_add_mod_two,
        Nat.mul_mod, Nat.add_mod m 1 2]
    cases mod_two_eq_zero_or_one m with
    | inl h0 => rw [h0]
    | inr h1 => rw [h1]
  have h_21 : aTot00_c2 M 2 1 % 2 = (M % 2 * ((1 + M / 2) % 2)) % 2 := by
    unfold aTot00_c2
    rw [ite_pos (by decide), ite_pos (by decide), hc20, hc21, hc22, hM4, hM22, choose_zero_right]
    change (1 * choose m 2 * choose m 1 + 2 * choose m 1 * choose (m + 1) 1 + 1 * 1 * choose (m + 2) 1) % 2 =
           (M % 2 * ((1 + M / 2) % 2)) % 2
    rw [choose_one_right, choose_one_right, choose_one_right, Nat.one_mul, Nat.one_mul,
        Nat.mul_assoc 2, Nat.add_right_comm, Nat.add_comm _ (2 * _), two_mul_add_mod_two,
        Nat.add_mod, Nat.mul_mod, choose_mod2_2 m, nat_add_2_mod2 m,
        hMmod, Nat.add_mod 1 (M / 2) 2, hMdiv]
    cases mod_two_eq_zero_or_one m with
    | inl hm0 =>
      rw [hm0]; cases mod_two_eq_zero_or_one (m / 2) with
      | inl hd0 => rw [hd0]
      | inr hd1 => rw [hd1]
    | inr hm1 =>
      rw [hm1]; cases mod_two_eq_zero_or_one (m / 2) with
      | inl hd0 => rw [hd0]
      | inr hd1 => rw [hd1]
  have h_12 : aTot00_c2 M 1 2 % 2 = (M % 2 * ((1 + M / 2) % 2)) % 2 := by
    unfold aTot00_c2
    rw [ite_pos (by decide), ite_neg (by decide), hc20, hc21, hM4, hM3, choose_one_right, choose_zero_right]
    change (1 * m * choose (m + 1) 2 + 2 * 1 * choose (m + 1 + 1) 2 + 0) % 2 =
           (M % 2 * ((1 + M / 2) % 2)) % 2
    rw [Nat.one_mul, Nat.add_zero, Nat.mul_assoc 2, Nat.add_comm _ (2 * _), two_mul_add_mod_two,
        Nat.mul_mod, choose_mod2_2 (m + 1), hMmod, Nat.add_mod 1 (M / 2) 2, hMdiv]
    have hdiv2 : ∀ k, (2 * k) / 2 = k ∧ (2 * k + 1) / 2 = k := by
      intro k; induction k with
      | zero => exact ⟨rfl, rfl⟩
      | succ k ih =>
        constructor
        · rw [Nat.mul_succ, Nat.add_div_right _ (by decide : 0 < 2), ih.1]
        · rw [Nat.mul_succ, Nat.add_right_comm, Nat.add_div_right _ (by decide : 0 < 2), ih.2]
    have hdiv_step : ((m + 1) / 2) % 2 = if m % 2 = 0 then (m / 2) % 2 else (1 + m / 2) % 2 := by
      have hm := (Nat.div_add_mod m 2).symm
      cases mod_two_eq_zero_or_one m with
      | inl h0 =>
        rw [ite_pos h0]
        generalize m / 2 = q at hm ⊢
        rw [h0, Nat.add_zero] at hm
        rw [hm, (hdiv2 q).2]
      | inr h1 =>
        rw [ite_neg (by rw [h1]; decide)]
        generalize m / 2 = q at hm ⊢
        rw [h1] at hm
        have h2 : 2 * q + 1 + 1 = 2 * (q + 1) := by rw [Nat.mul_succ]
        rw [hm, h2, (hdiv2 (q + 1)).1, Nat.add_comm]
    rw [hdiv_step]
    cases mod_two_eq_zero_or_one m with
    | inl hm0 => rw [hm0, ite_pos rfl, Nat.zero_mul, Nat.zero_mul]
    | inr hm1 => rw [hm1, ite_neg (by decide), Nat.add_mod 1 (m / 2) 2]
  have h_22 : aTot00_c2 M 2 2 % 2 = 1 := by
    unfold aTot00_c2
    rw [ite_pos (by decide), ite_pos (by decide), hc20, hc21, hc22, hM4, hM22, choose_zero_right]
    change (1 * choose m 2 * choose m 2 + 2 * choose m 1 * choose (m + 1) 2 + 1 * 1 * choose (m + 2) 2) % 2 = 1
    rw [Nat.one_mul, Nat.one_mul,
        Nat.mul_assoc 2, Nat.add_right_comm, Nat.add_comm _ (2 * _), two_mul_add_mod_two,
        Nat.add_mod, Nat.mul_mod, choose_mod2_2 m, choose_mod2_2 (m + 2), nat_add_2_div2_mod2 m,
        Nat.add_mod 1 (m / 2) 2]
    cases mod_two_eq_zero_or_one (m / 2) with
    | inl hd0 => rw [hd0]
    | inr hd1 => rw [hd1]
  exact ⟨h_00, h_10, h_01, h_20, h_02, h_11, h_21, h_12, h_22⟩

/-!
### Section 3: Reusable `InvolutionTower` / `FixedPointCascade` & Airtight `I1` Hypercube Matcher
-/

/-- A bundled involution on `α`. -/
structure Invol (α : Type) where
  fn : α → α
  invol : ∀ x, fn (fn x) = x

/-- A staged sequence of involutions forming an involution tower (`I1..I8`). -/
abbrev InvolutionTower (α : Type) := List (Invol α)

/-- Surviving fixed-point predicate after sequentially applying every involution in `tower`. -/
def towerFix {α : Type} : InvolutionTower α → (α → Prop) → α → Prop
  | [], S, x => S x
  | σ :: rest, S, x => towerFix rest (fun y => S y ∧ σ.fn y = y) x

instance instDecidableTowerFix {α : Type} [DecidableEq α] :
    (tower : InvolutionTower α) → (S : α → Prop) → [DecidablePred S] →
    DecidablePred (towerFix tower S)
  | [], _, hS => hS
  | σ :: rest, S, _ =>
    @instDecidableTowerFix α _ rest (fun y => S y ∧ σ.fn y = y)
      (fun y => inferInstanceAs (Decidable (S y ∧ σ.fn y = y)))

/-- Exact characterization: `towerFix tower S x` iff `S x` and `x` is fixed by every `σ ∈ tower`. -/
theorem towerFix_iff {α : Type} :
    ∀ (tower : InvolutionTower α) (S : α → Prop) (x : α),
      towerFix tower S x ↔ S x ∧ ∀ σ, σ ∈ tower → σ.fn x = x
  | [], S, x =>
    ⟨fun h => ⟨h, fun _ hm => nomatch hm⟩, fun ⟨h, _⟩ => h⟩
  | σ :: rest, S, x => by
    unfold towerFix
    rw [towerFix_iff rest (fun y => S y ∧ σ.fn y = y) x]
    constructor
    · rintro ⟨⟨hS, hfix⟩, hall⟩
      refine ⟨hS, fun τ hm => ?_⟩
      cases hm with
      | head => exact hfix
      | tail _ ht => exact hall τ ht
    · rintro ⟨hS, hall⟩
      exact ⟨⟨hS, hall σ (List.Mem.head rest)⟩, fun τ ht => hall τ (List.Mem.tail σ ht)⟩

/-- Staged invariance: each layer `σ` preserves the surviving fixed-point set of all prior layers. -/
def TowerPreserves {α : Type} : InvolutionTower α → (α → Prop) → Prop
  | [], _ => True
  | σ :: rest, S => (∀ x, S x → S (σ.fn x)) ∧ TowerPreserves rest (fun y => S y ∧ σ.fn y = y)

/-- **Master Staged Involution Tower Theorem (`cardP_mod2_involutionTower`):**
    If finite `S` admits a staged involution tower `σ_1, ..., σ_r` (no commutativity required!),
    then `|S| % 2 = |Fix(σ_1) ∩ ... ∩ Fix(σ_r) ∩ S| % 2`. -/
theorem cardP_mod2_involutionTower {α : Type} [DecidableEq α]
    (F : FiniteType α) :
    ∀ (tower : InvolutionTower α) (S : α → Prop) [DecidablePred S],
      TowerPreserves tower S →
      cardP F S % 2 = cardP F (towerFix tower S) % 2
  | [], S, _, _ => congrArg (· % 2) (cardP_congr_iff F (fun _ => Iff.rfl))
  | σ :: rest, S, _, ⟨hPres, hRest⟩ => by
    have h1 := cardP_mod2_eq_fixedPoints_mod2 F S σ.fn σ.invol hPres
    have h2 := cardP_mod2_involutionTower F rest (fun y => S y ∧ σ.fn y = y) hRest
    exact h1.trans h2

/-- Commuting involutions automatically satisfy `TowerPreserves` on every `S` they each preserve. -/
theorem towerPreserves_of_commuting {α : Type} :
    ∀ (tower : InvolutionTower α) (S : α → Prop),
      (∀ σ, σ ∈ tower → ∀ x, S x → S (σ.fn x)) →
      (∀ σ₁, σ₁ ∈ tower → ∀ σ₂, σ₂ ∈ tower → ∀ x, σ₁.fn (σ₂.fn x) = σ₂.fn (σ₁.fn x)) →
      TowerPreserves tower S
  | [], _, _, _ => trivial
  | σ :: rest, S, hPres, hComm => by
    refine ⟨hPres σ (List.Mem.head rest), ?_⟩
    apply towerPreserves_of_commuting rest (fun y => S y ∧ σ.fn y = y)
    · intro τ hτ x ⟨hS, hfix⟩
      refine ⟨hPres τ (List.Mem.tail σ hτ) x hS, ?_⟩
      rw [hComm σ (List.Mem.head rest) τ (List.Mem.tail σ hτ) x, hfix]
    · intro τ₁ h₁ τ₂ h₂ x
      exact hComm τ₁ (List.Mem.tail σ h₁) τ₂ (List.Mem.tail σ h₂) x

/-- **Commuting Involution Family Reduction (`cardP_mod2_commutingTower`):**
    If pairwise-commuting involutions `σ_1, ..., σ_r` all preserve `S`, then
    `|S| % 2 = |{x ∈ S | ∀ i, σ_i(x) = x}| % 2`. -/
theorem cardP_mod2_commutingTower {α : Type} [DecidableEq α]
    (F : FiniteType α) (tower : InvolutionTower α) (S : α → Prop) [DecidablePred S]
    (hPres : ∀ σ, σ ∈ tower → ∀ x, S x → S (σ.fn x))
    (hComm : ∀ σ₁, σ₁ ∈ tower → ∀ σ₂, σ₂ ∈ tower → ∀ x, σ₁.fn (σ₂.fn x) = σ₂.fn (σ₁.fn x)) :
    cardP F S % 2 = cardP F (towerFix tower S) % 2 :=
  cardP_mod2_involutionTower F tower S (towerPreserves_of_commuting tower S hPres hComm)

/-- Unique fixed point of an involution tower forces odd cardinality (`% 2 = 1`). -/
theorem cardP_mod2_eq_one_of_unique_towerFix {α : Type} [DecidableEq α]
    (F : FiniteType α) (tower : InvolutionTower α) (S : α → Prop) [DecidablePred S]
    (hPres : TowerPreserves tower S) (u : α)
    (hUniq : ∀ x, towerFix tower S x ↔ x = u) :
    cardP F S % 2 = 1 := by
  rw [cardP_mod2_involutionTower F tower S hPres]
  rw [cardP_eq_one_of_unique F (towerFix tower S) u hUniq]

/-- Empty fixed-point set of an involution tower forces even cardinality (`% 2 = 0`). -/
theorem cardP_mod2_eq_zero_of_empty_towerFix {α : Type} [DecidableEq α]
    (F : FiniteType α) (tower : InvolutionTower α) (S : α → Prop) [DecidablePred S]
    (hPres : TowerPreserves tower S)
    (hEmpty : ∀ x, ¬ towerFix tower S x) :
    cardP F S % 2 = 0 := by
  rw [cardP_mod2_involutionTower F tower S hPres]
  rw [cardP_eq_zero_of_forall_not F (towerFix tower S) hEmpty]

/-! #### Airtight `I1` Sequential Castling-Hypercube Matching (`V10` Thm V10-1) -/

/-- Restricted single-bit castling toggle on an arbitrary subset `U ⊆ α × Rights`:
    pairs `(a, r)` with `(a, toggle b r)` iff BOTH lie in `U`, and fixes all other points.
    Unconditionally an involution on EVERY subset `U` (even punctured non-product cubes!). -/
def restrictedCastleToggle {α : Type} (b : CastleBit) (U : α × Rights → Prop) [DecidablePred U] :
    α × Rights → α × Rights :=
  fun x => if U x ∧ U (x.1, toggleCastleBit b x.2) then (x.1, toggleCastleBit b x.2) else x

theorem restrictedCastleToggle_invol {α : Type} (b : CastleBit)
    (U : α × Rights → Prop) [DecidablePred U] (x : α × Rights) :
    restrictedCastleToggle b U (restrictedCastleToggle b U x) = x := by
  rcases x with ⟨a, r⟩
  unfold restrictedCastleToggle
  by_cases h : U (a, r) ∧ U (a, toggleCastleBit b r)
  · rw [ite_pos h]
    have h' : U (a, toggleCastleBit b r) ∧ U (a, toggleCastleBit b (toggleCastleBit b r)) := by
      rw [toggleCastleBit_invol b r]
      exact ⟨h.2, h.1⟩
    rw [ite_pos h', toggleCastleBit_invol b r]
  · rw [ite_neg h, ite_neg h]

def restrictedCastleInvol {α : Type} (b : CastleBit)
    (U : α × Rights → Prop) [DecidablePred U] : Invol (α × Rights) where
  fn := restrictedCastleToggle b U
  invol := restrictedCastleToggle_invol b U

theorem restrictedCastleToggle_preserves {α : Type} (b : CastleBit)
    (U : α × Rights → Prop) [DecidablePred U] (x : α × Rights) (hx : U x) :
    U (restrictedCastleToggle b U x) := by
  unfold restrictedCastleToggle
  split
  · rename_i h; exact h.2
  · exact hx

theorem restrictedCastleToggle_fix_iff {α : Type} (b : CastleBit)
    (U : α × Rights → Prop) [DecidablePred U] (x : α × Rights) :
    (U x ∧ restrictedCastleToggle b U x = x) ↔ (U x ∧ ¬ U (x.1, toggleCastleBit b x.2)) := by
  rcases x with ⟨a, r⟩
  unfold restrictedCastleToggle
  constructor
  · rintro ⟨hU, hfix⟩
    refine ⟨hU, fun hT => ?_⟩
    rw [ite_pos ⟨hU, hT⟩] at hfix
    exact toggleCastleBit_ne b r (congrArg Prod.snd hfix)
  · rintro ⟨hU, hNT⟩
    exact ⟨hU, ite_neg (fun h => hNT h.2)⟩

/-- Sequential coordinate-matching residuals `R_1, R_2, R_3, R_4` along `[WK, WQ, BK, BQ]`. -/
def castleRes1 {α : Type} (U : α × Rights → Prop) (x : α × Rights) : Prop :=
  U x ∧ ¬ U (x.1, toggleCastleBit .wk x.2)

def castleRes2 {α : Type} (U : α × Rights → Prop) (x : α × Rights) : Prop :=
  castleRes1 U x ∧ ¬ castleRes1 U (x.1, toggleCastleBit .wq x.2)

def castleRes3 {α : Type} (U : α × Rights → Prop) (x : α × Rights) : Prop :=
  castleRes2 U x ∧ ¬ castleRes2 U (x.1, toggleCastleBit .bk x.2)

def castleRes4 {α : Type} (U : α × Rights → Prop) (x : α × Rights) : Prop :=
  castleRes3 U x ∧ ¬ castleRes3 U (x.1, toggleCastleBit .bq x.2)

instance instDecidableCastleRes1 {α : Type} (U : α × Rights → Prop) [DecidablePred U] :
    DecidablePred (castleRes1 U) :=
  fun x => inferInstanceAs (Decidable (U x ∧ ¬ U (x.1, toggleCastleBit .wk x.2)))

instance instDecidableCastleRes2 {α : Type} (U : α × Rights → Prop) [DecidablePred U] :
    DecidablePred (castleRes2 U) :=
  fun x => inferInstanceAs (Decidable (castleRes1 U x ∧ ¬ castleRes1 U (x.1, toggleCastleBit .wq x.2)))

instance instDecidableCastleRes3 {α : Type} (U : α × Rights → Prop) [DecidablePred U] :
    DecidablePred (castleRes3 U) :=
  fun x => inferInstanceAs (Decidable (castleRes2 U x ∧ ¬ castleRes2 U (x.1, toggleCastleBit .bk x.2)))

instance instDecidableCastleRes4 {α : Type} (U : α × Rights → Prop) [DecidablePred U] :
    DecidablePred (castleRes4 U) :=
  fun x => inferInstanceAs (Decidable (castleRes3 U x ∧ ¬ castleRes3 U (x.1, toggleCastleBit .bq x.2)))

/-- **`V10` Theorem V10-1 (`seq_castle_hypercube_mod2`):**
    The 4-stage sequential coordinate-matching involution `I1` reduces ANY subset
    `U ⊆ α × Rights` (including punctured non-product cubes `{K, Q, KQ}` and starvation traps!)
    to its exact residual `castleRes4 U` mod 2. -/
theorem seq_castle_hypercube_mod2 {α : Type} [DecidableEq α]
    (F : FiniteType (α × Rights)) (U : α × Rights → Prop) [DecidablePred U] :
    cardP F U % 2 = cardP F (castleRes4 U) % 2 := by
  have h1 : cardP F U % 2 = cardP F (castleRes1 U) % 2 := by
    rw [cardP_mod2_eq_fixedPoints_mod2 F U (restrictedCastleToggle .wk U)
          (restrictedCastleToggle_invol .wk U) (restrictedCastleToggle_preserves .wk U)]
    exact congrArg (· % 2) (cardP_congr_iff F (restrictedCastleToggle_fix_iff .wk U))
  have h2 : cardP F (castleRes1 U) % 2 = cardP F (castleRes2 U) % 2 := by
    rw [cardP_mod2_eq_fixedPoints_mod2 F (castleRes1 U) (restrictedCastleToggle .wq (castleRes1 U))
          (restrictedCastleToggle_invol .wq (castleRes1 U))
          (restrictedCastleToggle_preserves .wq (castleRes1 U))]
    exact congrArg (· % 2) (cardP_congr_iff F (restrictedCastleToggle_fix_iff .wq (castleRes1 U)))
  have h3 : cardP F (castleRes2 U) % 2 = cardP F (castleRes3 U) % 2 := by
    rw [cardP_mod2_eq_fixedPoints_mod2 F (castleRes2 U) (restrictedCastleToggle .bk (castleRes2 U))
          (restrictedCastleToggle_invol .bk (castleRes2 U))
          (restrictedCastleToggle_preserves .bk (castleRes2 U))]
    exact congrArg (· % 2) (cardP_congr_iff F (restrictedCastleToggle_fix_iff .bk (castleRes2 U)))
  have h4 : cardP F (castleRes3 U) % 2 = cardP F (castleRes4 U) % 2 := by
    rw [cardP_mod2_eq_fixedPoints_mod2 F (castleRes3 U) (restrictedCastleToggle .bq (castleRes3 U))
          (restrictedCastleToggle_invol .bq (castleRes3 U))
          (restrictedCastleToggle_preserves .bq (castleRes3 U))]
    exact congrArg (· % 2) (cardP_congr_iff F (restrictedCastleToggle_fix_iff .bq (castleRes3 U)))
  exact h1.trans (h2.trans (h3.trans h4))

/-- **`V10` Theorem V10-0 Cartesian Guard Factorization (`seq_castle_product_fiber_parity`):**
    On any Cartesian product castling fiber `S_W × S_B ⊆ {0,1}^2 × {0,1}^2`,
    `|S_W × S_B| = |S_W| * |S_B|`, so its mod-2 parity is `1` iff BOTH `|S_W|` and `|S_B|` are odd. -/
theorem seq_castle_product_fiber_parity
    (SW SB : Bool × Bool → Prop) [DecidablePred SW] [DecidablePred SB] :
    let F2 := finiteTypeProd finiteTypeBool finiteTypeBool
    cardP finiteTypeRights (fun r => SW (r.wk, r.wq) ∧ SB (r.bk, r.bq)) =
      cardP F2 SW * cardP F2 SB := by
  intro F2
  unfold finiteTypeRights
  rw [cardP_ofEquiv]
  exact cardP_prod F2 F2 SW SB

/-- **Gate-1 Counterexample (`naive_min_toggle_not_invol`):**
    Formally verifies `V10` §3's catch that naive `min T(u)` fails to be an involution on
    the 4-element subset `{0000, 1000, 0100, 0110} ⊆ Rights`:
    `naive (naive 0100) = naive 0000 = 1000 ≠ 0100`! -/
theorem naive_min_toggle_not_invol :
    let U : Rights → Bool := fun r =>
      (r == ⟨false, false, false, false⟩) || (r == ⟨true, false, false, false⟩) ||
      (r == ⟨false, true, false, false⟩)  || (r == ⟨false, true, true, false⟩)
    let naive : Rights → Rights := fun r =>
      if U (toggleCastleBit .wk r) then toggleCastleBit .wk r
      else if U (toggleCastleBit .wq r) then toggleCastleBit .wq r
      else if U (toggleCastleBit .bk r) then toggleCastleBit .bk r
      else if U (toggleCastleBit .bq r) then toggleCastleBit .bq r
      else r
    let x : Rights := ⟨false, true, false, false⟩
    U x = true ∧ naive (naive x) ≠ x := by
  exact ⟨rfl, by decide⟩

/-!
### Section 4: Exact Finite Combinatorial Model of `V6`'s `C_0^{W1}` (`cr = 0`) Cage
-/

/-- The 7 exact local corner-wing states of `C_0^{W1}` (`V6` §2.1):
    5 unsealed tree states (`K_2` at `p=0`, `P_3` at `p=1`) + 2 `G3-Seal` states (`sealW`, `sealB`). -/
inductive WingState where
  | homeCorner -- p=0, r=0: edge pawn on rank 2/7, rook on a1/h1/a8/h8
  | homeAdj    -- p=0, r=1: edge pawn on rank 2/7, rook on b1/g1/b8/g8
  | pushCorner -- p=1, r=0: edge pawn on rank 3/6, rook on a1/h1/a8/h8
  | pushAdj    -- p=1, r=1: edge pawn on rank 3/6, rook on b1/g1/b8/g8
  | pushHome   -- p=1, r=2: edge pawn on rank 3/6, rook on a2/h2/a7/h7
  | sealW      -- p=2: G3-Seal (pawn on b3/g3/b6/g6, rook on adj, WHITE knight trapped on corner)
  | sealB      -- p=3: G3-Seal (pawn on b3/g3/b6/g6, rook on adj, BLACK knight trapped on corner)
  deriving DecidableEq, Repr, Inhabited

namespace WingState

def all : List WingState :=
  [.homeCorner, .homeAdj, .pushCorner, .pushAdj, .pushHome, .sealW, .sealB]

def unsealedAll : List WingState :=
  [.homeCorner, .homeAdj, .pushCorner, .pushAdj, .pushHome]

/-- Vertical color-flip mirror on a wing state (swaps trapped knight color `sealW ↔ sealB`). -/
def mirror : WingState → WingState
  | .homeCorner => .homeCorner
  | .homeAdj    => .homeAdj
  | .pushCorner => .pushCorner
  | .pushAdj    => .pushAdj
  | .pushHome   => .pushHome
  | .sealW      => .sealB
  | .sealB      => .sealW

@[simp] theorem mirror_invol (w : WingState) : w.mirror.mirror = w := by
  cases w <;> rfl

/-- Exact wing parity contribution `π_wing` (`V6` Thm V6-1). -/
def parity : WingState → Bool
  | .homeCorner => false
  | .homeAdj    => true
  | .pushCorner => true
  | .pushAdj    => false
  | .pushHome   => false
  | .sealW      => false
  | .sealB      => false

@[simp] theorem parity_mirror (w : WingState) : w.mirror.parity = w.parity := by
  cases w <;> rfl

def isSealed : WingState → Bool
  | .homeCorner => false
  | .homeAdj    => false
  | .pushCorner => false
  | .pushAdj    => false
  | .pushHome   => false
  | .sealW      => true
  | .sealB      => true

def isSealW : WingState → Bool
  | .homeCorner => false
  | .homeAdj    => false
  | .pushCorner => false
  | .pushAdj    => false
  | .pushHome   => false
  | .sealW      => true
  | .sealB      => false

def isSealB : WingState → Bool
  | .homeCorner => false
  | .homeAdj    => false
  | .pushCorner => false
  | .pushAdj    => false
  | .pushHome   => false
  | .sealW      => false
  | .sealB      => true

def isUnsealed (w : WingState) : Bool := !w.isSealed

/-- Stratum wing-type `p ∈ {0, 1, 2, 3}` (`V6` §2.1). -/
def pType : WingState → Fin 4
  | .homeCorner | .homeAdj => ⟨0, by decide⟩
  | .pushCorner | .pushAdj | .pushHome => ⟨1, by decide⟩
  | .sealW => ⟨2, by decide⟩
  | .sealB => ⟨3, by decide⟩

theorem all_nodup : all.Nodup := by decide

theorem mem_all (w : WingState) : w ∈ all := by
  cases w <;> decide

end WingState

def finiteTypeWingState : FiniteType WingState where
  elems := WingState.all
  nodup := WingState.all_nodup
  complete := WingState.mem_all

/-- The 3 exact `(Queen, King)` states per side in `C_0^{W1}` (`V6` §2.1). -/
inductive QKState where
  | qAlive  -- Q alive on d1/d8, K fixed on e1/e8
  | qDeadKe -- Q dead, K on e1/e8 (d1/d8 empty for knights)
  | qDeadKd -- Q dead, K on d1/d8 (e1/e8 empty for knights)
  deriving DecidableEq, Repr, Inhabited

namespace QKState

def all : List QKState := [.qAlive, .qDeadKe, .qDeadKd]

def parity : QKState → Bool
  | .qAlive  => false
  | .qDeadKe => false
  | .qDeadKd => true

def kingOnD : QKState → Bool
  | .qAlive  => false
  | .qDeadKe => false
  | .qDeadKd => true

theorem all_nodup : all.Nodup := by decide

theorem mem_all (q : QKState) : q ∈ all := by
  cases q <;> decide

end QKState

def finiteTypeQKState : FiniteType QKState where
  elems := QKState.all
  nodup := QKState.all_nodup
  complete := QKState.mem_all

private def b2n (b : Bool) : Nat := if b then 1 else 0

/-- Exact `C_0^{W1}` irreversible stratum (`p0, p1, p2, p3 ∈ Fin 4`, `qW, qB : Bool`, `V6` §2.1). -/
structure C0Stratum where
  p0 : Fin 4
  p1 : Fin 4
  p2 : Fin 4
  p3 : Fin 4
  qW : Bool
  qB : Bool
  deriving DecidableEq, Repr

namespace C0Stratum

def validP (p0 p1 p2 p3 : Fin 4) : Bool :=
  let cW := b2n (p0.val ≥ 2) + b2n (p1.val ≥ 2)
  let cB := b2n (p2.val ≥ 2) + b2n (p3.val ≥ 2)
  let tW := b2n (p0.val == 2) + b2n (p1.val == 2) + b2n (p2.val == 2) + b2n (p3.val == 2)
  let tB := b2n (p0.val == 3) + b2n (p1.val == 3) + b2n (p2.val == 3) + b2n (p3.val == 3)
  decide (tW + cB ≤ 2 ∧ tB + cW ≤ 2)

def valid (st : C0Stratum) : Bool := validP st.p0 st.p1 st.p2 st.p3

end C0Stratum

def finiteTypeC0Stratum : FiniteType C0Stratum :=
  let F4 := finiteTypeFin 4
  let FP := finiteTypeProd (finiteTypeProd F4 F4) (finiteTypeProd F4 F4)
  let FQ := finiteTypeProd finiteTypeBool finiteTypeBool
  finiteTypeOfEquiv (finiteTypeProd FP FQ)
    (fun ⟨⟨⟨p0, p1⟩, ⟨p2, p3⟩⟩, ⟨qW, qB⟩⟩ => ⟨p0, p1, p2, p3, qW, qB⟩)
    (fun st => ⟨⟨⟨st.p0, st.p1⟩, ⟨st.p2, st.p3⟩⟩, ⟨st.qW, st.qB⟩⟩)
    (fun ⟨⟨⟨_, _⟩, ⟨_, _⟩⟩, ⟨_, _⟩⟩ => rfl)
    (fun ⟨_, _, _, _, _, _⟩ => rfl)

/-- **Exact `480`-Stratum Census (`c0Stratum_valid_count`):**
    `C_0^{W1}` contains exactly **`480`** valid irreversible strata (`120 × 4 = 480`, matching `V6`!). -/
theorem c0Stratum_valid_count :
    cardP finiteTypeC0Stratum (fun st => st.valid = true) = 480 := by
  let F4 := finiteTypeFin 4
  let FP := finiteTypeProd (finiteTypeProd F4 F4) (finiteTypeProd F4 F4)
  let FQ := finiteTypeProd finiteTypeBool finiteTypeBool
  unfold finiteTypeC0Stratum
  rw [cardP_ofEquiv]
  have hSplit :
      cardP (finiteTypeProd FP FQ)
        (fun x => C0Stratum.valid ⟨x.1.1.1, x.1.1.2, x.1.2.1, x.1.2.2, x.2.1, x.2.2⟩ = true) =
      cardP (finiteTypeProd FP FQ)
        (fun x => C0Stratum.validP x.1.1.1 x.1.1.2 x.1.2.1 x.1.2.2 = true ∧ True) :=
    cardP_congr_iff _ (fun _ => ⟨fun h => ⟨h, trivial⟩, fun h => h.1⟩)
  rw [hSplit, cardP_prod FP FQ (fun x => C0Stratum.validP x.1.1 x.1.2 x.2.1 x.2.2 = true) (fun _ => True)]
  have hP120 : cardP FP (fun x => C0Stratum.validP x.1.1 x.1.2 x.2.1 x.2.2 = true) = 120 := by
    rw [cardP_eq_sum_ite]
    dsimp only [FP]
    rw [sum_map_prod4 F4]
    rfl
  have hQ4 : cardP FQ (fun _ => True) = 4 := rfl
  rw [hP120, hQ4]

/-- Exact `C_0^{W1}` non-knight frame: 4 corner wings + 2 `(Q, K)` states (`16,875` valid frames). -/
structure C0Frame where
  wA  : WingState
  wH  : WingState
  bA  : WingState
  bH  : WingState
  qkW : QKState
  qkB : QKState
  deriving DecidableEq, Repr, Inhabited

namespace C0Frame

def cW (fr : C0Frame) : Nat := b2n fr.wA.isSealed + b2n fr.wH.isSealed
def cB (fr : C0Frame) : Nat := b2n fr.bA.isSealed + b2n fr.bH.isSealed
def tW (fr : C0Frame) : Nat :=
  b2n fr.wA.isSealW + b2n fr.wH.isSealW + b2n fr.bA.isSealW + b2n fr.bH.isSealW
def tB (fr : C0Frame) : Nat :=
  b2n fr.wA.isSealB + b2n fr.wH.isSealB + b2n fr.bA.isSealB + b2n fr.bH.isSealB

def validWings (wA wH bA bH : WingState) : Bool :=
  let cW := b2n wA.isSealed + b2n wH.isSealed
  let cB := b2n bA.isSealed + b2n bH.isSealed
  let tW := b2n wA.isSealW + b2n wH.isSealW + b2n bA.isSealW + b2n bH.isSealW
  let tB := b2n wA.isSealB + b2n wH.isSealB + b2n bA.isSealB + b2n bH.isSealB
  decide (tW + cB ≤ 2 ∧ tB + cW ≤ 2)

def valid (fr : C0Frame) : Bool := validWings fr.wA fr.wH fr.bA fr.bH

def fW (fr : C0Frame) : Nat := (2 - fr.cB) - fr.tW
def fB (fr : C0Frame) : Nat := (2 - fr.cW) - fr.tB

/-- Vertical color-flip mirror involution on frames (`V6` `τ_board` frame action). -/
def mirror (fr : C0Frame) : C0Frame where
  wA  := fr.bA.mirror
  wH  := fr.bH.mirror
  bA  := fr.wA.mirror
  bH  := fr.wH.mirror
  qkW := fr.qkB
  qkB := fr.qkW

@[simp] theorem mirror_invol (fr : C0Frame) : fr.mirror.mirror = fr := by
  cases fr; simp [mirror]

theorem cW_mirror (fr : C0Frame) : fr.mirror.cW = fr.cB := by
  cases fr with | mk wA wH bA bH _ _ =>
  cases bA <;> cases bH <;> rfl

theorem cB_mirror (fr : C0Frame) : fr.mirror.cB = fr.cW := by
  cases fr with | mk wA wH bA bH _ _ =>
  cases wA <;> cases wH <;> rfl

theorem tW_mirror (fr : C0Frame) : fr.mirror.tW = fr.tB := by
  cases fr with | mk wA wH bA bH _ _ =>
  unfold mirror tW tB
  have h1 : ∀ w : WingState, b2n w.mirror.isSealW = b2n w.isSealB := fun w => by cases w <;> rfl
  simp only [h1]
  rw [Nat.add_assoc (b2n wA.isSealB + b2n wH.isSealB),
      Nat.add_assoc (b2n bA.isSealB + b2n bH.isSealB),
      Nat.add_comm (b2n bA.isSealB + b2n bH.isSealB)]

theorem tB_mirror (fr : C0Frame) : fr.mirror.tB = fr.tW := by
  have h := tW_mirror fr.mirror
  rw [mirror_invol] at h
  exact h.symm

theorem valid_mirror (fr : C0Frame) : fr.mirror.valid = fr.valid := by
  unfold valid validWings
  change decide (fr.mirror.tW + fr.mirror.cB ≤ 2 ∧ fr.mirror.tB + fr.mirror.cW ≤ 2) =
         decide (fr.tW + fr.cB ≤ 2 ∧ fr.tB + fr.cW ≤ 2)
  rw [tW_mirror, cB_mirror, tB_mirror, cW_mirror]
  by_cases h1 : fr.tW + fr.cB ≤ 2 <;> by_cases h2 : fr.tB + fr.cW ≤ 2
  · rw [decide_of_pos ⟨h2, h1⟩, decide_of_pos ⟨h1, h2⟩]
  · rw [decide_of_neg (fun h => h2 h.1), decide_of_neg (fun h => h2 h.2)]
  · rw [decide_of_neg (fun h => h1 h.2), decide_of_neg (fun h => h1 h.1)]
  · rw [decide_of_neg (fun h => h1 h.2), decide_of_neg (fun h => h1 h.1)]

theorem fW_mirror (fr : C0Frame) : fr.mirror.fW = fr.fB := by
  unfold fW fB
  rw [cB_mirror, tW_mirror]

theorem fB_mirror (fr : C0Frame) : fr.mirror.fB = fr.fW := by
  unfold fW fB
  rw [cW_mirror, tB_mirror]

theorem seals_eq_tW_add_tB (fr : C0Frame) : fr.cW + fr.cB = fr.tW + fr.tB := by
  cases fr with | mk wA wH bA bH _ _ =>
  unfold cW cB tW tB
  have hw : ∀ w : WingState, b2n w.isSealed = b2n w.isSealW + b2n w.isSealB := fun w => by
    cases w <;> rfl
  rw [hw wA, hw wH, hw bA, hw bH]
  generalize b2n wA.isSealW = a1; generalize b2n wA.isSealB = a2
  generalize b2n wH.isSealW = b1; generalize b2n wH.isSealB = b2
  generalize b2n bA.isSealW = c1; generalize b2n bA.isSealB = c2
  generalize b2n bH.isSealW = d1; generalize b2n bH.isSealB = d2
  calc
    (a1 + a2 + (b1 + b2)) + (c1 + c2 + (d1 + d2))
        = (a1 + b1 + (a2 + b2)) + (c1 + d1 + (c2 + d2)) := by
            rw [Nat.add_assoc a1 a2, Nat.add_left_comm a2 b1, ← Nat.add_assoc a1 b1,
                Nat.add_assoc c1 c2, Nat.add_left_comm c2 d1, ← Nat.add_assoc c1 d1]
    _   = (a1 + b1 + (c1 + d1)) + (a2 + b2 + (c2 + d2)) := by
            rw [Nat.add_assoc (a1 + b1), Nat.add_left_comm (a2 + b2) (c1 + d1), ← Nat.add_assoc]
    _   = (a1 + b1 + c1 + d1) + (a2 + b2 + c2 + d2) := by
            rw [Nat.add_assoc (a1 + b1) c1 d1, Nat.add_assoc (a2 + b2) c2 d2]

theorem fW_add_fB_of_valid (fr : C0Frame) (hv : fr.valid = true) :
    fr.fW + fr.fB + 2 * (fr.cW + fr.cB) = 4 := by
  have hvalid : fr.tW + fr.cB ≤ 2 ∧ fr.tB + fr.cW ≤ 2 := of_decide_true hv
  have h1 : fr.fW + fr.tW + fr.cB = 2 := by
    unfold fW
    have hle1 : fr.tW ≤ 2 - fr.cB := Nat.le_sub_of_add_le hvalid.1
    have hle2 : fr.cB ≤ 2 := Nat.le_trans (Nat.le_add_left _ _) hvalid.1
    rw [Nat.sub_add_cancel hle1, Nat.sub_add_cancel hle2]
  have h2 : fr.fB + fr.tB + fr.cW = 2 := by
    unfold fB
    have hle1 : fr.tB ≤ 2 - fr.cW := Nat.le_sub_of_add_le hvalid.2
    have hle2 : fr.cW ≤ 2 := Nat.le_trans (Nat.le_add_left _ _) hvalid.2
    rw [Nat.sub_add_cancel hle1, Nat.sub_add_cancel hle2]
  have hs := seals_eq_tW_add_tB fr
  calc
    fr.fW + fr.fB + 2 * (fr.cW + fr.cB)
        = fr.fW + fr.fB + ((fr.cW + fr.cB) + (fr.tW + fr.tB)) := by rw [Nat.two_mul, ← hs]
    _   = (fr.fW + fr.tW + fr.cB) + (fr.fB + fr.tB + fr.cW) := by
            generalize fr.fW = fw; generalize fr.fB = fb
            generalize fr.cW = cw; generalize fr.cB = cb
            generalize fr.tW = tw; generalize fr.tB = tb
            calc
              fw + fb + (cw + cb + (tw + tb))
                  = fw + (fb + (cw + (cb + (tw + tb)))) := by simp only [Nat.add_assoc]
              _   = fw + (tw + (cb + (fb + (tb + cw)))) := by
                      apply congrArg (fw + ·)
                      calc
                        fb + (cw + (cb + (tw + tb)))
                            = fb + (cw + (tw + (cb + tb))) := by rw [Nat.add_left_comm cb tw]
                        _   = fb + (tw + (cw + (cb + tb))) := by rw [Nat.add_left_comm cw tw]
                        _   = tw + (fb + (cw + (cb + tb))) := Nat.add_left_comm fb tw _
                        _   = tw + (fb + (cb + (cw + tb))) := by rw [Nat.add_left_comm cw cb]
                        _   = tw + (cb + (fb + (cw + tb))) := by rw [Nat.add_left_comm fb cb]
                        _   = tw + (cb + (fb + (tb + cw))) := by rw [Nat.add_comm cw tb]
              _   = (fw + tw + cb) + (fb + tb + cw) := by simp only [Nat.add_assoc]
    _   = 2 + 2 := by rw [h1, h2]
    _   = 4 := rfl

end C0Frame

def finiteTypeC0Frame : FiniteType C0Frame :=
  let FW := finiteTypeWingState
  let FW4 := finiteTypeProd (finiteTypeProd FW FW) (finiteTypeProd FW FW)
  let FQ2 := finiteTypeProd finiteTypeQKState finiteTypeQKState
  finiteTypeOfEquiv (finiteTypeProd FW4 FQ2)
    (fun ⟨⟨⟨wA, wH⟩, ⟨bA, bH⟩⟩, ⟨qkW, qkB⟩⟩ => ⟨wA, wH, bA, bH, qkW, qkB⟩)
    (fun fr => ⟨⟨⟨fr.wA, fr.wH⟩, ⟨fr.bA, fr.bH⟩⟩, ⟨fr.qkW, fr.qkB⟩⟩)
    (fun ⟨⟨⟨_, _⟩, ⟨_, _⟩⟩, ⟨_, _⟩⟩ => rfl)
    (fun ⟨_, _, _, _, _, _⟩ => rfl)

private def wingCountByP : Fin 4 → Nat
  | ⟨0, _⟩ => 2
  | ⟨1, _⟩ => 3
  | ⟨2, _⟩ => 1
  | ⟨3, _⟩ => 1

private theorem cardP_wingState_pType (p : Fin 4) :
    cardP finiteTypeWingState (fun w => w.pType = p) = wingCountByP p := by
  match p with
  | ⟨0, _⟩ => rfl
  | ⟨1, _⟩ => rfl
  | ⟨2, _⟩ => rfl
  | ⟨3, _⟩ => rfl

private theorem validWings_eq_validP (wA wH bA bH : WingState) :
    C0Frame.validWings wA wH bA bH =
      C0Stratum.validP wA.pType wH.pType bA.pType bH.pType := by
  have hS : ∀ w : WingState, w.isSealed = decide (w.pType.val ≥ 2) := fun w => by cases w <;> rfl
  have hW : ∀ w : WingState, w.isSealW = (w.pType.val == 2) := fun w => by cases w <;> rfl
  have hB : ∀ w : WingState, w.isSealB = (w.pType.val == 3) := fun w => by cases w <;> rfl
  unfold C0Frame.validWings C0Stratum.validP
  rw [hS wA, hS wH, hS bA, hS bH, hW wA, hW wH, hW bA, hW bH, hB wA, hB wH, hB bA, hB bH]

/-- **Exact `16,875`-Frame Census (`c0Frame_valid_count`):**
    `C_0^{W1}` contains exactly **`16,875`** valid non-knight frames (`1,875 × 9 = 16,875`,
    matching `V6` verbatim, proved algebraically via the 256-stratum fiber decomposition with zero
    slow 21,609-element kernel expansion!). -/
theorem c0Frame_valid_count :
    cardP finiteTypeC0Frame (fun fr => fr.valid = true) = 16875 := by
  let FW := finiteTypeWingState
  let FW4 := finiteTypeProd (finiteTypeProd FW FW) (finiteTypeProd FW FW)
  let FQ2 := finiteTypeProd finiteTypeQKState finiteTypeQKState
  unfold finiteTypeC0Frame
  rw [cardP_ofEquiv]
  have hSplit :
      cardP (finiteTypeProd FW4 FQ2)
        (fun x => C0Frame.valid ⟨x.1.1.1, x.1.1.2, x.1.2.1, x.1.2.2, x.2.1, x.2.2⟩ = true) =
      cardP (finiteTypeProd FW4 FQ2)
        (fun x => C0Frame.validWings x.1.1.1 x.1.1.2 x.1.2.1 x.1.2.2 = true ∧ True) :=
    cardP_congr_iff _ (fun _ => ⟨fun h => ⟨h, trivial⟩, fun h => h.1⟩)
  rw [hSplit, cardP_prod FW4 FQ2 (fun x => C0Frame.validWings x.1.1 x.1.2 x.2.1 x.2.2 = true) (fun _ => True)]
  have hQ9 : cardP FQ2 (fun _ => True) = 9 := rfl
  -- Partition `FW4` by the `4^4 = 256` stratum tuples `(p0, p1, p2, p3)`!
  let F4 := finiteTypeFin 4
  let FP := finiteTypeProd (finiteTypeProd F4 F4) (finiteTypeProd F4 F4)
  let keyOf : ((WingState × WingState) × (WingState × WingState)) →
              ((Fin 4 × Fin 4) × (Fin 4 × Fin 4)) :=
    fun x => ((x.1.1.pType, x.1.2.pType), (x.2.1.pType, x.2.2.pType))
  have hPart := cardP_disjoint_union_list FW4 FP.elems
    (fun x => C0Frame.validWings x.1.1 x.1.2 x.2.1 x.2.2 = true)
    (fun p x => C0Stratum.validP p.1.1 p.1.2 p.2.1 p.2.2 = true ∧ keyOf x = p)
    FP.nodup
    (fun i _ j _ hij x ⟨⟨_, hki⟩, ⟨_, hkj⟩⟩ => hij (hki.symm.trans hkj))
    (fun x => by
      constructor
      · intro hv
        refine ⟨keyOf x, FP.complete (keyOf x), ?_, rfl⟩
        rw [← validWings_eq_validP]
        exact hv
      · rintro ⟨p, _, hv, hkp⟩
        rw [validWings_eq_validP]
        have h1 : x.1.1.pType = p.1.1 := congrArg (fun z => z.1.1) hkp
        have h2 : x.1.2.pType = p.1.2 := congrArg (fun z => z.1.2) hkp
        have h3 : x.2.1.pType = p.2.1 := congrArg (fun z => z.2.1) hkp
        have h4 : x.2.2.pType = p.2.2 := congrArg (fun z => z.2.2) hkp
        rw [h1, h2, h3, h4]
        exact hv)
  have hFiber : ∀ p : (Fin 4 × Fin 4) × (Fin 4 × Fin 4),
      cardP FW4 (fun x => C0Stratum.validP p.1.1 p.1.2 p.2.1 p.2.2 = true ∧ keyOf x = p) =
      if C0Stratum.validP p.1.1 p.1.2 p.2.1 p.2.2 = true then
        (wingCountByP p.1.1 * wingCountByP p.1.2) * (wingCountByP p.2.1 * wingCountByP p.2.2)
      else 0 := by
    intro p
    by_cases hv : C0Stratum.validP p.1.1 p.1.2 p.2.1 p.2.2 = true
    · rw [ite_pos hv]
      have hEq :
          cardP FW4 (fun x => C0Stratum.validP p.1.1 p.1.2 p.2.1 p.2.2 = true ∧ keyOf x = p) =
          cardP FW4 (fun x => (x.1.1.pType = p.1.1 ∧ x.1.2.pType = p.1.2) ∧
                              (x.2.1.pType = p.2.1 ∧ x.2.2.pType = p.2.2)) := by
        apply cardP_congr_iff FW4
        intro ⟨⟨wA, wH⟩, ⟨bA, bH⟩⟩
        constructor
        · rintro ⟨_, hk⟩
          exact ⟨⟨congrArg (fun z => z.1.1) hk, congrArg (fun z => z.1.2) hk⟩,
                 ⟨congrArg (fun z => z.2.1) hk, congrArg (fun z => z.2.2) hk⟩⟩
        · rintro ⟨⟨h1, h2⟩, ⟨h3, h4⟩⟩
          exact ⟨hv, Prod.ext (Prod.ext h1 h2) (Prod.ext h3 h4)⟩
      rw [hEq]
      dsimp only [FW4, FW]
      rw [cardP_prod (finiteTypeProd finiteTypeWingState finiteTypeWingState)
            (finiteTypeProd finiteTypeWingState finiteTypeWingState)
            (fun y => y.1.pType = p.1.1 ∧ y.2.pType = p.1.2)
            (fun y => y.1.pType = p.2.1 ∧ y.2.pType = p.2.2),
          cardP_prod finiteTypeWingState finiteTypeWingState
            (fun w => w.pType = p.1.1) (fun w => w.pType = p.1.2),
          cardP_prod finiteTypeWingState finiteTypeWingState
            (fun w => w.pType = p.2.1) (fun w => w.pType = p.2.2),
          cardP_wingState_pType, cardP_wingState_pType, cardP_wingState_pType, cardP_wingState_pType]
    · rw [ite_neg hv]
      exact cardP_eq_zero_of_forall_not FW4 _ (fun _ ⟨h, _⟩ => hv h)
  have hMapEq :
      (FP.elems.map (fun p => cardP FW4 (fun x => C0Stratum.validP p.1.1 p.1.2 p.2.1 p.2.2 = true ∧ keyOf x = p))).sum =
      (FP.elems.map (fun p =>
        if C0Stratum.validP p.1.1 p.1.2 p.2.1 p.2.2 = true then
          (wingCountByP p.1.1 * wingCountByP p.1.2) * (wingCountByP p.2.1 * wingCountByP p.2.2)
        else 0)).sum := by
    have hcongr : ∀ (l : List ((Fin 4 × Fin 4) × (Fin 4 × Fin 4))),
        l.map (fun p => cardP FW4 (fun x => C0Stratum.validP p.1.1 p.1.2 p.2.1 p.2.2 = true ∧ keyOf x = p)) =
        l.map (fun p =>
          if C0Stratum.validP p.1.1 p.1.2 p.2.1 p.2.2 = true then
            (wingCountByP p.1.1 * wingCountByP p.1.2) * (wingCountByP p.2.1 * wingCountByP p.2.2)
          else 0) := by
      intro l
      induction l with
      | nil => rfl
      | cons p t ih => exact congrArg2 List.cons (hFiber p) ih
    rw [hcongr]
  have hSum1875 :
      (FP.elems.map (fun p =>
        if C0Stratum.validP p.1.1 p.1.2 p.2.1 p.2.2 = true then
          (wingCountByP p.1.1 * wingCountByP p.1.2) * (wingCountByP p.2.1 * wingCountByP p.2.2)
        else 0)).sum = 1875 := by
    dsimp only [FP]
    rw [sum_map_prod4 F4]
    have hF4 : F4.elems = [⟨0, by decide⟩, ⟨1, by decide⟩, ⟨2, by decide⟩, ⟨3, by decide⟩] := rfl
    have hSum4 : ∀ g : Fin 4 → Nat,
        (F4.elems.map g).sum =
          g ⟨0, by decide⟩ + (g ⟨1, by decide⟩ + (g ⟨2, by decide⟩ + (g ⟨3, by decide⟩ + 0))) := by
      intro g; rw [hF4]; rfl
    let cell : Fin 4 → Fin 4 → Nat := fun p0 p1 =>
      (F4.elems.map (fun p2 =>
        (F4.elems.map (fun p3 =>
          if C0Stratum.validP p0 p1 p2 p3 = true then
            (wingCountByP p0 * wingCountByP p1) * (wingCountByP p2 * wingCountByP p3)
          else 0)).sum)).sum
    have hcell : ∀ p0 p1, cell p0 p1 =
        (let f2 := fun p2 =>
          (let f3 := fun p3 =>
            if C0Stratum.validP p0 p1 p2 p3 = true then
              (wingCountByP p0 * wingCountByP p1) * (wingCountByP p2 * wingCountByP p3)
            else 0
           f3 ⟨0, by decide⟩ + (f3 ⟨1, by decide⟩ + (f3 ⟨2, by decide⟩ + (f3 ⟨3, by decide⟩ + 0))))
         f2 ⟨0, by decide⟩ + (f2 ⟨1, by decide⟩ + (f2 ⟨2, by decide⟩ + (f2 ⟨3, by decide⟩ + 0)))) := by
      intro p0 p1; dsimp only [cell]; rw [hSum4]; simp only [hSum4]
    have hrow : ∀ p0 : Fin 4,
        (F4.elems.map (fun p1 => cell p0 p1)).sum =
          cell p0 ⟨0, by decide⟩ + (cell p0 ⟨1, by decide⟩ + (cell p0 ⟨2, by decide⟩ + (cell p0 ⟨3, by decide⟩ + 0))) :=
      fun p0 => hSum4 (fun p1 => cell p0 p1)
    rw [hSum4]
    change (F4.elems.map (fun p1 => cell ⟨0, by decide⟩ p1)).sum +
           ((F4.elems.map (fun p1 => cell ⟨1, by decide⟩ p1)).sum +
           ((F4.elems.map (fun p1 => cell ⟨2, by decide⟩ p1)).sum +
           ((F4.elems.map (fun p1 => cell ⟨3, by decide⟩ p1)).sum + 0))) = 1875
    rw [hrow, hrow, hrow, hrow]
    simp only [hcell]
    decide
  rw [hPart, hMapEq, hSum1875, hQ9]

/-! #### Concrete 64-Square Geometry on `Checkmate.Chess.Sq` -/

/-- Exact 0..63 square index (`rank * 8 + file`, matching `V6`). -/
def sqIdx (s : Sq) : Nat := s.rank.toNat * 8 + s.file.toNat

private theorem mul8_add_inj : ∀ {r₁ r₂ f₁ f₂ : Nat}, f₁ < 8 → f₂ < 8 →
    r₁ * 8 + f₁ = r₂ * 8 + f₂ → r₁ = r₂ ∧ f₁ = f₂
  | 0, 0, _, _, _, _, h => by
    rw [Nat.zero_mul, Nat.zero_add, Nat.zero_add] at h
    exact ⟨rfl, h⟩
  | 0, r₂ + 1, f₁, f₂, hf1, _, h => by
    rw [Nat.zero_mul, Nat.zero_add, Nat.succ_mul] at h
    have hge : 8 ≤ r₂ * 8 + 8 + f₂ :=
      Nat.le_trans (Nat.le_add_left 8 (r₂ * 8)) (Nat.le_add_right _ f₂)
    rw [← h] at hge
    exact absurd hge (Nat.not_le_of_gt hf1)
  | r₁ + 1, 0, f₁, f₂, _, hf2, h => by
    rw [Nat.zero_mul, Nat.zero_add, Nat.succ_mul] at h
    have hge : 8 ≤ r₁ * 8 + 8 + f₁ :=
      Nat.le_trans (Nat.le_add_left 8 (r₁ * 8)) (Nat.le_add_right _ f₁)
    rw [h] at hge
    exact absurd hge (Nat.not_le_of_gt hf2)
  | r₁ + 1, r₂ + 1, f₁, f₂, hf1, hf2, h => by
    rw [Nat.succ_mul, Nat.succ_mul, Nat.add_right_comm (r₁ * 8) 8 f₁, Nat.add_right_comm (r₂ * 8) 8 f₂] at h
    have ⟨hr, hf⟩ := mul8_add_inj hf1 hf2 (Nat.add_right_cancel h)
    exact ⟨congrArg Nat.succ hr, hf⟩

theorem sqIdx_inj {s₁ s₂ : Sq} (h : sqIdx s₁ = sqIdx s₂) : s₁ = s₂ := by
  cases s₁ with | mk f1 rk1 =>
  cases s₂ with | mk f2 rk2 =>
  unfold sqIdx at h; dsimp only at h
  have ⟨hr, hf⟩ := mul8_add_inj f1.toNat_lt f2.toNat_lt h
  rw [File.toNat_inj hf, Rank.toNat_inj hr]

/-- Square color (`a1 = false` Dark, `b1 = true` Light). -/
def sqColor (s : Sq) : Bool := ((s.file.toNat + s.rank.toNat) % 2) == 1

theorem sqColor_flipRank (s : Sq) : sqColor s.flipRank = !sqColor s := by
  cases s with | mk f r =>
  cases f <;> cases r <;> rfl

theorem flipRank_ne_self (s : Sq) : s.flipRank ≠ s := by
  cases s with | mk f r =>
  intro hEq
  have hr : r.flip = r := congrArg Sq.rank hEq
  cases r <;> cases hr

/-- Mirror-invariant pair key for `{s, s.flipRank}` (`min (sqIdx s) (sqIdx s.flipRank)`). -/
def pairKey (s : Sq) : Nat :=
  let a := sqIdx s
  let b := sqIdx s.flipRank
  if a ≤ b then a else b

theorem pairKey_flipRank (s : Sq) : pairKey s.flipRank = pairKey s := by
  cases s with | mk f r =>
  cases f <;> cases r <;> rfl

theorem pairKey_eq_iff (s₁ s₂ : Sq) :
    pairKey s₁ = pairKey s₂ ↔ s₁ = s₂ ∨ s₁ = s₂.flipRank := by
  unfold pairKey
  by_cases h1 : sqIdx s₁ ≤ sqIdx s₁.flipRank <;> by_cases h2 : sqIdx s₂ ≤ sqIdx s₂.flipRank
  · rw [ite_pos h1, ite_pos h2]
    constructor
    · intro hEq; exact Or.inl (sqIdx_inj hEq)
    · intro h
      cases h with
      | inl he => subst he; rfl
      | inr hf =>
        subst hf
        rw [Sq.flipRank_invol] at h1
        exact Nat.le_antisymm h1 h2
  · rw [ite_pos h1, ite_neg h2]
    constructor
    · intro hEq; exact Or.inr (sqIdx_inj hEq)
    · intro h
      cases h with
      | inl he => subst he; exact absurd h1 h2
      | inr hf => subst hf; rfl
  · rw [ite_neg h1, ite_pos h2]
    constructor
    · intro hEq
      have h3 := sqIdx_inj hEq
      have h4 := congrArg Sq.flipRank h3
      rw [Sq.flipRank_invol] at h4
      exact Or.inr h4
    · intro h
      cases h with
      | inl he => subst he; exact absurd h2 h1
      | inr hf => subst hf; rw [Sq.flipRank_invol]
  · rw [ite_neg h1, ite_neg h2]
    constructor
    · intro hEq; exact Or.inl (Sq.flipRank_inj (sqIdx_inj hEq))
    · intro h
      cases h with
      | inl he => subst he; rfl
      | inr hf =>
        subst hf
        rw [Sq.flipRank_invol] at h1
        have hlt1 : sqIdx s₂ < sqIdx s₂.flipRank := Nat.lt_of_not_le h1
        have hlt2 : sqIdx s₂.flipRank < sqIdx s₂ := Nat.lt_of_not_le h2
        exact absurd (Nat.lt_trans hlt1 hlt2) (Nat.lt_irrefl _)

-- Named concrete squares used across `C_0^{W1}`
abbrev sqA1 : Sq := ⟨.fa, .r1⟩
abbrev sqB1 : Sq := ⟨.fb, .r1⟩
abbrev sqC1 : Sq := ⟨.fc, .r1⟩
abbrev sqD1 : Sq := ⟨.fd, .r1⟩
abbrev sqE1 : Sq := ⟨.fe, .r1⟩
abbrev sqF1 : Sq := ⟨.ff, .r1⟩
abbrev sqG1 : Sq := ⟨.fg, .r1⟩
abbrev sqH1 : Sq := ⟨.fh, .r1⟩
abbrev sqA2 : Sq := ⟨.fa, .r2⟩
abbrev sqH2 : Sq := ⟨.fh, .r2⟩
abbrev sqA3 : Sq := ⟨.fa, .r3⟩
abbrev sqB3 : Sq := ⟨.fb, .r3⟩
abbrev sqC3 : Sq := ⟨.fc, .r3⟩
abbrev sqD3 : Sq := ⟨.fd, .r3⟩
abbrev sqE3 : Sq := ⟨.fe, .r3⟩
abbrev sqF3 : Sq := ⟨.ff, .r3⟩
abbrev sqG3 : Sq := ⟨.fg, .r3⟩
abbrev sqH3 : Sq := ⟨.fh, .r3⟩
abbrev sqA6 : Sq := ⟨.fa, .r6⟩
abbrev sqB6 : Sq := ⟨.fb, .r6⟩
abbrev sqC6 : Sq := ⟨.fc, .r6⟩
abbrev sqD6 : Sq := ⟨.fd, .r6⟩
abbrev sqE6 : Sq := ⟨.fe, .r6⟩
abbrev sqF6 : Sq := ⟨.ff, .r6⟩
abbrev sqG6 : Sq := ⟨.fg, .r6⟩
abbrev sqH6 : Sq := ⟨.fh, .r6⟩
abbrev sqA7 : Sq := ⟨.fa, .r7⟩
abbrev sqH7 : Sq := ⟨.fh, .r7⟩
abbrev sqA8 : Sq := ⟨.fa, .r8⟩
abbrev sqB8 : Sq := ⟨.fb, .r8⟩
abbrev sqC8 : Sq := ⟨.fc, .r8⟩
abbrev sqD8 : Sq := ⟨.fd, .r8⟩
abbrev sqE8 : Sq := ⟨.fe, .r8⟩
abbrev sqF8 : Sq := ⟨.ff, .r8⟩
abbrev sqG8 : Sq := ⟨.fg, .r8⟩
abbrev sqH8 : Sq := ⟨.fh, .r8⟩

/-- The 16 permanently frozen squares in `C_0^{W1}`: 12 interior pawns (`b2..g2, b7..g7`) + 4 bishops. -/
def isAlwaysFixedSq (s : Sq) : Bool :=
  match s.rank with
  | .r2 | .r7 =>
    match s.file with
    | .fa | .fh => false
    | .fb | .fc | .fd | .fe | .ff | .fg => true
  | .r1 | .r8 =>
    match s.file with
    | .fc | .ff => true
    | .fa | .fb | .fd | .fe | .fg | .fh => false
  | .r3 | .r4 | .r5 | .r6 => false

theorem isAlwaysFixedSq_flipRank (s : Sq) : isAlwaysFixedSq s.flipRank = isAlwaysFixedSq s := by
  cases s with | mk f r => cases f <;> cases r <;> rfl

/-- Squares occupied by a single corner wing given its 5 geometry squares `(corner, adj, pHome, pPush, pSeal)`. -/
def wingOcc (corner adj pHome pPush pSeal : Sq) (w : WingState) (s : Sq) : Bool :=
  match w with
  | .homeCorner => (s == corner) || (s == pHome)
  | .homeAdj    => (s == adj)    || (s == pHome)
  | .pushCorner => (s == corner) || (s == pPush)
  | .pushAdj    => (s == adj)    || (s == pPush)
  | .pushHome   => (s == pHome)  || (s == pPush)
  | .sealW | .sealB => (s == corner) || (s == adj) || (s == pSeal)

def qkOcc (dSq eSq : Sq) (qk : QKState) (s : Sq) : Bool :=
  match qk with
  | .qAlive  => (s == dSq) || (s == eSq)
  | .qDeadKe => (s == eSq)
  | .qDeadKd => (s == dSq)

/-- Exact non-free-knight board occupancy of a `C0Frame` on all 64 squares. -/
def frameOcc (fr : C0Frame) (s : Sq) : Bool :=
  isAlwaysFixedSq s ||
  qkOcc sqD1 sqE1 fr.qkW s ||
  qkOcc sqD8 sqE8 fr.qkB s ||
  wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA s ||
  wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH s ||
  wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA s ||
  wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH s

private theorem beq_flipRank (a b : Sq) : (a.flipRank == b.flipRank) = (a == b) := by
  by_cases h : a = b
  · subst h; simp
  · have hne : a.flipRank ≠ b.flipRank := fun hf => h (Sq.flipRank_inj hf)
    rw [beq_eq_false_iff_ne.mpr h, beq_eq_false_iff_ne.mpr hne]

private theorem wingOcc_flipRank (c a ph pp ps : Sq) (w : WingState) (s : Sq) :
    wingOcc c.flipRank a.flipRank ph.flipRank pp.flipRank ps.flipRank w.mirror s.flipRank =
      wingOcc c a ph pp ps w s := by
  cases w <;> simp only [WingState.mirror, wingOcc, beq_flipRank]

private theorem qkOcc_flipRank (d e : Sq) (qk : QKState) (s : Sq) :
    qkOcc d.flipRank e.flipRank qk s.flipRank = qkOcc d e qk s := by
  cases qk <;> simp only [qkOcc, beq_flipRank]

theorem frameOcc_mirror (fr : C0Frame) (s : Sq) :
    frameOcc fr.mirror s.flipRank = frameOcc fr s := by
  unfold frameOcc C0Frame.mirror
  rw [isAlwaysFixedSq_flipRank]
  have hqW : qkOcc sqD1 sqE1 fr.qkB s.flipRank = qkOcc sqD8 sqE8 fr.qkB s := by
    have h := qkOcc_flipRank sqD8 sqE8 fr.qkB s
    exact h
  have hqB : qkOcc sqD8 sqE8 fr.qkW s.flipRank = qkOcc sqD1 sqE1 fr.qkW s := by
    have h := qkOcc_flipRank sqD1 sqE1 fr.qkW s
    exact h
  have hwA : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.bA.mirror s.flipRank =
             wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA s :=
    wingOcc_flipRank sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA s
  have hwH : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.bH.mirror s.flipRank =
             wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH s :=
    wingOcc_flipRank sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH s
  have hbA : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.wA.mirror s.flipRank =
             wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA s :=
    wingOcc_flipRank sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA s
  have hbH : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.wH.mirror s.flipRank =
             wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH s :=
    wingOcc_flipRank sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH s
  rw [hqW, hqB, hwA, hwH, hbA, hbH]
  cases isAlwaysFixedSq s <;>
  cases qkOcc sqD1 sqE1 fr.qkW s <;> cases qkOcc sqD8 sqE8 fr.qkB s <;>
  cases wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA s <;> cases wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH s <;>
  cases wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA s <;> cases wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH s <;> rfl

/-- The two checking squares attacking White's king (`{d3, f3}` if `Ke1`, `{c3, e3}` if `Kd1`). -/
def wkCheckSqs (fr : C0Frame) : Sq × Sq :=
  if fr.qkW.kingOnD then (sqC3, sqE3) else (sqD3, sqF3)

/-- The two checking squares attacking Black's king (`{d6, f6}` if `Ke8`, `{c6, e6}` if `Kd8`). -/
def bkCheckSqs (fr : C0Frame) : Sq × Sq :=
  if fr.qkB.kingOnD then (sqC6, sqE6) else (sqD6, sqF6)

def isWkChk (fr : C0Frame) (s : Sq) : Bool :=
  (s == (wkCheckSqs fr).1) || (s == (wkCheckSqs fr).2)

def isBkChk (fr : C0Frame) (s : Sq) : Bool :=
  (s == (bkCheckSqs fr).1) || (s == (bkCheckSqs fr).2)

theorem isWkChk_mirror (fr : C0Frame) (s : Sq) :
    isWkChk fr.mirror s.flipRank = isBkChk fr s := by
  unfold isWkChk isBkChk wkCheckSqs bkCheckSqs C0Frame.mirror
  cases fr.qkB with
  | qAlive =>
    change (s.flipRank == sqD6.flipRank || s.flipRank == sqF6.flipRank) = (s == sqD6 || s == sqF6)
    rw [beq_flipRank, beq_flipRank]
  | qDeadKe =>
    change (s.flipRank == sqD6.flipRank || s.flipRank == sqF6.flipRank) = (s == sqD6 || s == sqF6)
    rw [beq_flipRank, beq_flipRank]
  | qDeadKd =>
    change (s.flipRank == sqC6.flipRank || s.flipRank == sqE6.flipRank) = (s == sqC6 || s == sqE6)
    rw [beq_flipRank, beq_flipRank]

theorem isBkChk_mirror (fr : C0Frame) (s : Sq) :
    isBkChk fr.mirror s.flipRank = isWkChk fr s := by
  have h := isWkChk_mirror fr.mirror s.flipRank
  rw [C0Frame.mirror_invol, Sq.flipRank_invol] at h
  exact h.symm

/-- Exact base frame move parities `m_W^base`, `m_B^base` (`V6` Thm V6-1 lines 79-80).
    Note square colors of corners: `c(a1)=0, c(h1)=1, c(a8)=1, c(h8)=0`. -/
def baseMW (fr : C0Frame) : Bool :=
  xor fr.wA.parity
    (xor fr.wH.parity
      (xor fr.qkW.parity
        (xor fr.wH.isSealW
          (xor fr.bA.isSealW
            (xor fr.bH.isSealed true)))))

def baseMB (fr : C0Frame) : Bool :=
  xor fr.bA.parity
    (xor fr.bH.parity
      (xor fr.qkB.parity
        (xor fr.wH.isSealB
          (xor fr.bA.isSealB
            (xor fr.wA.isSealed true)))))

/-- Exact parity-mirror identity on frames (`baseMW fr.mirror = xor (baseMB fr) (fr.fB % 2 == 1)`). -/
theorem baseMW_mirror (fr : C0Frame) (hv : fr.valid = true) :
    baseMW fr.mirror = xor (baseMB fr) (fr.fB % 2 == 1) := by
  cases fr with | mk wA wH bA bH qkW qkB =>
  have hValid : C0Frame.validWings wA wH bA bH = true := hv
  have hRel : xor (xor wA.isSealB (xor wH.isSealB (xor bA.isSealB bH.isSealB)))
                  (xor wA.isSealed wH.isSealed) =
              (((2 - (b2n wA.isSealed + b2n wH.isSealed)) -
                (b2n wA.isSealB + b2n wH.isSealB + b2n bA.isSealB + b2n bH.isSealB)) % 2 == 1) := by
    have htB : b2n wA.isSealB + b2n wH.isSealB + b2n bA.isSealB + b2n bH.isSealB +
               (b2n wA.isSealed + b2n wH.isSealed) ≤ 2 := (of_decide_true hValid).2
    revert htB
    cases wA <;> cases wH <;> cases bA <;> cases bH <;> intro htB <;>
      first | rfl | exact nomatch htB
  unfold baseMW baseMB C0Frame.mirror C0Frame.fB C0Frame.cW C0Frame.tB
  simp only [WingState.parity_mirror]
  have h1 : bA.mirror.isSealW = bA.isSealB := by cases bA <;> rfl
  have h2 : bH.mirror.isSealW = bH.isSealB := by cases bH <;> rfl
  have h3 : wA.mirror.isSealW = wA.isSealB := by cases wA <;> rfl
  have h4 : wH.mirror.isSealW = wH.isSealB := by cases wH <;> rfl
  have h5 : wH.mirror.isSealed = wH.isSealed := by cases wH <;> rfl
  rw [h2, h3, h5, ← hRel]
  cases bA.parity <;> cases bH.parity <;> cases qkB.parity <;>
  cases wA.isSealB <;> cases wH.isSealB <;> cases bA.isSealB <;> cases bH.isSealB <;>
  cases wA.isSealed <;> cases wH.isSealed <;> rfl

theorem baseMB_mirror (fr : C0Frame) (hv : fr.valid = true) :
    baseMB fr.mirror = xor (baseMW fr) (fr.fW % 2 == 1) := by
  have h := baseMW_mirror fr.mirror (by rw [C0Frame.valid_mirror]; exact hv)
  rw [C0Frame.mirror_invol, C0Frame.fB_mirror] at h
  cases h1 : baseMB fr.mirror <;> cases h2 : baseMW fr <;> cases h3 : (fr.fW % 2 == 1) <;>
    rw [h1, h2, h3] at h <;> first | rfl | cases h

/-! #### Exact Canonical Unordered Free-Knight Sets (`0, 1, or 2` Distinct Squares) -/

/-- Canonical unordered set of `0, 1, or 2` distinct squares on the 64-square board. -/
inductive KnightSet where
  | zero
  | one (s : Sq)
  | two (s₁ s₂ : Sq) (h : sqIdx s₁ < sqIdx s₂)
  deriving DecidableEq

namespace KnightSet

def card : KnightSet → Nat
  | .zero => 0
  | .one _ => 1
  | .two _ _ _ => 2

def mem (q : Sq) : KnightSet → Bool
  | .zero => false
  | .one s => q == s
  | .two s₁ s₂ _ => (q == s₁) || (q == s₂)

def colorParity : KnightSet → Bool
  | .zero => false
  | .one s => sqColor s
  | .two s₁ s₂ _ => xor (sqColor s₁) (sqColor s₂)

/-- Construct an unordered pair `{a, b}` given `a ≠ b`. -/
def mkTwo (a b : Sq) (hne : a ≠ b) : KnightSet :=
  if hlt : sqIdx a < sqIdx b then
    .two a b hlt
  else
    .two b a (by
      have hneIdx : sqIdx a ≠ sqIdx b := fun h => hne (sqIdx_inj h)
      have hge : sqIdx b ≤ sqIdx a := Nat.le_of_not_lt hlt
      exact Nat.lt_of_le_of_ne hge (fun h => hneIdx h.symm))

theorem mkTwo_comm (a b : Sq) (hne : a ≠ b) : mkTwo a b hne = mkTwo b a hne.symm := by
  unfold mkTwo
  by_cases h1 : sqIdx a < sqIdx b
  · have h2 : ¬ sqIdx b < sqIdx a := Nat.not_lt_of_ge (Nat.le_of_lt h1)
    rw [dite_pos h1, dite_neg h2]
  · have hneIdx : sqIdx a ≠ sqIdx b := fun h => hne (sqIdx_inj h)
    have h2 : sqIdx b < sqIdx a := Nat.lt_of_le_of_ne (Nat.le_of_not_lt h1) (fun h => hneIdx h.symm)
    rw [dite_neg h1, dite_pos h2]

theorem mem_mkTwo (q a b : Sq) (hne : a ≠ b) :
    (mkTwo a b hne).mem q = ((q == a) || (q == b)) := by
  unfold mkTwo
  split
  · rfl
  · change ((q == b) || (q == a)) = ((q == a) || (q == b))
    cases (q == a) <;> cases (q == b) <;> rfl

theorem card_mkTwo (a b : Sq) (hne : a ≠ b) : (mkTwo a b hne).card = 2 := by
  unfold mkTwo; split <;> rfl

theorem colorParity_mkTwo (a b : Sq) (hne : a ≠ b) :
    (mkTwo a b hne).colorParity = xor (sqColor a) (sqColor b) := by
  unfold mkTwo
  split
  · rfl
  · change xor (sqColor b) (sqColor a) = xor (sqColor a) (sqColor b)
    cases sqColor a <;> cases sqColor b <;> rfl

theorem ext_two {a b c d : Sq} {hab : a ≠ b} {hcd : c ≠ d}
    (h : (a = c ∧ b = d) ∨ (a = d ∧ b = c)) :
    mkTwo a b hab = mkTwo c d hcd := by
  cases h with
  | inl h1 => rcases h1 with ⟨rfl, rfl⟩; rfl
  | inr h2 => rcases h2 with ⟨rfl, rfl⟩; exact mkTwo_comm a b hab

theorem two_eq_mkTwo (a b : Sq) (hlt : sqIdx a < sqIdx b) :
    KnightSet.two a b hlt = mkTwo a b (fun hEq => Nat.lt_irrefl _ (hEq ▸ hlt)) := by
  unfold mkTwo
  rw [dite_pos hlt]

/-- Vertical rank-reflection involution on `KnightSet`. -/
def flipRank : KnightSet → KnightSet
  | .zero => .zero
  | .one s => .one s.flipRank
  | .two s₁ s₂ h =>
    mkTwo s₁.flipRank s₂.flipRank (fun hEq => Nat.lt_irrefl _ ((Sq.flipRank_inj hEq) ▸ h))

theorem flipRank_mkTwo (a b : Sq) (hne : a ≠ b) :
    (mkTwo a b hne).flipRank = mkTwo a.flipRank b.flipRank (fun hEq => hne (Sq.flipRank_inj hEq)) := by
  unfold mkTwo
  split
  · rfl
  · exact mkTwo_comm b.flipRank a.flipRank (fun hEq => hne (Sq.flipRank_inj hEq).symm)

@[simp] theorem flipRank_invol (ks : KnightSet) : ks.flipRank.flipRank = ks := by
  cases ks with
  | zero => rfl
  | one s => simp [flipRank]
  | two s₁ s₂ h =>
    have hne : s₁.flipRank ≠ s₂.flipRank := fun hEq => Nat.lt_irrefl _ ((Sq.flipRank_inj hEq) ▸ h)
    change (mkTwo s₁.flipRank s₂.flipRank hne).flipRank = two s₁ s₂ h
    rw [flipRank_mkTwo]
    simp only [Sq.flipRank_invol]
    exact (two_eq_mkTwo s₁ s₂ h).symm

@[simp] theorem card_flipRank (ks : KnightSet) : ks.flipRank.card = ks.card := by
  cases ks with
  | zero => rfl
  | one _ => rfl
  | two s₁ s₂ h =>
    dsimp only [flipRank]
    exact card_mkTwo s₁.flipRank s₂.flipRank (fun hEq => Nat.lt_irrefl _ ((Sq.flipRank_inj hEq) ▸ h))

theorem mem_flipRank (ks : KnightSet) (q : Sq) :
    ks.flipRank.mem q.flipRank = ks.mem q := by
  cases ks with
  | zero => rfl
  | one s => exact beq_flipRank q s
  | two s₁ s₂ h =>
    dsimp only [flipRank]
    rw [mem_mkTwo, beq_flipRank, beq_flipRank]
    rfl

theorem colorParity_flipRank (ks : KnightSet) :
    ks.flipRank.colorParity = xor ks.colorParity (ks.card % 2 == 1) := by
  cases ks with
  | zero => rfl
  | one s =>
    dsimp only [flipRank, colorParity, card]
    rw [sqColor_flipRank]
    cases sqColor s <;> rfl
  | two s₁ s₂ h =>
    have hne : s₁.flipRank ≠ s₂.flipRank := fun hEq => Nat.lt_irrefl _ ((Sq.flipRank_inj hEq) ▸ h)
    dsimp only [flipRank, colorParity, card]
    change (mkTwo s₁.flipRank s₂.flipRank hne).colorParity = xor (xor (sqColor s₁) (sqColor s₂)) false
    rw [colorParity_mkTwo, sqColor_flipRank, sqColor_flipRank]
    cases sqColor s₁ <;> cases sqColor s₂ <;> rfl

/-- Constructive symbolic `FiniteType KnightSet` (`1 + 64 + 2016 = 2,081` elements). -/
private def pairsList : List (Sq × Sq) :=
  (finiteTypeProd finiteTypeSq finiteTypeSq).elems.filter (fun p => decide (sqIdx p.1 < sqIdx p.2))

private def toTwoList : List (Sq × Sq) → List KnightSet
  | [] => []
  | (a, b) :: t =>
    if h : sqIdx a < sqIdx b then
      .two a b h :: toTwoList t
    else
      toTwoList t

private theorem mem_toTwoList_iff {a b : Sq} {hlt : sqIdx a < sqIdx b} :
    ∀ {l : List (Sq × Sq)}, KnightSet.two a b hlt ∈ toTwoList l ↔ (a, b) ∈ l
  | [] => ⟨(fun h => by cases h), (fun h => by cases h)⟩
  | (x, y) :: t => by
    unfold toTwoList
    by_cases hxy : sqIdx x < sqIdx y
    · rw [dite_pos hxy]
      constructor
      · intro h
        cases h with
        | head => exact List.Mem.head t
        | tail _ ht => exact List.Mem.tail _ (mem_toTwoList_iff.mp ht)
      · intro h
        cases h with
        | head => exact List.Mem.head _
        | tail _ ht => exact List.Mem.tail _ (mem_toTwoList_iff.mpr ht)
    · rw [dite_neg hxy]
      constructor
      · intro ht; exact List.Mem.tail _ (mem_toTwoList_iff.mp ht)
      · intro h
        cases h with
        | head => exact absurd hlt hxy
        | tail _ ht => exact mem_toTwoList_iff.mpr ht

private theorem toTwoList_only_two {ks : KnightSet} :
    ∀ {l : List (Sq × Sq)}, ks ∈ toTwoList l → ∃ a b h, ks = KnightSet.two a b h
  | [], h => nomatch h
  | (x, y) :: t, h => by
    unfold toTwoList at h
    by_cases hxy : sqIdx x < sqIdx y
    · rw [dite_pos hxy] at h
      cases h with
      | head => exact ⟨x, y, hxy, rfl⟩
      | tail _ ht => exact toTwoList_only_two ht
    · rw [dite_neg hxy] at h
      exact toTwoList_only_two h

private theorem nodup_toTwoList : ∀ {l : List (Sq × Sq)}, l.Nodup → (toTwoList l).Nodup
  | [], _ => List.Pairwise.nil
  | (x, y) :: t, hnd => by
    have ⟨hnot, hndt⟩ := nodup_cons_elim hnd
    unfold toTwoList
    by_cases hxy : sqIdx x < sqIdx y
    · rw [dite_pos hxy]
      exact nodup_cons_intro (fun hm => hnot (mem_toTwoList_iff.mp hm)) (nodup_toTwoList hndt)
    · rw [dite_neg hxy]
      exact nodup_toTwoList hndt

def allElems : List KnightSet :=
  .zero :: (Sq.all.map .one ++ toTwoList pairsList)

private theorem nodup_append_disj {α : Type} {l₁ l₂ : List α}
    (h₁ : l₁.Nodup) (h₂ : l₂.Nodup) (hdisj : ∀ x, x ∈ l₁ → x ∉ l₂) :
    (l₁ ++ l₂).Nodup := by
  induction l₁ with
  | nil => exact h₂
  | cons a t ih =>
    have ⟨ha, ht⟩ := nodup_cons_elim h₁
    refine nodup_cons_intro ?_ (ih ht (fun x hx => hdisj x (List.Mem.tail a hx)))
    intro hm
    cases List.mem_append.mp hm with
    | inl h1 => exact ha h1
    | inr h2 => exact hdisj a (List.Mem.head t) h2

theorem allElems_nodup : allElems.Nodup := by
  unfold allElems
  have h1 : (Sq.all.map KnightSet.one).Nodup :=
    List.Pairwise.map KnightSet.one (fun _ _ hne hEq => hne (by cases hEq; rfl)) Sq.all_nodup
  have h2 : (toTwoList pairsList).Nodup :=
    nodup_toTwoList (List.Pairwise.filter _ (finiteTypeProd finiteTypeSq finiteTypeSq).nodup)
  have h12 : (Sq.all.map KnightSet.one ++ toTwoList pairsList).Nodup := by
    refine nodup_append_disj h1 h2 ?_
    intro x hx hmem
    rcases List.mem_map.mp hx with ⟨s, _, rfl⟩
    rcases toTwoList_only_two hmem with ⟨_, _, _, hEq⟩
    cases hEq
  refine nodup_cons_intro ?_ h12
  intro hm
  cases List.mem_append.mp hm with
  | inl h1m => rcases List.mem_map.mp h1m with ⟨_, _, hEq⟩; cases hEq
  | inr h2m => rcases toTwoList_only_two h2m with ⟨_, _, _, hEq⟩; cases hEq

theorem mem_allElems (ks : KnightSet) : ks ∈ allElems := by
  unfold allElems
  cases ks with
  | zero => exact List.Mem.head _
  | one s =>
    exact List.Mem.tail _ (List.mem_append.mpr (Or.inl (List.mem_map.mpr ⟨s, Sq.mem_all s, rfl⟩)))
  | two a b hlt =>
    apply List.Mem.tail
    apply List.mem_append.mpr
    apply Or.inr
    rw [mem_toTwoList_iff]
    exact List.mem_filter.mpr
      ⟨(finiteTypeProd finiteTypeSq finiteTypeSq).complete (a, b), decide_of_pos hlt⟩

end KnightSet

def finiteTypeKnightSet : FiniteType KnightSet where
  elems := KnightSet.allElems
  nodup := KnightSet.allElems_nodup
  complete := KnightSet.mem_allElems

/-! #### Full Combinatorial State Type `C0State`, Exact Parity Lock `Φ_0^{W1}`, and `tauBoard` (`I8`) -/

/-- Full combinatorial state of `C_0^{W1}` (`cr = 0`): frame + free White knights + free Black knights + side to move. -/
structure C0State where
  fr  : C0Frame
  wK  : KnightSet
  bK  : KnightSet
  stm : Color
  deriving DecidableEq

/-- Symbolic `FiniteType C0State` (zero enumeration of the 2-billion-state space!). -/
def finiteTypeC0State : FiniteType C0State :=
  finiteTypeOfEquiv
    (finiteTypeProd (finiteTypeProd finiteTypeC0Frame finiteTypeColor)
                    (finiteTypeProd finiteTypeKnightSet finiteTypeKnightSet))
    (fun ⟨⟨fr, stm⟩, ⟨wK, bK⟩⟩ => ⟨fr, wK, bK, stm⟩)
    (fun s => ⟨⟨s.fr, s.stm⟩, ⟨s.wK, s.bK⟩⟩)
    (fun ⟨⟨_, _⟩, ⟨_, _⟩⟩ => rfl)
    (fun ⟨_, _, _, _⟩ => rfl)

/-- Exact White and Black move parities `m_W(s)`, `m_B(s)` (`V6` Thm V6-1). -/
def mW (s : C0State) : Bool := xor (baseMW s.fr) s.wK.colorParity
def mB (s : C0State) : Bool := xor (baseMB s.fr) s.bK.colorParity

/-- **`I8` / `τ_board` (Vertical Mirror + Color-Swap Involution Preserving `stm`):**
    Maps `fr ↦ fr.mirror`, `wK ↦ bK.flipRank`, `bK ↦ wK.flipRank`, and keeps `stm` FIXED! -/
def tauBoard (s : C0State) : C0State where
  fr  := s.fr.mirror
  wK  := s.bK.flipRank
  bK  := s.wK.flipRank
  stm := s.stm

@[simp] theorem tauBoard_invol (s : C0State) : tauBoard (tauBoard s) = s := by
  cases s; simp [tauBoard]

def tauBoardInvol : Invol C0State where
  fn := tauBoard
  invol := tauBoard_invol

/-- Frame validity, free-knight counts and disjoint occupancy. `C0Legal` adds parity and check tests. -/
def C0LegalCore (s : C0State) : Prop :=
  s.fr.valid = true ∧
  s.wK.card = s.fr.fW ∧
  s.bK.card = s.fr.fB ∧
  (∀ q, q ∈ Sq.all → s.wK.mem q = true → frameOcc s.fr q = false) ∧
  (∀ q, q ∈ Sq.all → s.bK.mem q = true → frameOcc s.fr q = false) ∧
  (∀ q, q ∈ Sq.all → ¬ (s.wK.mem q = true ∧ s.bK.mem q = true))

def C0CheckOk (s : C0State) : Prop :=
  match s.stm with
  | .white =>
    s.wK.mem (bkCheckSqs s.fr).1 = false ∧
    s.wK.mem (bkCheckSqs s.fr).2 = false ∧
    ¬ (s.bK.mem (wkCheckSqs s.fr).1 = true ∧ s.bK.mem (wkCheckSqs s.fr).2 = true)
  | .black =>
    s.bK.mem (wkCheckSqs s.fr).1 = false ∧
    s.bK.mem (wkCheckSqs s.fr).2 = false ∧
    ¬ (s.wK.mem (bkCheckSqs s.fr).1 = true ∧ s.wK.mem (bkCheckSqs s.fr).2 = true)

def C0Legal (s : C0State) : Prop :=
  C0LegalCore s ∧
  xor (mW s) (mB s) = (s.stm == .black) ∧
  C0CheckOk s

private def allSqCheck (p : Sq → Bool) : List Sq → Bool
  | [] => true
  | q :: t => p q && allSqCheck p t

private theorem allSqCheck_eq_true_iff (p : Sq → Bool) :
    ∀ (l : List Sq), allSqCheck p l = true ↔ ∀ q, q ∈ l → p q = true
  | [] => ⟨(fun _ _ hm => nomatch hm), (fun _ => rfl)⟩
  | q :: t => by
    unfold allSqCheck
    cases hp : p q with
    | false =>
      constructor
      · intro h; cases h
      · intro hall; have h1 := hall q (List.Mem.head t); rw [hp] at h1; cases h1
    | true =>
      change allSqCheck p t = true ↔ _
      rw [allSqCheck_eq_true_iff p t]
      constructor
      · intro ht x hx
        cases hx with
        | head => exact hp
        | tail _ hxt => exact ht x hxt
      · intro hall x hx; exact hall x (List.Mem.tail q hx)

private instance instDecidableForallSq (p : Sq → Prop) [DecidablePred p] :
    Decidable (∀ q, q ∈ Sq.all → p q) :=
  if h : allSqCheck (fun q => decide (p q)) Sq.all = true then
    isTrue (fun q hq => of_decide_true ((allSqCheck_eq_true_iff _ Sq.all).mp h q hq))
  else
    isFalse (fun hall => h ((allSqCheck_eq_true_iff _ Sq.all).mpr (fun q hq => decide_of_pos (hall q hq))))

instance instDecidableC0LegalCore : DecidablePred C0LegalCore := fun s =>
  inferInstanceAs (Decidable (
    s.fr.valid = true ∧
    s.wK.card = s.fr.fW ∧
    s.bK.card = s.fr.fB ∧
    (∀ q, q ∈ Sq.all → s.wK.mem q = true → frameOcc s.fr q = false) ∧
    (∀ q, q ∈ Sq.all → s.bK.mem q = true → frameOcc s.fr q = false) ∧
    (∀ q, q ∈ Sq.all → ¬ (s.wK.mem q = true ∧ s.bK.mem q = true))))

instance instDecidableC0CheckOk : DecidablePred C0CheckOk := fun s => by
  unfold C0CheckOk
  cases s.stm <;> infer_instance

instance instDecidableC0Legal : DecidablePred C0Legal := fun s =>
  inferInstanceAs (Decidable (C0LegalCore s ∧ xor (mW s) (mB s) = (s.stm == .black) ∧ C0CheckOk s))

/-- Exact `mW` and `mB` exchange under `tauBoard`! -/
theorem mW_tauBoard (s : C0State) (hv : s.fr.valid = true) (hb : s.bK.card = s.fr.fB) :
    mW (tauBoard s) = mB s := by
  unfold mW mB tauBoard
  rw [baseMW_mirror s.fr hv, KnightSet.colorParity_flipRank, hb]
  cases baseMB s.fr <;> cases s.bK.colorParity <;> cases (s.fr.fB % 2 == 1) <;> rfl

theorem mB_tauBoard (s : C0State) (hv : s.fr.valid = true) (hw : s.wK.card = s.fr.fW) :
    mB (tauBoard s) = mW s := by
  unfold mW mB tauBoard
  rw [baseMB_mirror s.fr hv, KnightSet.colorParity_flipRank, hw]
  cases baseMW s.fr <;> cases s.wK.colorParity <;> cases (s.fr.fW % 2 == 1) <;> rfl

theorem C0LegalCore_tauBoard (s : C0State) (h : C0LegalCore s) : C0LegalCore (tauBoard s) := by
  rcases h with ⟨hv, hfw, hfb, hwocc, hbocc, hdisj⟩
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_⟩
  · exact (C0Frame.valid_mirror s.fr).trans hv
  · change s.bK.flipRank.card = s.fr.mirror.fW
    rw [KnightSet.card_flipRank, C0Frame.fW_mirror, hfb]
  · change s.wK.flipRank.card = s.fr.mirror.fB
    rw [KnightSet.card_flipRank, C0Frame.fB_mirror, hfw]
  · intro q _ hmem
    have hq' : s.bK.mem q.flipRank = true := by
      have h1 := KnightSet.mem_flipRank s.bK q.flipRank
      rw [Sq.flipRank_invol] at h1
      rw [← h1]; exact hmem
    have hocc := frameOcc_mirror s.fr q.flipRank
    rw [Sq.flipRank_invol] at hocc
    change frameOcc s.fr.mirror q = false
    rw [hocc]
    exact hbocc q.flipRank (Sq.mem_all _) hq'
  · intro q _ hmem
    have hq' : s.wK.mem q.flipRank = true := by
      have h1 := KnightSet.mem_flipRank s.wK q.flipRank
      rw [Sq.flipRank_invol] at h1
      rw [← h1]; exact hmem
    have hocc := frameOcc_mirror s.fr q.flipRank
    rw [Sq.flipRank_invol] at hocc
    change frameOcc s.fr.mirror q = false
    rw [hocc]
    exact hwocc q.flipRank (Sq.mem_all _) hq'
  · intro q _ ⟨hw, hb⟩
    have hw' : s.bK.mem q.flipRank = true := by
      have h1 := KnightSet.mem_flipRank s.bK q.flipRank
      rw [Sq.flipRank_invol] at h1; rw [← h1]; exact hw
    have hb' : s.wK.mem q.flipRank = true := by
      have h1 := KnightSet.mem_flipRank s.wK q.flipRank
      rw [Sq.flipRank_invol] at h1; rw [← h1]; exact hb
    exact hdisj q.flipRank (Sq.mem_all _) ⟨hb', hw'⟩

private theorem bkCheckSqs_mirror (fr : C0Frame) :
    bkCheckSqs fr.mirror = ((wkCheckSqs fr).1.flipRank, (wkCheckSqs fr).2.flipRank) := by
  unfold bkCheckSqs wkCheckSqs C0Frame.mirror
  cases fr.qkW <;> rfl

private theorem wkCheckSqs_mirror (fr : C0Frame) :
    wkCheckSqs fr.mirror = ((bkCheckSqs fr).1.flipRank, (bkCheckSqs fr).2.flipRank) := by
  unfold bkCheckSqs wkCheckSqs C0Frame.mirror
  cases fr.qkB <;> rfl

/-- Exact `KnightSet` mapping under any injective square map `f : Sq → Sq`. -/
def KnightSet.mapInj (f : Sq → Sq) (hinj : ∀ a b, f a = f b → a = b) : KnightSet → KnightSet
  | .zero => .zero
  | .one s => .one (f s)
  | .two s₁ s₂ h =>
    KnightSet.mkTwo (f s₁) (f s₂) (fun hEq => Nat.lt_irrefl _ ((hinj s₁ s₂ hEq) ▸ h))

theorem KnightSet.mapInj_mkTwo (f : Sq → Sq) (hinj : ∀ a b, f a = f b → a = b)
    (a b : Sq) (hne : a ≠ b) :
    (KnightSet.mkTwo a b hne).mapInj f hinj =
      KnightSet.mkTwo (f a) (f b) (fun hEq => hne (hinj a b hEq)) := by
  unfold KnightSet.mkTwo
  split
  · rfl
  · exact KnightSet.mkTwo_comm (f b) (f a) (fun hEq => hne (hinj b a hEq).symm)

theorem KnightSet.mapInj_invol (f : Sq → Sq) (hinvol : ∀ s, f (f s) = s) (ks : KnightSet) :
    have hinj : ∀ a b, f a = f b → a = b := fun a b h => by
      have := congrArg f h; rw [hinvol a, hinvol b] at this; exact this
    (ks.mapInj f hinj).mapInj f hinj = ks := by
  intro hinj
  cases ks with
  | zero => rfl
  | one s =>
    change KnightSet.one (f (f s)) = KnightSet.one s
    rw [hinvol s]
  | two s₁ s₂ h =>
    have hne : f s₁ ≠ f s₂ := fun hEq => Nat.lt_irrefl _ ((hinj s₁ s₂ hEq) ▸ h)
    change (KnightSet.mkTwo (f s₁) (f s₂) hne).mapInj f hinj = KnightSet.two s₁ s₂ h
    rw [KnightSet.mapInj_mkTwo, KnightSet.two_eq_mkTwo]
    exact KnightSet.ext_two (Or.inl ⟨hinvol s₁, hinvol s₂⟩)

theorem KnightSet.card_mapInj (f : Sq → Sq) (hinj : ∀ a b, f a = f b → a = b) (ks : KnightSet) :
    (ks.mapInj f hinj).card = ks.card := by
  cases ks with
  | zero => rfl
  | one _ => rfl
  | two s₁ s₂ h =>
    exact KnightSet.card_mkTwo (f s₁) (f s₂) (fun hEq => Nat.lt_irrefl _ ((hinj s₁ s₂ hEq) ▸ h))

theorem KnightSet.mem_mapInj_invol (f : Sq → Sq) (hinvol : ∀ s, f (f s) = s)
    (ks : KnightSet) (q : Sq) :
    have hinj : ∀ a b, f a = f b → a = b := fun a b h => by
      have := congrArg f h; rw [hinvol a, hinvol b] at this; exact this
    (ks.mapInj f hinj).mem (f q) = ks.mem q := by
  intro hinj
  have hbeq : ∀ a b, (f a == f b) = (a == b) := fun a b => by
    by_cases h : a = b
    · subst h; simp
    · have hne : f a ≠ f b := fun hf => h (hinj a b hf)
      rw [beq_eq_false_iff_ne.mpr h, beq_eq_false_iff_ne.mpr hne]
  cases ks with
  | zero => rfl
  | one s => exact hbeq q s
  | two s₁ s₂ h =>
    unfold KnightSet.mapInj
    rw [KnightSet.mem_mkTwo, hbeq, hbeq]; rfl

theorem KnightSet.colorParity_mapInj_of_pres (f : Sq → Sq)
    (hinj : ∀ a b, f a = f b → a = b)
    (hcol : ∀ s, sqColor (f s) = sqColor s) (ks : KnightSet) :
    (ks.mapInj f hinj).colorParity = ks.colorParity := by
  cases ks with
  | zero => rfl
  | one s => unfold KnightSet.mapInj KnightSet.colorParity; exact hcol s
  | two s₁ s₂ h =>
    have hne : f s₁ ≠ f s₂ := fun hEq => Nat.lt_irrefl _ ((hinj s₁ s₂ hEq) ▸ h)
    change (KnightSet.mkTwo (f s₁) (f s₂) hne).colorParity = xor (sqColor s₁) (sqColor s₂)
    rw [KnightSet.colorParity_mkTwo, hcol s₁, hcol s₂]

/-- Check-free predicate: NEITHER king is in check. -/
def C0CheckFree (s : C0State) : Prop :=
  s.wK.mem (bkCheckSqs s.fr).1 = false ∧
  s.wK.mem (bkCheckSqs s.fr).2 = false ∧
  s.bK.mem (wkCheckSqs s.fr).1 = false ∧
  s.bK.mem (wkCheckSqs s.fr).2 = false

instance instDecidableC0CheckFree : DecidablePred C0CheckFree := fun s =>
  inferInstanceAs (Decidable (
    s.wK.mem (bkCheckSqs s.fr).1 = false ∧
    s.wK.mem (bkCheckSqs s.fr).2 = false ∧
    s.bK.mem (wkCheckSqs s.fr).1 = false ∧
    s.bK.mem (wkCheckSqs s.fr).2 = false))

/-- `tauBoard` strictly preserves `C0CheckFree`! -/
theorem C0CheckFree_tauBoard (s : C0State) (h : C0CheckFree s) : C0CheckFree (tauBoard s) := by
  rcases h with ⟨hw1, hw2, hb1, hb2⟩
  unfold C0CheckFree tauBoard
  rw [bkCheckSqs_mirror, wkCheckSqs_mirror,
      KnightSet.mem_flipRank, KnightSet.mem_flipRank,
      KnightSet.mem_flipRank, KnightSet.mem_flipRank]
  exact ⟨hb1, hb2, hw1, hw2⟩

/-- `tauBoard` strictly preserves `C0Legal ∧ C0CheckFree` (and preserves `stm`!). -/
theorem C0Legal_checkFree_tauBoard (s : C0State) (h : C0Legal s ∧ C0CheckFree s) :
    C0Legal (tauBoard s) ∧ C0CheckFree (tauBoard s) := by
  rcases h with ⟨⟨hcore, hpar, _⟩, hcf⟩
  have hcf' := C0CheckFree_tauBoard s hcf
  refine ⟨⟨C0LegalCore_tauBoard s hcore, ?_, ?_⟩, hcf'⟩
  · rw [mW_tauBoard s hcore.1 hcore.2.2.1, mB_tauBoard s hcore.1 hcore.2.1]
    have hcomm : xor (mB s) (mW s) = xor (mW s) (mB s) := by
      cases mW s <;> cases mB s <;> rfl
    rw [hcomm]; exact hpar
  · unfold C0CheckOk
    cases hstm : (tauBoard s).stm with
    | white =>
      refine ⟨hcf'.1, hcf'.2.1, fun ⟨h1, _⟩ => by rw [hcf'.2.2.1] at h1; cases h1⟩
    | black =>
      refine ⟨hcf'.2.2.1, hcf'.2.2.2, fun ⟨h1, _⟩ => by rw [hcf'.1] at h1; cases h1⟩

/-!
### Section 5: The `I1..I8` Involution Tower on `C_0^{W1}` (`V6`'s `25` & `V10`'s Unique `u*_W1`)
-/

/-- Swap two concrete squares `c₁ ↔ c₂`, fixing all other 62 squares. -/
def swapTwoSqs (c₁ c₂ s : Sq) : Sq :=
  if s = c₁ then c₂ else if s = c₂ then c₁ else s

theorem swapTwoSqs_invol (c₁ c₂ s : Sq) :
    swapTwoSqs c₁ c₂ (swapTwoSqs c₁ c₂ s) = s := by
  unfold swapTwoSqs
  by_cases h1 : s = c₁
  · subst h1
    by_cases h12 : c₂ = s
    · subst h12; rw [ite_pos rfl, ite_pos rfl]
    · rw [ite_pos rfl, ite_neg h12, ite_pos rfl]
  · by_cases h2 : s = c₂
    · subst h2
      rw [ite_neg h1, ite_pos rfl, ite_pos rfl]
    · rw [ite_neg h1, ite_neg h2, ite_neg h1, ite_neg h2]

theorem swapTwoSqs_inj (c₁ c₂ : Sq) (a b : Sq)
    (h : swapTwoSqs c₁ c₂ a = swapTwoSqs c₁ c₂ b) : a = b := by
  have h1 := congrArg (swapTwoSqs c₁ c₂) h
  rw [swapTwoSqs_invol, swapTwoSqs_invol] at h1
  exact h1

private theorem frameOcc_chkSq_false (fr : C0Frame) (q : Sq)
    (hq : q = sqC3 ∨ q = sqD3 ∨ q = sqE3 ∨ q = sqF3 ∨
          q = sqC6 ∨ q = sqD6 ∨ q = sqE6 ∨ q = sqF6) :
    frameOcc fr q = false := by
  have h0 : isAlwaysFixedSq q = false := by rcases hq with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
  have h1 : qkOcc sqD1 sqE1 fr.qkW q = false := by
    cases fr.qkW <;> rcases hq with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
  have h2 : qkOcc sqD8 sqE8 fr.qkB q = false := by
    cases fr.qkB <;> rcases hq with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
  have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA q = false := by
    cases fr.wA <;> rcases hq with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
  have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH q = false := by
    cases fr.wH <;> rcases hq with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
  have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA q = false := by
    cases fr.bA <;> rcases hq with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
  have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH q = false := by
    cases fr.bH <;> rcases hq with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
  unfold frameOcc
  rw [h0, h1, h2, h3, h4, h5, h6]; rfl

theorem wkCheckSqs_props (fr : C0Frame) :
    let c := wkCheckSqs fr
    c.1 ≠ c.2 ∧ sqColor c.1 = sqColor c.2 ∧
    frameOcc fr c.1 = false ∧ frameOcc fr c.2 = false ∧
    c.1 ≠ (bkCheckSqs fr).1 ∧ c.1 ≠ (bkCheckSqs fr).2 ∧
    c.2 ≠ (bkCheckSqs fr).1 ∧ c.2 ≠ (bkCheckSqs fr).2 := by
  have hfc : frameOcc fr (wkCheckSqs fr).1 = false ∧ frameOcc fr (wkCheckSqs fr).2 = false := by
    unfold wkCheckSqs; cases fr.qkW with
    | qAlive  => exact ⟨frameOcc_chkSq_false fr sqD3 (Or.inr (Or.inl rfl)),
                        frameOcc_chkSq_false fr sqF3 (Or.inr (Or.inr (Or.inr (Or.inl rfl))))⟩
    | qDeadKe => exact ⟨frameOcc_chkSq_false fr sqD3 (Or.inr (Or.inl rfl)),
                        frameOcc_chkSq_false fr sqF3 (Or.inr (Or.inr (Or.inr (Or.inl rfl))))⟩
    | qDeadKd => exact ⟨frameOcc_chkSq_false fr sqC3 (Or.inl rfl),
                        frameOcc_chkSq_false fr sqE3 (Or.inr (Or.inr (Or.inl rfl)))⟩
  have hrest :
      (wkCheckSqs fr).1 ≠ (wkCheckSqs fr).2 ∧
      sqColor (wkCheckSqs fr).1 = sqColor (wkCheckSqs fr).2 ∧
      (wkCheckSqs fr).1 ≠ (bkCheckSqs fr).1 ∧ (wkCheckSqs fr).1 ≠ (bkCheckSqs fr).2 ∧
      (wkCheckSqs fr).2 ≠ (bkCheckSqs fr).1 ∧ (wkCheckSqs fr).2 ≠ (bkCheckSqs fr).2 := by
    unfold wkCheckSqs bkCheckSqs
    cases fr.qkW <;> cases fr.qkB <;>
      exact ⟨by decide, rfl, by decide, by decide, by decide, by decide⟩
  exact ⟨hrest.1, hrest.2.1, hfc.1, hfc.2, hrest.2.2.1, hrest.2.2.2.1, hrest.2.2.2.2.1, hrest.2.2.2.2.2⟩

theorem bkCheckSqs_props (fr : C0Frame) :
    let c := bkCheckSqs fr
    c.1 ≠ c.2 ∧ sqColor c.1 = sqColor c.2 ∧
    frameOcc fr c.1 = false ∧ frameOcc fr c.2 = false ∧
    c.1 ≠ (wkCheckSqs fr).1 ∧ c.1 ≠ (wkCheckSqs fr).2 ∧
    c.2 ≠ (wkCheckSqs fr).1 ∧ c.2 ≠ (wkCheckSqs fr).2 := by
  have hfc : frameOcc fr (bkCheckSqs fr).1 = false ∧ frameOcc fr (bkCheckSqs fr).2 = false := by
    unfold bkCheckSqs; cases fr.qkB with
    | qAlive  => exact ⟨frameOcc_chkSq_false fr sqD6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inl rfl)))))),
                        frameOcc_chkSq_false fr sqF6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr rfl)))))))⟩
    | qDeadKe => exact ⟨frameOcc_chkSq_false fr sqD6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inl rfl)))))),
                        frameOcc_chkSq_false fr sqF6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr rfl)))))))⟩
    | qDeadKd => exact ⟨frameOcc_chkSq_false fr sqC6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inl rfl))))),
                        frameOcc_chkSq_false fr sqE6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inl rfl)))))))⟩
  have hrest :
      (bkCheckSqs fr).1 ≠ (bkCheckSqs fr).2 ∧
      sqColor (bkCheckSqs fr).1 = sqColor (bkCheckSqs fr).2 ∧
      (bkCheckSqs fr).1 ≠ (wkCheckSqs fr).1 ∧ (bkCheckSqs fr).1 ≠ (wkCheckSqs fr).2 ∧
      (bkCheckSqs fr).2 ≠ (wkCheckSqs fr).1 ∧ (bkCheckSqs fr).2 ≠ (wkCheckSqs fr).2 := by
    unfold wkCheckSqs bkCheckSqs
    cases fr.qkW <;> cases fr.qkB <;>
      exact ⟨by decide, rfl, by decide, by decide, by decide, by decide⟩
  exact ⟨hrest.1, hrest.2.1, hfc.1, hfc.2, hrest.2.2.1, hrest.2.2.2.1, hrest.2.2.2.2.1, hrest.2.2.2.2.2⟩

private theorem swapTwoSqs_pres_color {c₁ c₂ : Sq} (hc : sqColor c₁ = sqColor c₂) (s : Sq) :
    sqColor (swapTwoSqs c₁ c₂ s) = sqColor s := by
  unfold swapTwoSqs
  split
  · rename_i h; subst h; exact hc.symm
  · split
    · rename_i _ h; subst h; exact hc
    · rfl

private theorem swapTwoSqs_pres_frameOcc (fr : C0Frame) {c₁ c₂ : Sq}
    (h1 : frameOcc fr c₁ = false) (h2 : frameOcc fr c₂ = false) (s : Sq) :
    frameOcc fr (swapTwoSqs c₁ c₂ s) = frameOcc fr s := by
  unfold swapTwoSqs
  split
  · rename_i h; subst h; rw [h1, h2]
  · split
    · rename_i _ h; subst h; rw [h1, h2]
    · rfl

/-- **`I3` (Check-Square Swap Involution):**
    Whenever the moving side's king is in single knight check, swaps the knight contents of
    the two same-color checking squares (`d3 ↔ f3` or `c3 ↔ e3` for `K_W`; `d6 ↔ f6` or
    `c6 ↔ e6` for `K_B`). Fixes all check-free states and annihilates all single-check states! -/
def invI3_chkSwap (s : C0State) : C0State :=
  match s.stm with
  | .white =>
    let c := wkCheckSqs s.fr
    if xor (s.bK.mem c.1) (s.bK.mem c.2) then
      { s with
        wK := s.wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2),
        bK := s.bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2) }
    else s
  | .black =>
    let c := bkCheckSqs s.fr
    if xor (s.wK.mem c.1) (s.wK.mem c.2) then
      { s with
        wK := s.wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2),
        bK := s.bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2) }
    else s

private theorem swapTwoSqs_c1 (c₁ c₂ : Sq) : swapTwoSqs c₁ c₂ c₁ = c₂ := by
  unfold swapTwoSqs; exact ite_pos rfl

private theorem swapTwoSqs_c2 (c₁ c₂ : Sq) (hne : c₁ ≠ c₂) : swapTwoSqs c₁ c₂ c₂ = c₁ := by
  unfold swapTwoSqs; rw [ite_neg hne.symm, ite_pos rfl]

private theorem swapTwoSqs_other (c₁ c₂ q : Sq) (h1 : q ≠ c₁) (h2 : q ≠ c₂) :
    swapTwoSqs c₁ c₂ q = q := by
  unfold swapTwoSqs; rw [ite_neg h1, ite_neg h2]

theorem invI3_chkSwap_invol (s : C0State) : invI3_chkSwap (invI3_chkSwap s) = s := by
  rcases s with ⟨fr, wK, bK, stm⟩
  cases stm with
  | white =>
    unfold invI3_chkSwap
    dsimp only
    let c := wkCheckSqs fr
    have hne : c.1 ≠ c.2 := (wkCheckSqs_props fr).1
    by_cases h : xor (bK.mem c.1) (bK.mem c.2) = true
    · rw [ite_pos h]
      dsimp only
      have hm1 : (bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.1 = bK.mem c.2 := by
        have hm := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK c.2
        rw [swapTwoSqs_c2 c.1 c.2 hne] at hm; exact hm
      have hm2 : (bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.2 = bK.mem c.1 := by
        have hm := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK c.1
        rw [swapTwoSqs_c1 c.1 c.2] at hm; exact hm
      have h' : xor ((bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.1)
                    ((bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.2) = true := by
        rw [hm1, hm2]
        have hcomm : xor (bK.mem c.2) (bK.mem c.1) = xor (bK.mem c.1) (bK.mem c.2) := by
          cases bK.mem c.1 <;> cases bK.mem c.2 <;> rfl
        rw [hcomm]; exact h
      rw [ite_pos h']
      have hw := KnightSet.mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK
      have hb := KnightSet.mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK
      exact congrArg2 (fun w b => C0State.mk fr w b .white) hw hb
    · rw [ite_neg h, ite_neg h]
  | black =>
    unfold invI3_chkSwap
    dsimp only
    let c := bkCheckSqs fr
    have hne : c.1 ≠ c.2 := (bkCheckSqs_props fr).1
    by_cases h : xor (wK.mem c.1) (wK.mem c.2) = true
    · rw [ite_pos h]
      dsimp only
      have hm1 : (wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.1 = wK.mem c.2 := by
        have hm := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK c.2
        rw [swapTwoSqs_c2 c.1 c.2 hne] at hm; exact hm
      have hm2 : (wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.2 = wK.mem c.1 := by
        have hm := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK c.1
        rw [swapTwoSqs_c1 c.1 c.2] at hm; exact hm
      have h' : xor ((wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.1)
                    ((wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.2) = true := by
        rw [hm1, hm2]
        have hcomm : xor (wK.mem c.2) (wK.mem c.1) = xor (wK.mem c.1) (wK.mem c.2) := by
          cases wK.mem c.1 <;> cases wK.mem c.2 <;> rfl
        rw [hcomm]; exact h
      rw [ite_pos h']
      have hw := KnightSet.mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK
      have hb := KnightSet.mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK
      exact congrArg2 (fun w b => C0State.mk fr w b .black) hw hb
    · rw [ite_neg h, ite_neg h]

def involI3 : Invol C0State where
  fn := invI3_chkSwap
  invol := invI3_chkSwap_invol

theorem invI3_preserves_C0Legal (s : C0State) (h : C0Legal s) : C0Legal (invI3_chkSwap s) := by
  rcases s with ⟨fr, wK, bK, stm⟩
  rcases h with ⟨⟨hv, hfw, hfb, hwocc, hbocc, hdisj⟩, hpar, hchk⟩
  cases stm with
  | white =>
    unfold invI3_chkSwap; dsimp only
    let c := wkCheckSqs fr
    have hp := wkCheckSqs_props fr
    by_cases hx : xor (bK.mem c.1) (bK.mem c.2) = true
    · rw [ite_pos hx]
      refine ⟨⟨hv, ?_, ?_, ?_, ?_, ?_⟩, ?_, ?_⟩
      · exact (KnightSet.card_mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2) wK).trans hfw
      · exact (KnightSet.card_mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2) bK).trans hfb
      · intro q _ hm
        have hmq : wK.mem (swapTwoSqs c.1 c.2 q) = true := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK (swapTwoSqs c.1 c.2 q)
          rw [swapTwoSqs_invol] at h1; rw [← h1]; exact hm
        rw [← swapTwoSqs_pres_frameOcc fr hp.2.2.1 hp.2.2.2.1 q]
        exact hwocc _ (Sq.mem_all _) hmq
      · intro q _ hm
        have hmq : bK.mem (swapTwoSqs c.1 c.2 q) = true := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK (swapTwoSqs c.1 c.2 q)
          rw [swapTwoSqs_invol] at h1; rw [← h1]; exact hm
        rw [← swapTwoSqs_pres_frameOcc fr hp.2.2.1 hp.2.2.2.1 q]
        exact hbocc _ (Sq.mem_all _) hmq
      · intro q _ ⟨hw, hb⟩
        have hmw : wK.mem (swapTwoSqs c.1 c.2 q) = true := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK (swapTwoSqs c.1 c.2 q)
          rw [swapTwoSqs_invol] at h1; rw [← h1]; exact hw
        have hmb : bK.mem (swapTwoSqs c.1 c.2 q) = true := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK (swapTwoSqs c.1 c.2 q)
          rw [swapTwoSqs_invol] at h1; rw [← h1]; exact hb
        exact hdisj _ (Sq.mem_all _) ⟨hmw, hmb⟩
      · unfold mW mB at hpar ⊢; dsimp only at hpar ⊢
        rw [KnightSet.colorParity_mapInj_of_pres (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2) (swapTwoSqs_pres_color hp.2.1),
            KnightSet.colorParity_mapInj_of_pres (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2) (swapTwoSqs_pres_color hp.2.1)]
        exact hpar
      · unfold C0CheckOk at hchk ⊢; dsimp only at hchk ⊢
        have hm1 : (wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem (bkCheckSqs fr).1 =
                   wK.mem (bkCheckSqs fr).1 := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK (bkCheckSqs fr).1
          rw [swapTwoSqs_other c.1 c.2 (bkCheckSqs fr).1 hp.2.2.2.2.1.symm hp.2.2.2.2.2.2.1.symm] at h1
          exact h1
        have hm2 : (wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem (bkCheckSqs fr).2 =
                   wK.mem (bkCheckSqs fr).2 := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK (bkCheckSqs fr).2
          rw [swapTwoSqs_other c.1 c.2 (bkCheckSqs fr).2 hp.2.2.2.2.2.1.symm hp.2.2.2.2.2.2.2.symm] at h1
          exact h1
        have hb1 : (bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.1 = bK.mem c.2 := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK c.2
          rw [swapTwoSqs_c2 c.1 c.2 hp.1] at h1; exact h1
        have hb2 : (bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.2 = bK.mem c.1 := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK c.1
          rw [swapTwoSqs_c1 c.1 c.2] at h1; exact h1
        refine ⟨hm1.trans hchk.1, hm2.trans hchk.2.1, fun ⟨h1, h2⟩ => ?_⟩
        rw [hb1] at h1; rw [hb2] at h2
        exact hchk.2.2 ⟨h2, h1⟩
    · rw [ite_neg hx]; exact ⟨⟨hv, hfw, hfb, hwocc, hbocc, hdisj⟩, hpar, hchk⟩
  | black =>
    unfold invI3_chkSwap; dsimp only
    let c := bkCheckSqs fr
    have hp := bkCheckSqs_props fr
    by_cases hx : xor (wK.mem c.1) (wK.mem c.2) = true
    · rw [ite_pos hx]
      refine ⟨⟨hv, ?_, ?_, ?_, ?_, ?_⟩, ?_, ?_⟩
      · exact (KnightSet.card_mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2) wK).trans hfw
      · exact (KnightSet.card_mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2) bK).trans hfb
      · intro q _ hm
        have hmq : wK.mem (swapTwoSqs c.1 c.2 q) = true := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK (swapTwoSqs c.1 c.2 q)
          rw [swapTwoSqs_invol] at h1; rw [← h1]; exact hm
        rw [← swapTwoSqs_pres_frameOcc fr hp.2.2.1 hp.2.2.2.1 q]
        exact hwocc _ (Sq.mem_all _) hmq
      · intro q _ hm
        have hmq : bK.mem (swapTwoSqs c.1 c.2 q) = true := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK (swapTwoSqs c.1 c.2 q)
          rw [swapTwoSqs_invol] at h1; rw [← h1]; exact hm
        rw [← swapTwoSqs_pres_frameOcc fr hp.2.2.1 hp.2.2.2.1 q]
        exact hbocc _ (Sq.mem_all _) hmq
      · intro q _ ⟨hw, hb⟩
        have hmw : wK.mem (swapTwoSqs c.1 c.2 q) = true := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK (swapTwoSqs c.1 c.2 q)
          rw [swapTwoSqs_invol] at h1; rw [← h1]; exact hw
        have hmb : bK.mem (swapTwoSqs c.1 c.2 q) = true := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK (swapTwoSqs c.1 c.2 q)
          rw [swapTwoSqs_invol] at h1; rw [← h1]; exact hb
        exact hdisj _ (Sq.mem_all _) ⟨hmw, hmb⟩
      · unfold mW mB at hpar ⊢; dsimp only at hpar ⊢
        rw [KnightSet.colorParity_mapInj_of_pres (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2) (swapTwoSqs_pres_color hp.2.1),
            KnightSet.colorParity_mapInj_of_pres (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2) (swapTwoSqs_pres_color hp.2.1)]
        exact hpar
      · unfold C0CheckOk at hchk ⊢; dsimp only at hchk ⊢
        have hm1 : (bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem (wkCheckSqs fr).1 =
                   bK.mem (wkCheckSqs fr).1 := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK (wkCheckSqs fr).1
          rw [swapTwoSqs_other c.1 c.2 (wkCheckSqs fr).1 hp.2.2.2.2.1.symm hp.2.2.2.2.2.2.1.symm] at h1
          exact h1
        have hm2 : (bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem (wkCheckSqs fr).2 =
                   bK.mem (wkCheckSqs fr).2 := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK (wkCheckSqs fr).2
          rw [swapTwoSqs_other c.1 c.2 (wkCheckSqs fr).2 hp.2.2.2.2.2.1.symm hp.2.2.2.2.2.2.2.symm] at h1
          exact h1
        have hw1 : (wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.1 = wK.mem c.2 := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK c.2
          rw [swapTwoSqs_c2 c.1 c.2 hp.1] at h1; exact h1
        have hw2 : (wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.2 = wK.mem c.1 := by
          have h1 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK c.1
          rw [swapTwoSqs_c1 c.1 c.2] at h1; exact h1
        refine ⟨hm1.trans hchk.1, hm2.trans hchk.2.1, fun ⟨h1, h2⟩ => ?_⟩
        rw [hw1] at h1; rw [hw2] at h2
        exact hchk.2.2 ⟨h2, h1⟩
    · rw [ite_neg hx]; exact ⟨⟨hv, hfw, hfb, hwocc, hbocc, hdisj⟩, hpar, hchk⟩

/-- Exact fixed-point characterization of `I3`: `C0Legal s ∧ invI3_chkSwap s = s ↔ C0Legal s ∧ C0CheckFree s`! -/
theorem invI3_fix_iff (s : C0State) :
    (C0Legal s ∧ invI3_chkSwap s = s) ↔ (C0Legal s ∧ C0CheckFree s) := by
  rcases s with ⟨fr, wK, bK, stm⟩
  constructor
  · rintro ⟨hL, hfix⟩
    refine ⟨hL, ?_⟩
    rcases hL with ⟨_, _, hchk⟩
    cases stm with
    | white =>
      unfold invI3_chkSwap at hfix; dsimp only at hfix
      unfold C0CheckOk at hchk; dsimp only at hchk
      let c := wkCheckSqs fr
      have hne : c.1 ≠ c.2 := (wkCheckSqs_props fr).1
      cases hb1 : bK.mem c.1 <;> cases hb2 : bK.mem c.2
      · exact ⟨hchk.1, hchk.2.1, hb1, hb2⟩
      · have hx : xor (bK.mem c.1) (bK.mem c.2) = true := by rw [hb1, hb2]; rfl
        rw [ite_pos hx] at hfix
        have hbkEq := congrArg C0State.bK hfix
        have hm1 : (bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.1 = bK.mem c.1 :=
          congrArg (fun k => k.mem c.1) hbkEq
        have hm2 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK c.2
        rw [swapTwoSqs_c2 c.1 c.2 hne] at hm2
        rw [hm2, hb1, hb2] at hm1; cases hm1
      · have hx : xor (bK.mem c.1) (bK.mem c.2) = true := by rw [hb1, hb2]; rfl
        rw [ite_pos hx] at hfix
        have hbkEq := congrArg C0State.bK hfix
        have hm1 : (bK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.1 = bK.mem c.1 :=
          congrArg (fun k => k.mem c.1) hbkEq
        have hm2 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) bK c.2
        rw [swapTwoSqs_c2 c.1 c.2 hne] at hm2
        rw [hm2, hb1, hb2] at hm1; cases hm1
      · exact absurd ⟨hb1, hb2⟩ hchk.2.2
    | black =>
      unfold invI3_chkSwap at hfix; dsimp only at hfix
      unfold C0CheckOk at hchk; dsimp only at hchk
      let c := bkCheckSqs fr
      have hne : c.1 ≠ c.2 := (bkCheckSqs_props fr).1
      cases hw1 : wK.mem c.1 <;> cases hw2 : wK.mem c.2
      · exact ⟨hw1, hw2, hchk.1, hchk.2.1⟩
      · have hx : xor (wK.mem c.1) (wK.mem c.2) = true := by rw [hw1, hw2]; rfl
        rw [ite_pos hx] at hfix
        have hwkEq := congrArg C0State.wK hfix
        have hm1 : (wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.1 = wK.mem c.1 :=
          congrArg (fun k => k.mem c.1) hwkEq
        have hm2 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK c.2
        rw [swapTwoSqs_c2 c.1 c.2 hne] at hm2
        rw [hm2, hw1, hw2] at hm1; cases hm1
      · have hx : xor (wK.mem c.1) (wK.mem c.2) = true := by rw [hw1, hw2]; rfl
        rw [ite_pos hx] at hfix
        have hwkEq := congrArg C0State.wK hfix
        have hm1 : (wK.mapInj (swapTwoSqs c.1 c.2) (swapTwoSqs_inj c.1 c.2)).mem c.1 = wK.mem c.1 :=
          congrArg (fun k => k.mem c.1) hwkEq
        have hm2 := KnightSet.mem_mapInj_invol (swapTwoSqs c.1 c.2) (swapTwoSqs_invol c.1 c.2) wK c.2
        rw [swapTwoSqs_c2 c.1 c.2 hne] at hm2
        rw [hm2, hw1, hw2] at hm1; cases hm1
      · exact absurd ⟨hw1, hw2⟩ hchk.2.2
  · rintro ⟨hL, hcf⟩
    refine ⟨hL, ?_⟩
    cases stm with
    | white =>
      unfold invI3_chkSwap; dsimp only
      rw [hcf.2.2.1, hcf.2.2.2]; rfl
    | black =>
      unfold invI3_chkSwap; dsimp only
      rw [hcf.1, hcf.2.1]; rfl

theorem invI3_preserves_stm (s : C0State) : (invI3_chkSwap s).stm = s.stm := by
  rcases s with ⟨fr, wK, bK, stm⟩
  cases stm <;> unfold invI3_chkSwap <;> dsimp only <;> split <;> rfl

theorem invI3_preserves_card (s : C0State) :
    (invI3_chkSwap s).wK.card = s.wK.card ∧ (invI3_chkSwap s).bK.card = s.bK.card := by
  rcases s with ⟨fr, wK, bK, stm⟩
  cases stm <;> unfold invI3_chkSwap <;> dsimp only <;> split
  · exact ⟨KnightSet.card_mapInj (swapTwoSqs (wkCheckSqs fr).1 (wkCheckSqs fr).2) (swapTwoSqs_inj _ _) wK,
           KnightSet.card_mapInj (swapTwoSqs (wkCheckSqs fr).1 (wkCheckSqs fr).2) (swapTwoSqs_inj _ _) bK⟩
  · exact ⟨rfl, rfl⟩
  · exact ⟨KnightSet.card_mapInj (swapTwoSqs (bkCheckSqs fr).1 (bkCheckSqs fr).2) (swapTwoSqs_inj _ _) wK,
           KnightSet.card_mapInj (swapTwoSqs (bkCheckSqs fr).1 (bkCheckSqs fr).2) (swapTwoSqs_inj _ _) bK⟩
  · exact ⟨rfl, rfl⟩

/-- **BTM Evenness Theorem (`c0_legal_btm_even`):**
    The entire Black-to-move (`stm = black`) combinatorial slice of `C_0^{W1}` is strictly EVEN
    (`% 2 = 0`), proved by `[I3, I8 (tauBoard)]` with ZERO fixed points! -/
theorem c0_legal_btm_even :
    cardP finiteTypeC0State (fun s => C0Legal s ∧ s.stm = .black) % 2 = 0 := by
  have hPres : TowerPreserves [involI3, tauBoardInvol] (fun s => C0Legal s ∧ s.stm = .black) := by
    refine ⟨fun s ⟨hL, hstm⟩ => ⟨invI3_preserves_C0Legal s hL, (invI3_preserves_stm s).trans hstm⟩,
            ⟨fun s ⟨⟨hL, hstm⟩, hfix⟩ => ?_, trivial⟩⟩
    have hcf := ((invI3_fix_iff s).mp ⟨hL, hfix⟩).2
    have hT := C0Legal_checkFree_tauBoard s ⟨hL, hcf⟩
    exact ⟨⟨hT.1, hstm⟩, ((invI3_fix_iff (tauBoard s)).mpr hT).2⟩
  apply cardP_mod2_eq_zero_of_empty_towerFix finiteTypeC0State [involI3, tauBoardInvol] _ hPres
  intro s hsurv
  rw [towerFix_iff] at hsurv
  rcases hsurv with ⟨⟨hL, hstm⟩, hall⟩
  have htau : tauBoard s = s := hall tauBoardInvol (List.Mem.tail _ (List.Mem.head _))
  have hmW : mW s = mB s := by
    have h1 := mW_tauBoard s hL.1.1 hL.1.2.2.1
    rw [htau] at h1; exact h1
  have hpar := hL.2.1
  rw [hmW, hstm] at hpar
  cases hm : mB s <;> rw [hm] at hpar <;> cases hpar

/-- **`I6` (Sealed-Knight Color Swap Involution):**
    Swaps `sealW ↔ sealB` on all 4 wings simultaneously (`WingState.mirror`).
    Preserves `C0Legal`, `C0CheckFree`, `tauBoard`-fixedness, `stm`, and `(wK.card, bK.card)`,
    and is FIXED-POINT-FREE on all `tauBoard`-fixed 2-seal (`(0, 0)`) states! -/
def invI6_sealFlip (s : C0State) : C0State :=
  { s with
    fr := { s.fr with
      wA := s.fr.wA.mirror, wH := s.fr.wH.mirror,
      bA := s.fr.bA.mirror, bH := s.fr.bH.mirror } }

theorem invI6_sealFlip_invol (s : C0State) : invI6_sealFlip (invI6_sealFlip s) = s := by
  rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
  unfold invI6_sealFlip; simp only [WingState.mirror_invol]

def involI6 : Invol C0State where
  fn := invI6_sealFlip
  invol := invI6_sealFlip_invol

private theorem frameOcc_sealFlip (fr : C0Frame) (q : Sq) :
    frameOcc { fr with wA := fr.wA.mirror, wH := fr.wH.mirror, bA := fr.bA.mirror, bH := fr.bH.mirror } q =
      frameOcc fr q := by
  have hw : ∀ c a ph pp ps w, wingOcc c a ph pp ps w.mirror q = wingOcc c a ph pp ps w q := by
    intro c a ph pp ps w; cases w <;> rfl
  unfold frameOcc; dsimp only
  rw [hw, hw, hw, hw]

theorem invI6_preserves_tauFix (s : C0State)
    (hL : C0Legal s) (hcf : C0CheckFree s) (htau : tauBoard s = s) :
    C0Legal (invI6_sealFlip s) ∧ C0CheckFree (invI6_sealFlip s) ∧
      tauBoard (invI6_sealFlip s) = invI6_sealFlip s := by
  rcases s with ⟨fr, wK, bK, stm⟩
  have hfrM : fr.mirror = fr := congrArg C0State.fr htau
  have hba : fr.bA = fr.wA.mirror := (congrArg C0Frame.bA hfrM).symm
  have hbh : fr.bH = fr.wH.mirror := (congrArg C0Frame.bH hfrM).symm
  have hfr' :
      let fr' : C0Frame := { fr with wA := fr.wA.mirror, wH := fr.wH.mirror, bA := fr.bA.mirror, bH := fr.bH.mirror }
      fr'.valid = fr.valid ∧ fr'.fW = fr.fW ∧ fr'.fB = fr.fB ∧
      xor (baseMW fr') (baseMB fr') = xor (baseMW fr) (baseMB fr) ∧ fr'.mirror = fr' := by
    rcases fr with ⟨wA, wH, bA, bH, qkW, qkB⟩
    dsimp only at hba hbh
    have hqk : qkB = qkW := (congrArg C0Frame.qkB hfrM).symm
    subst hba; subst hbh; subst hqk
    cases wA <;> cases wH <;> cases qkB <;> exact ⟨rfl, rfl, rfl, rfl, rfl⟩
  rcases hL with ⟨⟨hv, hfw, hfb, hwocc, hbocc, hdisj⟩, hpar, hchk⟩
  refine ⟨⟨⟨hfr'.1.trans hv, hfw.trans hfr'.2.1.symm, hfb.trans hfr'.2.2.1.symm, ?_, ?_, hdisj⟩, ?_, ?_⟩, ?_, ?_⟩
  · intro q hq hm
    change frameOcc { fr with wA := fr.wA.mirror, wH := fr.wH.mirror, bA := fr.bA.mirror, bH := fr.bH.mirror } q = false
    rw [frameOcc_sealFlip]; exact hwocc q hq hm
  · intro q hq hm
    change frameOcc { fr with wA := fr.wA.mirror, wH := fr.wH.mirror, bA := fr.bA.mirror, bH := fr.bH.mirror } q = false
    rw [frameOcc_sealFlip]; exact hbocc q hq hm
  · unfold mW mB at hpar ⊢; dsimp only [invI6_sealFlip] at hpar ⊢
    have hrearr : ∀ a b c d : Bool, xor (xor a b) (xor c d) = xor (xor a c) (xor b d) := by
      intro a b c d; cases a <;> cases b <;> cases c <;> cases d <;> rfl
    rw [hrearr, hfr'.2.2.2.1, ← hrearr]; exact hpar
  · exact hchk
  · exact hcf
  · unfold tauBoard at htau ⊢; dsimp only [invI6_sealFlip] at htau ⊢
    have hwk : bK.flipRank = wK := congrArg C0State.wK htau
    have hbk : wK.flipRank = bK := congrArg C0State.bK htau
    rw [hfr'.2.2.2.2, hwk, hbk]

/-- Every `tauBoard`-fixed `C0Legal` state that is ALSO fixed by `I6` has `0` seals (`fW = fB = 2`)
    and `stm = white`! -/
theorem tauFix_and_I6Fix_forces_zeroSeals_22 (s : C0State)
    (hL : C0Legal s) (htau : tauBoard s = s) (hI6 : invI6_sealFlip s = s) :
    s.stm = .white ∧ s.fr.wA.isUnsealed = true ∧ s.fr.wH.isUnsealed = true ∧
    s.fr.bA = s.fr.wA ∧ s.fr.bH = s.fr.wH ∧ s.fr.qkB = s.fr.qkW ∧
    s.fr.cW = 0 ∧ s.fr.cB = 0 ∧ s.fr.fW = 2 ∧ s.fr.fB = 2 ∧
    s.wK.card = 2 ∧ s.bK.card = 2 ∧ s.bK = s.wK.flipRank := by
  have hmW : mW s = mB s := by
    have h1 := mW_tauBoard s hL.1.1 hL.1.2.2.1; rw [htau] at h1; exact h1
  have hstm : s.stm = .white := by
    have hpar := hL.2.1; rw [hmW] at hpar
    cases hst : s.stm with
    | white => rfl
    | black => rw [hst] at hpar; cases hm : mB s <;> rw [hm] at hpar <;> cases hpar
  have hfrM : s.fr.mirror = s.fr := congrArg C0State.fr htau
  have hfr6 := congrArg C0State.fr hI6
  have hwA_fix : s.fr.wA.mirror = s.fr.wA := congrArg C0Frame.wA hfr6
  have hwH_fix : s.fr.wH.mirror = s.fr.wH := congrArg C0Frame.wH hfr6
  have hwA_un : s.fr.wA.isUnsealed = true := by cases h : s.fr.wA <;> rw [h] at hwA_fix <;> first | rfl | cases hwA_fix
  have hwH_un : s.fr.wH.isUnsealed = true := by cases h : s.fr.wH <;> rw [h] at hwH_fix <;> first | rfl | cases hwH_fix
  have hbA : s.fr.bA = s.fr.wA := by
    have h1 : s.fr.wA.mirror = s.fr.bA := congrArg C0Frame.bA hfrM
    rw [hwA_fix] at h1; exact h1.symm
  have hbH : s.fr.bH = s.fr.wH := by
    have h1 : s.fr.wH.mirror = s.fr.bH := congrArg C0Frame.bH hfrM
    rw [hwH_fix] at h1; exact h1.symm
  have hqk : s.fr.qkB = s.fr.qkW := (congrArg C0Frame.qkB hfrM).symm
  have h0 : s.fr.cW = 0 ∧ s.fr.cB = 0 ∧ s.fr.fW = 2 ∧ s.fr.fB = 2 := by
    rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
    dsimp only at hwA_un hwH_un hbA hbH
    subst bA; subst bH
    cases wA <;> cases wH <;>
      first | exact ⟨rfl, rfl, rfl, rfl⟩ | exact absurd hwA_un (by decide) | exact absurd hwH_un (by decide)
  have hbk : s.bK = s.wK.flipRank := (congrArg C0State.bK htau).symm
  exact ⟨hstm, hwA_un, hwH_un, hbA, hbH, hqk, h0.1, h0.2.1, h0.2.2.1, h0.2.2.2,
         hL.1.2.1.trans h0.2.2.1, hL.1.2.2.1.trans h0.2.2.2, hbk⟩

/-! #### Exact `(2, 0)` / `(0, 2)` Subset-Parity Fiber Lemma (Proving EVERY Individual `(a, b) ≠ (2, 2)` Slice Is Even) -/

/-- Predicate: `ks` is a 2-element `KnightSet` whose two squares both lie in `ls` and satisfy `colorParity = par`. -/
private def PairInList (ls : List Sq) (par : Bool) (ks : KnightSet) : Prop :=
  ks.card = 2 ∧ ks.colorParity = par ∧ ∀ q, q ∈ Sq.all → ks.mem q = true → q ∈ ls

private instance instDecidablePairInList (ls : List Sq) (par : Bool) :
    DecidablePred (PairInList ls par) := fun ks =>
  inferInstanceAs (Decidable (ks.card = 2 ∧ ks.colorParity = par ∧ ∀ q, q ∈ Sq.all → ks.mem q = true → q ∈ ls))

private theorem cardP_pairWithFixed (a : Sq) (t : List Sq) (ht : t.Nodup) (hanot : a ∉ t)
    (wantCol : Bool) :
    cardP finiteTypeKnightSet
      (fun ks => ks.card = 2 ∧ ks.mem a = true ∧
        (∀ q, q ∈ Sq.all → ks.mem q = true → q ∈ a :: t) ∧
        ks.colorParity = xor (sqColor a) wantCol) =
    (t.filter (fun x => sqColor x == wantCol)).length := by
  let S : KnightSet → Prop := fun ks =>
    ks.card = 2 ∧ ks.mem a = true ∧
      (∀ q, q ∈ Sq.all → ks.mem q = true → q ∈ a :: t) ∧
      ks.colorParity = xor (sqColor a) wantCol
  let t' := t.filter (fun x => sqColor x == wantCol)
  have ht'nd : t'.Nodup := List.Pairwise.filter _ ht
  have hPart := cardP_disjoint_union_list finiteTypeKnightSet t' S
    (fun b ks => S ks ∧ ks.mem b = true) ht'nd
    (fun b₁ hb₁ b₂ hb₂ hne ks ⟨⟨hS, hm1⟩, ⟨_, hm2⟩⟩ => by
      have hb1t : b₁ ∈ t := (List.mem_filter.mp hb₁).1
      have hb2t : b₂ ∈ t := (List.mem_filter.mp hb₂).1
      have hne1 : b₁ ≠ a := fun h => hanot (h ▸ hb1t)
      have hne2 : b₂ ≠ a := fun h => hanot (h ▸ hb2t)
      cases ks with
      | zero => cases hS.1
      | one _ => cases hS.1
      | two s₁ s₂ hlt =>
        have hma : a = s₁ ∨ a = s₂ := by
          have hm : (a == s₁ || a == s₂) = true := hS.2.1
          cases h1 : (a == s₁) with
          | true => exact Or.inl (eq_of_beq h1)
          | false => rw [h1] at hm; exact Or.inr (eq_of_beq hm)
        have hmb1 : b₁ = s₁ ∨ b₁ = s₂ := by
          have hm : (b₁ == s₁ || b₁ == s₂) = true := hm1
          cases h1 : (b₁ == s₁) with
          | true => exact Or.inl (eq_of_beq h1)
          | false => rw [h1] at hm; exact Or.inr (eq_of_beq hm)
        have hmb2 : b₂ = s₁ ∨ b₂ = s₂ := by
          have hm : (b₂ == s₁ || b₂ == s₂) = true := hm2
          cases h1 : (b₂ == s₁) with
          | true => exact Or.inl (eq_of_beq h1)
          | false => rw [h1] at hm; exact Or.inr (eq_of_beq hm)
        rcases hma with rfl | rfl <;> rcases hmb1 with rfl | rfl <;> rcases hmb2 with rfl | rfl
        · exact hne1 rfl
        · exact hne1 rfl
        · exact hne2 rfl
        · exact hne rfl
        · exact hne rfl
        · exact hne2 rfl
        · exact hne1 rfl
        · exact hne1 rfl)
    (fun ks => by
      constructor
      · intro hS
        cases ks with
        | zero => cases hS.1
        | one _ => cases hS.1
        | two s₁ s₂ hlt =>
          have hne12 : s₁ ≠ s₂ := fun h => Nat.lt_irrefl _ (h ▸ hlt)
          have hm1 : s₁ ∈ a :: t := hS.2.2.1 s₁ (Sq.mem_all s₁) (by unfold KnightSet.mem; simp)
          have hm2 : s₂ ∈ a :: t := hS.2.2.1 s₂ (Sq.mem_all s₂) (by unfold KnightSet.mem; simp)
          have hma : a = s₁ ∨ a = s₂ := by
            have hm : (a == s₁ || a == s₂) = true := hS.2.1
            cases h1 : (a == s₁) with
            | true => exact Or.inl (eq_of_beq h1)
            | false => rw [h1] at hm; exact Or.inr (eq_of_beq hm)
          rcases hma with rfl | rfl
          · have hs2t : s₂ ∈ t := by
              cases mem_cons_elim hm2 with
              | inl hEq => exact absurd hEq.symm hne12
              | inr hm => exact hm
            have hcol : (sqColor s₂ == wantCol) = true := by
              have hc : xor (sqColor a) (sqColor s₂) = xor (sqColor a) wantCol := hS.2.2.2
              cases hca : sqColor a <;> cases hcs : sqColor s₂ <;> cases wantCol <;>
                rw [hca, hcs] at hc <;> first | rfl | cases hc
            exact ⟨s₂, List.mem_filter.mpr ⟨hs2t, hcol⟩, hS, by unfold KnightSet.mem; simp⟩
          · have hs1t : s₁ ∈ t := by
              cases mem_cons_elim hm1 with
              | inl hEq => exact absurd hEq hne12
              | inr hm => exact hm
            have hcol : (sqColor s₁ == wantCol) = true := by
              have hc : xor (sqColor s₁) (sqColor a) = xor (sqColor a) wantCol := hS.2.2.2
              cases hcs : sqColor s₁ <;> cases hca : sqColor a <;> cases wantCol <;>
                rw [hcs, hca] at hc <;> first | rfl | cases hc
            exact ⟨s₁, List.mem_filter.mpr ⟨hs1t, hcol⟩, hS, by unfold KnightSet.mem; simp⟩
      · rintro ⟨_, _, hS, _⟩; exact hS)
  rw [hPart]
  have hEach : ∀ b, b ∈ t' → cardP finiteTypeKnightSet (fun ks => S ks ∧ ks.mem b = true) = 1 := by
    intro b hb
    have hbt : b ∈ t := (List.mem_filter.mp hb).1
    have hbc : sqColor b = wantCol := eq_of_beq (List.mem_filter.mp hb).2
    have hne : a ≠ b := fun h => hanot (h ▸ hbt)
    apply cardP_eq_one_of_unique finiteTypeKnightSet _ (KnightSet.mkTwo a b hne)
    intro ks
    constructor
    · rintro ⟨hS, hmb⟩
      cases ks with
      | zero => cases hS.1
      | one _ => cases hS.1
      | two s₁ s₂ hlt =>
        rw [KnightSet.two_eq_mkTwo]
        apply KnightSet.ext_two
        have hma : a = s₁ ∨ a = s₂ := by
          have hm : (a == s₁ || a == s₂) = true := hS.2.1
          cases h1 : (a == s₁) with
          | true => exact Or.inl (eq_of_beq h1)
          | false => rw [h1] at hm; exact Or.inr (eq_of_beq hm)
        have hmb' : b = s₁ ∨ b = s₂ := by
          have hm : (b == s₁ || b == s₂) = true := hmb
          cases h1 : (b == s₁) with
          | true => exact Or.inl (eq_of_beq h1)
          | false => rw [h1] at hm; exact Or.inr (eq_of_beq hm)
        rcases hma with rfl | rfl <;> rcases hmb' with hEq | hEq
        · exact absurd hEq.symm hne
        · exact Or.inl ⟨rfl, hEq.symm⟩
        · exact Or.inr ⟨hEq.symm, rfl⟩
        · exact absurd hEq.symm hne
    · intro hEq; subst hEq
      refine ⟨⟨KnightSet.card_mkTwo a b hne, ?_, ?_, ?_⟩, ?_⟩
      · rw [KnightSet.mem_mkTwo]; simp
      · intro q _ hmq
        rw [KnightSet.mem_mkTwo] at hmq
        cases h1 : (q == a) with
        | true => rw [eq_of_beq h1]; exact List.Mem.head t
        | false => rw [h1] at hmq; rw [eq_of_beq hmq]; exact List.Mem.tail a hbt
      · rw [KnightSet.colorParity_mkTwo, hbc]
      · rw [KnightSet.mem_mkTwo]; simp
  have hSumLen : ∀ (l : List Sq), (∀ b, b ∈ l → cardP finiteTypeKnightSet (fun ks => S ks ∧ ks.mem b = true) = 1) →
      (l.map (fun b => cardP finiteTypeKnightSet (fun ks => S ks ∧ ks.mem b = true))).sum = l.length := by
    intro l
    induction l with
    | nil => intro _; rfl
    | cons x rest ih =>
      intro hall
      change cardP finiteTypeKnightSet (fun ks => S ks ∧ ks.mem x = true) +
             (rest.map _).sum = rest.length + 1
      rw [hall x (List.Mem.head rest), ih (fun b hb => hall b (List.Mem.tail x hb)), Nat.add_comm]
  exact hSumLen t' hEach

/-- Exact pair counts in any nodup square list `ls`:
    same-color pairs (`par = false`) = `choose L 2 + choose D 2`,
    opposite-color pairs (`par = true`) = `L * D`. -/
theorem cardP_pairInList_exact :
    ∀ (ls : List Sq), ls.Nodup →
      let L := (ls.filter sqColor).length
      let D := (ls.filter (fun q => !sqColor q)).length
      cardP finiteTypeKnightSet (PairInList ls false) = choose L 2 + choose D 2 ∧
      cardP finiteTypeKnightSet (PairInList ls true) = L * D
  | [], _ => by
    have h0 : ∀ par, cardP finiteTypeKnightSet (PairInList [] par) = 0 := fun par =>
      cardP_eq_zero_of_forall_not finiteTypeKnightSet _ (fun ks h => by
        cases ks with
        | zero => cases h.1
        | one _ => cases h.1
        | two s₁ _ _ =>
          have hm := h.2.2 s₁ (Sq.mem_all s₁) (by unfold KnightSet.mem; simp)
          cases hm)
    exact ⟨h0 false, h0 true⟩
  | a :: t, hnd => by
    have ⟨ha_not, hnd_t⟩ := nodup_cons_elim hnd
    have ih := cardP_pairInList_exact t hnd_t
    let Lt := (t.filter sqColor).length
    let Dt := (t.filter (fun q => !sqColor q)).length
    have hSplitPar : ∀ par : Bool,
        cardP finiteTypeKnightSet (PairInList (a :: t) par) =
        cardP finiteTypeKnightSet (fun ks => ks.card = 2 ∧ ks.mem a = true ∧
          (∀ q, q ∈ Sq.all → ks.mem q = true → q ∈ a :: t) ∧ ks.colorParity = par) +
        cardP finiteTypeKnightSet (PairInList t par) := by
      intro par
      rw [cardP_split finiteTypeKnightSet (PairInList (a :: t) par) (fun ks => ks.mem a = true)]
      congr 1
      · apply cardP_congr_iff finiteTypeKnightSet
        intro ks
        exact ⟨fun ⟨⟨hc, hp, hm⟩, hma⟩ => ⟨hc, hma, hm, hp⟩,
               fun ⟨hc, hma, hm, hp⟩ => ⟨⟨hc, hp, hm⟩, hma⟩⟩
      · apply cardP_congr_iff finiteTypeKnightSet
        intro ks
        constructor
        · rintro ⟨⟨hc, hp, hm⟩, hna⟩
          refine ⟨hc, hp, fun q hq hmq => ?_⟩
          cases mem_cons_elim (hm q hq hmq) with
          | inl hEq => subst hEq; exact absurd hmq hna
          | inr hmt => exact hmt
        · rintro ⟨hc, hp, hm⟩
          refine ⟨⟨hc, hp, fun q hq hmq => List.Mem.tail a (hm q hq hmq)⟩, fun hma => ?_⟩
          exact ha_not (hm a (Sq.mem_all a) hma)
    have hF : cardP finiteTypeKnightSet (PairInList (a :: t) false) =
              ((t.filter (fun x => sqColor x == sqColor a)).length) + (choose Lt 2 + choose Dt 2) := by
      rw [hSplitPar false, ih.1]
      have hxor : xor (sqColor a) (sqColor a) = false := by cases sqColor a <;> rfl
      have h1 := cardP_pairWithFixed a t hnd_t ha_not (sqColor a)
      rw [hxor] at h1
      rw [h1]
    have hT : cardP finiteTypeKnightSet (PairInList (a :: t) true) =
              ((t.filter (fun x => sqColor x == !sqColor a)).length) + (Lt * Dt) := by
      rw [hSplitPar true, ih.2]
      have hxor : xor (sqColor a) (!sqColor a) = true := by cases sqColor a <;> rfl
      have h1 := cardP_pairWithFixed a t hnd_t ha_not (!sqColor a)
      rw [hxor] at h1
      rw [h1]
    have hfT : ∀ l : List Sq, l.filter (fun x => sqColor x == true) = l.filter sqColor := by
      intro l; induction l with
      | nil => rfl
      | cons x r ihr =>
        have hx : (sqColor x == true) = sqColor x := by cases sqColor x <;> rfl
        change (match sqColor x == true with | true => x :: _ | false => _) =
               (match sqColor x with | true => x :: _ | false => _)
        rw [hx, ihr]
    have hfF : ∀ l : List Sq, l.filter (fun x => sqColor x == false) = l.filter (fun x => !sqColor x) := by
      intro l; induction l with
      | nil => rfl
      | cons x r ihr =>
        have hx : (sqColor x == false) = !sqColor x := by cases sqColor x <;> rfl
        change (match sqColor x == false with | true => x :: _ | false => _) =
               (match !sqColor x with | true => x :: _ | false => _)
        rw [hx, ihr]
    cases hca : sqColor a with
    | true =>
      have hL' : ((a :: t).filter sqColor).length = Lt + 1 := by
        rw [List.filter_cons, hca]; rfl
      have hD' : ((a :: t).filter (fun q => !sqColor q)).length = Dt := by
        rw [List.filter_cons, hca]; rfl
      rw [hca] at hF hT
      have hnt : (!true) = false := rfl
      rw [hnt] at hT
      rw [hfT] at hF
      rw [hfF] at hT
      dsimp only
      rw [hL', hD', hF, hT, choose_two_succ Lt, Nat.add_assoc, Nat.succ_mul, Nat.add_comm Dt]
      exact ⟨rfl, rfl⟩
    | false =>
      have hL' : ((a :: t).filter sqColor).length = Lt := by
        rw [List.filter_cons, hca]; rfl
      have hD' : ((a :: t).filter (fun q => !sqColor q)).length = Dt + 1 := by
        rw [List.filter_cons, hca]; rfl
      rw [hca] at hF hT
      have hnf : (!false) = true := rfl
      rw [hnf] at hT
      rw [hfF] at hF
      rw [hfT] at hT
      dsimp only
      rw [hL', hD', hF, hT, choose_two_succ Dt, Nat.add_left_comm Dt, Nat.mul_succ, Nat.add_comm Lt]
      exact ⟨rfl, rfl⟩

/-- Exact non-`bkCheckSqs` available squares of a `C0Frame` (used for the `(2, 0)` slice). -/
def availNoBkChk (fr : C0Frame) : List Sq :=
  Sq.all.filter (fun q => !frameOcc fr q && !isBkChk fr q)

private theorem availNoBkChk_count_mod2_helpers :
    (∀ L D : Nat, L + D = 33 → (choose L 2 + choose D 2) % 2 = 0 ∧ (L * D) % 2 = 0) ∧
    (∀ L D : Nat, L + D = 34 →
      ((choose L 2 + choose D 2) % 2 = if L % 2 = 0 then 1 else 0) ∧
      ((L * D) % 2 = if L % 2 = 0 then 0 else 1)) ∧
    (∀ L D : Nat, L + D = 35 → (choose L 2 + choose D 2) % 2 = 1 ∧ (L * D) % 2 = 0) := by
  have hAux : ∀ (M : Nat) (hM : M = 33 ∨ M = 34 ∨ M = 35) (L D : Nat), L + D = M →
      (M = 33 → (choose L 2 + choose D 2) % 2 = 0 ∧ (L * D) % 2 = 0) ∧
      (M = 34 → ((choose L 2 + choose D 2) % 2 = if L % 2 = 0 then 1 else 0) ∧
                ((L * D) % 2 = if L % 2 = 0 then 0 else 1)) ∧
      (M = 35 → (choose L 2 + choose D 2) % 2 = 1 ∧ (L * D) % 2 = 0) := by
    intro M hM L D hsum
    have hLmod : L % 4 < 4 := Nat.mod_lt L (by decide)
    -- Pure `choose_mod2_2` arithmetic on `L % 4` and `D = M - L`!
    have hD : D = M - L := by rw [← hsum, Nat.add_sub_cancel_left]
    have hLle : L ≤ M := hsum ▸ Nat.le_add_right L D
    have hCheck : ∀ (m : Nat), m ≤ 35 →
        (∀ l ≤ m,
          (m = 33 → (choose l 2 + choose (m - l) 2) % 2 = 0 ∧ (l * (m - l)) % 2 = 0) ∧
          (m = 34 → ((choose l 2 + choose (m - l) 2) % 2 = if l % 2 = 0 then 1 else 0) ∧
                    ((l * (m - l)) % 2 = if l % 2 = 0 then 0 else 1)) ∧
          (m = 35 → (choose l 2 + choose (m - l) 2) % 2 = 1 ∧ (l * (m - l)) % 2 = 0)) := by
      intro m hm l hl
      have h33 : m = 33 → (choose l 2 + choose (m - l) 2) % 2 = 0 ∧ (l * (m - l)) % 2 = 0 := by
        intro heq; subst heq
        have hlt : l < 34 := Nat.lt_succ_of_le hl
        have hf : ∀ i : Fin 34, (choose i.val 2 + choose (33 - i.val) 2) % 2 = 0 ∧ (i.val * (33 - i.val)) % 2 = 0 := by decide
        exact hf ⟨l, hlt⟩
      have h34 : m = 34 → ((choose l 2 + choose (m - l) 2) % 2 = if l % 2 = 0 then 1 else 0) ∧
                          ((l * (m - l)) % 2 = if l % 2 = 0 then 0 else 1) := by
        intro heq; subst heq
        have hlt : l < 35 := Nat.lt_succ_of_le hl
        have hf : ∀ i : Fin 35,
            ((choose i.val 2 + choose (34 - i.val) 2) % 2 = if i.val % 2 = 0 then 1 else 0) ∧
            ((i.val * (34 - i.val)) % 2 = if i.val % 2 = 0 then 0 else 1) := by decide
        exact hf ⟨l, hlt⟩
      have h35 : m = 35 → (choose l 2 + choose (m - l) 2) % 2 = 1 ∧ (l * (m - l)) % 2 = 0 := by
        intro heq; subst heq
        have hlt : l < 36 := Nat.lt_succ_of_le hl
        have hf : ∀ i : Fin 36, (choose i.val 2 + choose (35 - i.val) 2) % 2 = 1 ∧ (i.val * (35 - i.val)) % 2 = 0 := by decide
        exact hf ⟨l, hlt⟩
      exact ⟨h33, h34, h35⟩
    have hmle : M ≤ 35 := by
      rcases hM with rfl | rfl | rfl <;> decide
    rw [hD]
    exact hCheck M hmle L hLle
  exact ⟨fun L D h => (hAux 33 (Or.inl rfl) L D h).1 rfl,
         fun L D h => (hAux 34 (Or.inr (Or.inl rfl)) L D h).2.1 rfl,
         fun L D h => (hAux 35 (Or.inr (Or.inr rfl)) L D h).2.2 rfl⟩

/-- Exact per-frame square-count invariant for every `(2, 0)` frame (`cW = 1, cB = 0, tW = 0, tB = 1`). -/
private theorem length_filter_split_zero {α : Type} (l : List α) (p q : α → Bool) :
    (l.filter p).length =
      (l.filter (fun x => p x && q x)).length + (l.filter (fun x => p x && !q x)).length := by
  induction l with
  | nil => rfl
  | cons a t ih =>
    cases hp : p a with
    | false =>
      rw [List.filter_cons, List.filter_cons, List.filter_cons, hp, Bool.false_and, Bool.false_and,
          ite_neg (by decide), ite_neg (by decide), ite_neg (by decide)]
      exact ih
    | true =>
      cases hq : q a with
      | true =>
        have hnt : (!true) = false := rfl
        rw [List.filter_cons, List.filter_cons, List.filter_cons, hp, hq, hnt, Bool.true_and, Bool.true_and,
            ite_pos rfl, ite_pos rfl, ite_neg (by decide), List.length_cons, List.length_cons, ih, Nat.succ_add]
      | false =>
        have hnf : (!false) = true := rfl
        rw [List.filter_cons, List.filter_cons, List.filter_cons, hp, hq, hnf, Bool.true_and, Bool.true_and,
            ite_pos rfl, ite_neg (by decide), ite_pos rfl, List.length_cons, List.length_cons, ih, Nat.add_assoc]

private def wingOccCount (w : WingState) : Nat :=
  match w with
  | .homeCorner => 2 | .homeAdj => 2 | .pushCorner => 2 | .pushAdj => 2 | .pushHome => 2
  | .sealW => 3 | .sealB => 3

private def qkOccCount (qk : QKState) : Nat :=
  match qk with | .qAlive => 2 | .qDeadKe => 1 | .qDeadKd => 1

private theorem availNoBkChk_length_of_20 (fr : C0Frame)
    (h20 : fr.valid = true ∧ fr.fW = 2 ∧ fr.fB = 0) :
    let L := ((availNoBkChk fr).filter sqColor).length
    let D := ((availNoBkChk fr).filter (fun q => !sqColor q)).length
    L + D = (if fr.qkW == .qAlive then 0 else 1) + (if fr.qkB == .qAlive then 0 else 1) + 33 := by
  -- Decompose `frameOcc` by disjointness of fixed/qk/wing/bkChk regions!
  -- Wait: `fr.fW = 2 ∧ fr.fB = 0` holds iff `(wA = sealB ∧ wH unsealed) ∨ (wH = sealB ∧ wA unsealed)`
  -- AND `bA, bH` unsealed!
  -- Let's compute exact occupied Light & Dark counts per component!
  have hAdd : ∀ l : List Sq, (l.filter sqColor).length + (l.filter (fun q => !sqColor q)).length = l.length := by
    intro l
    induction l with
    | nil => rfl
    | cons a t ih =>
      cases hca : sqColor a with
      | true =>
        have hnt : (!true) = false := rfl
        rw [List.filter_cons, List.filter_cons, hca, hnt, ite_pos rfl, ite_neg (by decide),
            List.length_cons, List.length_cons, Nat.add_right_comm, ih]
      | false =>
        have hnf : (!false) = true := rfl
        rw [List.filter_cons, List.filter_cons, hca, hnf, ite_neg (by decide), ite_pos rfl,
            List.length_cons, List.length_cons, ← Nat.add_assoc, ih]
  dsimp only
  rw [hAdd (availNoBkChk fr)]
  -- Exact count of occupied squares + 2 `bkCheckSqs` = `64 - avail.length`!
  -- Because the 7 regions (`alwaysFixed`, `qkW`, `qkB`, `wA`, `wH`, `bA`, `bH`, `bkCheckSqs`) are pairwise disjoint
  -- on every valid frame!
  have hPart : ∀ (p : Sq → Bool),
      (Sq.all.filter (fun q => !p q)).length + (Sq.all.filter p).length = 64 := by
    intro p
    have h := length_filter_split_zero Sq.all (fun _ => true) p
    have htr : ∀ (l : List Sq) (q : Sq → Bool), l.filter (fun x => true && q x) = l.filter q := by
      intro l q; simp only [Bool.true_and]
    have hall : (Sq.all.filter (fun _ => true)).length = 64 := by
      have h1 : Sq.all.filter (fun _ => true) = Sq.all := by decide
      rw [h1]; exact Sq.all_length
    rw [hall, htr, htr, Nat.add_comm] at h
    exact h.symm
  have hOccLen : (Sq.all.filter (fun q => frameOcc fr q || isBkChk fr q)).length =
      18 + qkOccCount fr.qkW + qkOccCount fr.qkB +
      wingOccCount fr.wA + wingOccCount fr.wH + wingOccCount fr.bA + wingOccCount fr.bH := by
    -- Sum of 8 disjoint boolean masks over `Sq.all`:
    have hSum8 : ∀ (l : List Sq) (p1 p2 p3 p4 p5 p6 p7 p8 : Sq → Bool),
        (∀ q, q ∈ l →
          (if p1 q then 1 else 0) + (if p2 q then 1 else 0) + (if p3 q then 1 else 0) +
          (if p4 q then 1 else 0) + (if p5 q then 1 else 0) + (if p6 q then 1 else 0) +
          (if p7 q then 1 else 0) + (if p8 q then 1 else 0) =
          if (p1 q || p2 q || p3 q || p4 q || p5 q || p6 q || p7 q || p8 q) then 1 else 0) →
        (l.filter (fun q => p1 q || p2 q || p3 q || p4 q || p5 q || p6 q || p7 q || p8 q)).length =
          (l.filter p1).length + (l.filter p2).length + (l.filter p3).length + (l.filter p4).length +
          (l.filter p5).length + (l.filter p6).length + (l.filter p7).length + (l.filter p8).length := by
      intro l p1 p2 p3 p4 p5 p6 p7 p8 hdisj
      induction l with
      | nil => rfl
      | cons a t ih =>
        have ha := hdisj a (List.Mem.head t)
        have iht := ih (fun q hq => hdisj q (List.Mem.tail a hq))
        have hstep : ∀ (f : Sq → Bool), ((a :: t).filter f).length = (if f a then 1 else 0) + (t.filter f).length := by
          intro f; cases hf : f a with
          | true => rw [List.filter_cons, hf, ite_pos rfl, ite_pos rfl, List.length_cons, Nat.add_comm]
          | false => rw [List.filter_cons, hf, ite_neg (by decide), ite_neg (by decide), Nat.zero_add]
        rw [hstep, hstep, hstep, hstep, hstep, hstep, hstep, hstep, hstep, iht, ← ha]
        generalize (if p1 a then 1 else 0) = a1; generalize (if p2 a then 1 else 0) = a2
        generalize (if p3 a then 1 else 0) = a3; generalize (if p4 a then 1 else 0) = a4
        generalize (if p5 a then 1 else 0) = a5; generalize (if p6 a then 1 else 0) = a6
        generalize (if p7 a then 1 else 0) = a7; generalize (if p8 a then 1 else 0) = a8
        generalize (t.filter p1).length = b1; generalize (t.filter p2).length = b2
        generalize (t.filter p3).length = b3; generalize (t.filter p4).length = b4
        generalize (t.filter p5).length = b5; generalize (t.filter p6).length = b6
        generalize (t.filter p7).length = b7; generalize (t.filter p8).length = b8
        -- Pure commutative-associative rearrangement of 8 pairs:
        have h2 : ∀ x1 y1 x2 y2 : Nat, (x1 + x2) + (y1 + y2) = (x1 + y1) + (x2 + y2) := fun x1 y1 x2 y2 => by
          rw [Nat.add_assoc, Nat.add_left_comm x2 y1, ← Nat.add_assoc]
        calc
          a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + (b1 + b2 + b3 + b4 + b5 + b6 + b7 + b8)
              = (a1 + a2 + a3 + a4 + a5 + a6 + a7 + (b1 + b2 + b3 + b4 + b5 + b6 + b7)) + (a8 + b8) := h2 _ _ _ _
          _   = (a1 + a2 + a3 + a4 + a5 + a6 + (b1 + b2 + b3 + b4 + b5 + b6)) + (a7 + b7) + (a8 + b8) := by
                  rw [h2 (a1 + a2 + a3 + a4 + a5 + a6)]
          _   = (a1 + a2 + a3 + a4 + a5 + (b1 + b2 + b3 + b4 + b5)) + (a6 + b6) + (a7 + b7) + (a8 + b8) := by
                  rw [h2 (a1 + a2 + a3 + a4 + a5)]
          _   = (a1 + a2 + a3 + a4 + (b1 + b2 + b3 + b4)) + (a5 + b5) + (a6 + b6) + (a7 + b7) + (a8 + b8) := by
                  rw [h2 (a1 + a2 + a3 + a4)]
          _   = (a1 + a2 + a3 + (b1 + b2 + b3)) + (a4 + b4) + (a5 + b5) + (a6 + b6) + (a7 + b7) + (a8 + b8) := by
                  rw [h2 (a1 + a2 + a3)]
          _   = (a1 + a2 + (b1 + b2)) + (a3 + b3) + (a4 + b4) + (a5 + b5) + (a6 + b6) + (a7 + b7) + (a8 + b8) := by
                  rw [h2 (a1 + a2)]
          _   = (a1 + b1) + (a2 + b2) + (a3 + b3) + (a4 + b4) + (a5 + b5) + (a6 + b6) + (a7 + b7) + (a8 + b8) := by
                  rw [h2 a1]
    -- Each component mask lives in its own disjoint square zone!
    have hdisj : ∀ q, q ∈ Sq.all →
        (if isAlwaysFixedSq q then 1 else 0) +
        (if qkOcc sqD1 sqE1 fr.qkW q then 1 else 0) +
        (if qkOcc sqD8 sqE8 fr.qkB q then 1 else 0) +
        (if wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA q then 1 else 0) +
        (if wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH q then 1 else 0) +
        (if wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA q then 1 else 0) +
        (if wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH q then 1 else 0) +
        (if isBkChk fr q then 1 else 0) =
        if (isAlwaysFixedSq q || qkOcc sqD1 sqE1 fr.qkW q || qkOcc sqD8 sqE8 fr.qkB q ||
            wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA q || wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH q ||
            wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA q || wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH q ||
            isBkChk fr q) then 1 else 0 := by
      intro q _
      -- Check by zone membership (each of the 8 predicates implies membership in a pairwise-disjoint zone!)
      have hz : ∀ (b1 b2 b3 b4 b5 b6 b7 b8 : Bool),
          (b1 = true → b2 = false ∧ b3 = false ∧ b4 = false ∧ b5 = false ∧ b6 = false ∧ b7 = false ∧ b8 = false) →
          (b2 = true → b3 = false ∧ b4 = false ∧ b5 = false ∧ b6 = false ∧ b7 = false ∧ b8 = false) →
          (b3 = true → b4 = false ∧ b5 = false ∧ b6 = false ∧ b7 = false ∧ b8 = false) →
          (b4 = true → b5 = false ∧ b6 = false ∧ b7 = false ∧ b8 = false) →
          (b5 = true → b6 = false ∧ b7 = false ∧ b8 = false) →
          (b6 = true → b7 = false ∧ b8 = false) →
          (b7 = true → b8 = false) →
          (if b1 then 1 else 0) + (if b2 then 1 else 0) + (if b3 then 1 else 0) +
          (if b4 then 1 else 0) + (if b5 then 1 else 0) + (if b6 then 1 else 0) +
          (if b7 then 1 else 0) + (if b8 then 1 else 0) =
          if (b1 || b2 || b3 || b4 || b5 || b6 || b7 || b8) then 1 else 0 := by
        intro b1 b2 b3 b4 b5 b6 b7 b8 h1 h2 h3 h4 h5 h6 h7
        cases b1
        · cases b2
          · cases b3
            · cases b4
              · cases b5
                · cases b6
                  · cases b7
                    · cases b8 <;> rfl
                    · rw [h7 rfl]; rfl
                  · rcases h6 rfl with ⟨h67, h68⟩; rw [h67, h68]; rfl
                · rcases h5 rfl with ⟨h56, h57, h58⟩; rw [h56, h57, h58]; rfl
              · rcases h4 rfl with ⟨h45, h46, h47, h48⟩; rw [h45, h46, h47, h48]; rfl
            · rcases h3 rfl with ⟨h34, h35, h36, h37, h38⟩; rw [h34, h35, h36, h37, h38]; rfl
          · rcases h2 rfl with ⟨h23, h24, h25, h26, h27, h28⟩; rw [h23, h24, h25, h26, h27, h28]; rfl
        · rcases h1 rfl with ⟨h12, h13, h14, h15, h16, h17, h18⟩; rw [h12, h13, h14, h15, h16, h17, h18]; rfl
      -- Bounding masks independent of `fr`:
      have h_qkW : qkOcc sqD1 sqE1 fr.qkW q = true → q = sqD1 ∨ q = sqE1 := by
        cases fr.qkW <;> unfold qkOcc <;> intro h
        · cases h1 : (q == sqD1) with | true => exact Or.inl (eq_of_beq h1) | false => rw [h1] at h; exact Or.inr (eq_of_beq h)
        · exact Or.inr (eq_of_beq h)
        · exact Or.inl (eq_of_beq h)
      have h_qkB : qkOcc sqD8 sqE8 fr.qkB q = true → q = sqD8 ∨ q = sqE8 := by
        cases fr.qkB <;> unfold qkOcc <;> intro h
        · cases h1 : (q == sqD8) with | true => exact Or.inl (eq_of_beq h1) | false => rw [h1] at h; exact Or.inr (eq_of_beq h)
        · exact Or.inr (eq_of_beq h)
        · exact Or.inl (eq_of_beq h)
      have h_w : ∀ c a ph pp ps (w : WingState), wingOcc c a ph pp ps w q = true →
          q = c ∨ q = a ∨ q = ph ∨ q = pp ∨ q = ps := by
        intro c a ph pp ps w; cases w <;> unfold wingOcc <;> intro h
        · cases h1 : (q == c) with | true => exact Or.inl (eq_of_beq h1) | false => rw [h1] at h; exact Or.inr (Or.inr (Or.inl (eq_of_beq h)))
        · cases h1 : (q == a) with | true => exact Or.inr (Or.inl (eq_of_beq h1)) | false => rw [h1] at h; exact Or.inr (Or.inr (Or.inl (eq_of_beq h)))
        · cases h1 : (q == c) with | true => exact Or.inl (eq_of_beq h1) | false => rw [h1] at h; exact Or.inr (Or.inr (Or.inr (Or.inl (eq_of_beq h))))
        · cases h1 : (q == a) with | true => exact Or.inr (Or.inl (eq_of_beq h1)) | false => rw [h1] at h; exact Or.inr (Or.inr (Or.inr (Or.inl (eq_of_beq h))))
        · cases h1 : (q == ph) with | true => exact Or.inr (Or.inr (Or.inl (eq_of_beq h1))) | false => rw [h1] at h; exact Or.inr (Or.inr (Or.inr (Or.inl (eq_of_beq h))))
        · cases h1 : (q == c) with | true => exact Or.inl (eq_of_beq h1) | false =>
          rw [h1] at h; cases h2 : (q == a) with | true => exact Or.inr (Or.inl (eq_of_beq h2)) | false =>
          rw [h2] at h; exact Or.inr (Or.inr (Or.inr (Or.inr (eq_of_beq h))))
        · cases h1 : (q == c) with | true => exact Or.inl (eq_of_beq h1) | false =>
          rw [h1] at h; cases h2 : (q == a) with | true => exact Or.inr (Or.inl (eq_of_beq h2)) | false =>
          rw [h2] at h; exact Or.inr (Or.inr (Or.inr (Or.inr (eq_of_beq h))))
      have h_bk : isBkChk fr q = true → q = sqC6 ∨ q = sqD6 ∨ q = sqE6 ∨ q = sqF6 := by
        unfold isBkChk bkCheckSqs; cases fr.qkB <;> intro h
        · change (q == sqD6 || q == sqF6) = true at h
          cases h1 : (q == sqD6) with | true => exact Or.inr (Or.inl (eq_of_beq h1)) | false => rw [h1] at h; exact Or.inr (Or.inr (Or.inr (eq_of_beq h)))
        · change (q == sqD6 || q == sqF6) = true at h
          cases h1 : (q == sqD6) with | true => exact Or.inr (Or.inl (eq_of_beq h1)) | false => rw [h1] at h; exact Or.inr (Or.inr (Or.inr (eq_of_beq h)))
        · change (q == sqC6 || q == sqE6) = true at h
          cases h1 : (q == sqC6) with | true => exact Or.inl (eq_of_beq h1) | false => rw [h1] at h; exact Or.inr (Or.inr (Or.inl (eq_of_beq h)))
      have h_not : ∀ (b : Bool), (b = true → False) → b = false := fun b h => by cases b with | false => rfl | true => exact False.elim (h rfl)
      apply hz
      · intro h1
        refine ⟨h_not _ (fun h => by rcases h_qkW h with rfl | rfl <;> cases h1),
                h_not _ (fun h => by rcases h_qkB h with rfl | rfl <;> cases h1),
                h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with rfl | rfl | rfl | rfl | rfl <;> cases h1),
                h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with rfl | rfl | rfl | rfl | rfl <;> cases h1),
                h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with rfl | rfl | rfl | rfl | rfl <;> cases h1),
                h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with rfl | rfl | rfl | rfl | rfl <;> cases h1),
                h_not _ (fun h => by rcases h_bk h with rfl | rfl | rfl | rfl <;> cases h1)⟩
      · intro h2; rcases h_qkW h2 with rfl | rfl
        · refine ⟨h_not _ (fun h => by rcases h_qkB h with h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_bk h with h | h | h | h <;> cases h)⟩
        · refine ⟨h_not _ (fun h => by rcases h_qkB h with h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_bk h with h | h | h | h <;> cases h)⟩
      · intro h3; rcases h_qkB h3 with rfl | rfl
        · refine ⟨h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_bk h with h | h | h | h <;> cases h)⟩
        · refine ⟨h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
                  h_not _ (fun h => by rcases h_bk h with h | h | h | h <;> cases h)⟩
      · intro h4; rcases h_w _ _ _ _ _ _ h4 with rfl | rfl | rfl | rfl | rfl <;>
        exact ⟨h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
               h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
               h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
               h_not _ (fun h => by rcases h_bk h with h | h | h | h <;> cases h)⟩
      · intro h5; rcases h_w _ _ _ _ _ _ h5 with rfl | rfl | rfl | rfl | rfl <;>
        exact ⟨h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
               h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
               h_not _ (fun h => by rcases h_bk h with h | h | h | h <;> cases h)⟩
      · intro h6; rcases h_w _ _ _ _ _ _ h6 with rfl | rfl | rfl | rfl | rfl <;>
        exact ⟨h_not _ (fun h => by rcases h_w _ _ _ _ _ _ h with h | h | h | h | h <;> cases h),
               h_not _ (fun h => by rcases h_bk h with h | h | h | h <;> cases h)⟩
      · intro h7; rcases h_w _ _ _ _ _ _ h7 with rfl | rfl | rfl | rfl | rfl <;>
        exact h_not _ (fun h => by rcases h_bk h with h | h | h | h <;> cases h)
    have hEq := hSum8 Sq.all isAlwaysFixedSq (qkOcc sqD1 sqE1 fr.qkW) (qkOcc sqD8 sqE8 fr.qkB)
      (wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA) (wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH)
      (wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA) (wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH)
      (isBkChk fr) hdisj
    change (Sq.all.filter (fun q =>
      isAlwaysFixedSq q || qkOcc sqD1 sqE1 fr.qkW q || qkOcc sqD8 sqE8 fr.qkB q ||
      wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA q || wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH q ||
      wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA q || wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH q ||
      isBkChk fr q)).length = _
    rw [hEq]
    have hFix16 : (Sq.all.filter isAlwaysFixedSq).length = 16 := by decide
    have hBk2 : (Sq.all.filter (isBkChk fr)).length = 2 := by
      unfold isBkChk bkCheckSqs; cases fr.qkB <;> decide
    have hQW : (Sq.all.filter (qkOcc sqD1 sqE1 fr.qkW)).length = qkOccCount fr.qkW := by
      cases fr.qkW <;> decide
    have hQB : (Sq.all.filter (qkOcc sqD8 sqE8 fr.qkB)).length = qkOccCount fr.qkB := by
      cases fr.qkB <;> decide
    have hWA : (Sq.all.filter (wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA)).length = wingOccCount fr.wA := by
      cases fr.wA <;> decide
    have hWH : (Sq.all.filter (wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH)).length = wingOccCount fr.wH := by
      cases fr.wH <;> decide
    have hBA : (Sq.all.filter (wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA)).length = wingOccCount fr.bA := by
      cases fr.bA <;> decide
    have hBH : (Sq.all.filter (wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH)).length = wingOccCount fr.bH := by
      cases fr.bH <;> decide
    rw [hFix16, hBk2, hQW, hQB, hWA, hWH, hBA, hBH]
    rw [Nat.add_comm _ 2]
    simp only [Nat.add_assoc]
    rw [← Nat.add_assoc 2 16]
  have hDeM : availNoBkChk fr = Sq.all.filter (fun q => !(frameOcc fr q || isBkChk fr q)) := by
    unfold availNoBkChk
    have haux : ∀ l : List Sq, l.filter (fun q => !frameOcc fr q && !isBkChk fr q) =
        l.filter (fun q => !(frameOcc fr q || isBkChk fr q)) := by
      intro l; induction l with
      | nil => rfl
      | cons a t ih =>
        have ha : (!frameOcc fr a && !isBkChk fr a) = !(frameOcc fr a || isBkChk fr a) := by
          cases frameOcc fr a <;> cases isBkChk fr a <;> rfl
        change (match !frameOcc fr a && !isBkChk fr a with | true => a :: _ | false => _) =
               (match !(frameOcc fr a || isBkChk fr a) with | true => a :: _ | false => _)
        rw [ha, ih]
    exact haux Sq.all
  have hSeals1 : wingOccCount fr.wA + wingOccCount fr.wH + wingOccCount fr.bA + wingOccCount fr.bH = 9 := by
    have hWsum := C0Frame.fW_add_fB_of_valid fr h20.1
    rw [h20.2.1, h20.2.2] at hWsum
    have hc1 : fr.cW + fr.cB = 1 := by
      have h2 : 2 * (fr.cW + fr.cB) = 2 := by
        have h1 : 2 + 2 * (fr.cW + fr.cB) = 2 + 2 := hWsum
        exact Nat.add_left_cancel h1
      have hdiv := congrArg (· / 2) h2
      rw [Nat.mul_div_right _ (by decide : 0 < 2)] at hdiv
      exact hdiv
    have hwC : ∀ w : WingState, wingOccCount w = 2 + b2n w.isSealed := fun w => by cases w <;> rfl
    rw [hwC, hwC, hwC, hwC]
    unfold C0Frame.cW C0Frame.cB at hc1
    generalize b2n fr.wA.isSealed = s1 at hc1 ⊢
    generalize b2n fr.wH.isSealed = s2 at hc1 ⊢
    generalize b2n fr.bA.isSealed = s3 at hc1 ⊢
    generalize b2n fr.bH.isSealed = s4 at hc1 ⊢
    calc
      2 + s1 + (2 + s2) + (2 + s3) + (2 + s4)
          = 8 + ((s1 + s2) + (s3 + s4)) := by
              calc
                2 + s1 + (2 + s2) + (2 + s3) + (2 + s4)
                    = (2 + 2 + (s1 + s2)) + (2 + 2 + (s3 + s4)) := by
                        rw [Nat.add_assoc 2 s1, Nat.add_left_comm s1 2, ← Nat.add_assoc 2 2,
                            Nat.add_assoc (2 + 2 + (s1 + s2)) (2 + s3) (2 + s4),
                            Nat.add_assoc 2 s3, Nat.add_left_comm s3 2, ← Nat.add_assoc 2 2]
                _   = 8 + ((s1 + s2) + (s3 + s4)) := by
                        rw [Nat.add_assoc (2 + 2) (s1 + s2), Nat.add_left_comm (s1 + s2) (2 + 2),
                            ← Nat.add_assoc (2 + 2) (2 + 2)]
      _   = 9 := by rw [hc1]
  have hTot := hPart (fun q => frameOcc fr q || isBkChk fr q)
  rw [← hDeM, hOccLen] at hTot
  have hAssoc :
      18 + qkOccCount fr.qkW + qkOccCount fr.qkB +
      wingOccCount fr.wA + wingOccCount fr.wH + wingOccCount fr.bA + wingOccCount fr.bH =
      27 + qkOccCount fr.qkW + qkOccCount fr.qkB := by
    have hr :
        18 + qkOccCount fr.qkW + qkOccCount fr.qkB +
        wingOccCount fr.wA + wingOccCount fr.wH + wingOccCount fr.bA + wingOccCount fr.bH =
        (18 + (wingOccCount fr.wA + wingOccCount fr.wH + wingOccCount fr.bA + wingOccCount fr.bH)) +
        qkOccCount fr.qkW + qkOccCount fr.qkB := by
      generalize qkOccCount fr.qkW = q1; generalize qkOccCount fr.qkB = q2
      generalize wingOccCount fr.wA = w1; generalize wingOccCount fr.wH = w2
      generalize wingOccCount fr.bA = w3; generalize wingOccCount fr.bH = w4
      simp only [Nat.add_assoc]
      apply congrArg (18 + ·)
      rw [← Nat.add_assoc q1 q2, Nat.add_comm (q1 + q2)]
      simp only [Nat.add_assoc]
    rw [hr, hSeals1]
  rw [hAssoc] at hTot
  have hq : ∀ qk : QKState, (if qk == .qAlive then 0 else 1) + qkOccCount qk = 2 := by
    intro qk; cases qk <;> rfl
  have hRHS :
      ((if fr.qkW == .qAlive then 0 else 1) + (if fr.qkB == .qAlive then 0 else 1) + 33) +
      (27 + qkOccCount fr.qkW + qkOccCount fr.qkB) = 64 := by
    cases fr.qkW <;> cases fr.qkB <;> rfl
  rw [← hRHS] at hTot
  exact Nat.add_right_cancel hTot

/-- Exact count of check-free `(2, 0)` states on a fixed frame `fr` at side-to-move `stm`. -/
private def countFrame20 (fr : C0Frame) (stm : Color) : Nat :=
  let L := ((availNoBkChk fr).filter sqColor).length
  let D := ((availNoBkChk fr).filter (fun q => !sqColor q)).length
  let needPar := xor (xor (baseMW fr) (baseMB fr)) (stm == .black)
  if needPar then L * D else choose L 2 + choose D 2

private theorem cardP_frame20_eq (fr : C0Frame) (stm : Color)
    (h20 : fr.valid = true ∧ fr.fW = 2 ∧ fr.fB = 0) :
    cardP finiteTypeC0State
      (fun s => C0Legal s ∧ C0CheckFree s ∧ s.fr = fr ∧ s.stm = stm) =
    countFrame20 fr stm := by
  let needPar := xor (xor (baseMW fr) (baseMB fr)) (stm == .black)
  let Ffull := finiteTypeProd (finiteTypeProd finiteTypeC0Frame finiteTypeColor)
                              (finiteTypeProd finiteTypeKnightSet finiteTypeKnightSet)
  unfold finiteTypeC0State
  rw [cardP_ofEquiv]
  have hEq :
      cardP Ffull (fun x =>
        let s : C0State := ⟨x.1.1, x.2.1, x.2.2, x.1.2⟩
        C0Legal s ∧ C0CheckFree s ∧ s.fr = fr ∧ s.stm = stm) =
      cardP Ffull (fun x =>
        (x.1.1 = fr ∧ x.1.2 = stm) ∧
        (PairInList (availNoBkChk fr) needPar x.2.1 ∧ x.2.2 = .zero)) := by
    apply cardP_congr_iff Ffull
    intro ⟨⟨fr', stm'⟩, ⟨wK, bK⟩⟩
    constructor
    · rintro ⟨⟨⟨_, hfw, hfb, hwocc, _, _⟩, hpar, _⟩, hcf, hfrEq, hstmEq⟩
      dsimp only at hfrEq hstmEq
      subst fr'; subst stm'
      have hb0 : bK = .zero := by
        cases bK with
        | zero => rfl
        | one _ => rw [h20.2.2] at hfb; cases hfb
        | two _ _ _ => rw [h20.2.2] at hfb; cases hfb
      have hpW : wK.colorParity = needPar := by
        unfold mW mB at hpar; dsimp only at hpar
        rw [hb0] at hpar
        change xor (xor (baseMW fr) wK.colorParity) (xor (baseMB fr) false) = (stm == .black) at hpar
        dsimp only [needPar]
        cases h1 : baseMW fr <;> cases h2 : baseMB fr <;> cases h3 : wK.colorParity <;> cases h4 : (stm == .black) <;>
          rw [h1, h2, h3, h4] at hpar <;> first | rfl | cases hpar
      refine ⟨⟨rfl, rfl⟩, ⟨⟨hfw.trans h20.2.1, hpW, ?_⟩, hb0⟩⟩
      intro q hq hmq
      unfold availNoBkChk
      refine List.mem_filter.mpr ⟨hq, ?_⟩
      have ho : frameOcc fr q = false := hwocc q hq hmq
      have hnbk : isBkChk fr q = false := by
        unfold isBkChk
        have h1 : (q == (bkCheckSqs fr).1) = false := by
          cases hq1 : (q == (bkCheckSqs fr).1) with
          | false => rfl
          | true =>
            have := eq_of_beq hq1; subst this
            rw [hcf.1] at hmq; cases hmq
        have h2 : (q == (bkCheckSqs fr).2) = false := by
          cases hq2 : (q == (bkCheckSqs fr).2) with
          | false => rfl
          | true =>
            have := eq_of_beq hq2; subst this
            rw [hcf.2.1] at hmq; cases hmq
        rw [h1, h2]; rfl
      rw [ho, hnbk]; rfl
    · rintro ⟨⟨hfrEq, hstmEq⟩, ⟨⟨hw2, hwp, hmem⟩, hb0⟩⟩
      dsimp only at hfrEq hstmEq hb0
      subst fr'; subst stm'; subst bK
      have hwocc : ∀ q, q ∈ Sq.all → wK.mem q = true → frameOcc fr q = false := by
        intro q hq hmq
        have hflt := (List.mem_filter.mp (hmem q hq hmq)).2
        cases ho : frameOcc fr q with
        | false => rfl
        | true => rw [ho] at hflt; cases hflt
      have hnbk1 : wK.mem (bkCheckSqs fr).1 = false := by
        cases hq1 : wK.mem (bkCheckSqs fr).1 with
        | false => rfl
        | true =>
          have hflt := (List.mem_filter.mp (hmem _ (Sq.mem_all _) hq1)).2
          have hb : isBkChk fr (bkCheckSqs fr).1 = true := by unfold isBkChk; simp
          rw [hb] at hflt; cases ho : frameOcc fr (bkCheckSqs fr).1 <;> rw [ho] at hflt <;> cases hflt
      have hnbk2 : wK.mem (bkCheckSqs fr).2 = false := by
        cases hq2 : wK.mem (bkCheckSqs fr).2 with
        | false => rfl
        | true =>
          have hflt := (List.mem_filter.mp (hmem _ (Sq.mem_all _) hq2)).2
          have hb : isBkChk fr (bkCheckSqs fr).2 = true := by unfold isBkChk; simp
          rw [hb] at hflt; cases ho : frameOcc fr (bkCheckSqs fr).2 <;> rw [ho] at hflt <;> cases hflt
      have hpar : xor (mW ⟨fr, wK, .zero, stm⟩) (mB ⟨fr, wK, .zero, stm⟩) = (stm == .black) := by
        unfold mW mB; dsimp only
        rw [hwp]; dsimp only [needPar]
        cases baseMW fr <;> cases baseMB fr <;> cases (stm == .black) <;> rfl
      refine ⟨⟨⟨h20.1, hw2.trans h20.2.1.symm, h20.2.2.symm, hwocc,
                (fun _ _ h => by cases h), (fun _ _ ⟨_, h⟩ => by cases h)⟩, hpar, ?_⟩,
              ⟨hnbk1, hnbk2, rfl, rfl⟩, rfl, rfl⟩
      unfold C0CheckOk
      cases stm with
      | white => exact ⟨hnbk1, hnbk2, fun ⟨h, _⟩ => by cases h⟩
      | black => exact ⟨rfl, rfl, fun ⟨h, _⟩ => by rw [hnbk1] at h; cases h⟩
  rw [hEq]
  dsimp only [Ffull]
  rw [cardP_prod (finiteTypeProd finiteTypeC0Frame finiteTypeColor)
        (finiteTypeProd finiteTypeKnightSet finiteTypeKnightSet)
        (fun y => y.1 = fr ∧ y.2 = stm)
        (fun y => PairInList (availNoBkChk fr) needPar y.1 ∧ y.2 = .zero),
      cardP_prod finiteTypeC0Frame finiteTypeColor (fun f => f = fr) (fun c => c = stm),
      cardP_prod finiteTypeKnightSet finiteTypeKnightSet
        (PairInList (availNoBkChk fr) needPar) (fun k => k = .zero)]
  have h1 : cardP finiteTypeC0Frame (fun f => f = fr) = 1 := cardP_eq_one_of_unique _ _ fr (fun _ => Iff.rfl)
  have h2 : cardP finiteTypeColor (fun c => c = stm) = 1 := cardP_eq_one_of_unique _ _ stm (fun _ => Iff.rfl)
  have h3 : cardP finiteTypeKnightSet (fun k => k = .zero) = 1 := cardP_eq_one_of_unique _ _ .zero (fun _ => Iff.rfl)
  rw [h1, h2, h3, Nat.mul_one, Nat.one_mul, Nat.mul_one]
  have hnd : (availNoBkChk fr).Nodup := List.Pairwise.filter _ Sq.all_nodup
  have hex := cardP_pairInList_exact (availNoBkChk fr) hnd
  unfold countFrame20
  dsimp only
  change cardP finiteTypeKnightSet (PairInList (availNoBkChk fr) needPar) =
    if needPar = true then ((availNoBkChk fr).filter sqColor).length * ((availNoBkChk fr).filter (fun q => !sqColor q)).length
    else choose ((availNoBkChk fr).filter sqColor).length 2 + choose ((availNoBkChk fr).filter (fun q => !sqColor q)).length 2
  cases hnp : needPar with
  | true => rw [ite_pos rfl]; exact hex.2
  | false => rw [ite_neg (by decide)]; exact hex.1

private theorem availNoBkChk_light_flip_qkW (fr : C0Frame) (hq : fr.qkW = .qDeadKe) :
    let fr' := { fr with qkW := .qDeadKd }
    (((availNoBkChk fr').filter sqColor).length % 2 = 0 ↔
     ((availNoBkChk fr).filter sqColor).length % 2 = 1) := by
  -- Changing `qkW` from `qDeadKe` (`Ke1@e1`, `d1` Light free) to `qDeadKd` (`Kd1@d1`, `e1` Dark free)
  -- removes `d1` (Light) and adds `e1` (Dark), changing `L` by `-1`!
  dsimp only
  have hDiff : ∀ (l : List Sq), l.Nodup → sqD1 ∈ l → sqE1 ∈ l →
      ((l.filter (fun q => !frameOcc { fr with qkW := .qDeadKd } q && !isBkChk { fr with qkW := .qDeadKd } q)).filter sqColor).length + 1 =
      ((l.filter (fun q => !frameOcc fr q && !isBkChk fr q)).filter sqColor).length := by
    intro l hnd hd he
    have hEqRest : ∀ q, q ≠ sqD1 → q ≠ sqE1 →
        (!frameOcc { fr with qkW := .qDeadKd } q && !isBkChk { fr with qkW := .qDeadKd } q) =
        (!frameOcc fr q && !isBkChk fr q) := by
      intro q hnd1 hne1
      have hocc : frameOcc { fr with qkW := .qDeadKd } q = frameOcc fr q := by
        unfold frameOcc qkOcc; rw [hq]
        have h1 : (q == sqD1) = false := beq_eq_false_iff_ne.mpr hnd1
        have h2 : (q == sqE1) = false := beq_eq_false_iff_ne.mpr hne1
        rw [h1, h2]
      rw [hocc]; rfl
    have hd_fr : (!frameOcc fr sqD1 && !isBkChk fr sqD1) = true := by
      have h0 : isAlwaysFixedSq sqD1 = false := rfl
      have h1 : qkOcc sqD1 sqE1 fr.qkW sqD1 = false := by rw [hq]; rfl
      have h2 : qkOcc sqD8 sqE8 fr.qkB sqD1 = false := by cases fr.qkB <;> rfl
      have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA sqD1 = false := by cases fr.wA <;> rfl
      have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH sqD1 = false := by cases fr.wH <;> rfl
      have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA sqD1 = false := by cases fr.bA <;> rfl
      have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH sqD1 = false := by cases fr.bH <;> rfl
      have h7 : isBkChk fr sqD1 = false := by unfold isBkChk bkCheckSqs; cases fr.qkB <;> rfl
      unfold frameOcc; rw [h0, h1, h2, h3, h4, h5, h6, h7]; rfl
    have hd_fr' : (!frameOcc { fr with qkW := .qDeadKd } sqD1 && !isBkChk { fr with qkW := .qDeadKd } sqD1) = false := by
      unfold frameOcc qkOcc; simp
    have haux : ∀ (xs : List Sq), xs.Nodup →
        ((xs.filter (fun q => !frameOcc { fr with qkW := .qDeadKd } q && !isBkChk { fr with qkW := .qDeadKd } q)).filter sqColor).length +
        (if sqD1 ∈ xs then 1 else 0) =
        ((xs.filter (fun q => !frameOcc fr q && !isBkChk fr q)).filter sqColor).length := by
      intro xs
      induction xs with
      | nil => intro _; rfl
      | cons a rest ih =>
        intro hndxs
        have ⟨hanot, hndrest⟩ := nodup_cons_elim hndxs
        have ih' := ih hndrest
        by_cases had : a = sqD1
        · subst had
          have hnot : sqD1 ∉ rest := hanot
          have hhead : sqD1 ∈ sqD1 :: rest := List.Mem.head rest
          rw [ite_pos hhead]
          rw [ite_neg hnot, Nat.add_zero] at ih'
          have hstep1 : (((sqD1 :: rest).filter (fun q => !frameOcc { fr with qkW := .qDeadKd } q && !isBkChk { fr with qkW := .qDeadKd } q)).filter sqColor).length =
                        ((rest.filter (fun q => !frameOcc { fr with qkW := .qDeadKd } q && !isBkChk { fr with qkW := .qDeadKd } q)).filter sqColor).length := by
            rw [List.filter_cons, hd_fr', ite_neg (by decide)]
          have hstep2 : (((sqD1 :: rest).filter (fun q => !frameOcc fr q && !isBkChk fr q)).filter sqColor).length =
                        ((rest.filter (fun q => !frameOcc fr q && !isBkChk fr q)).filter sqColor).length + 1 := by
            rw [List.filter_cons, hd_fr, ite_pos rfl, List.filter_cons]; rfl
          rw [hstep1, hstep2, ih']
        · by_cases hae : a = sqE1
          · subst hae
            have hecol : sqColor sqE1 = false := rfl
            have hmem : (sqD1 ∈ sqE1 :: rest) ↔ (sqD1 ∈ rest) :=
              ⟨fun h => by cases mem_cons_elim h with | inl hEq => exact absurd hEq.symm had | inr hm => exact hm,
               fun h => List.Mem.tail _ h⟩
            have hite : (if sqD1 ∈ sqE1 :: rest then 1 else 0) = (if sqD1 ∈ rest then 1 else 0) := by
              by_cases hm : sqD1 ∈ rest
              · rw [ite_pos (hmem.mpr hm), ite_pos hm]
              · rw [ite_neg (fun h => hm (hmem.mp h)), ite_neg hm]
            rw [hite]
            have hf1 : ∀ p : Sq → Bool, (((sqE1 :: rest).filter p).filter sqColor).length =
                                        ((rest.filter p).filter sqColor).length := by
              intro p; cases hp : p sqE1 with
              | false => rw [List.filter_cons, hp, ite_neg (by decide)]
              | true => rw [List.filter_cons, hp, ite_pos rfl, List.filter_cons, hecol, ite_neg (by decide)]
            rw [hf1, hf1]; exact ih'
          · have hmem : (sqD1 ∈ a :: rest) ↔ (sqD1 ∈ rest) :=
              ⟨fun h => by cases mem_cons_elim h with | inl hEq => exact absurd hEq.symm had | inr hm => exact hm,
               fun h => List.Mem.tail _ h⟩
            have hite : (if sqD1 ∈ a :: rest then 1 else 0) = (if sqD1 ∈ rest then 1 else 0) := by
              by_cases hm : sqD1 ∈ rest
              · rw [ite_pos (hmem.mpr hm), ite_pos hm]
              · rw [ite_neg (fun h => hm (hmem.mp h)), ite_neg hm]
            rw [hite]
            have heq := hEqRest a had hae
            rw [List.filter_cons, List.filter_cons, heq]
            cases hfa : (!frameOcc fr a && !isBkChk fr a) with
            | false =>
              have hft : ¬ (false = true) := by decide
              rw [ite_neg hft, ite_neg hft]; exact ih'
            | true =>
              rw [ite_pos rfl, ite_pos rfl, List.filter_cons, List.filter_cons]
              cases hca : sqColor a with
              | false =>
                have hft : ¬ (false = true) := by decide
                rw [ite_neg hft, ite_neg hft]; exact ih'
              | true =>
                rw [ite_pos rfl, ite_pos rfl, List.length_cons, List.length_cons, Nat.add_right_comm, ih']
    have hfinal := haux l hnd
    rw [ite_pos hd] at hfinal
    exact hfinal
  have hL := hDiff Sq.all Sq.all_nodup (Sq.mem_all sqD1) (Sq.mem_all sqE1)
  change ((availNoBkChk { fr with qkW := .qDeadKd }).filter sqColor).length + 1 =
         ((availNoBkChk fr).filter sqColor).length at hL
  rw [← hL, Nat.add_mod]
  cases mod_two_eq_zero_or_one ((availNoBkChk { fr with qkW := .qDeadKd }).filter sqColor).length with
  | inl h0 => rw [h0]; exact ⟨fun _ => rfl, fun _ => rfl⟩
  | inr h1 => rw [h1]; exact ⟨(fun h => by cases h), (fun h => by cases h)⟩

private theorem availNoBkChk_light_flip_qkB (fr : C0Frame) (hq : fr.qkB = .qDeadKe) :
    let fr' := { fr with qkB := .qDeadKd }
    (((availNoBkChk fr').filter sqColor).length % 2 = 0 ↔
     ((availNoBkChk fr).filter sqColor).length % 2 = 1) := by
  -- Changing `qkB` from `qDeadKe` (`Ke8@e8`, `d8` Dark free, `bkCheckSqs = {d6, f6}` Dark)
  -- to `qDeadKd` (`Kd8@d8`, `e8` Light free, `bkCheckSqs = {c6, e6}` Light):
  -- adds `e8` (+1 Light), removes `c6, e6` (-2 Light) -> net `L' = L - 1` (flips `L % 2`!)
  dsimp only
  have hL1 : ∀ (fr0 : C0Frame),
      ((availNoBkChk fr0).filter sqColor).length +
      ((Sq.all.filter (fun q => frameOcc fr0 q || isBkChk fr0 q)).filter sqColor).length = 32 := by
    intro fr0
    have hDeM : availNoBkChk fr0 = Sq.all.filter (fun q => !(frameOcc fr0 q || isBkChk fr0 q)) := by
      unfold availNoBkChk
      have haux : ∀ l : List Sq, l.filter (fun q => !frameOcc fr0 q && !isBkChk fr0 q) =
          l.filter (fun q => !(frameOcc fr0 q || isBkChk fr0 q)) := by
        intro l; induction l with
        | nil => rfl
        | cons a t ih =>
          have ha : (!frameOcc fr0 a && !isBkChk fr0 a) = !(frameOcc fr0 a || isBkChk fr0 a) := by
            cases frameOcc fr0 a <;> cases isBkChk fr0 a <;> rfl
          change (match !frameOcc fr0 a && !isBkChk fr0 a with | true => a :: _ | false => _) =
                 (match !(frameOcc fr0 a || isBkChk fr0 a) with | true => a :: _ | false => _)
          rw [ha, ih]
      exact haux Sq.all
    rw [hDeM]
    have haux : ∀ (l : List Sq) (p : Sq → Bool),
        ((l.filter (fun q => !p q)).filter sqColor).length + ((l.filter p).filter sqColor).length =
        (l.filter sqColor).length := by
      intro l p
      induction l with
      | nil => rfl
      | cons a t ih =>
        have hnf : (!false) = true := rfl
        have hnt : (!true) = false := rfl
        cases hp : p a <;> cases hc : sqColor a
        · rw [List.filter_cons, List.filter_cons, List.filter_cons, hp, hnf,
              ite_pos rfl, ite_neg (by decide), List.filter_cons, hc, ite_neg (by decide), ite_neg (by decide)]
          exact ih
        · rw [List.filter_cons, List.filter_cons, List.filter_cons, hp, hnf,
              ite_pos rfl, ite_neg (by decide), List.filter_cons, hc, ite_pos rfl, ite_pos rfl,
              List.length_cons, List.length_cons, Nat.add_right_comm, ih]
        · rw [List.filter_cons, List.filter_cons, List.filter_cons, hp, hnt,
              ite_neg (by decide), ite_pos rfl, List.filter_cons, hc, ite_neg (by decide), ite_neg (by decide)]
          exact ih
        · rw [List.filter_cons, List.filter_cons, List.filter_cons, hp, hnt,
              ite_neg (by decide), ite_pos rfl, List.filter_cons, hc, ite_pos rfl, ite_pos rfl,
              List.length_cons, List.length_cons, ← Nat.add_assoc, ih]
    rw [haux Sq.all]
    decide
  -- Compare light count of `frameOcc || isBkChk` between `fr` (`qkB = qDeadKe`) and `fr'` (`qkB = qDeadKd`)!
  -- Only squares `{d8, e8, c6, d6, e6, f6}` change; `d8, d6, f6` are Dark (0), while `e8, c6, e6` are Light (1):
  -- In `fr`: `e8` (Light) is occupied -> `1` Light in that 6-sq set.
  -- In `fr'`: `c6, e6` (both Light) are in `isBkChk` -> `2` Lights in that 6-sq set.
  -- So `occL(fr') = occL(fr) + 1`, hence `L(fr') + 1 = L(fr)`!
  have hOccDiff :
      ((Sq.all.filter (fun q => frameOcc fr q || isBkChk fr q)).filter sqColor).length + 1 =
      ((Sq.all.filter (fun q => frameOcc { fr with qkB := .qDeadKd } q || isBkChk { fr with qkB := .qDeadKd } q)).filter sqColor).length := by
    let Z : Sq → Bool := fun q => (q == sqE8) || (q == sqC6) || (q == sqE6)
    have hEqOut : ∀ q, Z q = false → sqColor q = true →
        (frameOcc { fr with qkB := .qDeadKd } q || isBkChk { fr with qkB := .qDeadKd } q) =
        (frameOcc fr q || isBkChk fr q) := by
      intro q hZ hcol
      have hneE8 : q ≠ sqE8 := fun h => by subst h; cases hZ
      have hneC6 : q ≠ sqC6 := fun h => by subst h; cases hZ
      have hneE6 : q ≠ sqE6 := fun h => by subst h; cases hZ
      have hneD8 : q ≠ sqD8 := fun h => by subst h; cases hcol
      have hneD6 : q ≠ sqD6 := fun h => by subst h; cases hcol
      have hneF6 : q ≠ sqF6 := fun h => by subst h; cases hcol
      have h1 : frameOcc { fr with qkB := .qDeadKd } q = frameOcc fr q := by
        unfold frameOcc qkOcc; rw [hq]
        rw [beq_eq_false_iff_ne.mpr hneD8, beq_eq_false_iff_ne.mpr hneE8]
      have h2 : isBkChk { fr with qkB := .qDeadKd } q = isBkChk fr q := by
        unfold isBkChk bkCheckSqs; rw [hq]
        change (q == sqC6 || q == sqE6) = (q == sqD6 || q == sqF6)
        rw [beq_eq_false_iff_ne.mpr hneC6, beq_eq_false_iff_ne.mpr hneE6,
            beq_eq_false_iff_ne.mpr hneD6, beq_eq_false_iff_ne.mpr hneF6]
      rw [h1, h2]
    have hE8_other_false : ∀ (fr0 : C0Frame), fr0.qkB = .qDeadKd → frameOcc fr0 sqE8 = false := by
      intro fr0 hq0
      have h0 : isAlwaysFixedSq sqE8 = false := rfl
      have h1 : qkOcc sqD1 sqE1 fr0.qkW sqE8 = false := by cases fr0.qkW <;> rfl
      have h2 : qkOcc sqD8 sqE8 fr0.qkB sqE8 = false := by rw [hq0]; rfl
      have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr0.wA sqE8 = false := by cases fr0.wA <;> rfl
      have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr0.wH sqE8 = false := by cases fr0.wH <;> rfl
      have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr0.bA sqE8 = false := by cases fr0.bA <;> rfl
      have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr0.bH sqE8 = false := by cases fr0.bH <;> rfl
      unfold frameOcc; rw [h0, h1, h2, h3, h4, h5, h6]; rfl
    have hIn_fr :
        (frameOcc fr sqE8 || isBkChk fr sqE8) = true ∧
        (frameOcc fr sqC6 || isBkChk fr sqC6) = false ∧
        (frameOcc fr sqE6 || isBkChk fr sqE6) = false := by
      have h1 : frameOcc fr sqE8 = true := by unfold frameOcc qkOcc; rw [hq]; simp
      have h2 : frameOcc fr sqC6 = false := frameOcc_chkSq_false fr sqC6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inl rfl)))))
      have h3 : frameOcc fr sqE6 = false := frameOcc_chkSq_false fr sqE6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inl rfl)))))))
      have hb2 : isBkChk fr sqC6 = false := by unfold isBkChk bkCheckSqs; rw [hq]; rfl
      have hb3 : isBkChk fr sqE6 = false := by unfold isBkChk bkCheckSqs; rw [hq]; rfl
      rw [h1, h2, h3, hb2, hb3]; exact ⟨rfl, rfl, rfl⟩
    have hIn_fr' :
        (frameOcc { fr with qkB := .qDeadKd } sqE8 || isBkChk { fr with qkB := .qDeadKd } sqE8) = false ∧
        (frameOcc { fr with qkB := .qDeadKd } sqC6 || isBkChk { fr with qkB := .qDeadKd } sqC6) = true ∧
        (frameOcc { fr with qkB := .qDeadKd } sqE6 || isBkChk { fr with qkB := .qDeadKd } sqE6) = true := by
      have h1 : frameOcc { fr with qkB := .qDeadKd } sqE8 = false := hE8_other_false _ rfl
      have hb1 : isBkChk { fr with qkB := .qDeadKd } sqE8 = false := rfl
      have hb2 : isBkChk { fr with qkB := .qDeadKd } sqC6 = true := rfl
      have hb3 : isBkChk { fr with qkB := .qDeadKd } sqE6 = true := rfl
      rw [h1, hb1, hb2, hb3]; simp
    have hSplitZ : ∀ (p : Sq → Bool),
        ((Sq.all.filter p).filter sqColor).length =
        ((Sq.all.filter (fun q => p q && sqColor q && Z q)).length) +
        ((Sq.all.filter (fun q => p q && sqColor q && !Z q)).length) := by
      intro p
      have h1 : ∀ l : List Sq, ((l.filter p).filter sqColor).length = (l.filter (fun q => p q && sqColor q)).length := by
        intro l; induction l with
        | nil => rfl
        | cons a t ih =>
          cases hp : p a <;> cases hc : sqColor a
          · rw [List.filter_cons, List.filter_cons, hp, hc, ite_neg (by decide), ite_neg (by decide)]; exact ih
          · rw [List.filter_cons, List.filter_cons, hp, hc, ite_neg (by decide), ite_neg (by decide)]; exact ih
          · rw [List.filter_cons, List.filter_cons, hp, ite_pos rfl, List.filter_cons, hc,
                ite_neg (by decide), ite_neg (by decide)]; exact ih
          · rw [List.filter_cons, List.filter_cons, hp, ite_pos rfl, List.filter_cons, hc,
                Bool.and_true, ite_pos rfl, ite_pos rfl, List.length_cons, List.length_cons]; exact congrArg Nat.succ ih
      rw [h1]
      exact length_filter_split_zero Sq.all (fun q => p q && sqColor q) Z
    rw [hSplitZ, hSplitZ]
    have hOutEq :
        (Sq.all.filter (fun q => (frameOcc fr q || isBkChk fr q) && sqColor q && !Z q)).length =
        (Sq.all.filter (fun q => (frameOcc { fr with qkB := .qDeadKd } q || isBkChk { fr with qkB := .qDeadKd } q) && sqColor q && !Z q)).length := by
      congr 1
      have haux : ∀ l : List Sq,
          l.filter (fun q => (frameOcc fr q || isBkChk fr q) && sqColor q && !Z q) =
          l.filter (fun q => (frameOcc { fr with qkB := .qDeadKd } q || isBkChk { fr with qkB := .qDeadKd } q) && sqColor q && !Z q) := by
        intro l; induction l with
        | nil => rfl
        | cons a t ih =>
          have ha : ((frameOcc fr a || isBkChk fr a) && sqColor a && !Z a) =
                    ((frameOcc { fr with qkB := .qDeadKd } a || isBkChk { fr with qkB := .qDeadKd } a) && sqColor a && !Z a) := by
            cases hza : Z a with
            | true => simp
            | false =>
              cases hca : sqColor a with
              | false => simp
              | true => rw [hEqOut a hza hca]
          change (match ((frameOcc fr a || isBkChk fr a) && sqColor a && !Z a) with | true => a :: _ | false => _) =
                 (match ((frameOcc { fr with qkB := .qDeadKd } a || isBkChk { fr with qkB := .qDeadKd } a) && sqColor a && !Z a) with | true => a :: _ | false => _)
          rw [ha, ih]
      exact haux Sq.all
    have hZ1 : (Sq.all.filter (fun q => (frameOcc fr q || isBkChk fr q) && sqColor q && Z q)).length = 1 := by
      have haux : Sq.all.filter (fun q => (frameOcc fr q || isBkChk fr q) && sqColor q && Z q) =
                  Sq.all.filter (fun q => q == sqE8) := by
        have hf : ∀ l : List Sq,
            l.filter (fun q => (frameOcc fr q || isBkChk fr q) && sqColor q && Z q) =
            l.filter (fun q => q == sqE8) := by
          intro l; induction l with
          | nil => rfl
          | cons a t ih =>
            have ha : ((frameOcc fr a || isBkChk fr a) && sqColor a && Z a) = (a == sqE8) := by
              by_cases h1 : a = sqE8
              · subst h1; rw [hIn_fr.1]; rfl
              · by_cases h2 : a = sqC6
                · subst h2; rw [hIn_fr.2.1]; rfl
                · by_cases h3 : a = sqE6
                  · subst h3; rw [hIn_fr.2.2]; rfl
                  · have hz : Z a = false := by
                      unfold Z; rw [beq_eq_false_iff_ne.mpr h1, beq_eq_false_iff_ne.mpr h2, beq_eq_false_iff_ne.mpr h3]; rfl
                    rw [hz, beq_eq_false_iff_ne.mpr h1]; simp
            rw [List.filter_cons, List.filter_cons, ha, ih]
        exact hf Sq.all
      rw [haux]; decide
    have hZ2 : (Sq.all.filter (fun q => (frameOcc { fr with qkB := .qDeadKd } q || isBkChk { fr with qkB := .qDeadKd } q) && sqColor q && Z q)).length = 2 := by
      have haux : Sq.all.filter (fun q => (frameOcc { fr with qkB := .qDeadKd } q || isBkChk { fr with qkB := .qDeadKd } q) && sqColor q && Z q) =
                  Sq.all.filter (fun q => (q == sqC6) || (q == sqE6)) := by
        have hf : ∀ l : List Sq,
            l.filter (fun q => (frameOcc { fr with qkB := .qDeadKd } q || isBkChk { fr with qkB := .qDeadKd } q) && sqColor q && Z q) =
            l.filter (fun q => (q == sqC6) || (q == sqE6)) := by
          intro l; induction l with
          | nil => rfl
          | cons a t ih =>
            have ha : ((frameOcc { fr with qkB := .qDeadKd } a || isBkChk { fr with qkB := .qDeadKd } a) && sqColor a && Z a) =
                      ((a == sqC6) || (a == sqE6)) := by
              by_cases h1 : a = sqE8
              · subst h1; rw [hIn_fr'.1]; rfl
              · by_cases h2 : a = sqC6
                · subst h2; rw [hIn_fr'.2.1]; rfl
                · by_cases h3 : a = sqE6
                  · subst h3; rw [hIn_fr'.2.2]; rfl
                  · have hz : Z a = false := by
                      unfold Z; rw [beq_eq_false_iff_ne.mpr h1, beq_eq_false_iff_ne.mpr h2, beq_eq_false_iff_ne.mpr h3]; rfl
                    rw [hz, beq_eq_false_iff_ne.mpr h2, beq_eq_false_iff_ne.mpr h3]; simp
            rw [List.filter_cons, List.filter_cons, ha, ih]
        exact hf Sq.all
      rw [haux]; decide
    rw [hZ1, hZ2, hOutEq]
    rw [Nat.add_right_comm]
  have ha1 := hL1 fr
  have ha2 := hL1 { fr with qkB := .qDeadKd }
  rw [← hOccDiff] at ha2
  have hLdiff : ((availNoBkChk { fr with qkB := .qDeadKd }).filter sqColor).length + 1 =
                ((availNoBkChk fr).filter sqColor).length := by
    rw [Nat.add_comm ((Sq.all.filter _).filter sqColor).length 1, ← Nat.add_assoc] at ha2
    exact Nat.add_right_cancel (ha2.trans ha1.symm)
  rw [← hLdiff, Nat.add_mod]
  cases mod_two_eq_zero_or_one ((availNoBkChk { fr with qkB := .qDeadKd }).filter sqColor).length with
  | inl h0 => rw [h0]; exact ⟨fun _ => rfl, fun _ => rfl⟩
  | inr h1 => rw [h1]; exact ⟨(fun h => by cases h), (fun h => by cases h)⟩

private theorem countFrame20_sum_qk_even (wA wH bA bH : WingState) (stm : Color)
    (h20 : C0Frame.validWings wA wH bA bH = true ∧
      (C0Frame.mk wA wH bA bH .qAlive .qAlive).fW = 2 ∧
      (C0Frame.mk wA wH bA bH .qAlive .qAlive).fB = 0) :
    ((finiteTypeProd finiteTypeQKState finiteTypeQKState).elems.map
      (fun q => countFrame20 ⟨wA, wH, bA, bH, q.1, q.2⟩ stm)).sum % 2 = 0 := by
  let f : QKState → QKState → Nat := fun qW qB => countFrame20 ⟨wA, wH, bA, bH, qW, qB⟩ stm
  have h20' : ∀ qW qB, (C0Frame.mk wA wH bA bH qW qB).valid = true ∧
      (C0Frame.mk wA wH bA bH qW qB).fW = 2 ∧ (C0Frame.mk wA wH bA bH qW qB).fB = 0 :=
    fun _ _ => h20
  -- 1. `(qAlive, qAlive)` -> `M = 33` -> `0 mod 2`!
  have hAA : f .qAlive .qAlive % 2 = 0 := by
    unfold f countFrame20
    dsimp only
    have hlen := availNoBkChk_length_of_20 ⟨wA, wH, bA, bH, .qAlive, .qAlive⟩ (h20' _ _)
    have h33 := availNoBkChk_count_mod2_helpers.1 _ _ hlen
    split
    · exact h33.2
    · exact h33.1
  -- 2. `(qDeadKe, qAlive) + (qDeadKd, qAlive)` -> `M = 34`, opposite `L%2` & opposite `needPar` -> `0 mod 2`!
  have hKA : (f .qDeadKe .qAlive + f .qDeadKd .qAlive) % 2 = 0 := by
    let fr1 : C0Frame := ⟨wA, wH, bA, bH, .qDeadKe, .qAlive⟩
    let fr2 : C0Frame := ⟨wA, wH, bA, bH, .qDeadKd, .qAlive⟩
    have hlen1 := availNoBkChk_length_of_20 fr1 (h20' _ _)
    have hlen2 := availNoBkChk_length_of_20 fr2 (h20' _ _)
    have h34_1 := availNoBkChk_count_mod2_helpers.2.1 _ _ hlen1
    have h34_2 := availNoBkChk_count_mod2_helpers.2.1 _ _ hlen2
    have hflipL := availNoBkChk_light_flip_qkW fr1 rfl
    have hflipP : xor (baseMW fr2) (baseMB fr2) = !xor (baseMW fr1) (baseMB fr1) := by
      unfold baseMW baseMB fr1 fr2; simp only [QKState.parity]
      cases wA.parity <;> cases wH.parity <;> cases wH.isSealW <;> cases bA.isSealW <;>
      cases bH.isSealed <;> cases bA.parity <;> cases bH.parity <;> cases wH.isSealB <;>
      cases bA.isSealB <;> cases wA.isSealed <;> rfl
    change (countFrame20 fr1 stm + countFrame20 fr2 stm) % 2 = 0
    unfold countFrame20
    rw [Nat.add_mod, hflipP]
    cases mod_two_eq_zero_or_one ((availNoBkChk fr1).filter sqColor).length with
    | inl h10 =>
      have h21 : ((availNoBkChk fr2).filter sqColor).length % 2 = 1 := by
        cases mod_two_eq_zero_or_one ((availNoBkChk fr2).filter sqColor).length with
        | inl h0 => have := hflipL.mp h0; rw [h10] at this; cases this
        | inr h1 => exact h1
      have h2ne : ((availNoBkChk fr2).filter sqColor).length % 2 ≠ 0 := by rw [h21]; decide
      rw [ite_pos h10, ite_pos h10] at h34_1; rw [ite_neg h2ne, ite_neg h2ne] at h34_2
      cases xor (baseMW fr1) (baseMB fr1) <;> cases (stm == .black) <;>
        simp [h34_1.1, h34_1.2, h34_2.1, h34_2.2]
    | inr h11 =>
      have h1ne : ((availNoBkChk fr1).filter sqColor).length % 2 ≠ 0 := by rw [h11]; decide
      have h20L : ((availNoBkChk fr2).filter sqColor).length % 2 = 0 := hflipL.mpr h11
      rw [ite_neg h1ne, ite_neg h1ne] at h34_1; rw [ite_pos h20L, ite_pos h20L] at h34_2
      cases xor (baseMW fr1) (baseMB fr1) <;> cases (stm == .black) <;>
        simp [h34_1.1, h34_1.2, h34_2.1, h34_2.2]
  -- 3. `(qAlive, qDeadKe) + (qAlive, qDeadKd)` -> `M = 34`, opposite `L%2` & opposite `needPar` -> `0 mod 2`!
  have hAK : (f .qAlive .qDeadKe + f .qAlive .qDeadKd) % 2 = 0 := by
    let fr1 : C0Frame := ⟨wA, wH, bA, bH, .qAlive, .qDeadKe⟩
    let fr2 : C0Frame := ⟨wA, wH, bA, bH, .qAlive, .qDeadKd⟩
    have hlen1 := availNoBkChk_length_of_20 fr1 (h20' _ _)
    have hlen2 := availNoBkChk_length_of_20 fr2 (h20' _ _)
    have h34_1 := availNoBkChk_count_mod2_helpers.2.1 _ _ hlen1
    have h34_2 := availNoBkChk_count_mod2_helpers.2.1 _ _ hlen2
    have hflipL := availNoBkChk_light_flip_qkB fr1 rfl
    have hflipP : xor (baseMW fr2) (baseMB fr2) = !xor (baseMW fr1) (baseMB fr1) := by
      unfold baseMW baseMB fr1 fr2; simp only [QKState.parity]
      cases wA.parity <;> cases wH.parity <;> cases wH.isSealW <;> cases bA.isSealW <;>
      cases bH.isSealed <;> cases bA.parity <;> cases bH.parity <;> cases wH.isSealB <;>
      cases bA.isSealB <;> cases wA.isSealed <;> rfl
    change (countFrame20 fr1 stm + countFrame20 fr2 stm) % 2 = 0
    unfold countFrame20
    rw [Nat.add_mod, hflipP]
    cases mod_two_eq_zero_or_one ((availNoBkChk fr1).filter sqColor).length with
    | inl h10 =>
      have h21 : ((availNoBkChk fr2).filter sqColor).length % 2 = 1 := by
        cases mod_two_eq_zero_or_one ((availNoBkChk fr2).filter sqColor).length with
        | inl h0 => have := hflipL.mp h0; rw [h10] at this; cases this
        | inr h1 => exact h1
      have h2ne : ((availNoBkChk fr2).filter sqColor).length % 2 ≠ 0 := by rw [h21]; decide
      rw [ite_pos h10, ite_pos h10] at h34_1; rw [ite_neg h2ne, ite_neg h2ne] at h34_2
      cases xor (baseMW fr1) (baseMB fr1) <;> cases (stm == .black) <;>
        simp [h34_1.1, h34_1.2, h34_2.1, h34_2.2]
    | inr h11 =>
      have h1ne : ((availNoBkChk fr1).filter sqColor).length % 2 ≠ 0 := by rw [h11]; decide
      have h20L : ((availNoBkChk fr2).filter sqColor).length % 2 = 0 := hflipL.mpr h11
      rw [ite_neg h1ne, ite_neg h1ne] at h34_1; rw [ite_pos h20L, ite_pos h20L] at h34_2
      cases xor (baseMW fr1) (baseMB fr1) <;> cases (stm == .black) <;>
        simp [h34_1.1, h34_1.2, h34_2.1, h34_2.2]
  -- 4. `(qDeadKe, qDeadKe) + (qDeadKd, qDeadKd)` and `(qDeadKe, qDeadKd) + (qDeadKd, qDeadKe)` -> `M = 35`!
  have hEE_DD : (f .qDeadKe .qDeadKe + f .qDeadKd .qDeadKd) % 2 = 0 := by
    let fr1 : C0Frame := ⟨wA, wH, bA, bH, .qDeadKe, .qDeadKe⟩
    let fr2 : C0Frame := ⟨wA, wH, bA, bH, .qDeadKd, .qDeadKd⟩
    have h35_1 := availNoBkChk_count_mod2_helpers.2.2 _ _ (availNoBkChk_length_of_20 fr1 (h20' _ _))
    have h35_2 := availNoBkChk_count_mod2_helpers.2.2 _ _ (availNoBkChk_length_of_20 fr2 (h20' _ _))
    have hsameP : xor (baseMW fr2) (baseMB fr2) = xor (baseMW fr1) (baseMB fr1) := by
      unfold baseMW baseMB fr1 fr2; simp only [QKState.parity]
      cases wA.parity <;> cases wH.parity <;> cases wH.isSealW <;> cases bA.isSealW <;>
      cases bH.isSealed <;> cases bA.parity <;> cases bH.parity <;> cases wH.isSealB <;>
      cases bA.isSealB <;> cases wA.isSealed <;> rfl
    change (countFrame20 fr1 stm + countFrame20 fr2 stm) % 2 = 0
    unfold countFrame20
    rw [Nat.add_mod, hsameP]
    cases xor (baseMW fr1) (baseMB fr1) <;> cases (stm == .black) <;>
      simp [h35_1.1, h35_1.2, h35_2.1, h35_2.2]
  have hED_DE : (f .qDeadKe .qDeadKd + f .qDeadKd .qDeadKe) % 2 = 0 := by
    let fr1 : C0Frame := ⟨wA, wH, bA, bH, .qDeadKe, .qDeadKd⟩
    let fr2 : C0Frame := ⟨wA, wH, bA, bH, .qDeadKd, .qDeadKe⟩
    have h35_1 := availNoBkChk_count_mod2_helpers.2.2 _ _ (availNoBkChk_length_of_20 fr1 (h20' _ _))
    have h35_2 := availNoBkChk_count_mod2_helpers.2.2 _ _ (availNoBkChk_length_of_20 fr2 (h20' _ _))
    have hsameP : xor (baseMW fr2) (baseMB fr2) = xor (baseMW fr1) (baseMB fr1) := by
      unfold baseMW baseMB fr1 fr2; simp only [QKState.parity]
      cases wA.parity <;> cases wH.parity <;> cases wH.isSealW <;> cases bA.isSealW <;>
      cases bH.isSealed <;> cases bA.parity <;> cases bH.parity <;> cases wH.isSealB <;>
      cases bA.isSealB <;> cases wA.isSealed <;> rfl
    change (countFrame20 fr1 stm + countFrame20 fr2 stm) % 2 = 0
    unfold countFrame20
    rw [Nat.add_mod, hsameP]
    cases xor (baseMW fr1) (baseMB fr1) <;> cases (stm == .black) <;>
      simp [h35_1.1, h35_1.2, h35_2.1, h35_2.2]
  change (f .qAlive .qAlive + (f .qAlive .qDeadKe + (f .qAlive .qDeadKd +
         (f .qDeadKe .qAlive + (f .qDeadKe .qDeadKe + (f .qDeadKe .qDeadKd +
         (f .qDeadKd .qAlive + (f .qDeadKd .qDeadKe + (f .qDeadKd .qDeadKd + 0))))))))) % 2 = 0
  have hrearr :
      f .qAlive .qAlive + (f .qAlive .qDeadKe + (f .qAlive .qDeadKd +
      (f .qDeadKe .qAlive + (f .qDeadKe .qDeadKe + (f .qDeadKe .qDeadKd +
      (f .qDeadKd .qAlive + (f .qDeadKd .qDeadKe + (f .qDeadKd .qDeadKd + 0)))))))) =
      f .qAlive .qAlive + (f .qAlive .qDeadKe + f .qAlive .qDeadKd) +
      (f .qDeadKe .qAlive + f .qDeadKd .qAlive) +
      (f .qDeadKe .qDeadKe + f .qDeadKd .qDeadKd) +
      (f .qDeadKe .qDeadKd + f .qDeadKd .qDeadKe) := by
    generalize f .qAlive .qAlive = x0
    generalize f .qAlive .qDeadKe = x1
    generalize f .qAlive .qDeadKd = x2
    generalize f .qDeadKe .qAlive = x3
    generalize f .qDeadKe .qDeadKe = x4
    generalize f .qDeadKe .qDeadKd = x5
    generalize f .qDeadKd .qAlive = x6
    generalize f .qDeadKd .qDeadKe = x7
    generalize f .qDeadKd .qDeadKd = x8
    rw [Nat.add_zero]
    simp only [Nat.add_assoc]
    apply congrArg (x0 + ·); apply congrArg (x1 + ·); apply congrArg (x2 + ·); apply congrArg (x3 + ·)
    rw [Nat.add_left_comm x5 x6, Nat.add_left_comm x4 x6]
    apply congrArg (x6 + ·); apply congrArg (x4 + ·)
    rw [← Nat.add_assoc, Nat.add_comm _ x8]
  rw [hrearr]
  rw [Nat.add_mod, hED_DE, Nat.add_zero, Nat.mod_mod,
      Nat.add_mod, hEE_DD, Nat.add_zero, Nat.mod_mod,
      Nat.add_mod, hKA, Nat.add_zero, Nat.mod_mod,
      Nat.add_mod, hAK, Nat.add_zero, Nat.mod_mod, hAA]

private theorem sum_map_even_of_forall_even {α : Type} (f : α → Nat) :
    ∀ (l : List α), (∀ a, a ∈ l → f a % 2 = 0) → (l.map f).sum % 2 = 0
  | [], _ => rfl
  | a :: t, hall => by
    change (f a + (t.map f).sum) % 2 = 0
    rw [Nat.add_mod, hall a (List.Mem.head t),
        sum_map_even_of_forall_even f t (fun x hx => hall x (List.Mem.tail a hx))]

/-- Individual `(2, 0)` slice at fixed `stm` is strictly EVEN (`% 2 = 0`). -/
theorem c0_legal_20_stm_even (stm : Color) :
    cardP finiteTypeC0State
      (fun s => C0Legal s ∧ s.stm = stm ∧ s.wK.card = 2 ∧ s.bK.card = 0) % 2 = 0 := by
  -- Step 1: `I3` reduces to check-free states (preserving `stm` and `(2, 0)`).
  have hI3 :
      cardP finiteTypeC0State (fun s => C0Legal s ∧ s.stm = stm ∧ s.wK.card = 2 ∧ s.bK.card = 0) % 2 =
      cardP finiteTypeC0State (fun s => C0Legal s ∧ C0CheckFree s ∧ s.stm = stm ∧ s.wK.card = 2 ∧ s.bK.card = 0) % 2 := by
    rw [cardP_mod2_eq_fixedPoints_mod2 finiteTypeC0State _ invI3_chkSwap invI3_chkSwap_invol (fun s ⟨hL, hst, hw, hb⟩ =>
      ⟨invI3_preserves_C0Legal s hL, (invI3_preserves_stm s).trans hst,
       (invI3_preserves_card s).1.trans hw, (invI3_preserves_card s).2.trans hb⟩)]
    apply congrArg (· % 2)
    apply cardP_congr_iff finiteTypeC0State
    intro s
    constructor
    · rintro ⟨⟨hL, hst, hw, hb⟩, hfix⟩
      exact ⟨hL, ((invI3_fix_iff s).mp ⟨hL, hfix⟩).2, hst, hw, hb⟩
    · rintro ⟨hL, hcf, hst, hw, hb⟩
      exact ⟨⟨hL, hst, hw, hb⟩, ((invI3_fix_iff s).mpr ⟨hL, hcf⟩).2⟩
  rw [hI3]
  -- Step 2: Partition by the 4-wing tuple `(wA, wH, bA, bH)`, then sum over the 9 `(qkW, qkB)` pairs!
  let FW := finiteTypeWingState
  let FW4 := finiteTypeProd (finiteTypeProd FW FW) (finiteTypeProd FW FW)
  let FQ2 := finiteTypeProd finiteTypeQKState finiteTypeQKState
  have hPart := cardP_disjoint_union_list finiteTypeC0State FW4.elems
    (fun s => C0Legal s ∧ C0CheckFree s ∧ s.stm = stm ∧ s.wK.card = 2 ∧ s.bK.card = 0)
    (fun w s => C0Legal s ∧ C0CheckFree s ∧ s.stm = stm ∧ s.wK.card = 2 ∧ s.bK.card = 0 ∧
                ((s.fr.wA, s.fr.wH), (s.fr.bA, s.fr.bH)) = w)
    FW4.nodup
    (fun i _ j _ hij s ⟨⟨_, _, _, _, _, hi⟩, ⟨_, _, _, _, _, hj⟩⟩ => hij (hi.symm.trans hj))
    (fun s => ⟨fun h => ⟨_, FW4.complete _, h.1, h.2.1, h.2.2.1, h.2.2.2.1, h.2.2.2.2, rfl⟩,
               fun ⟨_, _, h1, h2, h3, h4, h5, _⟩ => ⟨h1, h2, h3, h4, h5⟩⟩)
  rw [hPart]
  apply sum_map_even_of_forall_even
  intro ⟨⟨wA, wH⟩, ⟨bA, bH⟩⟩ _
  by_cases h20 : C0Frame.validWings wA wH bA bH = true ∧
      (C0Frame.mk wA wH bA bH .qAlive .qAlive).fW = 2 ∧
      (C0Frame.mk wA wH bA bH .qAlive .qAlive).fB = 0
  · have hQPart := cardP_disjoint_union_list finiteTypeC0State FQ2.elems
      (fun s => C0Legal s ∧ C0CheckFree s ∧ s.stm = stm ∧ s.wK.card = 2 ∧ s.bK.card = 0 ∧
                ((s.fr.wA, s.fr.wH), (s.fr.bA, s.fr.bH)) = ((wA, wH), (bA, bH)))
      (fun q s => C0Legal s ∧ C0CheckFree s ∧ s.fr = ⟨wA, wH, bA, bH, q.1, q.2⟩ ∧ s.stm = stm)
      FQ2.nodup
      (fun i _ j _ hij s ⟨⟨_, _, hi, _⟩, ⟨_, _, hj, _⟩⟩ => by
        have hEq := hi.symm.trans hj
        exact hij (Prod.ext (congrArg C0Frame.qkW hEq) (congrArg C0Frame.qkB hEq)))
      (fun s => by
        constructor
        · rintro ⟨hL, hcf, hst, _, _, hwEq⟩
          refine ⟨(s.fr.qkW, s.fr.qkB), FQ2.complete _, hL, hcf, ?_, hst⟩
          rcases s with ⟨⟨a1, a2, a3, a4, q1, q2⟩, wK, bK, st'⟩
          dsimp only at hwEq
          have h1 : a1 = wA := congrArg (fun z => z.1.1) hwEq
          have h2 : a2 = wH := congrArg (fun z => z.1.2) hwEq
          have h3 : a3 = bA := congrArg (fun z => z.2.1) hwEq
          have h4 : a4 = bH := congrArg (fun z => z.2.2) hwEq
          subst a1; subst a2; subst a3; subst a4; rfl
        · rintro ⟨⟨q1, q2⟩, _, hL, hcf, hfrEq, hst⟩
          refine ⟨hL, hcf, hst, ?_, ?_, ?_⟩
          · rw [hL.1.2.1, hfrEq]; exact h20.2.1
          · rw [hL.1.2.2.1, hfrEq]; exact h20.2.2
          · rw [hfrEq])
    rw [hQPart]
    rw [list_map_congr FQ2.elems (fun q _ => cardP_frame20_eq ⟨wA, wH, bA, bH, q.1, q.2⟩ stm h20)]
    exact countFrame20_sum_qk_even wA wH bA bH stm h20
  · have hEmpty : cardP finiteTypeC0State
        (fun s => C0Legal s ∧ C0CheckFree s ∧ s.stm = stm ∧ s.wK.card = 2 ∧ s.bK.card = 0 ∧
                  ((s.fr.wA, s.fr.wH), (s.fr.bA, s.fr.bH)) = ((wA, wH), (bA, bH))) = 0 := by
      apply cardP_eq_zero_of_forall_not
      intro s ⟨hL, _, _, hw, hb, hwEq⟩
      apply h20
      have h1 : s.fr.wA = wA := congrArg (fun z => z.1.1) hwEq
      have h2 : s.fr.wH = wH := congrArg (fun z => z.1.2) hwEq
      have h3 : s.fr.bA = bA := congrArg (fun z => z.2.1) hwEq
      have h4 : s.fr.bH = bH := congrArg (fun z => z.2.2) hwEq
      refine ⟨?_, ?_, ?_⟩
      · have hv := hL.1.1; unfold C0Frame.valid at hv; rw [h1, h2, h3, h4] at hv; exact hv
      · have hf := hL.1.2.1.symm.trans hw
        unfold C0Frame.fW C0Frame.cB C0Frame.tW at hf ⊢; dsimp only at hf ⊢
        rw [h1, h2, h3, h4] at hf; exact hf
      · have hf := hL.1.2.2.1.symm.trans hb
        unfold C0Frame.fB C0Frame.cW C0Frame.tB at hf ⊢; dsimp only at hf ⊢
        rw [h1, h2, h3, h4] at hf; exact hf
    rw [hEmpty]

/-- Individual `(0, 2)` slice at fixed `stm` is strictly EVEN (`% 2 = 0`), by `I3` + `tauBoard` from `(2, 0)`! -/
theorem c0_legal_02_stm_even (stm : Color) :
    cardP finiteTypeC0State
      (fun s => C0Legal s ∧ s.stm = stm ∧ s.wK.card = 0 ∧ s.bK.card = 2) % 2 = 0 := by
  have hI3_02 :
      cardP finiteTypeC0State (fun s => C0Legal s ∧ s.stm = stm ∧ s.wK.card = 0 ∧ s.bK.card = 2) % 2 =
      cardP finiteTypeC0State (fun s => C0Legal s ∧ C0CheckFree s ∧ s.stm = stm ∧ s.wK.card = 0 ∧ s.bK.card = 2) % 2 := by
    rw [cardP_mod2_eq_fixedPoints_mod2 finiteTypeC0State _ invI3_chkSwap invI3_chkSwap_invol (fun s ⟨hL, hst, hw, hb⟩ =>
      ⟨invI3_preserves_C0Legal s hL, (invI3_preserves_stm s).trans hst,
       (invI3_preserves_card s).1.trans hw, (invI3_preserves_card s).2.trans hb⟩)]
    apply congrArg (· % 2)
    apply cardP_congr_iff finiteTypeC0State
    intro s
    exact ⟨fun ⟨⟨hL, hst, hw, hb⟩, hfix⟩ => ⟨hL, ((invI3_fix_iff s).mp ⟨hL, hfix⟩).2, hst, hw, hb⟩,
           fun ⟨hL, hcf, hst, hw, hb⟩ => ⟨⟨hL, hst, hw, hb⟩, ((invI3_fix_iff s).mpr ⟨hL, hcf⟩).2⟩⟩
  have hI3_20 :
      cardP finiteTypeC0State (fun s => C0Legal s ∧ s.stm = stm ∧ s.wK.card = 2 ∧ s.bK.card = 0) % 2 =
      cardP finiteTypeC0State (fun s => C0Legal s ∧ C0CheckFree s ∧ s.stm = stm ∧ s.wK.card = 2 ∧ s.bK.card = 0) % 2 := by
    rw [cardP_mod2_eq_fixedPoints_mod2 finiteTypeC0State _ invI3_chkSwap invI3_chkSwap_invol (fun s ⟨hL, hst, hw, hb⟩ =>
      ⟨invI3_preserves_C0Legal s hL, (invI3_preserves_stm s).trans hst,
       (invI3_preserves_card s).1.trans hw, (invI3_preserves_card s).2.trans hb⟩)]
    apply congrArg (· % 2)
    apply cardP_congr_iff finiteTypeC0State
    intro s
    exact ⟨fun ⟨⟨hL, hst, hw, hb⟩, hfix⟩ => ⟨hL, ((invI3_fix_iff s).mp ⟨hL, hfix⟩).2, hst, hw, hb⟩,
           fun ⟨hL, hcf, hst, hw, hb⟩ => ⟨⟨hL, hst, hw, hb⟩, ((invI3_fix_iff s).mpr ⟨hL, hcf⟩).2⟩⟩
  have hBij :
      cardP finiteTypeC0State (fun s => C0Legal s ∧ C0CheckFree s ∧ s.stm = stm ∧ s.wK.card = 0 ∧ s.bK.card = 2) =
      cardP finiteTypeC0State (fun s => C0Legal s ∧ C0CheckFree s ∧ s.stm = stm ∧ s.wK.card = 2 ∧ s.bK.card = 0) := by
    rw [← cardP_involution_dec finiteTypeC0State tauBoard tauBoard_invol]
    apply cardP_congr_iff finiteTypeC0State
    intro s
    constructor
    · rintro ⟨hL, hcf, hst, hw, hb⟩
      have hT := C0Legal_checkFree_tauBoard (tauBoard s) ⟨hL, hcf⟩
      rw [tauBoard_invol] at hT
      have hw' : s.bK.card = 0 := by rw [← KnightSet.card_flipRank s.bK]; exact hw
      have hb' : s.wK.card = 2 := by rw [← KnightSet.card_flipRank s.wK]; exact hb
      exact ⟨hT.1, hT.2, hst, hb', hw'⟩
    · rintro ⟨hL, hcf, hst, hw, hb⟩
      have hT := C0Legal_checkFree_tauBoard s ⟨hL, hcf⟩
      exact ⟨hT.1, hT.2, hst, (KnightSet.card_flipRank s.bK).trans hb, (KnightSet.card_flipRank s.wK).trans hw⟩
  rw [hI3_02, hBij, ← hI3_20]
  exact c0_legal_20_stm_even stm

/-- **All Individual `(wN, bN) ≠ (2, 2)` Combinatorial Slices Are Strictly EVEN at Fixed `stm` (`c0_legal_stm_ne_22_even`):**
    Covers EVERY `(a, b) ≠ (2, 2)` (both WTM and BTM!) individually! -/
theorem c0_legal_stm_ne_22_even (stm : Color) (a b : Nat) (hne : (a, b) ≠ (2, 2)) :
    cardP finiteTypeC0State
      (fun s => C0Legal s ∧ s.stm = stm ∧ s.wK.card = a ∧ s.bK.card = b) % 2 = 0 := by
  by_cases hab : a = b
  · subst hab
    have hPres : TowerPreserves [involI3, tauBoardInvol, involI6]
        (fun s => C0Legal s ∧ s.stm = stm ∧ s.wK.card = a ∧ s.bK.card = a) := by
      refine ⟨fun s ⟨hL, hst, hw, hb⟩ => ?_,
              ⟨fun s ⟨⟨hL, hst, hw, hb⟩, hfix⟩ => ?_,
               ⟨fun s ⟨⟨⟨hL, hst, hw, hb⟩, hfix⟩, htau⟩ => ?_, trivial⟩⟩⟩
      · have hc := invI3_preserves_card s
        exact ⟨invI3_preserves_C0Legal s hL, (invI3_preserves_stm s).trans hst, hc.1.trans hw, hc.2.trans hb⟩
      · have hcf := ((invI3_fix_iff s).mp ⟨hL, hfix⟩).2
        have hT := C0Legal_checkFree_tauBoard s ⟨hL, hcf⟩
        exact ⟨⟨hT.1, hst, (KnightSet.card_flipRank s.bK).trans hb, (KnightSet.card_flipRank s.wK).trans hw⟩,
               ((invI3_fix_iff (tauBoard s)).mpr hT).2⟩
      · have hcf := ((invI3_fix_iff s).mp ⟨hL, hfix⟩).2
        have h6 := invI6_preserves_tauFix s hL hcf htau
        exact ⟨⟨⟨h6.1, hst, hw, hb⟩, ((invI3_fix_iff (invI6_sealFlip s)).mpr ⟨h6.1, h6.2.1⟩).2⟩, h6.2.2⟩
    apply cardP_mod2_eq_zero_of_empty_towerFix finiteTypeC0State [involI3, tauBoardInvol, involI6] _ hPres
    intro s hsurv
    rw [towerFix_iff] at hsurv
    rcases hsurv with ⟨⟨hL, _, hw, _⟩, hall⟩
    have htau := hall tauBoardInvol (List.Mem.tail _ (List.Mem.head _))
    have h6 := hall involI6 (List.Mem.tail _ (List.Mem.tail _ (List.Mem.head _)))
    have h22 := tauFix_and_I6Fix_forces_zeroSeals_22 s hL htau h6
    have ha2 : a = 2 := hw.symm.trans h22.2.2.2.2.2.2.2.2.2.2.1
    exact hne (by subst ha2; rfl)
  · by_cases h20 : a = 2 ∧ b = 0
    · rcases h20 with ⟨rfl, rfl⟩; exact c0_legal_20_stm_even stm
    · by_cases h02 : a = 0 ∧ b = 2
      · rcases h02 with ⟨rfl, rfl⟩; exact c0_legal_02_stm_even stm
      · -- Every other `(a, b)` with `a ≠ b` is EMPTY in `C_0^{W1}` (`fW + fB + 2*(cW+cB) = 4`, `fW, fB ≤ 2`)!
        have hEmpty : cardP finiteTypeC0State
            (fun s => C0Legal s ∧ s.stm = stm ∧ s.wK.card = a ∧ s.bK.card = b) = 0 := by
          apply cardP_eq_zero_of_forall_not
          intro s ⟨hL, _, hw, hb⟩
          have hsum := C0Frame.fW_add_fB_of_valid s.fr hL.1.1
          have hfw : s.fr.fW = a := hL.1.2.1.symm.trans hw
          have hfb : s.fr.fB = b := hL.1.2.2.1.symm.trans hb
          have hfwLe : a ≤ 2 := by rw [← hfw]; exact Nat.le_trans (Nat.sub_le _ _) (Nat.sub_le _ _)
          have hfbLe : b ≤ 2 := by rw [← hfb]; exact Nat.le_trans (Nat.sub_le _ _) (Nat.sub_le _ _)
          rw [hfw, hfb] at hsum
          have hev : (a + b) % 2 = 0 := by
            have hmod := congrArg (· % 2) hsum
            rw [Nat.add_mod, Nat.mul_mod_right, Nat.add_zero, Nat.mod_mod] at hmod
            exact hmod
          match a, b, hfwLe, hfbLe with
          | 0, 0, _, _ => exact hab rfl
          | 1, 1, _, _ => exact hab rfl
          | 2, 2, _, _ => exact hab rfl
          | 2, 0, _, _ => exact h20 ⟨rfl, rfl⟩
          | 0, 2, _, _ => exact h02 ⟨rfl, rfl⟩
          | 0, 1, _, _ => cases hev
          | 1, 0, _, _ => cases hev
          | 1, 2, _, _ => cases hev
          | 2, 1, _, _ => cases hev
          | _ + 3, _, hle, _ => exact nomatch (Nat.not_succ_le_zero _ (Nat.le_of_succ_le_succ (Nat.le_of_succ_le_succ hle)))
          | _, _ + 3, _, hle => exact nomatch (Nat.not_succ_le_zero _ (Nat.le_of_succ_le_succ (Nat.le_of_succ_le_succ hle)))
        rw [hEmpty]

/-- **All Individual `(wN, bN) ≠ (2, 2)` WTM Combinatorial Slices Are Strictly EVEN (`c0_legal_wtm_ne_22_even`).** -/
theorem c0_legal_wtm_ne_22_even (a b : Nat) (hne : (a, b) ≠ (2, 2)) :
    cardP finiteTypeC0State
      (fun s => C0Legal s ∧ s.stm = .white ∧ s.wK.card = a ∧ s.bK.card = b) % 2 = 0 :=
  c0_legal_stm_ne_22_even .white a b hne

/-- **All Individual `(wN, bN) ≠ (2, 2)` Total Combinatorial Slices Are Strictly EVEN (`c0_legal_ne_22_even`).** -/
theorem c0_legal_ne_22_even (a b : Nat) (hne : (a, b) ≠ (2, 2)) :
    cardP finiteTypeC0State (fun s => C0Legal s ∧ s.wK.card = a ∧ s.bK.card = b) % 2 = 0 := by
  rw [cardP_split finiteTypeC0State _ (fun s => s.stm = .white)]
  have hW : cardP finiteTypeC0State (fun s => (C0Legal s ∧ s.wK.card = a ∧ s.bK.card = b) ∧ s.stm = .white) =
            cardP finiteTypeC0State (fun s => C0Legal s ∧ s.stm = .white ∧ s.wK.card = a ∧ s.bK.card = b) :=
    cardP_congr_iff _ (fun _ => ⟨fun ⟨⟨h1, h2, h3⟩, h4⟩ => ⟨h1, h4, h2, h3⟩, fun ⟨h1, h4, h2, h3⟩ => ⟨⟨h1, h2, h3⟩, h4⟩⟩)
  have hB : cardP finiteTypeC0State (fun s => (C0Legal s ∧ s.wK.card = a ∧ s.bK.card = b) ∧ ¬ s.stm = .white) =
            cardP finiteTypeC0State (fun s => C0Legal s ∧ s.stm = .black ∧ s.wK.card = a ∧ s.bK.card = b) :=
    cardP_congr_iff _ (fun s => by
      cases s.stm with
      | white => exact ⟨fun ⟨_, h⟩ => absurd rfl h, fun ⟨_, h, _⟩ => by cases h⟩
      | black => exact ⟨fun ⟨⟨h1, h2, h3⟩, _⟩ => ⟨h1, rfl, h2, h3⟩, fun ⟨h1, _, h2, h3⟩ => ⟨⟨h1, h2, h3⟩, by decide⟩⟩)
  rw [hW, hB, Nat.add_mod, c0_legal_stm_ne_22_even .white a b hne, c0_legal_stm_ne_22_even .black a b hne]

/-! #### `I4` (Canonical `pairKey`-Ordered Mirror-Pair Orientation Flip) & Exact `75`-State Core -/

private def isAnyChk (fr : C0Frame) (q : Sq) : Bool :=
  isWkChk fr q || isBkChk fr q

private theorem isAnyChk_flipRank_of_mirror (fr : C0Frame) (hm : fr.mirror = fr) (q : Sq) :
    isAnyChk fr q.flipRank = isAnyChk fr q := by
  unfold isAnyChk
  have h1 := isWkChk_mirror fr q
  have h2 := isBkChk_mirror fr q
  rw [hm] at h1 h2
  rw [h1, h2]
  cases isWkChk fr q <;> cases isBkChk fr q <;> rfl

/-- **`I4` (`invI4_pairSwap`):**
    On any `tauBoard`-fixed 2-knight state (`wK = {a, b}`, `bK = wK.flipRank`, `pairKey a ≠ pairKey b`),
    flips the orientation `q ↔ q.flipRank` of the unique non-checking square among `{a, b}`
    with the smaller mirror-invariant `pairKey`. Unconditionally an involution on ALL of `C0State`! -/
def invI4_pairSwap (s : C0State) : C0State :=
  if hcond : s.fr.mirror = s.fr ∧ s.bK = s.wK.flipRank then
    match s.wK with
    | .two a b _ =>
      if hpk : pairKey a ≠ pairKey b then
        let ca := isAnyChk s.fr a
        let cb := isAnyChk s.fr b
        if !ca && !cb then
          if pairKey a < pairKey b then
            let w' := KnightSet.mkTwo a.flipRank b (fun hEq => hpk (by rw [← pairKey_flipRank a, hEq]))
            { s with wK := w', bK := w'.flipRank }
          else
            let w' := KnightSet.mkTwo a b.flipRank (fun hEq => hpk (by rw [hEq, pairKey_flipRank b]))
            { s with wK := w', bK := w'.flipRank }
        else if !ca then
          let w' := KnightSet.mkTwo a.flipRank b (fun hEq => hpk (by rw [← pairKey_flipRank a, hEq]))
          { s with wK := w', bK := w'.flipRank }
        else if !cb then
          let w' := KnightSet.mkTwo a b.flipRank (fun hEq => hpk (by rw [hEq, pairKey_flipRank b]))
          { s with wK := w', bK := w'.flipRank }
        else s
      else s
    | .zero => s
    | .one _ => s
  else s

private theorem invI4_step_helper (fr : C0Frame) (hm : fr.mirror = fr) (stm : Color)
    (a b : Sq) (hne : a ≠ b) (hpk : pairKey a ≠ pairKey b) :
    let w := KnightSet.mkTwo a b hne
    let s : C0State := ⟨fr, w, w.flipRank, stm⟩
    invI4_pairSwap s =
      let ca := isAnyChk fr a
      let cb := isAnyChk fr b
      if !ca && !cb then
        if pairKey a < pairKey b then
          let w' := KnightSet.mkTwo a.flipRank b (fun hEq => hpk (by rw [← pairKey_flipRank a, hEq]))
          { s with wK := w', bK := w'.flipRank }
        else
          let w' := KnightSet.mkTwo a b.flipRank (fun hEq => hpk (by rw [hEq, pairKey_flipRank b]))
          { s with wK := w', bK := w'.flipRank }
      else if !ca then
        let w' := KnightSet.mkTwo a.flipRank b (fun hEq => hpk (by rw [← pairKey_flipRank a, hEq]))
        { s with wK := w', bK := w'.flipRank }
      else if !cb then
        let w' := KnightSet.mkTwo a b.flipRank (fun hEq => hpk (by rw [hEq, pairKey_flipRank b]))
        { s with wK := w', bK := w'.flipRank }
      else s := by
  intro w s
  unfold invI4_pairSwap
  rw [dite_pos ⟨hm, rfl⟩]
  dsimp only [s, w, KnightSet.mkTwo]
  by_cases hlt : sqIdx a < sqIdx b
  · rw [dite_pos hlt]; dsimp only
    rw [dite_pos hpk]
  · rw [dite_neg hlt]; dsimp only
    have hpk' : pairKey b ≠ pairKey a := fun h => hpk h.symm
    rw [dite_pos hpk']
    cases hca : isAnyChk fr a <;> cases hcb : isAnyChk fr b
    · -- both non-checking: `pairKey b < pairKey a ↔ ¬ pairKey a < pairKey b` since `pairKey a ≠ pairKey b`
      by_cases hltpk : pairKey a < pairKey b
      · have hnot : ¬ pairKey b < pairKey a := Nat.not_lt_of_ge (Nat.le_of_lt hltpk)
        rw [ite_neg hnot, ite_pos hltpk]
        have heq : KnightSet.mkTwo b a.flipRank (fun hEq => hpk' (by rw [hEq, pairKey_flipRank a])) =
                   KnightSet.mkTwo a.flipRank b (fun hEq => hpk (by rw [← pairKey_flipRank a, hEq])) :=
          KnightSet.mkTwo_comm _ _ _
        exact congrArg (fun k => C0State.mk fr k k.flipRank stm) heq
      · have hgt : pairKey b < pairKey a :=
          Nat.lt_of_le_of_ne (Nat.le_of_not_lt hltpk) (fun h => hpk h.symm)
        rw [ite_pos hgt, ite_neg hltpk]
        have heq : KnightSet.mkTwo b.flipRank a (fun hEq => hpk' (by rw [← pairKey_flipRank b, hEq])) =
                   KnightSet.mkTwo a b.flipRank (fun hEq => hpk (by rw [hEq, pairKey_flipRank b])) :=
          KnightSet.mkTwo_comm _ _ _
        exact congrArg (fun k => C0State.mk fr k k.flipRank stm) heq
    · have heq : KnightSet.mkTwo b a.flipRank (fun hEq => hpk' (by rw [hEq, pairKey_flipRank a])) =
                 KnightSet.mkTwo a.flipRank b (fun hEq => hpk (by rw [← pairKey_flipRank a, hEq])) :=
        KnightSet.mkTwo_comm _ _ _
      exact congrArg (fun k => C0State.mk fr k k.flipRank stm) heq
    · have heq : KnightSet.mkTwo b.flipRank a (fun hEq => hpk' (by rw [← pairKey_flipRank b, hEq])) =
                 KnightSet.mkTwo a b.flipRank (fun hEq => hpk (by rw [hEq, pairKey_flipRank b])) :=
        KnightSet.mkTwo_comm _ _ _
      exact congrArg (fun k => C0State.mk fr k k.flipRank stm) heq
    · rfl

theorem invI4_pairSwap_invol (s : C0State) : invI4_pairSwap (invI4_pairSwap s) = s := by
  by_cases hcond : s.fr.mirror = s.fr ∧ s.bK = s.wK.flipRank
  · rcases s with ⟨fr, wK, bK, stm⟩
    dsimp only at hcond
    rcases hcond with ⟨hm, hbk⟩
    subst bK
    cases wK with
    | zero =>
      have hfix : invI4_pairSwap ⟨fr, .zero, KnightSet.zero.flipRank, stm⟩ = ⟨fr, .zero, KnightSet.zero.flipRank, stm⟩ := by
        unfold invI4_pairSwap; rw [dite_pos ⟨hm, rfl⟩]
      rw [hfix, hfix]
    | one sq0 =>
      have hfix : invI4_pairSwap ⟨fr, .one sq0, (KnightSet.one sq0).flipRank, stm⟩ = ⟨fr, .one sq0, (KnightSet.one sq0).flipRank, stm⟩ := by
        unfold invI4_pairSwap; rw [dite_pos ⟨hm, rfl⟩]
      rw [hfix, hfix]
    | two a b hlt =>
      have hne : a ≠ b := fun h => Nat.lt_irrefl _ (h ▸ hlt)
      have h2eq := KnightSet.two_eq_mkTwo a b hlt
      by_cases hpk : pairKey a ≠ pairKey b
      · rw [h2eq]
        rw [invI4_step_helper fr hm stm a b hne hpk]
        dsimp only
        cases hca : isAnyChk fr a <;> cases hcb : isAnyChk fr b
        · rw [ite_pos (by decide : (!false && !false) = true)]
          by_cases hltpk : pairKey a < pairKey b
          · rw [ite_pos hltpk]
            have hpk' : pairKey a.flipRank ≠ pairKey b := by rw [pairKey_flipRank]; exact hpk
            have hne' : a.flipRank ≠ b := fun hEq => hpk (by rw [← pairKey_flipRank a, hEq])
            rw [invI4_step_helper fr hm stm a.flipRank b hne' hpk']
            dsimp only
            rw [isAnyChk_flipRank_of_mirror fr hm a, hca, hcb,
                ite_pos (by decide : (!false && !false) = true),
                ite_pos (by rw [pairKey_flipRank]; exact hltpk)]
            have hmk : KnightSet.mkTwo a.flipRank.flipRank b (fun hEq => hpk' (by rw [← pairKey_flipRank a.flipRank, hEq])) =
                       KnightSet.mkTwo a b hne :=
              KnightSet.ext_two (Or.inl ⟨Sq.flipRank_invol a, rfl⟩)
            exact congrArg (fun k => C0State.mk fr k k.flipRank stm) hmk
          · rw [ite_neg hltpk]
            have hpk' : pairKey a ≠ pairKey b.flipRank := by rw [pairKey_flipRank]; exact hpk
            have hne' : a ≠ b.flipRank := fun hEq => hpk (by rw [hEq, pairKey_flipRank b])
            rw [invI4_step_helper fr hm stm a b.flipRank hne' hpk']
            dsimp only
            rw [isAnyChk_flipRank_of_mirror fr hm b, hca, hcb,
                ite_pos (by decide : (!false && !false) = true),
                ite_neg (by rw [pairKey_flipRank]; exact hltpk)]
            have hmk : KnightSet.mkTwo a b.flipRank.flipRank (fun hEq => hpk' (by rw [hEq, pairKey_flipRank b.flipRank])) =
                       KnightSet.mkTwo a b hne :=
              KnightSet.ext_two (Or.inl ⟨rfl, Sq.flipRank_invol b⟩)
            exact congrArg (fun k => C0State.mk fr k k.flipRank stm) hmk
        · rw [ite_neg (by decide : ¬ ((!false && !true) = true)), ite_pos (by decide : (!false) = true)]
          have hpk' : pairKey a.flipRank ≠ pairKey b := by rw [pairKey_flipRank]; exact hpk
          have hne' : a.flipRank ≠ b := fun hEq => hpk (by rw [← pairKey_flipRank a, hEq])
          rw [invI4_step_helper fr hm stm a.flipRank b hne' hpk']
          dsimp only
          rw [isAnyChk_flipRank_of_mirror fr hm a, hca, hcb,
              ite_neg (by decide : ¬ ((!false && !true) = true)), ite_pos (by decide : (!false) = true)]
          have hmk : KnightSet.mkTwo a.flipRank.flipRank b (fun hEq => hpk' (by rw [← pairKey_flipRank a.flipRank, hEq])) =
                     KnightSet.mkTwo a b hne :=
            KnightSet.ext_two (Or.inl ⟨Sq.flipRank_invol a, rfl⟩)
          exact congrArg (fun k => C0State.mk fr k k.flipRank stm) hmk
        · rw [ite_neg (by decide : ¬ ((!true && !false) = true)), ite_neg (by decide : ¬ ((!true) = true)),
              ite_pos (by decide : (!false) = true)]
          have hpk' : pairKey a ≠ pairKey b.flipRank := by rw [pairKey_flipRank]; exact hpk
          have hne' : a ≠ b.flipRank := fun hEq => hpk (by rw [hEq, pairKey_flipRank b])
          rw [invI4_step_helper fr hm stm a b.flipRank hne' hpk']
          dsimp only
          rw [isAnyChk_flipRank_of_mirror fr hm b, hca, hcb,
              ite_neg (by decide : ¬ ((!true && !false) = true)), ite_neg (by decide : ¬ ((!true) = true)),
              ite_pos (by decide : (!false) = true)]
          have hmk : KnightSet.mkTwo a b.flipRank.flipRank (fun hEq => hpk' (by rw [hEq, pairKey_flipRank b.flipRank])) =
                     KnightSet.mkTwo a b hne :=
            KnightSet.ext_two (Or.inl ⟨rfl, Sq.flipRank_invol b⟩)
          exact congrArg (fun k => C0State.mk fr k k.flipRank stm) hmk
        · rw [ite_neg (by decide : ¬ ((!true && !true) = true)), ite_neg (by decide : ¬ ((!true) = true)),
              ite_neg (by decide : ¬ ((!true) = true))]
          rw [invI4_step_helper fr hm stm a b hne hpk]; dsimp only
          rw [hca, hcb, ite_neg (by decide : ¬ ((!true && !true) = true)),
              ite_neg (by decide : ¬ ((!true) = true)), ite_neg (by decide : ¬ ((!true) = true))]
      · have hfix : invI4_pairSwap ⟨fr, KnightSet.two a b hlt, (KnightSet.two a b hlt).flipRank, stm⟩ =
                    ⟨fr, KnightSet.two a b hlt, (KnightSet.two a b hlt).flipRank, stm⟩ := by
          unfold invI4_pairSwap; rw [dite_pos ⟨hm, rfl⟩]; dsimp only; rw [dite_neg hpk]
        rw [hfix, hfix]
  · unfold invI4_pairSwap; rw [dite_neg hcond, dite_neg hcond]

def involI4 : Invol C0State where
  fn := invI4_pairSwap
  invol := invI4_pairSwap_invol

/-- Exact `75`-state symmetric core (`5 × 5 × 3`): `0`-seal `tauBoard`-fixed frames with
    `wK = wkCheckSqs fr`, `bK = bkCheckSqs fr`, and `stm = white`. -/
def wkCheckSet (fr : C0Frame) : KnightSet :=
  KnightSet.mkTwo (wkCheckSqs fr).1 (wkCheckSqs fr).2 (wkCheckSqs_props fr).1

def bkCheckSet (fr : C0Frame) : KnightSet :=
  KnightSet.mkTwo (bkCheckSqs fr).1 (bkCheckSqs fr).2 (bkCheckSqs_props fr).1

theorem wkCheckSet_flipRank (fr : C0Frame) (hm : fr.mirror = fr) :
    (wkCheckSet fr).flipRank = bkCheckSet fr := by
  unfold wkCheckSet bkCheckSet
  rw [KnightSet.flipRank_mkTwo]
  have h := bkCheckSqs_mirror fr
  rw [hm] at h
  have h1 : (wkCheckSqs fr).1.flipRank = (bkCheckSqs fr).1 := (congrArg Prod.fst h).symm
  have h2 : (wkCheckSqs fr).2.flipRank = (bkCheckSqs fr).2 := (congrArg Prod.snd h).symm
  exact KnightSet.ext_two (Or.inl ⟨h1, h2⟩)

def C0Core75 (s : C0State) : Prop :=
  s.fr.wA.isUnsealed = true ∧ s.fr.wH.isUnsealed = true ∧
  s.fr.bA = s.fr.wA ∧ s.fr.bH = s.fr.wH ∧ s.fr.qkB = s.fr.qkW ∧
  s.wK = wkCheckSet s.fr ∧ s.bK = bkCheckSet s.fr ∧ s.stm = .white

instance instDecidableC0Core75 : DecidablePred C0Core75 := fun s =>
  inferInstanceAs (Decidable (
    s.fr.wA.isUnsealed = true ∧ s.fr.wH.isUnsealed = true ∧
    s.fr.bA = s.fr.wA ∧ s.fr.bH = s.fr.wH ∧ s.fr.qkB = s.fr.qkW ∧
    s.wK = wkCheckSet s.fr ∧ s.bK = bkCheckSet s.fr ∧ s.stm = .white))

theorem C0Core75_sound (s : C0State) (h : C0Core75 s) :
    C0Legal s ∧ C0CheckFree s ∧ tauBoard s = s ∧ invI6_sealFlip s = s ∧ invI4_pairSwap s = s := by
  rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
  rcases h with ⟨hwA, hwH, hbA, hbH, hqk, hwK, hbK, hstm⟩
  dsimp only at hwA hwH hbA hbH hqk hwK hbK hstm
  subst bA; subst bH; subst qkB; subst wK; subst bK; subst stm
  let fr : C0Frame := ⟨wA, wH, wA, wH, qkW, qkW⟩
  have hfrM : fr.mirror = fr := by
    unfold C0Frame.mirror fr
    have h1 : wA.mirror = wA := by cases wA <;> first | rfl | exact absurd hwA (by decide)
    have h2 : wH.mirror = wH := by cases wH <;> first | rfl | exact absurd hwH (by decide)
    simp [h1, h2]
  have hfrValid : fr.valid = true ∧ fr.fW = 2 ∧ fr.fB = 2 := by
    cases wA <;> cases wH <;> first | exact ⟨rfl, rfl, rfl⟩ | exact absurd hwA (by decide) | exact absurd hwH (by decide)
  have hwp := wkCheckSqs_props fr
  have hbp := bkCheckSqs_props fr
  have hpar : xor (mW ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩)
                  (mB ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩) = false := by
    unfold mW mB baseMW baseMB wkCheckSet bkCheckSet; dsimp only [fr]
    rw [KnightSet.colorParity_mkTwo, KnightSet.colorParity_mkTwo]
    cases wA <;> cases wH <;> cases qkW <;>
      first | rfl | exact absurd hwA (by decide) | exact absurd hwH (by decide)
  have hcf : C0CheckFree ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩ := by
    unfold C0CheckFree wkCheckSet bkCheckSet; dsimp only
    rw [KnightSet.mem_mkTwo, KnightSet.mem_mkTwo, KnightSet.mem_mkTwo, KnightSet.mem_mkTwo]
    cases qkW <;> exact ⟨rfl, rfl, rfl, rfl⟩
  have hL : C0Legal ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩ := by
    refine ⟨⟨hfrValid.1,
             (KnightSet.card_mkTwo (wkCheckSqs fr).1 (wkCheckSqs fr).2 hwp.1).trans hfrValid.2.1.symm,
             (KnightSet.card_mkTwo (bkCheckSqs fr).1 (bkCheckSqs fr).2 hbp.1).trans hfrValid.2.2.symm,
             ?_, ?_, ?_⟩, hpar, ?_⟩
    · intro q _ hmq
      unfold wkCheckSet at hmq; rw [KnightSet.mem_mkTwo] at hmq
      cases h1 : (q == (wkCheckSqs fr).1) with
      | true => rw [eq_of_beq h1]; exact hwp.2.2.1
      | false => rw [h1] at hmq; rw [eq_of_beq hmq]; exact hwp.2.2.2.1
    · intro q _ hmq
      unfold bkCheckSet at hmq; rw [KnightSet.mem_mkTwo] at hmq
      cases h1 : (q == (bkCheckSqs fr).1) with
      | true => rw [eq_of_beq h1]; exact hbp.2.2.1
      | false => rw [h1] at hmq; rw [eq_of_beq hmq]; exact hbp.2.2.2.1
    · intro q _ ⟨hw, hb⟩
      unfold wkCheckSet at hw; unfold bkCheckSet at hb
      rw [KnightSet.mem_mkTwo] at hw hb
      cases h1 : (q == (wkCheckSqs fr).1) with
      | true =>
        rw [eq_of_beq h1] at hb
        cases h2 : ((wkCheckSqs fr).1 == (bkCheckSqs fr).1) with
        | true => exact hwp.2.2.2.2.1 (eq_of_beq h2)
        | false => rw [h2] at hb; exact hwp.2.2.2.2.2.1 (eq_of_beq hb)
      | false =>
        rw [h1] at hw; rw [eq_of_beq hw] at hb
        cases h2 : ((wkCheckSqs fr).2 == (bkCheckSqs fr).1) with
        | true => exact hwp.2.2.2.2.2.2.1 (eq_of_beq h2)
        | false => rw [h2] at hb; exact hwp.2.2.2.2.2.2.2 (eq_of_beq hb)
    · exact ⟨hcf.1, hcf.2.1, fun ⟨h1, _⟩ => by rw [hcf.2.2.1] at h1; cases h1⟩
  have htau : tauBoard ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩ =
              ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩ := by
    unfold tauBoard; dsimp only
    have hbf : (bkCheckSet fr).flipRank = wkCheckSet fr := by
      rw [← wkCheckSet_flipRank fr hfrM, KnightSet.flipRank_invol]
    rw [hfrM, hbf, wkCheckSet_flipRank fr hfrM]
  have h6 : invI6_sealFlip ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩ =
            ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩ := by
    unfold invI6_sealFlip fr; dsimp only
    have h1 : wA.mirror = wA := by cases wA <;> first | rfl | exact absurd hwA (by decide)
    have h2 : wH.mirror = wH := by cases wH <;> first | rfl | exact absurd hwH (by decide)
    simp [h1, h2]
  have h4 : invI4_pairSwap ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩ =
            ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩ := by
    have hbkF : bkCheckSet fr = (wkCheckSet fr).flipRank := (wkCheckSet_flipRank fr hfrM).symm
    have hpk : pairKey (wkCheckSqs fr).1 ≠ pairKey (wkCheckSqs fr).2 := by
      have hgen : ∀ q : QKState,
          pairKey (if q.kingOnD then (sqC3, sqE3) else (sqD3, sqF3)).1 ≠
          pairKey (if q.kingOnD then (sqC3, sqE3) else (sqD3, sqF3)).2 := fun q => by cases q <;> decide
      exact hgen qkW
    have hc1 : isAnyChk fr (wkCheckSqs fr).1 = true := by unfold isAnyChk isWkChk; simp
    have hc2 : isAnyChk fr (wkCheckSqs fr).2 = true := by unfold isAnyChk isWkChk; simp
    rw [hbkF]
    unfold wkCheckSet
    rw [invI4_step_helper fr hfrM .white (wkCheckSqs fr).1 (wkCheckSqs fr).2 hwp.1 hpk]
    dsimp only
    rw [hc1, hc2, ite_neg (by decide : ¬ ((!true && !true) = true)),
        ite_neg (by decide : ¬ ((!true) = true)), ite_neg (by decide : ¬ ((!true) = true))]
  exact ⟨hL, hcf, htau, h6, h4⟩

private theorem invI4_preserves_and_fix (s : C0State)
    (hL : C0Legal s) (hcf : C0CheckFree s) (htau : tauBoard s = s) (h6 : invI6_sealFlip s = s) :
    (C0Legal (invI4_pairSwap s) ∧ C0CheckFree (invI4_pairSwap s) ∧
      tauBoard (invI4_pairSwap s) = invI4_pairSwap s ∧
      invI6_sealFlip (invI4_pairSwap s) = invI4_pairSwap s) ∧
    (invI4_pairSwap s = s → C0Core75 s) := by
  have h0 := tauFix_and_I6Fix_forces_zeroSeals_22 s hL htau h6
  rcases h0 with ⟨hstm, hwA, hwH, hbA, hbH, hqk, _, _, hfW, hfB, hwc, hbc, hbk⟩
  have hfrM : s.fr.mirror = s.fr := congrArg C0State.fr htau
  cases hwK : s.wK with
  | zero => rw [hwK] at hwc; cases hwc
  | one _ => rw [hwK] at hwc; cases hwc
  | two a b hlt =>
    have hne : a ≠ b := fun h => Nat.lt_irrefl _ (h ▸ hlt)
    have hpk : pairKey a ≠ pairKey b := by
      intro hEq
      cases (pairKey_eq_iff a b).mp hEq with
      | inl he => exact hne he
      | inr hf =>
        have hwa : s.wK.mem a = true := by rw [hwK]; unfold KnightSet.mem; simp
        have hba : s.bK.mem a = true := by
          have hbm : (KnightSet.two a b hlt).flipRank.mem b.flipRank = true := by
            rw [KnightSet.mem_flipRank]; unfold KnightSet.mem; simp
          rw [hbk, hwK]
          exact Eq.mpr (congrArg (fun sq => (KnightSet.two a b hlt).flipRank.mem sq = true) hf) hbm
        exact hL.1.2.2.2.2.2 a (Sq.mem_all a) ⟨hwa, hba⟩
    have h2eq := KnightSet.two_eq_mkTwo a b hlt
    have hsEq : s = ⟨s.fr, KnightSet.mkTwo a b hne, (KnightSet.mkTwo a b hne).flipRank, .white⟩ := by
      rcases s with ⟨fr, wK', bK', stm'⟩
      dsimp only at hstm hbk hwK
      subst hstm; subst hbk; subst hwK; rw [h2eq]
    -- Helper proving replacing `x` by `x.flipRank` (when `isAnyChk x = false`) preserves everything!
    have hFlipGood : ∀ (x y : Sq) (hxy : x ≠ y) (hpkxy : pairKey x ≠ pairKey y),
        s.wK = KnightSet.mkTwo x y hxy → isAnyChk s.fr x = false →
        let w' := KnightSet.mkTwo x.flipRank y (fun hEq => hpkxy (by rw [← pairKey_flipRank x, hEq]))
        let s' : C0State := ⟨s.fr, w', w'.flipRank, .white⟩
        C0Legal s' ∧ C0CheckFree s' ∧ tauBoard s' = s' ∧ invI6_sealFlip s' = s' := by
      intro x y hxy hpkxy hwEq hnx w' s'
      have hwx : s.wK.mem x = true := by rw [hwEq, KnightSet.mem_mkTwo]; simp
      have hwy : s.wK.mem y = true := by rw [hwEq, KnightSet.mem_mkTwo]; simp
      have hoccX : frameOcc s.fr x = false := hL.1.2.2.2.1 x (Sq.mem_all x) hwx
      have hoccXF : frameOcc s.fr x.flipRank = false := by
        rw [← hfrM, frameOcc_mirror]; exact hoccX
      have hoccY : frameOcc s.fr y = false := hL.1.2.2.2.1 y (Sq.mem_all y) hwy
      have hoccYF : frameOcc s.fr y.flipRank = false := by
        rw [← hfrM, frameOcc_mirror]; exact hoccY
      have hnxF : isAnyChk s.fr x.flipRank = false := by
        rw [isAnyChk_flipRank_of_mirror s.fr hfrM x]; exact hnx
      have hcf' : C0CheckFree s' := by
        have hbk1 : isBkChk s.fr x.flipRank = false := by
          unfold isAnyChk at hnxF
          cases h1 : isWkChk s.fr x.flipRank <;> cases h2 : isBkChk s.fr x.flipRank <;>
            rw [h1, h2] at hnxF <;> first | rfl | cases hnxF
        have hwk1 : isWkChk s.fr x.flipRank = false := by
          unfold isAnyChk at hnxF
          cases h1 : isWkChk s.fr x.flipRank <;> cases h2 : isBkChk s.fr x.flipRank <;>
            rw [h1, h2] at hnxF <;> first | rfl | cases hnxF
        have hbkX : isBkChk s.fr x = false := by
          unfold isAnyChk at hnx
          cases h1 : isWkChk s.fr x <;> cases h2 : isBkChk s.fr x <;>
            rw [h1, h2] at hnx <;> first | rfl | cases hnx
        have hwkX : isWkChk s.fr x = false := by
          unfold isAnyChk at hnx
          cases h1 : isWkChk s.fr x <;> cases h2 : isBkChk s.fr x <;>
            rw [h1, h2] at hnx <;> first | rfl | cases hnx
        have hne1 : ∀ (c q : Sq), isBkChk s.fr q = false → (c = (bkCheckSqs s.fr).1 ∨ c = (bkCheckSqs s.fr).2) → (c == q) = false := by
          intro c q hnb hc; unfold isBkChk at hnb
          rcases hc with rfl | rfl
          · by_cases hEq : (bkCheckSqs s.fr).1 = q
            · subst hEq; simp at hnb
            · exact beq_eq_false_iff_ne.mpr hEq
          · by_cases hEq : (bkCheckSqs s.fr).2 = q
            · subst hEq; simp at hnb
            · exact beq_eq_false_iff_ne.mpr hEq
        have hne2 : ∀ (c q : Sq), isWkChk s.fr q = false → (c = (wkCheckSqs s.fr).1 ∨ c = (wkCheckSqs s.fr).2) → (c == q) = false := by
          intro c q hnw hc; unfold isWkChk at hnw
          rcases hc with rfl | rfl
          · by_cases hEq : (wkCheckSqs s.fr).1 = q
            · subst hEq; simp at hnw
            · exact beq_eq_false_iff_ne.mpr hEq
          · by_cases hEq : (wkCheckSqs s.fr).2 = q
            · subst hEq; simp at hnw
            · exact beq_eq_false_iff_ne.mpr hEq
        have hy_nbk1 : ((bkCheckSqs s.fr).1 == y) = false := by
          have h := hcf.1; rw [hwEq, KnightSet.mem_mkTwo] at h
          cases h1 : ((bkCheckSqs s.fr).1 == x) <;> cases h2 : ((bkCheckSqs s.fr).1 == y) <;>
            rw [h1, h2] at h <;> first | rfl | cases h
        have hy_nbk2 : ((bkCheckSqs s.fr).2 == y) = false := by
          have h := hcf.2.1; rw [hwEq, KnightSet.mem_mkTwo] at h
          cases h1 : ((bkCheckSqs s.fr).2 == x) <;> cases h2 : ((bkCheckSqs s.fr).2 == y) <;>
            rw [h1, h2] at h <;> first | rfl | cases h
        have hyf_nwk1 : ((wkCheckSqs s.fr).1 == y.flipRank) = false := by
          have h := hcf.2.2.1; rw [hbk, hwEq, KnightSet.flipRank_mkTwo, KnightSet.mem_mkTwo] at h
          cases h1 : ((wkCheckSqs s.fr).1 == x.flipRank) <;> cases h2 : ((wkCheckSqs s.fr).1 == y.flipRank) <;>
            rw [h1, h2] at h <;> first | rfl | cases h
        have hyf_nwk2 : ((wkCheckSqs s.fr).2 == y.flipRank) = false := by
          have h := hcf.2.2.2; rw [hbk, hwEq, KnightSet.flipRank_mkTwo, KnightSet.mem_mkTwo] at h
          cases h1 : ((wkCheckSqs s.fr).2 == x.flipRank) <;> cases h2 : ((wkCheckSqs s.fr).2 == y.flipRank) <;>
            rw [h1, h2] at h <;> first | rfl | cases h
        unfold C0CheckFree s' w'; dsimp only
        rw [KnightSet.flipRank_mkTwo,
            KnightSet.mem_mkTwo, KnightSet.mem_mkTwo, KnightSet.mem_mkTwo, KnightSet.mem_mkTwo,
            Sq.flipRank_invol]
        rw [hne1 _ _ hbk1 (Or.inl rfl), hne1 _ _ hbk1 (Or.inr rfl), hy_nbk1, hy_nbk2,
            hne2 _ _ hwkX (Or.inl rfl), hne2 _ _ hwkX (Or.inr rfl), hyf_nwk1, hyf_nwk2]
        exact ⟨rfl, rfl, rfl, rfl⟩
      have hpar' : xor (mW s') (mB s') = false := by
        have hpar0 := hL.2.1; rw [hstm] at hpar0
        unfold mW mB at hpar0 ⊢; dsimp only [s', w']
        rw [hbk, hwEq] at hpar0
        rw [KnightSet.flipRank_mkTwo, KnightSet.colorParity_mkTwo, KnightSet.colorParity_mkTwo,
            Sq.flipRank_invol, sqColor_flipRank x, sqColor_flipRank y]
        rw [KnightSet.flipRank_mkTwo, KnightSet.colorParity_mkTwo, KnightSet.colorParity_mkTwo,
            sqColor_flipRank x, sqColor_flipRank y] at hpar0
        cases h1 : baseMW s.fr <;> cases h2 : baseMB s.fr <;> cases h3 : sqColor x <;> cases h4 : sqColor y <;>
          rw [h1, h2, h3, h4] at hpar0 <;> first | rfl | cases hpar0
      have hL' : C0Legal s' := by
        have hne' : x.flipRank ≠ y := fun hEq => hpkxy (by rw [← pairKey_flipRank x, hEq])
        refine ⟨⟨hL.1.1, (KnightSet.card_mkTwo x.flipRank y hne').trans hfW.symm,
                 ((KnightSet.card_flipRank w').trans (KnightSet.card_mkTwo x.flipRank y hne')).trans hfB.symm,
                 ?_, ?_, ?_⟩, hpar', ⟨hcf'.1, hcf'.2.1, fun ⟨h1, _⟩ => by rw [hcf'.2.2.1] at h1; cases h1⟩⟩
        · intro q _ hm
          dsimp only [s', w'] at hm; rw [KnightSet.mem_mkTwo] at hm
          cases h1 : (q == x.flipRank) with
          | true => rw [eq_of_beq h1]; exact hoccXF
          | false => rw [h1] at hm; rw [eq_of_beq hm]; exact hoccY
        · intro q _ hm
          dsimp only [s', w'] at hm; rw [KnightSet.flipRank_mkTwo, KnightSet.mem_mkTwo, Sq.flipRank_invol] at hm
          cases h1 : (q == x) with
          | true => rw [eq_of_beq h1]; exact hoccX
          | false => rw [h1] at hm; rw [eq_of_beq hm]; exact hoccYF
        · intro q _ ⟨hw, hb⟩
          dsimp only [s', w'] at hw hb
          rw [KnightSet.mem_mkTwo] at hw
          rw [KnightSet.flipRank_mkTwo, KnightSet.mem_mkTwo, Sq.flipRank_invol] at hb
          cases h1 : (q == x.flipRank) with
          | true =>
            rw [eq_of_beq h1] at hb
            cases h2 : (x.flipRank == x) with
            | true => exact flipRank_ne_self x (eq_of_beq h2)
            | false =>
              rw [h2] at hb
              exact hpkxy (by rw [← pairKey_flipRank x, eq_of_beq hb, pairKey_flipRank y])
          | false =>
            rw [h1] at hw; rw [eq_of_beq hw] at hb
            cases h2 : (y == x) with
            | true => exact hxy (eq_of_beq h2).symm
            | false => rw [h2] at hb; exact flipRank_ne_self y (eq_of_beq hb).symm
      have htau' : tauBoard s' = s' := by
        unfold tauBoard s'; dsimp only; rw [hfrM, KnightSet.flipRank_invol]
      have h6' : invI6_sealFlip s' = s' := by
        unfold invI6_sealFlip s'; dsimp only
        have hfr6 := congrArg C0State.fr h6
        exact congrArg (fun f => C0State.mk f w' w'.flipRank .white) hfr6
      exact ⟨hL', hcf', htau', h6'⟩
    have hstep := invI4_step_helper s.fr hfrM .white a b hne hpk
    dsimp only at hstep
    rw [← hsEq] at hstep
    constructor
    · rw [hstep]
      cases hca : isAnyChk s.fr a <;> cases hcb : isAnyChk s.fr b
      · rw [ite_pos (by decide : (!false && !false) = true)]
        by_cases hltpk : pairKey a < pairKey b
        · rw [ite_pos hltpk]
          exact hFlipGood a b hne hpk (hwK.trans h2eq) hca
        · rw [ite_neg hltpk]
          have hFlip := hFlipGood b a hne.symm (fun h => hpk h.symm) ((hwK.trans h2eq).trans (KnightSet.mkTwo_comm a b hne)) hcb
          have hneb : b.flipRank ≠ a := fun hEq => hpk ((pairKey_flipRank b).symm.trans (congrArg pairKey hEq)).symm
          have hmk : KnightSet.mkTwo b.flipRank a hneb =
                     KnightSet.mkTwo a b.flipRank (fun hEq => hpk (by rw [hEq, pairKey_flipRank b])) :=
            KnightSet.mkTwo_comm b.flipRank a hneb
          simpa only [hmk] using hFlip
      · rw [ite_neg (by decide : ¬ ((!false && !true) = true)), ite_pos (by decide : (!false) = true)]
        exact hFlipGood a b hne hpk (hwK.trans h2eq) hca
      · rw [ite_neg (by decide : ¬ ((!true && !false) = true)), ite_neg (by decide : ¬ ((!true) = true)),
            ite_pos (by decide : (!false) = true)]
        have hFlip := hFlipGood b a hne.symm (fun h => hpk h.symm) ((hwK.trans h2eq).trans (KnightSet.mkTwo_comm a b hne)) hcb
        have hneb : b.flipRank ≠ a := fun hEq => hpk ((pairKey_flipRank b).symm.trans (congrArg pairKey hEq)).symm
        have hmk : KnightSet.mkTwo b.flipRank a hneb =
                   KnightSet.mkTwo a b.flipRank (fun hEq => hpk (by rw [hEq, pairKey_flipRank b])) :=
          KnightSet.mkTwo_comm b.flipRank a hneb
        simpa only [hmk] using hFlip
      · rw [ite_neg (by decide : ¬ ((!true && !true) = true)), ite_neg (by decide : ¬ ((!true) = true)),
            ite_neg (by decide : ¬ ((!true) = true))]
        exact ⟨hL, hcf, htau, h6⟩
    · intro hfix
      -- If fixed by `I4`, then BOTH `isAnyChk a = true` and `isAnyChk b = true`!
      have hBothChk : isAnyChk s.fr a = true ∧ isAnyChk s.fr b = true := by
        rw [hstep] at hfix
        have hneFlipA : KnightSet.mkTwo a.flipRank b (fun hEq => hpk (by rw [← pairKey_flipRank a, hEq])) ≠
                        KnightSet.mkTwo a b hne := by
          intro hEq
          have hm := congrArg (fun k => k.mem a) hEq
          rw [KnightSet.mem_mkTwo, KnightSet.mem_mkTwo] at hm
          have h1 : (a == a.flipRank) = false := beq_eq_false_iff_ne.mpr (flipRank_ne_self a).symm
          have h2 : (a == b) = false := beq_eq_false_iff_ne.mpr hne
          rw [h1, h2] at hm; simp at hm
        have hneFlipB : KnightSet.mkTwo a b.flipRank (fun hEq => hpk (by rw [hEq, pairKey_flipRank b])) ≠
                        KnightSet.mkTwo a b hne := by
          intro hEq
          have hm := congrArg (fun k => k.mem b) hEq
          rw [KnightSet.mem_mkTwo, KnightSet.mem_mkTwo] at hm
          have h1 : (b == a) = false := beq_eq_false_iff_ne.mpr hne.symm
          have h2 : (b == b.flipRank) = false := beq_eq_false_iff_ne.mpr (flipRank_ne_self b).symm
          rw [h1, h2] at hm; simp at hm
        cases hca : isAnyChk s.fr a <;> cases hcb : isAnyChk s.fr b
        · rw [hca, hcb, ite_pos (by decide : (!false && !false) = true)] at hfix
          by_cases hltpk : pairKey a < pairKey b
          · rw [ite_pos hltpk] at hfix
            exact absurd ((congrArg C0State.wK hfix).trans (hwK.trans h2eq)) hneFlipA
          · rw [ite_neg hltpk] at hfix
            exact absurd ((congrArg C0State.wK hfix).trans (hwK.trans h2eq)) hneFlipB
        · rw [hca, hcb, ite_neg (by decide : ¬ ((!false && !true) = true)),
              ite_pos (by decide : (!false) = true)] at hfix
          exact absurd ((congrArg C0State.wK hfix).trans (hwK.trans h2eq)) hneFlipA
        · rw [hca, hcb, ite_neg (by decide : ¬ ((!true && !false) = true)),
              ite_neg (by decide : ¬ ((!true) = true)), ite_pos (by decide : (!false) = true)] at hfix
          exact absurd ((congrArg C0State.wK hfix).trans (hwK.trans h2eq)) hneFlipB
        · exact ⟨rfl, rfl⟩
      -- Since `C0CheckFree s`, `wK` avoids `bkCheckSqs`, so BOTH `a` and `b` lie in `wkCheckSqs`!
      have hInWk : ∀ q, s.wK.mem q = true → isAnyChk s.fr q = true →
          q = (wkCheckSqs s.fr).1 ∨ q = (wkCheckSqs s.fr).2 := by
        intro q hmq hchk
        have hnbk : isBkChk s.fr q = false := by
          unfold isBkChk
          have h1 : (q == (bkCheckSqs s.fr).1) = false := by
            cases hc : (q == (bkCheckSqs s.fr).1) with
            | false => rfl
            | true => rw [eq_of_beq hc] at hmq; rw [hcf.1] at hmq; cases hmq
          have h2 : (q == (bkCheckSqs s.fr).2) = false := by
            cases hc : (q == (bkCheckSqs s.fr).2) with
            | false => rfl
            | true => rw [eq_of_beq hc] at hmq; rw [hcf.2.1] at hmq; cases hmq
          rw [h1, h2]; rfl
        unfold isAnyChk at hchk; rw [hnbk, Bool.or_false] at hchk
        unfold isWkChk at hchk
        cases h1 : (q == (wkCheckSqs s.fr).1) with
        | true => exact Or.inl (eq_of_beq h1)
        | false => rw [h1] at hchk; exact Or.inr (eq_of_beq hchk)
      have haWk := hInWk a (by rw [hwK]; unfold KnightSet.mem; simp) hBothChk.1
      have hbWk := hInWk b (by rw [hwK]; unfold KnightSet.mem; simp) hBothChk.2
      have hwEqCore : s.wK = wkCheckSet s.fr := by
        rw [hwK, h2eq]
        unfold wkCheckSet
        apply KnightSet.ext_two
        rcases haWk with ha1 | ha2 <;> rcases hbWk with hb1 | hb2
        · exact absurd (ha1.trans hb1.symm) hne
        · exact Or.inl ⟨ha1, hb2⟩
        · exact Or.inr ⟨ha2, hb1⟩
        · exact absurd (ha2.trans hb2.symm) hne
      have hbEqCore : s.bK = bkCheckSet s.fr := by
        rw [hbk, hwEqCore, wkCheckSet_flipRank s.fr hfrM]
      exact ⟨hwA, hwH, hbA, hbH, hqk, hwEqCore, hbEqCore, hstm⟩

/-- Exact cardinality of `C0Core75` (`5 × 5 × 3 = 75`, matching `V10` §5!). -/
theorem c0_core75_card : cardP finiteTypeC0State C0Core75 = 75 := by
  let F5 := finiteTypeWingState
  let F3 := finiteTypeQKState
  let Fidx := finiteTypeProd (finiteTypeProd F5 F5) F3
  let emb : (WingState × WingState) × QKState → C0State := fun x =>
    let fr : C0Frame := ⟨x.1.1, x.1.2, x.1.1, x.1.2, x.2, x.2⟩
    ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩
  have hPart := cardP_disjoint_union_list finiteTypeC0State Fidx.elems C0Core75
    (fun x s => x.1.1.isUnsealed = true ∧ x.1.2.isUnsealed = true ∧ s = emb x)
    Fidx.nodup
    (fun i _ j _ hij s ⟨⟨_, _, hi⟩, ⟨_, _, hj⟩⟩ => by
      have hEq := hi.symm.trans hj
      have hfr := congrArg C0State.fr hEq
      exact hij (Prod.ext (Prod.ext (congrArg C0Frame.wA hfr) (congrArg C0Frame.wH hfr))
                          (congrArg C0Frame.qkW hfr)))
    (fun s => by
      constructor
      · intro h75
        refine ⟨((s.fr.wA, s.fr.wH), s.fr.qkW), Fidx.complete _, h75.1, h75.2.1, ?_⟩
        rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
        rcases h75 with ⟨_, _, hbA, hbH, hqk, hwK, hbK, hstm⟩
        dsimp only at hbA hbH hqk hwK hbK hstm
        subst bA; subst bH; subst qkB; subst wK; subst bK; subst stm; rfl
      · rintro ⟨⟨⟨wA, wH⟩, qk⟩, _, h1, h2, rfl⟩
        exact ⟨h1, h2, rfl, rfl, rfl, rfl, rfl, rfl⟩)
  rw [hPart]
  have hEach : ∀ x : (WingState × WingState) × QKState,
      cardP finiteTypeC0State (fun s => x.1.1.isUnsealed = true ∧ x.1.2.isUnsealed = true ∧ s = emb x) =
      if x.1.1.isUnsealed && x.1.2.isUnsealed then 1 else 0 := by
    intro x
    cases h1 : x.1.1.isUnsealed <;> cases h2 : x.1.2.isUnsealed
    · exact cardP_eq_zero_of_forall_not _ _ (fun _ h => by cases h.1)
    · exact cardP_eq_zero_of_forall_not _ _ (fun _ h => by cases h.1)
    · exact cardP_eq_zero_of_forall_not _ _ (fun _ h => by cases h.2.1)
    · exact cardP_eq_one_of_unique _ _ (emb x) (fun _ => ⟨fun h => h.2.2, fun h => ⟨rfl, rfl, h⟩⟩)
  rw [list_map_congr Fidx.elems (fun a _ => hEach a)]
  dsimp only [Fidx]
  rw [sum_map_prod3 F5 F5 F3]
  rfl

/-! #### Path 1 (`V6` §4.4): `I_kingToggle_V6` Collapsing `75` to `V6`'s `5 × 5 = 25` `n = 32` Core! -/

/-- King toggle involution on `C0Core75`: swaps `(qDeadKe, {d3,f3}, {d6,f6}) ↔ (qDeadKd, {c3,e3}, {c6,e6})`,
    leaving ONLY the `5 × 5 = 25` symmetric `n = 32` (`qAlive`) states with `W_N = {d3,f3}, B_N = {d6,f6}`! -/
def invV6_kingToggle (s : C0State) : C0State :=
  if C0Core75 s then
    match s.fr.qkW with
    | .qAlive => s
    | .qDeadKe =>
      let fr' := { s.fr with qkW := .qDeadKd, qkB := .qDeadKd }
      { s with fr := fr', wK := wkCheckSet fr', bK := bkCheckSet fr' }
    | .qDeadKd =>
      let fr' := { s.fr with qkW := .qDeadKe, qkB := .qDeadKe }
      { s with fr := fr', wK := wkCheckSet fr', bK := bkCheckSet fr' }
  else s

theorem invV6_kingToggle_invol (s : C0State) : invV6_kingToggle (invV6_kingToggle s) = s := by
  by_cases h75 : C0Core75 s
  · unfold invV6_kingToggle
    rw [ite_pos h75]
    rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
    rcases h75 with ⟨hwA, hwH, hbA, hbH, hqk, hwK, hbK, hstm⟩
    dsimp only at hwA hwH hbA hbH hqk hwK hbK hstm
    subst bA; subst bH; subst qkB; subst wK; subst bK; subst stm
    cases qkW with
    | qAlive => rw [ite_pos ⟨hwA, hwH, rfl, rfl, rfl, rfl, rfl, rfl⟩]
    | qDeadKe => rw [ite_pos ⟨hwA, hwH, rfl, rfl, rfl, rfl, rfl, rfl⟩]
    | qDeadKd => rw [ite_pos ⟨hwA, hwH, rfl, rfl, rfl, rfl, rfl, rfl⟩]
  · unfold invV6_kingToggle; rw [ite_neg h75, ite_neg h75]

def involV6King : Invol C0State where
  fn := invV6_kingToggle
  invol := invV6_kingToggle_invol

/-- `V6` §4.4's exact `5 × 5 = 25` surviving `n = 32` fixed-point set! -/
def C0V6Core (s : C0State) : Prop :=
  C0Core75 s ∧ s.fr.qkW = .qAlive

instance instDecidableC0V6Core : DecidablePred C0V6Core := fun s =>
  inferInstanceAs (Decidable (C0Core75 s ∧ s.fr.qkW = .qAlive))

theorem c0_v6_core_card_25 : cardP finiteTypeC0State C0V6Core = 25 := by
  let F5 := finiteTypeWingState
  let Fidx := finiteTypeProd F5 F5
  let emb : WingState × WingState → C0State := fun x =>
    let fr : C0Frame := ⟨x.1, x.2, x.1, x.2, .qAlive, .qAlive⟩
    ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩
  have hPart := cardP_disjoint_union_list finiteTypeC0State Fidx.elems C0V6Core
    (fun x s => x.1.isUnsealed = true ∧ x.2.isUnsealed = true ∧ s = emb x)
    Fidx.nodup
    (fun i _ j _ hij s ⟨⟨_, _, hi⟩, ⟨_, _, hj⟩⟩ => by
      have hfr := congrArg C0State.fr (hi.symm.trans hj)
      exact hij (Prod.ext (congrArg C0Frame.wA hfr) (congrArg C0Frame.wH hfr)))
    (fun s => by
      constructor
      · rintro ⟨h75, hqA⟩
        refine ⟨(s.fr.wA, s.fr.wH), Fidx.complete _, h75.1, h75.2.1, ?_⟩
        rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
        rcases h75 with ⟨_, _, hbA, hbH, hqk, hwK, hbK, hstm⟩
        dsimp only at hbA hbH hqk hwK hbK hstm hqA
        subst qkW; subst bA; subst bH; subst qkB; subst wK; subst bK; subst stm; rfl
      · rintro ⟨⟨wA, wH⟩, _, h1, h2, rfl⟩
        exact ⟨⟨h1, h2, rfl, rfl, rfl, rfl, rfl, rfl⟩, rfl⟩)
  rw [hPart]
  have hEach : ∀ x : WingState × WingState,
      cardP finiteTypeC0State (fun s => x.1.isUnsealed = true ∧ x.2.isUnsealed = true ∧ s = emb x) =
      if x.1.isUnsealed && x.2.isUnsealed then 1 else 0 := by
    intro x
    cases h1 : x.1.isUnsealed <;> cases h2 : x.2.isUnsealed
    · exact cardP_eq_zero_of_forall_not _ _ (fun _ h => by cases h.1)
    · exact cardP_eq_zero_of_forall_not _ _ (fun _ h => by cases h.1)
    · exact cardP_eq_zero_of_forall_not _ _ (fun _ h => by cases h.2.1)
    · exact cardP_eq_one_of_unique _ _ (emb x) (fun _ => ⟨fun h => h.2.2, fun h => ⟨rfl, rfl, h⟩⟩)
  rw [list_map_congr Fidx.elems (fun a _ => hEach a)]
  dsimp only [Fidx]
  rw [sum_map_prod F5 F5]
  rfl

/-- **`V6` §4.4 3-Line Symmetry Collapse (`c0_legal_mod2_eq_v6_25`):**
    The staged tower `[I3, I8 (tauBoard), I6 (sealFlip), I4 (pairSwap), I_kingToggle_V6]` collapses
    `C0Legal` directly to `C0V6Core` of exact size `5 × 5 = 25 ≡ 1 (mod 2)`! -/
theorem c0_legal_mod2_eq_core75 :
    cardP finiteTypeC0State C0Legal % 2 = cardP finiteTypeC0State C0Core75 % 2 := by
  have hPres : TowerPreserves [involI3, tauBoardInvol, involI6, involI4] C0Legal := by
    refine ⟨invI3_preserves_C0Legal, ⟨fun s ⟨hL, hfix3⟩ => ?_,
            ⟨fun s ⟨⟨hL, hfix3⟩, htau⟩ => ?_, ⟨fun s ⟨⟨⟨hL, hfix3⟩, htau⟩, h6⟩ => ?_, trivial⟩⟩⟩⟩
    · have hcf := ((invI3_fix_iff s).mp ⟨hL, hfix3⟩).2
      have hT := C0Legal_checkFree_tauBoard s ⟨hL, hcf⟩
      exact ⟨hT.1, ((invI3_fix_iff (tauBoard s)).mpr hT).2⟩
    · have hcf := ((invI3_fix_iff s).mp ⟨hL, hfix3⟩).2
      have h6 := invI6_preserves_tauFix s hL hcf htau
      exact ⟨⟨h6.1, ((invI3_fix_iff (invI6_sealFlip s)).mpr ⟨h6.1, h6.2.1⟩).2⟩, h6.2.2⟩
    · have hcf := ((invI3_fix_iff s).mp ⟨hL, hfix3⟩).2
      have h4 := (invI4_preserves_and_fix s hL hcf htau h6).1
      exact ⟨⟨⟨h4.1, ((invI3_fix_iff (invI4_pairSwap s)).mpr ⟨h4.1, h4.2.1⟩).2⟩, h4.2.2.1⟩, h4.2.2.2⟩
  rw [cardP_mod2_involutionTower finiteTypeC0State [involI3, tauBoardInvol, involI6, involI4] C0Legal hPres]
  apply congrArg (· % 2)
  apply cardP_congr_iff finiteTypeC0State
  intro s
  rw [towerFix_iff]
  constructor
  · rintro ⟨hL, hall⟩
    have hfix3 := hall involI3 (List.Mem.head _)
    have htau := hall tauBoardInvol (List.Mem.tail _ (List.Mem.head _))
    have h6 := hall involI6 (List.Mem.tail _ (List.Mem.tail _ (List.Mem.head _)))
    have h4 := hall involI4 (List.Mem.tail _ (List.Mem.tail _ (List.Mem.tail _ (List.Mem.head _))))
    have hcf := ((invI3_fix_iff s).mp ⟨hL, hfix3⟩).2
    exact (invI4_preserves_and_fix s hL hcf htau h6).2 h4
  · intro h75
    have hs := C0Core75_sound s h75
    refine ⟨hs.1, fun σ hm => ?_⟩
    cases hm with
    | head => exact ((invI3_fix_iff s).mpr ⟨hs.1, hs.2.1⟩).2
    | tail _ hm => cases hm with
      | head => exact hs.2.2.1
      | tail _ hm => cases hm with
        | head => exact hs.2.2.2.1
        | tail _ hm => cases hm with
          | head => exact hs.2.2.2.2
          | tail _ hm => cases hm

theorem c0_legal_mod2_eq_v6_25 :
    cardP finiteTypeC0State C0Legal % 2 = cardP finiteTypeC0State C0V6Core % 2 ∧
    cardP finiteTypeC0State C0V6Core = 25 := by
  have h1 := c0_legal_mod2_eq_core75
  have h2 := cardP_mod2_eq_fixedPoints_mod2 finiteTypeC0State C0Core75 invV6_kingToggle invV6_kingToggle_invol (by
    intro s h75
    unfold invV6_kingToggle; rw [ite_pos h75]
    rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
    rcases h75 with ⟨hwA, hwH, hbA, hbH, hqk, hwK, hbK, hstm⟩
    dsimp only at hwA hwH hbA hbH hqk hwK hbK hstm
    subst bA; subst bH; subst qkB; subst wK; subst bK; subst stm
    cases qkW <;> exact ⟨hwA, hwH, rfl, rfl, rfl, rfl, rfl, rfl⟩)
  have hFixEq : cardP finiteTypeC0State (fun s => C0Core75 s ∧ invV6_kingToggle s = s) =
                cardP finiteTypeC0State C0V6Core := by
    apply cardP_congr_iff finiteTypeC0State
    intro s
    constructor
    · rintro ⟨h75, hfix⟩
      refine ⟨h75, ?_⟩
      unfold invV6_kingToggle at hfix; rw [ite_pos h75] at hfix
      cases hq : s.fr.qkW with
      | qAlive => rfl
      | qDeadKe => rw [hq] at hfix; have h := congrArg (fun x => x.fr.qkW) hfix; rw [hq] at h; cases h
      | qDeadKd => rw [hq] at hfix; have h := congrArg (fun x => x.fr.qkW) hfix; rw [hq] at h; cases h
    · rintro ⟨h75, hqA⟩
      refine ⟨h75, ?_⟩
      unfold invV6_kingToggle; rw [ite_pos h75, hqA]
  rw [hFixEq] at h2
  exact ⟨h1.trans h2, c0_v6_core_card_25⟩

/-! #### Path 2 (`V10` §5): Full `I5 + I7` Collapse `75 -> 27 -> 3 -> 1` to Unique Survivor `uStarW1`! -/

/-- `I5` Wing `$P_3$` twin-square swap (`pushAdj ↔ pushHome`). -/
def swapP3Wing : WingState → WingState
  | .homeCorner => .homeCorner
  | .homeAdj    => .homeAdj
  | .pushCorner => .pushCorner
  | .pushAdj    => .pushHome
  | .pushHome   => .pushAdj
  | .sealW      => .sealW
  | .sealB      => .sealB

@[simp] theorem swapP3Wing_invol (w : WingState) : swapP3Wing (swapP3Wing w) = w := by
  cases w <;> rfl

/-- `I7a` Wing `$K_2$` corner-rook toggle (`homeCorner ↔ homeAdj`). -/
def swapK2Wing : WingState → WingState
  | .homeCorner => .homeAdj
  | .homeAdj    => .homeCorner
  | .pushCorner => .pushCorner
  | .pushAdj    => .pushAdj
  | .pushHome   => .pushHome
  | .sealW      => .sealW
  | .sealB      => .sealB

@[simp] theorem swapK2Wing_invol (w : WingState) : swapK2Wing (swapK2Wing w) = w := by
  cases w <;> rfl

/-- `I7b` Queen alive/dead toggle (`qAlive ↔ qDeadKe`). -/
def swapQAlive : QKState → QKState
  | .qAlive  => .qDeadKe
  | .qDeadKe => .qAlive
  | .qDeadKd => .qDeadKd

@[simp] theorem swapQAlive_invol (q : QKState) : swapQAlive (swapQAlive q) = q := by
  cases q <;> rfl

/-- **`I5_a` (`a`-wing `$P_3$` Rook Twin-Square Swap `b1 ↔ a2` & `b8 ↔ a7`).** -/
def invI5_a (s : C0State) : C0State :=
  { s with fr := { s.fr with wA := swapP3Wing s.fr.wA, bA := swapP3Wing s.fr.bA } }

/-- **`I5_h` (`h`-wing `$P_3$` Rook Twin-Square Swap `g1 ↔ h2` & `g8 ↔ h7`).** -/
def invI5_h (s : C0State) : C0State :=
  { s with fr := { s.fr with wH := swapP3Wing s.fr.wH, bH := swapP3Wing s.fr.bH } }

/-- **`I7a_a` (`a`-wing `$K_2$` Rook Toggle `a1 ↔ b1` & `a8 ↔ b8`).** -/
def invI7a_a (s : C0State) : C0State :=
  { s with fr := { s.fr with wA := swapK2Wing s.fr.wA, bA := swapK2Wing s.fr.bA } }

/-- **`I7a_h` (`h`-wing `$K_2$` Rook Toggle `h1 ↔ g1` & `h8 ↔ g8`).** -/
def invI7a_h (s : C0State) : C0State :=
  { s with fr := { s.fr with wH := swapK2Wing s.fr.wH, bH := swapK2Wing s.fr.bH } }

/-- **`I7b_queen` (`Qd1/qd8` Alive/Dead Toggle at `Ke1, Ke8`).** -/
def invI7b_queen (s : C0State) : C0State :=
  { s with fr := { s.fr with qkW := swapQAlive s.fr.qkW, qkB := swapQAlive s.fr.qkB } }

def involI5a : Invol C0State where
  fn := invI5_a
  invol := fun s => by rcases s with ⟨⟨wA, wH, bA, bH, qW, qB⟩, wK, bK, stm⟩; simp [invI5_a]

def involI5h : Invol C0State where
  fn := invI5_h
  invol := fun s => by rcases s with ⟨⟨wA, wH, bA, bH, qW, qB⟩, wK, bK, stm⟩; simp [invI5_h]

def involI7a_a : Invol C0State where
  fn := invI7a_a
  invol := fun s => by rcases s with ⟨⟨wA, wH, bA, bH, qW, qB⟩, wK, bK, stm⟩; simp [invI7a_a]

def involI7a_h : Invol C0State where
  fn := invI7a_h
  invol := fun s => by rcases s with ⟨⟨wA, wH, bA, bH, qW, qB⟩, wK, bK, stm⟩; simp [invI7a_h]

def involI7b_queen : Invol C0State where
  fn := invI7b_queen
  invol := fun s => by rcases s with ⟨⟨wA, wH, bA, bH, qW, qB⟩, wK, bK, stm⟩; simp [invI7b_queen]

/-- Exact `27`-state core (`3 × 3 × 3`) after `I5` (`pushAdj ↔ pushHome` on both wings). -/
def C0Core27 (s : C0State) : Prop :=
  C0Core75 s ∧ swapP3Wing s.fr.wA = s.fr.wA ∧ swapP3Wing s.fr.wH = s.fr.wH

instance instDecidableC0Core27 : DecidablePred C0Core27 := fun s =>
  inferInstanceAs (Decidable (C0Core75 s ∧ swapP3Wing s.fr.wA = s.fr.wA ∧ swapP3Wing s.fr.wH = s.fr.wH))

private def okW27 (w : WingState) : Bool := w.isUnsealed && (swapP3Wing w == w)

theorem c0_core27_card : cardP finiteTypeC0State C0Core27 = 27 := by
  let F5 := finiteTypeWingState
  let F3 := finiteTypeQKState
  let Fidx := finiteTypeProd (finiteTypeProd F5 F5) F3
  let emb : (WingState × WingState) × QKState → C0State := fun x =>
    let fr : C0Frame := ⟨x.1.1, x.1.2, x.1.1, x.1.2, x.2, x.2⟩
    ⟨fr, wkCheckSet fr, bkCheckSet fr, .white⟩
  have hPart := cardP_disjoint_union_list finiteTypeC0State Fidx.elems C0Core27
    (fun x s => okW27 x.1.1 = true ∧ okW27 x.1.2 = true ∧ s = emb x)
    Fidx.nodup
    (fun i _ j _ hij s ⟨⟨_, _, hi⟩, ⟨_, _, hj⟩⟩ => by
      have hfr := congrArg C0State.fr (hi.symm.trans hj)
      exact hij (Prod.ext (Prod.ext (congrArg C0Frame.wA hfr) (congrArg C0Frame.wH hfr))
                          (congrArg C0Frame.qkW hfr)))
    (fun s => by
      constructor
      · rintro ⟨h75, hpA, hpH⟩
        refine ⟨((s.fr.wA, s.fr.wH), s.fr.qkW), Fidx.complete _, ?_, ?_, ?_⟩
        · unfold okW27; rw [h75.1, beq_iff_eq.mpr hpA]; rfl
        · unfold okW27; rw [h75.2.1, beq_iff_eq.mpr hpH]; rfl
        · rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
          rcases h75 with ⟨_, _, hbA, hbH, hqk, hwK, hbK, hstm⟩
          dsimp only at hbA hbH hqk hwK hbK hstm
          subst bA; subst bH; subst qkB; subst wK; subst bK; subst stm; rfl
      · rintro ⟨⟨⟨wA, wH⟩, qk⟩, _, h1, h2, rfl⟩
        unfold okW27 at h1 h2
        have h1' : wA.isUnsealed = true ∧ swapP3Wing wA = wA := by
          cases h1a : wA.isUnsealed with
          | false => rw [h1a] at h1; cases h1
          | true => rw [h1a] at h1; exact ⟨rfl, eq_of_beq h1⟩
        have h2' : wH.isUnsealed = true ∧ swapP3Wing wH = wH := by
          cases h2a : wH.isUnsealed with
          | false => rw [h2a] at h2; cases h2
          | true => rw [h2a] at h2; exact ⟨rfl, eq_of_beq h2⟩
        exact ⟨⟨h1'.1, h2'.1, rfl, rfl, rfl, rfl, rfl, rfl⟩, h1'.2, h2'.2⟩)
  rw [hPart]
  have hEach : ∀ x : (WingState × WingState) × QKState,
      cardP finiteTypeC0State (fun s => okW27 x.1.1 = true ∧ okW27 x.1.2 = true ∧ s = emb x) =
      if okW27 x.1.1 && okW27 x.1.2 then 1 else 0 := by
    intro x
    cases h1 : okW27 x.1.1 <;> cases h2 : okW27 x.1.2
    · exact cardP_eq_zero_of_forall_not _ _ (fun _ h => by cases h.1)
    · exact cardP_eq_zero_of_forall_not _ _ (fun _ h => by cases h.1)
    · exact cardP_eq_zero_of_forall_not _ _ (fun _ h => by cases h.2.1)
    · exact cardP_eq_one_of_unique _ _ (emb x) (fun _ => ⟨fun h => h.2.2, fun h => ⟨rfl, rfl, h⟩⟩)
  rw [list_map_congr Fidx.elems (fun a _ => hEach a)]
  dsimp only [Fidx]
  rw [sum_map_prod3 F5 F5 F3]
  rfl

/-- **The Unique Surviving Position `u*_W1`** (`V10` §5):
    `r1bk1b1r/1pppppp1/p1n1n2p/8/8/P1N1N2P/1PPPPPP1/R1BK1B1R w - -`
    (`a3, h3, a6, h6`, `Qd1/qd8` dead, `Kd1/Kd8`, `Ra1/Rh1/ra8/rh8`, `W_N = {c3, e3}`, `B_N = {c6, e6}`, `stm = W`)! -/
def uStarW1Frame : C0Frame :=
  ⟨.pushCorner, .pushCorner, .pushCorner, .pushCorner, .qDeadKd, .qDeadKd⟩

def uStarW1 : C0State :=
  ⟨uStarW1Frame, wkCheckSet uStarW1Frame, bkCheckSet uStarW1Frame, .white⟩

/-- The 5 commuting involutions `[I5_a, I5_h, I7a_a, I7a_h, I7b_queen]` collapsing `C0Core75` to `{uStarW1}`! -/
def core75CollapseTower : InvolutionTower C0State :=
  [involI5a, involI5h, involI7a_a, involI7a_h, involI7b_queen]

/-- Concatenation of the two lists used in the separate parity reductions. -/
def c0FullTower : InvolutionTower C0State :=
  [involI3, tauBoardInvol, involI6, involI4, involI5a, involI5h, involI7a_a, involI7a_h, involI7b_queen]

private theorem core75_preserved_by_I5_I7 :
    ∀ σ, σ ∈ core75CollapseTower → ∀ s, C0Core75 s → C0Core75 (σ.fn s) := by
  intro σ hm s h75
  rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
  rcases h75 with ⟨hwA, hwH, hbA, hbH, hqk, hwK, hbK, hstm⟩
  dsimp only at hwA hwH hbA hbH hqk hwK hbK hstm
  subst bA; subst bH; subst qkB; subst wK; subst bK; subst stm
  cases hm with
  | head =>
    have hu : (swapP3Wing wA).isUnsealed = true := by cases wA <;> first | rfl | cases hwA
    exact ⟨hu, hwH, rfl, rfl, rfl, rfl, rfl, rfl⟩
  | tail _ hm => cases hm with
    | head =>
      have hu : (swapP3Wing wH).isUnsealed = true := by cases wH <;> first | rfl | cases hwH
      exact ⟨hwA, hu, rfl, rfl, rfl, rfl, rfl, rfl⟩
    | tail _ hm => cases hm with
      | head =>
        have hu : (swapK2Wing wA).isUnsealed = true := by cases wA <;> first | rfl | cases hwA
        exact ⟨hu, hwH, rfl, rfl, rfl, rfl, rfl, rfl⟩
      | tail _ hm => cases hm with
        | head =>
          have hu : (swapK2Wing wH).isUnsealed = true := by cases wH <;> first | rfl | cases hwH
          exact ⟨hwA, hu, rfl, rfl, rfl, rfl, rfl, rfl⟩
        | tail _ hm => cases hm with
          | head =>
            -- `swapQAlive` keeps `kingOnD` IDENTICAL (`false` on both `qAlive` and `qDeadKe`, `true` on `qDeadKd`),
            -- so `wkCheckSet` and `bkCheckSet` are UNCHANGED!
            have hwk : wkCheckSet ⟨wA, wH, wA, wH, swapQAlive qkW, swapQAlive qkW⟩ =
                       wkCheckSet ⟨wA, wH, wA, wH, qkW, qkW⟩ := by cases qkW <;> rfl
            have hbk : bkCheckSet ⟨wA, wH, wA, wH, swapQAlive qkW, swapQAlive qkW⟩ =
                       bkCheckSet ⟨wA, wH, wA, wH, qkW, qkW⟩ := by cases qkW <;> rfl
            exact ⟨hwA, hwH, rfl, rfl, rfl, hwk.symm, hbk.symm, rfl⟩
          | tail _ hm => cases hm

private theorem core75_tower_commutes :
    ∀ σ₁, σ₁ ∈ core75CollapseTower → ∀ σ₂, σ₂ ∈ core75CollapseTower →
      ∀ s, σ₁.fn (σ₂.fn s) = σ₂.fn (σ₁.fn s) := by
  have hP3K2 : ∀ w : WingState, swapP3Wing (swapK2Wing w) = swapK2Wing (swapP3Wing w) := by
    intro w; cases w <;> rfl
  intro σ₁ h1 σ₂ h2 s
  rcases s with ⟨⟨wA, wH, bA, bH, qW, qB⟩, wK, bK, stm⟩
  -- Unpack both memberships (5 × 5 cases, all instant by `rfl` or `hP3K2`!)
  rcases h1 with _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, hm1⟩⟩⟩⟩⟩
  · rcases h2 with _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, hm2⟩⟩⟩⟩⟩
    · rfl
    · rfl
    · simp only [involI5a, involI7a_a, invI5_a, invI7a_a, hP3K2]
    · rfl
    · rfl
    · cases hm2
  · rcases h2 with _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, hm2⟩⟩⟩⟩⟩
    · rfl
    · rfl
    · rfl
    · simp only [involI5h, involI7a_h, invI5_h, invI7a_h, hP3K2]
    · rfl
    · cases hm2
  · rcases h2 with _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, hm2⟩⟩⟩⟩⟩
    · simp only [involI5a, involI7a_a, invI5_a, invI7a_a, hP3K2]
    · rfl
    · rfl
    · rfl
    · rfl
    · cases hm2
  · rcases h2 with _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, hm2⟩⟩⟩⟩⟩
    · rfl
    · simp only [involI5h, involI7a_h, invI5_h, invI7a_h, hP3K2]
    · rfl
    · rfl
    · rfl
    · cases hm2
  · rcases h2 with _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, hm2⟩⟩⟩⟩⟩
    · rfl
    · rfl
    · rfl
    · rfl
    · rfl
    · cases hm2
  · cases hm1

/-- **`V10` Unique Fixed-Point Characterization (`c0_core75_unique_uStarW1`):**
    The commuting 5-involution tower `[I5_a, I5_h, I7a_a, I7a_h, I7b_queen]` collapses `C0Core75`
    (`75 -> 27 -> 3 -> 1`) down to the **UNIQUE** state `uStarW1`! -/
theorem c0_core75_unique_uStarW1 (s : C0State) :
    towerFix core75CollapseTower C0Core75 s ↔ s = uStarW1 := by
  rw [towerFix_iff]
  constructor
  · rintro ⟨h75, hall⟩
    have h5a := congrArg (fun x => x.fr.wA) (hall involI5a (List.Mem.head _))
    have h5h := congrArg (fun x => x.fr.wH) (hall involI5h (List.Mem.tail _ (List.Mem.head _)))
    have h7a := congrArg (fun x => x.fr.wA) (hall involI7a_a (List.Mem.tail _ (List.Mem.tail _ (List.Mem.head _))))
    have h7h := congrArg (fun x => x.fr.wH) (hall involI7a_h (List.Mem.tail _ (List.Mem.tail _ (List.Mem.tail _ (List.Mem.head _)))))
    have h7q := congrArg (fun x => x.fr.qkW) (hall involI7b_queen (List.Mem.tail _ (List.Mem.tail _ (List.Mem.tail _ (List.Mem.tail _ (List.Mem.head _))))))
    rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
    rcases h75 with ⟨hwA, hwH, hbA, hbH, hqk, hwK, hbK, hstm⟩
    dsimp only [involI5a, invI5_a] at h5a
    dsimp only [involI5h, invI5_h] at h5h
    dsimp only [involI7a_a, invI7a_a] at h7a
    dsimp only [involI7a_h, invI7a_h] at h7h
    dsimp only [involI7b_queen, invI7b_queen] at h7q
    dsimp only at hwA hwH hbA hbH hqk hwK hbK hstm
    have hwAp : wA = .pushCorner := by
      cases wA <;> first | rfl | exact absurd hwA (by decide) | exact absurd h5a (by decide) | exact absurd h7a (by decide)
    have hwHp : wH = .pushCorner := by
      cases wH <;> first | rfl | exact absurd hwH (by decide) | exact absurd h5h (by decide) | exact absurd h7h (by decide)
    have hqKd : qkW = .qDeadKd := by
      cases qkW <;> first | rfl | exact absurd h7q (by decide)
    subst wA; subst wH; subst qkW; subst bA; subst bH; subst qkB; subst wK; subst bK; subst stm
    rfl
  · intro hEq; subst hEq
    refine ⟨⟨rfl, rfl, rfl, rfl, rfl, rfl, rfl, rfl⟩, fun σ hm => ?_⟩
    rcases hm with _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, _ | ⟨_, hm'⟩⟩⟩⟩⟩
    · rfl
    · rfl
    · rfl
    · rfl
    · rfl
    · cases hm'

/-- **Exact `I5` Collapse `75 -> 27` (`c0_legal_mod2_eq_core27`).** -/
theorem c0_legal_mod2_eq_core27 :
    cardP finiteTypeC0State C0Legal % 2 = cardP finiteTypeC0State C0Core27 % 2 ∧
    cardP finiteTypeC0State C0Core27 = 27 := by
  have h1 := c0_legal_mod2_eq_core75
  have hPres : ∀ σ, σ ∈ ([involI5a, involI5h] : InvolutionTower C0State) →
      ∀ s, C0Core75 s → C0Core75 (σ.fn s) := fun σ hm =>
    core75_preserved_by_I5_I7 σ (by
      cases hm with
      | head => exact List.Mem.head _
      | tail _ hm => cases hm with | head => exact List.Mem.tail _ (List.Mem.head _) | tail _ hm => cases hm)
  have hComm : ∀ σ₁, σ₁ ∈ ([involI5a, involI5h] : InvolutionTower C0State) →
      ∀ σ₂, σ₂ ∈ ([involI5a, involI5h] : InvolutionTower C0State) →
      ∀ s, σ₁.fn (σ₂.fn s) = σ₂.fn (σ₁.fn s) := fun σ₁ h1 σ₂ h2 =>
    core75_tower_commutes σ₁ (by
      cases h1 with | head => exact List.Mem.head _ | tail _ h1 => cases h1 with | head => exact List.Mem.tail _ (List.Mem.head _) | tail _ h1 => cases h1)
      σ₂ (by
      cases h2 with | head => exact List.Mem.head _ | tail _ h2 => cases h2 with | head => exact List.Mem.tail _ (List.Mem.head _) | tail _ h2 => cases h2)
  have h2 := cardP_mod2_commutingTower finiteTypeC0State [involI5a, involI5h] C0Core75 hPres hComm
  have hEq : cardP finiteTypeC0State (towerFix [involI5a, involI5h] C0Core75) =
             cardP finiteTypeC0State C0Core27 := by
    apply cardP_congr_iff finiteTypeC0State
    intro s
    rw [towerFix_iff]
    constructor
    · rintro ⟨h75, hall⟩
      exact ⟨h75, congrArg (fun x => x.fr.wA) (hall involI5a (List.Mem.head _)),
                  congrArg (fun x => x.fr.wH) (hall involI5h (List.Mem.tail _ (List.Mem.head _)))⟩
    · rintro ⟨h75, hpA, hpH⟩
      refine ⟨h75, fun σ hm => ?_⟩
      cases hm with
      | head =>
        rcases s with ⟨⟨wA, wH, bA, bH, qW, qB⟩, wK, bK, stm⟩
        have hbA := h75.2.2.1; dsimp only at hbA hpA; subst bA
        unfold involI5a invI5_a; dsimp only; rw [hpA]
      | tail _ hm => cases hm with
        | head =>
          rcases s with ⟨⟨wA, wH, bA, bH, qW, qB⟩, wK, bK, stm⟩
          have hbH := h75.2.2.2.1; dsimp only at hbH hpH; subst bH
          unfold involI5h invI5_h; dsimp only; rw [hpH]
        | tail _ hm => cases hm
  rw [hEq] at h2
  exact ⟨h1.trans h2, c0_core27_card⟩

/-- **Combinatorial Odd Parity of `C_0^{W1}` (`c0_legal_parity_odd`):**
    The four-stage reduction to C0Core75 and the five-stage reduction to
    uStarW1 give odd parity. The absolute V6 count is external. -/
theorem c0_legal_parity_odd :
    cardP finiteTypeC0State C0Legal % 2 = 1 := by
  rw [c0_legal_mod2_eq_core75]
  rw [cardP_mod2_commutingTower finiteTypeC0State core75CollapseTower C0Core75
        core75_preserved_by_I5_I7 core75_tower_commutes]
  rw [cardP_eq_one_of_unique finiteTypeC0State _ uStarW1 c0_core75_unique_uStarW1]

/-! #### `V10` §5: Exact 5-Frame Irreducible Core Cancellation of `C_total = C_ext ⊔ C_0^{W1}` -/

/-- The 5 irreducible `σ`-fixed, `I5`-fixed core frames of `C_total = C_ext ⊔ C_0^{W1}` (`V10` §5 Table):
    `uStarW1` (`C_0^{W1}`), `F1` & `F2` (`a3` vs `a2` with `f3,h3,Q,Bf,Ke1,Ra1,Rh1`, `|F|=9`),
    and `F3` & `F4` (`Q+Bf` alive vs dead with `a2,f3,h3,Ke1,Rb1,Rh1`, `|F|=1`). -/
inductive CoreFrame5 where
  | uStarW1 | F1 | F2 | F3 | F4
  deriving DecidableEq, Repr

def finiteTypeCoreFrame5 : FiniteType CoreFrame5 where
  elems := [.uStarW1, .F1, .F2, .F3, .F4]
  nodup := by decide
  complete := fun x => by cases x <;> decide

def coreFrame5InCext : CoreFrame5 → Prop
  | .uStarW1 => False
  | .F1 => True
  | .F2 => True
  | .F3 => True
  | .F4 => True

instance instDecidableCoreFrame5InCext : DecidablePred coreFrame5InCext := fun x => by
  cases x <;> unfold coreFrame5InCext <;> infer_instance

/-- `I7` final pairing involution on the 5-frame core: `F1 ↔ F2` (`a2 ↔ a3`), `F3 ↔ F4` (`Q+Bf` pair),
    fixing ONLY `uStarW1`! -/
def coreFrame5InvI7 : CoreFrame5 → CoreFrame5
  | .uStarW1 => .uStarW1
  | .F1 => .F2
  | .F2 => .F1
  | .F3 => .F4
  | .F4 => .F3

theorem coreFrame5_v10_collapse :
    cardP finiteTypeCoreFrame5 coreFrame5InCext % 2 = 0 ∧
    cardP finiteTypeCoreFrame5 (fun _ => True) % 2 = 1 ∧
    (∀ x : CoreFrame5, coreFrame5InvI7 x = x ↔ x = .uStarW1) := by
  have hInvol : ∀ x, coreFrame5InvI7 (coreFrame5InvI7 x) = x := fun x => by cases x <;> rfl
  have hCext : cardP finiteTypeCoreFrame5 coreFrame5InCext % 2 = 0 := by
    rw [cardP_mod2_eq_fixedPoints_mod2 finiteTypeCoreFrame5 coreFrame5InCext coreFrame5InvI7 hInvol
          (fun x hx => by cases x <;> exact hx)]
    rw [cardP_eq_zero_of_forall_not finiteTypeCoreFrame5 _ (fun x ⟨hx, hfix⟩ => by
      cases x <;> first | exact hx | cases hfix)]
  have hTot : cardP finiteTypeCoreFrame5 (fun _ => True) % 2 = 1 := by
    rw [cardP_mod2_eq_fixedPoints_mod2 finiteTypeCoreFrame5 (fun _ => True) coreFrame5InvI7 hInvol
          (fun _ _ => trivial)]
    rw [cardP_eq_one_of_unique finiteTypeCoreFrame5 _ .uStarW1 (fun x => by
      cases x <;> constructor <;> intro h <;> first | rfl | exact ⟨trivial, rfl⟩ | cases h.2 | cases h)]
  exact ⟨hCext, hTot, fun x => by cases x <;> constructor <;> intro h <;> first | rfl | cases h⟩

/-!
### Section 6: Exact Depth-1 Garden-of-Eden Subtraction (`C0IsGoE`) & Master Theorem `c0_w1_parity_odd`
-/

/-- Exact list of on-board knight neighbors of `s : Sq` (computed cleanly from `Sq.offset?`). -/
def knightNbrs (s : Sq) : List Sq :=
  ([(-2, -1), (-2, 1), (-1, -2), (-1, 2), (1, -2), (1, 2), (2, -1), (2, 1)] : List (Int × Int)).filterMap
    (fun d => s.offset? d.1 d.2)

/-- Concrete square emptiness & knight-occupancy masks on a `C0State`. -/
def isEmpty (s : C0State) (q : Sq) : Bool :=
  !frameOcc s.fr q && !s.wK.mem q && !s.bK.mem q

def isKnOcc (s : C0State) (q : Sq) : Bool :=
  s.wK.mem q || s.bK.mem q

private instance instDecidableForallSqType (p : Sq → Prop) [DecidablePred p] :
    Decidable (∀ q : Sq, p q) :=
  if h : ∀ q, q ∈ Sq.all → p q then
    isTrue (fun q => h q (Sq.mem_all q))
  else
    isFalse (fun hall => h (fun q _ => hall q))

private theorem isEmpty_eq_true_iff (s : C0State) (q : Sq) :
    isEmpty s q = true ↔ frameOcc s.fr q = false ∧ isKnOcc s q = false := by
  unfold isEmpty isKnOcc
  cases frameOcc s.fr q <;> cases s.wK.mem q <;> cases s.bK.mem q <;>
    (constructor <;> intro h <;>
      first | exact ⟨rfl, rfl⟩ | rfl | exact absurd h (by decide) | exact absurd h.1 (by decide) | exact absurd h.2 (by decide))

/-- Required blocker squares for a wing (`c = corner`, `a = adj`, `ph = p_home`) to have
    ZERO wing retractions (exact match to `dump_930_goe.cpp` lines 155-174). -/
def wingReqSqs (c a ph : Sq) : WingState → List Sq
  | .homeCorner => [a]
  | .homeAdj    => [c]
  | .pushCorner => [a, ph]
  | .pushAdj    => [c, ph]
  | .pushHome   => [c]
  | .sealW      => [ph]
  | .sealB      => [ph]

def wAReq (w : WingState) : List Sq := wingReqSqs sqA1 sqB1 sqA2 w
def wHReq (w : WingState) : List Sq := wingReqSqs sqH1 sqG1 sqH2 w

/-- Exact depth-1 White wing-retraction test (true iff some required blocker square is empty). -/
def wingHasRetr (c a ph : Sq) (w : WingState) (s : C0State) : Bool :=
  (wingReqSqs c a ph w).any (fun q => isEmpty s q)

def KnightSet.toList : KnightSet → List Sq
  | .zero => []
  | .one q => [q]
  | .two q₁ q₂ _ => [q₁, q₂]

theorem KnightSet.toList_length (ks : KnightSet) : ks.toList.length = ks.card := by
  cases ks <;> rfl

theorem KnightSet.mem_toList_iff (ks : KnightSet) (q : Sq) :
    q ∈ ks.toList ↔ ks.mem q = true := by
  cases ks with
  | zero => exact ⟨(fun h => by cases h), (fun h => by cases h)⟩
  | one s =>
    constructor
    · intro h; cases mem_cons_elim h with | inl hEq => subst hEq; simp [KnightSet.mem] | inr h => cases h
    · intro h; rw [eq_of_beq h]; exact List.Mem.head []
  | two s₁ s₂ _ =>
    constructor
    · intro h
      cases mem_cons_elim h with
      | inl hEq => subst hEq; simp [KnightSet.mem]
      | inr h2 =>
        cases mem_cons_elim h2 with
        | inl hEq => subst hEq; simp [KnightSet.mem]
        | inr h3 => cases h3
    · intro h
      have h' : (q == s₁ || q == s₂) = true := h
      cases h1 : (q == s₁) with
      | true => rw [eq_of_beq h1]; exact List.Mem.head _
      | false => rw [h1] at h'; rw [eq_of_beq h']; exact List.Mem.tail _ (List.Mem.head _)

theorem KnightSet.toList_nodup (ks : KnightSet) : ks.toList.Nodup := by
  cases ks with
  | zero => exact List.Pairwise.nil
  | one _ => exact nodup_cons_intro (fun h => by cases h) List.Pairwise.nil
  | two s₁ s₂ hlt =>
    refine nodup_cons_intro (fun h => ?_) (nodup_cons_intro (fun h => by cases h) List.Pairwise.nil)
    cases mem_cons_elim h with
    | inl hEq => exact Nat.lt_irrefl _ (hEq ▸ hlt)
    | inr h => cases h

/-- White retraction test modeled on dump_930_goe.cpp lines 155–174 and 217–246.
    No equivalence to a concrete move relation is asserted.
    - If `wK` gives single knight check to `K_B`: only a legal retraction of that checking knight
      to an empty non-`bkCheckSqs` square is allowed;
    - If `wK` does not check `K_B`: checks (1) `wA` wing retraction, (2) `wH` wing retraction,
      (3) any White quiet knight retraction to an empty non-`bkCheckSqs` square,
      (4) White king toggle retraction (`Ke1 ↔ Kd1` when `Qd1` dead, target empty, not double-checked),
      (5) White `Nxd8` queen-capture retraction (`qd8` dead, `Ke8`, White knight on `d8`, `c6` or `e6` empty). -/
def whiteHasPred (s : C0State) : Bool :=
  let c := bkCheckSqs s.fr
  let chk1 := s.wK.mem c.1
  let chk2 := s.wK.mem c.2
  if xor chk1 chk2 then
    let chkSq := if chk1 then c.1 else c.2
    (knightNbrs chkSq).any (fun q => isEmpty s q && !isBkChk s.fr q)
  else
    let wWingRetr := wingHasRetr sqA1 sqB1 sqA2 s.fr.wA s || wingHasRetr sqH1 sqG1 sqH2 s.fr.wH s
    let wKnRetr := s.wK.toList.any (fun nq => (knightNbrs nq).any (fun q => isEmpty s q && !isBkChk s.fr q))
    let wKingRetr := match s.fr.qkW with
      | .qAlive  => false
      | .qDeadKe => isEmpty s sqD1 && !(s.bK.mem sqC3 && s.bK.mem sqE3)
      | .qDeadKd => isEmpty s sqE1 && !(s.bK.mem sqD3 && s.bK.mem sqF3)
    let wQCapRetr := (s.fr.qkB == .qDeadKe) && s.wK.mem sqD8 && (isEmpty s sqC6 || isEmpty s sqE6)
    wWingRetr || wKnRetr || wKingRetr || wQCapRetr

/-- Modeled predecessor test for both sides to move
    - `stm = black` (previous mover = White): `whiteHasPred s`
    - `stm = white` (previous mover = Black): `whiteHasPred (tauBoard s)` (exact vertical mirror!). -/
def hasPredInC0 (s : C0State) : Bool :=
  match s.stm with
  | .black => whiteHasPred s
  | .white => whiteHasPred (tauBoard s)

/-- Legal model states failing the predecessor test. V6's 930 count is external. -/
def C0IsGoE (s : C0State) : Prop :=
  C0Legal s ∧ hasPredInC0 s = false

instance instDecidableC0IsGoE : DecidablePred C0IsGoE := fun s =>
  inferInstanceAs (Decidable (C0Legal s ∧ hasPredInC0 s = false))

/-- **Modeled Reachable Set `C0ReachModel`** (`C_0^{W1}` combinatorial cage minus depth-1 GoE):
    `C0ReachModel s := C0Legal s ∧ ¬ C0IsGoE s` (equivalently `C0Legal s ∧ hasPredInC0 s = true`). -/
def C0ReachModel (s : C0State) : Prop :=
  C0Legal s ∧ ¬ C0IsGoE s

instance instDecidableC0ReachModel : DecidablePred C0ReachModel := fun s =>
  inferInstanceAs (Decidable (C0Legal s ∧ ¬ C0IsGoE s))

/-- Side-to-move-independent "White-frozen" specification (governs BOTH BTM GoE directly and
    WTM GoE via `tauBoard` with zero duplicated proof!). -/
def WhiteFrozenSpec (s : C0State) : Prop :=
  C0LegalCore s ∧ C0CheckFree s ∧ whiteHasPred s = false

/-! #### Constructive Pigeonhole Toolkit & Check-Freeness of All Depth-1 GoE States -/

private def knList (s : C0State) : List Sq := s.wK.toList ++ s.bK.toList

private theorem knList_length (s : C0State) : (knList s).length = s.wK.card + s.bK.card := by
  unfold knList
  rw [List.length_append, KnightSet.toList_length, KnightSet.toList_length]

private theorem mem_knList_iff (s : C0State) (q : Sq) :
    q ∈ knList s ↔ isKnOcc s q = true := by
  unfold knList isKnOcc
  rw [List.mem_append, KnightSet.mem_toList_iff, KnightSet.mem_toList_iff]
  cases s.wK.mem q <;> cases s.bK.mem q <;>
    (constructor <;> intro h <;>
      first | rfl | exact Or.inl rfl | exact Or.inr rfl | exact absurd h (by decide) | (rcases h with h | h <;> exact absurd h (by decide)))

private theorem knList_le_four (s : C0State) (hc : C0LegalCore s) :
    (knList s).length ≤ 4 := by
  rw [knList_length, hc.2.1, hc.2.2.1]
  have hsum := C0Frame.fW_add_fB_of_valid s.fr hc.1
  rw [← hsum]
  exact Nat.le_add_right _ _

private theorem nodup_append_disj {α : Type} {l₁ l₂ : List α}
    (h₁ : l₁.Nodup) (h₂ : l₂.Nodup) (hd : ∀ x, x ∈ l₁ → x ∉ l₂) : (l₁ ++ l₂).Nodup := by
  induction l₁ with
  | nil => exact h₂
  | cons a t ih =>
    have ⟨ha, ht⟩ := nodup_cons_elim h₁
    refine nodup_cons_intro (fun hmem => ?_) (ih ht (fun x hx => hd x (List.Mem.tail a hx)))
    rcases List.mem_append.mp hmem with h1 | h2
    · exact ha h1
    · exact hd a (List.Mem.head t) h2

private theorem exists_of_all_eq_false {α : Type} (p : α → Bool) :
    ∀ {xs : List α}, xs.all p = false → ∃ x, x ∈ xs ∧ p x = false
  | [], h => by cases h
  | a :: t, h => by
    cases hp : p a with
    | false => exact ⟨a, List.Mem.head t, hp⟩
    | true =>
      rw [List.all_cons, hp, Bool.true_and] at h
      rcases exists_of_all_eq_false p h with ⟨x, hx, hpx⟩
      exact ⟨x, List.Mem.tail a hx, hpx⟩

private theorem all_eq_true_elim {α : Type} (p : α → Bool) :
    ∀ {xs : List α}, xs.all p = true → ∀ x, x ∈ xs → p x = true
  | [], _, _, hx => nomatch hx
  | a :: t, h, x, hx => by
    rw [List.all_cons] at h
    cases hp : p a with
    | false => rw [hp] at h; cases h
    | true =>
      rw [hp, Bool.true_and] at h
      cases mem_cons_elim hx with
      | inl hEq => subst hEq; exact hp
      | inr hxt => exact all_eq_true_elim p h x hxt

private theorem any_eq_true_of_mem {α : Type} (p : α → Bool) :
    ∀ {xs : List α} {x : α}, x ∈ xs → p x = true → xs.any p = true
  | [], _, hx, _ => nomatch hx
  | a :: t, x, hx, hpx => by
    rw [List.any_cons]
    cases mem_cons_elim hx with
    | inl hEq => subst hEq; rw [hpx]; rfl
    | inr hxt =>
      rw [any_eq_true_of_mem p hxt hpx]
      cases p a <;> rfl

/-- Constructive zero-axiom pigeonhole escape lemma:
    if `xs` and `req` are disjoint nodup lists, `req ⊆ knList s`, and `(knList s).length < xs.length + req.length`,
    then there exists a concrete square `q ∈ xs` NOT occupied by any knight (`isKnOcc s q = false`). -/
private theorem exists_not_in_knList {s : C0State} {xs req : List Sq}
    (hndX : xs.Nodup) (hndR : req.Nodup)
    (hdisj : ∀ q, q ∈ xs → q ∉ req)
    (hreq : ∀ q, q ∈ req → q ∈ knList s)
    (hgt : (knList s).length < xs.length + req.length) :
    ∃ q, q ∈ xs ∧ isKnOcc s q = false := by
  cases hall : xs.all (fun q => isKnOcc s q) with
  | false => exact exists_of_all_eq_false (fun q => isKnOcc s q) hall
  | true =>
    exfalso
    have hnd := nodup_append_disj hndX hndR hdisj
    have hsub : ∀ q, q ∈ xs ++ req → q ∈ knList s := by
      intro q hq
      rcases List.mem_append.mp hq with hx | hr
      · exact (mem_knList_iff s q).mpr (all_eq_true_elim _ hall q hx)
      · exact hreq q hr
    have hle := pigeonhole_list hnd hsub
    rw [List.length_append] at hle
    exact Nat.not_lt_of_ge hle hgt

private theorem frameOcc_rank45_false (fr : C0Frame) (q : Sq)
    (hr : q.rank = .r4 ∨ q.rank = .r5) : frameOcc fr q = false := by
  have h0 : isAlwaysFixedSq q = false := by
    cases q with | mk f rk =>
    rcases hr with rfl | rfl <;> cases f <;> rfl
  have h1 : qkOcc sqD1 sqE1 fr.qkW q = false := by
    cases q with | mk f rk => rcases hr with rfl | rfl <;> cases fr.qkW <;> cases f <;> rfl
  have h2 : qkOcc sqD8 sqE8 fr.qkB q = false := by
    cases q with | mk f rk => rcases hr with rfl | rfl <;> cases fr.qkB <;> cases f <;> rfl
  have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA q = false := by
    cases q with | mk f rk => rcases hr with rfl | rfl <;> cases fr.wA <;> cases f <;> rfl
  have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH q = false := by
    cases q with | mk f rk => rcases hr with rfl | rfl <;> cases fr.wH <;> cases f <;> rfl
  have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA q = false := by
    cases q with | mk f rk => rcases hr with rfl | rfl <;> cases fr.bA <;> cases f <;> rfl
  have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH q = false := by
    cases q with | mk f rk => rcases hr with rfl | rfl <;> cases fr.bH <;> cases f <;> rfl
  unfold frameOcc
  rw [h0, h1, h2, h3, h4, h5, h6]; rfl

private theorem isBkChk_rank45_false (fr : C0Frame) (q : Sq)
    (hr : q.rank = .r4 ∨ q.rank = .r5) : isBkChk fr q = false := by
  unfold isBkChk bkCheckSqs
  cases q with | mk f rk => rcases hr with rfl | rfl <;> cases fr.qkB <;> cases f <;> rfl

/-- Zero depth-1 GoE states are in knight check: every square in `{c6, d6, e6, f6}` has
    `4` distinct always-empty rank-4/5 knight neighbors `> 3` other knights! -/
private theorem whiteHasPred_false_implies_no_bkChk (s : C0State)
    (hcore : C0LegalCore s)
    (hnotdbl : ¬ (s.wK.mem (bkCheckSqs s.fr).1 = true ∧ s.wK.mem (bkCheckSqs s.fr).2 = true))
    (hpred : whiteHasPred s = false) :
    s.wK.mem (bkCheckSqs s.fr).1 = false ∧ s.wK.mem (bkCheckSqs s.fr).2 = false := by
  have hSingleImpossible : ∀ (c : Sq),
      (c = sqC6 ∨ c = sqD6 ∨ c = sqE6 ∨ c = sqF6) →
      s.wK.mem c = true →
      (knightNbrs c).any (fun q => isEmpty s q && !isBkChk s.fr q) = true := by
    have hFromList : ∀ (c : Sq) (xs : List Sq),
        s.wK.mem c = true →
        xs.Nodup → xs.length = 4 →
        (∀ q, q ∈ xs → q ∈ knightNbrs c) →
        (∀ q, q ∈ xs → q ≠ c) →
        (∀ q, q ∈ xs → q.rank = .r4 ∨ q.rank = .r5) →
        (knightNbrs c).any (fun q => isEmpty s q && !isBkChk s.fr q) = true := by
      intro c xs hmemc hndX hlenX hnbr hnec hrk
      have hgt : (knList s).length < xs.length + ([c] : List Sq).length := by
        rw [hlenX]
        exact Nat.lt_of_le_of_lt (knList_le_four s hcore) (by decide : 4 < 4 + 1)
      have hreqC : ∀ q, q ∈ ([c] : List Sq) → q ∈ knList s := by
        intro q hq; cases mem_cons_elim hq with
        | inl hEq => subst q; exact (mem_knList_iff s c).mpr (by unfold isKnOcc; rw [hmemc]; rfl)
        | inr h => cases h
      have hdisjC : ∀ q, q ∈ xs → q ∉ ([c] : List Sq) := by
        intro q hq hmc
        cases mem_cons_elim hmc with
        | inl hEq => exact hnec q hq hEq
        | inr h => cases h
      have hnd1 : ([c] : List Sq).Nodup := nodup_cons_intro (fun h => by cases h) List.Pairwise.nil
      rcases exists_not_in_knList hndX hnd1 hdisjC hreqC hgt with ⟨q, hqx, hnq⟩
      apply any_eq_true_of_mem _ (hnbr q hqx)
      have hemp : isEmpty s q = true :=
        (isEmpty_eq_true_iff s q).mpr ⟨frameOcc_rank45_false s.fr q (hrk q hqx), hnq⟩
      have hnbk : isBkChk s.fr q = false := isBkChk_rank45_false s.fr q (hrk q hqx)
      rw [hemp, hnbk]; rfl
    have hmem4 : ∀ {a b c d x : Sq}, x ∈ [a, b, c, d] → x = a ∨ x = b ∨ x = c ∨ x = d := by
      intro a b c d x hx
      cases hx with
      | head => exact Or.inl rfl
      | tail _ hx => cases hx with
        | head => exact Or.inr (Or.inl rfl)
        | tail _ hx => cases hx with
          | head => exact Or.inr (Or.inr (Or.inl rfl))
          | tail _ hx => cases hx with
            | head => exact Or.inr (Or.inr (Or.inr rfl))
            | tail _ hx => cases hx
    intro c hc hmemc
    rcases hc with rfl | rfl | rfl | rfl
    · exact hFromList sqC6 [Sq.b4, Sq.d4, Sq.a5, Sq.e5] hmemc (by decide) rfl
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> decide)
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> decide)
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> first | exact Or.inl rfl | exact Or.inr rfl)
    · exact hFromList sqD6 [Sq.c4, Sq.e4, Sq.b5, Sq.f5] hmemc (by decide) rfl
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> decide)
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> decide)
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> first | exact Or.inl rfl | exact Or.inr rfl)
    · exact hFromList sqE6 [Sq.d4, Sq.f4, Sq.c5, Sq.g5] hmemc (by decide) rfl
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> decide)
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> decide)
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> first | exact Or.inl rfl | exact Or.inr rfl)
    · exact hFromList sqF6 [Sq.e4, Sq.g4, Sq.d5, Sq.h5] hmemc (by decide) rfl
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> decide)
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> decide)
        (fun q hq => by rcases hmem4 hq with rfl | rfl | rfl | rfl <;> first | exact Or.inl rfl | exact Or.inr rfl)
  have hc1 : (bkCheckSqs s.fr).1 = sqC6 ∨ (bkCheckSqs s.fr).1 = sqD6 ∨
             (bkCheckSqs s.fr).1 = sqE6 ∨ (bkCheckSqs s.fr).1 = sqF6 := by
    unfold bkCheckSqs; cases s.fr.qkB <;> decide
  have hc2 : (bkCheckSqs s.fr).2 = sqC6 ∨ (bkCheckSqs s.fr).2 = sqD6 ∨
             (bkCheckSqs s.fr).2 = sqE6 ∨ (bkCheckSqs s.fr).2 = sqF6 := by
    unfold bkCheckSqs; cases s.fr.qkB <;> decide
  cases h1 : s.wK.mem (bkCheckSqs s.fr).1 <;> cases h2 : s.wK.mem (bkCheckSqs s.fr).2
  · exact ⟨rfl, rfl⟩
  · exfalso
    unfold whiteHasPred at hpred; dsimp only at hpred
    rw [h1, h2] at hpred
    have hx : xor false true = true := rfl
    rw [ite_pos hx, ite_neg (by decide : ¬ (false = true))] at hpred
    rw [hSingleImpossible (bkCheckSqs s.fr).2 hc2 h2] at hpred; cases hpred
  · exfalso
    unfold whiteHasPred at hpred; dsimp only at hpred
    rw [h1, h2] at hpred
    have hx : xor true false = true := rfl
    rw [ite_pos hx, ite_pos rfl] at hpred
    rw [hSingleImpossible (bkCheckSqs s.fr).1 hc1 h1] at hpred; cases hpred
  · exact absurd ⟨h1, h2⟩ hnotdbl

/-- Every depth-1 GoE state in `C_0^{W1}` is strictly check-free (`C0CheckFree s`)! -/
theorem C0IsGoE_implies_checkFree (s : C0State) (h : C0IsGoE s) : C0CheckFree s := by
  rcases h with ⟨hL, hp⟩
  cases hstm : s.stm with
  | black =>
    unfold hasPredInC0 at hp; rw [hstm] at hp
    have hchk := hL.2.2; unfold C0CheckOk at hchk; rw [hstm] at hchk
    have hnb := whiteHasPred_false_implies_no_bkChk s hL.1 hchk.2.2 hp
    exact ⟨hnb.1, hnb.2, hchk.1, hchk.2.1⟩
  | white =>
    unfold hasPredInC0 at hp; rw [hstm] at hp
    have hchk := hL.2.2; unfold C0CheckOk at hchk; rw [hstm] at hchk
    have hcore' := C0LegalCore_tauBoard s hL.1
    have hnotdbl' : ¬ ((tauBoard s).wK.mem (bkCheckSqs (tauBoard s).fr).1 = true ∧
                       (tauBoard s).wK.mem (bkCheckSqs (tauBoard s).fr).2 = true) := by
      unfold tauBoard; dsimp only
      rw [bkCheckSqs_mirror, KnightSet.mem_flipRank, KnightSet.mem_flipRank]
      exact hchk.2.2
    have hnb' := whiteHasPred_false_implies_no_bkChk (tauBoard s) hcore' hnotdbl' hp
    unfold tauBoard at hnb'; dsimp only at hnb'
    rw [bkCheckSqs_mirror, KnightSet.mem_flipRank, KnightSet.mem_flipRank] at hnb'
    exact ⟨hchk.1, hchk.2.1, hnb'.1, hnb'.2⟩

/-! #### Structural Classification of `WhiteFrozenSpec` (Families 1, 2, 3) -/

/-- Exact 24-square `safeMid` zone (`ranks 4-5` + `{b3..g3}` + `{b6, g6}`): ALWAYS empty of
    `frameOcc` on unsealed frames (`cW = cB = 0`), ALWAYS disjoint from `bkCheckSqs`, and
    ALWAYS disjoint from `{a1, b1, a2, h1, g1, h2}`! -/
private def isSafeMid (q : Sq) : Bool :=
  match q.rank with
  | .r1 | .r2 | .r7 | .r8 => false
  | .r3 => q.file != .fa && q.file != .fh
  | .r4 | .r5 => true
  | .r6 => q.file == .fb || q.file == .fg

private theorem isSafeMid_props (fr : C0Frame) (hcW : fr.cW = 0) (hcB : fr.cB = 0) (q : Sq)
    (hs : isSafeMid q = true) :
    frameOcc fr q = false ∧ isBkChk fr q = false := by
  have huA : fr.wA.isUnsealed = true := by
    unfold C0Frame.cW at hcW; cases h : fr.wA <;> rw [h] at hcW <;>
      first | rfl | (cases h2 : fr.wH <;> rw [h2] at hcW <;> cases hcW)
  have huH : fr.wH.isUnsealed = true := by
    unfold C0Frame.cW at hcW; cases h : fr.wH <;> rw [h] at hcW <;>
      first | rfl | (cases h2 : fr.wA <;> rw [h2] at hcW <;> cases hcW)
  have huBA : fr.bA.isUnsealed = true := by
    unfold C0Frame.cB at hcB; cases h : fr.bA <;> rw [h] at hcB <;>
      first | rfl | (cases h2 : fr.bH <;> rw [h2] at hcB <;> cases hcB)
  have huBH : fr.bH.isUnsealed = true := by
    unfold C0Frame.cB at hcB; cases h : fr.bH <;> rw [h] at hcB <;>
      first | rfl | (cases h2 : fr.bA <;> rw [h2] at hcB <;> cases hcB)
  have h0 : isAlwaysFixedSq q = false := by
    cases q with | mk f rk => cases rk <;> cases f <;> first | rfl | exact absurd hs (by decide)
  have h1 : qkOcc sqD1 sqE1 fr.qkW q = false := by
    cases q with | mk f rk => cases rk <;> cases f <;> cases fr.qkW <;> first | rfl | exact absurd hs (by decide)
  have h2 : qkOcc sqD8 sqE8 fr.qkB q = false := by
    cases q with | mk f rk => cases rk <;> cases f <;> cases fr.qkB <;> first | rfl | exact absurd hs (by decide)
  have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA q = false := by
    cases q with | mk f rk =>
    cases h : fr.wA <;> rw [h] at huA <;> first | exact absurd huA (by decide) | (cases rk <;> cases f <;> first | rfl | exact absurd hs (by decide))
  have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH q = false := by
    cases q with | mk f rk =>
    cases h : fr.wH <;> rw [h] at huH <;> first | exact absurd huH (by decide) | (cases rk <;> cases f <;> first | rfl | exact absurd hs (by decide))
  have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA q = false := by
    cases q with | mk f rk =>
    cases h : fr.bA <;> rw [h] at huBA <;> first | exact absurd huBA (by decide) | (cases rk <;> cases f <;> first | rfl | exact absurd hs (by decide))
  have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH q = false := by
    cases q with | mk f rk =>
    cases h : fr.bH <;> rw [h] at huBH <;> first | exact absurd huBH (by decide) | (cases rk <;> cases f <;> first | rfl | exact absurd hs (by decide))
  have hbk : isBkChk fr q = false := by
    unfold isBkChk bkCheckSqs
    cases q with | mk f rk => cases rk <;> cases f <;> cases fr.qkB <;> first | rfl | exact absurd hs (by decide)
  unfold frameOcc
  rw [h0, h1, h2, h3, h4, h5, h6]
  exact ⟨rfl, hbk⟩

private theorem whiteFrozenSpec_unpack (s : C0State) (hf : WhiteFrozenSpec s) :
    wingHasRetr sqA1 sqB1 sqA2 s.fr.wA s = false ∧
    wingHasRetr sqH1 sqG1 sqH2 s.fr.wH s = false ∧
    (∀ w, s.wK.mem w = true → ∀ q, q ∈ knightNbrs w → isEmpty s q = true → isBkChk s.fr q = true) ∧
    (s.fr.qkW = .qDeadKe → isEmpty s sqD1 = true → s.bK.mem sqC3 = true ∧ s.bK.mem sqE3 = true) ∧
    (s.fr.qkW = .qDeadKd → isEmpty s sqE1 = true → s.bK.mem sqD3 = true ∧ s.bK.mem sqF3 = true) ∧
    (s.fr.qkB = .qDeadKe → s.wK.mem sqD8 = true → isEmpty s sqC6 = false ∧ isEmpty s sqE6 = false) := by
  rcases hf with ⟨_, hcf, hp⟩
  unfold whiteHasPred at hp; dsimp only at hp
  rw [hcf.1, hcf.2.1] at hp
  rw [ite_neg (by decide : ¬ (xor false false = true))] at hp
  have hsplit : ∀ a b c d e : Bool, ((a || b) || c || d || e) = false →
      a = false ∧ b = false ∧ c = false ∧ d = false ∧ e = false := by
    intro a b c d e h; cases a <;> cases b <;> cases c <;> cases d <;> cases e <;>
      first | exact ⟨rfl, rfl, rfl, rfl, rfl⟩ | cases h
  rcases hsplit _ _ _ _ _ hp with ⟨hWA, hWH, hKn, hKg, hQC⟩
  refine ⟨hWA, hWH, ?_, ?_, ?_, ?_⟩
  · intro w hw q hq hemp
    cases hbk : isBkChk s.fr q with
    | true => rfl
    | false =>
      exfalso
      have hinner : (knightNbrs w).any (fun x => isEmpty s x && !isBkChk s.fr x) = true :=
        any_eq_true_of_mem _ hq (by rw [hemp, hbk]; rfl)
      have houter := any_eq_true_of_mem
        (fun nq => (knightNbrs nq).any (fun x => isEmpty s x && !isBkChk s.fr x))
        ((KnightSet.mem_toList_iff s.wK w).mpr hw) hinner
      rw [houter] at hKn; cases hKn
  · intro hqk hemp
    rw [hqk, hemp] at hKg
    cases h1 : s.bK.mem sqC3 <;> cases h2 : s.bK.mem sqE3 <;> rw [h1, h2] at hKg <;>
      first | exact ⟨rfl, rfl⟩ | cases hKg
  · intro hqk hemp
    rw [hqk, hemp] at hKg
    cases h1 : s.bK.mem sqD3 <;> cases h2 : s.bK.mem sqF3 <;> rw [h1, h2] at hKg <;>
      first | exact ⟨rfl, rfl⟩ | cases hKg
  · intro hqk hwd8
    rw [hqk, hwd8] at hQC
    cases h1 : isEmpty s sqC6 <;> cases h2 : isEmpty s sqE6 <;> rw [h1, h2] at hQC <;>
      first | exact ⟨rfl, rfl⟩ | cases hQC

private theorem wAReq_mem_elim (w : WingState) (q : Sq) (hq : q ∈ wAReq w) :
    wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 w q = false ∧ (q = sqA1 ∨ q = sqB1 ∨ q = sqA2) := by
  have h1 : ∀ (a : Sq), q ∈ [a] → q = a := fun a h => by
    cases h with | head => rfl | tail _ h => cases h
  have h2 : ∀ (a b : Sq), q ∈ [a, b] → q = a ∨ q = b := fun a b h => by
    cases h with | head => exact Or.inl rfl | tail _ h => cases h with | head => exact Or.inr rfl | tail _ h => cases h
  cases w with
  | homeCorner => rcases h1 _ hq with rfl; exact ⟨rfl, by decide⟩
  | homeAdj    => rcases h1 _ hq with rfl; exact ⟨rfl, by decide⟩
  | pushCorner => rcases h2 _ _ hq with rfl | rfl <;> exact ⟨rfl, by decide⟩
  | pushAdj    => rcases h2 _ _ hq with rfl | rfl <;> exact ⟨rfl, by decide⟩
  | pushHome   => rcases h1 _ hq with rfl; exact ⟨rfl, by decide⟩
  | sealW      => rcases h1 _ hq with rfl; exact ⟨rfl, by decide⟩
  | sealB      => rcases h1 _ hq with rfl; exact ⟨rfl, by decide⟩

private theorem wHReq_mem_elim (w : WingState) (q : Sq) (hq : q ∈ wHReq w) :
    wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 w q = false ∧ (q = sqH1 ∨ q = sqG1 ∨ q = sqH2) := by
  have h1 : ∀ (a : Sq), q ∈ [a] → q = a := fun a h => by
    cases h with | head => rfl | tail _ h => cases h
  have h2 : ∀ (a b : Sq), q ∈ [a, b] → q = a ∨ q = b := fun a b h => by
    cases h with | head => exact Or.inl rfl | tail _ h => cases h with | head => exact Or.inr rfl | tail _ h => cases h
  cases w with
  | homeCorner => rcases h1 _ hq with rfl; exact ⟨rfl, by decide⟩
  | homeAdj    => rcases h1 _ hq with rfl; exact ⟨rfl, by decide⟩
  | pushCorner => rcases h2 _ _ hq with rfl | rfl <;> exact ⟨rfl, by decide⟩
  | pushAdj    => rcases h2 _ _ hq with rfl | rfl <;> exact ⟨rfl, by decide⟩
  | pushHome   => rcases h1 _ hq with rfl; exact ⟨rfl, by decide⟩
  | sealW      => rcases h1 _ hq with rfl; exact ⟨rfl, by decide⟩
  | sealB      => rcases h1 _ hq with rfl; exact ⟨rfl, by decide⟩

private theorem req_subset_knList (s : C0State) (hf : WhiteFrozenSpec s) :
    let req := wAReq s.fr.wA ++ wHReq s.fr.wH
    req.Nodup ∧ 2 ≤ req.length ∧
    (∀ q, q ∈ req → q ∈ knList s) ∧
    (∀ q, q ∈ req → q = sqA1 ∨ q = sqB1 ∨ q = sqA2 ∨ q = sqH1 ∨ q = sqG1 ∨ q = sqH2) := by
  have hun := whiteFrozenSpec_unpack s hf
  have hAocc : ∀ q, q ∈ wAReq s.fr.wA → frameOcc s.fr q = false := by
    intro q hq
    rcases wAReq_mem_elim s.fr.wA q hq with ⟨h3, hqz⟩
    have h0 : isAlwaysFixedSq q = false := by rcases hqz with rfl | rfl | rfl <;> rfl
    have h1 : qkOcc sqD1 sqE1 s.fr.qkW q = false := by rcases hqz with rfl | rfl | rfl <;> cases s.fr.qkW <;> rfl
    have h2 : qkOcc sqD8 sqE8 s.fr.qkB q = false := by rcases hqz with rfl | rfl | rfl <;> cases s.fr.qkB <;> rfl
    have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 s.fr.wH q = false := by rcases hqz with rfl | rfl | rfl <;> cases s.fr.wH <;> rfl
    have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 s.fr.bA q = false := by rcases hqz with rfl | rfl | rfl <;> cases s.fr.bA <;> rfl
    have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 s.fr.bH q = false := by rcases hqz with rfl | rfl | rfl <;> cases s.fr.bH <;> rfl
    unfold frameOcc; rw [h0, h1, h2, h3, h4, h5, h6]; rfl
  have hHocc : ∀ q, q ∈ wHReq s.fr.wH → frameOcc s.fr q = false := by
    intro q hq
    rcases wHReq_mem_elim s.fr.wH q hq with ⟨h4, hqz⟩
    have h0 : isAlwaysFixedSq q = false := by rcases hqz with rfl | rfl | rfl <;> rfl
    have h1 : qkOcc sqD1 sqE1 s.fr.qkW q = false := by rcases hqz with rfl | rfl | rfl <;> cases s.fr.qkW <;> rfl
    have h2 : qkOcc sqD8 sqE8 s.fr.qkB q = false := by rcases hqz with rfl | rfl | rfl <;> cases s.fr.qkB <;> rfl
    have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 s.fr.wA q = false := by rcases hqz with rfl | rfl | rfl <;> cases s.fr.wA <;> rfl
    have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 s.fr.bA q = false := by rcases hqz with rfl | rfl | rfl <;> cases s.fr.bA <;> rfl
    have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 s.fr.bH q = false := by rcases hqz with rfl | rfl | rfl <;> cases s.fr.bH <;> rfl
    unfold frameOcc; rw [h0, h1, h2, h3, h4, h5, h6]; rfl
  have hnd : (wAReq s.fr.wA ++ wHReq s.fr.wH).Nodup := by
    cases s.fr.wA <;> cases s.fr.wH <;> decide
  have hlen : 2 ≤ (wAReq s.fr.wA ++ wHReq s.fr.wH).length := by
    cases s.fr.wA <;> cases s.fr.wH <;> decide
  have hsub : ∀ q, q ∈ wAReq s.fr.wA ++ wHReq s.fr.wH → q ∈ knList s := by
    intro q hq
    apply (mem_knList_iff s q).mpr
    rcases List.mem_append.mp hq with hA | hH
    · have hne : isEmpty s q = false := by
        cases he : isEmpty s q with
        | false => rfl
        | true =>
          have htr := any_eq_true_of_mem (fun x => isEmpty s x) hA he
          unfold wAReq at htr
          have hw := hun.1; unfold wingHasRetr at hw; rw [htr] at hw; cases hw
      have ho := hAocc q hA
      cases hk : isKnOcc s q with
      | true => rfl
      | false => rw [(isEmpty_eq_true_iff s q).mpr ⟨ho, hk⟩] at hne; cases hne
    · have hne : isEmpty s q = false := by
        cases he : isEmpty s q with
        | false => rfl
        | true =>
          have htr := any_eq_true_of_mem (fun x => isEmpty s x) hH he
          unfold wHReq at htr
          have hw := hun.2.1; unfold wingHasRetr at hw; rw [htr] at hw; cases hw
      have ho := hHocc q hH
      cases hk : isKnOcc s q with
      | true => rfl
      | false => rw [(isEmpty_eq_true_iff s q).mpr ⟨ho, hk⟩] at hne; cases hne
  have hzone : ∀ q, q ∈ wAReq s.fr.wA ++ wHReq s.fr.wH →
      q = sqA1 ∨ q = sqB1 ∨ q = sqA2 ∨ q = sqH1 ∨ q = sqG1 ∨ q = sqH2 := by
    intro q hq
    rcases List.mem_append.mp hq with hA | hH
    · rcases (wAReq_mem_elim s.fr.wA q hA).2 with rfl | rfl | rfl <;> decide
    · rcases (wHReq_mem_elim s.fr.wH q hH).2 with rfl | rfl | rfl <;> decide
  exact ⟨hnd, hlen, hsub, hzone⟩

private theorem frameOcc_b3_false_of_wA_unsealed (fr : C0Frame) (hu : fr.wA.isUnsealed = true) :
    frameOcc fr sqB3 = false := by
  have h0 : isAlwaysFixedSq sqB3 = false := rfl
  have h1 : qkOcc sqD1 sqE1 fr.qkW sqB3 = false := by cases fr.qkW <;> rfl
  have h2 : qkOcc sqD8 sqE8 fr.qkB sqB3 = false := by cases fr.qkB <;> rfl
  have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA sqB3 = false := by
    cases h : fr.wA <;> rw [h] at hu <;> first | rfl | cases hu
  have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH sqB3 = false := by cases fr.wH <;> rfl
  have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA sqB3 = false := by cases fr.bA <;> rfl
  have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH sqB3 = false := by cases fr.bH <;> rfl
  unfold frameOcc; rw [h0, h1, h2, h3, h4, h5, h6]; rfl

private theorem frameOcc_g3_false_of_wH_unsealed (fr : C0Frame) (hu : fr.wH.isUnsealed = true) :
    frameOcc fr sqG3 = false := by
  have h0 : isAlwaysFixedSq sqG3 = false := rfl
  have h1 : qkOcc sqD1 sqE1 fr.qkW sqG3 = false := by cases fr.qkW <;> rfl
  have h2 : qkOcc sqD8 sqE8 fr.qkB sqG3 = false := by cases fr.qkB <;> rfl
  have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA sqG3 = false := by cases fr.wA <;> rfl
  have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH sqG3 = false := by
    cases h : fr.wH <;> rw [h] at hu <;> first | rfl | cases hu
  have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA sqG3 = false := by cases fr.bA <;> rfl
  have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH sqG3 = false := by cases fr.bH <;> rfl
  unfold frameOcc; rw [h0, h1, h2, h3, h4, h5, h6]; rfl

private theorem frameOcc_d1_false_of_qDeadKe (fr : C0Frame) (hq : fr.qkW = .qDeadKe) :
    frameOcc fr sqD1 = false := by
  have h0 : isAlwaysFixedSq sqD1 = false := rfl
  have h1 : qkOcc sqD1 sqE1 fr.qkW sqD1 = false := by rw [hq]; rfl
  have h2 : qkOcc sqD8 sqE8 fr.qkB sqD1 = false := by cases fr.qkB <;> rfl
  have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA sqD1 = false := by cases fr.wA <;> rfl
  have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH sqD1 = false := by cases fr.wH <;> rfl
  have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA sqD1 = false := by cases fr.bA <;> rfl
  have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH sqD1 = false := by cases fr.bH <;> rfl
  unfold frameOcc; rw [h0, h1, h2, h3, h4, h5, h6]; rfl

private theorem frameOcc_e1_false_of_qDeadKd (fr : C0Frame) (hq : fr.qkW = .qDeadKd) :
    frameOcc fr sqE1 = false := by
  have h0 : isAlwaysFixedSq sqE1 = false := rfl
  have h1 : qkOcc sqD1 sqE1 fr.qkW sqE1 = false := by rw [hq]; rfl
  have h2 : qkOcc sqD8 sqE8 fr.qkB sqE1 = false := by cases fr.qkB <;> rfl
  have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA sqE1 = false := by cases fr.wA <;> rfl
  have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH sqE1 = false := by cases fr.wH <;> rfl
  have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA sqE1 = false := by cases fr.bA <;> rfl
  have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH sqE1 = false := by cases fr.bH <;> rfl
  unfold frameOcc; rw [h0, h1, h2, h3, h4, h5, h6]; rfl

private theorem frameOcc_a3_false_of_homeCorner (fr : C0Frame) (hw : fr.wA = .homeCorner) :
    frameOcc fr sqA3 = false := by
  have h0 : isAlwaysFixedSq sqA3 = false := rfl
  have h1 : qkOcc sqD1 sqE1 fr.qkW sqA3 = false := by cases fr.qkW <;> rfl
  have h2 : qkOcc sqD8 sqE8 fr.qkB sqA3 = false := by cases fr.qkB <;> rfl
  have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA sqA3 = false := by rw [hw]; rfl
  have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH sqA3 = false := by cases fr.wH <;> rfl
  have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA sqA3 = false := by cases fr.bA <;> rfl
  have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH sqA3 = false := by cases fr.bH <;> rfl
  unfold frameOcc; rw [h0, h1, h2, h3, h4, h5, h6]; rfl

private theorem frameOcc_h3_false_of_homeCorner (fr : C0Frame) (hw : fr.wH = .homeCorner) :
    frameOcc fr sqH3 = false := by
  have h0 : isAlwaysFixedSq sqH3 = false := rfl
  have h1 : qkOcc sqD1 sqE1 fr.qkW sqH3 = false := by cases fr.qkW <;> rfl
  have h2 : qkOcc sqD8 sqE8 fr.qkB sqH3 = false := by cases fr.qkB <;> rfl
  have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA sqH3 = false := by cases fr.wA <;> rfl
  have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH sqH3 = false := by rw [hw]; rfl
  have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA sqH3 = false := by cases fr.bA <;> rfl
  have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH sqH3 = false := by cases fr.bH <;> rfl
  unfold frameOcc; rw [h0, h1, h2, h3, h4, h5, h6]; rfl

private theorem frameOcc_a6_false_of_home (fr : C0Frame)
    (hb : fr.bA = .homeCorner ∨ fr.bA = .homeAdj) : frameOcc fr sqA6 = false := by
  have h0 : isAlwaysFixedSq sqA6 = false := rfl
  have h1 : qkOcc sqD1 sqE1 fr.qkW sqA6 = false := by cases fr.qkW <;> rfl
  have h2 : qkOcc sqD8 sqE8 fr.qkB sqA6 = false := by cases fr.qkB <;> rfl
  have h3 : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 fr.wA sqA6 = false := by cases fr.wA <;> rfl
  have h4 : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 fr.wH sqA6 = false := by cases fr.wH <;> rfl
  have h5 : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 fr.bA sqA6 = false := by rcases hb with h | h <;> rw [h] <;> rfl
  have h6 : wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 fr.bH sqA6 = false := by cases fr.bH <;> rfl
  unfold frameOcc; rw [h0, h1, h2, h3, h4, h5, h6]; rfl

private def isRank12WingSq (q : Sq) : Bool :=
  q == sqA1 || q == sqB1 || q == sqA2 || q == sqH1 || q == sqG1 || q == sqH2

private def isR78Sq (q : Sq) : Bool :=
  q == sqA7 || q == sqH7 || q == sqA8 || q == sqB8 ||
  q == sqD8 || q == sqE8 || q == sqG8 || q == sqH8

private theorem safeMidNbrs_ge_two (q : Sq)
    (h1 : isRank12WingSq q = false) (h2 : isR78Sq q = false) (h3 : isAlwaysFixedSq q = false) :
    2 ≤ ((knightNbrs q).filter isSafeMid).length := by
  have hall : ∀ x : Sq,
      isRank12WingSq x = false → isR78Sq x = false → isAlwaysFixedSq x = false →
      2 ≤ ((knightNbrs x).filter isSafeMid).length := by decide
  exact hall q h1 h2 h3

/-- **Complete Pigeonhole Classification of `WhiteFrozenSpec` (`whiteFrozenSpec_classify`):**
    Every `WhiteFrozenSpec` state falls cleanly into one of the exact 3 families handled by
    `whiteGoEInvol` (`G1`, `G2`, `G3`, `G4`):
    1. **1-seal (`cB = 1`):** `cW = 0, cB = 1, tW = 1, tB = 0`, `wK = .zero`, `qkW = .qAlive`,
       and EVERY knight lies in `{a1, b1, a2, h1, g1, h2}` (zero knights on ranks 3–8!).
    2. **0-seal `b8 ∉ wK` (`cW = cB = 0`):** `qkW = .qAlive`, `sqD8 ∉ knList s`;
       - if `qkB = qDeadKd`, then `wK = {a1, h1}`, `bK = {b3, g3}`, and `wA, wH ∈ {homeAdj, pushHome}`!
       - if `qkB ≠ qDeadKd`, then ZERO knights on `d8, c6, e6`, and `sqD8` is not a knight neighbor of `wK`!
    3. **0-seal `b8 ∈ wK` (`cW = cB = 0`):** `qkB = .qDeadKd`, `qkW = .qAlive`,
       `bA ∈ {pushCorner, pushHome}`, `a8, a7 ∉ knList s`, AND EITHER:
       - `wK = {a1, b8}`, `wA ∈ {homeAdj, pushHome}`, `b1, a3 ∉ knList s`, OR
       - `wK = {h1, b8}`, `wH ∈ {homeAdj, pushHome}`, `g1, h3 ∉ knList s`! -/
private theorem whiteFrozenSpec_classify (s : C0State) (hf : WhiteFrozenSpec s) :
    (s.fr.cW = 0 ∧ s.fr.cB = 1 ∧ s.fr.tW = 1 ∧ s.fr.tB = 0 ∧ s.wK = .zero ∧ s.fr.qkW = .qAlive ∧
      ∀ q, isKnOcc s q = true → isRank12WingSq q = true) ∨
    (s.fr.cW = 0 ∧ s.fr.cB = 0 ∧ s.fr.qkW = .qAlive ∧ s.fr.qkB ≠ .qDeadKd ∧
      isKnOcc s sqD8 = false ∧
      (∀ w, s.wK.mem w = true → w = sqA1 ∨ w = sqH1 ∨ w = sqG8)) ∨
    (s.fr.cW = 0 ∧ s.fr.cB = 0 ∧ s.fr.qkW = .qAlive ∧ s.fr.qkB = .qDeadKd ∧
      s.wK.mem sqB8 = false ∧ s.wK.mem sqA1 = true ∧ s.wK.mem sqH1 = true ∧
      (s.fr.wA = .homeAdj ∨ s.fr.wA = .pushHome) ∧
      (s.fr.wH = .homeAdj ∨ s.fr.wH = .pushHome) ∧
      (∀ q, isKnOcc s q = true → q = sqA1 ∨ q = sqH1 ∨ q = sqB3 ∨ q = sqG3)) ∨
    (s.fr.cW = 0 ∧ s.fr.cB = 0 ∧ s.fr.qkW = .qAlive ∧ s.fr.qkB = .qDeadKd ∧
      s.wK.mem sqB8 = true ∧ (s.fr.bA = .pushCorner ∨ s.fr.bA = .pushHome) ∧
      isKnOcc s sqA8 = false ∧ isKnOcc s sqA7 = false ∧
      ((s.wK.mem sqA1 = true ∧ (s.fr.wA = .homeAdj ∨ s.fr.wA = .pushHome) ∧
        isKnOcc s sqB1 = false ∧ isKnOcc s sqA3 = false ∧
        ∀ w, s.wK.mem w = true → w = sqA1 ∨ w = sqB8) ∨
       (s.wK.mem sqA1 = false ∧ s.wK.mem sqH1 = true ∧ (s.fr.wH = .homeAdj ∨ s.fr.wH = .pushHome) ∧
        isKnOcc s sqG1 = false ∧ isKnOcc s sqH3 = false ∧
        ∀ w, s.wK.mem w = true → w = sqH1 ∨ w = sqB8))) := by
  have hun := whiteFrozenSpec_unpack s hf
  have hreq := req_subset_knList s hf
  let req := wAReq s.fr.wA ++ wHReq s.fr.wH
  have hreqLe : req.length ≤ (knList s).length := pigeonhole_list hreq.1 hreq.2.2.1
  have hsum := C0Frame.fW_add_fB_of_valid s.fr hf.1.1
  have hknEq : (knList s).length = s.fr.fW + s.fr.fB := by
    rw [knList_length, hf.1.2.1, hf.1.2.2.1]
  have hcLe1 : s.fr.cW + s.fr.cB ≤ 1 := by
    have h2 : 2 ≤ s.fr.fW + s.fr.fB := by rw [← hknEq]; exact Nat.le_trans hreq.2.1 hreqLe
    cases hcc : s.fr.cW + s.fr.cB with
    | zero => exact Nat.zero_le 1
    | succ k =>
      cases k with
      | zero => exact Nat.le_refl 1
      | succ k' =>
        exfalso
        rw [hcc] at hsum
        have h4 : 2 + 2 * (k' + 2) ≤ s.fr.fW + s.fr.fB + 2 * (k' + 2) := Nat.add_le_add_right h2 _
        rw [hsum] at h4
        have h6 : 6 ≤ 2 + 2 * (k' + 2) := by
          rw [Nat.mul_succ, Nat.mul_succ]
          have : 2 + (2 * k' + 2 + 2) = 2 * k' + 6 := by
            rw [Nat.add_comm 2, Nat.add_assoc (2 * k')]
          rw [this]; exact Nat.le_add_left 6 (2 * k')
        exact absurd (Nat.le_trans h6 h4) (by decide)
  cases hcSum : s.fr.cW + s.fr.cB with
  | succ k =>
    have hk0 : k = 0 := by
      cases k with | zero => rfl | succ k' => rw [hcSum] at hcLe1; cases hcLe1 with | step h => cases h
    subst hk0
    -- **Family 1 (`cW + cB = 1`):** `(knList s).length = 2`, ALL knights lie in `req ⊆ Rank12Wing`!
    have hkn2 : (knList s).length = 2 := by
      rw [hcSum] at hsum; rw [hknEq]
      exact Nat.add_right_cancel (hsum.trans (by decide : 4 = 2 + 2 * 1))
    have hallInReq : ∀ q, isKnOcc s q = true → q ∈ req := by
      intro q hq
      by_cases hm : q ∈ req
      · exact hm
      · exfalso
        have hnd1 : (q :: req).Nodup := nodup_cons_intro hm hreq.1
        have hsub1 : ∀ x, x ∈ q :: req → x ∈ knList s := by
          intro x hx; cases mem_cons_elim hx with
          | inl hEq => subst x; exact (mem_knList_iff s q).mpr hq
          | inr hr => exact hreq.2.2.1 x hr
        have hle := pigeonhole_list hnd1 hsub1
        rw [List.length_cons, hkn2] at hle
        exact Nat.not_lt_of_ge (Nat.le_trans (Nat.succ_le_succ hreq.2.1) hle) (by decide)
    have hallZone : ∀ q, isKnOcc s q = true → isRank12WingSq q = true := by
      intro q hq
      rcases hreq.2.2.2 q (hallInReq q hq) with rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
    have hqkW : s.fr.qkW = .qAlive := by
      cases hq : s.fr.qkW with
      | qAlive => rfl
      | qDeadKe =>
        exfalso
        have hnd1 : isKnOcc s sqD1 = false := by cases h : isKnOcc s sqD1 with | false => rfl | true => have hz := hallZone sqD1 h; cases hz
        have hnc3 : isKnOcc s sqC3 = false := by cases h : isKnOcc s sqC3 with | false => rfl | true => have hz := hallZone sqC3 h; cases hz
        have he : isEmpty s sqD1 = true := (isEmpty_eq_true_iff s sqD1).mpr ⟨frameOcc_d1_false_of_qDeadKe s.fr hq, hnd1⟩
        have hb := (hun.2.2.2.1 hq he).1
        unfold isKnOcc at hnc3; rw [hb, Bool.or_true] at hnc3; cases hnc3
      | qDeadKd =>
        exfalso
        have hne1 : isKnOcc s sqE1 = false := by cases h : isKnOcc s sqE1 with | false => rfl | true => have hz := hallZone sqE1 h; cases hz
        have hnd3 : isKnOcc s sqD3 = false := by cases h : isKnOcc s sqD3 with | false => rfl | true => have hz := hallZone sqD3 h; cases hz
        have he : isEmpty s sqE1 = true := (isEmpty_eq_true_iff s sqE1).mpr ⟨frameOcc_e1_false_of_qDeadKd s.fr hq, hne1⟩
        have hb := (hun.2.2.2.2.1 hq he).1
        unfold isKnOcc at hnd3; rw [hb, Bool.or_true] at hnd3; cases hnd3
    have hwK0 : s.wK = .zero := by
      cases hwk : s.wK with
      | zero => rfl
      | one w =>
        exfalso
        have hwm : s.wK.mem w = true := by rw [hwk]; unfold KnightSet.mem; simp
        have hwkn : isKnOcc s w = true := by unfold isKnOcc; rw [hwm]; rfl
        have hwz := hreq.2.2.2 w (hallInReq w hwkn)
        rcases hwz with rfl | rfl | rfl | rfl | rfl | rfl
        · -- `w = a1` -> `b3` is empty (`wA` must be unsealed because `frameOcc a1 = false`!)
          have hoccA1 := hf.1.2.2.2.1 sqA1 (Sq.mem_all sqA1) hwm
          have huA : s.fr.wA.isUnsealed = true := by
            cases hwa : s.fr.wA with | sealW | sealB => rw [frameOcc, hwa] at hoccA1; simp [wingOcc] at hoccA1 | _ => rfl
          have hnb3 : isKnOcc s sqB3 = false := by cases h : isKnOcc s sqB3 with | false => rfl | true => have hz := hallZone sqB3 h; cases hz
          have heb3 : isEmpty s sqB3 = true := (isEmpty_eq_true_iff s sqB3).mpr ⟨frameOcc_b3_false_of_wA_unsealed s.fr huA, hnb3⟩
          have hbk := hun.2.2.1 sqA1 hwm sqB3 (by decide) heb3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
        · -- `w = b1` -> `c3` is empty!
          have hnc3 : isKnOcc s sqC3 = false := by cases h : isKnOcc s sqC3 with | false => rfl | true => have hz := hallZone sqC3 h; cases hz
          have hec3 : isEmpty s sqC3 = true := (isEmpty_eq_true_iff s sqC3).mpr ⟨frameOcc_chkSq_false s.fr sqC3 (Or.inl rfl), hnc3⟩
          have hbk := hun.2.2.1 sqB1 hwm sqC3 (by decide) hec3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
        · -- `w = a2` -> `c3` is empty!
          have hnc3 : isKnOcc s sqC3 = false := by cases h : isKnOcc s sqC3 with | false => rfl | true => have hz := hallZone sqC3 h; cases hz
          have hec3 : isEmpty s sqC3 = true := (isEmpty_eq_true_iff s sqC3).mpr ⟨frameOcc_chkSq_false s.fr sqC3 (Or.inl rfl), hnc3⟩
          have hbk := hun.2.2.1 sqA2 hwm sqC3 (by decide) hec3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
        · -- `w = h1` -> `g3` is empty!
          have hoccH1 := hf.1.2.2.2.1 sqH1 (Sq.mem_all sqH1) hwm
          have huH : s.fr.wH.isUnsealed = true := by
            cases hwh : s.fr.wH with | sealW | sealB => rw [frameOcc, hwh] at hoccH1; simp [wingOcc] at hoccH1 | _ => rfl
          have hng3 : isKnOcc s sqG3 = false := by cases h : isKnOcc s sqG3 with | false => rfl | true => have hz := hallZone sqG3 h; cases hz
          have heg3 : isEmpty s sqG3 = true := (isEmpty_eq_true_iff s sqG3).mpr ⟨frameOcc_g3_false_of_wH_unsealed s.fr huH, hng3⟩
          have hbk := hun.2.2.1 sqH1 hwm sqG3 (by decide) heg3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
        · -- `w = g1` -> `f3` is empty!
          have hnf3 : isKnOcc s sqF3 = false := by cases h : isKnOcc s sqF3 with | false => rfl | true => have hz := hallZone sqF3 h; cases hz
          have hef3 : isEmpty s sqF3 = true := (isEmpty_eq_true_iff s sqF3).mpr ⟨frameOcc_chkSq_false s.fr sqF3 (Or.inr (Or.inr (Or.inr (Or.inl rfl)))), hnf3⟩
          have hbk := hun.2.2.1 sqG1 hwm sqF3 (by decide) hef3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
        · -- `w = h2` -> `f3` is empty!
          have hnf3 : isKnOcc s sqF3 = false := by cases h : isKnOcc s sqF3 with | false => rfl | true => have hz := hallZone sqF3 h; cases hz
          have hef3 : isEmpty s sqF3 = true := (isEmpty_eq_true_iff s sqF3).mpr ⟨frameOcc_chkSq_false s.fr sqF3 (Or.inr (Or.inr (Or.inr (Or.inl rfl)))), hnf3⟩
          have hbk := hun.2.2.1 sqH2 hwm sqF3 (by decide) hef3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
      | two w _ _ =>
        exfalso
        have hwm : s.wK.mem w = true := by rw [hwk]; unfold KnightSet.mem; simp
        have hwkn : isKnOcc s w = true := by unfold isKnOcc; rw [hwm]; rfl
        have hwz := hreq.2.2.2 w (hallInReq w hwkn)
        rcases hwz with rfl | rfl | rfl | rfl | rfl | rfl
        · have hoccA1 := hf.1.2.2.2.1 sqA1 (Sq.mem_all sqA1) hwm
          have huA : s.fr.wA.isUnsealed = true := by
            cases hwa : s.fr.wA with | sealW | sealB => rw [frameOcc, hwa] at hoccA1; simp [wingOcc] at hoccA1 | _ => rfl
          have hnb3 : isKnOcc s sqB3 = false := by cases h : isKnOcc s sqB3 with | false => rfl | true => have hz := hallZone sqB3 h; cases hz
          have heb3 : isEmpty s sqB3 = true := (isEmpty_eq_true_iff s sqB3).mpr ⟨frameOcc_b3_false_of_wA_unsealed s.fr huA, hnb3⟩
          have hbk := hun.2.2.1 sqA1 hwm sqB3 (by decide) heb3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
        · have hnc3 : isKnOcc s sqC3 = false := by cases h : isKnOcc s sqC3 with | false => rfl | true => have hz := hallZone sqC3 h; cases hz
          have hec3 : isEmpty s sqC3 = true := (isEmpty_eq_true_iff s sqC3).mpr ⟨frameOcc_chkSq_false s.fr sqC3 (Or.inl rfl), hnc3⟩
          have hbk := hun.2.2.1 sqB1 hwm sqC3 (by decide) hec3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
        · have hnc3 : isKnOcc s sqC3 = false := by cases h : isKnOcc s sqC3 with | false => rfl | true => have hz := hallZone sqC3 h; cases hz
          have hec3 : isEmpty s sqC3 = true := (isEmpty_eq_true_iff s sqC3).mpr ⟨frameOcc_chkSq_false s.fr sqC3 (Or.inl rfl), hnc3⟩
          have hbk := hun.2.2.1 sqA2 hwm sqC3 (by decide) hec3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
        · have hoccH1 := hf.1.2.2.2.1 sqH1 (Sq.mem_all sqH1) hwm
          have huH : s.fr.wH.isUnsealed = true := by
            cases hwh : s.fr.wH with | sealW | sealB => rw [frameOcc, hwh] at hoccH1; simp [wingOcc] at hoccH1 | _ => rfl
          have hng3 : isKnOcc s sqG3 = false := by cases h : isKnOcc s sqG3 with | false => rfl | true => have hz := hallZone sqG3 h; cases hz
          have heg3 : isEmpty s sqG3 = true := (isEmpty_eq_true_iff s sqG3).mpr ⟨frameOcc_g3_false_of_wH_unsealed s.fr huH, hng3⟩
          have hbk := hun.2.2.1 sqH1 hwm sqG3 (by decide) heg3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
        · have hnf3 : isKnOcc s sqF3 = false := by cases h : isKnOcc s sqF3 with | false => rfl | true => have hz := hallZone sqF3 h; cases hz
          have hef3 : isEmpty s sqF3 = true := (isEmpty_eq_true_iff s sqF3).mpr ⟨frameOcc_chkSq_false s.fr sqF3 (Or.inr (Or.inr (Or.inr (Or.inl rfl)))), hnf3⟩
          have hbk := hun.2.2.1 sqG1 hwm sqF3 (by decide) hef3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
        · have hnf3 : isKnOcc s sqF3 = false := by cases h : isKnOcc s sqF3 with | false => rfl | true => have hz := hallZone sqF3 h; cases hz
          have hef3 : isEmpty s sqF3 = true := (isEmpty_eq_true_iff s sqF3).mpr ⟨frameOcc_chkSq_false s.fr sqF3 (Or.inr (Or.inr (Or.inr (Or.inl rfl)))), hnf3⟩
          have hbk := hun.2.2.1 sqH2 hwm sqF3 (by decide) hef3
          unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
    -- From `wK = .zero`, `fW = 0, fB = 2, cW + cB = 1` -> `cW = 0, cB = 1, tW = 1, tB = 0`!
    have hfW0 : s.fr.fW = 0 := by rw [← hf.1.2.1, hwK0]; rfl
    have hfB2 : s.fr.fB = 2 := by rw [hfW0, Nat.zero_add] at hknEq; exact hknEq.symm.trans hkn2
    have hseals := C0Frame.seals_eq_tW_add_tB s.fr
    rw [hcSum] at hseals
    have hvalid : s.fr.tW + s.fr.cB ≤ 2 ∧ s.fr.tB + s.fr.cW ≤ 2 := of_decide_true hf.1.1
    have hEqB : s.fr.fB + s.fr.tB + s.fr.cW = 2 := by
      unfold C0Frame.fB
      rw [Nat.sub_add_cancel (Nat.le_sub_of_add_le hvalid.2),
          Nat.sub_add_cancel (Nat.le_trans (Nat.le_add_left _ _) hvalid.2)]
    rw [hfB2] at hEqB
    have htBcW0 : s.fr.tB + s.fr.cW = 0 := by
      rw [Nat.add_assoc] at hEqB
      exact Nat.add_left_cancel (hEqB.trans (Nat.add_zero 2).symm)
    have htB0 : s.fr.tB = 0 := by
      cases h : s.fr.tB with | zero => rfl | succ _ => rw [h, Nat.succ_add] at htBcW0; cases htBcW0
    have hcW0 : s.fr.cW = 0 := by rw [htB0, Nat.zero_add] at htBcW0; exact htBcW0
    have hcB1 : s.fr.cB = 1 := by rw [hcW0, Nat.zero_add] at hcSum; exact hcSum
    have htW1 : s.fr.tW = 1 := by rw [htB0, Nat.add_zero] at hseals; exact hseals.symm
    exact Or.inl ⟨hcW0, hcB1, htW1, htB0, hwK0, hqkW, hallZone⟩
  | zero =>
    -- **0-seal (`cW = cB = 0`, `fW = 2`, `fB = 2`, `(knList s).length = 4`):**
    have hcW0 : s.fr.cW = 0 := by
      cases h : s.fr.cW with | zero => rfl | succ _ => rw [h, Nat.succ_add] at hcSum; cases hcSum
    have hcB0 : s.fr.cB = 0 := by rw [hcW0, Nat.zero_add] at hcSum; exact hcSum
    have hseals := C0Frame.seals_eq_tW_add_tB s.fr
    rw [hcSum] at hseals
    have htW0 : s.fr.tW = 0 := by
      cases h : s.fr.tW with | zero => rfl | succ _ => rw [h, Nat.succ_add] at hseals; cases hseals
    have htB0 : s.fr.tB = 0 := by rw [htW0, Nat.zero_add] at hseals; exact hseals.symm
    have hfW2 : s.fr.fW = 2 := by unfold C0Frame.fW; rw [hcB0, htW0]
    have hfB2 : s.fr.fB = 2 := by unfold C0Frame.fB; rw [hcW0, htB0]
    have huA0 : s.fr.wA.isUnsealed = true := by
      unfold C0Frame.cW at hcW0; cases h : s.fr.wA <;> rw [h] at hcW0 <;>
        first | rfl | (cases h2 : s.fr.wH <;> rw [h2] at hcW0 <;> cases hcW0)
    have huH0 : s.fr.wH.isUnsealed = true := by
      unfold C0Frame.cW at hcW0; cases h : s.fr.wH <;> rw [h] at hcW0 <;>
        first | rfl | (cases h2 : s.fr.wA <;> rw [h2] at hcW0 <;> cases hcW0)
    have hR78Disj : ∀ z : Sq, isR78Sq z = true → isRank12WingSq z = false := by decide
    have hkn4 : (knList s).length = 4 := by rw [hknEq, hfW2, hfB2]
    have hwc2 : s.wK.card = 2 := hf.1.2.1.trans hfW2
    have hbc2 : s.bK.card = 2 := hf.1.2.2.1.trans hfB2
    have hreqZone : ∀ q, q ∈ req → isRank12WingSq q = true := fun q hq => by
      rcases hreq.2.2.2 q hq with rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
    -- Step A: Every White knight lies in `Rank12Wing ∪ R78`!
    have hwInZone : ∀ w, s.wK.mem w = true → isRank12WingSq w = true ∨ isR78Sq w = true := by
      intro w hwm
      cases h1 : isRank12WingSq w with
      | true => exact Or.inl rfl
      | false =>
        cases h2 : isR78Sq w with
        | true => exact Or.inr rfl
        | false =>
          exfalso
          have h3 : isAlwaysFixedSq w = false := by
            have ho := hf.1.2.2.2.1 w (Sq.mem_all w) hwm
            unfold frameOcc at ho
            cases hfx : isAlwaysFixedSq w with | false => rfl | true => rw [hfx] at ho; cases ho
          have hge2 := safeMidNbrs_ge_two w h1 h2 h3
          let xs := (knightNbrs w).filter isSafeMid
          have hndX : xs.Nodup := List.Pairwise.filter _ (by
            have hall : ∀ x : Sq, (knightNbrs x).Nodup := by decide
            exact hall w)
          have hwnot : w ∉ req := fun hr => by rw [hreqZone w hr] at h1; cases h1
          have hndR : (w :: req).Nodup := nodup_cons_intro hwnot hreq.1
          have hdisj : ∀ q, q ∈ xs → q ∉ w :: req := by
            intro q hqx hmr
            have hsm : isSafeMid q = true := (List.mem_filter.mp hqx).2
            cases mem_cons_elim hmr with
            | inl hEq =>
              subst hEq
              have hne : ∀ x : Sq, x ∉ knightNbrs x := by decide
              exact hne q (List.mem_filter.mp hqx).1
            | inr hr =>
              have hz := hreqZone q hr
              have hdis : ∀ x : Sq, isSafeMid x = true → isRank12WingSq x = false := by decide
              rw [hdis q hsm] at hz; cases hz
          have hreq' : ∀ q, q ∈ w :: req → q ∈ knList s := by
            intro q hq; cases mem_cons_elim hq with
            | inl hEq => rw [hEq]; exact (mem_knList_iff s w).mpr (by unfold isKnOcc; rw [hwm]; rfl)
            | inr hr => exact hreq.2.2.1 q hr
          have hgt : (knList s).length < xs.length + (w :: req).length := by
            rw [hkn4, List.length_cons]
            exact Nat.lt_of_lt_of_le (by decide : 4 < 2 + (2 + 1))
              (Nat.add_le_add hge2 (Nat.succ_le_succ hreq.2.1))
          rcases exists_not_in_knList hndX hndR hdisj hreq' hgt with ⟨q, hqx, hnq⟩
          have hsm := (List.mem_filter.mp hqx).2
          have hp := isSafeMid_props s.fr hcW0 hcB0 q hsm
          have hemp : isEmpty s q = true := (isEmpty_eq_true_iff s q).mpr ⟨hp.1, hnq⟩
          have hbk := hun.2.2.1 w hwm q (List.mem_filter.mp hqx).1 hemp
          rw [hp.2] at hbk; cases hbk
    -- Step B: Neither `a2` nor `h2` can hold a White knight!
    have hnoA2 : s.wK.mem sqA2 = false := by
      cases hw : s.wK.mem sqA2 with
      | false => rfl
      | true =>
        exfalso
        have ho := hf.1.2.2.2.1 sqA2 (Sq.mem_all sqA2) hw
        have hlenA : (wAReq s.fr.wA).length = 2 := by
          cases hwa : s.fr.wA with
          | pushCorner | pushAdj => rfl
          | homeCorner | homeAdj | pushHome => rw [frameOcc, hwa] at ho; simp [wingOcc] at ho
          | sealW | sealB => rw [hwa] at huA0; cases huA0
        have hreq3 : 3 ≤ req.length := by
          change 3 ≤ (wAReq s.fr.wA ++ wHReq s.fr.wH).length
          rw [List.length_append, hlenA]
          cases s.fr.wH <;> decide
        have hdisj : ∀ q, q ∈ ([Sq.b4, Sq.c3] : List Sq) → q ∉ req := by
          intro q hq hr; have hz := hreqZone q hr
          cases mem_cons_elim hq with
          | inl h => rw [h] at hz; cases hz
          | inr hq => cases mem_cons_elim hq with | inl h => rw [h] at hz; cases hz | inr hq => cases hq
        have hgt : (knList s).length < ([Sq.b4, Sq.c3] : List Sq).length + req.length := by
          rw [hkn4]; exact Nat.lt_of_lt_of_le (by decide : 4 < 2 + 3) (Nat.add_le_add_left hreq3 2)
        rcases exists_not_in_knList (by decide : ([Sq.b4, Sq.c3] : List Sq).Nodup) hreq.1 hdisj hreq.2.2.1 hgt with ⟨q, hqx, hnq⟩
        rcases mem_cons_elim hqx with rfl | hqx
        · have hp := isSafeMid_props s.fr hcW0 hcB0 Sq.b4 rfl
          have hbk := hun.2.2.1 sqA2 hw Sq.b4 (by decide) ((isEmpty_eq_true_iff s Sq.b4).mpr ⟨hp.1, hnq⟩)
          rw [hp.2] at hbk; cases hbk
        · rcases mem_cons_elim hqx with rfl | hqx
          · have hp := isSafeMid_props s.fr hcW0 hcB0 Sq.c3 rfl
            have hbk := hun.2.2.1 sqA2 hw Sq.c3 (by decide) ((isEmpty_eq_true_iff s Sq.c3).mpr ⟨hp.1, hnq⟩)
            rw [hp.2] at hbk; cases hbk
          · cases hqx
    have hnoH2 : s.wK.mem sqH2 = false := by
      cases hw : s.wK.mem sqH2 with
      | false => rfl
      | true =>
        exfalso
        have ho := hf.1.2.2.2.1 sqH2 (Sq.mem_all sqH2) hw
        have hlenH : (wHReq s.fr.wH).length = 2 := by
          cases hwh : s.fr.wH with
          | pushCorner | pushAdj => rfl
          | homeCorner | homeAdj | pushHome => rw [frameOcc, hwh] at ho; simp [wingOcc] at ho
          | sealW | sealB => rw [hwh] at huH0; cases huH0
        have hreq3 : 3 ≤ req.length := by
          change 3 ≤ (wAReq s.fr.wA ++ wHReq s.fr.wH).length
          rw [List.length_append, hlenH]
          cases s.fr.wA <;> decide
        have hdisj : ∀ q, q ∈ ([Sq.g4, Sq.f3] : List Sq) → q ∉ req := by
          intro q hq hr; have hz := hreqZone q hr
          cases mem_cons_elim hq with
          | inl h => rw [h] at hz; cases hz
          | inr hq => cases mem_cons_elim hq with | inl h => rw [h] at hz; cases hz | inr hq => cases hq
        have hgt : (knList s).length < ([Sq.g4, Sq.f3] : List Sq).length + req.length := by
          rw [hkn4]; exact Nat.lt_of_lt_of_le (by decide : 4 < 2 + 3) (Nat.add_le_add_left hreq3 2)
        rcases exists_not_in_knList (by decide : ([Sq.g4, Sq.f3] : List Sq).Nodup) hreq.1 hdisj hreq.2.2.1 hgt with ⟨q, hqx, hnq⟩
        rcases mem_cons_elim hqx with rfl | hqx
        · have hp := isSafeMid_props s.fr hcW0 hcB0 Sq.g4 rfl
          have hbk := hun.2.2.1 sqH2 hw Sq.g4 (by decide) ((isEmpty_eq_true_iff s Sq.g4).mpr ⟨hp.1, hnq⟩)
          rw [hp.2] at hbk; cases hbk
        · rcases mem_cons_elim hqx with rfl | hqx
          · have hp := isSafeMid_props s.fr hcW0 hcB0 Sq.f3 rfl
            have hbk := hun.2.2.1 sqH2 hw Sq.f3 (by decide) ((isEmpty_eq_true_iff s Sq.f3).mpr ⟨hp.1, hnq⟩)
            rw [hp.2] at hbk; cases hbk
          · cases hqx
    -- Helper: every `w ∈ {a1, b1, h1, g1}` forces its primary safeMid neighbor (`b3, c3, g3, f3`) to be occupied!
    have hEscOcc : ∀ (w esc : Sq),
        ((w = sqA1 ∧ esc = sqB3) ∨ (w = sqB1 ∧ esc = sqC3) ∨
         (w = sqH1 ∧ esc = sqG3) ∨ (w = sqG1 ∧ esc = sqF3)) →
        s.wK.mem w = true → esc ∈ knList s := by
      intro w esc hpair hwm
      apply (mem_knList_iff s esc).mpr
      cases hk : isKnOcc s esc with
      | true => rfl
      | false =>
        exfalso
        rcases hpair with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩
        · have hp := isSafeMid_props s.fr hcW0 hcB0 sqB3 rfl
          have hbk := hun.2.2.1 sqA1 hwm sqB3 (by decide) ((isEmpty_eq_true_iff s sqB3).mpr ⟨hp.1, hk⟩)
          rw [hp.2] at hbk; cases hbk
        · have hp := isSafeMid_props s.fr hcW0 hcB0 sqC3 rfl
          have hbk := hun.2.2.1 sqB1 hwm sqC3 (by decide) ((isEmpty_eq_true_iff s sqC3).mpr ⟨hp.1, hk⟩)
          rw [hp.2] at hbk; cases hbk
        · have hp := isSafeMid_props s.fr hcW0 hcB0 sqG3 rfl
          have hbk := hun.2.2.1 sqH1 hwm sqG3 (by decide) ((isEmpty_eq_true_iff s sqG3).mpr ⟨hp.1, hk⟩)
          rw [hp.2] at hbk; cases hbk
        · have hp := isSafeMid_props s.fr hcW0 hcB0 sqF3 rfl
          have hbk := hun.2.2.1 sqG1 hwm sqF3 (by decide) ((isEmpty_eq_true_iff s sqF3).mpr ⟨hp.1, hk⟩)
          rw [hp.2] at hbk; cases hbk
    -- Helper: `a1` and `b1` cannot BOTH be empty of frameOcc (one holds the rook!), same for `h1, g1`!
    have hNotA1B1 : ¬ (s.wK.mem sqA1 = true ∧ s.wK.mem sqB1 = true) := by
      rintro ⟨h1, h2⟩
      have ho1 := hf.1.2.2.2.1 sqA1 (Sq.mem_all sqA1) h1
      have ho2 := hf.1.2.2.2.1 sqB1 (Sq.mem_all sqB1) h2
      cases hwa : s.fr.wA with
      | homeCorner | pushCorner | sealW | sealB => rw [frameOcc, hwa] at ho1; simp [wingOcc] at ho1
      | homeAdj | pushAdj => rw [frameOcc, hwa] at ho2; simp [wingOcc] at ho2
      | pushHome =>
        -- On `pushHome`, `b1` is free of frameOcc, `a1 ∈ wAReq`! Wait: `b1` has BOTH `a3` (pawn!) and `c3` (`safeMid`),
        -- AND `a1` has `b3` (`safeMid`)! Wait: `b1 ∉ req = [a1, h_req]`! So `b1, b3, c3` are ALL ∉ req (3 distinct squares) + `req` (≥ 2) -> 5 > 4!!
        have hdisj : ∀ q, q ∈ ([sqB1, sqB3, sqC3] : List Sq) → q ∉ req := by
          intro q hq hr
          have hq3 : q = sqB1 ∨ q = sqB3 ∨ q = sqC3 := by
            cases mem_cons_elim hq with
            | inl h => exact Or.inl h
            | inr hq => cases mem_cons_elim hq with | inl h => exact Or.inr (Or.inl h) | inr hq => cases mem_cons_elim hq with | inl h => exact Or.inr (Or.inr h) | inr h => cases h
          rcases List.mem_append.mp hr with hA | hH
          · rw [hwa] at hA; unfold wAReq wingReqSqs at hA
            cases mem_cons_elim hA with
            | inl h => rcases hq3 with rfl | rfl | rfl <;> cases h
            | inr hA => cases hA
          · rcases (wHReq_mem_elim s.fr.wH q hH).2 with rfl | rfl | rfl <;>
              (rcases hq3 with h | h | h <;> cases h)
        have hsub3 : ∀ q, q ∈ ([sqB1, sqB3, sqC3] : List Sq) → q ∈ knList s := by
          intro q hq
          rcases mem_cons_elim hq with rfl | hq
          · exact (mem_knList_iff s sqB1).mpr (by unfold isKnOcc; rw [h2]; rfl)
          · rcases mem_cons_elim hq with rfl | hq
            · exact hEscOcc sqA1 sqB3 (Or.inl ⟨rfl, rfl⟩) h1
            · rcases mem_cons_elim hq with rfl | hq
              · exact hEscOcc sqB1 sqC3 (Or.inr (Or.inl ⟨rfl, rfl⟩)) h2
              · cases hq
        have hgt : (knList s).length < ([sqB1, sqB3, sqC3] : List Sq).length + req.length := by
          rw [hkn4]; exact Nat.lt_of_lt_of_le (by decide : 4 < 3 + 2) (Nat.add_le_add_left hreq.2.1 3)
        rcases exists_not_in_knList (by decide : ([sqB1, sqB3, sqC3] : List Sq).Nodup) hreq.1 hdisj hreq.2.2.1 hgt with ⟨q, hq, hnq⟩
        rw [(mem_knList_iff s q).mp (hsub3 q hq)] at hnq; cases hnq
    have hNotH1G1 : ¬ (s.wK.mem sqH1 = true ∧ s.wK.mem sqG1 = true) := by
      rintro ⟨h1, h2⟩
      have ho1 := hf.1.2.2.2.1 sqH1 (Sq.mem_all sqH1) h1
      have ho2 := hf.1.2.2.2.1 sqG1 (Sq.mem_all sqG1) h2
      cases hwh : s.fr.wH with
      | homeCorner | pushCorner | sealW | sealB => rw [frameOcc, hwh] at ho1; simp [wingOcc] at ho1
      | homeAdj | pushAdj => rw [frameOcc, hwh] at ho2; simp [wingOcc] at ho2
      | pushHome =>
        have hdisj : ∀ q, q ∈ ([sqG1, sqG3, sqF3] : List Sq) → q ∉ req := by
          intro q hq hr
          have hq3 : q = sqG1 ∨ q = sqG3 ∨ q = sqF3 := by
            cases mem_cons_elim hq with
            | inl h => exact Or.inl h
            | inr hq => cases mem_cons_elim hq with | inl h => exact Or.inr (Or.inl h) | inr hq => cases mem_cons_elim hq with | inl h => exact Or.inr (Or.inr h) | inr h => cases h
          rcases List.mem_append.mp hr with hA | hH
          · rcases (wAReq_mem_elim s.fr.wA q hA).2 with rfl | rfl | rfl <;>
              (rcases hq3 with h | h | h <;> cases h)
          · rw [hwh] at hH; unfold wHReq wingReqSqs at hH
            cases mem_cons_elim hH with
            | inl h => rcases hq3 with rfl | rfl | rfl <;> cases h
            | inr hH => cases hH
        have hsub3 : ∀ q, q ∈ ([sqG1, sqG3, sqF3] : List Sq) → q ∈ knList s := by
          intro q hq
          rcases mem_cons_elim hq with rfl | hq
          · exact (mem_knList_iff s sqG1).mpr (by unfold isKnOcc; rw [h2]; rfl)
          · rcases mem_cons_elim hq with rfl | hq
            · exact hEscOcc sqH1 sqG3 (Or.inr (Or.inr (Or.inl ⟨rfl, rfl⟩))) h1
            · rcases mem_cons_elim hq with rfl | hq
              · exact hEscOcc sqG1 sqF3 (Or.inr (Or.inr (Or.inr ⟨rfl, rfl⟩))) h2
              · cases hq
        have hgt : (knList s).length < ([sqG1, sqG3, sqF3] : List Sq).length + req.length := by
          rw [hkn4]; exact Nat.lt_of_lt_of_le (by decide : 4 < 3 + 2) (Nat.add_le_add_left hreq.2.1 3)
        rcases exists_not_in_knList (by decide : ([sqG1, sqG3, sqF3] : List Sq).Nodup) hreq.1 hdisj hreq.2.2.1 hgt with ⟨q, hq, hnq⟩
        rw [(mem_knList_iff s q).mp (hsub3 q hq)] at hnq; cases hnq
    -- Unpack the two distinct White knights `w₁ ≠ w₂`:
    cases hwK : s.wK with
    | zero => rw [hwK] at hwc2; cases hwc2
    | one _ => rw [hwK] at hwc2; cases hwc2
    | two w₁ w₂ hltw =>
      have hnew12 : w₁ ≠ w₂ := fun h => Nat.lt_irrefl _ (h ▸ hltw)
      have hw1m : s.wK.mem w₁ = true := by rw [hwK]; unfold KnightSet.mem; simp
      have hw2m : s.wK.mem w₂ = true := by rw [hwK]; unfold KnightSet.mem; simp
      have hmemW_iff : ∀ w, s.wK.mem w = true ↔ w = w₁ ∨ w = w₂ := by
        intro w; rw [hwK]
        constructor
        · intro hm; have h' : (w == w₁ || w == w₂) = true := hm
          cases h1 : (w == w₁) with
          | true => exact Or.inl (eq_of_beq h1)
          | false => rw [h1] at h'; exact Or.inr (eq_of_beq h')
        · rintro (rfl | rfl) <;> (unfold KnightSet.mem; simp)
      have hwValid : ∀ w, s.wK.mem w = true → w = sqA1 ∨ w = sqB1 ∨ w = sqH1 ∨ w = sqG1 ∨ isR78Sq w = true := by
        intro w hwm
        rcases hwInZone w hwm with hr12 | hr78
        · have hdis : w = sqA1 ∨ w = sqB1 ∨ w = sqA2 ∨ w = sqH1 ∨ w = sqG1 ∨ w = sqH2 := by
            unfold isRank12WingSq at hr12
            cases h1 : (w == sqA1) with | true => exact Or.inl (eq_of_beq h1) | false =>
            cases h2 : (w == sqB1) with | true => exact Or.inr (Or.inl (eq_of_beq h2)) | false =>
            cases h3 : (w == sqA2) with | true => exact Or.inr (Or.inr (Or.inl (eq_of_beq h3))) | false =>
            cases h4 : (w == sqH1) with | true => exact Or.inr (Or.inr (Or.inr (Or.inl (eq_of_beq h4)))) | false =>
            cases h5 : (w == sqG1) with | true => exact Or.inr (Or.inr (Or.inr (Or.inr (Or.inl (eq_of_beq h5))))) | false =>
            rw [h1, h2, h3, h4, h5] at hr12; exact Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (eq_of_beq hr12)))))
          rcases hdis with rfl | rfl | rfl | rfl | rfl | rfl
          · exact Or.inl rfl
          · exact Or.inr (Or.inl rfl)
          · rw [hnoA2] at hwm; cases hwm
          · exact Or.inr (Or.inr (Or.inl rfl))
          · exact Or.inr (Or.inr (Or.inr (Or.inl rfl)))
          · rw [hnoH2] at hwm; cases hwm
        · exact Or.inr (Or.inr (Or.inr (Or.inr hr78)))
      -- Step C: Kill `w = b1` and `w = g1`!
      have hnoB1 : s.wK.mem sqB1 = false := by
        cases hwb : s.wK.mem sqB1 with
        | false => rfl
        | true =>
          exfalso
          have hc3k : sqC3 ∈ knList s := hEscOcc sqB1 sqC3 (Or.inr (Or.inl ⟨rfl, rfl⟩)) hwb
          have hother : ∃ u, s.wK.mem u = true ∧ u ≠ sqB1 := by
            rcases (hmemW_iff sqB1).mp hwb with rfl | rfl
            · exact ⟨w₂, hw2m, hnew12.symm⟩
            · exact ⟨w₁, hw1m, hnew12⟩
          rcases hother with ⟨u, hum, hneb1⟩
          -- `u` must be `h1`, `g1`, or in `R78` (`a1` ruled out by `hNotA1B1`)!
          have huCase : u = sqH1 ∨ u = sqG1 ∨ isR78Sq u = true := by
            rcases hwValid u hum with rfl | rfl | rfl | rfl | hr78
            · exact absurd ⟨hum, hwb⟩ hNotA1B1
            · exact absurd rfl hneb1
            · exact Or.inl rfl
            · exact Or.inr (Or.inl rfl)
            · exact Or.inr (Or.inr hr78)
          have hwaCase : s.fr.wA = .homeCorner ∨ s.fr.wA = .pushCorner ∨ s.fr.wA = .pushHome := by
            have ho := hf.1.2.2.2.1 sqB1 (Sq.mem_all sqB1) hwb
            cases hwa : s.fr.wA with
            | homeCorner => exact Or.inl rfl
            | pushCorner => exact Or.inr (Or.inl rfl)
            | pushHome => exact Or.inr (Or.inr rfl)
            | homeAdj | pushAdj | sealW | sealB => rw [frameOcc, hwa] at ho; simp [wingOcc] at ho
          -- Every `u` gives a distinct knight `x ∉ c3 :: req` (either `u` if `R78`, or `esc(u) ∈ {g3, f3}` if `h1/g1`)!
          have hExtra : ∃ x, x ∈ knList s ∧ x ≠ sqC3 ∧ x ≠ sqA3 ∧ x ≠ sqB1 ∧ x ∉ req := by
            rcases huCase with rfl | rfl | hr78
            · refine ⟨sqG3, hEscOcc sqH1 sqG3 (Or.inr (Or.inr (Or.inl ⟨rfl, rfl⟩))) hum, by decide, by decide, by decide, fun hr => ?_⟩
              have hz := hreqZone sqG3 hr; cases hz
            · refine ⟨sqF3, hEscOcc sqG1 sqF3 (Or.inr (Or.inr (Or.inr ⟨rfl, rfl⟩))) hum, by decide, by decide, by decide, fun hr => ?_⟩
              have hz := hreqZone sqF3 hr; cases hz
            · refine ⟨u, (mem_knList_iff s u).mpr (by unfold isKnOcc; rw [hum]; rfl),
                      (fun h => by subst h; cases hr78), (fun h => by subst h; cases hr78),
                      (fun h => by subst h; cases hr78),
                      (fun hr => by have hz := hreqZone u hr; rw [hR78Disj u hr78] at hz; cases hz)⟩
          rcases hExtra with ⟨x, hxk, hxnc3, hxna3, hxb1, hxnreq⟩
          have hc3nreq : sqC3 ∉ req := fun hr => by have hz := hreqZone sqC3 hr; cases hz
          rcases hwaCase with hwa | hwa | hwa
          · -- `wA = homeCorner`: `a3` is also empty of frameOcc -> `a3` MUST be in `knList s` (`b1 → a3`)!
            have ha3k : sqA3 ∈ knList s := by
              apply (mem_knList_iff s sqA3).mpr
              cases hk : isKnOcc s sqA3 with
              | true => rfl
              | false =>
                exfalso
                have he := (isEmpty_eq_true_iff s sqA3).mpr ⟨frameOcc_a3_false_of_homeCorner s.fr hwa, hk⟩
                have hbk := hun.2.2.1 sqB1 hwb sqA3 (by decide) he
                unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
            have ha3nreq : sqA3 ∉ req := fun hr => by have hz := hreqZone sqA3 hr; cases hz
            have hnd5 : (sqA3 :: sqC3 :: x :: req).Nodup :=
              nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => cases h | inr h => cases mem_cons_elim h with | inl h => exact hxna3 h.symm | inr h => exact ha3nreq h)
                (nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => exact hxnc3 h.symm | inr h => exact hc3nreq h)
                  (nodup_cons_intro hxnreq hreq.1))
            have hsub5 : ∀ q, q ∈ sqA3 :: sqC3 :: x :: req → q ∈ knList s := by
              intro q hq
              cases mem_cons_elim hq with
              | inl h => rw [h]; exact ha3k
              | inr hq => cases mem_cons_elim hq with
                | inl h => rw [h]; exact hc3k
                | inr hq => cases mem_cons_elim hq with
                  | inl h => rw [h]; exact hxk
                  | inr hq => exact hreq.2.2.1 q hq
            have hle := pigeonhole_list hnd5 hsub5
            rw [List.length_cons, List.length_cons, List.length_cons, hkn4] at hle
            exact Nat.not_lt_of_ge (Nat.le_trans (Nat.succ_le_succ (Nat.succ_le_succ (Nat.succ_le_succ hreq.2.1))) hle) (by decide)
          · -- `wA = pushCorner`: `req` has length ≥ 3, plus `c3, x` -> 5 > 4!
            have hreq3 : 3 ≤ req.length := by
              change 3 ≤ (wAReq s.fr.wA ++ wHReq s.fr.wH).length
              rw [List.length_append, hwa]; cases s.fr.wH <;> decide
            have hnd5 : (sqC3 :: x :: req).Nodup :=
              nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => exact hxnc3 h.symm | inr h => exact hc3nreq h)
                (nodup_cons_intro hxnreq hreq.1)
            have hsub5 : ∀ q, q ∈ sqC3 :: x :: req → q ∈ knList s := by
              intro q hq
              cases mem_cons_elim hq with
              | inl h => rw [h]; exact hc3k
              | inr hq => cases mem_cons_elim hq with
                | inl h => rw [h]; exact hxk
                | inr hq => exact hreq.2.2.1 q hq
            have hle := pigeonhole_list hnd5 hsub5
            rw [List.length_cons, List.length_cons, hkn4] at hle
            exact Nat.not_lt_of_ge (Nat.le_trans (Nat.succ_le_succ (Nat.succ_le_succ hreq3)) hle) (by decide)
          · -- `wA = pushHome`: `b1 ∉ req`, so `b1 :: c3 :: x :: req` has length ≥ 5 > 4!
            have hb1nreq : sqB1 ∉ req := by
              intro hr; rcases List.mem_append.mp hr with hA | hH
              · rw [hwa] at hA; unfold wAReq wingReqSqs at hA; cases mem_cons_elim hA with | inl h => cases h | inr hA => cases hA
              · rcases (wHReq_mem_elim s.fr.wH sqB1 hH).2 with h | h | h <;> cases h
            have hnd5 : (sqB1 :: sqC3 :: x :: req).Nodup :=
              nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => cases h | inr h => cases mem_cons_elim h with | inl h => exact hxb1 h.symm | inr h => exact hb1nreq h)
                (nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => exact hxnc3 h.symm | inr h => exact hc3nreq h)
                  (nodup_cons_intro hxnreq hreq.1))
            have hsub5 : ∀ q, q ∈ sqB1 :: sqC3 :: x :: req → q ∈ knList s := by
              intro q hq
              cases mem_cons_elim hq with
              | inl h => rw [h]; exact (mem_knList_iff s sqB1).mpr (by unfold isKnOcc; rw [hwb]; rfl)
              | inr hq => cases mem_cons_elim hq with
                | inl h => rw [h]; exact hc3k
                | inr hq => cases mem_cons_elim hq with
                  | inl h => rw [h]; exact hxk
                  | inr hq => exact hreq.2.2.1 q hq
            have hle := pigeonhole_list hnd5 hsub5
            rw [List.length_cons, List.length_cons, List.length_cons, hkn4] at hle
            exact Nat.not_lt_of_ge (Nat.le_trans (Nat.succ_le_succ (Nat.succ_le_succ (Nat.succ_le_succ hreq.2.1))) hle) (by decide)
      have hnoG1 : s.wK.mem sqG1 = false := by
        cases hwg : s.wK.mem sqG1 with
        | false => rfl
        | true =>
          exfalso
          have hf3k : sqF3 ∈ knList s := hEscOcc sqG1 sqF3 (Or.inr (Or.inr (Or.inr ⟨rfl, rfl⟩))) hwg
          have hother : ∃ u, s.wK.mem u = true ∧ u ≠ sqG1 := by
            rcases (hmemW_iff sqG1).mp hwg with rfl | rfl
            · exact ⟨w₂, hw2m, hnew12.symm⟩
            · exact ⟨w₁, hw1m, hnew12⟩
          rcases hother with ⟨u, hum, hneg1⟩
          have huCase : u = sqA1 ∨ isR78Sq u = true := by
            rcases hwValid u hum with rfl | rfl | rfl | rfl | hr78
            · exact Or.inl rfl
            · rw [hnoB1] at hum; cases hum
            · exact absurd ⟨hum, hwg⟩ hNotH1G1
            · exact absurd rfl hneg1
            · exact Or.inr hr78
          have hwhCase : s.fr.wH = .homeCorner ∨ s.fr.wH = .pushCorner ∨ s.fr.wH = .pushHome := by
            have ho := hf.1.2.2.2.1 sqG1 (Sq.mem_all sqG1) hwg
            cases hwh : s.fr.wH with
            | homeCorner => exact Or.inl rfl
            | pushCorner => exact Or.inr (Or.inl rfl)
            | pushHome => exact Or.inr (Or.inr rfl)
            | homeAdj | pushAdj | sealW | sealB => rw [frameOcc, hwh] at ho; simp [wingOcc] at ho
          have hExtra : ∃ x, x ∈ knList s ∧ x ≠ sqF3 ∧ x ≠ sqH3 ∧ x ≠ sqG1 ∧ x ∉ req := by
            rcases huCase with rfl | hr78
            · refine ⟨sqB3, hEscOcc sqA1 sqB3 (Or.inl ⟨rfl, rfl⟩) hum, by decide, by decide, by decide, fun hr => ?_⟩
              have hz := hreqZone sqB3 hr; cases hz
            · refine ⟨u, (mem_knList_iff s u).mpr (by unfold isKnOcc; rw [hum]; rfl),
                      (fun h => by subst h; cases hr78), (fun h => by subst h; cases hr78),
                      (fun h => by subst h; cases hr78),
                      (fun hr => by have hz := hreqZone u hr; rw [hR78Disj u hr78] at hz; cases hz)⟩
          rcases hExtra with ⟨x, hxk, hxnf3, hxnh3, hxng1, hxnreq⟩
          have hf3nreq : sqF3 ∉ req := fun hr => by have hz := hreqZone sqF3 hr; cases hz
          rcases hwhCase with hwh | hwh | hwh
          · have hh3k : sqH3 ∈ knList s := by
              apply (mem_knList_iff s sqH3).mpr
              cases hk : isKnOcc s sqH3 with
              | true => rfl
              | false =>
                exfalso
                have he := (isEmpty_eq_true_iff s sqH3).mpr ⟨frameOcc_h3_false_of_homeCorner s.fr hwh, hk⟩
                have hbk := hun.2.2.1 sqG1 hwg sqH3 (by decide) he
                unfold isBkChk bkCheckSqs at hbk; cases hqb : s.fr.qkB <;> rw [hqb] at hbk <;> cases hbk
            have hh3nreq : sqH3 ∉ req := fun hr => by have hz := hreqZone sqH3 hr; cases hz
            have hnd5 : (sqH3 :: sqF3 :: x :: req).Nodup :=
              nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => cases h | inr h => cases mem_cons_elim h with | inl h => exact hxnh3 h.symm | inr h => exact hh3nreq h)
                (nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => exact hxnf3 h.symm | inr h => exact hf3nreq h)
                  (nodup_cons_intro hxnreq hreq.1))
            have hsub5 : ∀ q, q ∈ sqH3 :: sqF3 :: x :: req → q ∈ knList s := by
              intro q hq
              cases mem_cons_elim hq with
              | inl h => rw [h]; exact hh3k
              | inr hq => cases mem_cons_elim hq with
                | inl h => rw [h]; exact hf3k
                | inr hq => cases mem_cons_elim hq with
                  | inl h => rw [h]; exact hxk
                  | inr hq => exact hreq.2.2.1 q hq
            have hle := pigeonhole_list hnd5 hsub5
            rw [List.length_cons, List.length_cons, List.length_cons, hkn4] at hle
            exact Nat.not_lt_of_ge (Nat.le_trans (Nat.succ_le_succ (Nat.succ_le_succ (Nat.succ_le_succ hreq.2.1))) hle) (by decide)
          · have hreq3 : 3 ≤ req.length := by
              change 3 ≤ (wAReq s.fr.wA ++ wHReq s.fr.wH).length
              rw [List.length_append, hwh]; cases s.fr.wA <;> decide
            have hnd5 : (sqF3 :: x :: req).Nodup :=
              nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => exact hxnf3 h.symm | inr h => exact hf3nreq h)
                (nodup_cons_intro hxnreq hreq.1)
            have hsub5 : ∀ q, q ∈ sqF3 :: x :: req → q ∈ knList s := by
              intro q hq
              cases mem_cons_elim hq with
              | inl h => rw [h]; exact hf3k
              | inr hq => cases mem_cons_elim hq with
                | inl h => rw [h]; exact hxk
                | inr hq => exact hreq.2.2.1 q hq
            have hle := pigeonhole_list hnd5 hsub5
            rw [List.length_cons, List.length_cons, hkn4] at hle
            exact Nat.not_lt_of_ge (Nat.le_trans (Nat.succ_le_succ (Nat.succ_le_succ hreq3)) hle) (by decide)
          · have hg1nreq : sqG1 ∉ req := by
              intro hr; rcases List.mem_append.mp hr with hA | hH
              · rcases (wAReq_mem_elim s.fr.wA sqG1 hA).2 with h | h | h <;> cases h
              · rw [hwh] at hH; unfold wHReq wingReqSqs at hH; cases mem_cons_elim hH with | inl h => cases h | inr hH => cases hH
            have hnd5 : (sqG1 :: sqF3 :: x :: req).Nodup :=
              nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => cases h | inr h => cases mem_cons_elim h with | inl h => exact hxng1 h.symm | inr h => exact hg1nreq h)
                (nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => exact hxnf3 h.symm | inr h => exact hf3nreq h)
                  (nodup_cons_intro hxnreq hreq.1))
            have hsub5 : ∀ q, q ∈ sqG1 :: sqF3 :: x :: req → q ∈ knList s := by
              intro q hq
              cases mem_cons_elim hq with
              | inl h => rw [h]; exact (mem_knList_iff s sqG1).mpr (by unfold isKnOcc; rw [hwg]; rfl)
              | inr hq => cases mem_cons_elim hq with
                | inl h => rw [h]; exact hf3k
                | inr hq => cases mem_cons_elim hq with
                  | inl h => rw [h]; exact hxk
                  | inr hq => exact hreq.2.2.1 q hq
            have hle := pigeonhole_list hnd5 hsub5
            rw [List.length_cons, List.length_cons, List.length_cons, hkn4] at hle
            exact Nat.not_lt_of_ge (Nat.le_trans (Nat.succ_le_succ (Nat.succ_le_succ (Nat.succ_le_succ hreq.2.1))) hle) (by decide)
      -- Now EVERY White knight lies in `{a1, h1} ∪ R78`!
      have hwSmall : ∀ w, s.wK.mem w = true → w = sqA1 ∨ w = sqH1 ∨ isR78Sq w = true := by
        intro w hwm
        rcases hwValid w hwm with rfl | rfl | rfl | rfl | hr78
        · exact Or.inl rfl
        · rw [hnoB1] at hwm; cases hwm
        · exact Or.inr (Or.inl rfl)
        · rw [hnoG1] at hwm; cases hwm
        · exact Or.inr (Or.inr hr78)
      -- Helper: Given a 4-element nodup `kn4List ⊆ knList s`, EVERY square `q ∉ kn4List` has `isKnOcc s q = false`!
      have hExact4 : ∀ (L : List Sq), L.Nodup → L.length = 4 → (∀ q, q ∈ L → q ∈ knList s) →
          ∀ q, q ∉ L → isKnOcc s q = false := by
        intro L hndL hlenL hsubL q hqnot
        cases hk : isKnOcc s q with
        | false => rfl
        | true =>
          exfalso
          have hle := pigeonhole_list (nodup_cons_intro hqnot hndL) (fun x hx => by
            cases mem_cons_elim hx with
            | inl hEq => rw [hEq]; exact (mem_knList_iff s q).mpr hk
            | inr hl => exact hsubL x hl)
          rw [List.length_cons, hlenL, hkn4] at hle; exact absurd hle (by decide)
      -- Helper: If `q ∈ R78` is a White knight AND ranks 4–6 have ZERO knights, then:
      -- `qkB = qDeadKd → q = sqB8 ∧ (bA = pushCorner ∨ bA = pushHome)` AND
      -- `qkB ≠ qDeadKd → q = sqG8`!
      have hR78Pin : ∀ (w : Sq), s.wK.mem w = true → isR78Sq w = true →
          (∀ z, (z = Sq.b5 ∨ z = Sq.g5 ∨ z = sqB6 ∨ z = sqG6 ∨ z = sqC6 ∨ z = sqD6 ∨ z = sqE6 ∨ z = sqF6 ∨ z = sqA6) →
            isKnOcc s z = false) →
          (s.fr.qkB = .qDeadKd ∧ w = sqB8 ∧ (s.fr.bA = .pushCorner ∨ s.fr.bA = .pushHome)) ∨
          (s.fr.qkB ≠ .qDeadKd ∧ w = sqG8) := by
        intro w hwm hr78 hno46
        have hwCases : w = sqA7 ∨ w = sqH7 ∨ w = sqA8 ∨ w = sqB8 ∨ w = sqD8 ∨ w = sqE8 ∨ w = sqG8 ∨ w = sqH8 := by
          unfold isR78Sq at hr78
          cases h1 : (w == sqA7) with | true => exact Or.inl (eq_of_beq h1) | false =>
          cases h2 : (w == sqH7) with | true => exact Or.inr (Or.inl (eq_of_beq h2)) | false =>
          cases h3 : (w == sqA8) with | true => exact Or.inr (Or.inr (Or.inl (eq_of_beq h3))) | false =>
          cases h4 : (w == sqB8) with | true => exact Or.inr (Or.inr (Or.inr (Or.inl (eq_of_beq h4)))) | false =>
          cases h5 : (w == sqD8) with | true => exact Or.inr (Or.inr (Or.inr (Or.inr (Or.inl (eq_of_beq h5))))) | false =>
          cases h6 : (w == sqE8) with | true => exact Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inl (eq_of_beq h6)))))) | false =>
          cases h7 : (w == sqG8) with | true => exact Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inl (eq_of_beq h7))))))) | false =>
          rw [h1, h2, h3, h4, h5, h6, h7] at hr78; exact Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (eq_of_beq hr78)))))))
        rcases hwCases with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl
        · exfalso; have hp := isSafeMid_props s.fr hcW0 hcB0 Sq.b5 rfl
          have hbk := hun.2.2.1 sqA7 hwm Sq.b5 (by decide) ((isEmpty_eq_true_iff s Sq.b5).mpr ⟨hp.1, hno46 Sq.b5 (Or.inl rfl)⟩)
          rw [hp.2] at hbk; cases hbk
        · exfalso; have hp := isSafeMid_props s.fr hcW0 hcB0 Sq.g5 rfl
          have hbk := hun.2.2.1 sqH7 hwm Sq.g5 (by decide) ((isEmpty_eq_true_iff s Sq.g5).mpr ⟨hp.1, hno46 Sq.g5 (Or.inr (Or.inl rfl))⟩)
          rw [hp.2] at hbk; cases hbk
        · exfalso; have hp := isSafeMid_props s.fr hcW0 hcB0 sqB6 rfl
          have hbk := hun.2.2.1 sqA8 hwm sqB6 (by decide) ((isEmpty_eq_true_iff s sqB6).mpr ⟨hp.1, hno46 sqB6 (Or.inr (Or.inr (Or.inl rfl)))⟩)
          rw [hp.2] at hbk; cases hbk
        · -- `w = b8`: must have `qkB = qDeadKd` (else `c6` retracts!) and `bA ∈ {pushCorner, pushHome}`!
          cases hqb : s.fr.qkB with
          | qAlive | qDeadKe =>
            exfalso
            have he := (isEmpty_eq_true_iff s sqC6).mpr
              ⟨frameOcc_chkSq_false s.fr sqC6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inl rfl))))), hno46 sqC6 (by simp)⟩
            have hbk := hun.2.2.1 sqB8 hwm sqC6 (by decide) he
            unfold isBkChk bkCheckSqs at hbk; rw [hqb] at hbk; cases hbk
          | qDeadKd =>
            have hba : s.fr.bA = .pushCorner ∨ s.fr.bA = .pushHome := by
              have ho := hf.1.2.2.2.1 sqB8 (Sq.mem_all sqB8) hwm
              cases hba' : s.fr.bA with
              | pushCorner => exact Or.inl rfl
              | pushHome => exact Or.inr rfl
              | homeAdj | pushAdj | sealW | sealB => rw [frameOcc, hba'] at ho; simp [wingOcc] at ho
              | homeCorner =>
                exfalso
                have he := (isEmpty_eq_true_iff s sqA6).mpr ⟨frameOcc_a6_false_of_home s.fr (Or.inl hba'), hno46 sqA6 (by simp)⟩
                have hbk := hun.2.2.1 sqB8 hwm sqA6 (by decide) he
                unfold isBkChk bkCheckSqs at hbk; rw [hqb] at hbk; cases hbk
            exact Or.inl ⟨rfl, rfl, hba⟩
        · exfalso
          have ho := hf.1.2.2.2.1 sqD8 (Sq.mem_all sqD8) hwm
          cases hqb : s.fr.qkB with
          | qAlive | qDeadKd => rw [frameOcc, hqb] at ho; simp [qkOcc] at ho
          | qDeadKe =>
            have he := (isEmpty_eq_true_iff s sqC6).mpr
              ⟨frameOcc_chkSq_false s.fr sqC6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inl rfl))))), hno46 sqC6 (by simp)⟩
            have hbk := hun.2.2.1 sqD8 hwm sqC6 (by decide) he
            unfold isBkChk bkCheckSqs at hbk; rw [hqb] at hbk; cases hbk
        · exfalso
          have ho := hf.1.2.2.2.1 sqE8 (Sq.mem_all sqE8) hwm
          cases hqb : s.fr.qkB with
          | qAlive | qDeadKe => rw [frameOcc, hqb] at ho; simp [qkOcc] at ho
          | qDeadKd =>
            have he := (isEmpty_eq_true_iff s sqD6).mpr
              ⟨frameOcc_chkSq_false s.fr sqD6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inl rfl)))))), hno46 sqD6 (by simp)⟩
            have hbk := hun.2.2.1 sqE8 hwm sqD6 (by decide) he
            unfold isBkChk bkCheckSqs at hbk; rw [hqb] at hbk; cases hbk
        · -- `w = g8`: must have `qkB ≠ qDeadKd` (else `f6` retracts!)
          cases hqb : s.fr.qkB with
          | qDeadKd =>
            exfalso
            have he := (isEmpty_eq_true_iff s sqF6).mpr
              ⟨frameOcc_chkSq_false s.fr sqF6 (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (Or.inr rfl))))))), hno46 sqF6 (by simp)⟩
            have hbk := hun.2.2.1 sqG8 hwm sqF6 (by decide) he
            unfold isBkChk bkCheckSqs at hbk; rw [hqb] at hbk; cases hbk
          | qAlive | qDeadKe => exact Or.inr ⟨by decide, rfl⟩
        · exfalso; have hp := isSafeMid_props s.fr hcW0 hcB0 sqG6 rfl
          have hbk := hun.2.2.1 sqH8 hwm sqG6 (by decide) ((isEmpty_eq_true_iff s sqG6).mpr ⟨hp.1, hno46 sqG6 (by simp)⟩)
          rw [hp.2] at hbk; cases hbk
      -- Helper: if `d1, e1, c3, d3` have zero knights, then `qkW = .qAlive`!
      have hqkWOfNo13 : isKnOcc s sqD1 = false → isKnOcc s sqE1 = false →
          isKnOcc s sqC3 = false → isKnOcc s sqD3 = false → s.fr.qkW = .qAlive := by
        intro hd1 he1 hc3 hd3
        cases hq : s.fr.qkW with
        | qAlive => rfl
        | qDeadKe =>
          exfalso
          have hb := (hun.2.2.2.1 hq ((isEmpty_eq_true_iff s sqD1).mpr ⟨frameOcc_d1_false_of_qDeadKe s.fr hq, hd1⟩)).1
          unfold isKnOcc at hc3; rw [hb, Bool.or_true] at hc3; cases hc3
        | qDeadKd =>
          exfalso
          have hb := (hun.2.2.2.2.1 hq ((isEmpty_eq_true_iff s sqE1).mpr ⟨frameOcc_e1_false_of_qDeadKd s.fr hq, he1⟩)).1
          unfold isKnOcc at hd3; rw [hb, Bool.or_true] at hd3; cases hd3
      -- Helper: on an unsealed frame, `wA` with `a1` occupied by a knight and `|wAReq| = 1` forces `homeAdj ∨ pushHome`!
      have hwAPin : s.wK.mem sqA1 = true → (wAReq s.fr.wA).length = 1 →
          s.fr.wA = .homeAdj ∨ s.fr.wA = .pushHome := by
        intro hma1 hlen1
        have ho := hf.1.2.2.2.1 sqA1 (Sq.mem_all sqA1) hma1
        cases hwa : s.fr.wA with
        | homeAdj => exact Or.inl rfl
        | pushHome => exact Or.inr rfl
        | pushAdj => rw [hwa] at hlen1; cases hlen1
        | homeCorner | pushCorner | sealW | sealB => rw [frameOcc, hwa] at ho; simp [wingOcc] at ho
      have hwHPin : s.wK.mem sqH1 = true → (wHReq s.fr.wH).length = 1 →
          s.fr.wH = .homeAdj ∨ s.fr.wH = .pushHome := by
        intro hmh1 hlen1
        have ho := hf.1.2.2.2.1 sqH1 (Sq.mem_all sqH1) hmh1
        cases hwh : s.fr.wH with
        | homeAdj => exact Or.inl rfl
        | pushHome => exact Or.inr rfl
        | pushAdj => rw [hwh] at hlen1; cases hlen1
        | homeCorner | pushCorner | sealW | sealB => rw [frameOcc, hwh] at ho; simp [wingOcc] at ho
      -- Now split on `(w₁, w₂)` in `{a1, h1} ∪ R78`:
      have hTwoR78 : ∀ (r₁ r₂ : Sq), r₁ ≠ r₂ → s.wK.mem r₁ = true → s.wK.mem r₂ = true →
          isR78Sq r₁ = true → isR78Sq r₂ = true → False := by
        intro r₁ r₂ hne12 hm1 hm2 hr1 hr2
        have hr1nr : r₁ ∉ req := fun h => by have hz := hreqZone r₁ h; rw [hR78Disj r₁ hr1] at hz; cases hz
        have hr2nr : r₂ ∉ req := fun h => by have hz := hreqZone r₂ h; rw [hR78Disj r₂ hr2] at hz; cases hz
        have hnd4 : (r₁ :: r₂ :: req).Nodup :=
          nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => exact hne12 h | inr h => exact hr1nr h)
            (nodup_cons_intro hr2nr hreq.1)
        have hsub4 : ∀ q, q ∈ r₁ :: r₂ :: req → q ∈ knList s := by
          intro q hq
          cases mem_cons_elim hq with
          | inl h => rw [h]; exact (mem_knList_iff s r₁).mpr (by unfold isKnOcc; rw [hm1]; rfl)
          | inr hq => cases mem_cons_elim hq with
            | inl h => rw [h]; exact (mem_knList_iff s r₂).mpr (by unfold isKnOcc; rw [hm2]; rfl)
            | inr hq => exact hreq.2.2.1 q hq
        have hlen4 : (r₁ :: r₂ :: req).length = 4 := by
          have hle := pigeonhole_list hnd4 hsub4
          rw [hkn4] at hle
          have hge : 4 ≤ (r₁ :: r₂ :: req).length := by
            rw [List.length_cons, List.length_cons]; exact Nat.succ_le_succ (Nat.succ_le_succ hreq.2.1)
          exact Nat.le_antisymm hle hge
        have hno46 : ∀ z, (z = Sq.b5 ∨ z = Sq.g5 ∨ z = sqB6 ∨ z = sqG6 ∨ z = sqC6 ∨ z = sqD6 ∨ z = sqE6 ∨ z = sqF6 ∨ z = sqA6) →
            isKnOcc s z = false := by
          intro z hz
          apply hExact4 (r₁ :: r₂ :: req) hnd4 hlen4 hsub4 z
          intro hm
          have hnr78 : isR78Sq z = false := by rcases hz with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
          have hnr12 : isRank12WingSq z = false := by rcases hz with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
          cases mem_cons_elim hm with
          | inl h => rw [h, hr1] at hnr78; cases hnr78
          | inr hm => cases mem_cons_elim hm with
            | inl h => rw [h, hr2] at hnr78; cases hnr78
            | inr hm => rw [hreqZone z hm] at hnr12; cases hnr12
        rcases hR78Pin r₁ hm1 hr1 hno46 with ⟨hqd, rfl, _⟩ | ⟨hqnd, rfl⟩
        · rcases hR78Pin r₂ hm2 hr2 hno46 with ⟨_, rfl, _⟩ | ⟨hqnd, _⟩
          · exact hne12 rfl
          · exact hqnd hqd
        · rcases hR78Pin r₂ hm2 hr2 hno46 with ⟨hqd, _, _⟩ | ⟨_, rfl⟩
          · exact hqnd hqd
          · exact hne12 rfl
      -- Helper for Family 3 (`w_lo ∈ {a1, h1}` and `w_hi ∈ R78`):
      have hOneLoOneHi : ∀ (wlo whi : Sq), (wlo = sqA1 ∨ wlo = sqH1) → isR78Sq whi = true →
          s.wK.mem wlo = true → s.wK.mem whi = true →
          (∀ w, s.wK.mem w = true → w = wlo ∨ w = whi) →
          (s.fr.cW = 0 ∧ s.fr.cB = 0 ∧ s.fr.qkW = .qAlive ∧ s.fr.qkB ≠ .qDeadKd ∧
            isKnOcc s sqD8 = false ∧ (∀ w, s.wK.mem w = true → w = sqA1 ∨ w = sqH1 ∨ w = sqG8)) ∨
          (s.fr.cW = 0 ∧ s.fr.cB = 0 ∧ s.fr.qkW = .qAlive ∧ s.fr.qkB = .qDeadKd ∧
            s.wK.mem sqB8 = true ∧ (s.fr.bA = .pushCorner ∨ s.fr.bA = .pushHome) ∧
            isKnOcc s sqA8 = false ∧ isKnOcc s sqA7 = false ∧
            ((s.wK.mem sqA1 = true ∧ (s.fr.wA = .homeAdj ∨ s.fr.wA = .pushHome) ∧
              isKnOcc s sqB1 = false ∧ isKnOcc s sqA3 = false ∧
              ∀ w, s.wK.mem w = true → w = sqA1 ∨ w = sqB8) ∨
             (s.wK.mem sqA1 = false ∧ s.wK.mem sqH1 = true ∧ (s.fr.wH = .homeAdj ∨ s.fr.wH = .pushHome) ∧
              isKnOcc s sqG1 = false ∧ isKnOcc s sqH3 = false ∧
              ∀ w, s.wK.mem w = true → w = sqH1 ∨ w = sqB8))) := by
        intro wlo whi hwlo hwhi hmlo hmhi hallw
        let esc : Sq := if wlo = sqA1 then sqB3 else sqG3
        have hescK : esc ∈ knList s := by
          rcases hwlo with rfl | rfl
          · exact hEscOcc sqA1 sqB3 (Or.inl ⟨rfl, rfl⟩) hmlo
          · exact hEscOcc sqH1 sqG3 (Or.inr (Or.inr (Or.inl ⟨rfl, rfl⟩))) hmlo
        have hescProp : esc = sqB3 ∨ esc = sqG3 := by
          cases hwlo with
          | inl h => unfold esc; rw [h]; exact Or.inl rfl
          | inr h => unfold esc; rw [h]; exact Or.inr rfl
        have hwhi_nr : whi ∉ req := fun h => by have hz := hreqZone whi h; rw [hR78Disj whi hwhi] at hz; cases hz
        have hesc_nr : esc ∉ req := fun h => by have hz := hreqZone esc h; rcases hescProp with h1 | h1 <;> rw [h1] at hz <;> cases hz
        have hwhi_ne : whi ≠ esc := fun h => by subst h; rcases hescProp with h1 | h1 <;> rw [h1] at hwhi <;> cases hwhi
        have hnd4 : (whi :: esc :: req).Nodup :=
          nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => exact hwhi_ne h | inr h => exact hwhi_nr h)
            (nodup_cons_intro hesc_nr hreq.1)
        have hsub4 : ∀ q, q ∈ whi :: esc :: req → q ∈ knList s := by
          intro q hq
          cases mem_cons_elim hq with
          | inl h => rw [h]; exact (mem_knList_iff s whi).mpr (by unfold isKnOcc; rw [hmhi]; rfl)
          | inr hq => cases mem_cons_elim hq with
            | inl h => rw [h]; exact hescK
            | inr hq => exact hreq.2.2.1 q hq
        have hlen4 : (whi :: esc :: req).length = 4 := by
          have hle := pigeonhole_list hnd4 hsub4; rw [hkn4] at hle
          have hge : 4 ≤ (whi :: esc :: req).length := by rw [List.length_cons, List.length_cons]; exact Nat.succ_le_succ (Nat.succ_le_succ hreq.2.1)
          exact Nat.le_antisymm hle hge
        have hreq2 : req.length = 2 := Nat.succ.inj (Nat.succ.inj hlen4)
        have hlenAH : (wAReq s.fr.wA).length = 1 ∧ (wHReq s.fr.wH).length = 1 := by
          have hl : (wAReq s.fr.wA).length + (wHReq s.fr.wH).length = 2 := by
            rw [← List.length_append]; exact hreq2
          cases ha : s.fr.wA <;> cases hh : s.fr.wH <;> rw [ha, hh] at hl <;> first | exact ⟨rfl, rfl⟩ | cases hl
        have hnoOut : ∀ z, z ≠ whi → z ≠ sqB3 → z ≠ sqG3 → isRank12WingSq z = false → isKnOcc s z = false := by
          intro z hzw hzb hzg hzr
          apply hExact4 (whi :: esc :: req) hnd4 hlen4 hsub4 z
          intro hm
          cases mem_cons_elim hm with
          | inl h => exact hzw h
          | inr hm => cases mem_cons_elim hm with
            | inl h => cases hescProp with | inl h1 => exact hzb (h.trans h1) | inr h1 => exact hzg (h.trans h1)
            | inr hm => rw [hreqZone z hm] at hzr; cases hzr
        have hno46 : ∀ z, (z = Sq.b5 ∨ z = Sq.g5 ∨ z = sqB6 ∨ z = sqG6 ∨ z = sqC6 ∨ z = sqD6 ∨ z = sqE6 ∨ z = sqF6 ∨ z = sqA6) →
            isKnOcc s z = false := by
          intro z hz
          apply hnoOut z (fun h => by subst h; rcases hz with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> cases hwhi)
            (by rcases hz with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> decide)
            (by rcases hz with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> decide)
            (by rcases hz with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl <;> rfl)
        have hqkW : s.fr.qkW = .qAlive :=
          hqkWOfNo13
            (hnoOut sqD1 (fun h => by subst h; cases hwhi) (by decide) (by decide) rfl)
            (hnoOut sqE1 (fun h => by subst h; cases hwhi) (by decide) (by decide) rfl)
            (hnoOut sqC3 (fun h => by subst h; cases hwhi) (by decide) (by decide) rfl)
            (hnoOut sqD3 (fun h => by subst h; cases hwhi) (by decide) (by decide) rfl)
        rcases hR78Pin whi hmhi hwhi hno46 with ⟨hqd, rfl, hba⟩ | ⟨hqnd, rfl⟩
        · -- `whi = b8`, `qkB = qDeadKd` (Family 3B -> Stage G4!)
          have hna8 : isKnOcc s sqA8 = false := hnoOut sqA8 (by decide) (by decide) (by decide) rfl
          have hna7 : isKnOcc s sqA7 = false := hnoOut sqA7 (by decide) (by decide) (by decide) rfl
          refine Or.inr ⟨hcW0, hcB0, hqkW, hqd, hmhi, hba, hna8, hna7, ?_⟩
          rcases hwlo with rfl | rfl
          · have hwa := hwAPin hmlo hlenAH.1
            have hnb1 : isKnOcc s sqB1 = false := by
              apply hExact4 (sqB8 :: esc :: req) hnd4 hlen4 hsub4 sqB1
              intro hm
              cases mem_cons_elim hm with
              | inl h => cases h
              | inr hm => cases mem_cons_elim hm with
                | inl h => rcases hescProp with h1 | h1 <;> rw [h1] at h <;> cases h
                | inr hm =>
                  rcases List.mem_append.mp hm with hA | hH
                  · rcases hwa with hwa | hwa <;> (rw [hwa] at hA; unfold wAReq wingReqSqs at hA; cases mem_cons_elim hA with | inl h => cases h | inr hA => cases hA)
                  · rcases (wHReq_mem_elim s.fr.wH sqB1 hH).2 with h | h | h <;> cases h
            have hna3 : isKnOcc s sqA3 = false := hnoOut sqA3 (by decide) (by decide) (by decide) rfl
            exact Or.inl ⟨hmlo, hwa, hnb1, hna3, hallw⟩
          · have hwh := hwHPin hmlo hlenAH.2
            have hna1 : s.wK.mem sqA1 = false := by
              cases h : s.wK.mem sqA1 with | false => rfl | true => rcases hallw sqA1 h with h1 | h1 <;> cases h1
            have hng1 : isKnOcc s sqG1 = false := by
              apply hExact4 (sqB8 :: esc :: req) hnd4 hlen4 hsub4 sqG1
              intro hm
              cases mem_cons_elim hm with
              | inl h => cases h
              | inr hm => cases mem_cons_elim hm with
                | inl h => rcases hescProp with h1 | h1 <;> rw [h1] at h <;> cases h
                | inr hm =>
                  rcases List.mem_append.mp hm with hA | hH
                  · rcases (wAReq_mem_elim s.fr.wA sqG1 hA).2 with h | h | h <;> cases h
                  · rcases hwh with hwh | hwh <;> (rw [hwh] at hH; unfold wHReq wingReqSqs at hH; cases mem_cons_elim hH with | inl h => cases h | inr hH => cases hH)
            have hnh3 : isKnOcc s sqH3 = false := hnoOut sqH3 (by decide) (by decide) (by decide) rfl
            exact Or.inr ⟨hna1, hmlo, hwh, hng1, hnh3, hallw⟩
        · -- `whi = g8`, `qkB ≠ qDeadKd` (Family 3A -> Stage G1!)
          have hnd8 : isKnOcc s sqD8 = false := hnoOut sqD8 (by decide) (by decide) (by decide) rfl
          refine Or.inl ⟨hcW0, hcB0, hqkW, hqnd, hnd8, fun w hwm => ?_⟩
          rcases hallw w hwm with rfl | rfl
          · cases hwlo with | inl h => exact Or.inl h | inr h => exact Or.inr (Or.inl h)
          · exact Or.inr (Or.inr rfl)
      -- Finally dispatch the 4 combinations of `hwSmall w₁` and `hwSmall w₂`:
      rw [← hwK]
      rcases hwSmall w₁ hw1m with rfl | rfl | hr1
      · rcases hwSmall w₂ hw2m with rfl | rfl | hr2
        · exact absurd rfl hnew12
        · -- `wK = {a1, h1}` (Family 2!)
          have hb3k := hEscOcc sqA1 sqB3 (Or.inl ⟨rfl, rfl⟩) hw1m
          have hg3k := hEscOcc sqH1 sqG3 (Or.inr (Or.inr (Or.inl ⟨rfl, rfl⟩))) hw2m
          have hb3nr : sqB3 ∉ req := fun h => by have hz := hreqZone sqB3 h; cases hz
          have hg3nr : sqG3 ∉ req := fun h => by have hz := hreqZone sqG3 h; cases hz
          have hnd4 : (sqB3 :: sqG3 :: req).Nodup :=
            nodup_cons_intro (fun h => by cases mem_cons_elim h with | inl h => cases h | inr h => exact hb3nr h)
              (nodup_cons_intro hg3nr hreq.1)
          have hsub4 : ∀ q, q ∈ sqB3 :: sqG3 :: req → q ∈ knList s := by
            intro q hq
            cases mem_cons_elim hq with
            | inl h => rw [h]; exact hb3k
            | inr hq => cases mem_cons_elim hq with
              | inl h => rw [h]; exact hg3k
              | inr hq => exact hreq.2.2.1 q hq
          have hlen4 : (sqB3 :: sqG3 :: req).length = 4 := by
            have hle := pigeonhole_list hnd4 hsub4; rw [hkn4] at hle
            have hge : 4 ≤ (sqB3 :: sqG3 :: req).length := by rw [List.length_cons, List.length_cons]; exact Nat.succ_le_succ (Nat.succ_le_succ hreq.2.1)
            exact Nat.le_antisymm hle hge
          have hreq2 : req.length = 2 := Nat.succ.inj (Nat.succ.inj hlen4)
          have hlenAH : (wAReq s.fr.wA).length = 1 ∧ (wHReq s.fr.wH).length = 1 := by
            have hl : (wAReq s.fr.wA).length + (wHReq s.fr.wH).length = 2 := by rw [← List.length_append]; exact hreq2
            cases ha : s.fr.wA <;> cases hh : s.fr.wH <;> rw [ha, hh] at hl <;> first | exact ⟨rfl, rfl⟩ | cases hl
          have hwa := hwAPin hw1m hlenAH.1
          have hwh := hwHPin hw2m hlenAH.2
          have hreqEq : req = [sqA1, sqH1] := by
            change wAReq s.fr.wA ++ wHReq s.fr.wH = [sqA1, sqH1]
            rcases hwa with hwa | hwa <;> rcases hwh with hwh | hwh <;> rw [hwa, hwh] <;> rfl
          have hknExact : ∀ q, isKnOcc s q = true → q = sqA1 ∨ q = sqH1 ∨ q = sqB3 ∨ q = sqG3 := by
            intro q hq
            by_cases h1 : q = sqB3
            · exact Or.inr (Or.inr (Or.inl h1))
            · by_cases h2 : q = sqG3
              · exact Or.inr (Or.inr (Or.inr h2))
              · by_cases h3 : q = sqA1
                · exact Or.inl h3
                · by_cases h4 : q = sqH1
                  · exact Or.inr (Or.inl h4)
                  · exfalso
                    have hnot : q ∉ sqB3 :: sqG3 :: req := by
                      rw [hreqEq]; intro hm
                      cases mem_cons_elim hm with
                      | inl h => exact h1 h
                      | inr hm => cases mem_cons_elim hm with
                        | inl h => exact h2 h
                        | inr hm => cases mem_cons_elim hm with
                          | inl h => exact h3 h
                          | inr hm => cases mem_cons_elim hm with | inl h => exact h4 h | inr hm => cases hm
                    rw [hExact4 (sqB3 :: sqG3 :: req) hnd4 hlen4 hsub4 q hnot] at hq; cases hq
          have hqkW : s.fr.qkW = .qAlive :=
            hqkWOfNo13
              (by cases h : isKnOcc s sqD1 with | false => rfl | true => rcases hknExact sqD1 h with h1 | h1 | h1 | h1 <;> cases h1)
              (by cases h : isKnOcc s sqE1 with | false => rfl | true => rcases hknExact sqE1 h with h1 | h1 | h1 | h1 <;> cases h1)
              (by cases h : isKnOcc s sqC3 with | false => rfl | true => rcases hknExact sqC3 h with h1 | h1 | h1 | h1 <;> cases h1)
              (by cases h : isKnOcc s sqD3 with | false => rfl | true => rcases hknExact sqD3 h with h1 | h1 | h1 | h1 <;> cases h1)
          cases hqb : s.fr.qkB with
          | qAlive | qDeadKe =>
            have hnd8 : isKnOcc s sqD8 = false := by
              cases h : isKnOcc s sqD8 with | false => rfl | true => rcases hknExact sqD8 h with h1 | h1 | h1 | h1 <;> cases h1
            exact Or.inr (Or.inl ⟨hcW0, hcB0, hqkW, (by decide), hnd8, fun w hwm => by
              cases (hmemW_iff w).mp hwm with | inl h => exact Or.inl h | inr h => exact Or.inr (Or.inl h)⟩)
          | qDeadKd =>
            have hnb8 : s.wK.mem sqB8 = false := by
              cases h : s.wK.mem sqB8 with | false => rfl | true => rcases (hmemW_iff sqB8).mp h with h1 | h1 <;> cases h1
            exact Or.inr (Or.inr (Or.inl ⟨hcW0, hcB0, hqkW, rfl, hnb8, hw1m, hw2m, hwa, hwh, hknExact⟩))
        · rcases hOneLoOneHi sqA1 w₂ (Or.inl rfl) hr2 hw1m hw2m (fun w hwm => (hmemW_iff w).mp hwm) with h1 | h2
          · exact Or.inr (Or.inl h1)
          · exact Or.inr (Or.inr (Or.inr h2))
      · rcases hwSmall w₂ hw2m with rfl | rfl | hr2
        · -- `w₁ = h1, w₂ = a1`: impossible since `sqIdx a1 < sqIdx h1`, wait `hltw : sqIdx h1 < sqIdx a1`!
          exact absurd hltw (by decide)
        · exact absurd rfl hnew12
        · rcases hOneLoOneHi sqH1 w₂ (Or.inr rfl) hr2 hw1m hw2m (fun w hwm => (hmemW_iff w).mp hwm) with h1 | h2
          · exact Or.inr (Or.inl h1)
          · exact Or.inr (Or.inr (Or.inr h2))
      · rcases hwSmall w₂ hw2m with rfl | rfl | hr2
        · exact absurd hltw (by cases w₁ with | mk f rk => cases rk <;> cases f <;> first | exact absurd hr1 (by decide) | decide)
        · exact absurd hltw (by cases w₁ with | mk f rk => cases rk <;> cases f <;> first | exact absurd hr1 (by decide) | decide)
        · exact absurd (hTwoR78 w₁ w₂ hnew12 hw1m hw2m hr1 hr2) id

/-! #### The 4-Stage Exact Fixed-Point-Free GoE Involution (`whiteGoEInvol` & `goeInvolution`) -/

def flipHomePush : WingState → WingState
  | .homeCorner => .homeCorner
  | .homeAdj    => .pushHome
  | .pushCorner => .pushCorner
  | .pushAdj    => .pushAdj
  | .pushHome   => .homeAdj
  | .sealW      => .sealW
  | .sealB      => .sealB

@[simp] theorem flipHomePush_invol (w : WingState) : flipHomePush (flipHomePush w) = w := by
  cases w <;> rfl

def flipPushCornerHome : WingState → WingState
  | .homeCorner => .homeCorner
  | .homeAdj    => .homeAdj
  | .pushCorner => .pushHome
  | .pushAdj    => .pushAdj
  | .pushHome   => .pushCorner
  | .sealW      => .sealW
  | .sealB      => .sealB

@[simp] theorem flipPushCornerHome_invol (w : WingState) :
    flipPushCornerHome (flipPushCornerHome w) = w := by
  cases w <;> rfl

/-- **4-Stage Fixed-Point-Free Involution on `WhiteFrozenSpec` (`whiteGoEInvol`):**
    - **G1 (`qkB ∈ {qAlive, qDeadKe}`):** toggle `qkB: qAlive ↔ qDeadKe` (`930 → 310`).
    - **G2 (`qkB = qDeadKd, cB = 1`):** swap `bA ↔ bH` (`-90` states).
    - **G3 (`qkB = qDeadKd, cB = 0, b8 ∉ wK`):** flip BOTH `wA` and `wH` via `homeAdj ↔ pushHome` (`-100` states).
    - **G4 (`qkB = qDeadKd, cB = 0, b8 ∈ wK`):** flip `bA: pushCorner ↔ pushHome` AND flip the
      corner-trapped White wing (`wA` if `a1 ∈ wK`, else `wH`) via `homeAdj ↔ pushHome` (`-120` states). -/
def whiteGoEInvol (s : C0State) : C0State :=
  match s.fr.qkB with
  | .qAlive  => { s with fr := { s.fr with qkB := .qDeadKe } }
  | .qDeadKe => { s with fr := { s.fr with qkB := .qAlive } }
  | .qDeadKd =>
    if s.fr.cB = 1 then
      { s with fr := { s.fr with bA := s.fr.bH, bH := s.fr.bA } }
    else if s.wK.mem sqB8 then
      if s.wK.mem sqA1 then
        { s with fr := { s.fr with bA := flipPushCornerHome s.fr.bA, wA := flipHomePush s.fr.wA } }
      else
        { s with fr := { s.fr with bA := flipPushCornerHome s.fr.bA, wH := flipHomePush s.fr.wH } }
    else
      { s with fr := { s.fr with wA := flipHomePush s.fr.wA, wH := flipHomePush s.fr.wH } }

theorem whiteGoEInvol_invol (s : C0State) : whiteGoEInvol (whiteGoEInvol s) = s := by
  rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
  cases qkB with
  | qAlive  => rfl
  | qDeadKe => rfl
  | qDeadKd =>
    unfold whiteGoEInvol; dsimp only
    by_cases hcb : (C0Frame.mk wA wH bA bH qkW .qDeadKd).cB = 1
    · rw [ite_pos hcb]; dsimp only
      have hcb' : (C0Frame.mk wA wH bH bA qkW .qDeadKd).cB = 1 := by
        unfold C0Frame.cB at hcb ⊢; dsimp only at hcb ⊢; rw [Nat.add_comm]; exact hcb
      rw [ite_pos hcb']
    · rw [ite_neg hcb]
      have hsealFP : ∀ w : WingState, (flipPushCornerHome w).isSealed = w.isSealed := fun w => by cases w <;> rfl
      by_cases hb8 : wK.mem sqB8 = true
      · rw [ite_pos hb8]
        by_cases ha1 : wK.mem sqA1 = true
        · rw [ite_pos ha1]; dsimp only
          have hcb' : (C0Frame.mk (flipHomePush wA) wH (flipPushCornerHome bA) bH qkW .qDeadKd).cB ≠ 1 := by
            unfold C0Frame.cB at hcb ⊢; dsimp only at hcb ⊢; rw [hsealFP]; exact hcb
          rw [ite_neg hcb', ite_pos hb8, ite_pos ha1, flipHomePush_invol, flipPushCornerHome_invol]
        · rw [ite_neg ha1]; dsimp only
          have hcb' : (C0Frame.mk wA (flipHomePush wH) (flipPushCornerHome bA) bH qkW .qDeadKd).cB ≠ 1 := by
            unfold C0Frame.cB at hcb ⊢; dsimp only at hcb ⊢; rw [hsealFP]; exact hcb
          rw [ite_neg hcb', ite_pos hb8, ite_neg ha1, flipHomePush_invol, flipPushCornerHome_invol]
      · rw [ite_neg hb8]; dsimp only
        have hcb' : (C0Frame.mk (flipHomePush wA) (flipHomePush wH) bA bH qkW .qDeadKd).cB ≠ 1 := hcb
        rw [ite_neg hcb', ite_neg hb8, flipHomePush_invol, flipHomePush_invol]

theorem whiteGoEInvol_preserves_meta (s : C0State) :
    (whiteGoEInvol s).wK = s.wK ∧ (whiteGoEInvol s).bK = s.bK ∧ (whiteGoEInvol s).stm = s.stm := by
  rcases s with ⟨⟨wA, wH, bA, bH, qkW, qkB⟩, wK, bK, stm⟩
  cases qkB with
  | qAlive => exact ⟨rfl, rfl, rfl⟩
  | qDeadKe => exact ⟨rfl, rfl, rfl⟩
  | qDeadKd =>
    unfold whiteGoEInvol; dsimp only
    split
    · exact ⟨rfl, rfl, rfl⟩
    · split
      · split <;> exact ⟨rfl, rfl, rfl⟩
      · exact ⟨rfl, rfl, rfl⟩

private theorem xor_not_left (a b : Bool) : xor (!a) b = !(xor a b) := by
  cases a <;> cases b <;> rfl

private theorem xor_not_right (a b : Bool) : xor a (!b) = !(xor a b) := by
  cases a <;> cases b <;> rfl

private theorem xor_not_both (a b : Bool) : xor (!a) (!b) = xor a b := by
  cases a <;> cases b <;> rfl

private theorem xor_swap_two (a b c : Bool) : xor a (xor b c) = xor b (xor a c) := by
  cases a <;> cases b <;> cases c <;> rfl

/-- **Soundness, Parity Preservation, and Fixed-Point-Freeness of `whiteGoEInvol`:**
    On EVERY `WhiteFrozenSpec s`, `whiteGoEInvol s` preserves `WhiteFrozenSpec`, preserves
    `xor (mW s) (mB s)` (the exact `Φ_0^{W1}` parity lock!), and satisfies `whiteGoEInvol s ≠ s`! -/
private theorem whiteGoEInvol_sound (s : C0State) (hf : WhiteFrozenSpec s) :
    WhiteFrozenSpec (whiteGoEInvol s) ∧
    xor (mW (whiteGoEInvol s)) (mB (whiteGoEInvol s)) = xor (mW s) (mB s) ∧
    whiteGoEInvol s ≠ s := by
  -- Helper: changing `frameOcc` ONLY at squares with `isKnOcc = false`, preserving `wAReq/wHReq`,
  -- `bkCheckSqs`, `qkW = .qAlive`, `Nxd8 = false`, and `frameOcc` on knight neighbors of `wK`, preserves `WhiteFrozenSpec`!
  have hPresHelper : ∀ (fr' : C0Frame),
      let s' : C0State := { s with fr := fr' }
      fr'.valid = true → fr'.fW = s.fr.fW → fr'.fB = s.fr.fB →
      bkCheckSqs fr' = bkCheckSqs s.fr → wkCheckSqs fr' = wkCheckSqs s.fr →
      fr'.qkW = .qAlive →
      (∀ q, isKnOcc s q = true → frameOcc fr' q = frameOcc s.fr q) →
      (wAReq fr'.wA = wAReq s.fr.wA ∧ wHReq fr'.wH = wHReq s.fr.wH) →
      (∀ q, q ∈ wAReq s.fr.wA ++ wHReq s.fr.wH → frameOcc fr' q = frameOcc s.fr q) →
      (∀ w, s.wK.mem w = true → ∀ q, q ∈ knightNbrs w → frameOcc fr' q = frameOcc s.fr q) →
      (fr'.qkB = .qDeadKe → s.wK.mem sqD8 = false) →
      WhiteFrozenSpec s' := by
    intro fr' s' hv hfw hfb hbkEq hwkEq hqkW' hknOcc hreqEq hreqOcc hnbrOcc hnoQCap
    have hcore' : C0LegalCore s' := by
      refine ⟨hv, hf.1.2.1.trans hfw.symm, hf.1.2.2.1.trans hfb.symm, ?_, ?_, hf.1.2.2.2.2.2⟩
      · intro q hq hm
        rw [hknOcc q (by unfold isKnOcc; rw [hm]; rfl)]; exact hf.1.2.2.2.1 q hq hm
      · intro q hq hm
        rw [hknOcc q (by unfold isKnOcc; rw [hm, Bool.or_true])]; exact hf.1.2.2.2.2.1 q hq hm
    have hcf' : C0CheckFree s' := by
      unfold C0CheckFree s'; dsimp only; rw [hbkEq, hwkEq]; exact hf.2.1
    have hp' : whiteHasPred s' = false := by
      have hun := whiteFrozenSpec_unpack s hf
      unfold whiteHasPred s'; dsimp only
      rw [hbkEq, hf.2.1.1, hf.2.1.2.1, ite_neg (by decide : ¬ (xor false false = true)), hqkW']
      have hWA' : wingHasRetr sqA1 sqB1 sqA2 fr'.wA s' = false := by
        have horig := hun.1
        unfold wingHasRetr at horig ⊢
        change (wAReq fr'.wA).any (fun q => isEmpty s' q) = false
        rw [hreqEq.1]
        cases h : (wAReq s.fr.wA).any (fun q => isEmpty s' q) with
        | false => rfl
        | true =>
          exfalso
          rcases List.any_eq_true.mp h with ⟨q, hq, hemp'⟩
          have heq : isEmpty s' q = isEmpty s q := by
            unfold isEmpty s'; dsimp only
            rw [hreqOcc q (List.mem_append.mpr (Or.inl hq))]
          rw [heq] at hemp'
          have htr := any_eq_true_of_mem (fun x => isEmpty s x) hq hemp'
          unfold wAReq at htr
          rw [htr] at horig; cases horig
      have hWH' : wingHasRetr sqH1 sqG1 sqH2 fr'.wH s' = false := by
        have horig := hun.2.1
        unfold wingHasRetr at horig ⊢
        change (wHReq fr'.wH).any (fun q => isEmpty s' q) = false
        rw [hreqEq.2]
        cases h : (wHReq s.fr.wH).any (fun q => isEmpty s' q) with
        | false => rfl
        | true =>
          exfalso
          rcases List.any_eq_true.mp h with ⟨q, hq, hemp'⟩
          have heq : isEmpty s' q = isEmpty s q := by
            unfold isEmpty s'; dsimp only
            rw [hreqOcc q (List.mem_append.mpr (Or.inr hq))]
          rw [heq] at hemp'
          have htr := any_eq_true_of_mem (fun x => isEmpty s x) hq hemp'
          unfold wHReq at htr
          rw [htr] at horig; cases horig
      have hKn' : s.wK.toList.any (fun nq => (knightNbrs nq).any (fun q => isEmpty s' q && !isBkChk fr' q)) = false := by
        cases h : s.wK.toList.any (fun nq => (knightNbrs nq).any (fun q => isEmpty s' q && !isBkChk fr' q)) with
        | false => rfl
        | true =>
          exfalso
          rcases List.any_eq_true.mp h with ⟨w, hw, hinner⟩
          rcases List.any_eq_true.mp hinner with ⟨q, hq, hqb⟩
          have hwm := (KnightSet.mem_toList_iff s.wK w).mp hw
          have heqE : isEmpty s' q = isEmpty s q := by
            unfold isEmpty s'; dsimp only; rw [hnbrOcc w hwm q hq]
          have heqB : isBkChk fr' q = isBkChk s.fr q := by unfold isBkChk; rw [hbkEq]
          rw [heqE, heqB] at hqb
          cases he : isEmpty s q with
          | false => rw [he] at hqb; cases hqb
          | true =>
            have hbk := hun.2.2.1 w hwm q hq he
            rw [he, hbk] at hqb; cases hqb
      have hQC' : ((fr'.qkB == .qDeadKe) && s.wK.mem sqD8 && (isEmpty s' sqC6 || isEmpty s' sqE6)) = false := by
        cases hqb : fr'.qkB with
        | qAlive | qDeadKd => rfl
        | qDeadKe => rw [hnoQCap hqb]; rfl
      rw [hWA', hWH', hKn', hQC']; rfl
    exact ⟨hcore', hcf', hp'⟩
  -- Helper for G1 (`qkB: qAlive ↔ qDeadKe`):
  have hG1 : s.fr.qkW = .qAlive → s.fr.qkB ≠ .qDeadKd → isKnOcc s sqD8 = false →
      (∀ w, s.wK.mem w = true → sqD8 ∉ knightNbrs w) →
      WhiteFrozenSpec (whiteGoEInvol s) ∧
      xor (mW (whiteGoEInvol s)) (mB (whiteGoEInvol s)) = xor (mW s) (mB s) ∧
      whiteGoEInvol s ≠ s := by
    intro hqkW hneqKd hnd8 hnoNbrD8
    let qB' : QKState := match s.fr.qkB with | .qAlive => .qDeadKe | .qDeadKe => .qAlive | .qDeadKd => .qDeadKd
    let fr' : C0Frame := { s.fr with qkB := qB' }
    have hInvEq : whiteGoEInvol s = { s with fr := fr' } := by
      unfold whiteGoEInvol fr' qB'; cases h : s.fr.qkB with
      | qAlive => rfl | qDeadKe => rfl | qDeadKd => exact absurd h hneqKd
    have hbkEq : bkCheckSqs fr' = bkCheckSqs s.fr := by
      unfold bkCheckSqs fr' qB'; cases h : s.fr.qkB with
      | qAlive => rfl | qDeadKe => rfl | qDeadKd => exact absurd h hneqKd
    have hoccEq : ∀ q, q ≠ sqD8 → frameOcc fr' q = frameOcc s.fr q := by
      intro q hne; unfold frameOcc qkOcc fr' qB'
      have hb : (q == sqD8) = false := beq_eq_false_iff_ne.mpr hne
      cases h : s.fr.qkB with
      | qAlive => rw [hb]; rfl
      | qDeadKe => rw [hb]; rfl
      | qDeadKd => exact absurd h hneqKd
    have hSpec : WhiteFrozenSpec (whiteGoEInvol s) := by
      rw [hInvEq]
      apply hPresHelper fr' hf.1.1 rfl rfl hbkEq rfl hqkW
      · intro q hq; exact hoccEq q (fun hEq => by subst hEq; rw [hnd8] at hq; cases hq)
      · exact ⟨rfl, rfl⟩
      · intro q hq
        have hz := (req_subset_knList s hf).2.2.2 q hq
        exact hoccEq q (by rcases hz with rfl | rfl | rfl | rfl | rfl | rfl <;> decide)
      · intro w hwm q hq
        exact hoccEq q (fun hEq => by subst hEq; exact hnoNbrD8 w hwm hq)
      · intro _; cases h : s.wK.mem sqD8 with | false => rfl | true => unfold isKnOcc at hnd8; rw [h] at hnd8; cases hnd8
    have hPar : xor (mW (whiteGoEInvol s)) (mB (whiteGoEInvol s)) = xor (mW s) (mB s) := by
      rw [hInvEq]; unfold mW mB baseMW baseMB fr' qB'; dsimp only
      cases h : s.fr.qkB with
      | qAlive => rfl | qDeadKe => rfl | qDeadKd => exact absurd h hneqKd
    have hNe : whiteGoEInvol s ≠ s := by
      rw [hInvEq]; intro hEq
      have hq := congrArg (fun x => x.fr.qkB) hEq
      dsimp only [fr', qB'] at hq
      cases h : s.fr.qkB with
      | qAlive => rw [h] at hq; cases hq
      | qDeadKe => rw [h] at hq; cases hq
      | qDeadKd => exact hneqKd h
    exact ⟨hSpec, hPar, hNe⟩
  -- Dispatch on the 4-branch complete classification `whiteFrozenSpec_classify`:
  rcases whiteFrozenSpec_classify s hf with hF1 | hF3A | hF2B | hF3B
  · -- **Family 1 (`cW = 0, cB = 1, tW = 1, tB = 0, wK = .zero, qkW = .qAlive`):**
    rcases hF1 with ⟨hcW0, hcB1, htW1, htB0, hwK0, hqkW, hallZone⟩
    cases hqb : s.fr.qkB with
    | qAlive | qDeadKe =>
      exact hG1 hqkW (by rw [hqb]; decide)
        (by cases h : isKnOcc s sqD8 with | false => rfl | true => have hz := hallZone sqD8 h; cases hz)
        (fun w hwm => by rw [hwK0] at hwm; cases hwm)
    | qDeadKd =>
      -- **Stage G2 (`bA ↔ bH`):**
      let fr' : C0Frame := { s.fr with bA := s.fr.bH, bH := s.fr.bA }
      have hInvEq : whiteGoEInvol s = { s with fr := fr' } := by
        unfold whiteGoEInvol; rw [hqb]; dsimp only; rw [ite_pos hcB1]
      have hnoSealB : s.fr.bA ≠ .sealB ∧ s.fr.bH ≠ .sealB := by
        have hzero : ∀ (a b c d : WingState),
            b2n a.isSealB + b2n b.isSealB + b2n c.isSealB + b2n d.isSealB = 0 →
            c ≠ .sealB ∧ d ≠ .sealB := by
          intro a b c d h0
          cases c <;> cases d <;>
            first | exact ⟨by decide, by decide⟩ | (cases a <;> cases b <;> cases h0)
        exact hzero s.fr.wA s.fr.wH s.fr.bA s.fr.bH htB0
      have hbA_ne_bH : s.fr.bA ≠ s.fr.bH := by
        intro hEq; unfold C0Frame.cB at hcB1; rw [hEq] at hcB1
        cases hb : s.fr.bH <;> rw [hb] at hcB1 <;> cases hcB1
      have hFrProps : fr'.valid = true ∧ fr'.fW = s.fr.fW ∧ fr'.fB = s.fr.fB ∧
          xor (baseMW fr') (baseMB fr') = xor (baseMW s.fr) (baseMB s.fr) := by
        have hvalid := hf.1.1
        have hswap : ∀ (x y : WingState), x ≠ .sealB → y ≠ .sealB →
            b2n x.isSealed + b2n y.isSealed = 1 →
            b2n y.isSealed + b2n x.isSealed = b2n x.isSealed + b2n y.isSealed ∧
            b2n y.isSealW + b2n x.isSealW = b2n x.isSealW + b2n y.isSealW ∧
            b2n y.isSealB + b2n x.isSealB = b2n x.isSealB + b2n y.isSealB ∧
            xor y.isSealW (xor x.isSealed true) = xor x.isSealW (xor y.isSealed true) ∧
            y.isSealB = false ∧ x.isSealB = false := by
          intro x y hxb hyb h1
          cases x <;> cases y <;>
            first | exact ⟨rfl, rfl, rfl, rfl, rfl, rfl⟩ | exact absurd h1 (by decide) | exact absurd rfl hxb | exact absurd rfl hyb
        rcases hswap s.fr.bA s.fr.bH hnoSealB.1 hnoSealB.2 hcB1 with ⟨hs1, hs2, hs3, hs4, hs5, hs6⟩
        have hv' : fr'.valid = s.fr.valid := by
          unfold C0Frame.valid C0Frame.validWings fr'; dsimp only
          rw [Nat.add_assoc (b2n s.fr.wA.isSealW + b2n s.fr.wH.isSealW) (b2n s.fr.bH.isSealW),
              Nat.add_assoc (b2n s.fr.wA.isSealW + b2n s.fr.wH.isSealW) (b2n s.fr.bA.isSealW),
              Nat.add_assoc (b2n s.fr.wA.isSealB + b2n s.fr.wH.isSealB) (b2n s.fr.bH.isSealB),
              Nat.add_assoc (b2n s.fr.wA.isSealB + b2n s.fr.wH.isSealB) (b2n s.fr.bA.isSealB),
              hs1, hs2, hs3]
        have hfW' : fr'.fW = s.fr.fW := by
          unfold C0Frame.fW C0Frame.cB C0Frame.tW fr'; dsimp only
          rw [Nat.add_assoc (b2n s.fr.wA.isSealW + b2n s.fr.wH.isSealW), Nat.add_assoc (b2n s.fr.wA.isSealW + b2n s.fr.wH.isSealW), hs1, hs2]
        have hfB' : fr'.fB = s.fr.fB := by
          unfold C0Frame.fB C0Frame.cW C0Frame.tB fr'; dsimp only
          rw [Nat.add_assoc (b2n s.fr.wA.isSealB + b2n s.fr.wH.isSealB), Nat.add_assoc (b2n s.fr.wA.isSealB + b2n s.fr.wH.isSealB), hs3]
        have hpar' : xor (baseMW fr') (baseMB fr') = xor (baseMW s.fr) (baseMB s.fr) := by
          unfold baseMW baseMB fr'; dsimp only
          rw [hs4, hs5, hs6, xor_swap_two s.fr.bH.parity s.fr.bA.parity]
        exact ⟨hv'.trans hvalid, hfW', hfB', hpar'⟩
      have hocc12 : ∀ q, isRank12WingSq q = true → frameOcc fr' q = frameOcc s.fr q := by
        intro q hq
        have hqCases : q = sqA1 ∨ q = sqB1 ∨ q = sqA2 ∨ q = sqH1 ∨ q = sqG1 ∨ q = sqH2 := by
          unfold isRank12WingSq at hq
          cases h1 : (q == sqA1) with | true => exact Or.inl (eq_of_beq h1) | false =>
          cases h2 : (q == sqB1) with | true => exact Or.inr (Or.inl (eq_of_beq h2)) | false =>
          cases h3 : (q == sqA2) with | true => exact Or.inr (Or.inr (Or.inl (eq_of_beq h3))) | false =>
          cases h4 : (q == sqH1) with | true => exact Or.inr (Or.inr (Or.inr (Or.inl (eq_of_beq h4)))) | false =>
          cases h5 : (q == sqG1) with | true => exact Or.inr (Or.inr (Or.inr (Or.inr (Or.inl (eq_of_beq h5))))) | false =>
          rw [h1, h2, h3, h4, h5] at hq; exact Or.inr (Or.inr (Or.inr (Or.inr (Or.inr (eq_of_beq hq)))))
        have hbA0 : ∀ w : WingState, wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 w q = false := fun w => by
          cases w <;> rcases hqCases with rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
        have hbH0 : ∀ w : WingState, wingOcc sqH8 sqG8 sqH7 sqH6 sqG6 w q = false := fun w => by
          cases w <;> rcases hqCases with rfl | rfl | rfl | rfl | rfl | rfl <;> rfl
        unfold frameOcc fr'; dsimp only
        rw [hbA0, hbA0, hbH0, hbH0]
      have hSpec : WhiteFrozenSpec (whiteGoEInvol s) := by
        rw [hInvEq]
        apply hPresHelper fr' hFrProps.1 hFrProps.2.1 hFrProps.2.2.1 rfl rfl hqkW
        · intro q hq; exact hocc12 q (hallZone q hq)
        · exact ⟨rfl, rfl⟩
        · intro q hq
          have hz := (req_subset_knList s hf).2.2.2 q hq
          exact hocc12 q (by rcases hz with rfl | rfl | rfl | rfl | rfl | rfl <;> rfl)
        · intro w hwm; rw [hwK0] at hwm; cases hwm
        · intro h; rw [hqb] at h; cases h
      have hPar : xor (mW (whiteGoEInvol s)) (mB (whiteGoEInvol s)) = xor (mW s) (mB s) := by
        rw [hInvEq]; unfold mW mB; dsimp only
        have hr : ∀ a b c d : Bool, xor (xor a b) (xor c d) = xor (xor a c) (xor b d) := fun a b c d => by cases a <;> cases b <;> cases c <;> cases d <;> rfl
        rw [hr, hFrProps.2.2.2, ← hr]
      have hNe : whiteGoEInvol s ≠ s := by
        rw [hInvEq]; intro hEq
        exact hbA_ne_bH (congrArg (fun x => x.fr.bA) hEq).symm
      exact ⟨hSpec, hPar, hNe⟩
  · -- **Family 3A / 2A (`qkB ≠ qDeadKd` -> Stage G1!):**
    rcases hF3A with ⟨_, _, hqkW, hneqKd, hnd8, hallw⟩
    exact hG1 hqkW hneqKd hnd8 (fun w hwm hmem => by
      rcases hallw w hwm with rfl | rfl | rfl <;> exact absurd hmem (by decide))
  · -- **Family 2B (`qkB = qDeadKd, cB = 0, b8 ∉ wK` -> Stage G3!):**
    rcases hF2B with ⟨hcW0, hcB0, hqkW, hqd, hnb8, hma1, hmh1, hwa, hwh, hknExact⟩
    let fr' : C0Frame := { s.fr with wA := flipHomePush s.fr.wA, wH := flipHomePush s.fr.wH }
    have hInvEq : whiteGoEInvol s = { s with fr := fr' } := by
      unfold whiteGoEInvol; rw [hqd]; dsimp only
      rw [ite_neg (by rw [hcB0]; decide), ite_neg (by rw [hnb8]; decide)]
    have hFrProps : fr'.valid = true ∧ fr'.fW = s.fr.fW ∧ fr'.fB = s.fr.fB ∧
        xor (baseMW fr') (baseMB fr') = xor (baseMW s.fr) (baseMB s.fr) := by
      have hvalid := hf.1.1
      have hfpS : ∀ w : WingState, (flipHomePush w).isSealed = w.isSealed ∧
          (flipHomePush w).isSealW = w.isSealW ∧ (flipHomePush w).isSealB = w.isSealB := fun w => by cases w <;> exact ⟨rfl, rfl, rfl⟩
      have hfpP : (flipHomePush s.fr.wA).parity = !s.fr.wA.parity ∧
                  (flipHomePush s.fr.wH).parity = !s.fr.wH.parity :=
        ⟨by rcases hwa with h | h <;> rw [h] <;> rfl, by rcases hwh with h | h <;> rw [h] <;> rfl⟩
      have hv' : fr'.valid = s.fr.valid := by
        unfold C0Frame.valid C0Frame.validWings fr'; dsimp only
        rw [(hfpS s.fr.wA).1, (hfpS s.fr.wA).2.1, (hfpS s.fr.wA).2.2,
            (hfpS s.fr.wH).1, (hfpS s.fr.wH).2.1, (hfpS s.fr.wH).2.2]
      have hfW' : fr'.fW = s.fr.fW := by
        unfold C0Frame.fW C0Frame.cB C0Frame.tW fr'; dsimp only
        rw [(hfpS s.fr.wA).2.1, (hfpS s.fr.wH).2.1]
      have hfB' : fr'.fB = s.fr.fB := by
        unfold C0Frame.fB C0Frame.cW C0Frame.tB fr'; dsimp only
        rw [(hfpS s.fr.wA).1, (hfpS s.fr.wA).2.2, (hfpS s.fr.wH).1, (hfpS s.fr.wH).2.2]
      have hpar' : xor (baseMW fr') (baseMB fr') = xor (baseMW s.fr) (baseMB s.fr) := by
        unfold baseMW baseMB fr'; dsimp only
        rw [hfpP.1, hfpP.2, (hfpS s.fr.wA).1, (hfpS s.fr.wH).2.1, (hfpS s.fr.wH).2.2,
            xor_not_left s.fr.wH.parity, xor_not_both s.fr.wA.parity]
      exact ⟨hv'.trans hvalid, hfW', hfB', hpar'⟩
    have hoccEq : ∀ q, q ≠ sqB1 → q ≠ sqA3 → q ≠ sqG1 → q ≠ sqH3 → frameOcc fr' q = frameOcc s.fr q := by
      intro q h1 h2 h3 h4
      have hA : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 (flipHomePush s.fr.wA) q =
                wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 s.fr.wA q := by
        rcases hwa with h | h <;> rw [h] <;> unfold flipHomePush wingOcc <;>
          rw [beq_eq_false_iff_ne.mpr h1, beq_eq_false_iff_ne.mpr h2] <;> simp
      have hH : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 (flipHomePush s.fr.wH) q =
                wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 s.fr.wH q := by
        rcases hwh with h | h <;> rw [h] <;> unfold flipHomePush wingOcc <;>
          rw [beq_eq_false_iff_ne.mpr h3, beq_eq_false_iff_ne.mpr h4] <;> simp
      unfold frameOcc fr'; dsimp only; rw [hA, hH]
    have hreqEq : wAReq fr'.wA = wAReq s.fr.wA ∧ wHReq fr'.wH = wHReq s.fr.wH :=
      ⟨by dsimp only [fr']; rcases hwa with h | h <;> rw [h] <;> rfl,
       by dsimp only [fr']; rcases hwh with h | h <;> rw [h] <;> rfl⟩
    have hSpec : WhiteFrozenSpec (whiteGoEInvol s) := by
      rw [hInvEq]
      apply hPresHelper fr' hFrProps.1 hFrProps.2.1 hFrProps.2.2.1 rfl rfl hqkW
      · intro q hq; rcases hknExact q hq with rfl | rfl | rfl | rfl <;> exact hoccEq _ (by decide) (by decide) (by decide) (by decide)
      · exact hreqEq
      · intro q hq
        have hq' : q = sqA1 ∨ q = sqH1 := by
          rcases List.mem_append.mp hq with hA | hH
          · rcases hwa with h | h <;> (rw [h] at hA; unfold wAReq wingReqSqs at hA; cases mem_cons_elim hA with | inl h1 => exact Or.inl h1 | inr hA => cases hA)
          · rcases hwh with h | h <;> (rw [h] at hH; unfold wHReq wingReqSqs at hH; cases mem_cons_elim hH with | inl h1 => exact Or.inr h1 | inr hH => cases hH)
        rcases hq' with rfl | rfl <;> exact hoccEq _ (by decide) (by decide) (by decide) (by decide)
      · intro w hwm q hq
        have hw' : w = sqA1 ∨ w = sqH1 := by
          have hkn : isKnOcc s w = true := by unfold isKnOcc; rw [hwm]; rfl
          rcases hknExact w hkn with rfl | rfl | rfl | rfl
          · exact Or.inl rfl
          · exact Or.inr rfl
          · exfalso; exact hf.1.2.2.2.2.2 sqB3 (Sq.mem_all sqB3) ⟨hwm, by
              -- `b3` cannot be in `wK` because `wK` has card 2 and already contains `a1, h1`!
              cases hwK : s.wK with
              | zero => rw [hwK] at hma1; cases hma1
              | one _ => rw [hwK] at hma1 hmh1; have h1 := eq_of_beq hma1; have h2 := eq_of_beq hmh1; rw [← h1] at h2; cases h2
              | two x y _ =>
                rw [hwK] at hma1 hmh1 hwm
                have hx1 : sqA1 = x ∨ sqA1 = y := by
                  have h' : (sqA1 == x || sqA1 == y) = true := hma1
                  cases h1 : (sqA1 == x) with | true => exact Or.inl (eq_of_beq h1) | false => rw [h1] at h'; exact Or.inr (eq_of_beq h')
                have hx2 : sqH1 = x ∨ sqH1 = y := by
                  have h' : (sqH1 == x || sqH1 == y) = true := hmh1
                  cases h1 : (sqH1 == x) with | true => exact Or.inl (eq_of_beq h1) | false => rw [h1] at h'; exact Or.inr (eq_of_beq h')
                have hx3 : sqB3 = x ∨ sqB3 = y := by
                  have h' : (sqB3 == x || sqB3 == y) = true := hwm
                  cases h1 : (sqB3 == x) with | true => exact Or.inl (eq_of_beq h1) | false => rw [h1] at h'; exact Or.inr (eq_of_beq h')
                rcases hx1 with rfl | rfl <;> rcases hx2 with h | h <;> rcases hx3 with h' | h' <;> cases h <;> cases h'⟩
          · exfalso; exact hf.1.2.2.2.2.2 sqG3 (Sq.mem_all sqG3) ⟨hwm, by
              cases hwK : s.wK with
              | zero => rw [hwK] at hma1; cases hma1
              | one _ => rw [hwK] at hma1 hmh1; have h1 := eq_of_beq hma1; have h2 := eq_of_beq hmh1; rw [← h1] at h2; cases h2
              | two x y _ =>
                rw [hwK] at hma1 hmh1 hwm
                have hx1 : sqA1 = x ∨ sqA1 = y := by
                  have h' : (sqA1 == x || sqA1 == y) = true := hma1
                  cases h1 : (sqA1 == x) with | true => exact Or.inl (eq_of_beq h1) | false => rw [h1] at h'; exact Or.inr (eq_of_beq h')
                have hx2 : sqH1 = x ∨ sqH1 = y := by
                  have h' : (sqH1 == x || sqH1 == y) = true := hmh1
                  cases h1 : (sqH1 == x) with | true => exact Or.inl (eq_of_beq h1) | false => rw [h1] at h'; exact Or.inr (eq_of_beq h')
                have hx3 : sqG3 = x ∨ sqG3 = y := by
                  have h' : (sqG3 == x || sqG3 == y) = true := hwm
                  cases h1 : (sqG3 == x) with | true => exact Or.inl (eq_of_beq h1) | false => rw [h1] at h'; exact Or.inr (eq_of_beq h')
                rcases hx1 with rfl | rfl <;> rcases hx2 with h | h <;> rcases hx3 with h' | h' <;> cases h <;> cases h'⟩
        rcases hw' with rfl | rfl
        · exact hoccEq q (fun h => by subst h; exact absurd hq (by decide))
            (fun h => by subst h; exact absurd hq (by decide))
            (fun h => by subst h; exact absurd hq (by decide))
            (fun h => by subst h; exact absurd hq (by decide))
        · exact hoccEq q (fun h => by subst h; exact absurd hq (by decide))
            (fun h => by subst h; exact absurd hq (by decide))
            (fun h => by subst h; exact absurd hq (by decide))
            (fun h => by subst h; exact absurd hq (by decide))
      · intro h; rw [hqd] at h; cases h
    have hPar : xor (mW (whiteGoEInvol s)) (mB (whiteGoEInvol s)) = xor (mW s) (mB s) := by
      rw [hInvEq]; unfold mW mB; dsimp only
      have hr : ∀ a b c d : Bool, xor (xor a b) (xor c d) = xor (xor a c) (xor b d) := fun a b c d => by cases a <;> cases b <;> cases c <;> cases d <;> rfl
      rw [hr, hFrProps.2.2.2, ← hr]
    have hNe : whiteGoEInvol s ≠ s := by
      rw [hInvEq]; intro hEq
      have hw := congrArg (fun x => x.fr.wA) hEq; dsimp only [fr'] at hw
      rcases hwa with h | h <;> rw [h] at hw <;> cases hw
    exact ⟨hSpec, hPar, hNe⟩
  · -- **Family 3B (`qkB = qDeadKd, cB = 0, b8 ∈ wK` -> Stage G4!):**
    rcases hF3B with ⟨hcW0, hcB0, hqkW, hqd, hmb8, hba, hna8, hna7, hSide⟩
    have hfpS : ∀ w : WingState, (flipHomePush w).isSealed = w.isSealed ∧
        (flipHomePush w).isSealW = w.isSealW ∧ (flipHomePush w).isSealB = w.isSealB := fun w => by cases w <;> exact ⟨rfl, rfl, rfl⟩
    have hpcS : ∀ w : WingState, (flipPushCornerHome w).isSealed = w.isSealed ∧
        (flipPushCornerHome w).isSealW = w.isSealW ∧ (flipPushCornerHome w).isSealB = w.isSealB := fun w => by cases w <;> exact ⟨rfl, rfl, rfl⟩
    have hpcP : (flipPushCornerHome s.fr.bA).parity = !s.fr.bA.parity := by rcases hba with h | h <;> rw [h] <;> rfl
    rcases hSide with ⟨hma1, hwa, hnb1, hna3, hallw⟩ | ⟨hna1, hmh1, hwh, hng1, hnh3, hallw⟩
    · -- Subcase G4a (`a1 ∈ wK`): flip `bA: pushCorner ↔ pushHome` and `wA: homeAdj ↔ pushHome`!
      let fr' : C0Frame := { s.fr with bA := flipPushCornerHome s.fr.bA, wA := flipHomePush s.fr.wA }
      have hInvEq : whiteGoEInvol s = { s with fr := fr' } := by
        unfold whiteGoEInvol; rw [hqd]; dsimp only
        rw [ite_neg (by rw [hcB0]; decide), ite_pos hmb8, ite_pos hma1]
      have hfpP : (flipHomePush s.fr.wA).parity = !s.fr.wA.parity := by rcases hwa with h | h <;> rw [h] <;> rfl
      have hFrProps : fr'.valid = true ∧ fr'.fW = s.fr.fW ∧ fr'.fB = s.fr.fB ∧
          xor (baseMW fr') (baseMB fr') = xor (baseMW s.fr) (baseMB s.fr) := by
        have hvalid := hf.1.1
        have hv' : fr'.valid = s.fr.valid := by
          unfold C0Frame.valid C0Frame.validWings fr'; dsimp only
          rw [(hfpS s.fr.wA).1, (hfpS s.fr.wA).2.1, (hfpS s.fr.wA).2.2,
              (hpcS s.fr.bA).1, (hpcS s.fr.bA).2.1, (hpcS s.fr.bA).2.2]
        have hfW' : fr'.fW = s.fr.fW := by
          unfold C0Frame.fW C0Frame.cB C0Frame.tW fr'; dsimp only
          rw [(hfpS s.fr.wA).2.1, (hpcS s.fr.bA).1, (hpcS s.fr.bA).2.1]
        have hfB' : fr'.fB = s.fr.fB := by
          unfold C0Frame.fB C0Frame.cW C0Frame.tB fr'; dsimp only
          rw [(hfpS s.fr.wA).1, (hfpS s.fr.wA).2.2, (hpcS s.fr.bA).2.2]
        have hpar' : xor (baseMW fr') (baseMB fr') = xor (baseMW s.fr) (baseMB s.fr) := by
          unfold baseMW baseMB fr'; dsimp only
          rw [hfpP, hpcP, (hfpS s.fr.wA).1, (hpcS s.fr.bA).2.1, (hpcS s.fr.bA).2.2,
              xor_not_left s.fr.wA.parity, xor_not_left s.fr.bA.parity, xor_not_both]
        exact ⟨hv'.trans hvalid, hfW', hfB', hpar'⟩
      have hoccEq : ∀ q, q ≠ sqB1 → q ≠ sqA3 → q ≠ sqA8 → q ≠ sqA7 → frameOcc fr' q = frameOcc s.fr q := by
        intro q h1 h2 h3 h4
        have hA : wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 (flipHomePush s.fr.wA) q =
                  wingOcc sqA1 sqB1 sqA2 sqA3 sqB3 s.fr.wA q := by
          rcases hwa with h | h <;> rw [h] <;> unfold flipHomePush wingOcc <;>
            rw [beq_eq_false_iff_ne.mpr h1, beq_eq_false_iff_ne.mpr h2] <;> simp
        have hBA : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 (flipPushCornerHome s.fr.bA) q =
                   wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 s.fr.bA q := by
          rcases hba with h | h <;> rw [h] <;> unfold flipPushCornerHome wingOcc <;>
            rw [beq_eq_false_iff_ne.mpr h3, beq_eq_false_iff_ne.mpr h4] <;> simp
        unfold frameOcc fr'; dsimp only; rw [hA, hBA]
      have hreqEq : wAReq fr'.wA = wAReq s.fr.wA ∧ wHReq fr'.wH = wHReq s.fr.wH :=
        ⟨by dsimp only [fr']; rcases hwa with h | h <;> rw [h] <;> rfl, rfl⟩
      have hSpec : WhiteFrozenSpec (whiteGoEInvol s) := by
        rw [hInvEq]
        apply hPresHelper fr' hFrProps.1 hFrProps.2.1 hFrProps.2.2.1 rfl rfl hqkW
        · intro q hq
          exact hoccEq q (fun h => by subst h; rw [hnb1] at hq; cases hq)
            (fun h => by subst h; rw [hna3] at hq; cases hq)
            (fun h => by subst h; rw [hna8] at hq; cases hq)
            (fun h => by subst h; rw [hna7] at hq; cases hq)
        · exact hreqEq
        · intro q hq
          rcases List.mem_append.mp hq with hA | hH
          · rcases hwa with h | h <;> (rw [h] at hA; unfold wAReq wingReqSqs at hA; cases mem_cons_elim hA with | inl h1 => rw [h1]; exact hoccEq _ (by decide) (by decide) (by decide) (by decide) | inr hA => cases hA)
          · rcases (wHReq_mem_elim s.fr.wH q hH).2 with rfl | rfl | rfl <;>
              exact hoccEq _ (by decide) (by decide) (by decide) (by decide)
        · intro w hwm q hq
          rcases hallw w hwm with rfl | rfl
          · exact hoccEq q (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
          · exact hoccEq q (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
        · intro h; rw [hqd] at h; cases h
      have hPar : xor (mW (whiteGoEInvol s)) (mB (whiteGoEInvol s)) = xor (mW s) (mB s) := by
        rw [hInvEq]; unfold mW mB; dsimp only
        have hr : ∀ a b c d : Bool, xor (xor a b) (xor c d) = xor (xor a c) (xor b d) := fun a b c d => by cases a <;> cases b <;> cases c <;> cases d <;> rfl
        rw [hr, hFrProps.2.2.2, ← hr]
      have hNe : whiteGoEInvol s ≠ s := by
        rw [hInvEq]; intro hEq
        have hw := congrArg (fun x => x.fr.wA) hEq; dsimp only [fr'] at hw
        rcases hwa with h | h <;> rw [h] at hw <;> cases hw
      exact ⟨hSpec, hPar, hNe⟩
    · -- Subcase G4b (`h1 ∈ wK`): flip `bA: pushCorner ↔ pushHome` and `wH: homeAdj ↔ pushHome`!
      let fr' : C0Frame := { s.fr with bA := flipPushCornerHome s.fr.bA, wH := flipHomePush s.fr.wH }
      have hInvEq : whiteGoEInvol s = { s with fr := fr' } := by
        unfold whiteGoEInvol; rw [hqd]; dsimp only
        rw [ite_neg (by rw [hcB0]; decide), ite_pos hmb8, ite_neg (by rw [hna1]; decide)]
      have hfpP : (flipHomePush s.fr.wH).parity = !s.fr.wH.parity := by rcases hwh with h | h <;> rw [h] <;> rfl
      have hFrProps : fr'.valid = true ∧ fr'.fW = s.fr.fW ∧ fr'.fB = s.fr.fB ∧
          xor (baseMW fr') (baseMB fr') = xor (baseMW s.fr) (baseMB s.fr) := by
        have hvalid := hf.1.1
        have hv' : fr'.valid = s.fr.valid := by
          unfold C0Frame.valid C0Frame.validWings fr'; dsimp only
          rw [(hfpS s.fr.wH).1, (hfpS s.fr.wH).2.1, (hfpS s.fr.wH).2.2,
              (hpcS s.fr.bA).1, (hpcS s.fr.bA).2.1, (hpcS s.fr.bA).2.2]
        have hfW' : fr'.fW = s.fr.fW := by
          unfold C0Frame.fW C0Frame.cB C0Frame.tW fr'; dsimp only
          rw [(hfpS s.fr.wH).2.1, (hpcS s.fr.bA).1, (hpcS s.fr.bA).2.1]
        have hfB' : fr'.fB = s.fr.fB := by
          unfold C0Frame.fB C0Frame.cW C0Frame.tB fr'; dsimp only
          rw [(hfpS s.fr.wH).1, (hfpS s.fr.wH).2.2, (hpcS s.fr.bA).2.2]
        have hpar' : xor (baseMW fr') (baseMB fr') = xor (baseMW s.fr) (baseMB s.fr) := by
          unfold baseMW baseMB fr'; dsimp only
          rw [hfpP, hpcP, (hfpS s.fr.wH).2.1, (hfpS s.fr.wH).2.2, (hpcS s.fr.bA).2.1, (hpcS s.fr.bA).2.2,
              xor_not_left s.fr.wH.parity, xor_not_right s.fr.wA.parity, xor_not_left s.fr.bA.parity, xor_not_both]
        exact ⟨hv'.trans hvalid, hfW', hfB', hpar'⟩
      have hoccEq : ∀ q, q ≠ sqG1 → q ≠ sqH3 → q ≠ sqA8 → q ≠ sqA7 → frameOcc fr' q = frameOcc s.fr q := by
        intro q h1 h2 h3 h4
        have hH : wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 (flipHomePush s.fr.wH) q =
                  wingOcc sqH1 sqG1 sqH2 sqH3 sqG3 s.fr.wH q := by
          rcases hwh with h | h <;> rw [h] <;> unfold flipHomePush wingOcc <;>
            rw [beq_eq_false_iff_ne.mpr h1, beq_eq_false_iff_ne.mpr h2] <;> simp
        have hBA : wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 (flipPushCornerHome s.fr.bA) q =
                   wingOcc sqA8 sqB8 sqA7 sqA6 sqB6 s.fr.bA q := by
          rcases hba with h | h <;> rw [h] <;> unfold flipPushCornerHome wingOcc <;>
            rw [beq_eq_false_iff_ne.mpr h3, beq_eq_false_iff_ne.mpr h4] <;> simp
        unfold frameOcc fr'; dsimp only; rw [hH, hBA]
      have hreqEq : wAReq fr'.wA = wAReq s.fr.wA ∧ wHReq fr'.wH = wHReq s.fr.wH :=
        ⟨rfl, by dsimp only [fr']; rcases hwh with h | h <;> rw [h] <;> rfl⟩
      have hSpec : WhiteFrozenSpec (whiteGoEInvol s) := by
        rw [hInvEq]
        apply hPresHelper fr' hFrProps.1 hFrProps.2.1 hFrProps.2.2.1 rfl rfl hqkW
        · intro q hq
          exact hoccEq q (fun h => by subst h; rw [hng1] at hq; cases hq)
            (fun h => by subst h; rw [hnh3] at hq; cases hq)
            (fun h => by subst h; rw [hna8] at hq; cases hq)
            (fun h => by subst h; rw [hna7] at hq; cases hq)
        · exact hreqEq
        · intro q hq
          rcases List.mem_append.mp hq with hA | hH
          · rcases (wAReq_mem_elim s.fr.wA q hA).2 with rfl | rfl | rfl <;>
              exact hoccEq _ (by decide) (by decide) (by decide) (by decide)
          · rcases hwh with h | h <;> (rw [h] at hH; unfold wHReq wingReqSqs at hH; cases mem_cons_elim hH with | inl h1 => rw [h1]; exact hoccEq _ (by decide) (by decide) (by decide) (by decide) | inr hH => cases hH)
        · intro w hwm q hq
          rcases hallw w hwm with rfl | rfl
          · exact hoccEq q (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
          · exact hoccEq q (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
              (fun h => by subst h; exact absurd hq (by decide))
        · intro h; rw [hqd] at h; cases h
      have hPar : xor (mW (whiteGoEInvol s)) (mB (whiteGoEInvol s)) = xor (mW s) (mB s) := by
        rw [hInvEq]; unfold mW mB; dsimp only
        have hr : ∀ a b c d : Bool, xor (xor a b) (xor c d) = xor (xor a c) (xor b d) := fun a b c d => by cases a <;> cases b <;> cases c <;> cases d <;> rfl
        rw [hr, hFrProps.2.2.2, ← hr]
      have hNe : whiteGoEInvol s ≠ s := by
        rw [hInvEq]; intro hEq
        have hw := congrArg (fun x => x.fr.wH) hEq; dsimp only [fr'] at hw
        rcases hwh with h | h <;> rw [h] at hw <;> cases hw
      exact ⟨hSpec, hPar, hNe⟩

/-- **Unified Fixed-Point-Free Involution on ALL `C0IsGoE` States (`goeInvolution`):**
    Applies `whiteGoEInvol` on `stm = black` and `tauBoard ∘ whiteGoEInvol ∘ tauBoard` on `stm = white`,
    strictly preserving `C0IsGoE`, `stm`, AND `(wK.card, bK.card)` with ZERO fixed points! -/
def goeInvolution (s : C0State) : C0State :=
  match s.stm with
  | .black => whiteGoEInvol s
  | .white => tauBoard (whiteGoEInvol (tauBoard s))

theorem goeInvolution_invol (s : C0State) : goeInvolution (goeInvolution s) = s := by
  cases hstm : s.stm with
  | black =>
    unfold goeInvolution; rw [hstm]
    have hst' : (whiteGoEInvol s).stm = .black := (whiteGoEInvol_preserves_meta s).2.2.trans hstm
    rw [hst', whiteGoEInvol_invol]
  | white =>
    unfold goeInvolution; rw [hstm]
    have hst' : (tauBoard (whiteGoEInvol (tauBoard s))).stm = .white :=
      (whiteGoEInvol_preserves_meta (tauBoard s)).2.2.trans hstm
    rw [hst', tauBoard_invol, whiteGoEInvol_invol, tauBoard_invol]

theorem goeInvolution_sound (s : C0State) (hg : C0IsGoE s) :
    C0IsGoE (goeInvolution s) ∧
    (goeInvolution s).stm = s.stm ∧
    (goeInvolution s).wK.card = s.wK.card ∧
    (goeInvolution s).bK.card = s.bK.card ∧
    goeInvolution s ≠ s := by
  have hcf := C0IsGoE_implies_checkFree s hg
  cases hstm : s.stm with
  | black =>
    have hf : WhiteFrozenSpec s := by
      refine ⟨hg.1.1, hcf, ?_⟩
      have hp := hg.2; unfold hasPredInC0 at hp; rw [hstm] at hp; exact hp
    have hs := whiteGoEInvol_sound s hf
    have hm := whiteGoEInvol_preserves_meta s
    unfold goeInvolution; rw [hstm]
    have hst' : (whiteGoEInvol s).stm = .black := hm.2.2.trans hstm
    have hL' : C0Legal (whiteGoEInvol s) := by
      refine ⟨hs.1.1, ?_, ?_⟩
      · rw [hs.2.1, hst']; have hpar := hg.1.2.1; rw [hstm] at hpar; exact hpar
      · unfold C0CheckOk; rw [hst']
        exact ⟨hs.1.2.1.2.2.1, hs.1.2.1.2.2.2, fun ⟨h1, _⟩ => by rw [hs.1.2.1.1] at h1; cases h1⟩
    have hp' : hasPredInC0 (whiteGoEInvol s) = false := by
      unfold hasPredInC0; rw [hst']; exact hs.1.2.2
    exact ⟨⟨hL', hp'⟩, hst', congrArg KnightSet.card hm.1, congrArg KnightSet.card hm.2.1, hs.2.2⟩
  | white =>
    have hT := C0Legal_checkFree_tauBoard s ⟨hg.1, hcf⟩
    have hf : WhiteFrozenSpec (tauBoard s) := by
      refine ⟨hT.1.1, hT.2, ?_⟩
      have hp := hg.2; unfold hasPredInC0 at hp; rw [hstm] at hp; exact hp
    have hs := whiteGoEInvol_sound (tauBoard s) hf
    have hm := whiteGoEInvol_preserves_meta (tauBoard s)
    unfold goeInvolution; rw [hstm]
    let u := whiteGoEInvol (tauBoard s)
    have hustm : u.stm = .white := hm.2.2.trans hstm
    have huL : C0Legal u := by
      refine ⟨hs.1.1, ?_, ?_⟩
      · rw [hs.2.1, hustm]
        have hpar := hT.1.2.1
        have hts : (tauBoard s).stm = .white := hstm
        rw [hts] at hpar; exact hpar
      · unfold C0CheckOk; rw [hustm]
        exact ⟨hs.1.2.1.1, hs.1.2.1.2.1, fun ⟨h1, _⟩ => by rw [hs.1.2.1.2.2.1] at h1; cases h1⟩
    have hTu := C0Legal_checkFree_tauBoard u ⟨huL, hs.1.2.1⟩
    have hp' : hasPredInC0 (tauBoard u) = false := by
      unfold hasPredInC0; have hst : (tauBoard u).stm = .white := hustm
      rw [hst, tauBoard_invol]; exact hs.1.2.2
    have hwc : (tauBoard u).wK.card = s.wK.card := by
      unfold tauBoard; dsimp only
      rw [KnightSet.card_flipRank, hm.2.1]
      exact KnightSet.card_flipRank s.wK
    have hbc : (tauBoard u).bK.card = s.bK.card := by
      unfold tauBoard; dsimp only
      rw [KnightSet.card_flipRank, hm.1]
      exact KnightSet.card_flipRank s.bK
    have hne : tauBoard u ≠ s := by
      intro hEq
      have h1 := congrArg tauBoard hEq
      rw [tauBoard_invol] at h1
      exact hs.2.2 h1
    exact ⟨⟨hTu.1, hp'⟩, hustm, hwc, hbc, hne⟩

/-- **BTM GoE Evenness (`c0_goe_btm_even`):** The BTM depth-1 GoE slice (`464` states) is strictly EVEN. -/
theorem c0_goe_btm_even :
    cardP finiteTypeC0State (fun s => C0IsGoE s ∧ s.stm = .black) % 2 = 0 := by
  apply even_of_exists_two_mul
  apply cardP_even_of_involution_no_fix finiteTypeC0State _ goeInvolution goeInvolution_invol
  · intro s ⟨hg, hst⟩
    have hs := goeInvolution_sound s hg
    exact ⟨hs.1, hs.2.1.trans hst⟩
  · intro s ⟨hg, _⟩; exact (goeInvolution_sound s hg).2.2.2.2

/-- **WTM GoE Evenness (`c0_goe_wtm_even`):** The WTM depth-1 GoE slice (`466` states) is strictly EVEN. -/
theorem c0_goe_wtm_even :
    cardP finiteTypeC0State (fun s => C0IsGoE s ∧ s.stm = .white) % 2 = 0 := by
  apply even_of_exists_two_mul
  apply cardP_even_of_involution_no_fix finiteTypeC0State _ goeInvolution goeInvolution_invol
  · intro s ⟨hg, hst⟩
    have hs := goeInvolution_sound s hg
    exact ⟨hs.1, hs.2.1.trans hst⟩
  · intro s ⟨hg, _⟩; exact (goeInvolution_sound s hg).2.2.2.2

/-- **Total Depth-1 GoE Evenness (`c0_goe_even_total`):** ALL `930` depth-1 GoE states cancel mod 2 (`% 2 = 0`). -/
theorem c0_goe_even_total :
    cardP finiteTypeC0State C0IsGoE % 2 = 0 := by
  apply even_of_exists_two_mul
  apply cardP_even_of_involution_no_fix finiteTypeC0State _ goeInvolution goeInvolution_invol
  · intro s hg; exact (goeInvolution_sound s hg).1
  · intro s hg; exact (goeInvolution_sound s hg).2.2.2.2

/-- Every individual `(stm, wN, bN)` GoE slice is strictly EVEN (`% 2 = 0`). -/
theorem c0_goe_stm_card_even (stm : Color) (a b : Nat) :
    cardP finiteTypeC0State (fun s => C0IsGoE s ∧ s.stm = stm ∧ s.wK.card = a ∧ s.bK.card = b) % 2 = 0 := by
  apply even_of_exists_two_mul
  apply cardP_even_of_involution_no_fix finiteTypeC0State _ goeInvolution goeInvolution_invol
  · intro s ⟨hg, hst, hw, hb⟩
    have hs := goeInvolution_sound s hg
    exact ⟨hs.1, hs.2.1.trans hst, hs.2.2.1.trans hw, hs.2.2.2.1.trans hb⟩
  · intro s ⟨hg, _⟩; exact (goeInvolution_sound s hg).2.2.2.2

private theorem cardP_sub_even_mod2_iff {α : Type} (F : FiniteType α)
    (R S G : α → Prop) [DecidablePred R] [DecidablePred S] [DecidablePred G]
    (hSub : ∀ x, G x → S x)
    (hIff : ∀ x, R x ↔ (S x ∧ ¬ G x))
    (hEven : cardP F G % 2 = 0) :
    cardP F R % 2 = cardP F S % 2 := by
  have hEq : cardP F R = cardP F (fun x => S x ∧ ¬ G x) := cardP_congr_iff F hIff
  rw [hEq]
  exact cardP_sub_even_mod2 F S G hSub hEven

/-- **Modeled Reachable BTM Slice Is Strictly EVEN (`c0_reach_btm_even`):**
    Accounting explicitly for depth-1 GoE subtraction, `|C0ReachModel ∩ {stm = black}| % 2 = 0`! -/
theorem c0_reach_btm_even :
    cardP finiteTypeC0State (fun s => C0ReachModel s ∧ s.stm = .black) % 2 = 0 := by
  have hsub := cardP_sub_even_mod2_iff finiteTypeC0State
    (fun s => C0ReachModel s ∧ s.stm = .black)
    (fun s => C0Legal s ∧ s.stm = .black)
    (fun s => C0IsGoE s ∧ s.stm = .black)
    (fun _ ⟨hg, hst⟩ => ⟨hg.1, hst⟩)
    (fun s => ⟨fun ⟨⟨hL, hng⟩, hst⟩ => ⟨⟨hL, hst⟩, fun ⟨hg, _⟩ => hng hg⟩,
               fun ⟨⟨hL, hst⟩, hng⟩ => ⟨⟨hL, fun hg => hng ⟨hg, hst⟩⟩, hst⟩⟩)
    c0_goe_btm_even
  exact hsub.trans c0_legal_btm_even

/-- **Modeled Reachable `(wN, bN) ≠ (2, 2)` WTM Slices Are ALL Strictly EVEN (`c0_reach_wtm_ne_22_even`):**
    Accounting explicitly for depth-1 GoE subtraction, EVERY `(a, b) ≠ (2, 2)` WTM slice is strictly EVEN! -/
theorem c0_reach_wtm_ne_22_even (a b : Nat) (hne : (a, b) ≠ (2, 2)) :
    cardP finiteTypeC0State
      (fun s => C0ReachModel s ∧ s.stm = .white ∧ s.wK.card = a ∧ s.bK.card = b) % 2 = 0 := by
  have hsub := cardP_sub_even_mod2_iff finiteTypeC0State
    (fun s => C0ReachModel s ∧ s.stm = .white ∧ s.wK.card = a ∧ s.bK.card = b)
    (fun s => C0Legal s ∧ s.stm = .white ∧ s.wK.card = a ∧ s.bK.card = b)
    (fun s => C0IsGoE s ∧ s.stm = .white ∧ s.wK.card = a ∧ s.bK.card = b)
    (fun _ ⟨hg, hst, hw, hb⟩ => ⟨hg.1, hst, hw, hb⟩)
    (fun s => ⟨fun ⟨⟨hL, hng⟩, hst, hw, hb⟩ => ⟨⟨hL, hst, hw, hb⟩, fun ⟨hg, _⟩ => hng hg⟩,
               fun ⟨⟨hL, hst, hw, hb⟩, hng⟩ => ⟨⟨hL, fun hg => hng ⟨hg, hst, hw, hb⟩⟩, hst, hw, hb⟩⟩)
    (c0_goe_stm_card_even .white a b)
  exact hsub.trans (c0_legal_wtm_ne_22_even a b hne)

/-- **MASTER THEOREM (`c0_w1_parity_odd`):**
    The exact cardinality of the modeled `C_0^{W1}` reachable set `C0ReachModel` (combinatorial
    `C_0^{W1}` cage `C0Legal` explicitly minus all depth-1 Garden-of-Eden states `C0IsGoE`) is
    **STRICTLY ODD (`≡ 1 mod 2`)**:
    `cardP finiteTypeC0State C0ReachModel % 2 = 1`!

    Proved unconditionally in pure Lean 4 core (`0 sorry`, `0 admit`, `0 custom axioms`,
    `0 native_decide`, `0 Classical.choice`) by combining `c0_legal_parity_odd` (collapse via
    `I3, I8, I6, I4, I5, I7` to the unique survivor `uStarW1`) with `c0_goe_even_total`
    (annihilation of all depth-1 GoE states via the 4-stage fixed-point-free involution `goeInvolution`). -/
theorem c0_w1_parity_odd :
    cardP finiteTypeC0State C0ReachModel % 2 = 1 := by
  have hsub := cardP_sub_even_mod2_iff finiteTypeC0State C0ReachModel C0Legal C0IsGoE
    (fun _ h => h.1) (fun _ => Iff.rfl) c0_goe_even_total
  exact hsub.trans c0_legal_parity_odd

/-!
### Section 7: Concrete `Checkmate.Chess.Board` Realization of `uStarW1` & Non-Vacuity Witness
-/

/-- Concrete 8×8 `Checkmate.Chess.Board` for the unique surviving position `uStarW1` (`V10` §5):
    FEN `r1bk1b1r/1pppppp1/p1n1n2p/8/8/P1N1N2P/1PPPPPP1/R1BK1B1R w - -`. -/
def uStarW1Board : Board where
  r0 := ⟨some .wr, none,     some .wb, some .wk, none,     some .wb, none,     some .wr⟩
  r1 := ⟨none,     some .wp, some .wp, some .wp, some .wp, some .wp, some .wp, none⟩
  r2 := ⟨some .wp, none,     some .wn, none,     some .wn, none,     none,     some .wp⟩
  r3 := Row.empty
  r4 := Row.empty
  r5 := ⟨some .bp, none,     some .bn, none,     some .bn, none,     none,     some .bp⟩
  r6 := ⟨none,     some .bp, some .bp, some .bp, some .bp, some .bp, some .bp, none⟩
  r7 := ⟨some .br, none,     some .bb, some .bk, none,     some .bb, none,     some .br⟩

/-- Exact concrete board verification for `uStarW1Board`:
    1. Strictly vertical-mirror symmetric (`uStarW1Board.mirror = uStarW1Board`),
    2. Neither king is in check under `Checkmate.Chess.Attacks.inCheck`,
    3. Exact 64-square occupancy & knight-set correspondence with the formal state `uStarW1`,
    4. `uStarW1` is legal, has a depth-1 predecessor in `C_0^{W1}`, and belongs to `C0ReachModel`! -/
theorem uStarW1_concrete_verified :
    uStarW1Board.mirror = uStarW1Board ∧
    inCheck uStarW1Board .white = false ∧
    inCheck uStarW1Board .black = false ∧
    (∀ sq : Sq, (uStarW1Board.get sq).isSome = (frameOcc uStarW1.fr sq || uStarW1.wK.mem sq || uStarW1.bK.mem sq)) ∧
    (∀ sq : Sq, (uStarW1Board.get sq == some .wn) = uStarW1.wK.mem sq) ∧
    (∀ sq : Sq, (uStarW1Board.get sq == some .bn) = uStarW1.bK.mem sq) ∧
    C0Legal uStarW1 ∧ hasPredInC0 uStarW1 = true ∧ C0ReachModel uStarW1 := by
  have hMir : uStarW1Board.mirror = uStarW1Board := rfl
  have hChkW : inCheck uStarW1Board .white = false := by decide
  have hChkB : inCheck uStarW1Board .black = false := by decide
  have hOcc : ∀ sq : Sq,
      (uStarW1Board.get sq).isSome = (frameOcc uStarW1.fr sq || uStarW1.wK.mem sq || uStarW1.bK.mem sq) := by
    decide
  have hWN : ∀ sq : Sq, (uStarW1Board.get sq == some .wn) = uStarW1.wK.mem sq := by decide
  have hBN : ∀ sq : Sq, (uStarW1Board.get sq == some .bn) = uStarW1.bK.mem sq := by decide
  have hL : C0Legal uStarW1 := (C0Core75_sound uStarW1 ⟨rfl, rfl, rfl, rfl, rfl, rfl, rfl, rfl⟩).1
  have hPred : hasPredInC0 uStarW1 = true := by decide
  have hReach : C0ReachModel uStarW1 := ⟨hL, fun hg => by have h2 := hg.2; rw [hPred] at h2; cases h2⟩
  exact ⟨hMir, hChkW, hChkB, hOcc, hWN, hBN, hL, hPred, hReach⟩

/-! #### Concrete Non-Vacuity `SymGameGraph` Witness Connecting `VampireParity` & `InvolutionTower` -/

/-- Concrete 12-state symmetric game graph modeling the irreducible 5-frame vampire core
    (`uStarW1, F1, F2, F3, F4`, paired with their 5 unreachable `τ`-mirrors plus a reachable
    paired 2-cycle `pairW ↔ pairB`): proves non-vacuity of `card_reachable_mod2_eq_vampires_mod2_of_turn`
    composed with `InvolutionTower` (`|Reach| = 7 ≡ 1`, `|Vampire| = 5 ≡ 1`, `I7` collapses `5 → 1`)! -/
inductive C0W1WitnessNode where
  | pairW | pairB
  | vamp (c : CoreFrame5)
  | mirrorVamp (c : CoreFrame5)
  deriving DecidableEq, Repr

private def c0w1WitnessTau : C0W1WitnessNode → C0W1WitnessNode
  | .pairW => .pairB
  | .pairB => .pairW
  | .vamp c => .mirrorVamp c
  | .mirrorVamp c => .vamp c

private def c0w1WitnessTurn : C0W1WitnessNode → Color
  | .pairW => .white
  | .pairB => .black
  | .vamp _ => .white
  | .mirrorVamp _ => .black

private def c0w1WitnessEdge (u v : C0W1WitnessNode) : Prop :=
  match u with
  | .pairW => match v with | .pairB => True | .pairW => False | .vamp _ => False | .mirrorVamp _ => False
  | .pairB => match v with | .pairW => True | .pairB => False | .vamp _ => False | .mirrorVamp _ => False
  | .vamp c =>
    match c with
    | .uStarW1 => match v with | .pairW => True | .vamp _ => True | .pairB => False | .mirrorVamp _ => False
    | .F1 | .F2 | .F3 | .F4 => False
  | .mirrorVamp c =>
    match c with
    | .uStarW1 => match v with | .pairB => True | .mirrorVamp _ => True | .pairW => False | .vamp _ => False
    | .F1 | .F2 | .F3 | .F4 => False

def c0w1WitnessGraph : SymGameGraph C0W1WitnessNode where
  Edge := c0w1WitnessEdge
  s0 := .vamp .uStarW1
  tau := c0w1WitnessTau
  tau_invol := fun v => by cases v <;> rfl
  tau_edge := fun {u v} h => by
    cases u with
    | pairW => cases v <;> exact h
    | pairB => cases v <;> exact h
    | vamp c => cases c <;> cases v <;> exact h
    | mirrorVamp c => cases c <;> cases v <;> exact h
  isMateW := fun _ => False
  isMateB := fun _ => False
  mate_disjoint := fun _ h => h.1
  tau_mateW := fun _ => Iff.rfl

def finiteTypeC0W1Witness : FiniteType C0W1WitnessNode where
  elems := [.pairW, .pairB,
            .vamp .uStarW1, .vamp .F1, .vamp .F2, .vamp .F3, .vamp .F4,
            .mirrorVamp .uStarW1, .mirrorVamp .F1, .mirrorVamp .F2, .mirrorVamp .F3, .mirrorVamp .F4]
  nodup := by decide
  complete := fun v => by
    cases v with
    | pairW => decide
    | pairB => decide
    | vamp c => cases c <;> decide
    | mirrorVamp c => cases c <;> decide

private theorem c0w1Witness_reach_iff (v : C0W1WitnessNode) :
    c0w1WitnessGraph.Reach c0w1WitnessGraph.s0 v ↔
      (v = .pairW ∨ v = .pairB ∨ ∃ c : CoreFrame5, v = .vamp c) := by
  constructor
  · rintro ⟨w⟩
    have hinv : ∀ {u x : C0W1WitnessNode}, c0w1WitnessGraph.Walk u x →
        (u = .pairW ∨ u = .pairB ∨ ∃ c : CoreFrame5, u = .vamp c) →
        (x = .pairW ∨ x = .pairB ∨ ∃ c : CoreFrame5, x = .vamp c) := by
      intro u x wk
      induction wk with
      | nil _ => intro hu; exact hu
      | cons hstep _ ih =>
        rename_i a b c _
        intro hu
        apply ih
        rcases hu with rfl | rfl | ⟨cf, rfl⟩
        · cases b with
          | pairB => exact Or.inr (Or.inl rfl)
          | pairW | vamp _ | mirrorVamp _ => cases hstep
        · cases b with
          | pairW => exact Or.inl rfl
          | pairB | vamp _ | mirrorVamp _ => cases hstep
        · cases cf with
          | uStarW1 =>
            cases b with
            | pairW => exact Or.inl rfl
            | vamp cf' => exact Or.inr (Or.inr ⟨cf', rfl⟩)
            | pairB | mirrorVamp _ => cases hstep
          | F1 | F2 | F3 | F4 => cases b <;> cases hstep
    exact hinv w (Or.inr (Or.inr ⟨.uStarW1, rfl⟩))
  · rintro (rfl | rfl | ⟨c, rfl⟩)
    · exact c0w1WitnessGraph.reach_step (u := .vamp .uStarW1) (v := .pairW) trivial
    · exact c0w1WitnessGraph.reach_trans
        (c0w1WitnessGraph.reach_step (u := .vamp .uStarW1) (v := .pairW) trivial)
        (c0w1WitnessGraph.reach_step (u := .pairW) (v := .pairB) trivial)
    · exact c0w1WitnessGraph.reach_step (u := .vamp .uStarW1) (v := .vamp c) trivial

private def c0w1WitnessReachBool : C0W1WitnessNode → Bool
  | .pairW => true
  | .pairB => true
  | .vamp _ => true
  | .mirrorVamp _ => false

private instance instDecidableC0W1WitnessReach :
    DecidablePred (c0w1WitnessGraph.Reach c0w1WitnessGraph.s0) := fun v =>
  if h : c0w1WitnessReachBool v = true then
    isTrue ((c0w1Witness_reach_iff v).mpr (by
      cases v with
      | pairW => exact Or.inl rfl
      | pairB => exact Or.inr (Or.inl rfl)
      | vamp c => exact Or.inr (Or.inr ⟨c, rfl⟩)
      | mirrorVamp _ => cases h))
  else
    isFalse (fun hr => by
      rcases (c0w1Witness_reach_iff v).mp hr with rfl | rfl | ⟨_, rfl⟩ <;> exact h rfl)

private def c0w1WitnessI7 : Invol C0W1WitnessNode where
  fn := fun v => match v with
    | .pairW => .pairW
    | .pairB => .pairB
    | .vamp c => .vamp (coreFrame5InvI7 c)
    | .mirrorVamp c => .mirrorVamp (coreFrame5InvI7 c)
  invol := fun v => by
    cases v with
    | pairW => rfl
    | pairB => rfl
    | vamp c => cases c <;> rfl
    | mirrorVamp c => cases c <;> rfl

/-- **Concrete Non-Vacuity Theorem (`c0_w1_symGameGraph_nonvacuity`):**
    Simultaneously instantiates `Checkmate.VampireParity.card_reachable_mod2_eq_vampires_mod2_of_turn`
    and `Checkmate.VampireInvolutionTower.cardP_mod2_eq_one_of_unique_towerFix` on the 12-state
    witness `c0w1WitnessGraph`:
    - `|Reach| = 7` (ODD), `|Vampire| = 5` (ODD),
    - `|Reach| % 2 = |Vampire| % 2 = 1`,
    - The `I7` involution tower `[c0w1WitnessI7]` collapses `Vampire` (`5`) to the **UNIQUE**
      fixed point `.vamp .uStarW1` (`1`)! -/
theorem c0_w1_symGameGraph_nonvacuity :
    cardP finiteTypeC0W1Witness (c0w1WitnessGraph.Reach c0w1WitnessGraph.s0) = 7 ∧
    cardP finiteTypeC0W1Witness (Vampire c0w1WitnessGraph) = 5 ∧
    cardP finiteTypeC0W1Witness (c0w1WitnessGraph.Reach c0w1WitnessGraph.s0) % 2 =
      cardP finiteTypeC0W1Witness (Vampire c0w1WitnessGraph) % 2 ∧
    cardP finiteTypeC0W1Witness (c0w1WitnessGraph.Reach c0w1WitnessGraph.s0) % 2 = 1 ∧
    (∀ v, towerFix [c0w1WitnessI7] (Vampire c0w1WitnessGraph) v ↔ v = .vamp .uStarW1) := by
  have hturn : ∀ v, c0w1WitnessTurn (c0w1WitnessGraph.tau v) = (c0w1WitnessTurn v).flip := fun v => by
    cases v <;> rfl
  have hPar := card_reachable_mod2_eq_vampires_mod2_of_turn c0w1WitnessGraph finiteTypeC0W1Witness
    c0w1WitnessTurn hturn
  have hVampIff : ∀ v, Vampire c0w1WitnessGraph v ↔ ∃ c : CoreFrame5, v = .vamp c := fun v => by
    unfold Vampire
    rw [c0w1Witness_reach_iff v, c0w1Witness_reach_iff (c0w1WitnessGraph.tau v)]
    cases v with
    | pairW => exact ⟨(fun ⟨_, h⟩ => absurd (Or.inr (Or.inl rfl)) h), (fun ⟨_, h⟩ => by cases h)⟩
    | pairB => exact ⟨(fun ⟨_, h⟩ => absurd (Or.inl rfl) h), (fun ⟨_, h⟩ => by cases h)⟩
    | vamp c =>
      exact ⟨(fun _ => ⟨c, rfl⟩), (fun _ => ⟨Or.inr (Or.inr ⟨c, rfl⟩), fun h => by
        rcases h with h | h | ⟨_, h⟩ <;> cases h⟩)⟩
    | mirrorVamp c =>
      exact ⟨(fun ⟨h, _⟩ => by rcases h with h | h | ⟨_, h⟩ <;> cases h), (fun ⟨_, h⟩ => by cases h)⟩
  have hPres : TowerPreserves [c0w1WitnessI7] (Vampire c0w1WitnessGraph) := by
    refine ⟨fun v hv => ?_, trivial⟩
    rcases (hVampIff v).mp hv with ⟨c, rfl⟩
    exact (hVampIff _).mpr ⟨coreFrame5InvI7 c, rfl⟩
  have hUniq : ∀ v, towerFix [c0w1WitnessI7] (Vampire c0w1WitnessGraph) v ↔ v = .vamp .uStarW1 := by
    intro v
    rw [towerFix_iff]
    constructor
    · rintro ⟨hv, hall⟩
      rcases (hVampIff v).mp hv with ⟨c, rfl⟩
      have hfix := hall c0w1WitnessI7 (List.Mem.head _)
      cases c <;> first | rfl | cases hfix
    · rintro rfl
      refine ⟨(hVampIff _).mpr ⟨.uStarW1, rfl⟩, fun σ hm => ?_⟩
      cases hm with
      | head => rfl
      | tail _ hm => cases hm
  have hOddV : cardP finiteTypeC0W1Witness (Vampire c0w1WitnessGraph) % 2 = 1 :=
    cardP_mod2_eq_one_of_unique_towerFix finiteTypeC0W1Witness [c0w1WitnessI7]
      (Vampire c0w1WitnessGraph) hPres (.vamp .uStarW1) hUniq
  have hCardR : cardP finiteTypeC0W1Witness (c0w1WitnessGraph.Reach c0w1WitnessGraph.s0) = 7 := by decide
  have hCardV : cardP finiteTypeC0W1Witness (Vampire c0w1WitnessGraph) = 5 := by decide
  exact ⟨hCardR, hCardV, hPar, hPar.trans hOddV, hUniq⟩

end VampireInvolutionTower
end Checkmate

