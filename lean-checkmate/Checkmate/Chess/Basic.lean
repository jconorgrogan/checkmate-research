/-
  Checkmate/Chess/Basic.lean

  Concrete 8×8 chess board representation, coordinates, pieces, balanced 2-level
  `Row`/`Board` array with O(1) lookup and update, rank-flip/color-flip mirror
  involution, symbolic `FiniteType` instances (including `FiniteType Board` with
  zero kernel enumeration of the 13^64 state space), FIDE #518 starting position,
  and exact board counters + single-`Nat` lexicographic progress rank (`M8` Lemma 3.1).
-/

import Checkmate.Splicing

namespace Checkmate.Chess

/-!
## 1. Files, Ranks, Squares, and Pieces
-/

/-- Board files `a` through `h`. -/
inductive File where
  | fa | fb | fc | fd | fe | ff | fg | fh
  deriving DecidableEq, Repr, Inhabited

namespace File

def toNat : File → Nat
  | fa => 0 | fb => 1 | fc => 2 | fd => 3
  | fe => 4 | ff => 5 | fg => 6 | fh => 7

def ofNat? : Nat → Option File
  | 0 => some fa | 1 => some fb | 2 => some fc | 3 => some fd
  | 4 => some fe | 5 => some ff | 6 => some fg | 7 => some fh
  | _ => none

def ofInt? : Int → Option File
  | Int.ofNat n => ofNat? n
  | Int.negSucc _ => none

/-- Left-right file reflection (`a ↔ h`, `b ↔ g`, `c ↔ f`, `d ↔ e`). -/
def mirror : File → File
  | fa => fh | fb => fg | fc => ff | fd => fe
  | fe => fd | ff => fc | fg => fb | fh => fa

def all : List File :=
  [.fa, .fb, .fc, .fd, .fe, .ff, .fg, .fh]

theorem toNat_lt (f : File) : f.toNat < 8 := by
  cases f <;> decide

@[simp] theorem ofNat?_toNat (f : File) : ofNat? f.toNat = some f := by
  cases f <;> rfl

@[simp] theorem ofInt?_toNat (f : File) : ofInt? (f.toNat : Int) = some f := by
  cases f <;> rfl

theorem toNat_ofNat? {n : Nat} {f : File} (h : ofNat? n = some f) : f.toNat = n := by
  match n, h with
  | 0, h => cases h; rfl
  | 1, h => cases h; rfl
  | 2, h => cases h; rfl
  | 3, h => cases h; rfl
  | 4, h => cases h; rfl
  | 5, h => cases h; rfl
  | 6, h => cases h; rfl
  | 7, h => cases h; rfl
  | n + 8, h => cases h

theorem ofNat?_eq_some_iff {n : Nat} {f : File} :
    ofNat? n = some f ↔ f.toNat = n :=
  ⟨toNat_ofNat?, fun h => h ▸ ofNat?_toNat f⟩

theorem ofInt?_eq_some_iff {z : Int} {f : File} :
    ofInt? z = some f ↔ (f.toNat : Int) = z := by
  cases z with
  | ofNat n =>
    simp only [ofInt?, ofNat?_eq_some_iff]
    exact ⟨fun h => congrArg Int.ofNat h, fun h => Int.ofNat.inj h⟩
  | negSucc n =>
    constructor <;> (intro h; cases h)

theorem toNat_inj {f₁ f₂ : File} (h : f₁.toNat = f₂.toNat) : f₁ = f₂ := by
  have h1 := congrArg ofNat? h
  simp only [ofNat?_toNat, Option.some.injEq] at h1
  exact h1

@[simp] theorem mirror_mirror (f : File) : f.mirror.mirror = f := by
  cases f <;> rfl

theorem toNat_mirror (f : File) : f.mirror.toNat = 7 - f.toNat := by
  cases f <;> rfl

theorem all_nodup : all.Nodup := by decide

theorem mem_all (f : File) : f ∈ all := by
  cases f <;> decide

end File

def finiteTypeFile : FiniteType File where
  elems := File.all
  nodup := File.all_nodup
  complete := File.mem_all

/-- Board ranks `1` through `8`. -/
inductive Rank where
  | r1 | r2 | r3 | r4 | r5 | r6 | r7 | r8
  deriving DecidableEq, Repr, Inhabited

namespace Rank

def toNat : Rank → Nat
  | r1 => 0 | r2 => 1 | r3 => 2 | r4 => 3
  | r5 => 4 | r6 => 5 | r7 => 6 | r8 => 7

def ofNat? : Nat → Option Rank
  | 0 => some r1 | 1 => some r2 | 2 => some r3 | 3 => some r4
  | 4 => some r5 | 5 => some r6 | 6 => some r7 | 7 => some r8
  | _ => none

def ofInt? : Int → Option Rank
  | Int.ofNat n => ofNat? n
  | Int.negSucc _ => none

/-- Vertical rank flip (`1 ↔ 8`, `2 ↔ 7`, `3 ↔ 6`, `4 ↔ 5`). -/
def flip : Rank → Rank
  | r1 => r8 | r2 => r7 | r3 => r6 | r4 => r5
  | r5 => r4 | r6 => r3 | r7 => r2 | r8 => r1

def all : List Rank :=
  [.r1, .r2, .r3, .r4, .r5, .r6, .r7, .r8]

theorem toNat_lt (r : Rank) : r.toNat < 8 := by
  cases r <;> decide

@[simp] theorem ofNat?_toNat (r : Rank) : ofNat? r.toNat = some r := by
  cases r <;> rfl

@[simp] theorem ofInt?_toNat (r : Rank) : ofInt? (r.toNat : Int) = some r := by
  cases r <;> rfl

theorem toNat_ofNat? {n : Nat} {r : Rank} (h : ofNat? n = some r) : r.toNat = n := by
  match n, h with
  | 0, h => cases h; rfl
  | 1, h => cases h; rfl
  | 2, h => cases h; rfl
  | 3, h => cases h; rfl
  | 4, h => cases h; rfl
  | 5, h => cases h; rfl
  | 6, h => cases h; rfl
  | 7, h => cases h; rfl
  | n + 8, h => cases h

theorem ofNat?_eq_some_iff {n : Nat} {r : Rank} :
    ofNat? n = some r ↔ r.toNat = n :=
  ⟨toNat_ofNat?, fun h => h ▸ ofNat?_toNat r⟩

theorem ofInt?_eq_some_iff {z : Int} {r : Rank} :
    ofInt? z = some r ↔ (r.toNat : Int) = z := by
  cases z with
  | ofNat n =>
    simp only [ofInt?, ofNat?_eq_some_iff]
    exact ⟨fun h => congrArg Int.ofNat h, fun h => Int.ofNat.inj h⟩
  | negSucc n =>
    constructor <;> (intro h; cases h)

theorem toNat_inj {r₁ r₂ : Rank} (h : r₁.toNat = r₂.toNat) : r₁ = r₂ := by
  have h1 := congrArg ofNat? h
  simp only [ofNat?_toNat, Option.some.injEq] at h1
  exact h1

@[simp] theorem flip_flip (r : Rank) : r.flip.flip = r := by
  cases r <;> rfl

theorem flip_inj {r₁ r₂ : Rank} (h : r₁.flip = r₂.flip) : r₁ = r₂ := by
  have := congrArg flip h
  simpa using this

theorem toNat_flip (r : Rank) : r.flip.toNat = 7 - r.toNat := by
  cases r <;> rfl

theorem toNat_flip_int (r : Rank) : (r.flip.toNat : Int) = 7 - (r.toNat : Int) := by
  cases r <;> rfl

private theorem seven_sub_ge8 (n : Nat) : (7 : Int) - Int.ofNat (n + 8) = Int.negSucc n := by
  change Int.subNatNat 7 (n + 8) = Int.negSucc n
  simp [Int.subNatNat]

private theorem seven_sub_negSucc (n : Nat) : (7 : Int) - Int.negSucc n = Int.ofNat (n + 8) := by
  change Int.ofNat (7 + (n + 1)) = Int.ofNat (n + 8)
  exact congrArg Int.ofNat (by rw [Nat.add_comm, Nat.add_assoc])

theorem ofInt?_seven_sub (z : Int) :
    ofInt? (7 - z) = (ofInt? z).map flip := by
  cases z with
  | ofNat n =>
    match n with
    | 0 => rfl
    | 1 => rfl
    | 2 => rfl
    | 3 => rfl
    | 4 => rfl
    | 5 => rfl
    | 6 => rfl
    | 7 => rfl
    | n + 8 =>
      rw [seven_sub_ge8 n]
      rfl
  | negSucc n =>
    rw [seven_sub_negSucc n]
    rfl

theorem all_nodup : all.Nodup := by decide

theorem mem_all (r : Rank) : r ∈ all := by
  cases r <;> decide

end Rank

def finiteTypeRank : FiniteType Rank where
  elems := Rank.all
  nodup := Rank.all_nodup
  complete := Rank.mem_all

/-- A square on the 8×8 chessboard. -/
structure Sq where
  file : File
  rank : Rank
  deriving DecidableEq, Repr, Inhabited

namespace Sq

/-- Vertical mirror reflection of a square (`(f, r) ↦ (f, r.flip)`). -/
def flipRank (s : Sq) : Sq :=
  ⟨s.file, s.rank.flip⟩

/-- Horizontal mirror reflection of a square (`(f, r) ↦ (f.mirror, r)`). -/
def mirrorFile (s : Sq) : Sq :=
  ⟨s.file.mirror, s.rank⟩

@[simp] theorem flipRank_invol (s : Sq) : s.flipRank.flipRank = s := by
  cases s; simp [flipRank]

theorem flipRank_inj {s₁ s₂ : Sq} (h : s₁.flipRank = s₂.flipRank) : s₁ = s₂ := by
  have := congrArg flipRank h
  simpa using this

@[simp] theorem mirrorFile_invol (s : Sq) : s.mirrorFile.mirrorFile = s := by
  cases s; simp [mirrorFile]

/-- Offset a square by `(df, dr)`, returning `none` if off the 8×8 board.
    Nested constructor matches avoid `_sparseCasesOn` (zero axioms). -/
def offset? (sq : Sq) (df dr : Int) : Option Sq :=
  match File.ofInt? ((sq.file.toNat : Int) + df) with
  | none => none
  | some f =>
    match Rank.ofInt? ((sq.rank.toNat : Int) + dr) with
    | none => none
    | some r => some ⟨f, r⟩

theorem offset?_eq_some_iff {sq sq' : Sq} {df dr : Int} :
    sq.offset? df dr = some sq' ↔
      (sq'.file.toNat : Int) = (sq.file.toNat : Int) + df ∧
      (sq'.rank.toNat : Int) = (sq.rank.toNat : Int) + dr := by
  unfold offset?
  cases hf : File.ofInt? ((sq.file.toNat : Int) + df) with
  | none =>
    dsimp only
    constructor
    · intro h; cases h
    · rintro ⟨h1, _⟩
      have h2 : File.ofInt? ((sq.file.toNat : Int) + df) = some sq'.file :=
        File.ofInt?_eq_some_iff.mpr h1
      rw [hf] at h2; cases h2
  | some f =>
    dsimp only
    cases hr : Rank.ofInt? ((sq.rank.toNat : Int) + dr) with
    | none =>
      dsimp only
      constructor
      · intro h; cases h
      · rintro ⟨_, h2⟩
        have h3 : Rank.ofInt? ((sq.rank.toNat : Int) + dr) = some sq'.rank :=
          Rank.ofInt?_eq_some_iff.mpr h2
        rw [hr] at h3; cases h3
    | some r =>
      dsimp only
      have hf' := File.ofInt?_eq_some_iff.mp hf
      have hr' := Rank.ofInt?_eq_some_iff.mp hr
      constructor
      · intro hEq
        cases hEq
        exact ⟨hf', hr'⟩
      · rintro ⟨h1, h2⟩
        cases sq' with
        | mk f' r' =>
          have hfeq : f = f' := File.toNat_inj (Int.ofNat.inj (hf'.trans h1.symm))
          have hreq : r = r' := Rank.toNat_inj (Int.ofNat.inj (hr'.trans h2.symm))
          subst hfeq; subst hreq; rfl

theorem offset?_zero (sq : Sq) : sq.offset? 0 0 = some sq :=
  offset?_eq_some_iff.mpr ⟨(Int.add_zero _).symm, (Int.add_zero _).symm⟩

