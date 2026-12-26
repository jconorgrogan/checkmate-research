import Checkmate.Chess.Rules

namespace Checkmate.Chess.C13

inductive Plays : FidePos → List RichMove → FidePos → Prop
  | nil (x) : Plays x [] x
  | cons {x y z m ms} : LegalMoveStep x m y → Plays y ms z → Plays x (m :: ms) z

variable {x y z : FidePos} {ms ns : List RichMove}

theorem Plays.append (a : Plays x ms y) (b : Plays y ns z) : Plays x (ms ++ ns) z := by
  induction a with
  | nil => exact b
  | cons e _ ih => exact .cons e (ih b)

theorem Plays.mirror (a : Plays x ms y) : Plays (tau x) (ms.map RichMove.mirror) (tau y) := by
  induction a with
  | nil => exact .nil _
  | cons e _ ih => exact .cons (tau_legalMoveStep e) ih

def C_used : List RichMove → Rights
  | [] => .empty
  | m :: l => m.usedRights.union (C_used l)

theorem used_append (l r : List RichMove) : C_used (l ++ r) = (C_used l).union (C_used r) := by
  induction l with
  | nil => simp [C_used]
  | cons m l ih => simp only [List.cons_append, C_used, ih, Rights.union_assoc]

def mask (p : FidePos) (c : Rights) : FidePos := {p with rights := p.rights.inter c}

theorem Plays.restrict (a : Plays x ms y) (c : Rights) (h : C_used ms ≤ c) :
    Plays (mask x c) ms (mask y c) := by
  induction a with
  | nil => exact .nil _
  | @cons p q t m l e _ ih =>
    have hr : m.usedRights ≤ p.rights ∧ q.rights = p.rights.inter m.keepMask :=
      fideChessRules.step_rights e
    have hs : m.usedRights ≤ (mask p c).rights :=
      Rights.sub_inter hr.1 (Rights.sub_trans (Rights.sub_union_left _ _) h)
    refine .cons (y := mask q c) ?_ (ih (Rights.sub_trans (Rights.sub_union_right _ _) h))
    have a' : LegalMoveStep (mask p c) m {q with rights := (mask p c).rights.inter m.keepMask} :=
      fideChessRules.step_transfer e rfl rfl hs (fun _ => rfl)
    unfold mask at *
    dsimp only at a' ⊢
    rw [hr.2, Rights.inter_assoc, Rights.inter_comm m.keepMask, ← Rights.inter_assoc]
    exact a'

def initial (r : Rights) : FidePos := {startPos with rights := r}

inductive Bit where
  | K | Q | k | q
  deriving DecidableEq

def bit : Bit → Rights
  | .K => ⟨true,false,false,false⟩
  | .Q => ⟨false,true,false,false⟩
  | .k => ⟨false,false,true,false⟩
  | .q => ⟨false,false,false,true⟩

open Sq
private def n (s t : Sq) := RichMove.normal s t .knight false
private def r (s t : Sq) := RichMove.normal s t .rook false

def S8 : Bit → List RichMove
  | .K => [n g1 f3,n g8 f6,r h1 g1,n f6 g8,r g1 h1,n g8 f6,n f3 g1,n f6 g8]
  | .Q => [n b1 c3,n b8 c6,r a1 b1,n c6 b8,r b1 a1,n b8 c6,n c3 b1,n c6 b8]
  | .k => [n g1 f3,n g8 f6,n f3 g1,r h8 g8,n g1 f3,r g8 h8,n f3 g1,n f6 g8]
  | .q => [n b1 c3,n b8 c6,n c3 b1,r a8 b8,n b1 c3,r b8 a8,n c3 b1,n c6 b8]

def run (p : FidePos) : List RichMove → Option FidePos
  | [] => some p
  | m :: l => if isLegalMove p m then run (applyMove p m) l else none

theorem run_sound (h : run x ms = some y) : Plays x ms y := by
  induction ms generalizing x with
  | nil => simp only [run, Option.some.injEq] at h; exact h ▸ Plays.nil x
  | cons m l ih =>
    rw [run] at h
    split at h
    · exact .cons ⟨by assumption, rfl⟩ (ih h)
    · contradiction

