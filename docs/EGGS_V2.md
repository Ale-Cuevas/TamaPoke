# Eggs v2: egg picker, known eggs, eggs in the Box (backlog #30)

Spec written 2026-12-06 from main v4.12 (`c456b21`). Plan: `~/.claude/plans/create-a-plan-for-adaptive-backus.md`.
Two releases: **v4.14** (known-egg list + picker) and **v4.16** (eggs in the Box). Both change saved data: (v4.15 went to a serial `EGGPICK` fix, so the Box half is v4.16.)
`implementer` on Opus, `reviewer` on Opus, NVS backup before flashing the board.

## 1. What the player gets

- **Choose the egg.** "Hatch an egg (N)" on a vacant home and the Backpack egg cell open one **egg picker** instead
  of taking the oldest capture egg.
- **Known eggs are named.** A wild-capture egg and a death heir egg show the species ("Pikachu egg"), painted in
  its type colours, with the origin in small text (Wild capture / Heir egg). Shiny stays hidden until hatch.
- **Other eggs stay a mystery.** Walking, stage-loot, gift and farewell eggs show as a cream egg with "?" until
  they come home (unchanged: their species is drawn when they reach the yard).
- **Eggs in the Box (v4.16).** An empty Box slot can hold an egg, so the 8 places (2 home + 6 Box) can hold
  eggs too. A Box egg is frozen: its timer does not run. A yard egg can be stored and keeps its remaining time;
  it resumes when woken. A Box egg wakes only into a vacant home slot.

## 2. Decisions (user, 2026-12-06)

| Question | Answer |
|---|---|
| "Add an egg to the party" | Eggs go into empty Box slots and count toward the 8 |
| Timer in the Box | Frozen; runs only in a home yard |
| Store a yard egg | Yes; remaining time kept, resumes on wake |
| Picker | One picker for Hatch and for "To Box" |
| Which eggs are known | Capture and death (heir) only. Farewell stays a mystery |
| Label | Species name + type tint, origin small, shiny hidden |
| Mystery egg in the Box | Stays a mystery; species drawn on wake as today |
| Wake target | Vacant home slot only, no swap |

Rules derived from those (not asked, chosen to stay consistent):

- A yard egg's species is already drawn (the yard tints it by `eggSpecies()`). Storing it keeps that species and
  shiny roll, so store/wake can never re-roll an egg. In the Box it keeps its tint; only capture/heir eggs show a
  name.
- ~~Storing a pet still pulls the next Backpack egg home automatically.~~ **Changed by the user on 2026-12-06
  (v4.16):** storing a pet no longer pulls a Backpack egg home. `freeHome` brings back only an egg waiting in that
  slot's incubator; otherwise the slot goes vacant and "Hatch an egg (N)" opens the picker.
- **Backpack egg cap (user, 2026-12-06, v4.16):** the Backpack holds up to `EGG_MAX` 30 eggs (`tuning.h`; was
  `ITEM_MAX` 9). The known-egg list stays `KEGG_MAX` 9 (it sizes `cegg3`): with the list full, another known egg
  counts as a mystery egg (review: never by dropping an entry; a capture is refused with `CAP_NO_ROOM` instead).
  **Changed in v4.17 (bug fix):** the known-egg list holds `KEGG_MAX` 30 (≥ `EGG_MAX`, saved as `cegg4`, with
  `cegg3`/`cegg2` kept as mirrors), so the only egg limit is `EGG_MAX` Backpack eggs.
- **View-only picker (user, 2026-12-06, v4.16):** tapping the Backpack egg cell always opens the picker in
  `EGGPK_VIEW` mode (no "Use?" confirm, no instant hatch with one page). It replaces the "Backpack egg confirm card"
  of §5.5.
- ~~The capture limit stays: at most `CAP_EGG_MAX` (4) capture eggs waiting in the Backpack.~~ **Removed in
  v4.17:** capture and heir eggs can each fill the Backpack; `captureBlock` refuses only at `EGG_MAX`.

