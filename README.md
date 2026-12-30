# Induced configurations of PG(3,3) in a projective plane of order twelve

These files accompany Jack Koch's *Induced configurations of PG(3,3) in a projective plane of order twelve*. The paper bounds the size of an induced subset by 27, with stronger bounds under extra hypotheses. Existence of the plane and sharpness of the bounds are left open.

## Start here

Use a fresh extraction of order12-configurations-proofs.zip. The programs run on one CPU at a time. The reference platform is macOS on Apple silicon with a C++20 compiler (including unsigned 128-bit integers), uv with an installed Python 3.11 or newer, a POSIX shell, gzip and shasum. Keep assertions enabled. The Python programs use the standard library. The main subset generator also needs the nauty headers and library. Set NAUTY_PREFIX to the installation prefix if it differs from /opt/homebrew. For optional Lean checks, prepare Lean 4.37.0 with the matching Mathlib package and compiled cache in proof/lean/mm.

From the top directory run

    sh check.sh

This checks the file manifest, independently counts the projective orbits, reproduces the small-mask census and coordinate witnesses, and checks all 149,073 independent whole-plane records. This command audits stored results. The following commands repeat actual whole-plane cover calculations, either a 38-case sample with live controls or the full set of thirteen masks.

    sh check.sh sample
    sh check.sh full

The recorded first anchor can differ between implementations. The second calculation visits 217,234,131 first covers in total. See Appendix B of the article for the distinctions between a first-domain count, exclusion after further anchors, and the test that simultaneously uses two earlier resolutions.

## Original computational chain

This is a separate driver. Change to the proof directory before running it.

    cd proof
    CHECK_LEAN=0 sh check.sh full

This regenerates the main calculations, including the two arc replays on all 7,159 inputs. Allow hours and use a writable extraction. To include the auxiliary Lean checks, set CHECK_LEAN=1 after installing the pinned dependencies. They cover selected arguments only. The entire theorem has not been formalized.

For individual stages from proof/ use these commands.

| Command | Coverage |
|---|---|
| `sh check.sh spot` | Generate the 26-point whole-plane inputs, verify signature coverage and replay nine final cases |
| `sh check.sh final` | Repeat all 10,650 final whole-plane exclusions |
| `sh check.sh last` | One visible direction and the skew-line cases |
| `sh check.sh grids` | Center and grid calculations |
| `sh check.sh near` then `sh check.sh paired` | 27-point census, grid cases and second solver |
| `sh check.sh extra` | Tangency and first-domain comparisons |
| `sh check.sh input` or `sh check.sh arc` | Audit stored outcomes or repeat the two implementations for 27-point arc and subplane cases |
| `sh check.sh arc26-audit` or `sh check.sh independent-audit` | Check regenerated inputs and stored primary or independent verdicts |
| `sh check.sh arc26` or `sh check.sh independent` | Run the corresponding search at 26 points |

Use separate fresh extractions for concurrent runs. A timeout or an interrupted run does not count as an exclusion. CPU limits in individual scripts are safeguards. On slower machines STAGE_CPU_SECONDS overrides shell limits that reference it. The second solver for the last skew case also accepts RULING_CPU_LIMIT. The independent whole-plane driver offers --case-seconds and --wall-seconds. The optional live sample includes a deliberately short timeout. See whole-plane/replay.py for details.

The main programs are under proof/verify/ and proof/attack/s72-lead/puncture/. The independent orbit check uses the fixture in orbits/ through deletion size 14. The extra rows for size 15 in the fixture do not enter the theorem. The proof relies on [Tomar's affine theorem](https://hexagonmath.org/2611.00389v1). The independent calculations check particular finite enumerations. The geometric reductions and the external theorem remain separate dependencies.

## Credits and license

Jack Koch directed the research. AI agents developed the arguments and software and carried out internal checks. The original verification materials are available under [Apache 2.0](LICENSE). The separately distributed paper has its own terms.
