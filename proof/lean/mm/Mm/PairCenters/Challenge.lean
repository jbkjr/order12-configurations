import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Data.Fintype.Card

open scoped BigOperators

namespace PairCenters

/-- Saturation of the first two moments of two combined pencils in an order-twelve plane. -/
def OppositePair : Prop :=
  ∀ (m : Fin 157 → ℕ),
    (∀ p, m p ≤ 14) →
    (∀ p, m p % 3 = 2) →
    (∑ p, m p) = 338 →
    (∑ p, m p * (m p - 1)) = 674 →
    (∀ p, m p = 2 ∨ m p = 14) ∧ ((Finset.univ.filter fun p => m p = 14).card = 2)

/-- Saturation for one pencil when its coordinate is identically zero in the ternary code. -/
def ZeroCoordinate : Prop :=
  ∀ (c : Fin 157 → ℕ),
    (∀ p, c p ≤ 13) →
    (∀ p, c p % 3 = 1) →
    (∑ p, c p) = 169 →
    (∑ p, c p * (c p - 1)) = 156 →
    (∀ p, c p = 1 ∨ c p = 13) ∧ ((Finset.univ.filter fun p => c p = 13).card = 1)

end PairCenters
