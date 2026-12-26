import Checkmate.Trajectory
import Checkmate.Chess960Parity

namespace Checkmate.Chess.C13

abbrev Key := Board × Color
def project (x : FidePos) : Key := (x.placement,x.turn)
def rev (k : Key) : Key := (k.1.mirror,k.2.flip)

theorem rev_invol (k : Key) : rev (rev k) = k := by simp [rev]
theorem rev_free (k : Key) : rev k ≠ k := fun h => Color.flip_ne _ (congrArg Prod.snd h)
theorem project_tau (x : FidePos) : project (tau x) = rev (project x) := rfl
theorem mask_tau (x : FidePos) : (tau x).rights = x.rights.mirror ∧
    (tau x).rights.mirror = x.rights := ⟨rfl, Rights.mirror_mirror _⟩

def Reach (s x : FidePos) := ∃ l, Plays s l x
def R (k : Key) := ∃ x, Reach startPos x ∧ project x = k
def Mate (k : Key) := ∃ x, Reach startPos x ∧ project x = k ∧ isCheckmate x = true

def P (c : Rights) (x : FidePos) :=
  x.rights = c ∧ Reach startPos x ∧ Reach (tau startPos) x
def U (c : Rights) (x : FidePos) :=
  x.rights = c ∧ Reach startPos x ∧ ¬ Reach (tau startPos) x
def NoPrior (x : FidePos) := ∃ l, Plays startPos l x ∧ C_used l = .empty
def U_nc (c : Rights) (x : FidePos) := U c x ∧ NoPrior x
abbrev P0 := P .empty
abbrev U0leg := U .empty

variable {x y z : FidePos} {l : List RichMove}

theorem Reach.follow (h : Reach x y) (w : Plays y l z) : Reach x z := by
  obtain ⟨_,a⟩ := h
  exact ⟨_,a.append w⟩

theorem Reach.mirror (h : Reach x y) : Reach (tau x) (tau y) := by
  obtain ⟨_,a⟩ := h
  exact ⟨_,a.mirror⟩

theorem reach_black (x : FidePos) : Reach (tau startPos) x ↔ Reach startPos (tau x) := by
  constructor <;> intro h <;> have a := h.mirror <;> rwa [tau_involutive] at a

theorem reach_zero (h : Reach startPos x) : Reach startPos (setCR x .empty) := by
  obtain ⟨_,w⟩ := h
  exact ⟨_,(trajectory_reduction w).2.2.2.2⟩

theorem reach_zero_black (h : Reach (tau startPos) x) : Reach (tau startPos) (setCR x .empty) :=
  (reach_black _).mpr (reach_zero ((reach_black x).mp h))

theorem mate_zero (h : isCheckmate x = true) : isCheckmate (setCR x .empty) = true :=
  fideChessRules.mate_transfer h rfl rfl rfl

private def graph (s : FidePos) := {fideSymGameGraph with s0 := s}
private def edge (x y : FidePos) := (legalMoves x).any (fun m => decide (y = applyMove x m))

private theorem edge_spec (s x y : FidePos) : edge x y = true ↔ (graph s).Edge x y := by
  change _ ↔ LegalStep x y
  simp only [edge, List.any_eq_true, decide_eq_true_eq, mem_legalMoves_iff, LegalStep, LegalMoveStep]

private theorem reach_spec (root s x : FidePos) : (graph root).Reach s x ↔ Reach s x := by
  constructor
  · rintro ⟨w⟩
    induction w with
    | nil => exact ⟨[],.nil _⟩
    | cons h _ ih =>
      obtain ⟨m,e⟩ := (show LegalStep _ _ from h)
      obtain ⟨_,a⟩ := ih
      exact ⟨_,.cons e a⟩
  · rintro ⟨_,w⟩
    induction w with
    | nil => exact ⟨.nil _⟩
    | cons e _ ih => obtain ⟨a⟩ := ih; exact ⟨.cons (show LegalStep _ _ from ⟨_,e⟩) a⟩

instance decReach (s x : FidePos) : Decidable (Reach s x) :=
  @decidable_of_iff _ _ (reach_spec s s x) (Chess960Parity.decidableReachOfFinite (graph s)
    finiteTypeFidePos edge (edge_spec s) x)

def finiteExists {α : Type} (F : FiniteType α) (p : α → Prop) [DecidablePred p] :
    Decidable (∃ a, p a) := by
  apply decidable_of_iff (F.elems.any (fun a => decide (p a)) = true)
  simp only [List.any_eq_true, decide_eq_true_eq]
  exact ⟨fun ⟨a,_,h⟩ => ⟨a,h⟩, fun ⟨a,h⟩ => ⟨a,F.complete a,h⟩⟩

instance decR (k : Key) : Decidable (R k) :=
  finiteExists finiteTypeFidePos (fun x => Reach startPos x ∧ project x = k)
instance decMate (k : Key) : Decidable (Mate k) :=
  finiteExists finiteTypeFidePos (fun x => Reach startPos x ∧ project x = k ∧ isCheckmate x = true)
instance decU (c : Rights) (x : FidePos) : Decidable (U c x) := by unfold U; infer_instance

end Checkmate.Chess.C13
