/-
  Checkmate/Partition30p13p.lean

  Wave-3 Formalization of the Exact Finite 54-Shape Partition & 4-Quadrant
  Completeness Theorem for 30-Piece, 13-Pawn Checkmates (`30p/13p`):

    Q1 (t01: Interruption triple ∈ {a,b,c,d}, 25 shapes, 2,159 branches)
  ⊔ Q2 (t02: Interruption triple ∈ {e,f,g,h}, 20 shapes, 2,032 branches)
  ⊔ Q3 (t03: Home-diagonal pre-D, 27 home shapes, 208 templates)
  ⊔ Q4 (t04: Home-diagonal post-D, 27 home shapes, 43,428 / 43,069 branches)

  Key theorems proved (pure Lean 4 core, 0 `sorry`, 0 custom axioms, 0 `native_decide`):
  1. Exact 8-file chess geometry (`File`), valid `[0,0,2,2,2,2,2,3]` shape type
     (`Shape13`, `168 = 8 * C(7,2)` valid shapes), and constructive derivation
     of the 27 Home-Diagonal shapes (`A`: 23 third-file shapes ⊔ `B`: 4
     shifted-triple shapes, strictly disjoint, `23 + 4 = 27`) directly from the
     4 home diagonals `{(a,b), (f,e), (f,g), (h,g)}` (`Wing-Checks/Thirteen/rank13.py`).
  2. Exact encoding and kernel verification of all 54 shapes (`Shapes-13.csv`),
     their exact disjoint interruption partition (`25 + 20 = 45` shapes,
     `2,159 + 2,032 = 4,191` branches), exact 5-way disjoint Venn decomposition
     (`9` Home-only ⊔ `6` Home∩ABCD ⊔ `12` Home∩EFGH ⊔ `19` ABCD-only ⊔ `8` EFGH-only = `54`),
     exact inclusion-exclusion (`27 + 45 - 18 = 54`), exact `45 + 9 = 54` and
     `27 + 27 = 54` disjoint covers, and exact colored pawn-layout ceilings:
     `820,125,000` (27 Home) + `482,940,000` (19 ABCD-only) + `195,525,000`
     (8 EFGH-only) = `1,498,590,000`.
  3. Exact Flagship `(a, b, d)` characterization (exclusively in Q1, non-Home,
     20 branches, `18,900,000` layouts).
  4. Exact 4-Quadrant History Partition & Closure Completeness Theorem
     (`quadrant_partition_exhaustive_disjoint`, `every_30p13p_history_in_54_shapes`,
     `four_quadrant_closure_imp_full_30p13p_closure`,
     `four_quadrant_closure_imp_30p13p_colorEquality`): under explicit stated
     upstream reduction hypotheses (`Upstream30p13pReduction`), closing
     `Q1, Q2, Q3, Q4` strictly implies full `30p/13p` universal pairing,
     `W(30, 13) = B(30, 13)`, and `2 ∣ (W(30, 13) + B(30, 13))`!
  5. Partial Quadrant Elimination Corollaries (`partial_quadrant_eliminations`)
     and exact Q3 (`t03`) / Q4 (`t04`) ledger arithmetic cross-checks.
-/

import Checkmate.Symmetry

namespace Checkmate

namespace Partition30p13p

/-!
### Part 0: Pure-Core List & Boolean Reflection Helpers
-/

def sumNat : List Nat → Nat
  | [] => 0
  | a :: t => a + sumNat t

theorem length_flatMap_eq_sum {α β : Type} (l : List α) (f : α → List β) :
    (l.flatMap f).length = sumNat (l.map (fun x => (f x).length)) := by
  induction l with
  | nil => rfl
  | cons a t ih =>
    simp only [List.flatMap_cons, List.length_append, List.map_cons, sumNat, ih]

theorem filter_flatMap {α β : Type} (l : List α) (f : α → List β) (p : β → Bool) :
    (l.flatMap f).filter p = l.flatMap (fun x => (f x).filter p) := by
  induction l with
  | nil => rfl
  | cons a t ih =>
    simp only [List.flatMap_cons, List.filter_append, ih]

theorem nodup_flatMap_of_disjoint {α β : Type} (l : List α) (f : α → List β)
    (hnd : l.Nodup)
    (hinner : ∀ x ∈ l, (f x).Nodup)
    (hdisj : ∀ x ∈ l, ∀ y ∈ l, x ≠ y → ∀ b ∈ f x, b ∉ f y) :
    (l.flatMap f).Nodup := by
  induction l with
  | nil => exact List.nodup_nil
  | cons a t ih =>
    have ⟨ha_not, ht_nd⟩ := List.nodup_cons.mp hnd
    simp only [List.flatMap_cons]
    rw [List.nodup_append]
    refine ⟨hinner a (List.mem_cons_self ..), ?_, ?_⟩
    · exact ih ht_nd
        (fun x hx => hinner x (List.mem_cons_of_mem a hx))
        (fun x hx y hy hxy => hdisj x (List.mem_cons_of_mem a hx) y (List.mem_cons_of_mem a hy) hxy)
    · intro b hb c hc heq
      subst heq
      rcases List.mem_flatMap.mp hc with ⟨y, hy_mem, hb_fy⟩
      have hne : a ≠ y := fun h => ha_not (h ▸ hy_mem)
      exact hdisj a (List.mem_cons_self ..) y (List.mem_cons_of_mem a hy_mem) hne b hb hb_fy

/-!
### Part 1: Chess Files, Valid 13-Pawn Shapes, & Constructive Derivation of the 27 Home Shapes
-/

/-- The 8 chess files `a..h`. -/
inductive File where
  | a | b | c | d | e | f | g | h
  deriving DecidableEq, Repr, BEq

namespace File

def toNat : File → Nat
  | .a => 0 | .b => 1 | .c => 2 | .d => 3
  | .e => 4 | .f => 5 | .g => 6 | .h => 7

def eqB (x y : File) : Bool := x.toNat == y.toNat

theorem eqB_eq_true_iff (x y : File) : x.eqB y = true ↔ x = y := by
  cases x <;> cases y <;> decide

def isABCD : File → Bool
  | .a | .b | .c | .d => true
  | .e | .f | .g | .h => false

def isEFGH : File → Bool
  | .a | .b | .c | .d => false
  | .e | .f | .g | .h => true

def adj (x y : File) : Bool :=
  (x.toNat + 1 == y.toNat) || (y.toNat + 1 == x.toNat)

def all : List File := [.a, .b, .c, .d, .e, .f, .g, .h]

theorem all_complete (fl : File) : fl ∈ all := by
  cases fl
  · exact List.mem_cons_self ..
  · exact List.mem_cons_of_mem _ (List.mem_cons_self ..)
  · exact List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_self ..))
  · exact List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_self ..)))
  · exact List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_self ..))))
  · exact List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_self ..)))))
  · exact List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_self ..))))))
  · exact List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_of_mem _ (List.mem_cons_self ..)))))))

theorem all_nodup : all.Nodup := by
  decide

theorem abcd_efgh_partition (fl : File) :
    (fl.isABCD = true ↔ fl.isEFGH = false) ∧
    (fl.isABCD = true ∨ fl.isEFGH = true) := by
  cases fl <;> decide

theorem abcd_efgh_disjoint (fl : File) :
    ¬ (fl.isABCD = true ∧ fl.isEFGH = true) := by
  cases fl <;> decide