theorem offset?_flipRank (sq : Sq) (df dr : Int) :
    sq.flipRank.offset? df (-dr) = (sq.offset? df dr).map Sq.flipRank := by
  unfold offset? flipRank
  dsimp only
  have hr : (sq.rank.flip.toNat : Int) + -dr = 7 - ((sq.rank.toNat : Int) + dr) := by
    rw [Rank.toNat_flip_int, Int.sub_eq_add_neg, Int.sub_eq_add_neg, Int.neg_add, Int.add_assoc]
  rw [hr, Rank.ofInt?_seven_sub]
  cases File.ofInt? ((sq.file.toNat : Int) + df) <;>
  cases Rank.ofInt? ((sq.rank.toNat : Int) + dr) <;> rfl

theorem offset?_add {s₁ s₂ : Sq} {df₁ dr₁ df₂ dr₂ : Int}
    (h : s₁.offset? df₁ dr₁ = some s₂) :
    s₂.offset? df₂ dr₂ = s₁.offset? (df₁ + df₂) (dr₁ + dr₂) := by
  have ⟨hf, hr⟩ := offset?_eq_some_iff.mp h
  unfold offset?
  rw [hf, hr, Int.add_assoc, Int.add_assoc]

theorem offset?_rev {s₁ s₂ : Sq} {df dr : Int} (h : s₁.offset? df dr = some s₂) :
    s₂.offset? (-df) (-dr) = some s₁ := by
  have ⟨hf, hr⟩ := offset?_eq_some_iff.mp h
  apply offset?_eq_some_iff.mpr
  rw [hf, hr, Int.add_assoc, Int.add_right_neg, Int.add_zero,
      Int.add_assoc, Int.add_right_neg, Int.add_zero]
  exact ⟨rfl, rfl⟩

theorem offset?_ne_self {s₁ s₂ : Sq} {df dr : Int}
    (h : s₁.offset? df dr = some s₂) (hne : df ≠ 0 ∨ dr ≠ 0) : s₂ ≠ s₁ := by
  intro hEq
  subst hEq
  have ⟨hf, hr⟩ := offset?_eq_some_iff.mp h
  have hdf : df = 0 := by
    have h1 : (s₂.file.toNat : Int) + 0 = (s₂.file.toNat : Int) + df := by
      rw [Int.add_zero]; exact hf
    exact (Int.add_left_cancel h1).symm
  have hdr : dr = 0 := by
    have h1 : (s₂.rank.toNat : Int) + 0 = (s₂.rank.toNat : Int) + dr := by
      rw [Int.add_zero]; exact hr
    exact (Int.add_left_cancel h1).symm
  cases hne with
  | inl h1 => exact h1 hdf
  | inr h2 => exact h2 hdr

/-- All 64 squares of the board in rank-major order (`a1..h1, ..., a8..h8`). -/
def all : List Sq :=
  Rank.all.flatMap (fun r => File.all.map (fun f => ⟨f, r⟩))

theorem all_length : all.length = 64 := by decide

theorem all_nodup : all.Nodup := by decide

theorem mem_all (s : Sq) : s ∈ all := by
  cases s with | mk f r =>
    exact List.mem_flatMap.mpr ⟨r, Rank.mem_all r, List.mem_map.mpr ⟨f, File.mem_all f, rfl⟩⟩

-- Named square abbreviations for readability in rules, tests, and certificates.
abbrev a1 : Sq := ⟨.fa, .r1⟩
abbrev b1 : Sq := ⟨.fb, .r1⟩
abbrev c1 : Sq := ⟨.fc, .r1⟩
abbrev d1 : Sq := ⟨.fd, .r1⟩
abbrev e1 : Sq := ⟨.fe, .r1⟩
abbrev f1 : Sq := ⟨.ff, .r1⟩
abbrev g1 : Sq := ⟨.fg, .r1⟩
abbrev h1 : Sq := ⟨.fh, .r1⟩
abbrev a2 : Sq := ⟨.fa, .r2⟩
abbrev b2 : Sq := ⟨.fb, .r2⟩
abbrev c2 : Sq := ⟨.fc, .r2⟩
abbrev d2 : Sq := ⟨.fd, .r2⟩
abbrev e2 : Sq := ⟨.fe, .r2⟩
abbrev f2 : Sq := ⟨.ff, .r2⟩
abbrev g2 : Sq := ⟨.fg, .r2⟩
abbrev h2 : Sq := ⟨.fh, .r2⟩
abbrev a3 : Sq := ⟨.fa, .r3⟩
abbrev b3 : Sq := ⟨.fb, .r3⟩
abbrev c3 : Sq := ⟨.fc, .r3⟩
abbrev d3 : Sq := ⟨.fd, .r3⟩
abbrev e3 : Sq := ⟨.fe, .r3⟩
abbrev f3 : Sq := ⟨.ff, .r3⟩
abbrev g3 : Sq := ⟨.fg, .r3⟩
abbrev h3 : Sq := ⟨.fh, .r3⟩
abbrev a4 : Sq := ⟨.fa, .r4⟩
abbrev b4 : Sq := ⟨.fb, .r4⟩
abbrev c4 : Sq := ⟨.fc, .r4⟩
abbrev d4 : Sq := ⟨.fd, .r4⟩
abbrev e4 : Sq := ⟨.fe, .r4⟩
abbrev f4 : Sq := ⟨.ff, .r4⟩
abbrev g4 : Sq := ⟨.fg, .r4⟩
abbrev h4 : Sq := ⟨.fh, .r4⟩
abbrev a5 : Sq := ⟨.fa, .r5⟩
abbrev b5 : Sq := ⟨.fb, .r5⟩
abbrev c5 : Sq := ⟨.fc, .r5⟩
abbrev d5 : Sq := ⟨.fd, .r5⟩
abbrev e5 : Sq := ⟨.fe, .r5⟩
abbrev f5 : Sq := ⟨.ff, .r5⟩
abbrev g5 : Sq := ⟨.fg, .r5⟩
abbrev h5 : Sq := ⟨.fh, .r5⟩
abbrev a6 : Sq := ⟨.fa, .r6⟩
abbrev b6 : Sq := ⟨.fb, .r6⟩
abbrev c6 : Sq := ⟨.fc, .r6⟩
abbrev d6 : Sq := ⟨.fd, .r6⟩
abbrev e6 : Sq := ⟨.fe, .r6⟩
abbrev f6 : Sq := ⟨.ff, .r6⟩
abbrev g6 : Sq := ⟨.fg, .r6⟩
abbrev h6 : Sq := ⟨.fh, .r6⟩
abbrev a7 : Sq := ⟨.fa, .r7⟩
abbrev b7 : Sq := ⟨.fb, .r7⟩
abbrev c7 : Sq := ⟨.fc, .r7⟩
abbrev d7 : Sq := ⟨.fd, .r7⟩
abbrev e7 : Sq := ⟨.fe, .r7⟩
abbrev f7 : Sq := ⟨.ff, .r7⟩
abbrev g7 : Sq := ⟨.fg, .r7⟩
abbrev h7 : Sq := ⟨.fh, .r7⟩
abbrev a8 : Sq := ⟨.fa, .r8⟩
abbrev b8 : Sq := ⟨.fb, .r8⟩
abbrev c8 : Sq := ⟨.fc, .r8⟩
abbrev d8 : Sq := ⟨.fd, .r8⟩
abbrev e8 : Sq := ⟨.fe, .r8⟩
abbrev f8 : Sq := ⟨.ff, .r8⟩
abbrev g8 : Sq := ⟨.fg, .r8⟩
abbrev h8 : Sq := ⟨.fh, .r8⟩

end Sq

def finiteTypeSq : FiniteType Sq where
  elems := Sq.all
  nodup := Sq.all_nodup
  complete := Sq.mem_all

/-- Six standard chess piece types. -/
inductive PieceKind where
  | pawn | knight | bishop | rook | queen | king
  deriving DecidableEq, Repr, Inhabited

namespace PieceKind

def all : List PieceKind :=
  [.pawn, .knight, .bishop, .rook, .queen, .king]

theorem all_nodup : all.Nodup := by decide

theorem mem_all (k : PieceKind) : k ∈ all := by
  cases k <;> decide

end PieceKind

def finiteTypePieceKind : FiniteType PieceKind where
  elems := PieceKind.all
  nodup := PieceKind.all_nodup
  complete := PieceKind.mem_all

/-- Four legal pawn promotion piece types. -/
inductive PromoKind where
  | knight | bishop | rook | queen
  deriving DecidableEq, Repr, Inhabited

namespace PromoKind

def toPieceKind : PromoKind → PieceKind
  | knight => .knight
  | bishop => .bishop
  | rook   => .rook
  | queen  => .queen

def all : List PromoKind :=
  [.knight, .bishop, .rook, .queen]

theorem toPieceKind_ne_pawn (pk : PromoKind) : pk.toPieceKind ≠ .pawn := by
  cases pk <;> decide

theorem toPieceKind_ne_king (pk : PromoKind) : pk.toPieceKind ≠ .king := by
  cases pk <;> decide

theorem all_nodup : all.Nodup := by decide

theorem mem_all (pk : PromoKind) : pk ∈ all := by
  cases pk <;> decide

end PromoKind

def finiteTypePromoKind : FiniteType PromoKind where
  elems := PromoKind.all
  nodup := PromoKind.all_nodup
  complete := PromoKind.mem_all

/-- Colored chess piece. -/
structure Piece where
  color : Color
  kind : PieceKind
  deriving DecidableEq, Repr

instance : Inhabited Piece := ⟨⟨.white, .pawn⟩⟩

namespace Piece

def flip (p : Piece) : Piece :=
  ⟨p.color.flip, p.kind⟩

@[simp] theorem flip_flip (p : Piece) : p.flip.flip = p := by
  cases p; simp [flip]

theorem flip_inj {p₁ p₂ : Piece} (h : p₁.flip = p₂.flip) : p₁ = p₂ := by
  have := congrArg flip h
  simpa using this

def all : List Piece :=
  ([Color.white, Color.black]).flatMap (fun c => PieceKind.all.map (fun k => ⟨c, k⟩))

theorem all_nodup : all.Nodup := by decide

theorem mem_all (p : Piece) : p ∈ all := by
  cases p with | mk c k => cases c <;> cases k <;> decide

-- Named piece constants for concise board definitions.
abbrev wp : Piece := ⟨.white, .pawn⟩
abbrev wn : Piece := ⟨.white, .knight⟩
abbrev wb : Piece := ⟨.white, .bishop⟩
abbrev wr : Piece := ⟨.white, .rook⟩
abbrev wq : Piece := ⟨.white, .queen⟩
abbrev wk : Piece := ⟨.white, .king⟩
abbrev bp : Piece := ⟨.black, .pawn⟩
abbrev bn : Piece := ⟨.black, .knight⟩
abbrev bb : Piece := ⟨.black, .bishop⟩
abbrev br : Piece := ⟨.black, .rook⟩
abbrev bq : Piece := ⟨.black, .queen⟩
abbrev bk : Piece := ⟨.black, .king⟩

end Piece

def finiteTypePiece : FiniteType Piece where
  elems := Piece.all
  nodup := Piece.all_nodup
  complete := Piece.mem_all

@[simp] theorem optPiece_map_flip_flip (p : Option Piece) :
    (p.map Piece.flip).map Piece.flip = p := by
  cases p with
  | none => rfl
  | some pc => simp

theorem optPiece_map_flip_beq_some (p : Option Piece) (q : Piece) :
    (p.map Piece.flip == some q.flip) = (p == some q) := by
  cases p with
  | none => rfl
  | some pc =>
    by_cases h : pc = q
    · subst h; simp
    · have hne : pc.flip ≠ q.flip := fun heq => h (Piece.flip_inj heq)
      have h1 : (some pc.flip == some q.flip) = false := by
        cases hEq : (some pc.flip == some q.flip) with
        | false => rfl
        | true => exact absurd (Option.some.inj (beq_iff_eq.mp hEq)) hne
      have h2 : (some pc == some q) = false := by
        cases hEq : (some pc == some q) with
        | false => rfl
        | true => exact absurd (Option.some.inj (beq_iff_eq.mp hEq)) h
      simpa using h1.trans h2.symm

/-!
## 2. Symbolic `FiniteType` Combinators
-/

