# Hard gyms (backlog #7): design draft

Status: **approved 2026-12-05 and built** (branch `feature/gyms`). Code names keep `stage*`; the UI word is "Gym"
(backlog #4). The decisions on the open questions are at the end; `docs/GAME_LOGIC.md` §9 describes what shipped.

## What the user decided

- 8 hard gyms, each with a **dual-type theme**. They open once all 8 normal badges are won; each one needs the
  previous hard badge (same chain as the normal stages).
- **4 foes** instead of 3, all with **training >= 80** on every stat (absolute 0-100 scale; pets cap at 100).
- **Immunity stays real** (backlog #6, GAME_LOGIC §9): some dual themes hard-wall some pets. Team building is the
  answer; the walls are listed below so the player can learn them.

## Proposal in one screen

| # | Theme | Name EN / ES | Minions lv | Minion tr | Boss (lv = lvMax, tr) |
|---|---|---|---|---|---|
| 1 | Ice / Water | Glacier / Glaciar | 80-82 | 80-83 | Lapras, 85 |
| 2 | Fire / Electric | Storm / Tormenta | 82-85 | 81-85 | Blaziken, 87 |
| 3 | Grass / Ground | Jungle / Selva | 84-87 | 82-86 | Venusaur, 88 |
| 4 | Fighting / Flying | Dojo / Dojo | 86-89 | 83-88 | Machamp, 90 |
| 5 | Psychic / Fairy | Mystic / Místico | 88-91 | 85-90 | Gardevoir, 92 |
| 6 | Steel / Rock | Iron / Hierro | 90-94 | 86-92 | Aggron, 94 |
| 7 | Dark / Ghost | Shadow / Sombra | 92-96 | 88-94 | Tyranitar, 96 |
| 8 | Dragon / Steel | Citadel / Ciudadela | 95-100 | 90-96 | Salamence, 100 |

Names are one word so they fit the 98 px tile line and the badge page (render check EN + ES). The tile stays as
today (name + `Lv a-b`); the badge icon in its two type colours shows the theme.

### Minion pools (Gen 1-3, all have art, no legendaries, nothing from `ENC_EXCL`)

1. **Ice/Water:** Cloyster, Dewgong, Walrein, Jynx, Piloswine, Glalie, Sneasel, Starmie, Feraligatr, Milotic.
2. **Fire/Electric:** Arcanine, Ninetales, Typhlosion, Houndoom, Camerupt, Jolteon, Electabuzz, Magmar, Ampharos,
   Manectric, Magneton, Raichu.
3. **Grass/Ground:** Meganium, Sceptile, Breloom, Shiftry, Ludicolo, Exeggutor, Victreebel, Tropius, Swampert,
   Donphan, Rhydon, Sandslash.
4. **Fighting/Flying:** Hitmonlee, Hitmonchan, Hitmontop, Hariyama, Heracross, Medicham, Poliwrath, Pidgeot,
   Fearow, Skarmory, Swellow, Crobat.
5. **Psychic/Fairy:** Alakazam, Espeon, Clefable, Wigglytuff, Granbull, Togetic, Mr. Mime, Xatu, Slowking, Claydol,
   Azumarill, Mawile.
6. **Steel/Rock:** Steelix, Scizor, Forretress, Golem, Armaldo, Cradily, Sudowoodo, Relicanth, Solrock, Lunatone,
   Magcargo, Corsola.
7. **Dark/Ghost:** Gengar, Umbreon, Absol, Sableye, Banette, Dusclops, Misdreavus, Cacturne, Sharpedo, Crawdaunt,
   Mightyena, Murkrow.
8. **Dragon/Steel:** Flygon, Altaria, Kingdra, Metagross, Dragonite, Skarmory, Steelix, Scizor, Magneton.

Every species has the theme's first or second type (the same check as `test_stage.cpp`), all final or fitting forms
for level 80+. Dragonite is the normal Dragon boss; here it is a minion (its line base Dratini is in `ENC_EXCL`, the
evolved form is not, as in the normal Dragon stage). Bosses are fixed; no boss repeats a normal-stage boss.

## Foes and fight rules

- **4 foes: 3 minions + boss.** Three different species from the pool, each at a random level and per-stat training
  in the gym's range (as `stageRollFoes` does now); the boss at lvMax with `bossTr` on all stats. Foe genes stay 100.
- **AI taps:** minions 1 / 1 / 2, boss `PRACTICE_AI_TAPS` (2). No free 0-tap opener in hard mode.
- **Team:** same rules as today: 1-4 fighters, home pets (awake or asleep) and Box pets not travelling, HP carries
  over, no healing inside a gym. No level gate (a weak team simply loses).
- **Engine:** no change. Best-of-two attack types, clamp 2-60 % (70 % special), sudden death from attack 21,
  immune = 0 damage, both-immune stalemate x0.25. `StageRun::foes[]` grows to 4 and `foeN` is 3 or 4.

### Notable immunity walls (pet types that deal 0 to some foes)

A wall only applies when **both** of the pet's types are walled (the attacker uses its better type).

- **Dark/Ghost (7):** pure Normal and pure Fighting pets do 0 to every Ghost foe (Gengar, Sableye, Banette,
  Dusclops, Misdreavus); pure Psychic pets do 0 to every Dark foe and to the boss Tyranitar. The hardest wall.
- **Grass/Ground (3):** pure Electric pets do 0 to Swampert, Donphan, Rhydon, Sandslash.
- **Fighting/Flying (4):** pure Ground pets do 0 to the Flying foes (Pidgeot, Fearow, Skarmory, Swellow, Crobat).
- **Psychic/Fairy (5):** pure Dragon pets (Dragonair, Shelgon, Bagon) do 0 to the Fairy foes and to the boss.
- **Steel/Rock (6) and Dragon/Steel (8):** pure Poison pets do 0 to every Steel foe (and the Steel minions of 8).
- **Fire/Electric (2):** pure Electric pets do 0 to Camerupt. **Ice/Water (1):** no immunities.

## Rewards (new `tuning.h` numbers)

Same shape as `Pet::stageDone`, a bit richer:

| `tuning.h` | Value | Meaning |
|---|---|---|
| `ECO_HARD_FIRST` | 100 | coins for the first clear (outside the daily cap, like `ECO_STAGE_FIRST` 50) |
| `ECO_HARD_REPEAT` | 20 | coins for a repeat, once per gym per day (inside `ECO_DAILY_CAP`) |
| `HARD_GROW_MIN` | 90 | growth minutes per team pet, once per gym per day (normal: 60) |
| `HARD_BOND` | 5 | bond per team pet, outside the daily cap (same as `STAGE_BOND`) |
| `HARD_LOOT_N` | 2 | boss loot items, each rolled on the `BDROP_*` table |
| `HARD_AI_TAPS_M` | {1, 1, 2} | minion taps (boss keeps `PRACTICE_AI_TAPS`) |

Levels, training and bosses live in the `HARD_STAGES` table, like `STAGES` today.

JOY +3 at the end (`practiceJoy`, once an hour) is unchanged and shared with the normal stages.

## Code plan

- **Table:** `HARD_STAGES[8]` in `stage.h` with the same `StageDef`. One index space for the UI and the run:
  `0-7` normal, `8-15` hard (`STAGE_ALL` 16, `stageDef(i)` picks the table). `STAGE_FOES_MAX` 4.
- **Unlock:** `stageUnlocked(8) = badges == 0xFF`; `stageUnlocked(8 + k) = hasBadge(8 + k - 1)`.
- **Gym list:** `renderStages` / `stagesTap` get a page index. Page 2 ("Hard") exists only once all 8 badges are
  won; before that the list looks exactly as today. Two page dots under the grid plus a tap on the left/right edge
  to flip (no swipe needed). The first time page 2 opens, a toast says the hard gyms are open.
- **Badges:** 8 new 16x16 icons `SPR_BADGE_H_*` next to the current ones in `species.h`, each split diagonally in
  its two type colours (same idea as the v2.4 egg blend). `BADGE_ICON` grows to 16. The player's badge page
  (`renderUserBadges`, 4x2) gets a **second page** for the hard badges with the same 4x2 layout (a 4x4 would shrink
  the 80 px cards). The title shows `n/8` per page.
- **Names:** `STAGE_NAME_COUNT` 8 -> 16, 8 new names per language row in `i18n.cpp` (EN/ES above, plain
  translations elsewhere).
- **Wild encounters:** `encTopStage` / `encLevelCenter` read normal badges only today. With any hard badge, the
  level center becomes that hard gym's lvMax (still capped by `ENC_LV_MAX_NORMAL` 80), but wild **training stays at the
  normal Dragon range** (70-75): a capture is an egg at level 1, so harder wild fights would add pain, not value.
- **Medals:** `MD_STAGES` (tiers 3/6/8) keeps counting normal badges only, so nothing moves for existing players.
  A new medal `MD_HARD` ("Hard champion", 3/6/8) counts the hard badges (see the decisions below).
- **Serial:** `STAGE n` accepts 1-16 (9-16 = hard, opens even if locked, as today); `BADGES mask` keeps the normal
  byte and a new `BADGES2 mask` sets the hard byte; `STAGEDAY` re-arms both daily masks.

## Save plan (no migration of existing data)

- **New NVS key `"bdg2"`** (uint8, bit k = hard gym k won). Missing = 0, so old saves load with no hard badges.
  `badges` / `"bdg"` stay as they are. `static_assert(STAGE_COUNT <= 8)` in `pet.h:115` stays true; add the same
  assert for `HARD_COUNT`.
- **Daily boss mask:** keep `"stM"` (uint8, normal gyms) and add **`"stH"`** (uint8, hard gyms) under the same day
  `"stD"`. `payStageDay` on a new day writes `stM = 0` and `stH = 0` **before** `stD` (today's order, extended): a
  power cut can lose at most one of today's rewards, never pay one twice. Missing `"stH"` = 0 = all hard rewards
  ready, which is harmless. A uint16 `"stM"` was rejected: Preferences won't read a U8 key as U16, so it would need
  a migration for no gain.
- `stageDone` keeps its write order: badge (`"bdg"` or `"bdg2"`) -> day mask -> Box records -> `save()`.
- No change to the Box record, item ids or blob sizes. Tests: a save without `"bdg2"`/`"stH"` loads with no hard
  badges and all hard rewards ready; a power cut after each write never pays twice (copy `test_stagereward.cpp`).

## Tests and balance

- `test_stage.cpp`: the hard table matches the dex (theme, no legendary / `ENC_EXCL`, art), every pool entry rolls,
  minions are 3 distinct species, `trMin >= 80` for every gym (design promise, pinned on purpose).
- The balance report gets the 8 hard rows with a sample team of L100 / training 100 pets, to tune the ranges
  before the board check.

## Decisions (2026-12-05)

The user approved the draft as written, with these answers to its open questions:

1. **Hard champion medal.** Hard badges count toward a **new medal** `MD_HARD` (EN "Hard champion", ES "Campeon
   elite"; derived from `"bdg2"`), tiers 3 / 6 / 8 in `MEDAL_T`. `MD_STAGES` keeps counting normal badges only.
   Adding a medal grows the `"pm"` blob (20 -> 21 medals, 112 -> 115 bytes), so `PM_VER` goes 2 -> 3 with a real
   migration: `pmFromV2` (`medals.h`) copies a v2 blob whole (paid tiers, event counters, the wild ids and the
   Box legacy list); the new medal starts at 0. The next `save()` writes the v3 blob; a power cut before that
   leaves the v2 one, which migrates the same way on the next boot.
2. **Hard gym 8 stays as drafted** (minions Lv 95-100, training 90-96, Salamence at 100 / 100): the
   near-impossible capstone.
3. **Wild encounters:** with hard badges, only the wild **level** follows the top hard gym's boss level (capped by
   `ENC_LV_MAX_NORMAL`); wild **training** stays at the normal Dragon range.

Choices made while building (no question asked):

- The "hard gyms are open" toast shows the first time page 2 is opened **in a boot** while no hard badge is won
  (RAM-only flag, no new NVS key).
- Hard gyms use the shared numbering in headers and serial: the team picker and the fight say "Gym 9" ... "Gym 16"
  with the gym's name under it (`STAGE 9-16` on serial).
- Two loot items show as two icons on the result card's first row; the team line says "+1.5 h"
  (`S_TEAM_REWARD_HARD`, a `static_assert` ties it to `HARD_GROW_MIN` 90).
