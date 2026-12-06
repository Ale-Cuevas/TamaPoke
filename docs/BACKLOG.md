# TamaPoke backlog

One list for new features and fixes. Ordered by priority, not by type.

## How to use it

- **Sections:** Now (in progress, 1-3 items) → Next (ordered, pick from the top) → Later (wanted, not scheduled) →
  Icebox (maybe never).
- **Line format:** `N. [tag] What and why. Size. Model. Depends on #N. Link or note.`
  - **N is a permanent id.** Never renumber. A new item takes the next free number, even if it goes in the middle
    of the list. Gaps are fine.
  - Tags: `fix`, `feat`, `tune` (balance numbers in `tuning.h`), `tech` (tooling, cleanup, docs).
  - Size: S (one sitting), M (a day), L (a plan or spec first). Anything that touches saved data (NVS, Box record,
    item ids) is at least M and goes to the `implementer` on Opus.
  - Model: the Claude model for the `implementer` agent. Sonnet for well-defined work, Opus for open design,
    cross-cutting changes and anything that migrates saved data.
  - `Depends on #N`: don't start until #N is done (shipped or decided). No line means no dependency. When #N
    ships and its line is deleted, the dependency counts as met.
  - `Needs decision` means the user has to choose first. Agents don't pick those up.
- **When something ships, delete its line.** The CHANGELOG is the record of what shipped; there is no Done section.
- **Don't duplicate other docs.** Board checks stay in `PENDING_TESTS.md`. Designs stay in their own spec; the
  backlog only links to them.
- **Bugs that corrupt a save or block play go to the top of Next.** Cosmetic ones go in Later.
- New idea? Add it to Later with one line. Review the order at each release.

---

## Now

## Next

8. [feat] Add a second defense training game, so now there is 2 games for each stat. L. Model: Opus (new game,
   open design). Spec in `docs/NEW_GAMES.md`, section "Second DEF game (backlog #8) — proposal". `Needs decision`:
   pick a concept (A Guard, recommended; B Brace; C Hold the line) and answer its open questions.
19. increse the frequency of wild encounters triggered by walking
20. make it so each 20 steps gives the user 1 coin, up to 10000 steps
21. delete yellow berry because it gets confused with the golden berry
22. change the message in spanish for when an attack hits a weakness, it should be "es super efectivo!" and "no es muy efectivo" respectibly
23. in the pokedex and in the status windows show the type of the pet, if its fire/rock/water etc,
24. the game with the ball that the user has to touch, if the user touches the score the games closes, given there is a dedicated back button make it so touching the score does not cloes the game
25. there is some parts of the board like the shop still are silent if both pets are sleep, change it so sound are not muted if both pets are sleep and the sound is not muted.
26. make lures a more frequent reward

## Later

12. [feat] OTA updates over Wi-Fi (v1.42+ design). Built on `feature/ota`, not merged to main. Needs a version
    number after the current main version before it can ship. L. Model: Opus (merge and re-test). Depends on #1.
    `docs/NEXT_FEATURES.md` (OTA section). Needs decision: when to merge and what to number it.
13. [feat] OTA-b: sprite updates over Wi-Fi, a daily check while charging (dot on the clock screen), SD-card update
    at boot. L. Model: Opus. Depends on #12. `docs/NEXT_FEATURES.md`, OTA phases.
14. [feat] Link: playdates and battles between two boards. Not started. Needs a second board (likely a 1.75).
    L. Model: Opus. Depends on #4 (the Multiplayer entry it fills in). `docs/FEATURES.md#task-3-link-playdates-and-battles`.
15. [feat] More ideas from `docs/FEATURES.md` "Later, and prior art". M. Model: Opus once one is picked.


## Icebox

16. [tech] The 4.4x scrolling yard (v3.6) was rolled back as too big; the code is kept in commit 5f7df6c. Revisit
    only if a smaller scale seems worth it. Model: Opus.
17. [tech] Web installer rebuild (`build_web.sh`) is only for major updates. Skip while iterating.

## Not worth raising (project rules)

- Bugs that only affect languages other than English and Spanish (for example Korean text not centred).
