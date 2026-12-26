import Checkmate.Branches

namespace Checkmate.Chess.C13
open Sq

def count (b : Board) (p : Piece) := (Sq.all.filter fun s => b.get s == some p).length

def wing (b : Board) (corner adj home push target : Sq) : Prop :=
  (b.get home = some .wp ∧ (b.get corner = some .wr ∨ b.get adj = some .wr)) ∨
  (b.get push = some .wp ∧
    (b.get corner = some .wr ∨ b.get adj = some .wr ∨ b.get home = some .wr)) ∨
  (b.get target = some .wp ∧ b.get adj = some .wr ∧
    (b.get corner = some .wn ∨ b.get corner = some .bn))

def seals (b : Board) := (if b.get b3 = some .wp then 1 else 0) +
  (if b.get g3 = some .wp then 1 else 0)

def freeSeat (v : Option Piece) := v = none ∨ v = some .wn ∨ v = some .bn
def seat (v : Option Piece) := freeSeat v ∨ v = some .wq

def wall (b : Board) :=
  b.get b2 = some .wp ∧ b.get c2 = some .wp ∧ b.get d2 = some .wp ∧
  b.get e2 = some .wp ∧ b.get f2 = some .wp ∧ b.get g2 = some .wp ∧
  b.get c1 = some .wb ∧ b.get f1 = some .wb ∧
  ((b.get e1 = some .wk ∧ seat (b.get d1)) ∨ (b.get d1 = some .wk ∧ freeSeat (b.get e1)))

def side (b : Board) :=
  wall b ∧ wing b a1 b1 a2 a3 b3 ∧ wing b h1 g1 h2 h3 g3 ∧
  count b .wp = 8 ∧ count b .wb = 2 ∧ count b .wr = 2 ∧
  count b .wq = (if b.get d1 = some .wq then 1 else 0) ∧
  count b .wn + seals b.mirror = 2 ∧
  (Sq.all.all fun s => decide (b.get s = some .wk → s = e1 ∨ s = d1)) = true

def noEP (b : Board) :=
  (Sq.all.all fun s => decide (s.rank = epFromRank .white → b.get s ≠ some .wp)) = true ∧
  (Sq.all.all fun s => decide (s.rank = epFromRank .black → b.get s ≠ some .bp)) = true

def C0W1 (x : FidePos) :=
  x.rights = .empty ∧ x.ep = none ∧ noEP x.placement ∧
  inCheck x.placement x.turn.flip = false ∧ side x.placement ∧ side x.placement.mirror

instance decWing (b : Board) (i j k l m : Sq) : Decidable (wing b i j k l m) := by unfold wing; infer_instance
instance decWall (b : Board) : Decidable (wall b) := by unfold wall seat freeSeat; infer_instance
instance decSide (b : Board) : Decidable (side b) := by unfold side; infer_instance
instance decCage (x : FidePos) : Decidable (C0W1 x) := by
  unfold C0W1 noEP
  infer_instance

theorem cage_start : C0W1 (initial .empty) := by decide +kernel

def HA_exit := ∀ x l, Plays (initial .empty) l x →
  (∀ u p q, l = p ++ q → Plays (initial .empty) p u → C0W1 u) →
  ∀ m y, LegalMoveStep x m y → ¬ C0W1 y → P0 y

theorem Plays.unique {x y z : FidePos} {l : List RichMove} (a : Plays x l y)
    (b : Plays x l z) : y = z := by
  induction a generalizing z with
  | nil => cases b; rfl
  | cons e _ ih =>
    cases b with
    | cons f w => rw [f.2,← e.2] at w; exact ih w

def Inside (l : List RichMove) := ∀ u p q, l = p ++ q → Plays (initial .empty) p u → C0W1 u

theorem inside_snoc {x y : FidePos} {l : List RichMove} {m : RichMove}
    (a : Inside l) (w : Plays (initial .empty) l x) (e : LegalMoveStep x m y)
    (cy : C0W1 y) : Inside (l ++ [m]) := by
  intro u p q h hw
  cases q with
  | nil =>
    rw [List.append_nil] at h
    subst p
    exact (w.append (.cons e (.nil _))).unique hw ▸ cy
  | cons b bs =>
    have ht := congrArg List.dropLast h
    rw [List.dropLast_append_of_ne_nil (by simp), List.dropLast_singleton,List.append_nil,
        List.dropLast_append_of_ne_nil (by simp)] at ht
    exact a u p _ ht hw

theorem cage_or_pair (a : HA_exit) {x : FidePos} (w : Reach (initial .empty) x) :
    C0W1 x ∨ Reach (tau startPos) x := by
  obtain ⟨l,w⟩ := w
  suffices ∀ s t ms, Plays s ms t → ∀ pre, Plays (initial .empty) pre s → Inside pre →
      C0W1 t ∨ Reach (tau startPos) t by
    apply this _ _ _ w [] (.nil _)
    intro u p q he hw
    have h := (List.append_eq_nil_iff.mp he.symm).1
    subst p
    cases hw
    exact cage_start
  intro s t ms path
  induction path with
  | nil s => exact fun pre h i => .inl (i s pre [] (List.append_nil _).symm h)
  | @cons p q t m ms e tail ih =>
    intro pre hw i
    by_cases cq : C0W1 q
    · exact ih _ (hw.append (.cons e (.nil _))) (inside_snoc i hw e cq)
    · have hp := a _ _ hw i m q e cq
      exact .inr (hp.2.2.follow tail)

theorem confined (a : HA_exit) (h : HB1) (g : HB2) {x : FidePos} (u : U0leg x) : C0W1 x :=
  (cage_or_pair a (zero_uncastled h g u)).resolve_right u.2.2

end Checkmate.Chess.C13
