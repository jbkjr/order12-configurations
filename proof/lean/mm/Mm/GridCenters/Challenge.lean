import Mathlib.Data.Finset.Card

namespace GridCenters
open Finset
variable {P C : Type*}

/-- The three unions of opposite sides of a quadrangle, restricted to type-0 points. -/
def PairData [DecidableEq P] (s t : Finset P) : Prop :=
  s.card = 5 ∧ t.card = 5 ∧ (s ∩ t).card ≤ 1

def SideCover [DecidableEq P] (z a b c d e f : Finset P) : Prop :=
  z.card = 27 → (a ∪ b) ∪ (c ∪ d) ∪ (e ∪ f) ⊆ z →
  PairData a b → PairData c d → PairData e f →
  Disjoint (a ∪ b) (c ∪ d) →
  Disjoint ((a ∪ b) ∪ (c ∪ d)) (e ∪ f) →
  ((a ∪ b) ∪ (c ∪ d) ∪ (e ∪ f) = z ∧
   (a ∩ b).card = 1 ∧ (c ∩ d).card = 1 ∧ (e ∩ f).card = 1)

/-- Center sets on the four grid-avoiding lines through a type-0 point.
A side contains at least two centers. Put it first. -/
def NoFour [DecidableEq C] (centers a b c d : Finset C) : Prop :=
  centers.card = 4 → a ∪ b ∪ c ∪ d ⊆ centers →
  Disjoint a b → Disjoint (a ∪ b) c → Disjoint (a ∪ b ∪ c) d →
  2 ≤ a.card → b.Nonempty → c.Nonempty → d.Nonempty → False

/-- For a proposed four-point configuration, record the center set of each
join. At a vertex every center occurs on one of its three joins, since
the fourth line has none. Distinct opposite joins share at most one center. -/
def NoClique [DecidableEq C] (centers ab ac ad bc bd cd : Finset C) : Prop :=
  centers.card = 4 →
  centers ⊆ ab ∪ ac ∪ ad → centers ⊆ ab ∪ bc ∪ bd → centers ⊆ ac ∪ bc ∪ cd →
  Disjoint ab ac → Disjoint ab ad → Disjoint ac ad →
  Disjoint ab bc → Disjoint ac bc → Disjoint ad cd →
  (ab ∩ cd).card ≤ 1 → (ac ∩ bd).card ≤ 1 → (ad ∩ bc).card ≤ 1 → False

end GridCenters