private theorem nodup_append_of_disjoint {α : Type} {l₁ l₂ : List α}
    (h₁ : l₁.Nodup) (h₂ : l₂.Nodup) (hd : ∀ x, x ∈ l₁ → x ∉ l₂) :
    (l₁ ++ l₂).Nodup := by
  induction l₁ with
  | nil => exact h₂
  | cons a t ih =>
    rw [List.cons_append, List.nodup_cons]
    have ⟨ha, ht⟩ := List.nodup_cons.mp h₁
    refine ⟨?_, ih ht (fun x hx => hd x (List.mem_cons_of_mem a hx))⟩
    intro hmem
    rcases List.mem_append.mp hmem with h1 | h2
    · exact ha h1
    · exact hd a (List.mem_cons_self ..) h2

private theorem nodup_prod_list {α β : Type} {l₁ : List α} {l₂ : List β}
    (h₁ : l₁.Nodup) (h₂ : l₂.Nodup) :
    (l₁.flatMap (fun a => l₂.map (fun b => (a, b)))).Nodup := by
  induction l₁ with
  | nil => exact List.Pairwise.nil
  | cons a t ih =>
    have ⟨ha, ht⟩ := List.nodup_cons.mp h₁
    rw [List.flatMap_cons]
    refine nodup_append_of_disjoint ?_ (ih ht) ?_
    · exact List.Pairwise.map (fun b => (a, b))
        (fun _ _ hne hEq => hne (Prod.mk.inj hEq).2) h₂
    · intro x hx hmem
      rcases List.mem_map.mp hx with ⟨b, _, rfl⟩
      rcases List.mem_flatMap.mp hmem with ⟨a', ha', hx'⟩
      rcases List.mem_map.mp hx' with ⟨b', _, hEq⟩
      have haEq : a' = a := (Prod.mk.inj hEq).1
      exact ha (haEq ▸ ha')

/-- Symbolic `FiniteType` for `Option α`. -/
def finiteTypeOption {α : Type} (F : FiniteType α) : FiniteType (Option α) where
  elems := none :: F.elems.map some
  nodup := by
    rw [List.nodup_cons]
    refine ⟨?_, List.Pairwise.map some (fun _ _ hne hEq => hne (Option.some.inj hEq)) F.nodup⟩
    intro hmem
    rcases List.mem_map.mp hmem with ⟨a, _, hEq⟩
    cases hEq
  complete := fun x => by
    cases x with
    | none => exact List.mem_cons_self ..
    | some a => exact List.mem_cons_of_mem none (List.mem_map.mpr ⟨a, F.complete a, rfl⟩)

/-- Symbolic `FiniteType` for `α × β`. -/
def finiteTypeProd {α β : Type} (F : FiniteType α) (G : FiniteType β) : FiniteType (α × β) where
  elems := F.elems.flatMap (fun a => G.elems.map (fun b => (a, b)))
  nodup := nodup_prod_list F.nodup G.nodup
  complete := fun ⟨a, b⟩ =>
    List.mem_flatMap.mpr ⟨a, F.complete a, List.mem_map.mpr ⟨b, G.complete b, rfl⟩⟩

/-- Symbolic `FiniteType` transport along a bijection. -/
def finiteTypeOfEquiv {α β : Type} (F : FiniteType α)
    (toFun : α → β) (invFun : β → α)
    (left_inv : ∀ a, invFun (toFun a) = a)
    (right_inv : ∀ b, toFun (invFun b) = b) : FiniteType β where
  elems := F.elems.map toFun
  nodup := by
    refine List.Pairwise.map toFun (fun a₁ a₂ hne hEq => ?_) F.nodup
    apply hne
    have := congrArg invFun hEq
    simpa [left_inv] using this
  complete := fun b =>
    List.mem_map.mpr ⟨invFun b, F.complete (invFun b), right_inv b⟩

def finiteTypeBool : FiniteType Bool where
  elems := [false, true]
  nodup := by decide
  complete := fun b => by cases b <;> decide

def finiteTypeColor : FiniteType Color where
  elems := [.white, .black]
  nodup := by decide
  complete := fun c => by cases c <;> simp

def finiteTypeRights : FiniteType Rights :=
  finiteTypeOfEquiv
    (finiteTypeProd (finiteTypeProd finiteTypeBool finiteTypeBool)
                    (finiteTypeProd finiteTypeBool finiteTypeBool))
    (fun ⟨⟨wk, wq⟩, ⟨bk, bq⟩⟩ => ⟨wk, wq, bk, bq⟩)
    (fun r => ⟨⟨r.wk, r.wq⟩, ⟨r.bk, r.bq⟩⟩)
    (fun ⟨⟨_, _⟩, ⟨_, _⟩⟩ => rfl)
    (fun ⟨_, _, _, _⟩ => rfl)

def finiteTypeFullState {P E : Type} (FP : FiniteType P) (FE : FiniteType E) :
    FiniteType (FullState P E) :=
  finiteTypeOfEquiv
    (finiteTypeProd (finiteTypeProd FP finiteTypeColor)
                    (finiteTypeProd finiteTypeRights (finiteTypeOption FE)))
    (fun ⟨⟨p, t⟩, ⟨r, ep⟩⟩ => ⟨p, t, r, ep⟩)
    (fun s => ⟨⟨s.placement, s.turn⟩, ⟨s.rights, s.ep⟩⟩)
    (fun ⟨⟨_, _⟩, ⟨_, _⟩⟩ => rfl)
    (fun ⟨_, _, _, _⟩ => rfl)

/-!
## 3. Constructive `Nat` 8-Sum Helpers (Zero `Classical.choice`)
-/

private theorem nat_add_swap_right (a b c : Nat) : a + b + c = a + c + b := by
  rw [Nat.add_assoc, Nat.add_comm b c, ← Nat.add_assoc]

/-- Balanced 8-term `Nat` sum (`((a0+a1)+(a2+a3))+((a4+a5)+(a6+a7))`). -/
def sum8 (a0 a1 a2 a3 a4 a5 a6 a7 : Nat) : Nat :=
  ((a0 + a1) + (a2 + a3)) + ((a4 + a5) + (a6 + a7))

private theorem add_replace_left {a b p : Nat} : (p + b) + a = (a + b) + p := by
  rw [Nat.add_assoc, Nat.add_comm b a, ← Nat.add_assoc, Nat.add_comm p a, Nat.add_assoc, Nat.add_comm p b, ← Nat.add_assoc]

private theorem add_replace_right {a b p : Nat} : (a + p) + b = (a + b) + p :=
  nat_add_swap_right a p b

private theorem add_lift_left {x x' y a p : Nat} (h : x' + a = x + p) :
    (x' + y) + a = (x + y) + p := by
  rw [nat_add_swap_right x' y a, h, nat_add_swap_right x p y]

private theorem add_lift_right {x y y' a p : Nat} (h : y' + a = y + p) :
    (x + y') + a = (x + y) + p := by
  rw [Nat.add_assoc, h, ← Nat.add_assoc]

private theorem sum8_rev (a0 a1 a2 a3 a4 a5 a6 a7 : Nat) :
    sum8 a7 a6 a5 a4 a3 a2 a1 a0 = sum8 a0 a1 a2 a3 a4 a5 a6 a7 := by
  unfold sum8
  rw [Nat.add_comm a7 a6, Nat.add_comm a5 a4, Nat.add_comm a3 a2, Nat.add_comm a1 a0]
  rw [Nat.add_comm (a6 + a7) (a4 + a5), Nat.add_comm (a2 + a3) (a0 + a1)]
  rw [Nat.add_comm ((a4 + a5) + (a6 + a7))]

private theorem sum8_le {a0 a1 a2 a3 a4 a5 a6 a7 M : Nat}
    (h0 : a0 ≤ M) (h1 : a1 ≤ M) (h2 : a2 ≤ M) (h3 : a3 ≤ M)
    (h4 : a4 ≤ M) (h5 : a5 ≤ M) (h6 : a6 ≤ M) (h7 : a7 ≤ M) :
    sum8 a0 a1 a2 a3 a4 a5 a6 a7 ≤ 8 * M := by
  unfold sum8
  have s01 : a0 + a1 ≤ M + M := Nat.add_le_add h0 h1
  have s23 : a2 + a3 ≤ M + M := Nat.add_le_add h2 h3
  have s45 : a4 + a5 ≤ M + M := Nat.add_le_add h4 h5
  have s67 : a6 + a7 ≤ M + M := Nat.add_le_add h6 h7
  have s03 : (a0 + a1) + (a2 + a3) ≤ (M + M) + (M + M) := Nat.add_le_add s01 s23
  have s47 : (a4 + a5) + (a6 + a7) ≤ (M + M) + (M + M) := Nat.add_le_add s45 s67
  have sall : ((a0 + a1) + (a2 + a3)) + ((a4 + a5) + (a6 + a7)) ≤
              ((M + M) + (M + M)) + ((M + M) + (M + M)) := Nat.add_le_add s03 s47
  have h8 : ((M + M) + (M + M)) + ((M + M) + (M + M)) = 8 * M := by
    have h2 : M + M = 2 * M := by rw [Nat.two_mul]
    rw [h2, ← Nat.add_mul, ← Nat.add_mul]
  exact h8 ▸ sall

private theorem sum8_eq_zero {a0 a1 a2 a3 a4 a5 a6 a7 : Nat}
    (h0 : a0 = 0) (h1 : a1 = 0) (h2 : a2 = 0) (h3 : a3 = 0)
    (h4 : a4 = 0) (h5 : a5 = 0) (h6 : a6 = 0) (h7 : a7 = 0) :
    sum8 a0 a1 a2 a3 a4 a5 a6 a7 = 0 := by
  rw [h0, h1, h2, h3, h4, h5, h6, h7]; rfl

/-!
## 4. Balanced 2-Level 8×8 Board (`Row` and `Board`)
-/

/-- One rank (8 files `c0..c7` corresponding to `a..h`). -/
structure Row where
  c0 : Option Piece
  c1 : Option Piece
  c2 : Option Piece
  c3 : Option Piece
  c4 : Option Piece
  c5 : Option Piece
  c6 : Option Piece
  c7 : Option Piece
  deriving DecidableEq, Repr, Inhabited

namespace Row

def empty : Row :=
  ⟨none, none, none, none, none, none, none, none⟩

def get (row : Row) : File → Option Piece
  | .fa => row.c0 | .fb => row.c1 | .fc => row.c2 | .fd => row.c3
  | .fe => row.c4 | .ff => row.c5 | .fg => row.c6 | .fh => row.c7

def set (row : Row) (f : File) (p : Option Piece) : Row :=
  match f with
  | .fa => { row with c0 := p }
  | .fb => { row with c1 := p }
  | .fc => { row with c2 := p }
  | .fd => { row with c3 := p }
  | .fe => { row with c4 := p }
  | .ff => { row with c5 := p }
  | .fg => { row with c6 := p }
  | .fh => { row with c7 := p }

/-- Flips the color of every piece on the row. -/
def mirror (row : Row) : Row where
  c0 := row.c0.map Piece.flip
  c1 := row.c1.map Piece.flip
  c2 := row.c2.map Piece.flip
  c3 := row.c3.map Piece.flip
  c4 := row.c4.map Piece.flip
  c5 := row.c5.map Piece.flip
  c6 := row.c6.map Piece.flip
  c7 := row.c7.map Piece.flip

@[simp] theorem get_empty (f : File) : empty.get f = none := by
  cases f <;> rfl

@[simp] theorem get_set_same (row : Row) (f : File) (p : Option Piece) :
    (row.set f p).get f = p := by
  cases f <;> rfl

theorem get_set_ne (row : Row) {f₁ f₂ : File} (h : f₁ ≠ f₂) (p : Option Piece) :
    (row.set f₁ p).get f₂ = row.get f₂ := by
  cases f₁ <;> cases f₂ <;> first | exact absurd rfl h | rfl

theorem ext {r₁ r₂ : Row} (h : ∀ f, r₁.get f = r₂.get f) : r₁ = r₂ := by
  cases r₁; cases r₂
  have h0 := h .fa; have h1 := h .fb; have h2 := h .fc; have h3 := h .fd
  have h4 := h .fe; have h5 := h .ff; have h6 := h .fg; have h7 := h .fh
  dsimp [get] at h0 h1 h2 h3 h4 h5 h6 h7
  subst h0; subst h1; subst h2; subst h3; subst h4; subst h5; subst h6; subst h7
  rfl

@[simp] theorem set_get (row : Row) (f : File) : row.set f (row.get f) = row := by
  cases row; cases f <;> rfl

@[simp] theorem set_set_same (row : Row) (f : File) (p₁ p₂ : Option Piece) :
    (row.set f p₁).set f p₂ = row.set f p₂ := by
  cases row; cases f <;> rfl

theorem set_set_comm (row : Row) {f₁ f₂ : File} (h : f₁ ≠ f₂) (p₁ p₂ : Option Piece) :
    (row.set f₁ p₁).set f₂ p₂ = (row.set f₂ p₂).set f₁ p₁ := by
  cases row; cases f₁ <;> cases f₂ <;> first | exact absurd rfl h | rfl

@[simp] theorem mirror_invol (row : Row) : row.mirror.mirror = row := by
  cases row
  simp only [mirror, optPiece_map_flip_flip]

@[simp] theorem get_mirror (row : Row) (f : File) :
    row.mirror.get f = (row.get f).map Piece.flip := by
  cases f <;> rfl

theorem set_mirror (row : Row) (f : File) (p : Option Piece) :
    (row.set f p).mirror = row.mirror.set f (p.map Piece.flip) := by
  cases row; cases f <;> rfl

/-- Additive fold over the 8 cells of a row (zero list allocation). -/
def sumCells (w : Option Piece → Nat) (row : Row) : Nat :=
  sum8 (w row.c0) (w row.c1) (w row.c2) (w row.c3)
       (w row.c4) (w row.c5) (w row.c6) (w row.c7)

theorem sumCells_set (w : Option Piece → Nat) (row : Row) (f : File) (p : Option Piece) :
    (row.set f p).sumCells w + w (row.get f) = row.sumCells w + w p := by
  cases f <;> dsimp [set, get, sumCells, sum8]
  · exact add_lift_left (add_lift_left add_replace_left)
  · exact add_lift_left (add_lift_left add_replace_right)
  · exact add_lift_left (add_lift_right add_replace_left)
  · exact add_lift_left (add_lift_right add_replace_right)
  · exact add_lift_right (add_lift_left add_replace_left)
  · exact add_lift_right (add_lift_left add_replace_right)
  · exact add_lift_right (add_lift_right add_replace_left)
  · exact add_lift_right (add_lift_right add_replace_right)

theorem get_weight_le_sumCells (w : Option Piece → Nat) (row : Row) (f : File) :
    w (row.get f) ≤ row.sumCells w := by
  cases f <;> dsimp [get, sumCells, sum8]
  · exact Nat.le_trans (Nat.le_trans (Nat.le_add_right ..) (Nat.le_add_right ..)) (Nat.le_add_right ..)
  · exact Nat.le_trans (Nat.le_trans (Nat.le_add_left ..) (Nat.le_add_right ..)) (Nat.le_add_right ..)
  · exact Nat.le_trans (Nat.le_trans (Nat.le_add_right ..) (Nat.le_add_left ..)) (Nat.le_add_right ..)
  · exact Nat.le_trans (Nat.le_trans (Nat.le_add_left ..) (Nat.le_add_left ..)) (Nat.le_add_right ..)
  · exact Nat.le_trans (Nat.le_trans (Nat.le_add_right ..) (Nat.le_add_right ..)) (Nat.le_add_left ..)
  · exact Nat.le_trans (Nat.le_trans (Nat.le_add_left ..) (Nat.le_add_right ..)) (Nat.le_add_left ..)
  · exact Nat.le_trans (Nat.le_trans (Nat.le_add_right ..) (Nat.le_add_left ..)) (Nat.le_add_left ..)
  · exact Nat.le_trans (Nat.le_trans (Nat.le_add_left ..) (Nat.le_add_left ..)) (Nat.le_add_left ..)

theorem sumCells_mirror {w₁ w₂ : Option Piece → Nat}
    (h : ∀ p, w₂ (p.map Piece.flip) = w₁ p) (row : Row) :
    row.mirror.sumCells w₂ = row.sumCells w₁ := by
  dsimp [mirror, sumCells]
  simp only [h]

theorem sumCells_le {w : Option Piece → Nat} {M : Nat}
    (h : ∀ p, w p ≤ M) (row : Row) :
    row.sumCells w ≤ 8 * M :=
  sum8_le (h row.c0) (h row.c1) (h row.c2) (h row.c3)
          (h row.c4) (h row.c5) (h row.c6) (h row.c7)

/-- First file in the row whose cell satisfies `pred`, if any. -/
def findFile (pred : Option Piece → Bool) (row : Row) : Option File :=
  if pred row.c0 then some .fa
  else if pred row.c1 then some .fb
  else if pred row.c2 then some .fc
  else if pred row.c3 then some .fd
  else if pred row.c4 then some .fe
  else if pred row.c5 then some .ff
  else if pred row.c6 then some .fg
  else if pred row.c7 then some .fh
  else none

theorem findFile_some {pred : Option Piece → Bool} {row : Row} {f : File}
    (h : row.findFile pred = some f) : pred (row.get f) = true := by
  unfold findFile at h
  split at h
  · cases h; simpa [get]
  split at h
  · cases h; simpa [get]
  split at h
  · cases h; simpa [get]
  split at h
  · cases h; simpa [get]
  split at h
  · cases h; simpa [get]
  split at h
  · cases h; simpa [get]
  split at h
  · cases h; simpa [get]
  split at h
  · cases h; simpa [get]
  cases h

theorem findFile_none_iff {pred : Option Piece → Bool} {row : Row} :
    row.findFile pred = none ↔ ∀ f, pred (row.get f) = false := by
  unfold findFile
  constructor
  · intro h f
    split at h
    · cases h
    split at h
    · cases h
    split at h
    · cases h
    split at h
    · cases h
    split at h
    · cases h
    split at h
    · cases h
    split at h
    · cases h
    split at h
    · cases h
    cases f <;> simp_all [get]
  · intro hall
    have h0 := hall .fa; have h1 := hall .fb; have h2 := hall .fc; have h3 := hall .fd
    have h4 := hall .fe; have h5 := hall .ff; have h6 := hall .fg; have h7 := hall .fh
    dsimp [get] at h0 h1 h2 h3 h4 h5 h6 h7
    simp [h0, h1, h2, h3, h4, h5, h6, h7]

end Row

/-- Balanced 8×8 chessboard: 8 rows `r0..r7` corresponding to ranks `1..8`. -/
structure Board where
  r0 : Row
  r1 : Row
  r2 : Row
  r3 : Row
  r4 : Row
  r5 : Row
  r6 : Row
  r7 : Row
  deriving DecidableEq, Repr, Inhabited

/-- Symbolic `FiniteType Row` (depth-3 product of `Option Piece`, zero enumeration). -/
def finiteTypeRow : FiniteType Row :=
  let F1 := finiteTypeOption finiteTypePiece
  let F2 := finiteTypeProd F1 F1
  let F4 := finiteTypeProd F2 F2
  let F8 := finiteTypeProd F4 F4
  finiteTypeOfEquiv F8
    (fun ⟨⟨⟨c0, c1⟩, ⟨c2, c3⟩⟩, ⟨⟨c4, c5⟩, ⟨c6, c7⟩⟩⟩ => ⟨c0, c1, c2, c3, c4, c5, c6, c7⟩)
    (fun r => ⟨⟨⟨r.c0, r.c1⟩, ⟨r.c2, r.c3⟩⟩, ⟨⟨r.c4, r.c5⟩, ⟨r.c6, r.c7⟩⟩⟩)
    (fun ⟨⟨⟨_, _⟩, ⟨_, _⟩⟩, ⟨⟨_, _⟩, ⟨_, _⟩⟩⟩ => rfl)
    (fun ⟨_, _, _, _, _, _, _, _⟩ => rfl)

/-- Symbolic `FiniteType Board` (depth-3 product of `Row`, zero kernel enumeration of 13^64). -/
def finiteTypeBoard : FiniteType Board :=
  let R2 := finiteTypeProd finiteTypeRow finiteTypeRow
  let R4 := finiteTypeProd R2 R2
  let R8 := finiteTypeProd R4 R4
  finiteTypeOfEquiv R8
    (fun ⟨⟨⟨r0, r1⟩, ⟨r2, r3⟩⟩, ⟨⟨r4, r5⟩, ⟨r6, r7⟩⟩⟩ => ⟨r0, r1, r2, r3, r4, r5, r6, r7⟩)
    (fun b => ⟨⟨⟨b.r0, b.r1⟩, ⟨b.r2, b.r3⟩⟩, ⟨⟨b.r4, b.r5⟩, ⟨b.r6, b.r7⟩⟩⟩)
    (fun ⟨⟨⟨_, _⟩, ⟨_, _⟩⟩, ⟨⟨_, _⟩, ⟨_, _⟩⟩⟩ => rfl)
    (fun ⟨_, _, _, _, _, _, _, _⟩ => rfl)

namespace Board

def empty : Board :=
  ⟨Row.empty, Row.empty, Row.empty, Row.empty,
   Row.empty, Row.empty, Row.empty, Row.empty⟩

def getRow (b : Board) : Rank → Row
  | .r1 => b.r0 | .r2 => b.r1 | .r3 => b.r2 | .r4 => b.r3
  | .r5 => b.r4 | .r6 => b.r5 | .r7 => b.r6 | .r8 => b.r7

def setRow (b : Board) (r : Rank) (row : Row) : Board :=
  match r with
  | .r1 => { b with r0 := row }
  | .r2 => { b with r1 := row }
  | .r3 => { b with r2 := row }
  | .r4 => { b with r3 := row }
  | .r5 => { b with r4 := row }
  | .r6 => { b with r5 := row }
  | .r7 => { b with r6 := row }
  | .r8 => { b with r7 := row }

def get (b : Board) (s : Sq) : Option Piece :=
  match s.rank with
  | .r1 => b.r0.get s.file
  | .r2 => b.r1.get s.file
  | .r3 => b.r2.get s.file
  | .r4 => b.r3.get s.file
  | .r5 => b.r4.get s.file
  | .r6 => b.r5.get s.file
  | .r7 => b.r6.get s.file
  | .r8 => b.r7.get s.file

def set (b : Board) (s : Sq) (p : Option Piece) : Board :=
  match s.rank with
  | .r1 => { b with r0 := b.r0.set s.file p }
  | .r2 => { b with r1 := b.r1.set s.file p }
  | .r3 => { b with r2 := b.r2.set s.file p }
  | .r4 => { b with r3 := b.r3.set s.file p }
  | .r5 => { b with r4 := b.r4.set s.file p }
  | .r6 => { b with r5 := b.r5.set s.file p }
  | .r7 => { b with r6 := b.r6.set s.file p }
  | .r8 => { b with r7 := b.r7.set s.file p }

/-- Color-swapping rank-flipping mirror involution `J` on the 8×8 board. -/
def mirror (b : Board) : Board where
  r0 := b.r7.mirror
  r1 := b.r6.mirror
  r2 := b.r5.mirror
  r3 := b.r4.mirror
  r4 := b.r3.mirror
  r5 := b.r2.mirror
  r6 := b.r1.mirror
  r7 := b.r0.mirror

theorem get_eq_getRow_get (b : Board) (s : Sq) : b.get s = (b.getRow s.rank).get s.file := by
  cases s with | mk f r => cases r <;> rfl

@[simp] theorem get_empty (s : Sq) : empty.get s = none := by
  cases s with | mk f r => cases r <;> simp [empty, get]

@[simp] theorem get_set_same (b : Board) (s : Sq) (p : Option Piece) :
    (b.set s p).get s = p := by
  cases s with | mk f r => cases r <;> simp [set, get]

theorem get_set_ne (b : Board) {s₁ s₂ : Sq} (h : s₁ ≠ s₂) (p : Option Piece) :
    (b.set s₁ p).get s₂ = b.get s₂ := by
  cases s₁ with | mk f₁ r₁ =>
  cases s₂ with | mk f₂ r₂ =>
  by_cases hr : r₁ = r₂
  · subst hr
    have hf : f₁ ≠ f₂ := fun hEq => h (by subst hEq; rfl)
    cases r₁ <;> exact Row.get_set_ne _ hf p
  · cases r₁ <;> cases r₂ <;> first | exact absurd rfl hr | rfl

theorem ext {b₁ b₂ : Board} (h : ∀ s, b₁.get s = b₂.get s) : b₁ = b₂ := by
  cases b₁; cases b₂
  have hr0 : _ = _ := Row.ext (fun f => h ⟨f, .r1⟩)
  have hr1 : _ = _ := Row.ext (fun f => h ⟨f, .r2⟩)
  have hr2 : _ = _ := Row.ext (fun f => h ⟨f, .r3⟩)
  have hr3 : _ = _ := Row.ext (fun f => h ⟨f, .r4⟩)
  have hr4 : _ = _ := Row.ext (fun f => h ⟨f, .r5⟩)
  have hr5 : _ = _ := Row.ext (fun f => h ⟨f, .r6⟩)
  have hr6 : _ = _ := Row.ext (fun f => h ⟨f, .r7⟩)
  have hr7 : _ = _ := Row.ext (fun f => h ⟨f, .r8⟩)
  subst hr0; subst hr1; subst hr2; subst hr3; subst hr4; subst hr5; subst hr6; subst hr7
  rfl

@[simp] theorem set_get (b : Board) (s : Sq) : b.set s (b.get s) = b := by
  apply ext
  intro s'
  by_cases h : s = s'
  · subst h; exact get_set_same b s (b.get s)
  · exact get_set_ne b h (b.get s)

@[simp] theorem set_set_same (b : Board) (s : Sq) (p₁ p₂ : Option Piece) :
    (b.set s p₁).set s p₂ = b.set s p₂ := by
  apply ext
  intro s'
  by_cases h : s = s'
  · subst h; simp
  · rw [get_set_ne _ h, get_set_ne _ h, get_set_ne _ h]

theorem set_set_comm (b : Board) {s₁ s₂ : Sq} (h : s₁ ≠ s₂) (p₁ p₂ : Option Piece) :
    (b.set s₁ p₁).set s₂ p₂ = (b.set s₂ p₂).set s₁ p₁ := by
  apply ext
  intro s
  by_cases h1 : s₁ = s
  · subst h1
    rw [get_set_ne _ h.symm, get_set_same, get_set_same]
  · by_cases h2 : s₂ = s
    · subst h2
      rw [get_set_same, get_set_ne _ h1, get_set_same]
    · rw [get_set_ne _ h2, get_set_ne _ h1, get_set_ne _ h1, get_set_ne _ h2]

@[simp] theorem mirror_invol (b : Board) : b.mirror.mirror = b := by
  cases b
  simp [mirror]

theorem mirror_inj {b₁ b₂ : Board} (h : b₁.mirror = b₂.mirror) : b₁ = b₂ := by
  have := congrArg mirror h
  simpa using this

@[simp] theorem get_mirror (b : Board) (s : Sq) :
    b.mirror.get s = (b.get s.flipRank).map Piece.flip := by
  cases s with | mk f r =>
  cases r <;> simp [mirror, get, Sq.flipRank, Rank.flip]

theorem set_mirror (b : Board) (s : Sq) (p : Option Piece) :
    (b.set s p).mirror = b.mirror.set s.flipRank (p.map Piece.flip) := by
  cases b
  cases s with | mk f r =>
  cases r <;> simp [set, mirror, Sq.flipRank, Rank.flip, Row.set_mirror]

/-!
## 5. Standard FIDE #518 Starting Position
-/

def startRank1 : Row :=
  ⟨some .wr, some .wn, some .wb, some .wq, some .wk, some .wb, some .wn, some .wr⟩

def startRank2 : Row :=
  ⟨some .wp, some .wp, some .wp, some .wp, some .wp, some .wp, some .wp, some .wp⟩

def startRank7 : Row :=
  ⟨some .bp, some .bp, some .bp, some .bp, some .bp, some .bp, some .bp, some .bp⟩

def startRank8 : Row :=
  ⟨some .br, some .bn, some .bb, some .bq, some .bk, some .bb, some .bn, some .br⟩

end Board

/-- Standard FIDE (#518) starting chessboard position. -/
def startBoard : Board :=
  ⟨Board.startRank1, Board.startRank2, Row.empty, Row.empty,
   Row.empty, Row.empty, Board.startRank7, Board.startRank8⟩

@[simp] theorem startBoard_mirror : startBoard.mirror = startBoard := rfl

/-!
## 6. Fast Quantifiers, Counters, King Lookup, and Progress Rank (`M8` Lemma 3.1)
-/

/-- Short-circuiting existential test over all 8 files. -/
def anyFile (p : File → Bool) : Bool :=
  p .fa || p .fb || p .fc || p .fd || p .fe || p .ff || p .fg || p .fh

/-- Short-circuiting existential test over all 64 squares. -/
def anySq (p : Sq → Bool) : Bool :=
  anyFile (fun f => p ⟨f, .r1⟩) || anyFile (fun f => p ⟨f, .r2⟩) ||
  anyFile (fun f => p ⟨f, .r3⟩) || anyFile (fun f => p ⟨f, .r4⟩) ||
  anyFile (fun f => p ⟨f, .r5⟩) || anyFile (fun f => p ⟨f, .r6⟩) ||
  anyFile (fun f => p ⟨f, .r7⟩) || anyFile (fun f => p ⟨f, .r8⟩)

theorem anyFile_eq_true_iff (p : File → Bool) :
    anyFile p = true ↔ ∃ f : File, p f = true := by
  unfold anyFile
  simp only [Bool.or_eq_true]
  constructor
  · intro h
    rcases h with (((((((h | h) | h) | h) | h) | h) | h) | h)
    · exact ⟨.fa, h⟩
    · exact ⟨.fb, h⟩
    · exact ⟨.fc, h⟩
    · exact ⟨.fd, h⟩
    · exact ⟨.fe, h⟩
    · exact ⟨.ff, h⟩
    · exact ⟨.fg, h⟩
    · exact ⟨.fh, h⟩
  · rintro ⟨f, hf⟩
    cases f <;> simp [hf]

theorem anyFile_eq_false_iff (p : File → Bool) :
    anyFile p = false ↔ ∀ f : File, p f = false := by
  constructor
  · intro h f
    cases hpf : p f with
    | false => rfl
    | true =>
      have ht : anyFile p = true := (anyFile_eq_true_iff p).mpr ⟨f, hpf⟩
      rw [h] at ht; cases ht
  · intro hall
    cases h : anyFile p with
    | false => rfl
    | true =>
      rcases (anyFile_eq_true_iff p).mp h with ⟨f, hf⟩
      rw [hall f] at hf; cases hf

theorem anySq_eq_true_iff (p : Sq → Bool) :
    anySq p = true ↔ ∃ s : Sq, p s = true := by
  unfold anySq
  simp only [Bool.or_eq_true, anyFile_eq_true_iff]
  constructor
  · intro h
    rcases h with (((((((⟨f, hf⟩ | ⟨f, hf⟩) | ⟨f, hf⟩) | ⟨f, hf⟩) | ⟨f, hf⟩) | ⟨f, hf⟩) | ⟨f, hf⟩) | ⟨f, hf⟩)
    · exact ⟨⟨f, .r1⟩, hf⟩
    · exact ⟨⟨f, .r2⟩, hf⟩
    · exact ⟨⟨f, .r3⟩, hf⟩
    · exact ⟨⟨f, .r4⟩, hf⟩
    · exact ⟨⟨f, .r5⟩, hf⟩
    · exact ⟨⟨f, .r6⟩, hf⟩
    · exact ⟨⟨f, .r7⟩, hf⟩
    · exact ⟨⟨f, .r8⟩, hf⟩
  · rintro ⟨⟨f, r⟩, hs⟩
    cases r
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inl ⟨f, hs⟩))))))
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inr ⟨f, hs⟩))))))
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inl (Or.inr ⟨f, hs⟩)))))
    · exact Or.inl (Or.inl (Or.inl (Or.inl (Or.inr ⟨f, hs⟩))))
    · exact Or.inl (Or.inl (Or.inl (Or.inr ⟨f, hs⟩)))
    · exact Or.inl (Or.inl (Or.inr ⟨f, hs⟩))
    · exact Or.inl (Or.inr ⟨f, hs⟩)
    · exact Or.inr ⟨f, hs⟩