## 3. Today (pointers at `c456b21`)

- Backpack eggs are a count, `items[IT_EGG]` (≤ `ITEM_MAX` 9, blob `bpack`). The capture subset is
  `capN/capDex/capShiny` (`pet.h:742-744`), key `cegg2` = `[n, (dex i16 LE, shiny) × 4]` (`saveCapEggs` /
  `loadCapEggs` `pet.cpp:2949-2990`). Invariant `capN ≤ items[IT_EGG]`.
- `bagEggOut` (`pet.cpp:224`) takes capture eggs first, oldest first, else `newEgg()` draws a fresh species.
- `newEgg(save, heir, shinyForce)` (`pet.cpp:148`) brings back an incubator egg as is, or draws one; `heir > 0`
  forces the death egg's species; `shinyForce ≥ 0` marks a capture egg (`eggCap`).
- Home egg fields: `eggTarget, eggShiny, eggTaps, eggPlaced, eggSaved, eggCap, eggHeldFlag` (`petlife.h:109-117`).
  Slot 0 keys `ecap`, `eggH`; slot 1 inside `hm1` flags `HRF_EGG_SHINY/CAP/HELD` (`homerec.h:19-20`).
- `endLife` (`pet.cpp:263-318`) returns an incubator egg to the Backpack; a capture egg is re-pushed to the front
  of the list, any other egg **loses its species** (a death egg included).
- Box: `PetRecord` 55 bytes, `PET_RECORD_VER 1`, flags `REC_*` with bit 7 free (`box.h:22-50`). `recordValid`
  needs `uid != 0` and species 1..`DEX_COUNT`. Moves `store` / `wake` (`pet.cpp:3680`, `:3719`), boot repair
  `boxBoot` / `boxBootSlot` (`:3801`, `:3828`), gates `canStore` / `canWake` (`pet.h:643-650`).
- Timer: `eggtimer.h` (`eggMinutesLeft`, `eggPlacedFor`, `eggHatchMinFor`).

## 4. v4.14 — known-egg list and the picker

### 4.1 Data

Replace the capture list by a **known-egg list** of up to `ITEM_MAX` entries:

```c
enum : uint8_t { EGO_CAP = 1, EGO_HEIR = 2 };          // origin of a known egg
uint8_t kegN; int16_t kegDex[ITEM_MAX]; bool kegShiny[ITEM_MAX]; uint8_t kegOrigin[ITEM_MAX];
```

- NVS key **`cegg3`** = `[n, (dex i16 LE, shiny, origin) × ITEM_MAX]`, `CEGG3_LEN` = 1 + 4 × 9 = 37 bytes.
- **Migration:** load prefers `cegg3`; without it, read `cegg2` (or the older `cegg`) as `EGO_CAP` entries, write
  `cegg3`, then delete the old key (same pattern as `loadCapEggs` today). A cut between the two keeps both and
  the next load prefers `cegg3`.
- Invariants after load: `kegN ≤ items[IT_EGG]`; entries outside 1..`DEX_COUNT` or with an unknown origin are
  dropped; capture entries ≤ `CAP_EGG_MAX`.
- `saveBag()` (`pet.cpp:3039`) writes `bpack` then `cegg3` (replaces `cegg2`). The `save()` order in GAME_LOGIC §6
  keeps the Backpack before the home slot commit.
- Keep thin accessors for callers: `captureEggs()` counts `EGO_CAP` entries; `knownEggs()`, `knownEgg(i)`;
  `mysteryEggs() = items[IT_EGG] - kegN`.

**Heir flag on a home egg.** New `PetLife::eggHeir` (set by `newEgg` when `heir > 0`, cleared like `eggCap`).
Slot 0: key `eheir` (bool, written next to `ecap`). Slot 1: `HRF_EGG_HEIR = 1 << 5` in `hm1` flags (same
`HOME_REC_VER`; older firmware ignores the bit). `endLife` / incubator return pushes `EGO_HEIR` entries the same
way it pushes capture ones today.

