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

1. [tech] Finish the v4.0 (Gen 2/3) release: built and board-migrated on `feature/gen23`, row 133 touch check
   pending. M. Model: Sonnet (release skill + tester). `docs/PENDING_TESTS.md` row 133, CHANGELOG `[4.0]`.

## Next

2. [tech] Clear the pending touch / look rows on the board (about 30 rows, most from v1.2x to v3.x). The tester
   agent can do the serial halves; the rest need hands. M. Model: Sonnet (tester). `docs/PENDING_TESTS.md`.
3. [fix] Change some terms in the spanish language, gym, spd, str, def should be the same in both spanish and
   english. S. Model: Sonnet. Goes first so the new menu labels (#4, #10) use the final words.
4. [feat] Change in the order of the menus, "stages" will be renamend to "battle", and inside will be two options:
   (1) gym which is the current "stages" and "multiplayer" which is the pending battles between 2 boards, until
   that menu is builded that option will do nothing. M. Model: Sonnet. Depends on #3.
5. [tune] Update possible pets to appear in gyms (previously gym). M. Model: Opus (open design, check the
   encounter tables). Depends on #4 (uses the new gym naming). Don't run in parallel with #7: both change the gym
   data.
6. [tune] Battle balance: first-type-only immunity (open finding from the v1.65 stage battles). M. Model: Opus.
   `docs/GAMEPLAY_TUNING.md`. Needs decision. Moved up from Later because #7 uses two-type gyms and this rule
   decides how they behave.
7. [feat] Add new gyms, this time using combinations like fire/electric, ice/water. This will be the "hard mode"
   with 4 enemies instead of 3, all with 80% trained stats onwards. L. Model: Opus (new badges and clear flags
   mean a save migration). Depends on #1 (v4.0 adds a migration; stack this one after it), #4, #5, #6.
8. [feat] Add a second defense training game, so now there is 2 games for each stat. L. Model: Opus (new game,
   open design). Spec first, see `docs/NEW_GAMES.md`.
9. [feat] In the window to accept the purchase of items, it should show how much of that item is currently owned.
   S. Model: Sonnet.
10. [feat] Increase the size of the 3 the menus, around 10% and put letters above them indicating what it is,
    Games / juegos, bag / mochila, tienda / shop, also should be a little bit more separated following the the
    curvature of the screen. M. Model: Sonnet (check the EN and ES renders). Depends on #3.
11. [feat] Make it so the screen saver appears after 5 minutes instead of 2, show the two current pets instead of
    one, and show the total number of walked steps today. M. Model: Sonnet.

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