end File

/-- Canonical 13-pawn `[0,0,2,2,2,2,2,3]` shape: one triple file `triple` and
    two empty (hole) files `e1 < e2`, all three distinct. -/
structure Shape13 where
  triple : File
  e1 : File
  e2 : File
  deriving DecidableEq, Repr, BEq

namespace Shape13

/-- Fast pure-boolean equality on `Shape13` (zero proof-term allocation during reduction). -/
def eqB (x y : Shape13) : Bool :=
  x.triple.eqB y.triple && x.e1.eqB y.e1 && x.e2.eqB y.e2

theorem eqB_eq_true_iff (x y : Shape13) : x.eqB y = true ↔ x = y := by
  cases x; cases y
  unfold eqB
  simp only [Bool.and_eq_true, File.eqB_eq_true_iff, Shape13.mk.injEq, and_assoc]

def memB (x : Shape13) : List Shape13 → Bool
  | [] => false
  | a :: t => a.eqB x || memB x t

theorem memB_eq_true_iff (x : Shape13) (l : List Shape13) :
    memB x l = true ↔ x ∈ l := by
  induction l with
  | nil => simp [memB]
  | cons a t ih =>
    simp only [memB, Bool.or_eq_true, eqB_eq_true_iff, ih, List.mem_cons]
    exact ⟨fun h => h.imp Eq.symm id, fun h => h.imp Eq.symm id⟩

def nodupB : List Shape13 → Bool
  | [] => true
  | a :: t => !(memB a t) && nodupB t