theorem anySq_eq_false_iff (p : Sq → Bool) :
    anySq p = false ↔ ∀ s : Sq, p s = false := by
  constructor
  · intro h s
    cases hps : p s with
    | false => rfl
    | true =>
      have ht : anySq p = true := (anySq_eq_true_iff p).mpr ⟨s, hps⟩
      rw [h] at ht; cases ht
  · intro hall
    cases h : anySq p with
    | false => rfl
    | true =>
      rcases (anySq_eq_true_iff p).mp h with ⟨s, hs⟩
      rw [hall s] at hs; cases hs

theorem anySq_congr {p q : Sq → Bool} (h : ∀ s, p s = q s) :
    anySq p = anySq q := by
  cases hp : anySq p with
  | true =>
    rcases (anySq_eq_true_iff p).mp hp with ⟨s, hs⟩
    exact ((anySq_eq_true_iff q).mpr ⟨s, by rw [← h s]; exact hs⟩).symm
  | false =>
    have hall := (anySq_eq_false_iff p).mp hp
    exact ((anySq_eq_false_iff q).mpr (fun s => by rw [← h s]; exact hall s)).symm

theorem anySq_flipRank (p : Sq → Bool) :
    anySq (fun s => p s.flipRank) = anySq p := by
  cases h : anySq p with
  | true =>
    rcases (anySq_eq_true_iff p).mp h with ⟨s, hs⟩
    exact (anySq_eq_true_iff _).mpr ⟨s.flipRank, by simpa using hs⟩
  | false =>
    have hall := (anySq_eq_false_iff p).mp h
    exact (anySq_eq_false_iff _).mpr (fun s => hall s.flipRank)