theorem S8_start (b : Bit) : Plays startPos (S8 b) (initial (Rights.all.diff (bit b))) := by
  apply run_sound
  cases b <;> decide +kernel

theorem S8_data (b : Bit) :
    (S8 b).length = 8 ∧ C_used (S8 b) = .empty ∧ (S8 b).any RichMove.isReset = false := by
  cases b <;> decide

theorem S8_any (b : Bit) (c : Rights) : Plays (initial c) (S8 b) (initial (c.diff (bit b))) := by
  have a := (S8_start b).restrict c (by rw [(S8_data b).2.1]; exact Rights.empty_sub _)
  have e : mask (initial (Rights.all.diff (bit b))) c = initial (c.diff (bit b)) := by
    unfold mask initial
    dsimp only
    rw [Rights.inter_comm]
    cases c; rfl
  rw [e] at a
  exact a

theorem S8_tau (b : Bit) (c : Rights) :
    Plays (tau (initial c)) ((S8 b).map RichMove.mirror) (tau (initial (c.diff (bit b)))) :=
  (S8_any b c).mirror

def strips (bs : List Bit) := bs.flatMap S8
def eraseBits (c : Rights) (bs : List Bit) := bs.foldl (fun a b => a.diff (bit b)) c

theorem strip_any_order (bs : List Bit) (c : Rights) :
    Plays (initial c) (strips bs) (initial (eraseBits c bs)) := by
  induction bs generalizing c with
  | nil => exact .nil _
  | cons b bs ih => exact (S8_any b c).append (ih _)

def deleted (c : Rights) : List Bit :=
  [.K, .Q, .k, .q].filter (fun b => !(decide (bit b ≤ c)))

def V9 (c : Rights) := strips (deleted c)

theorem V9_start (c : Rights) : Plays startPos (V9 c) (initial c) := by
  have e : eraseBits .all (deleted c) = c := by
    obtain ⟨a,b,d,f⟩ := c
    cases a <;> cases b <;> cases d <;> cases f <;> decide
  have h := strip_any_order (deleted c) .all
  rw [e] at h
  exact h

theorem V9_tau (c : Rights) :
    Plays (tau startPos) ((V9 c).map RichMove.mirror) (tau (initial c)) :=
  (V9_start c).mirror

theorem V9_data (c : Rights) :
    (V9 c).length = 8 * (deleted c).length ∧ C_used (V9 c) = .empty ∧
    (V9 c).any RichMove.isReset = false := by
  unfold V9 strips
  generalize deleted c = bs
  induction bs with
  | nil => decide
  | cons b bs ih =>
    obtain ⟨hl,hu,hr⟩ := S8_data b
    simp only [List.flatMap_cons, List.length_append, hl, ih.1, List.length_cons,
      used_append, hu, ih.2.1, Rights.union_empty_left, List.any_append, hr, ih.2.2,
      Bool.false_or, and_self, Nat.mul_succ, Nat.add_comm]

def endClock (clock : Nat) (l : List RichMove) :=
  l.foldl (fun k (m : RichMove) => fideChessRules.stepClock m k) clock

theorem quiet_clock (l : List RichMove) (hq : l.any RichMove.isReset = false) (k : Nat) :
    endClock k l = k + l.length := by
  unfold endClock
  induction l generalizing k with
  | nil => rfl
  | cons m l ih =>
    rw [List.any_cons,Bool.or_eq_false_iff] at hq
    have step : fideChessRules.stepClock m k = k + 1 := by
      change (if m.isReset then 0 else k + 1) = k + 1
      rw [hq.1]; rfl
    rw [List.foldl_cons,step,ih hq.2,List.length_cons,Nat.add_assoc,Nat.add_comm 1]

theorem V9_clock (c : Rights) (k : Nat) : endClock k (V9 c) = k + 8 * (deleted c).length := by
  rw [quiet_clock _ (V9_data c).2.2, (V9_data c).1]

end Checkmate.Chess.C13