### 4.2 Logic

- `bagEggOut(saveNow, int8_t pick = EGG_PICK_FIRST)`: `pick` = index into the known list, or `EGG_PICK_MYSTERY`
  (draw a fresh egg with `newEgg()`, Shiny Charm as today), or `EGG_PICK_FIRST` (today's behaviour, used by
  `freeHome`). A known egg calls `newEgg(save, dex, shinyForce)` and sets `eggCap` / `eggHeir` from its origin
  (heir eggs: `shinyForce` = their stored roll, `eggCap = false`, normal 2 h timer).
- `hatchFromBag(int8_t pick)` / `eggToHome(save, pick)` pass it through. Invalid pick → false, nothing changes.
- `capPush` becomes `kegPush(dex, shiny, origin, front)`.

### 4.3 The picker (UI)

Reuse the one-per-page map picker (`renderPicker` / `pickerTap`, `TamaPoke.ino:6471-6520`: chevrons
`yChevronHit`, "n/N" at `PICK_PAGER_Y`, pill at `PICK_PILL_Y`). New picker kind `PK_EGG` with a mode
(`EGGPK_HATCH` + home slot, `EGGPK_BOX` + Box slot in v4.16).

- **Pages:** each known egg in list order, then one "Mystery egg ×N" page when `mysteryEggs() > 0`.
- **A page:** `drawEggAt(cx, cy, s, 0, dex)` large (dex 0 + a "?" for the mystery page); title; origin line;
  hatch time line ("30 min" capture, "2 h" others, from `eggHatchMinFor`).
- **Pill:** "Hatch" (hatch mode) or "To Box" (Box mode).
- **One page only** (a single choice) → skip the picker and act at once (hatch mode only; v4.16: the Box mode and the
  view-only mode always show the page).
- **Entry points:** vacant-home "Hatch an egg (N)" (`TamaPoke.ino:2400`) and the Backpack egg confirm
  (`TamaPoke.ino:6862`). The Backpack icon stays the classic cream egg; the count stays `eggsOwned()`.

### 4.4 Strings (every row of `i18n.cpp`; EN and ES shown, the rest a plain translation)

| Id | EN | ES |
|---|---|---|
| `S_EGG_PICK_HDR` | Choose an egg | Elige un huevo |
| `S_EGG_OF_FMT` | %s egg | Huevo de %s |
| `S_EGG_MYSTERY` | Mystery egg | Huevo misterioso |
| `S_EGG_MYSTERY_N` | Mystery egg x%u | Huevo misterioso x%u |
| `S_EGG_ORIG_CAP` | Wild capture | Captura salvaje |
| `S_EGG_ORIG_HEIR` | Heir egg | Huevo heredero |
| `S_EGG_HATCH` | Hatch | Abrir |
| `S_EGG_TO_BOX` (v4.16) | To Box | A la Caja |
| `S_EGG_NEED_HOME` (v4.16) | Needs a free home | Necesita una casa libre |

Check that "Huevo de %s" fits the picker width with the longest ES species name; fall back to the species name
alone if not.

### 4.5 Serial

- `EGGS` also prints the known list: `i origin dex shiny`, then `mystery N`.
- `KEGG <dex> <cap|heir>`: add a known egg to the Backpack (debug, respects the caps).
- `EGGPICK <i|M>`: hatch Backpack egg `i` (or a mystery one) into the vacant focused slot.

### 4.6 Tests (host)

- `cegg2 → cegg3` and `cegg → cegg3` migration, cut between write and delete, garbage entries dropped.
- `bagEggOut` with each pick: right species, shiny, `eggCap`/`eggHeir`, list shrinks, count drops.
- A death egg waiting in the incubator returns to the Backpack as `EGO_HEIR` with its species (was lost before).
- `kegN ≤ items[IT_EGG]` after `setBagEggs`, load and every move.
- `hm1` round-trip with `HRF_EGG_HEIR`; slot 0 `eheir`.

