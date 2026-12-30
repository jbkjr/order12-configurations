import Mathlib.Data.Fintype.BigOperators
import Mathlib.Data.Nat.Choose.Basic

namespace CapTen

open scoped BigOperators

structure Pencil (k : ℕ) (c : Fin 10 → ℕ) : Prop where
  min_size : 8 ≤ k
  max_size : k ≤ 13
  total : (∑ i, c i) = 4 * k - 30
  residues : ∀ i, c i % 3 = k % 3

def localCost (c : Fin 10 → ℕ) : ℕ :=
  ∑ i, (c i).choose 2

def costAt (k : ℕ) : ℕ :=
  (if k = 9 then 6 else 0) + (if k = 12 then 18 else 0) + (if k = 13 then 24 else 0)

def countAt (k : Fin 127 → ℕ) (a : ℕ) : ℕ :=
  (Finset.univ.filter fun x => k x = a).card

def totalCost (c : Fin 127 → Fin 10 → ℕ) : ℕ :=
  ∑ x, localCost (c x)

def NonExceptional : Prop := ∀ k c, Pencil k c →
  k ≠ 8 ∧ k ≠ 11 ∧ (∀ i, c i ≠ 2)

def LocalCosts : Prop := ∀ k c, Pencil k c → (∀ i, c i ≤ 4) →
  localCost c = costAt k

def CountBound : Prop := ∀ n₉ n₁₀ n₁₂ n₁₃ : ℕ,
  n₉ + n₁₀ + n₁₂ + n₁₃ = 127 →
  4 * n₉ + 3 * n₁₀ + n₁₂ = 351 →
  12 * n₉ + 6 * n₁₀ = 702 →
  6 * n₉ + 18 * n₁₂ + 24 * n₁₃ ≤ 420

def GlobalBound : Prop := ∀ (k : Fin 127 → ℕ) (c : Fin 127 → Fin 10 → ℕ),
  (∀ x, Pencil (k x) (c x)) →
  (∀ x i, c x i ≤ 4) →
  4 * countAt k 9 + 3 * countAt k 10 + countAt k 12 = 351 →
  12 * countAt k 9 + 6 * countAt k 10 = 702 →
  totalCost c ≤ 420

-- The last premise is the geometric demand for the 780 distinct pairs.
def Impossible : Prop := ∀ (k : Fin 127 → ℕ) (c : Fin 127 → Fin 10 → ℕ),
  (∀ x, Pencil (k x) (c x)) →
  (∀ x i, c x i ≤ 4) →
  4 * countAt k 9 + 3 * countAt k 10 + countAt k 12 = 351 →
  12 * countAt k 9 + 6 * countAt k 10 = 702 →
  780 ≤ totalCost c →
  False

end CapTen
