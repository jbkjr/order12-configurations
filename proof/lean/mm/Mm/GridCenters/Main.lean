import Mm.GridCenters.Challenge

namespace GridCenters
open Finset
variable {P C : Type*}

theorem side_cover [DecidableEq P] (z a b c d e f : Finset P) :
    SideCover z a b c d e f := by
  intro hz sub ab cd ef first last
  obtain ⟨ha,hb,h1⟩ := ab
  obtain ⟨hc,hd,h2⟩ := cd
  obtain ⟨he,hf,h3⟩ := ef
  have ab := card_union_add_card_inter a b
  have cd := card_union_add_card_inter c d
  have ef := card_union_add_card_inter e f
  have left := card_union_of_disjoint first
  have all := card_union_of_disjoint last
  have bound := card_le_card sub
  exact ⟨eq_of_subset_of_card_le sub (by omega), by omega, by omega, by omega⟩

theorem no_four [DecidableEq C] (centers a b c d : Finset C) :
    NoFour centers a b c d := by
  intro hc sub ab abc abcd ha hb hc' hd
  have p := card_union_of_disjoint ab
  have q := card_union_of_disjoint abc
  have r := card_union_of_disjoint abcd
  have t := card_le_card sub
  have u := card_pos.mpr hb
  have v := card_pos.mpr hc'
  have w := card_pos.mpr hd
  omega

private theorem forced [DecidableEq C] (z x a b c : Finset C)
    (h : z ⊆ a ∪ b ∪ c) (s : Disjoint x a) (t : Disjoint x b) :
    z ∩ x ⊆ x ∩ c := by
  intro v hv
  obtain ⟨hz,hx⟩ := mem_inter.mp hv
  refine mem_inter.mpr ⟨hx, ?_⟩
  rcases mem_union.mp (h hz) with ab | hc
  · rcases mem_union.mp ab with ha | hb
    · exact (disjoint_left.mp s hx ha).elim
    · exact (disjoint_left.mp t hx hb).elim
  · exact hc

theorem no_clique [DecidableEq C] (centers ab ac ad bc bd cd : Finset C) :
    NoClique centers ab ac ad bc bd cd := by
  intro h4 ha hb hc abac abad acad abbc acbc adcd opp1 opp2 opp3
  have p := card_le_card (forced centers ab ac bc cd hc abac abbc)
  have q := card_le_card (forced centers ac ab bc bd hb abac.symm acbc)
  have hcr : centers ⊆ ac ∪ cd ∪ bc := by
    simpa only [union_assoc, union_comm bc cd] using hc
  have r := card_le_card (forced centers ad ac cd bc hcr acad.symm adcd)
  have sub : centers ⊆ (centers ∩ ab) ∪ (centers ∩ ac) ∪ (centers ∩ ad) := by
    intro v hv
    rcases mem_union.mp (ha hv) with h | h
    · rcases mem_union.mp h with x | x
      · exact mem_union.mpr (.inl (mem_union.mpr (.inl (mem_inter.mpr ⟨hv,x⟩))))
      · exact mem_union.mpr (.inl (mem_union.mpr (.inr (mem_inter.mpr ⟨hv,x⟩))))
    · exact mem_union.mpr (.inr (mem_inter.mpr ⟨hv,h⟩))
  have u := card_le_card sub
  have v := card_union_le (centers ∩ ab) (centers ∩ ac)
  have w := card_union_le ((centers ∩ ab) ∪ (centers ∩ ac)) (centers ∩ ad)
  omega

#print axioms side_cover
#print axioms no_four
#print axioms no_clique
end GridCenters