/-- Cell-weight helpers (explicit non-sparse matches, zero axioms). -/
def boolNat (b : Bool) : Nat := if b then 1 else 0

def isPawn : Option Piece → Bool
  | none => false
  | some p => p.kind == .pawn

def isColor (c : Color) : Option Piece → Bool
  | none => false
  | some p => p.color == c

def isKingOf (c : Color) : Option Piece → Bool
  | none => false
  | some p => (p.color == c) && (p.kind == .king)

def pieceWeight (p : Option Piece) : Nat := boolNat p.isSome

def pawnWeight (p : Option Piece) : Nat := boolNat (isPawn p)

def colorWeight (c : Color) (p : Option Piece) : Nat := boolNat (isColor c p)

def kingWeight (c : Color) (p : Option Piece) : Nat := boolNat (isKingOf c p)

/-- Pawn advancement contribution of a cell on rank `r`:
    `r.toNat` for a White pawn, `7 - r.toNat` for a Black pawn, `0` otherwise. -/
def pawnAdvWeight (r : Rank) : Option Piece → Nat
  | none => 0
  | some p =>
    match p.kind with
    | .pawn =>
      match p.color with
      | .white => r.toNat
      | .black => 7 - r.toNat
    | .knight => 0
    | .bishop => 0
    | .rook => 0
    | .queen => 0
    | .king => 0

theorem boolNat_le (b : Bool) : boolNat b ≤ 1 := by
  cases b <;> decide

theorem pieceWeight_flip (p : Option Piece) :
    pieceWeight (p.map Piece.flip) = pieceWeight p := by
  cases p <;> rfl

theorem pawnWeight_flip (p : Option Piece) :
    pawnWeight (p.map Piece.flip) = pawnWeight p := by
  cases p with
  | none => rfl
  | some pc => cases pc with | mk c k => cases c <;> cases k <;> rfl

theorem colorWeight_flip (c : Color) (p : Option Piece) :
    colorWeight c.flip (p.map Piece.flip) = colorWeight c p := by
  cases p with
  | none => rfl
  | some pc => cases pc with | mk pc' k => cases c <;> cases pc' <;> rfl

theorem kingWeight_flip (c : Color) (p : Option Piece) :
    kingWeight c.flip (p.map Piece.flip) = kingWeight c p := by
  cases p with
  | none => rfl
  | some pc => cases pc with | mk pc' k => cases c <;> cases pc' <;> cases k <;> rfl

theorem pawnAdvWeight_flip (r : Rank) (p : Option Piece) :
    pawnAdvWeight r.flip (p.map Piece.flip) = pawnAdvWeight r p := by
  cases p with
  | none => rfl
  | some pc =>
    cases pc with | mk c k =>
    cases k <;> cases c <;> cases r <;> rfl