theorem nodup_of_nodupB {l : List Shape13} (h : nodupB l = true) : l.Nodup := by
  induction l with
  | nil => exact List.nodup_nil
  | cons a t ih =>
    simp only [nodupB, Bool.and_eq_true, Bool.not_eq_true'] at h
    refine List.nodup_cons.mpr ⟨?_, ih h.2⟩
    intro hmem
    have htr := (memB_eq_true_iff a t).mpr hmem
    rw [h.1] at htr; cases htr

/-- Validity invariant: `e1 < e2` and `triple ∉ {e1, e2}`. -/
def isValid (s : Shape13) : Bool :=
  (s.e1.toNat < s.e2.toNat) && !(s.triple.eqB s.e1) && !(s.triple.eqB s.e2)

/-- All `C(8, 2) = 28` ordered pairs of distinct empty files `(e1, e2)` with `e1 < e2`. -/
def allEmptyPairs : List (File × File) :=
  [ (.a, .b), (.a, .c), (.a, .d), (.a, .e), (.a, .f), (.a, .g), (.a, .h),
    (.b, .c), (.b, .d), (.b, .e), (.b, .f), (.b, .g), (.b, .h),
    (.c, .d), (.c, .e), (.c, .f), (.c, .g), (.c, .h),
    (.d, .e), (.d, .f), (.d, .g), (.d, .h),
    (.e, .f), (.e, .g), (.e, .h),
    (.f, .g), (.f, .h),
    (.g, .h) ]

/-- The 6 valid shapes for a given ordered empty-file pair `(e1, e2)`. -/
def shapesForPair (p : File × File) : List Shape13 :=
  (File.all.filter fun t => !(t.eqB p.1) && !(t.eqB p.2)).map fun t => ⟨t, p.1, p.2⟩

/-- Complete enumeration of all `28 * 6 = 168` valid 13-pawn shapes. -/
def allValid : List Shape13 :=
  allEmptyPairs.flatMap shapesForPair

theorem allValid_length : allValid.length = 168 := by
  unfold allValid
  rw [length_flatMap_eq_sum]
  rfl

private def pairEqB (p q : File × File) : Bool :=
  p.1.eqB q.1 && p.2.eqB q.2

private theorem pairEqB_eq_true_iff (p q : File × File) : pairEqB p q = true ↔ p = q := by
  cases p; cases q
  unfold pairEqB
  simp only [Bool.and_eq_true, File.eqB_eq_true_iff, Prod.mk.injEq]

private def pairMemB (p : File × File) : List (File × File) → Bool
  | [] => false
  | a :: t => pairEqB a p || pairMemB p t

private theorem pairMemB_eq_true_iff (p : File × File) (l : List (File × File)) :
    pairMemB p l = true ↔ p ∈ l := by
  induction l with
  | nil => simp [pairMemB]
  | cons a t ih =>
    simp only [pairMemB, Bool.or_eq_true, pairEqB_eq_true_iff, ih, List.mem_cons]
    exact ⟨fun h => h.imp Eq.symm id, fun h => h.imp Eq.symm id⟩

private def pairNodupB : List (File × File) → Bool
  | [] => true
  | a :: t => !(pairMemB a t) && pairNodupB t

private theorem pairNodup_of_nodupB {l : List (File × File)} (h : pairNodupB l = true) : l.Nodup := by
  induction l with
  | nil => exact List.nodup_nil
  | cons a t ih =>
    simp only [pairNodupB, Bool.and_eq_true, Bool.not_eq_true'] at h
    refine List.nodup_cons.mpr ⟨?_, ih h.2⟩
    intro hmem
    have htr := (pairMemB_eq_true_iff a t).mpr hmem
    rw [h.1] at htr; cases htr

theorem allEmptyPairs_nodup : allEmptyPairs.Nodup :=
  pairNodup_of_nodupB rfl

theorem allValid_nodup : allValid.Nodup := by
  unfold allValid
  apply nodup_flatMap_of_disjoint allEmptyPairs shapesForPair allEmptyPairs_nodup
  · intro p _
    unfold shapesForPair
    exact List.Pairwise.map (fun t => (⟨t, p.1, p.2⟩ : Shape13))
      (fun _ _ hne heq => hne (congrArg Shape13.triple heq))
      (File.all_nodup.filter _)
  · intro p _ q _ hpq s hs hq
    rcases List.mem_map.mp hs with ⟨t₁, _, rfl⟩
    rcases List.mem_map.mp hq with ⟨t₂, _, heq⟩
    have h1 : p.1 = q.1 := (congrArg Shape13.e1 heq).symm
    have h2 : p.2 = q.2 := (congrArg Shape13.e2 heq).symm
    cases p; cases q
    exact hpq (Prod.ext h1 h2)

theorem allValid_all_valid : ∀ s ∈ allValid, s.isValid = true := by
  have hall : allEmptyPairs.all (fun p => (shapesForPair p).all isValid) = true := rfl
  intro s hs
  rcases List.mem_flatMap.mp hs with ⟨p, hp, hsp⟩
  exact List.all_eq_true.mp (List.all_eq_true.mp hall p hp) s hsp

theorem mem_allEmptyPairs_iff (e1 e2 : File) :
    (e1, e2) ∈ allEmptyPairs ↔ e1.toNat < e2.toNat := by
  rw [← pairMemB_eq_true_iff]
  cases e1 <;> cases e2 <;> decide

/-- Exact completeness of `allValid`: a `Shape13` belongs to `allValid` iff `isValid`. -/
theorem mem_allValid_iff (s : Shape13) : s ∈ allValid ↔ s.isValid = true := by
  constructor
  · exact allValid_all_valid s
  · intro hv
    unfold isValid at hv
    simp only [Bool.and_eq_true, decide_eq_true_eq, Bool.not_eq_true'] at hv
    rcases hv with ⟨⟨hlt, hne1⟩, hne2⟩
    unfold allValid
    rw [List.mem_flatMap]
    refine ⟨(s.e1, s.e2), (mem_allEmptyPairs_iff s.e1 s.e2).mpr hlt, ?_⟩
    unfold shapesForPair
    rw [List.mem_map]
    refine ⟨s.triple, ?_, by cases s; rfl⟩
    rw [List.mem_filter]
    exact ⟨File.all_complete s.triple, by simp [hne1, hne2]⟩

end Shape13

/-- The 4 home-diagonal first captures `(X, Y)` of `Four-Diagonals` / `rank13.py`:
    `(a7, b6)`, `(f7, e6)`, `(f7, g6)`, `(h7, g6)`. -/
def homeDiags : List (File × File) :=
  [(.a, .b), (.f, .e), (.f, .g), (.h, .g)]

/-- Class A home-diagonal shape (`rank13.py` set `A`):
    triple file is `Y` and the two empty files are `{X, Z}` for some `Z ∉ {X, Y}`. -/
def isHomeClassA (s : Shape13) : Bool :=
  homeDiags.any fun (x, y) =>
    s.triple.eqB y && (s.e1.eqB x || s.e2.eqB x)

/-- Class B home-diagonal shape (`rank13.py` set `B`, shifted triple):
    empty files are `{X, Y}` and triple file `W ≠ X` is adjacent to `Y`. -/
def isHomeClassB (s : Shape13) : Bool :=
  homeDiags.any fun (x, y) =>
    !(s.triple.eqB x) && File.adj s.triple y &&
    ((s.e1.eqB x && s.e2.eqB y) || (s.e1.eqB y && s.e2.eqB x))

/-- Combined home-diagonal predicate (`A ∪ B`, matching `audit13.py` `home(t, z)`). -/
def isHomeShape (s : Shape13) : Bool :=
  isHomeClassA s || isHomeClassB s

/-- Exact count of Class A home shapes: `|A| = 23`. -/
theorem homeClassA_count : (Shape13.allValid.filter isHomeClassA).length = 23 := by
  unfold Shape13.allValid
  rw [filter_flatMap, length_flatMap_eq_sum]
  rfl

/-- Exact count of Class B home shapes: `|B| = 4` (`(c,a,b), (d,e,f), (f,g,h), (h,f,g)`). -/
theorem homeClassB_count : (Shape13.allValid.filter isHomeClassB).length = 4 := by
  unfold Shape13.allValid
  rw [filter_flatMap, length_flatMap_eq_sum]
  rfl

/-- Class A and Class B home shapes are strictly disjoint (`|A ∩ B| = 0`). -/
theorem homeClassA_disjoint_B :
    ∀ s ∈ Shape13.allValid, ¬ (isHomeClassA s = true ∧ isHomeClassB s = true) := by
  have hall : Shape13.allEmptyPairs.all (fun p =>
      (Shape13.shapesForPair p).all (fun s => !(isHomeClassA s && isHomeClassB s))) = true := rfl
  intro s hs ⟨ha, hb⟩
  rcases List.mem_flatMap.mp hs with ⟨p, hp, hsp⟩
  have h1 := List.all_eq_true.mp (List.all_eq_true.mp hall p hp) s hsp
  rw [ha, hb] at h1
  cases h1

/-- Exact total count of Home-Diagonal shapes: `|A ∪ B| = 23 + 4 = 27`. -/
theorem homeShapes_derived_count : (Shape13.allValid.filter isHomeShape).length = 27 := by
  unfold Shape13.allValid
  rw [filter_flatMap, length_flatMap_eq_sum]
  rfl

/-!
### Part 2: Exact Verified 54-Shape Catalogue (`Shapes-13.csv` + `t01` + `t02`)
-/

/-- Exact source classification of each of the 54 shapes in `Shapes-13.csv`. -/
inductive ShapeSource where
  | homeOnly
  | homeAndInt
  | intOnly
  deriving DecidableEq, Repr, BEq

/-- Complete certified entry for one shape of `Shapes-13.csv` + `t01` / `t02` branch counts. -/
structure ShapeEntry where
  shape : Shape13
  source : ShapeSource
  ceiling : Nat
  abcdBranches : Nat
  efghBranches : Nat
  deriving DecidableEq, Repr

/-- Helper constructor for readable table entries. -/
private abbrev mkE (t e1 e2 : File) (src : ShapeSource) (ceil n1 n2 : Nat) : ShapeEntry :=
  ⟨⟨t, e1, e2⟩, src, ceil, n1, n2⟩

/-- Exact 54-row catalogue matching `/Users/computer/checkmate-research/data/Shapes-13.csv`,
    `tracks/t01_extract13/branches_13p_abcd.json`, and `tracks/t02_interruption13/efgh_branches.json`. -/
def all54Entries : List ShapeEntry := [
  mkE .a .b .d .intOnly    18900000  20   0,
  mkE .f .c .g .intOnly    18900000   0  35,
  mkE .f .d .g .intOnly    18900000   0  35,
  mkE .e .c .d .intOnly    19350000   0  45,
  mkE .a .b .c .intOnly    20250000  28   0,
  mkE .a .b .e .intOnly    20250000  48   0,
  mkE .a .b .f .intOnly    20250000  25   0,
  mkE .c .d .e .intOnly    20250000 108   0,
  mkE .c .d .f .intOnly    20250000  55   0,
  mkE .d .c .e .intOnly    20250000 108   0,
  mkE .d .c .f .intOnly    20250000  55   0,
  mkE .f .e .g .intOnly    20250000   0  84,
  mkE .c .b .d .intOnly    26820000 135   0,
  mkE .c .b .e .intOnly    26820000 171   0,
  mkE .c .b .f .intOnly    27000000 100   0,
  mkE .h .c .g .intOnly    28687500   0  95,
  mkE .h .d .g .intOnly    28687500   0  95,
  mkE .b .c .d .intOnly    29250000 198   0,
  mkE .b .c .e .intOnly    30150000 297   0,
  mkE .a .b .h .intOnly    30375000  20   0,
  mkE .b .a .c .homeAndInt 30375000  35   0,
  mkE .b .a .d .homeAndInt 30375000  63   0,
  mkE .b .a .e .homeAndInt 30375000 140   0,
  mkE .b .a .f .homeAndInt 30375000  40   0,
  mkE .b .a .g .homeOnly   30375000   0   0,
  mkE .b .a .h .homeAndInt 30375000  35   0,
  mkE .b .c .f .intOnly    30375000 190   0,
  mkE .b .c .h .intOnly    30375000  45   0,
  mkE .c .a .b .homeAndInt 30375000  63   0,
  mkE .c .b .h .intOnly    30375000  45   0,
  mkE .c .d .h .intOnly    30375000  90   0,
  mkE .d .c .h .intOnly    30375000  45   0,
  mkE .d .e .f .homeOnly   30375000   0   0,
  mkE .e .a .f .homeOnly   30375000   0   0,
  mkE .e .b .f .homeOnly   30375000   0   0,
  mkE .e .c .f .homeAndInt 30375000   0  10,
  mkE .e .d .f .homeAndInt 30375000   0 121,
  mkE .e .d .h .intOnly    30375000   0  45,
  mkE .e .f .g .homeOnly   30375000   0   0,
  mkE .e .f .h .homeAndInt 30375000   0  10,
  mkE .f .g .h .homeAndInt 30375000   0  42,
  mkE .g .a .f .homeOnly   30375000   0   0,
  mkE .g .a .h .homeOnly   30375000   0   0,
  mkE .g .b .f .homeOnly   30375000   0   0,
  mkE .g .b .h .homeOnly   30375000   0   0,
  mkE .g .c .f .homeAndInt 30375000   0  55,
  mkE .g .c .h .homeAndInt 30375000   0 140,
  mkE .g .d .f .homeAndInt 30375000   0 111,
  mkE .g .d .h .homeAndInt 30375000   0 196,
  mkE .g .e .f .homeAndInt 30375000   0  87,
  mkE .g .e .h .homeAndInt 30375000   0 224,
  mkE .g .f .h .homeAndInt 30375000   0 195,
  mkE .h .e .g .intOnly    30375000   0 228,
  mkE .h .f .g .homeAndInt 30375000   0 179
]

/-!
### Part 3: Derived Sublists & Exact Partition / Disjointness / Coverage Theorems
-/

/-- All 54 shapes. -/
def all54Shapes : List Shape13 := all54Entries.map (·.shape)

/-- All 25 interruption shapes with triple file in `{a,b,c,d}` (Q1 / `t01`). -/
def abcdEntries : List ShapeEntry := all54Entries.filter (fun e => decide (0 < e.abcdBranches))
def abcdShapes : List Shape13 := abcdEntries.map (·.shape)

/-- All 20 interruption shapes with triple file in `{e,f,g,h}` (Q2 / `t02`). -/
def efghEntries : List ShapeEntry := all54Entries.filter (fun e => decide (0 < e.efghBranches))
def efghShapes : List Shape13 := efghEntries.map (·.shape)

/-- All 45 interruption shapes (`abcdShapes ++ efghShapes`). -/
def intShapes : List Shape13 := abcdShapes ++ efghShapes

/-- All 27 Home-Diagonal shapes (`homeOnly` + `homeAndInt`). -/
def homeEntries : List ShapeEntry :=
  all54Entries.filter (fun e => (e.source == .homeOnly) || (e.source == .homeAndInt))
def homeShapes54 : List Shape13 := homeEntries.map (·.shape)

/-- The 5 mutually disjoint Venn strata of the 54 shapes:
    `9` Home-only, `6` Home∩ABCD, `12` Home∩EFGH, `19` ABCD-only, `8` EFGH-only. -/
def homeOnlyEntries    : List ShapeEntry := all54Entries.filter (fun e => e.source == .homeOnly)
def homeAndAbcdEntries : List ShapeEntry := all54Entries.filter (fun e => (e.source == .homeAndInt) && e.shape.triple.isABCD)
def homeAndEfghEntries : List ShapeEntry := all54Entries.filter (fun e => (e.source == .homeAndInt) && e.shape.triple.isEFGH)
def abcdOnlyEntries    : List ShapeEntry := all54Entries.filter (fun e => (e.source == .intOnly) && e.shape.triple.isABCD)
def efghOnlyEntries    : List ShapeEntry := all54Entries.filter (fun e => (e.source == .intOnly) && e.shape.triple.isEFGH)
def intOnlyEntries     : List ShapeEntry := all54Entries.filter (fun e => e.source == .intOnly)

def homeOnlyShapes    : List Shape13 := homeOnlyEntries.map (·.shape)
def homeAndAbcdShapes : List Shape13 := homeAndAbcdEntries.map (·.shape)
def homeAndEfghShapes : List Shape13 := homeAndEfghEntries.map (·.shape)
def abcdOnlyShapes    : List Shape13 := abcdOnlyEntries.map (·.shape)
def efghOnlyShapes    : List Shape13 := efghOnlyEntries.map (·.shape)
def intOnlyShapes     : List Shape13 := intOnlyEntries.map (·.shape)

/-- Basic validity, `Nodup`, and cardinality of the 54-shape catalogue. -/
theorem all54_valid_and_nodup :
    all54Shapes.length = 54 ∧
    all54Shapes.Nodup ∧
    (∀ s ∈ all54Shapes, s.isValid = true) :=
  ⟨rfl, Shape13.nodup_of_nodupB (by rfl), List.all_eq_true.mp (by rfl)⟩

/-- Pure-boolean internal consistency check for every entry in `all54Entries`. -/
def entryConsistentB (e : ShapeEntry) : Bool :=
  let hHome := isHomeShape e.shape
  let hPos1 := decide (0 < e.abcdBranches)
  let hPos2 := decide (0 < e.efghBranches)
  let hSrcOk := match e.source with
    | .homeOnly   => hHome && !hPos1 && !hPos2
    | .homeAndInt => hHome && (hPos1 || hPos2)
    | .intOnly    => !hHome && (hPos1 || hPos2)
  hSrcOk &&
  (!hPos1 || (e.shape.triple.isABCD && !hPos2)) &&
  (!hPos2 || (e.shape.triple.isEFGH && !hPos1))

/-- Every entry's `source`, `isHomeShape`, `triple.isABCD`/`isEFGH`, and positive
    branch count fields are 100% mutually consistent. -/
theorem all54_entries_consistent :
    ∀ e ∈ all54Entries,
      (e.source = .homeOnly ↔ isHomeShape e.shape = true ∧ e.abcdBranches = 0 ∧ e.efghBranches = 0) ∧
      (e.source = .homeAndInt ↔ isHomeShape e.shape = true ∧ (0 < e.abcdBranches ∨ 0 < e.efghBranches)) ∧
      (e.source = .intOnly ↔ isHomeShape e.shape = false ∧ (0 < e.abcdBranches ∨ 0 < e.efghBranches)) ∧
      (0 < e.abcdBranches → e.shape.triple.isABCD = true ∧ e.efghBranches = 0) ∧
      (0 < e.efghBranches → e.shape.triple.isEFGH = true ∧ e.abcdBranches = 0) := by
  have hall : all54Entries.all entryConsistentB = true := rfl
  intro e he
  have h1 := List.all_eq_true.mp hall e he
  unfold entryConsistentB at h1
  simp only [Bool.and_eq_true, Bool.or_eq_true, Bool.not_eq_true',
             decide_eq_false_iff_not] at h1
  rcases h1 with ⟨⟨hSrc, hAB⟩, hEF⟩
  have hAB' : 0 < e.abcdBranches → e.shape.triple.isABCD = true ∧ e.efghBranches = 0 := by
    intro hpos
    rcases hAB with hnp | ⟨ht, hnp2⟩
    · exact absurd hpos hnp
    · exact ⟨ht, by omega⟩
  have hEF' : 0 < e.efghBranches → e.shape.triple.isEFGH = true ∧ e.abcdBranches = 0 := by
    intro hpos
    rcases hEF with hnp | ⟨ht, hnp1⟩
    · exact absurd hpos hnp
    · exact ⟨ht, by omega⟩
  cases hs : e.source <;> rw [hs] at hSrc
  · simp only [Bool.and_eq_true, Bool.not_eq_true', decide_eq_false_iff_not] at hSrc
    rcases hSrc with ⟨⟨hh, hnp1⟩, hnp2⟩
    refine ⟨⟨fun _ => ⟨hh, by omega, by omega⟩, fun _ => rfl⟩,
            ⟨fun h => (by cases h), fun ⟨_, hor⟩ => by omega⟩,
            ⟨fun h => (by cases h), fun ⟨hf, _⟩ => by rw [hh] at hf; cases hf⟩,
            hAB', hEF'⟩
  · simp only [Bool.and_eq_true, Bool.or_eq_true, decide_eq_true_eq] at hSrc
    rcases hSrc with ⟨hh, hor⟩
    refine ⟨⟨fun h => (by cases h), fun ⟨_, h0, h1⟩ => by omega⟩,
            ⟨fun _ => ⟨hh, hor⟩, fun _ => rfl⟩,
            ⟨fun h => (by cases h), fun ⟨hf, _⟩ => by rw [hh] at hf; cases hf⟩,
            hAB', hEF'⟩
  · simp only [Bool.and_eq_true, Bool.or_eq_true, Bool.not_eq_true', decide_eq_true_eq] at hSrc
    rcases hSrc with ⟨hh, hor⟩
    refine ⟨⟨fun h => (by cases h), fun ⟨ht, _⟩ => by rw [hh] at ht; cases ht⟩,
            ⟨fun h => (by cases h), fun ⟨ht, _⟩ => by rw [hh] at ht; cases ht⟩,
            ⟨fun _ => ⟨hh, hor⟩, fun _ => rfl⟩,
            hAB', hEF'⟩

/-- Exact set equality between the constructively derived 27 Home shapes (`A ∪ B`
    from `homeDiags`) and the 27 Home entries in `all54Entries`. -/
theorem homeShapes54_eq_derived :
    homeShapes54.length = 27 ∧
    homeShapes54.Nodup ∧
    (∀ s ∈ Shape13.allValid, isHomeShape s = true ↔ s ∈ homeShapes54) := by
  refine ⟨rfl, Shape13.nodup_of_nodupB (by rfl), ?_⟩
  have hall : Shape13.allEmptyPairs.all (fun p =>
      (Shape13.shapesForPair p).all (fun s => isHomeShape s == Shape13.memB s homeShapes54)) = true := rfl
  intro s hs
  rcases List.mem_flatMap.mp hs with ⟨p, hp, hsp⟩
  have h1 := List.all_eq_true.mp (List.all_eq_true.mp hall p hp) s hsp
  have hEq : isHomeShape s = Shape13.memB s homeShapes54 := beq_iff_eq.mp h1
  rw [hEq, Shape13.memB_eq_true_iff]

/-- **Exact Interruption Shape Partition (`25 + 20 = 45`):**
    `abcdShapes` (25) and `efghShapes` (20) are strictly disjoint, duplicate-free,
    every ABCD shape has `triple ∈ {a,b,c,d}`, every EFGH shape has `triple ∈ {e,f,g,h}`,
    and their disjoint union `intShapes` has exact length `45`. -/
theorem interruption_shape_partition :
    abcdShapes.length = 25 ∧
    efghShapes.length = 20 ∧
    intShapes.length = 45 ∧
    intShapes.Nodup ∧
    (∀ s ∈ abcdShapes, s.triple.isABCD = true) ∧
    (∀ s ∈ efghShapes, s.triple.isEFGH = true) ∧
    (∀ s, ¬ (s ∈ abcdShapes ∧ s ∈ efghShapes)) := by
  have hab : ∀ s ∈ abcdShapes, s.triple.isABCD = true := List.all_eq_true.mp (by rfl)
  have hef : ∀ s ∈ efghShapes, s.triple.isEFGH = true := List.all_eq_true.mp (by rfl)
  refine ⟨rfl, rfl, rfl, Shape13.nodup_of_nodupB (by rfl), hab, hef, ?_⟩
  intro s ⟨h1, h2⟩
  exact File.abcd_efgh_disjoint s.triple ⟨hab s h1, hef s h2⟩

/-- **Exact Interruption Branch Partition (`2,159 + 2,032 = 4,191`):**
    Exact sum of all branches across the 25 ABCD shapes (`2,159`: `376` in Home∩ABCD +
    `1,783` in ABCD-only) and 20 EFGH shapes (`2,032`: `1,370` in Home∩EFGH + `662`
    in EFGH-only), totaling `4,191` interruption branches. -/
theorem interruption_branch_partition :
    sumNat (all54Entries.map (·.abcdBranches)) = 2159 ∧
    sumNat (all54Entries.map (·.efghBranches)) = 2032 ∧
    sumNat (all54Entries.map (fun e => e.abcdBranches + e.efghBranches)) = 4191 ∧
    sumNat (homeAndAbcdEntries.map (·.abcdBranches)) = 376 ∧
    sumNat (abcdOnlyEntries.map (·.abcdBranches)) = 1783 ∧
    sumNat (homeAndEfghEntries.map (·.efghBranches)) = 1370 ∧
    sumNat (efghOnlyEntries.map (·.efghBranches)) = 662 :=
  ⟨rfl, rfl, rfl, rfl, rfl, rfl, rfl⟩

/-- **Exact 5-Way Disjoint Venn Decomposition & Dual Covers of the 54 Shapes:**
    - `9` Home-only + `6` Home∩ABCD + `12` Home∩EFGH + `19` ABCD-only + `8` EFGH-only = `54`
    - Exact inclusion-exclusion: `27 (Home) + 45 (Int) - 18 (Home ∩ Int) = 54`
    - Disjoint cover 1: `all54Shapes = intShapes (45) ⊔ homeOnlyShapes (9)`
    - Disjoint cover 2: `all54Shapes = homeShapes54 (27) ⊔ intOnlyShapes (27)` (`19 + 8`) -/
theorem fiftyFour_shape_exact_decompositions :
    homeOnlyShapes.length = 9 ∧
    homeAndAbcdShapes.length = 6 ∧
    homeAndEfghShapes.length = 12 ∧
    abcdOnlyShapes.length = 19 ∧
    efghOnlyShapes.length = 8 ∧
    intOnlyShapes.length = 27 ∧
    (homeOnlyShapes.length + homeAndAbcdShapes.length + homeAndEfghShapes.length +
     abcdOnlyShapes.length + efghOnlyShapes.length = 54) ∧
    (homeShapes54.length + intShapes.length -
     (homeAndAbcdShapes.length + homeAndEfghShapes.length) = 54) ∧
    (∀ s ∈ all54Shapes, (s ∈ intShapes ∨ s ∈ homeOnlyShapes) ∧ ¬ (s ∈ intShapes ∧ s ∈ homeOnlyShapes)) ∧
    (∀ s ∈ all54Shapes, (s ∈ homeShapes54 ∨ s ∈ intOnlyShapes) ∧ ¬ (s ∈ homeShapes54 ∧ s ∈ intOnlyShapes)) ∧
    (∀ s ∈ intShapes, s ∈ all54Shapes) ∧
    (∀ s ∈ homeShapes54, s ∈ all54Shapes) := by
  have hc1 : all54Shapes.all (fun s => (Shape13.memB s intShapes || Shape13.memB s homeOnlyShapes) &&
                                       !(Shape13.memB s intShapes && Shape13.memB s homeOnlyShapes)) = true := rfl
  have hc2 : all54Shapes.all (fun s => (Shape13.memB s homeShapes54 || Shape13.memB s intOnlyShapes) &&
                                       !(Shape13.memB s homeShapes54 && Shape13.memB s intOnlyShapes)) = true := rfl
  have hi54 : intShapes.all (fun s => Shape13.memB s all54Shapes) = true := rfl
  have hh54 : homeShapes54.all (fun s => Shape13.memB s all54Shapes) = true := rfl
  refine ⟨rfl, rfl, rfl, rfl, rfl, rfl, rfl, rfl, ?_, ?_, ?_, ?_⟩
  · intro s hs
    have h1 := List.all_eq_true.mp hc1 s hs
    simp only [Bool.and_eq_true, Bool.or_eq_true, Bool.not_eq_true',
               Bool.and_eq_false_iff, Shape13.memB_eq_true_iff] at h1
    refine ⟨h1.1, ?_⟩
    rintro ⟨hA, hB⟩
    rcases h1.2 with hA0 | hB0
    · rw [(Shape13.memB_eq_true_iff s intShapes).mpr hA] at hA0; cases hA0
    · rw [(Shape13.memB_eq_true_iff s homeOnlyShapes).mpr hB] at hB0; cases hB0
  · intro s hs
    have h1 := List.all_eq_true.mp hc2 s hs
    simp only [Bool.and_eq_true, Bool.or_eq_true, Bool.not_eq_true',
               Bool.and_eq_false_iff, Shape13.memB_eq_true_iff] at h1
    refine ⟨h1.1, ?_⟩
    rintro ⟨hA, hB⟩
    rcases h1.2 with hA0 | hB0
    · rw [(Shape13.memB_eq_true_iff s homeShapes54).mpr hA] at hA0; cases hA0
    · rw [(Shape13.memB_eq_true_iff s intOnlyShapes).mpr hB] at hB0; cases hB0
  · intro s hs
    exact (Shape13.memB_eq_true_iff s all54Shapes).mp (List.all_eq_true.mp hi54 s hs)
  · intro s hs
    exact (Shape13.memB_eq_true_iff s all54Shapes).mp (List.all_eq_true.mp hh54 s hs)

/-- **Exact Colored Pawn-Layout Ceiling Accounting (`1,498,590,000`):**
    Matches `audit13.py` (`Counter({'home': 820125000, 'E': 678465000}) 1498590000`)
    and `Shapes-13.csv` verbatim:
    - Each of the 27 Home shapes has ceiling `2 * 20 * 15^5 = 30,375,000` (`27 * 30,375,000 = 820,125,000`)
    - 19 ABCD-only shapes sum to `482,940,000`
    - 8 EFGH-only shapes sum to `195,525,000`
    - All 27 interruption-only shapes sum to `678,465,000`
    - Grand total across all 54 shapes = `1,498,590,000`. -/
theorem layout_ceiling_accounting :
    2 * 20 * (15 ^ 5) = 30375000 ∧
    (∀ e ∈ homeEntries, e.ceiling = 30375000) ∧
    sumNat (homeEntries.map (·.ceiling)) = 820125000 ∧
    sumNat (abcdOnlyEntries.map (·.ceiling)) = 482940000 ∧
    sumNat (efghOnlyEntries.map (·.ceiling)) = 195525000 ∧
    sumNat (intOnlyEntries.map (·.ceiling)) = 678465000 ∧
    sumNat (all54Entries.map (·.ceiling)) = 1498590000 ∧
    820125000 + 482940000 + 195525000 = 1498590000 := by
  have hceil : homeEntries.all (fun e => e.ceiling == 30375000) = true := rfl
  refine ⟨rfl, ?_, rfl, rfl, rfl, rfl, rfl, rfl⟩
  intro e he
  exact beq_iff_eq.mp (List.all_eq_true.mp hceil e he)

/-- **Flagship Shape `(a, b, d)` Exact Classification:**
    `(a, b, d)` is strictly ABCD interruption-only (NOT a home-diagonal shape),
    has exactly 20 branches in Q1 (`t01`), 0 in Q2 (`t02`), and ceiling `18,900,000`. -/
theorem flagship_abd_exact :
    let abd : Shape13 := ⟨.a, .b, .d⟩
    abd.isValid = true ∧
    isHomeShape abd = false ∧
    abd ∈ abcdOnlyShapes ∧
    abd ∉ homeShapes54 ∧
    abd ∉ efghShapes ∧
    mkE .a .b .d .intOnly 18900000 20 0 ∈ all54Entries := by
  intro abd
  refine ⟨rfl, rfl,
          (Shape13.memB_eq_true_iff abd abcdOnlyShapes).mp rfl,
          fun h => (by have := (Shape13.memB_eq_true_iff abd homeShapes54).mpr h; cases this),
          fun h => (by have := (Shape13.memB_eq_true_iff abd efghShapes).mpr h; cases this),
          List.mem_cons_self ..⟩

/-!
### Part 4: Exact 4-Quadrant History Partition & Closure Completeness Meta-Theorem
(`Q1 ⊔ Q2 ⊔ Q3 ⊔ Q4`)
-/

/-- The 4 exhaustive, pairwise disjoint quadrants of the 30p/13p proof program. -/
inductive Quadrant30p13p where
  | Q1_IntABCD   -- Track t01: Interruption history, triple ∈ {a,b,c,d} (25 shapes, 2,159 branches)
  | Q2_IntEFGH   -- Track t02: Interruption history, triple ∈ {e,f,g,h} (20 shapes, 2,032 branches)
  | Q3_HomePreD  -- Track t03: Home-diagonal history, Capture 2 before D (27 home shapes, 208 templates)
  | Q4_HomePostD -- Track t04: Home-diagonal history, Capture 2 after D (27 home shapes, 43,428 / 43,069 branches)
  deriving DecidableEq, Repr, BEq

/-- Structural origin of a surviving 30p/13p checkmate history after the stated
    upstream opening reductions (`Checkmate-30-Proof`, `Checkmate-31-Equality`,
    `Checkmate-47`, `Four-Diagonals`, `Wing-Checks/Thirteen/reduction.md`). -/
inductive HistoryOrigin30p13p where
  | interruption
  | homePreD
  | homePostD
  deriving DecidableEq, Repr

/-- **Explicit Upstream Reduction Interface (Gate 4: Forced vs. Inherited):**
    Captures the exact upstream hypothesis that every surviving 30-piece,
    13-pawn checkmate history `h : H` (after eliminating tag `00` no-castling,
    officer-first, 12-locked-pawn `Checkmate-47`, and `≥ 14`-locked-pawn branches)
    has a canonical 13-pawn shape `shape h` and an origin in either:
    - the 45-shape (`4,191`-branch) interruption list (`shape h ∈ intShapes`), OR
    - the 27-shape home-diagonal branch, either pre-`D` (`homePreD`) or post-`D`
      (`homePostD`) (`shape h ∈ homeShapes54`). -/
structure Upstream30p13pReduction (H : Type) where
  shape : H → Shape13
  origin : H → HistoryOrigin30p13p
  origin_sound : ∀ h : H,
    match origin h with
    | .interruption => shape h ∈ intShapes
    | .homePreD     => shape h ∈ homeShapes54
    | .homePostD    => shape h ∈ homeShapes54

/-- Canonical classification of every surviving 30p/13p history into one of
    the 4 quadrants `Q1, Q2, Q3, Q4`. -/
def classifyQuadrant {H : Type} (U : Upstream30p13pReduction H) (h : H) : Quadrant30p13p :=
  match U.origin h with
  | .interruption =>
      if (U.shape h).triple.isABCD then .Q1_IntABCD else .Q2_IntEFGH
  | .homePreD => .Q3_HomePreD
  | .homePostD => .Q4_HomePostD

/-- **Exact 4-Quadrant Disjointness & Exhaustiveness Theorem:**
    Every surviving 30p/13p history `h : H` lands in a UNIQUE quadrant
    `q ∈ {Q1_IntABCD, Q2_IntEFGH, Q3_HomePreD, Q4_HomePostD}` (mutually exclusive
    and jointly exhaustive). -/
theorem quadrant_partition_exhaustive_disjoint {H : Type}
    (U : Upstream30p13pReduction H) (h : H) :
    ∃ q : Quadrant30p13p,
      classifyQuadrant U h = q ∧ ∀ q', classifyQuadrant U h = q' → q' = q :=
  ⟨classifyQuadrant U h, rfl, fun _ hq => hq.symm⟩

/-- **54-Shape Completeness Theorem:**
    Under `Upstream30p13pReduction`, EVERY surviving 30p/13p history lands in one
    of the exact 54 shapes (`all54Shapes`). -/
theorem every_30p13p_history_in_54_shapes {H : Type}
    (U : Upstream30p13pReduction H) (h : H) :
    U.shape h ∈ all54Shapes := by
  have hs := U.origin_sound h
  cases horg : U.origin h with
  | interruption =>
    rw [horg] at hs
    exact fiftyFour_shape_exact_decompositions.2.2.2.2.2.2.2.2.2.2.1 (U.shape h) hs
  | homePreD =>
    rw [horg] at hs
    exact fiftyFour_shape_exact_decompositions.2.2.2.2.2.2.2.2.2.2.2 (U.shape h) hs
  | homePostD =>
    rw [horg] at hs
    exact fiftyFour_shape_exact_decompositions.2.2.2.2.2.2.2.2.2.2.2 (U.shape h) hs

/-- Exact per-quadrant shape membership guarantees:
    - `Q1` lands inside the 25 ABCD interruption shapes,
    - `Q2` lands inside the 20 EFGH interruption shapes,
    - `Q3` and `Q4` land inside the 27 Home-Diagonal shapes. -/
theorem quadrant_shape_membership {H : Type} (U : Upstream30p13pReduction H) (h : H) :
    (classifyQuadrant U h = .Q1_IntABCD → U.shape h ∈ abcdShapes) ∧
    (classifyQuadrant U h = .Q2_IntEFGH → U.shape h ∈ efghShapes) ∧
    (classifyQuadrant U h = .Q3_HomePreD → U.shape h ∈ homeShapes54) ∧
    (classifyQuadrant U h = .Q4_HomePostD → U.shape h ∈ homeShapes54) := by
  have hs := U.origin_sound h
  unfold classifyQuadrant
  cases horg : U.origin h with
  | interruption =>
    rw [horg] at hs
    have hor : U.shape h ∈ abcdShapes ∨ U.shape h ∈ efghShapes :=
      List.mem_append.mp hs
    cases hab : (U.shape h).triple.isABCD with
    | true =>
      refine ⟨fun _ => ?_, fun hc => (by cases hc), fun hc => (by cases hc), fun hc => (by cases hc)⟩
      rcases hor with ha | he
      · exact ha
      · have hef := interruption_shape_partition.2.2.2.2.2.1 (U.shape h) he
        exact False.elim (File.abcd_efgh_disjoint (U.shape h).triple ⟨hab, hef⟩)
    | false =>
      refine ⟨fun hc => (by cases hc), fun _ => ?_, fun hc => (by cases hc), fun hc => (by cases hc)⟩
      rcases hor with ha | he
      · have hab' := interruption_shape_partition.2.2.2.2.1 (U.shape h) ha
        rw [hab] at hab'; cases hab'
      · exact he
  | homePreD =>
    rw [horg] at hs
    exact ⟨fun hc => (by cases hc), fun hc => (by cases hc), fun _ => hs, fun hc => (by cases hc)⟩
  | homePostD =>
    rw [horg] at hs
    exact ⟨fun hc => (by cases hc), fun hc => (by cases hc), fun hc => (by cases hc), fun _ => hs⟩

/-- **Exclusive-Source Quadrant Forcing Theorem:**
    - Any history with shape in the 19 ABCD-only shapes (e.g. flagship `(a,b,d)`)
      MUST lie in `Q1_IntABCD`.
    - Any history with shape in the 8 EFGH-only shapes MUST lie in `Q2_IntEFGH`.
    - Any history with shape in the 9 Home-only shapes MUST lie in `Q3 ⊔ Q4`. -/
theorem exclusive_shape_quadrant_forcing {H : Type} (U : Upstream30p13pReduction H) (h : H) :
    (U.shape h ∈ abcdOnlyShapes → classifyQuadrant U h = .Q1_IntABCD) ∧
    (U.shape h ∈ efghOnlyShapes → classifyQuadrant U h = .Q2_IntEFGH) ∧
    (U.shape h ∈ homeOnlyShapes →
      classifyQuadrant U h = .Q3_HomePreD ∨ classifyQuadrant U h = .Q4_HomePostD) := by
  have habcd_b : abcdOnlyShapes.all (fun s => !(Shape13.memB s homeShapes54) && s.triple.isABCD) = true := rfl
  have hefgh_b : efghOnlyShapes.all (fun s => !(Shape13.memB s homeShapes54) && !(s.triple.isABCD)) = true := rfl
  have hhome_b : homeOnlyShapes.all (fun s => !(Shape13.memB s intShapes)) = true := rfl
  have hs := U.origin_sound h
  unfold classifyQuadrant
  refine ⟨?_, ?_, ?_⟩
  · intro habcd
    have h1 := List.all_eq_true.mp habcd_b (U.shape h) habcd
    simp only [Bool.and_eq_true, Bool.not_eq_true'] at h1
    cases horg : U.origin h with
    | interruption => simp [h1.2]
    | homePreD  => rw [horg] at hs; have := (Shape13.memB_eq_true_iff _ _).mpr hs; rw [h1.1] at this; cases this
    | homePostD => rw [horg] at hs; have := (Shape13.memB_eq_true_iff _ _).mpr hs; rw [h1.1] at this; cases this
  · intro hefgh
    have h1 := List.all_eq_true.mp hefgh_b (U.shape h) hefgh
    simp only [Bool.and_eq_true, Bool.not_eq_true'] at h1
    cases horg : U.origin h with
    | interruption => simp [h1.2]
    | homePreD  => rw [horg] at hs; have := (Shape13.memB_eq_true_iff _ _).mpr hs; rw [h1.1] at this; cases this
    | homePostD => rw [horg] at hs; have := (Shape13.memB_eq_true_iff _ _).mpr hs; rw [h1.1] at this; cases this
  · intro hho
    have h1 := List.all_eq_true.mp hhome_b (U.shape h) hho
    simp only [Bool.not_eq_true'] at h1
    cases horg : U.origin h with
    | interruption => rw [horg] at hs; have := (Shape13.memB_eq_true_iff _ _).mpr hs; rw [h1] at this; cases this
    | homePreD  => exact Or.inl rfl
    | homePostD => exact Or.inr rfl

/-- **Main 4-Quadrant Closure Completeness Theorem:**
    Under `Upstream30p13pReduction`, closing all four quadrants `Q1` (`t01`),
    `Q2` (`t02`), `Q3` (`t03`), and `Q4` (`t04`) strictly implies closure of
    EVERY surviving `30p/13p` history across ALL 54 shapes! -/
theorem four_quadrant_closure_imp_full_30p13p_closure {H : Type}
    (U : Upstream30p13pReduction H) (Paired : H → Prop)
    (hQ1 : ∀ h, classifyQuadrant U h = .Q1_IntABCD → Paired h)
    (hQ2 : ∀ h, classifyQuadrant U h = .Q2_IntEFGH → Paired h)
    (hQ3 : ∀ h, classifyQuadrant U h = .Q3_HomePreD → Paired h)
    (hQ4 : ∀ h, classifyQuadrant U h = .Q4_HomePostD → Paired h) :
    ∀ h : H, Paired h := by
  intro h
  cases hq : classifyQuadrant U h with
  | Q1_IntABCD   => exact hQ1 h hq
  | Q2_IntEFGH   => exact hQ2 h hq
  | Q3_HomePreD  => exact hQ3 h hq
  | Q4_HomePostD => exact hQ4 h hq

/-- **Partial Quadrant Elimination Corollaries (Matching `t01` & `t02` Corollaries):**
    - Closing Q1 alone eliminates all 19 ABCD-only shapes (`482,940,000` layouts);
    - Closing Q2 alone eliminates all 8 EFGH-only shapes (`195,525,000` layouts);
    - Closing Q1 + Q2 eliminates all 27 interruption-only shapes (`678,465,000` layouts)
      and restricts every unpaired history strictly to `Q3 ⊔ Q4` (the 27 Home shapes). -/
theorem partial_quadrant_eliminations {H : Type}
    (U : Upstream30p13pReduction H) (Paired : H → Prop) :
    ((∀ h, classifyQuadrant U h = .Q1_IntABCD → Paired h) →
      ∀ h, U.shape h ∈ abcdOnlyShapes → Paired h) ∧
    ((∀ h, classifyQuadrant U h = .Q2_IntEFGH → Paired h) →
      ∀ h, U.shape h ∈ efghOnlyShapes → Paired h) ∧
    ((∀ h, classifyQuadrant U h = .Q1_IntABCD → Paired h) →
     (∀ h, classifyQuadrant U h = .Q2_IntEFGH → Paired h) →
      ∀ h, ¬ Paired h →
        (classifyQuadrant U h = .Q3_HomePreD ∨ classifyQuadrant U h = .Q4_HomePostD) ∧
        U.shape h ∈ homeShapes54) := by
  refine ⟨?_, ?_, ?_⟩
  · intro hQ1 h hs
    exact hQ1 h ((exclusive_shape_quadrant_forcing U h).1 hs)
  · intro hQ2 h hs
    exact hQ2 h ((exclusive_shape_quadrant_forcing U h).2.1 hs)
  · intro hQ1 hQ2 h hnp
    cases hq : classifyQuadrant U h with
    | Q1_IntABCD   => exact absurd (hQ1 h hq) hnp
    | Q2_IntEFGH   => exact absurd (hQ2 h hq) hnp
    | Q3_HomePreD  => exact ⟨Or.inl rfl, (quadrant_shape_membership U h).2.2.1 hq⟩
    | Q4_HomePostD => exact ⟨Or.inr rfl, (quadrant_shape_membership U h).2.2.2 hq⟩

/-- **End-to-End Bridge to `Checkmate.Symmetry.MateSystem` (`W(30, 13) = B(30, 13)`):**
    If every reachable `30p/13p` checkmate placement `x` in a finite `MateSystem` `M`
    is either already paired upstream or admits a surviving history `h : H` under
    `Upstream30p13pReduction` whose closure yields `M.reachable (M.J x) = true`,
    then closing all 4 quadrants `Q1, Q2, Q3, Q4` strictly forces:
    1. `M.UniversalPairing` (`U(30, 13) = 0 ∧ V(30, 13) = 0`),
    2. `M.ColorEquality` (`W(30, 13) = B(30, 13)`), and
    3. `M.EvenTotal` (`2 ∣ (W(30, 13) + B(30, 13))`). -/
theorem four_quadrant_closure_imp_30p13p_colorEquality
    {α H : Type} (M : MateSystem α)
    (U : Upstream30p13pReduction H)
    (Paired : H → Prop)
    (hUpstream : ∀ x : α, M.reachable x = true →
      M.reachable (M.J x) = true ∨ ∃ h : H, Paired h → M.reachable (M.J x) = true)
    (hQ1 : ∀ h, classifyQuadrant U h = .Q1_IntABCD → Paired h)
    (hQ2 : ∀ h, classifyQuadrant U h = .Q2_IntEFGH → Paired h)
    (hQ3 : ∀ h, classifyQuadrant U h = .Q3_HomePreD → Paired h)
    (hQ4 : ∀ h, classifyQuadrant U h = .Q4_HomePostD → Paired h) :
    M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal := by
  have hall := four_quadrant_closure_imp_full_30p13p_closure U Paired hQ1 hQ2 hQ3 hQ4
  have hup : M.UniversalPairing := by
    intro x hx
    rcases hUpstream x hx with htwin | ⟨h, hpair⟩
    · exact htwin
    · exact hpair (hall h)
  have hce := M.universalPairing_imp_colorEquality hup
  exact ⟨hup, hce, M.colorEquality_imp_evenTotal hce⟩

/-!
### Part 5: Exact Q3 (`t03`) & Q4 (`t04`) Audited Ledger Arithmetic Cross-Checks
-/

/-- Exact verified ledger identities for Q3 (`t03_home_preD.md`) and Q4 (`t04_home_postD.md`,
    audited by `SA-23` in `t23_qc_t04.md`):
    - Q3: `146 + 4 + 4 + 32 + 4 + 12 + 2 + 4 = 208` Capture-2 templates;
      Subcase 1b: `6,338,624 + 18 = 6,338,642` geometric targets.
    - Q4: `28,038 + 178 = 28,216` `vleft` parents;
      Direct captures: `3,582 + 38,230 + 1,157 + 41,606 + 356 = 84,931`;
      Forced-check replies: `2,341 + 5,198 + 14,287 + 2,828 = 24,654`;
      Total 13p branches: `38,230 + 5,198 = 43,428`;
      Reachable 13p branches: `37,919 + 5,150 = 43,069 = 9,423 + 33,030 + 616`
      (`33,030 = 27,506 + 374 + 5,150`; `616 = 180 + 436`). -/
theorem q3_q4_exact_ledger_identities :
    (146 + 4 + 4 + 32 + 4 + 12 + 2 + 4 = 208) ∧
    (6338624 + 18 = 6338642) ∧
    (28038 + 178 = 28216) ∧
    (3582 + 38230 + 1157 + 41606 + 356 = 84931) ∧
    (2341 + 5198 + 14287 + 2828 = 24654) ∧
    (38230 + 5198 = 43428) ∧
    (37919 + 5150 = 43069) ∧
    (43069 + 359 = 43428) ∧
    (27506 + 374 + 5150 = 33030) ∧
    (180 + 436 = 616) ∧
    (9423 + 33030 + 616 = 43069) :=
  ⟨rfl, rfl, rfl, rfl, rfl, rfl, rfl, rfl, rfl, rfl, rfl⟩

end Partition30p13p

end Checkmate