## 5. v4.16 — eggs in the Box

### 5.1 The egg record

Same 55-byte `PetRecord`, a second record version used **only for eggs**:

- `PET_RECORD_VER_EGG 2`, flag `REC_EGG = 1 << 7`. Pets keep version 1, so going back to older firmware keeps
  every pet; an egg slot shows "?" there and is never overwritten (current `recordValid` rule).
- `recordValid`: version 1 as today; version 2 needs `REC_EGG`, CRC, `uid != 0`, species 0..`DEX_COUNT`
  (0 = a mystery egg not drawn yet).
- Field use for an egg (everything else 0): `speciesId` = drawn species or 0; `REC_SHINY` = shiny roll (only
  meaningful when species ≠ 0); `geneAtk` = origin (0 mystery, `EGO_CAP`, `EGO_HEIR`); `ageMinutes` = minutes
  left, frozen (0 = full timer, not placed yet; a placed egg stores at least 1); `trAtk` = `eggTaps`; `trDef` =
  `eggSaved` (shake minutes already taken, built: kept so a store/wake can't buy another hour of shaking past
  `eggShakeCapFor`); `storedEpoch` as for pets; a fresh `uid` from `newUid()`.
- Helpers in `box.h`: `recordIsEgg(r)`, `eggRecordOf(...)`, plus `Pet::boxIsPet(k)` /
  `Pet::boxIsEgg(k)`.

### 5.2 Moves and power-cut order

The project rule: at worst something exists twice, never zero times. A new transfer key **`boxE`**
(`[src, k, uid u32 LE, eggs before, known before, pick]`, 9 bytes `BOXE_LEN`, src = home slot 0/1 or `0xFE` =
Backpack) marks an egg move in progress. The last three bytes are used by the Backpack move only: on an undo
where the known-egg list was already written without the egg, the egg goes back into the list at index `pick`.

| Move | Write order | Boot repair (`boxBoot`) when `boxE` is left |
|---|---|---|
| Store a yard egg from home slot s into Box k | 1. `boxE` · 2. `box k` = egg record (minutes left from `eggMinutesLeftOf`, shake savings folded in) · 3. slot s vacant, `save()` (slot 0 keys / `hm1`) · 4. delete `boxE` | home s still an egg → clear Box k (undo); home s vacant → keep Box k. Then delete `boxE` |
| Backpack egg (pick) into Box k | 1. `boxE` (src `0xFE`, also the egg count before) · 2. `box k` · 3. `saveBag()` with the egg removed · 4. delete `boxE` | Backpack count unchanged → clear Box k (undo); dropped → keep. Delete `boxE` |
| Wake Box egg k into vacant slot s | as today's wake into a vacant slot: `boxTs` (slot 1), `boxT` = record, slot s becomes the egg, `save()`, clear Box k, delete `boxT`/`boxTs` | `boxT` holds an egg record: home s is an egg → clear Box k (done); home s vacant → keep Box k (undo) |

Wake details: a species-0 record draws its species and shiny now (`pickEggSpecies`, Shiny Charm), exactly like a
Backpack mystery egg. Then `eggSaved = trDef` and `eggPlaced = eggPlacedFor(now, hatchMin - minutesLeft - eggSaved)`
so the remaining time resumes (minutes left 0 → `placeEgg()` fresh; no clock → `placeEgg()`, the progress is lost);
(built: `eggSaved` is restored rather than 0, see §5.1)
`eggCap` / `eggHeir` from the origin; `eggTaps` restored.

### 5.3 Gates

- `canStore(k, s)` also accepts a **yard egg** in slot s: `yardEggOf(home(s))`, not held, not the starter, not
  ending. Storing an egg does not pull another Backpack egg home: the slot just goes vacant.