theorem pieceWeight_le (p : Option Piece) : pieceWeight p ≤ 1 :=
  boolNat_le _

theorem pawnWeight_le (p : Option Piece) : pawnWeight p ≤ 1 :=
  boolNat_le _

theorem colorWeight_le (c : Color) (p : Option Piece) : colorWeight c p ≤ 1 :=
  boolNat_le _

theorem pawnAdvWeight_le (r : Rank) (p : Option Piece) : pawnAdvWeight r p ≤ 7 := by
  cases p with
  | none => exact Nat.zero_le 7
  | some pc =>
    cases pc with | mk c k =>
    cases k <;> cases c <;> cases r <;> decide

namespace Board

/-- Additive fold over all 64 cells of a board (zero list allocation). -/
def sumCells (w : Rank → Option Piece → Nat) (b : Board) : Nat :=
  sum8 (b.r0.sumCells (w .r1)) (b.r1.sumCells (w .r2))
       (b.r2.sumCells (w .r3)) (b.r3.sumCells (w .r4))
       (b.r4.sumCells (w .r5)) (b.r5.sumCells (w .r6))
       (b.r6.sumCells (w .r7)) (b.r7.sumCells (w .r8))

theorem sumCells_set (w : Rank → Option Piece → Nat) (b : Board) (s : Sq) (p : Option Piece) :
    (b.set s p).sumCells w + w s.rank (b.get s) = b.sumCells w + w s.rank p := by
  cases s with | mk f r =>
  cases r <;> dsimp [set, get, sumCells, sum8]
  · exact add_lift_left (add_lift_left (add_lift_left (Row.sumCells_set (w .r1) b.r0 f p)))
  · exact add_lift_left (add_lift_left (add_lift_right (Row.sumCells_set (w .r2) b.r1 f p)))
  · exact add_lift_left (add_lift_right (add_lift_left (Row.sumCells_set (w .r3) b.r2 f p)))
  · exact add_lift_left (add_lift_right (add_lift_right (Row.sumCells_set (w .r4) b.r3 f p)))
  · exact add_lift_right (add_lift_left (add_lift_left (Row.sumCells_set (w .r5) b.r4 f p)))
  · exact add_lift_right (add_lift_left (add_lift_right (Row.sumCells_set (w .r6) b.r5 f p)))
  · exact add_lift_right (add_lift_right (add_lift_left (Row.sumCells_set (w .r7) b.r6 f p)))
  · exact add_lift_right (add_lift_right (add_lift_right (Row.sumCells_set (w .r8) b.r7 f p)))

theorem get_weight_le_sumCells (w : Rank → Option Piece → Nat) (b : Board) (s : Sq) :
    w s.rank (b.get s) ≤ b.sumCells w := by
  cases s with | mk f r =>
  cases r <;> dsimp [get, sumCells, sum8]
  · exact Nat.le_trans (Row.get_weight_le_sumCells (w .r1) b.r0 f)
      (Nat.le_trans (Nat.le_trans (Nat.le_add_right ..) (Nat.le_add_right ..)) (Nat.le_add_right ..))
  · exact Nat.le_trans (Row.get_weight_le_sumCells (w .r2) b.r1 f)
      (Nat.le_trans (Nat.le_trans (Nat.le_add_left ..) (Nat.le_add_right ..)) (Nat.le_add_right ..))
  · exact Nat.le_trans (Row.get_weight_le_sumCells (w .r3) b.r2 f)
      (Nat.le_trans (Nat.le_trans (Nat.le_add_right ..) (Nat.le_add_left ..)) (Nat.le_add_right ..))
  · exact Nat.le_trans (Row.get_weight_le_sumCells (w .r4) b.r3 f)
      (Nat.le_trans (Nat.le_trans (Nat.le_add_left ..) (Nat.le_add_left ..)) (Nat.le_add_right ..))
  · exact Nat.le_trans (Row.get_weight_le_sumCells (w .r5) b.r4 f)
      (Nat.le_trans (Nat.le_trans (Nat.le_add_right ..) (Nat.le_add_right ..)) (Nat.le_add_left ..))
  · exact Nat.le_trans (Row.get_weight_le_sumCells (w .r6) b.r5 f)
      (Nat.le_trans (Nat.le_trans (Nat.le_add_left ..) (Nat.le_add_right ..)) (Nat.le_add_left ..))
  · exact Nat.le_trans (Row.get_weight_le_sumCells (w .r7) b.r6 f)
      (Nat.le_trans (Nat.le_trans (Nat.le_add_right ..) (Nat.le_add_left ..)) (Nat.le_add_left ..))
  · exact Nat.le_trans (Row.get_weight_le_sumCells (w .r8) b.r7 f)
      (Nat.le_trans (Nat.le_trans (Nat.le_add_left ..) (Nat.le_add_left ..)) (Nat.le_add_left ..))

theorem sumCells_mirror {w₁ w₂ : Rank → Option Piece → Nat}
    (h : ∀ r p, w₂ r.flip (p.map Piece.flip) = w₁ r p) (b : Board) :
    b.mirror.sumCells w₂ = b.sumCells w₁ := by
  dsimp [mirror, sumCells]
  have h0 : b.r7.mirror.sumCells (w₂ .r1) = b.r7.sumCells (w₁ .r8) := Row.sumCells_mirror (h .r8) b.r7
  have h1 : b.r6.mirror.sumCells (w₂ .r2) = b.r6.sumCells (w₁ .r7) := Row.sumCells_mirror (h .r7) b.r6
  have h2 : b.r5.mirror.sumCells (w₂ .r3) = b.r5.sumCells (w₁ .r6) := Row.sumCells_mirror (h .r6) b.r5
  have h3 : b.r4.mirror.sumCells (w₂ .r4) = b.r4.sumCells (w₁ .r5) := Row.sumCells_mirror (h .r5) b.r4
  have h4 : b.r3.mirror.sumCells (w₂ .r5) = b.r3.sumCells (w₁ .r4) := Row.sumCells_mirror (h .r4) b.r3
  have h5 : b.r2.mirror.sumCells (w₂ .r6) = b.r2.sumCells (w₁ .r3) := Row.sumCells_mirror (h .r3) b.r2
  have h6 : b.r1.mirror.sumCells (w₂ .r7) = b.r1.sumCells (w₁ .r2) := Row.sumCells_mirror (h .r2) b.r1
  have h7 : b.r0.mirror.sumCells (w₂ .r8) = b.r0.sumCells (w₁ .r1) := Row.sumCells_mirror (h .r1) b.r0
  rw [h0, h1, h2, h3, h4, h5, h6, h7]
  exact sum8_rev ..

theorem sumCells_le {w : Rank → Option Piece → Nat} {M : Nat}
    (h : ∀ r p, w r p ≤ M) (b : Board) :
    b.sumCells w ≤ 64 * M := by
  dsimp [sumCells]
  have hall := sum8_le
    (Row.sumCells_le (h .r1) b.r0) (Row.sumCells_le (h .r2) b.r1)
    (Row.sumCells_le (h .r3) b.r2) (Row.sumCells_le (h .r4) b.r3)
    (Row.sumCells_le (h .r5) b.r4) (Row.sumCells_le (h .r6) b.r5)
    (Row.sumCells_le (h .r7) b.r6) (Row.sumCells_le (h .r8) b.r7)
  have h64 : 8 * (8 * M) = 64 * M := by rw [← Nat.mul_assoc]
  exact h64 ▸ hall

/-- First square on the board whose cell satisfies `pred`, if any. -/
def findSq (pred : Option Piece → Bool) (b : Board) : Option Sq :=
  match b.r0.findFile pred with
  | some f => some ⟨f, .r1⟩
  | none =>
    match b.r1.findFile pred with
    | some f => some ⟨f, .r2⟩
    | none =>
      match b.r2.findFile pred with
      | some f => some ⟨f, .r3⟩
      | none =>
        match b.r3.findFile pred with
        | some f => some ⟨f, .r4⟩
        | none =>
          match b.r4.findFile pred with
          | some f => some ⟨f, .r5⟩
          | none =>
            match b.r5.findFile pred with
            | some f => some ⟨f, .r6⟩
            | none =>
              match b.r6.findFile pred with
              | some f => some ⟨f, .r7⟩
              | none =>
                match b.r7.findFile pred with
                | some f => some ⟨f, .r8⟩
                | none => none

theorem findSq_some {pred : Option Piece → Bool} {b : Board} {s : Sq}
    (h : b.findSq pred = some s) : pred (b.get s) = true := by
  unfold findSq at h
  cases h0 : b.r0.findFile pred with
  | some f => rw [h0] at h; cases h; exact Row.findFile_some h0
  | none =>
    rw [h0] at h; dsimp at h
    cases h1 : b.r1.findFile pred with
    | some f => rw [h1] at h; cases h; exact Row.findFile_some h1
    | none =>
      rw [h1] at h; dsimp at h
      cases h2 : b.r2.findFile pred with
      | some f => rw [h2] at h; cases h; exact Row.findFile_some h2
      | none =>
        rw [h2] at h; dsimp at h
        cases h3 : b.r3.findFile pred with
        | some f => rw [h3] at h; cases h; exact Row.findFile_some h3
        | none =>
          rw [h3] at h; dsimp at h
          cases h4 : b.r4.findFile pred with
          | some f => rw [h4] at h; cases h; exact Row.findFile_some h4
          | none =>
            rw [h4] at h; dsimp at h
            cases h5 : b.r5.findFile pred with
            | some f => rw [h5] at h; cases h; exact Row.findFile_some h5
            | none =>
              rw [h5] at h; dsimp at h
              cases h6 : b.r6.findFile pred with
              | some f => rw [h6] at h; cases h; exact Row.findFile_some h6
              | none =>
                rw [h6] at h; dsimp at h
                cases h7 : b.r7.findFile pred with
                | some f => rw [h7] at h; cases h; exact Row.findFile_some h7
                | none => rw [h7] at h; cases h

theorem findSq_none_iff {pred : Option Piece → Bool} {b : Board} :
    b.findSq pred = none ↔ ∀ s, pred (b.get s) = false := by
  unfold findSq
  constructor
  · intro h s
    cases h0 : b.r0.findFile pred with
    | some _ => rw [h0] at h; cases h
    | none =>
      rw [h0] at h; dsimp at h
      cases h1 : b.r1.findFile pred with
      | some _ => rw [h1] at h; cases h
      | none =>
        rw [h1] at h; dsimp at h
        cases h2 : b.r2.findFile pred with
        | some _ => rw [h2] at h; cases h
        | none =>
          rw [h2] at h; dsimp at h
          cases h3 : b.r3.findFile pred with
          | some _ => rw [h3] at h; cases h
          | none =>
            rw [h3] at h; dsimp at h
            cases h4 : b.r4.findFile pred with
            | some _ => rw [h4] at h; cases h
            | none =>
              rw [h4] at h; dsimp at h
              cases h5 : b.r5.findFile pred with
              | some _ => rw [h5] at h; cases h
              | none =>
                rw [h5] at h; dsimp at h
                cases h6 : b.r6.findFile pred with
                | some _ => rw [h6] at h; cases h
                | none =>
                  rw [h6] at h; dsimp at h
                  cases h7 : b.r7.findFile pred with
                  | some _ => rw [h7] at h; cases h
                  | none =>
                    cases s with | mk f r =>
                    cases r
                    · exact Row.findFile_none_iff.mp h0 f
                    · exact Row.findFile_none_iff.mp h1 f
                    · exact Row.findFile_none_iff.mp h2 f
                    · exact Row.findFile_none_iff.mp h3 f
                    · exact Row.findFile_none_iff.mp h4 f
                    · exact Row.findFile_none_iff.mp h5 f
                    · exact Row.findFile_none_iff.mp h6 f
                    · exact Row.findFile_none_iff.mp h7 f
  · intro hall
    have h0 : b.r0.findFile pred = none := Row.findFile_none_iff.mpr (fun f => hall ⟨f, .r1⟩)
    have h1 : b.r1.findFile pred = none := Row.findFile_none_iff.mpr (fun f => hall ⟨f, .r2⟩)
    have h2 : b.r2.findFile pred = none := Row.findFile_none_iff.mpr (fun f => hall ⟨f, .r3⟩)
    have h3 : b.r3.findFile pred = none := Row.findFile_none_iff.mpr (fun f => hall ⟨f, .r4⟩)
    have h4 : b.r4.findFile pred = none := Row.findFile_none_iff.mpr (fun f => hall ⟨f, .r5⟩)
    have h5 : b.r5.findFile pred = none := Row.findFile_none_iff.mpr (fun f => hall ⟨f, .r6⟩)
    have h6 : b.r6.findFile pred = none := Row.findFile_none_iff.mpr (fun f => hall ⟨f, .r7⟩)
    have h7 : b.r7.findFile pred = none := Row.findFile_none_iff.mpr (fun f => hall ⟨f, .r8⟩)
    simp [h0, h1, h2, h3, h4, h5, h6, h7]

/-- Total number of pieces on the board (`0..64`). -/
def pieceCount (b : Board) : Nat :=
  b.sumCells (fun _ p => pieceWeight p)

/-- Total number of pawns on the board (`0..64`). -/
def pawnCount (b : Board) : Nat :=
  b.sumCells (fun _ p => pawnWeight p)

/-- Total number of pieces of color `c` on the board (`0..64`). -/
def pieceCountColor (b : Board) (c : Color) : Nat :=
  b.sumCells (fun _ p => colorWeight c p)

/-- Total number of kings of color `c` on the board (`0..64`). -/
def kingCount (b : Board) (c : Color) : Nat :=
  b.sumCells (fun _ p => kingWeight c p)

/-- First square containing a king of color `c`, if any. -/
def kingSq? (b : Board) (c : Color) : Option Sq :=
  b.findSq (isKingOf c)

/-- True iff the board contains exactly one king of color `c`. -/
def hasSingleKing (b : Board) (c : Color) : Bool :=
  b.kingCount c == 1

/-- Total pawn advancement score (`0..448`):
    sum of `r.toNat` over White pawns plus `7 - r.toNat` over Black pawns. -/
def pawnAdvance (b : Board) : Nat :=
  b.sumCells pawnAdvWeight

/-- Concrete single-`Nat` lexicographic progress rank (`M8` Lemma 3.1):
    strictly increases on every capture, pawn promotion, or pawn push,
    and is invariant under `Board.mirror`. -/
def progressNat (b : Board) : Nat :=
  (64 - b.pieceCount) * 100000 + (64 - b.pawnCount) * 1000 + b.pawnAdvance

/-!
### Bounds, Mirror Invariance, and Exact `set` Delta Lemmas
-/

theorem pieceCount_le (b : Board) : b.pieceCount ≤ 64 :=
  sumCells_le (fun _ p => pieceWeight_le p) b

theorem pawnCount_le (b : Board) : b.pawnCount ≤ 64 :=
  sumCells_le (fun _ p => pawnWeight_le p) b

theorem pieceCountColor_le (b : Board) (c : Color) : b.pieceCountColor c ≤ 64 :=
  sumCells_le (fun _ p => colorWeight_le c p) b

theorem pawnAdvance_le (b : Board) : b.pawnAdvance ≤ 448 :=
  sumCells_le pawnAdvWeight_le b

@[simp] theorem pieceCount_mirror (b : Board) : b.mirror.pieceCount = b.pieceCount :=
  sumCells_mirror (fun _ p => pieceWeight_flip p) b

@[simp] theorem pawnCount_mirror (b : Board) : b.mirror.pawnCount = b.pawnCount :=
  sumCells_mirror (fun _ p => pawnWeight_flip p) b

@[simp] theorem pieceCountColor_mirror (b : Board) (c : Color) :
    b.mirror.pieceCountColor c.flip = b.pieceCountColor c :=
  sumCells_mirror (fun _ p => colorWeight_flip c p) b

@[simp] theorem kingCount_mirror (b : Board) (c : Color) :
    b.mirror.kingCount c.flip = b.kingCount c :=
  sumCells_mirror (fun _ p => kingWeight_flip c p) b

@[simp] theorem hasSingleKing_mirror (b : Board) (c : Color) :
    b.mirror.hasSingleKing c.flip = b.hasSingleKing c := by
  unfold hasSingleKing
  rw [kingCount_mirror]

@[simp] theorem pawnAdvance_mirror (b : Board) : b.mirror.pawnAdvance = b.pawnAdvance :=
  sumCells_mirror pawnAdvWeight_flip b

@[simp] theorem progressNat_mirror (b : Board) : b.mirror.progressNat = b.progressNat := by
  unfold progressNat
  rw [pieceCount_mirror, pawnCount_mirror, pawnAdvance_mirror]

theorem pieceCount_set (b : Board) (s : Sq) (p : Option Piece) :
    (b.set s p).pieceCount + pieceWeight (b.get s) = b.pieceCount + pieceWeight p :=
  sumCells_set (fun _ q => pieceWeight q) b s p

theorem pawnCount_set (b : Board) (s : Sq) (p : Option Piece) :
    (b.set s p).pawnCount + pawnWeight (b.get s) = b.pawnCount + pawnWeight p :=
  sumCells_set (fun _ q => pawnWeight q) b s p

theorem pieceCountColor_set (b : Board) (c : Color) (s : Sq) (p : Option Piece) :
    (b.set s p).pieceCountColor c + colorWeight c (b.get s) =
      b.pieceCountColor c + colorWeight c p :=
  sumCells_set (fun _ q => colorWeight c q) b s p

theorem kingCount_set (b : Board) (c : Color) (s : Sq) (p : Option Piece) :
    (b.set s p).kingCount c + kingWeight c (b.get s) = b.kingCount c + kingWeight c p :=
  sumCells_set (fun _ q => kingWeight c q) b s p

theorem pawnAdvance_set (b : Board) (s : Sq) (p : Option Piece) :
    (b.set s p).pawnAdvance + pawnAdvWeight s.rank (b.get s) =
      b.pawnAdvance + pawnAdvWeight s.rank p :=
  sumCells_set pawnAdvWeight b s p

private theorem sumCells_move_chain {b₀ b₁ b₂ w₁ w₂ wp : Nat}
    (h1 : b₁ + w₁ = b₀) (h2 : b₂ + w₂ = b₁ + wp) :
    b₂ + w₁ + w₂ = b₀ + wp := by
  rw [nat_add_swap_right b₂ w₁ w₂, h2, nat_add_swap_right b₁ wp w₁, h1]

/-- Exact `pieceCount` delta for a 2-square move `(b.set s₁ none).set s₂ p` with `s₁ ≠ s₂`. -/
theorem pieceCount_move (b : Board) {s₁ s₂ : Sq} (hne : s₁ ≠ s₂) (p : Option Piece) :
    ((b.set s₁ none).set s₂ p).pieceCount + pieceWeight (b.get s₁) + pieceWeight (b.get s₂) =
      b.pieceCount + pieceWeight p := by
  have h1 := pieceCount_set b s₁ none
  have h2 := pieceCount_set (b.set s₁ none) s₂ p
  rw [get_set_ne b hne] at h2
  have h0 : pieceWeight none = 0 := rfl
  rw [h0, Nat.add_zero] at h1
  exact sumCells_move_chain h1 h2

/-- Exact `pawnCount` delta for a 2-square move `(b.set s₁ none).set s₂ p` with `s₁ ≠ s₂`. -/
theorem pawnCount_move (b : Board) {s₁ s₂ : Sq} (hne : s₁ ≠ s₂) (p : Option Piece) :
    ((b.set s₁ none).set s₂ p).pawnCount + pawnWeight (b.get s₁) + pawnWeight (b.get s₂) =
      b.pawnCount + pawnWeight p := by
  have h1 := pawnCount_set b s₁ none
  have h2 := pawnCount_set (b.set s₁ none) s₂ p
  rw [get_set_ne b hne] at h2
  have h0 : pawnWeight none = 0 := rfl
  rw [h0, Nat.add_zero] at h1
  exact sumCells_move_chain h1 h2

/-- Exact `pawnAdvance` delta for a 2-square move `(b.set s₁ none).set s₂ p` with `s₁ ≠ s₂`. -/
theorem pawnAdvance_move (b : Board) {s₁ s₂ : Sq} (hne : s₁ ≠ s₂) (p : Option Piece) :
    ((b.set s₁ none).set s₂ p).pawnAdvance + pawnAdvWeight s₁.rank (b.get s₁) +
      pawnAdvWeight s₂.rank (b.get s₂) =
      b.pawnAdvance + pawnAdvWeight s₂.rank p := by
  have h1 := pawnAdvance_set b s₁ none
  have h2 := pawnAdvance_set (b.set s₁ none) s₂ p
  rw [get_set_ne b hne] at h2
  have h0 : pawnAdvWeight s₁.rank none = 0 := rfl
  rw [h0, Nat.add_zero] at h1
  exact sumCells_move_chain h1 h2

private theorem sub_add_one_le_of_lt {m a b : Nat} (hle : b ≤ m) (hlt : a < b) :
    (m - b) + 1 ≤ m - a := by
  apply Nat.le_sub_of_add_le
  have h1 : a + 1 ≤ b := hlt
  have h2 : (m - b) + b = m := Nat.sub_add_cancel hle
  rw [Nat.add_assoc, Nat.add_comm 1 a]
  exact Nat.le_trans (Nat.add_le_add_left h1 (m - b)) (Nat.le_of_eq h2)

private theorem lt_448_1000 : 448 < 1000 := by
  have h1 : 64 * 7 < 64 * 10 := Nat.mul_lt_mul_of_pos_left (by decide) (by decide)
  have h2 : 64 * 10 ≤ 100 * 10 := Nat.mul_le_mul_right 10 (by decide)
  exact Nat.lt_of_lt_of_le h1 h2

private theorem lt_64448_100000 : 64 * 1000 + 448 < 100000 := by
  have h1 : 64 * 1000 + 448 < 64 * 1000 + 1000 := Nat.add_lt_add_left lt_448_1000 _
  have h2 : 64 * 1000 + 1000 = 65 * 1000 := by rw [← Nat.succ_mul]
  have h3 : 65 * 1000 < 100 * 1000 :=
    Nat.mul_lt_mul_of_pos_right (by decide : 65 < 100) (Nat.zero_lt_succ 999)
  exact Nat.lt_trans (h2 ▸ h1) h3