- `canWake(k, s)` for an egg: home s vacant only.
- `canPutEgg(k)`: Box k empty, `items[IT_EGG] > 0`.

### 5.4 Pets-only code must skip eggs

Every loop over `boxSt[k] == BOX_OK` / `boxState(k) == BOX_OK` that means "a pet" switches to `boxIsPet(k)`.
Known places at `c456b21`:

- `pet.cpp:2628` (a fighter in the Box), `slotOf` callers that expect pets, stage / wild / trip growth written
  into slot records.
- `TamaPoke.ino:1836` (serial `BOX`), `:8230` (team picker), `:9682` (Box mask), `:12594` (vacant-home "wake"
  option), `:12848` (trip candidates), pet card, release, pals.
- `boxHasPets()` (`pet.cpp:323`) is used by the gift-egg rule: keep it counting eggs too (a Box egg is "an egg
  you own"), and rename to `boxHasAny()` or add `boxHasEggs()` so the intent is clear.
- `:3048` (render hash over Box CRCs) needs no change.

### 5.5 Box UI

- Grid cell: `drawEggAt` small, tinted when species ≠ 0, cream with "?" when 0.
- Detail: name ("Pikachu egg") for capture/heir, "Mystery egg" otherwise; minutes left as `eggLeftText`; a Wake
  button, disabled with `S_EGG_NEED_HOME` when no home slot is vacant.
- Tapping an empty Box slot: if the focused home holds a storable pet or yard egg, store it (as today); if the
  Backpack has eggs, offer "To Box" too, which opens the egg picker in `EGGPK_BOX` mode. With both available, a
  two-button choice (pet name / "Add an egg").
- ~~The Backpack egg confirm card~~ (replaced, user 2026-12-06): the Backpack egg cell opens the picker view-only
  (`EGGPK_VIEW`): **Hatch** pill only when a home is vacant (into `vacantSlot()`), **To Box** only when the Box has an
  empty slot (built: the first empty slot, no slot choice), neither → a dim "No free home or Box slot"
  (`S_EGG_NO_ROOM`). One page is still shown (no instant hatch). Back returns to the Backpack.

### 5.6 Serial

- `BOX` prints egg slots as `egg <dex|?> <origin> <min left>`.
- `EGGBOX <i|M> <k>`: Backpack egg into Box slot k.
- Existing store/wake commands work for egg slots too.

### 5.7 Tests (host, `test/test_box.cpp` style with a cut after every write)

- Record round-trip and `recordValid` for version 2 / `REC_EGG`, species 0 allowed only there.
- Cut sweep for the three egg moves: never zero eggs, at most one extra.
- Wake: remaining time resumes (`eggMinutesLeftOf` right after wake == minutes stored); mystery draws on wake.
- Store → wake → store again never re-rolls species or shiny.
- Pets-only loops: team picker / trips / growth ignore egg slots; gift egg is not given while the Box holds an egg.

## 6. Board checks (PENDING_TESTS rows, EN + ES)

- v4.14: `KEGG 25 cap`, `KEGG 100 heir`, `EGG 4` → vacant home "Hatch" opens the picker with Pikachu, Voltorb and
  a Mystery ×2 page; tinted eggs and names; pick Voltorb → yard egg 2 h. Same in ES.
- v4.16: store a half-done yard egg, power-cycle, wake it back → same time left; put a mystery Backpack egg in
  the Box → cream "?"; wake → species drawn; Box full of eggs + a pet does not break trips/team picker; storing a
  pet with Backpack eggs leaves the home empty; the Backpack egg cell opens the view-only picker; 30 eggs fit.

## 7. Docs to update on release

`docs/GAME_LOGIC.md` §5 (Eggs, Endings), §6 (Box record, NVS keys, move table), §11 (Backpack), §16 (serial);
README game manual (eggs and the Box); CHANGELOG.