/-- Lexicographic progress increase: Tier 1 (strictly fewer total pieces, e.g. any capture). -/
theorem progressNat_lt_of_pieceCount_lt {b b' : Board}
    (h : b'.pieceCount < b.pieceCount) :
    b.progressNat < b'.progressNat := by
  unfold progressNat
  have hsub : (64 - b.pieceCount) + 1 ≤ 64 - b'.pieceCount :=
    sub_add_one_le_of_lt b.pieceCount_le h
  have hmul : ((64 - b.pieceCount) + 1) * 100000 ≤ (64 - b'.pieceCount) * 100000 :=
    Nat.mul_le_mul_right 100000 hsub
  have htail : (64 - b.pawnCount) * 1000 + b.pawnAdvance < 100000 := by
    have hq : 64 - b.pawnCount ≤ 64 := Nat.sub_le 64 b.pawnCount
    have hq1 : (64 - b.pawnCount) * 1000 ≤ 64 * 1000 := Nat.mul_le_mul_right 1000 hq
    have ha : b.pawnAdvance ≤ 448 := b.pawnAdvance_le
    exact Nat.lt_of_le_of_lt (Nat.add_le_add hq1 ha) lt_64448_100000
  have hlt1 : (64 - b.pieceCount) * 100000 + ((64 - b.pawnCount) * 1000 + b.pawnAdvance) <
              (64 - b.pieceCount) * 100000 + 100000 :=
    Nat.add_lt_add_left htail _
  have hrew : (64 - b.pieceCount) * 100000 + 100000 = ((64 - b.pieceCount) + 1) * 100000 := by
    rw [Nat.add_mul, Nat.one_mul]
  rw [hrew] at hlt1
  rw [Nat.add_assoc, Nat.add_assoc]
  exact Nat.lt_of_lt_of_le hlt1 (Nat.le_trans hmul (Nat.le_add_right _ _))

/-- Lexicographic progress increase: Tier 2 (non-increasing pieces, strictly fewer pawns, e.g. quiet promotion). -/
theorem progressNat_lt_of_pawnCount_lt {b b' : Board}
    (hp : b'.pieceCount ≤ b.pieceCount)
    (hq : b'.pawnCount < b.pawnCount) :
    b.progressNat < b'.progressNat := by
  unfold progressNat
  have hpsub : (64 - b.pieceCount) * 100000 ≤ (64 - b'.pieceCount) * 100000 :=
    Nat.mul_le_mul_right 100000 (Nat.sub_le_sub_left hp 64)
  have hqsub : (64 - b.pawnCount) + 1 ≤ 64 - b'.pawnCount :=
    sub_add_one_le_of_lt b.pawnCount_le hq
  have hqmul : ((64 - b.pawnCount) + 1) * 1000 ≤ (64 - b'.pawnCount) * 1000 :=
    Nat.mul_le_mul_right 1000 hqsub
  have ha : b.pawnAdvance < 1000 := Nat.lt_of_le_of_lt b.pawnAdvance_le lt_448_1000
  have hlt1 : (64 - b.pawnCount) * 1000 + b.pawnAdvance <
              (64 - b.pawnCount) * 1000 + 1000 :=
    Nat.add_lt_add_left ha _
  have hrew : (64 - b.pawnCount) * 1000 + 1000 = ((64 - b.pawnCount) + 1) * 1000 := by
    rw [Nat.add_mul, Nat.one_mul]
  rw [hrew] at hlt1
  have hlt2 : (64 - b.pawnCount) * 1000 + b.pawnAdvance <
              (64 - b'.pawnCount) * 1000 + b'.pawnAdvance :=
    Nat.lt_of_lt_of_le hlt1 (Nat.le_trans hqmul (Nat.le_add_right _ _))
  rw [Nat.add_assoc, Nat.add_assoc]
  exact Nat.add_lt_add_of_le_of_lt hpsub hlt2

/-- Lexicographic progress increase: Tier 3 (non-increasing pieces & pawns, strictly greater pawn advance, e.g. pawn push). -/
theorem progressNat_lt_of_pawnAdvance_lt {b b' : Board}
    (hp : b'.pieceCount ≤ b.pieceCount)
    (hq : b'.pawnCount ≤ b.pawnCount)
    (ha : b.pawnAdvance < b'.pawnAdvance) :
    b.progressNat < b'.progressNat := by
  unfold progressNat
  have hpsub : (64 - b.pieceCount) * 100000 ≤ (64 - b'.pieceCount) * 100000 :=
    Nat.mul_le_mul_right 100000 (Nat.sub_le_sub_left hp 64)
  have hqsub : (64 - b.pawnCount) * 1000 ≤ (64 - b'.pawnCount) * 1000 :=
    Nat.mul_le_mul_right 1000 (Nat.sub_le_sub_left hq 64)
  exact Nat.add_lt_add_of_le_of_lt (Nat.add_le_add hpsub hqsub) ha

/-- Lexicographic progress non-decrease (covers quiet non-pawn moves and castling). -/
theorem progressNat_le {b b' : Board}
    (hp : b'.pieceCount ≤ b.pieceCount)
    (hq : b'.pawnCount ≤ b.pawnCount)
    (ha : b.pawnAdvance ≤ b'.pawnAdvance) :
    b.progressNat ≤ b'.progressNat := by
  unfold progressNat
  have hpsub : (64 - b.pieceCount) * 100000 ≤ (64 - b'.pieceCount) * 100000 :=
    Nat.mul_le_mul_right 100000 (Nat.sub_le_sub_left hp 64)
  have hqsub : (64 - b.pawnCount) * 1000 ≤ (64 - b'.pawnCount) * 1000 :=
    Nat.mul_le_mul_right 1000 (Nat.sub_le_sub_left hq 64)
  exact Nat.add_le_add (Nat.add_le_add hpsub hqsub) ha

/-!
### Exact Single-King Characterization
-/

theorem isKingOf_eq_true_iff (c : Color) (p : Option Piece) :
    isKingOf c p = true ↔ p = some ⟨c, .king⟩ := by
  cases p with
  | none => simp [isKingOf]
  | some pc =>
    cases pc with | mk pc' k =>
    cases k <;> cases c <;> cases pc' <;> decide

/-- Constructive 2-element lower bound via `Board.set` (zero case explosion, zero `omega`). -/
private theorem board_sum_ge_two_of_ne {w : Rank → Option Piece → Nat} {b : Board} {s₁ s₂ : Sq}
    (h0 : w s₁.rank none = 0)
    (hne : s₁ ≠ s₂) (h1 : 1 ≤ w s₁.rank (b.get s₁)) (h2 : 1 ≤ w s₂.rank (b.get s₂)) :
    2 ≤ b.sumCells w := by
  have hdelta := sumCells_set w b s₁ none
  rw [h0, Nat.add_zero] at hdelta
  have hrem : w s₂.rank ((b.set s₁ none).get s₂) ≤ (b.set s₁ none).sumCells w :=
    get_weight_le_sumCells w (b.set s₁ none) s₂
  rw [get_set_ne b hne] at hrem
  have hle : 1 ≤ (b.set s₁ none).sumCells w := Nat.le_trans h2 hrem
  have hsum : 1 + 1 ≤ (b.set s₁ none).sumCells w + w s₁.rank (b.get s₁) :=
    Nat.add_le_add hle h1
  exact hdelta ▸ hsum

private theorem row_sum_eq_zero_of_all_zero {w : Option Piece → Nat} {row : Row}
    (h : ∀ f, w (row.get f) = 0) : row.sumCells w = 0 :=
  sum8_eq_zero (h .fa) (h .fb) (h .fc) (h .fd) (h .fe) (h .ff) (h .fg) (h .fh)

private theorem board_sum_eq_zero_of_all_zero {w : Rank → Option Piece → Nat} {b : Board}
    (h : ∀ s, w s.rank (b.get s) = 0) : b.sumCells w = 0 :=
  sum8_eq_zero
    (row_sum_eq_zero_of_all_zero (fun f => h ⟨f, .r1⟩))
    (row_sum_eq_zero_of_all_zero (fun f => h ⟨f, .r2⟩))
    (row_sum_eq_zero_of_all_zero (fun f => h ⟨f, .r3⟩))
    (row_sum_eq_zero_of_all_zero (fun f => h ⟨f, .r4⟩))
    (row_sum_eq_zero_of_all_zero (fun f => h ⟨f, .r5⟩))
    (row_sum_eq_zero_of_all_zero (fun f => h ⟨f, .r6⟩))
    (row_sum_eq_zero_of_all_zero (fun f => h ⟨f, .r7⟩))
    (row_sum_eq_zero_of_all_zero (fun f => h ⟨f, .r8⟩))

theorem kingSq?_some_get {b : Board} {c : Color} {ksq : Sq}
    (h : b.kingSq? c = some ksq) : b.get ksq = some ⟨c, .king⟩ :=
  (isKingOf_eq_true_iff c (b.get ksq)).mp (findSq_some h)

theorem kingSq?_eq_some_of_unique {b : Board} {c : Color} {ksq : Sq}
    (hget : b.get ksq = some ⟨c, .king⟩)
    (huniq : ∀ s, b.get s = some ⟨c, .king⟩ → s = ksq) :
    b.kingSq? c = some ksq := by
  cases hf : b.kingSq? c with
  | some s =>
    have hs := kingSq?_some_get hf
    rw [huniq s hs]
  | none =>
    have hall := findSq_none_iff.mp hf
    have hfalse := hall ksq
    have htrue := (isKingOf_eq_true_iff c (b.get ksq)).mpr hget
    rw [hfalse] at htrue
    cases htrue

theorem hasSingleKing_iff (b : Board) (c : Color) :
    b.hasSingleKing c = true ↔
      ∃ ksq, b.get ksq = some ⟨c, .king⟩ ∧ ∀ s, b.get s = some ⟨c, .king⟩ → s = ksq := by
  unfold hasSingleKing
  have hbeq : (b.kingCount c == 1) = true ↔ b.kingCount c = 1 :=
    ⟨Nat.eq_of_beq_eq_true, fun h => h ▸ Nat.beq_refl 1⟩
  rw [hbeq]
  constructor
  · intro hcnt
    cases hf : b.kingSq? c with
    | none =>
      have hall := findSq_none_iff.mp hf
      have hzero : b.kingCount c = 0 := by
        apply board_sum_eq_zero_of_all_zero
        intro s
        simp [kingWeight, boolNat, hall s]
      rw [hzero] at hcnt
      cases hcnt
    | some ksq =>
      have hget := kingSq?_some_get hf
      refine ⟨ksq, hget, ?_⟩
      intro s hs
      by_cases hne : s = ksq
      · exact hne
      · have h1 : 1 ≤ kingWeight c (b.get s) := by
          dsimp [kingWeight, boolNat]; rw [(isKingOf_eq_true_iff c _).mpr hs]; decide
        have h2 : 1 ≤ kingWeight c (b.get ksq) := by
          dsimp [kingWeight, boolNat]; rw [(isKingOf_eq_true_iff c _).mpr hget]; decide
        have hge2 : 2 ≤ b.kingCount c :=
          board_sum_ge_two_of_ne (w := fun _ p => kingWeight c p) rfl hne h1 h2
        rw [hcnt] at hge2
        exact absurd hge2 (by decide)
  · rintro ⟨ksq, hget, huniq⟩
    have hclear : (b.set ksq none).kingCount c = 0 := by
      apply board_sum_eq_zero_of_all_zero
      intro s
      by_cases hEq : ksq = s
      · subst hEq; simp [kingWeight, isKingOf, boolNat]
      · rw [get_set_ne b hEq]
        cases hk : isKingOf c (b.get s) with
        | false => simp [kingWeight, boolNat, hk]
        | true =>
          have hs := (isKingOf_eq_true_iff c _).mp hk
          exact absurd (huniq s hs).symm hEq
    have hdelta := kingCount_set b c ksq none
    rw [hclear, Nat.zero_add] at hdelta
    have hkw : kingWeight c (b.get ksq) = 1 := by
      dsimp [kingWeight, boolNat]; rw [(isKingOf_eq_true_iff c _).mpr hget]; rfl
    have hnone : kingWeight c none = 0 := rfl
    rw [hkw, hnone, Nat.add_zero] at hdelta
    exact hdelta.symm

theorem kingSq?_some_of_hasSingleKing {b : Board} {c : Color}
    (h : b.hasSingleKing c = true) :
    ∃ ksq, b.kingSq? c = some ksq ∧
      b.get ksq = some ⟨c, .king⟩ ∧
      ∀ s, b.get s = some ⟨c, .king⟩ → s = ksq := by
  rcases (hasSingleKing_iff b c).mp h with ⟨ksq, hget, huniq⟩
  exact ⟨ksq, kingSq?_eq_some_of_unique hget huniq, hget, huniq⟩

theorem kingSq?_mirror_of_hasSingleKing {b : Board} {c : Color}
    (h : b.hasSingleKing c = true) :
    b.mirror.kingSq? c.flip = (b.kingSq? c).map Sq.flipRank := by
  rcases kingSq?_some_of_hasSingleKing h with ⟨ksq, hksq, hget, huniq⟩
  rw [hksq]
  apply kingSq?_eq_some_of_unique
  · simp [hget, Piece.flip]
  · intro s hs
    rw [get_mirror] at hs
    cases hg : b.get s.flipRank with
    | none => rw [hg] at hs; cases hs
    | some p =>
      rw [hg] at hs
      simp only [Option.map_some, Option.some.injEq] at hs
      have hp : p = ⟨c, .king⟩ := by
        have hfl := congrArg Piece.flip hs
        rw [Piece.flip_flip] at hfl
        simpa [Piece.flip] using hfl
      subst hp
      have hsf := huniq s.flipRank hg
      have := congrArg Sq.flipRank hsf
      simpa using this

end Board

/-!
### Concrete Checks on `startBoard`
-/

theorem startBoard_pieceCount : startBoard.pieceCount = 32 := rfl
theorem startBoard_pawnCount : startBoard.pawnCount = 16 := rfl
theorem startBoard_pawnAdvance : startBoard.pawnAdvance = 16 := rfl
theorem startBoard_kingSq?_white : startBoard.kingSq? .white = some Sq.e1 := rfl
theorem startBoard_kingSq?_black : startBoard.kingSq? .black = some Sq.e8 := rfl
theorem startBoard_hasSingleKing (c : Color) : startBoard.hasSingleKing c = true := by
  cases c <;> rfl

end Checkmate.Chess
