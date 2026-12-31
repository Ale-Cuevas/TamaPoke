# TamaPoke game logic

> **Current as of firmware v4.46 (2026-12-31).** What changed in each version is in [CHANGELOG.md](../CHANGELOG.md).
> If `FW_VERSION` in `TamaPoke.ino` is past this, sections may be stale. The rule (CLAUDE.md) is that every commit
> that changes game logic updates this guide in the same commit; `tools/release.py bump` moves this line.

This guide has two jobs:

1. Explain how the game works: the loop, the pet's life, the screens and the systems around them.
2. Tell a developer, or Claude Code, **where each piece lives**, so a task starts from the right file and function
   instead of a read of the whole repo.

Pointers are `file:line` at the commit above. Line numbers drift, so **search by the function or constant name**
and treat the line as a hint. Player-facing numbers are in `README.md` ("Game manual"). This guide gives the code
side and flags where the README and the code disagree (§18).

**Every balance number quoted here (drain rates, timers, odds, rewards, prices) is defined in [`tuning.h`](../tuning.h).**
To tune the game, change it there (see §17, "Tuning").

---

## Contents

0. [Where is X? (quick lookup)](#0-where-is-x-quick-lookup)
1. [Architecture](#1-architecture)
2. [The runtime: setup, loop, tick, render](#2-the-runtime-setup-loop-tick-render)
3. [Screens and input](#3-screens-and-input)
4. [The pet simulation (per-minute tick)](#4-the-pet-simulation-per-minute-tick)
5. [Life cycle: eggs, evolution, endings](#5-life-cycle-eggs-evolution-endings)
6. [The Box](#6-the-box)
7. [The yard (home screen)](#7-the-yard-home-screen)
8. [Minigames](#8-minigames)
9. [Battles and stages](#9-battles-and-stages)
10. [Wild encounters](#10-wild-encounters)
11. [Steps, items, gifts and coins](#11-steps-items-gifts-and-coins)
12. [Travel and the Collection](#12-travel-and-the-collection)
13. [Persistence and offline catch-up](#13-persistence-and-offline-catch-up)
14. [Power, screen, celebrations, audio](#14-power-screen-celebrations-audio)
15. [Data pipeline, sprites, i18n](#15-data-pipeline-sprites-i18n)
16. [Serial debug commands](#16-serial-debug-commands)
17. [Tests and developer workflow](#17-tests-and-developer-workflow)
18. [Gotchas and known doc/code mismatches](#18-gotchas-and-known-doccode-mismatches)

---

## 0. Where is X? (quick lookup)

| I want to change… | Look at |
|---|---|
| **The two home pets** (which one an action hits, focus, slot 1 save) | §4 "Two home pets"; `Pet::focus` `pet.cpp:15`, `FocusGuard` `:24`, `uiFocus` `TamaPoke.ino:853`, `homeFocusTick` `:864`; `petlife.h`, `homerec.h` |
| **Player medals** (21 × Bronze/Silver/Gold, coins) | `medals.h` (table, tiers, `pm` blob); `Pet::medalValue` `pet.cpp:822`, `medalsUpdate` `:864`, `medalsMigrate` `:903`; thresholds `MEDAL_T` and coins `MEDAL_COINS` in `tuning.h` |
| **Any balance number** (a rate, timer, probability, reward or price) | **`tuning.h`**, grouped by system (the two STR games' timings, zones, points and rewards too: `STR_*`, `SWING_*`, `COMBO_*`; GUARD's `GUARD_*` and the shared DEF cap `DEF_GAIN_MAX`, v4.11). Not there: the level curve (`growth.h`), the older minigames' physics (`ballgame.h`, `zengame.h`, `dashgame.h`), the 8 stages and 8 hard gyms (`stage.h`) |
| How fast needs drain, poops, slip-ups, neglect | `Pet::tick` `pet.cpp:555`, `sleepMinute` `pet.cpp:1364`, numbers in `tuning.h` |
| Level curve / growth | `growth.h` (`levelCost`, `levelFor`, `addLevels`); `growMin` in `Pet` |
| Night / sleep schedule | `Pet::nightMinute` `pet.cpp:1399`, `goToBed` `pet.cpp:1385`, hours in `tuning.h` |
| Feeding, cake, poops, pet it | `feedFood` `pet.cpp:1191` (gate `canFeed` `:1183`; foods, favourite and effects in `food.h`), `eatCake` `:1212`, `cleanPoop` `:1457`, `clearPoops` (waterfall), `caress` `:1476`; stale poops: `stalePoops` `petlife.h:197` |
| Egg odds, shiny odds, genes | `pickEggSpecies` `pet.cpp:710`, `shinyOdds` `:444`, `hatch` `:1102`, `newEgg` `:156` |
| Known eggs, the egg picker (v4.14) | §5 "Known eggs and the egg picker"; `bagEggOut` `pet.cpp:233`, `kegPush` `:261`, `kegFit` `:286`, `loadKnownEggs` `:3511`; `eggpick.h`; `openEggPick` `TamaPoke.ino:7485`, `renderEggPick` `:7617` |
| Evolution rules | `canEvolveNow` `pet.cpp:1135`, `evolve` `:1142` |
| Farewell / release / death / Revive | `canFarewellNow` `pet.cpp:1015`, `release` `:1091`, `startDying` `:1033`, `revive` `:1051`, `letGo` `:1068`, `endLife` `:332` |
| Box store/wake and power-cut safety | `Pet::store` `pet.cpp:4352`, `wake` `:4395`, `boxBoot` `:4738`, `box.h` |
| Eggs in the Box (v4.16) | §6 "Eggs in the Box"; `storeEgg` `pet.cpp:4504`, `wakeEgg` `:4530`, `boxPutEgg` `:4581`, `boxBootEgg` `:4668`, `eggFromRecord` `:4467`; `eggRecordOf` `box.h:182`; `drawBoxEggAsk` `TamaPoke.ino:9405`, `openEggPickBox` `:7506`, `openEggView` `:7528` |
| A minigame's rules | `ballgame.h`, `zengame.h`, `dashgame.h`, `swinggame.h` (the swinging bag), `combogame.h` (combos), `guardgame.h` (GUARD, v4.11) (pure); their screens in `TamaPoke.ino` (`startSack` `:4140`, `startCombo` `:4322`, `startGuard` `:4501`) |
| A minigame's reward | `Pet::playResult` `pet.cpp:1216`, `trainStrength` `:1238` (both STR games), `zenResult` `:1269`, `guardResult` `:1291`, `dashResult` `:1316` |
| Battle damage / types / special | `battle.h` (`hitDamage` `:95`, `typeHalves` `:40`, `SpecialMeter` `:227`); the chart `TYPE_CHART` is generated in `dex.h` |
| Stages, foes, team | `stage.h` (`STAGES` `:60`, `stageRollFoes` `:226`, `StageRun` `:269`) |
| Stage rewards / loot | `Pet::stageDone` `pet.cpp:2618`, `rollBattleItem` `:1902`, `BDROP_*` in `tuning.h` |
| Wild encounters | `encounter.h` (rolls, level, species), `Pet::encCheck` `pet.cpp:2976`, `encounterDone` `:3110`, `captureWild` `:3174` |
| Coins, prices, daily cap | `economy.h`; `Pet::addCoins` `pet.cpp:1989`, `spendCoins` `:2008`, `buyItem` `:2015` |
| Items, Backpack, gifts | `IT_*` enum `pet.h:61`, `useItem` `pet.cpp:1804`, `giveGift` `:1676`, `openGift` `:1719` |
| Steps and walk rewards | `steps.h` (counter), `Pet::addSteps` `pet.cpp:1517`, `goalReward` `:1616` |
| Travel and souvenirs | `travel.h` (`travelRoll` `:91`), `Pet::startTravel` `pet.cpp:2460`, `travelComplete` `:2494` |
| Yard movement, food walking | `yard.h` (`yardStep` `:627`, BFS paths, food phases); `renderYardHome` `TamaPoke.ino:13743` |
| Yard maps / backgrounds | `yardbg.h` (TPY1), `yardEnsureMap` `TamaPoke.ino:12122`, `tools/pack_yard.py` |
| Pals scenes (the two pets together) | `pals.h` (`palsStep`, `palsStart`, `palsSceneStep`), hooked in `yardTick`; `palsCtxNow` / `palsApply` / `yardDrawPalEmote` `TamaPoke.ino` (§7) |
| Yard furniture (beds, gym, toy) | `yard_spots.h` (spots per map), `yardDrawFurniture` / `yardHomeEvt` `TamaPoke.ino`, sleep in bed and visits in `yard.h` (§7) |
| **Using the toy or the gym by tap** (toy JOY + wait, gym sessions) | `furn_use.h` (pure: `gymsCheck` `:95`, `gymsAdvance` `:134`, the `"gyms"` blob); `Pet::toyTap` `pet.cpp:2205`, `gymSessStart` `:2245`, `gymSessStepOf` `:2257`; `furnTap` / `yardFurnTick` `TamaPoke.ino:12691` / `:9814` (§4, §7) |
| **Energy Drink** (ENE 100, 1 h no ENE loss, 2 h at 1/3; every ENE decrease) | `drink.h` (pure: `drinkPhase`, `drinkCut`, `drinkRebase`, the `"edrk"` blob); `Pet::eneDrop` / `eneCut` / `drinkRefOf` / `drinkWhy`, `useItem` (`IT_EDRINK`) in `pet.cpp`; gym ticks via `gymsAdvance(..., &DrinkRef)` `furn_use.h`; numbers `DRINK_*`, `ENERGY_DRINK_*` in `tuning.h` (§4, §11) |
| **Link (ESP-NOW)** (discovery, invite, rematch, `LINKBOT`, trainer name, 1v1 Playdates, Friendship Egg `EGO_FRIEND`, 4v4 PvP Battles) | `docs/LINK.md`; `link_proto.h` (pure: `LinkSession`, `LinkBot`, `test/test_link.cpp`); `playdate.h` (pure: `LinkDaySave` `"lnk"`, gift table, `pdFriendEggChance`/`pdFriendEggSpecies`, `PlaydateScene`, `test/test_playdate.cpp`); `pvp.h` (pure: `BT_*` framing, Open vs Fair Lv 50, `PvpRun`, 6 s KO counter-pick, `PvpBot`, `test/test_pvp.cpp`); `link.h`/`link.cpp` (ESP-NOW, `stubs.cpp`); `Pet::trainerName` (`"tname"`), `Pet::playdateDone`, `Pet::pvpBattleDone`; `openLink` / `linkTick` / `renderLink` / `linkTap` in `TamaPoke.ino` |
| A screen's drawing or taps | §3 table; everything UI is in `TamaPoke.ino` |
| A string / translation | `i18n.h` (`StrId`), `i18n.cpp` (8 rows), `tools/test_i18n_formats.py` |
| Species data | `tools/dex_data.py` + `tools/gen_dex.py` → `dex.h` (generated) |
| Save format / NVS keys | `Pet::save` `pet.cpp:3209`, `Pet::load` `:3672` |
| Brightness, dim, saver, PWR | `power.h`, `burnin.h`, `pwrPress` `TamaPoke.ino:~724`, `updateBrightness` `:~754` |
| **Which board** (AMOLED-2.16 or 1.75C: pins, SD or flash, RTC, USER key) | §1 "Boards"; `board.h`, `board_amoled_216.h`, `board_amoled_175c.h`; env `tamapoke175c` in `platformio.ini` |
| **Species on the 1.75C** (only the flash set exists there) | §15 "The 1.75C flash set"; `tools/flash_set.txt`, `flashset.h`, `artset.h`, `tools/flash_image.py` |
| Celebrations / "+N" floaters | `fx.h`, `fxCollect` `TamaPoke.ino:6057`, `fxFrame` `:6154` |
| Sounds | `audio.h` (`Sfx` enum), `sfxPlay` |

---

## 1. Architecture

The firmware is an Arduino sketch: `TamaPoke.ino` at the repo root (about 10.5 k lines) plus top-level `.h`/`.cpp`
files. PlatformIO builds with `src_dir = .` and `build_src_filter = -<*> +<*.ino> +<*.cpp>`, so **any new top-level
`.cpp` goes into the firmware**. Comments in the code are in Spanish.

The code is split into three layers:

- **Tuning.** `tuning.h` holds every balance number and only those. The modules below include it.
- **Pure logic, host-tested.** These are header-only modules plus `pet.cpp`. They have no hardware access and are
  compiled on the PC by `test/Makefile`.
- **State and rules.** The `Pet` class (`pet.h`, `pet.cpp`) holds the two home pets (since v3.0: itself is the
  focused one, `other` the second, §4), player-wide state (steps, coins, badges, Backpack, Pokédex, souvenirs), the
  Box, and the NVS save.
- **Glue, screens and input.** `TamaPoke.ino` holds `setup()`, `loop()`, every screen, touch and button handling,
  the battle and minigame UI, and the yard drawing. It is not host-tested; it is checked with the renderer and on
  the board.

```mermaid
flowchart TB
  subgraph HW["Hardware drivers"]
    RTC["rtcbat.cpp: RTC, battery, PWR key"]
    IMU["imu.cpp: QMI8658 FIFO"]
    SD["sdmon.cpp: SD, sprites, PUT"]
    AUD["audio.cpp: ES8311, SFX task"]
    DISP["round_display.h: 466 UI on 480 panel"]
  end
  subgraph INO["TamaPoke.ino: glue, screens, input"]
    LOOP["setup / loop"]
    UI["render + per-screen draw/tap"]
  end
  subgraph LOGIC["Pure logic (host-tested)"]
    PET["pet.h / pet.cpp: Pet (state, rules, NVS)"]
    GAMES["ballgame.h, zengame.h, dashgame.h, swinggame.h, combogame.h, guardgame.h"]
    BAT["battle.h, stage.h, encounter.h"]
    YARD["yard.h, yardbg.h, yard_ui.h, yard_panels.h"]
    ECO["economy.h, shop.h, travel.h"]
    MISC["growth.h, eggtimer.h, steps.h, motion.h, fx.h, power.h, burnin.h, box.h"]
    TUNE["tuning.h: balance numbers"]
  end
  GEN["Generated: dex.h, species.h, souvenir_icons.h"]
  LOOP --> PET
  UI --> PET
  UI --> GAMES
  UI --> BAT
  UI --> YARD
  PET --> BAT
  PET --> ECO
  PET --> MISC
  GEN --> PET
  GEN --> UI
  TUNE --> PET
  TUNE --> GAMES
  TUNE --> BAT
  TUNE --> ECO
  TUNE --> MISC
  LOOP --> HW
```

### Source files

| File | Lines | Role |
|---|---|---|
| `TamaPoke.ino` | 10553 | Whole runtime: setup/loop, input, every screen, games and battle UI, yard, encounters |
| `tuning.h` | 378 | **Every balance number**: needs, sleep, eggs, care, bond, steps, games' rewards, battle, encounters, coins, prices, trips |
| `pet.h` / `pet.cpp` | 622 / 2864 | `Pet`: tick, growth, sleep/night, eggs, Box, NVS save/load/migrations, items, steps, travel, encounters, rewards; focus between the two home pets |
| `petlife.h` | 238 | `struct PetLife` (v3.0): every per-pet field and its const queries; `Pet` derives from it |
| `homerec.h` | 109 | `HomeRec` (v3.0): home slot 1 as one NVS blob `hm1` (version + CRC) |
| `growth.h` | 164 | Level curve (growth minutes ↔ level), `gcv` migration helpers |
| `eggtimer.h` | 67 | Yard egg: hatches after `EGG_HATCH_MIN` real minutes (`CAPTURE_EGG_MIN` for a captured egg), shakes cut it |
| `eggcolor.h` | 91 | Egg colours by type (v2.4): per-type body/shade table, the ( / ) two-type blend |
| `box.h` | – | `PetRecord` (55 B packed + CRC), slot states |
| `battle.h` | 277 | Battle engine: stats, gen-1 type chart, damage, special meter |
| `stage.h` | 296 | 8 stages + 8 hard gyms, foe rolls, `StageRun` (team carry-over), wild runs |
| `encounter.h` | 165 | Wild encounters: daily rolls, species, level, lifetime |
| `ballgame.h` / `zengame.h` / `dashgame.h` / `gametime.h` | 107 / 151 / 251 / 21 | Ball (SPD), waterfall (DEF) and sled (SPD) logic and physics |
| `swinggame.h` / `combogame.h` | 107 / 147 | The two STR games (v3.29): swinging bag (pendulum, grades, combo) and combos (Simon series, rounds, zones) |
| `guardgame.h` | 279 | GUARD, the second DEF game (v4.11): shots by sector (4 → 6 → 8), the one shield arc, grades, pairs, `guardGain` |
| `economy.h` / `shop.h` | 57 / 52 | Coin formulas and price lookups (values in `tuning.h`); shop checks, map picker |
| `travel.h` / `travel_ui.h` | 248 / 198 | Trips and souvenirs; travel screen geometry, Collection pages, Bag tabs |
| `yard.h` / `yardbg.h` / `yard_ui.h` / `yard_panels.h` | 950 / 131 / 133 / 71 | Yard walk planner, food in front, menu step-aside, sleep in bed and furniture visits (v3.20); TPY1 maps; HUD and dock kit; Play panel, pet menu, food list and pet picker geometry |
| `yard_spots.h` | 106 | Home furniture spots per yard map (v3.20), the cells they block, the tap box of the gym and toy (`yardFurnHit`) |
| `furn_use.h` | 157 | Furniture by tap: toy JOY and wait, gym session maths (ticks, ENE remainder, early ends), the `"gyms"` blob |
| `drink.h` | 100 | Energy Drink (v3.33): phase at a time, the 1/3 cut with its remainder, clock-back rebase, the `"edrk"` blob |
| `pals.h` | 1329 | The two home pets together (v3.22): scene director, timers, blockers, scenes, perks out; the off-screen queue (`palsOffStep`) |
| `gesture.h` | 88 | Touch gestures: finger tracking that survives one dropped read, tap / swipe classification (tests `test_gesture.cpp`) |
| `card_release.h` | 77 | The card's Release page: hold-to-fill button geometry and finger state (tests `test_card_release.cpp`) |
| `fx.h` | 348 | Celebration queue, "+N" overlays, change watchers |
| `power.h` / `burnin.h` | 133 / 69 | Dim, saver, frame pacing, light sleep; AMOLED orbit and saver path |
| `steps.h` / `motion.h` / `imu.h` / `imu.cpp` | 101 / 292 / 42 / 250 | Software step counter; shake, face-down, tilt; IMU reader |
| `rtcbat.h/.cpp`, `batcurve.h` | – | RTC, AXP2101, PWR key; voltage → % curve |
| `audio.h/.cpp`, `volume.h` | – | Sound effects (`Sfx` enum), 4-level volume |
| `sdmon.h/.cpp` | 66 / 327 | SD mount, PMD sprite (TPK2) / thumbs / yard map loaders, serial `PUT` |
| `i18n.h` / `i18n.cpp` | 141 / 877 | 8-language string tables |
| `dex.h`, `species.h`, `souvenir_icons.h` | – | **Generated** (see §15); do not hand-edit |
| `dexpage.h` | 59 | Pokédex gallery pages by region (v4.0, §3) |
| `typebadge.h` | 23 | Type-badge colours (fill + gloss) per `TY_*` (backlog #23, §3) |
| `round_display.h`, `qspi_fast.h`, `roundmask.h`, `ui_frame.h`, `blit.h` | – | Display layer, panel bus |
| `board.h`, `board_amoled_216.h`, `board_amoled_175c.h` | – | Board selection and each board's pins, addresses and features (§1 "Boards") |
| `artset.h`, `flashset.h` | – | Species that exist on this board (`speciesOnBoard`, `dexBoard*`); `flashset.h` is generated from `tools/flash_set.txt` (§15) |
| `link_proto.h` | – | Multiplayer Link protocol (pure, `docs/LINK.md`): 11 B header, ≤ 250 B frames, untrusted-input sanitization, MAC host election, shared seed, reliable ACKs, `LinkSession`, in-memory `LinkBot` |
| `playdate.h` | – | 1v1 Playdate logic (pure, `docs/LINK.md` §4): `"lnk"` daily cap blob (`LinkDaySave`), `PD_READY`/`PD_START`/`PD_EMOTE` framing, free gift table (`PD_GIFT_*`), Friendship Egg (`EGO_FRIEND`) chance & board-agnostic species fallback, 50 s synced `PlaydateScene` |
| `pvp.h` | – | 4v4 PvP Battle logic (pure, `docs/LINK.md` §5): `BT_TEAM`/`BT_START`/`BT_TURN`/`BT_SPECIAL`/`BT_PICK` framing, Open vs Fair Lv 50, `PvpRun` over `Battle::beginCarry`, 6 s KO counter-pick (`PVP_PICK_MS`), `PvpBot` (`LinkBotApp`) |
| `link.h` / `link.cpp` | – | ESP-NOW transport on `LINK_CHANNEL` 1 (radio on only while Link is open; stubbed in `tools/render/stubs.cpp`) |
| `wind.h` | 49 | Grass sway for the old side-view scene (not the v2.0 yard) |
| `button.h` | 27 | Key debounce |

`bringup/main.cpp` is a separate hardware-test firmware (`pio run -e bringup`).

### Boards

The firmware builds for two Waveshare boards. `board.h` includes `board_amoled_216.h` by default and
`board_amoled_175c.h` with `-D BOARD_AMOLED_175C` (env `tamapoke175c`, branch `feat/amoled-175c`). Both headers
define the same macros (every value tagged with its source) plus three feature flags; the code checks the flags,
never the board name.

| | AMOLED-2.16 (`tamapoke`) | AMOLED-1.75C (`tamapoke175c`) |
|---|---|---|
| Panel | 480×480 square, canvas at `UI_ORIGIN` 6, MADCTL 0xA0, `TP_FULL_YARD` on | 466×466 round, the canvas is the panel (`UI_ORIGIN` 0), col offset 6, no MADCTL write, `TP_FULL_YARD` off |
| Touch | CST9220, swap XY + mirror X, RST 40 | CST9217, mirror X + Y, RST 2 |
| Sprites (`BOARD_HAS_SD`) | microSD, SDMMC 1-bit, all 386 | no slot: FFat partition `ffat` in flash (`partitions_175c_32MB.csv`), only the flash set (§15) |
| Clock (`BOARD_HAS_RTC`) | PCF85063 | none: ESP32 system clock (`rtcbat.cpp`); kept in deep sleep (PWR 4 s, v4.28), lost on a full power-off |
| Keys (`BOARD_HAS_USER_BTN`) | BOOT back, USER brightness, PWR | BOOT back, PWR; brightness only on the settings screen |
| Audio | ES8311, MCLK 42 | ES8311, MCLK 16 (the codec runs off BCLK on both) |
| Flash | 16 MB, `app3M_fat9M_16MB.csv` | 32 MB, same nvs / otadata / app slots, 25.9 MB `ffat` |

What the 1.75C build changes, all behind those flags: `pinMode`, the debounced USER key and its light-sleep wake
source are compiled out (`TamaPoke.ino`, `setup` / `loop` / `idleWait`); `sdmon.cpp` mounts FFat (format on fail)
under the same `/mons` and `/yard` paths and keeps `PUT`, `LS` and `SDINFO`; `rtcBegin` / `rtcEpoch` /
`rtcSetEpoch` use `gettimeofday` / `settimeofday`. PWR held 4 s is a soft off (v4.28, below), so the clock
survives it; after a real power-off (PWR 10 s, a flat battery, unplugged) `setup` seeds the clock from `"seen"` (as
with a PCF85063 that lost power), sets `gClockLost` and opens the clock screen (`openClock`); on a new save it opens
right after the starter is picked. While `gClockLost` holds, `applyClock` only moves time forward (a time earlier
than the seeded one is the next day: off overnight, 08:00 set in the morning); the burn-in orbit hangs the canvas up to 4 px off one edge of the 466 panel (`RoundCanvas` sends only the
part on the panel and `forBands` paints the uncovered strip black, §14). The 2.16 build is unchanged.

---

## 2. The runtime: setup, loop, tick, render

### setup() — `TamaPoke.ino:395-510`

1. Serial: 8 KB RX buffer and **`setTxTimeoutMs(0)`**, so printing never blocks without a host (`:396-401`).
2. `loadLang()`, then I²C at 400 kHz with a 50 ms timeout. One bus is shared by touch, PMU, RTC, codec and IMU.
3. Display `gfx->begin` (QSPI 40 MHz) and `roundDisplayBegin`, then brightness from NVS `"bri"`, then `applyLangFont()`.
4. Touch CST9220: 3 begin attempts, `touch.reset()`, and an interrupt on the INT pin (`touchIsr`, `gTouchIrq`).
5. USER and BOOT keys.
6. `pet.timedEggs = true`, then `pet.begin()` (NVS load, migrations, `boxBoot`), then `sdBegin()` and `thumbs.load()`.
7. `rtcBegin`, `batBegin`, `pwrSetup`, `imuBegin`.
8. If the RTC is invalid, it is seeded from the saved `"seen"` epoch, so time never goes backwards (`:472-487`).
9. **`fxArmWatches()` before `pet.syncClock()`**, so levels gained while off are announced once.
10. `pet.syncClock(epoch)` runs the offline catch-up (§13).
11. `audioBegin()` plays the boot jingle.

### loop() — `TamaPoke.ino:512-638`

There is no scheduler; every pass runs this list in order:

```mermaid
flowchart TD
  A["nightHold = game/battle/evolution/box move/encounter open"] --> B["pet.update(now): ends ceremonies, runs tick() every 60 s"]
  B --> C["Cues: morning SFX, wild SFX, fxCollect, evolve-ready SFX, closeForDying"]
  C --> D["handleTouch()"]
  D --> E["zenTick"]
  E --> F["BOOT key: onBack; USER key: onBrightKey"]
  F --> G["deferred brightness save; handleSerial()"]
  G --> H["ensureMon(): reload sprite if species/shiny/SD changed"]
  H --> I["imuTick: FIFO, steps flush every 30 s, shake / face-down"]
  I --> J["dashTick; PWR key poll every 250 ms; updateBrightness"]
  J --> K["boxTick: finish a Box move"]
  K --> L["battery shutdown check; autosave flush only if dim/off/asleep"]
  L --> M["stamp lastSeenEpoch = RTC every 30 s"]
  M --> N{"frame due? (power.h frameIntervalMs)"}
  N -- yes --> O["render()"]
  N -- no --> P["idleWait: light sleep only off USB with the screen off or in the saver"]
```

**Game time.** One game minute is one real minute. `Pet::update` (`pet.cpp:538`) calls `tick()` every `PET_TICK_MS =
60000` (`pet.h:11`) using `millis()`, and loops to catch up. The RTC is used only for offline catch-up, the
real-time timers (yard egg, travel, Revive window, encounters, cake) and the hour of day.

**Render.** `render()` (`TamaPoke.ino:3750`) does three things:

- It expires dialog timers, then dispatches by priority (§3).
- "Static" screens (Box, menus) hash a `screenKey()` (`:2395`) and redraw only when it changes.
- The home path draws the yard background, the yard (`renderYardHome`), fx overlays, the evolve or farewell
  button, celebration banners, walk news, the return banner and dialogs, then calls `gfx->flush()`.

The canvas is a 466×466 `RoundCanvas` centred on the 480×480 panel, with a round mask and the burn-in orbit shift.
Since v2.5 the yard frames call `yardShowFull()`, and that flush fills the canvas corners and the panel border with
the yard map instead of black (`RoundCanvas::showUnder`, §14).
Every frame goes to the panel through `TpQspi::writePixels` (`qspi_fast.h`, v3.23): the library's QSPI bus with its
send replaced by a ping-pong one (two 8 KB internal-RAM DMA buffers of 4096 px; the CPU byte-swaps chunk N+1 while
chunk N is on the wire). The full 466×466 send takes ~25.5 ms instead of ~57 ms (the bus is now limited by the CPU
reading the PSRAM framebuffer, so 80 MHz no longer helps). `-D TP_FAST_QSPI=0` goes back to the library's send. The
`PERF` command prints the frame timing (`gFlushPrepUs` / `gFlushSendUs` in `round_display.h`, `FrameStat` in
`TamaPoke.ino`). Measurements: `docs/SMOOTH_GAMES.md`.

---

## 3. Screens and input

There is **no single screen enum**. Each screen is a global flag (`galleryOpen`, `boxOpen`, `stagesOpen`,
`teamOpen`, `gameOpen`, `sackOpen`, `comboOpen`, `zenOpen`, `guardOpen`, `dashOpen`, `bt.phase`, `encUi`, `kbOpen`, `clockOpen`, `cardOpen`,
`bagOpen`, `panelKind`, …; most are declared at `TamaPoke.ino:90-390`). `render()`, `onTap()` and `onBack()` check
them in the same priority order:

> saver → starter → yardDemo → gallery → encounter → team → stages → box → ball → sack → combos → sled → waterfall → battle →
> keyboard → clock → card → pet picker → bag/shop → panel (Play/Battle/Travel) → home (yard, egg, vacant, ceremony, dying;
> inside the yard, an open pet menu takes taps first)

```mermaid
stateDiagram-v2
  state "Yard (home)" as Yard
  state "Pokédex gallery" as Gallery
  state "Stat card (2 pages)" as Card
  state "USER page: Medals / Walk / Badges / Collection" as User
  state "Clock / settings" as Clock
  state "Pet menu (right side)" as Menu
  state "Pet picker" as Pick
  state "Play panel" as Play
  state "Bag: Items" as Bag
  state "Shop" as Shop
  state "Minigame" as Game
  state "Battle panel" as BattleMenu
  state "Stage list (Gyms)" as Stages
  state "Team picker" as Team
  state "Encounter" as Enc
  [*] --> Starter: new game
  Starter --> Yard: pick a starter
  Yard --> Gallery: swipe left
  Gallery --> Yard: swipe right on page 0, USER
  Yard --> Box: swipe right
  Box --> Yard: swipe right on page 0, USER
  Yard --> User: swipe up
  User --> Yard: swipe right on page 0, USER, back
  Card --> Keyboard: tap name
  Keyboard --> Card: OK, USER
  Card --> Yard: swipe, USER
  Yard --> Clock: swipe down
  Clock --> Yard: OK, USER
  Yard --> Menu: tap a pet
  Menu --> Yard: tap outside, USER, 30 s idle
  Menu --> Card: Status
  Yard --> Play: dock button 1
  Yard --> Bag: dock button 2
  Yard --> Shop: dock button 3
  Yard --> Link: dock button 4
  Play --> Pick: a minigame with two pets able to play
  Pick --> Game: choose a pet
  Bag --> Pick: an item both pets can use
  Bag --> Yard: USER
  Play --> Game: ball, bag, sled, waterfall
  Game --> Yard: result ends, USER (v4.6: no header-tap quit)
  Play --> Stages: battle card (Gyms)
  Stages --> Play: USER or tap the title
  Stages --> Team: open stage
  Team --> Battle: Go
  Battle --> Yard: result, USER, PWR
  Play --> Travel: travel card
  Travel --> Play: USER
  Link --> Keyboard: set/edit trainer name
  Link --> Yard: USER, Done
  Yard --> Enc: tap shaking bush
  Enc --> Team: pick one fighter
  Battle --> Enc: wild fight over
  Enc --> Yard: caught, let go, fled
  Yard --> Dying: neglect
  Dying --> Yard: Revive
  Dying --> Vacant: let go, window expired
  Vacant --> Yard: hatch an egg
```

Independently of the screen, the display has its own views: **game → screensaver → screen off → game** (short PWR
press), and an idle ladder: dim at 4.5 min, saver at 5 min (`POWER_DIM1_MS` / `POWER_DIM2_MS`, `tuning.h`).

### Screen map

| Screen | Flag | Draw | Tap / open |
|---|---|---|---|
| Yard (home) | default; `yardHomeNow()` `:7633` | `renderYardHome` `:8604` | `yardTap` `:8618` (dock → egg → wild → poop → gift → pets) |
| New-save onboarding & starter choice | `pet.awaitingStarter()`, `newSaveStep` (`NEW_AVATAR`/`NEW_NAME`/`NEW_STARTER`), `starterGen` | `renderAvatarSelect`, `renderKeyboard`, `renderStarterSelect` | `onTap` (Boy/Girl → `trainerAvatar` `"tava"` → Name → `trainerName` `"tname"` → Starter → `pet.chooseStarter`, granting `NEW_SAVE_GIFT_EGGS` wrapped egg gift + `NEW_SAVE_LURES` backpack lure; region pills KANTO/JOHTO/HOENN; 1.75C missing starters render as locked dark silhouettes via `starterSlotAvailable` in `dexpage.h`) / `onSwipe` / `onBack` |
| Gallery | `galleryOpen`, `galleryPage`, `galleryDetail` | `renderGallery` `:5535` | `galleryTap` `:5605` |
| Box | `boxOpen`, `boxAsk`, `boxMove` (pages of 6) | `renderBox` `:6443` | `boxTap` `:6056`, `boxTick` `:6115` |
| Stat card (Status in the pet menu) | `cardOpen`, `cardPage` (`CARD_PAGES` 3) | `renderCard` `:5629` → Profile `renderCardProfile` `:4813` (needs, streak, bond, berry, age, evolution line, slip-ups), Stats `renderCardStats` `:4911`, Release `renderCardRelease` `:6093` (last page, `CARD_PAGE_RELEASE`) | swipes (`onSwipe` `:1535`); tap the name to rename; hold the Release button (`card_release.h`) |
| USER page (v3.4, swipe up) | `userOpen`, `userPage`, `userMedalPage`, `userMedalTip` | `renderUser` `:5784` → Medals `renderUserMedals` `:5732`, Walk `renderUserWalk` `:4950`, Badges `renderUserBadges` `:7148`, Collection | `openUser` `:5654`, `userTap` `:5821` |
| Rename keyboard | `kbOpen` | `renderKeyboard` `:5414` | `keyboardTap` `:5439` |
| Clock / settings | `clockOpen` | `renderClock` `:3860` | `clockTap` `:3919` (time, brightness, language, volume, trainer avatar & name) |
| Pet menu + food list (v3.3) | `petMenuOpen` (slot + 1), `petMenuView` | `drawPetMenu` `:7680` (inside the yard frame) | `openPetMenu` `:7520`, `petMenuTap` `:7810`, `petMenuCheck` `:7554` (closes it when the pet can't use it any more), `closePetMenu` `:7536`; food → `yardFeedFront` |
| Pet picker (v3.3) | `petPick` (game or item) | `renderPetPick` `:7402` | `openPetPick` `:7391`, `petPickTap` `:7445`; then `uiFocus` + the game, or `bagUseOn` `:5544` |
| Play / Travel panel | `panelKind` (`TamaPoke.ino:349`; kinds in `yard_panels.h`: `PANEL_PLAY`, `PANEL_TRAVEL`) | `renderPlayPanel`, `renderTravelSetup`, `renderTravelTrip` | `playPanelTap`, `travelTap` |
| Link (ESP-NOW) | `linkOpen`, `linkUi` (`LUI_MODE/SEARCH/INVITING/INVITED/CONNECTED/PD_PICK/PD_SCENE/PD_RESULT`) | `renderLink` | `openLink` / `openLinkMode`, `linkTap`, `linkBack`, `linkTick` |
| Bag / Shop | `bagOpen`, `bagTab` (0 items, 1 shop) | `renderBag` `:5439`, `renderShop` `:4962`, `renderPicker` `:5035` | `bagTap` `:5546`, `shopTap` `:5095`, `pickerTap` `:5057` |
| Stages / team | `stagesOpen`, `teamOpen`, `teamWild` | `renderStages` `:6438`, `renderTeam` `:6545` | `openStages` `:6337`, `openTeam` `:6346`, `teamTap` `:6574` |
| Battle | `bt.phase` (`BT_INTRO/FIGHT/SWAP/END`, `:9360`) | `renderBattle` `:10106` | `battleTap` `:9631`; `closeBattle` `:9481` |
| Encounter | `encUi` (`ENCU_INTRO/BALL/THROW/DONE`, `:149`) | – | `openEncounter` `:10332`, `encTap` `:10368` |
| Minigames | `gameOpen`, `sackOpen` (swinging bag), `comboOpen`, `zenOpen`, `guardOpen` (GUARD, v4.11), `dashOpen` | `renderGame` etc. | §8 |
| Release dialog | `confirmUntil` | inline in `render()` `:2632` | the card's Release page: hold the red button `RELEASE_HOLD_MS` (`releaseHoldFire` `:1763`), or serial `RELHOLD` |
| Evolve dialog | `choiceKind` 1 (2 unused since v3.27) | `drawChoiceDialog` `:8765` | the Evolve row of the pet menu (v3.3); a '!' floats over a pet that can evolve. No farewell dialog since v3.27 |
| Dying / Revive | `pet.isDying()` | `drawDyingScreen` `:8873` | `dyingTap` `:8925` |
| Screensaver | `saverOn()` `:1890` | `renderScreensaver` `:9857` | any touch, key or shake wakes |

**Pokédex gallery pages (v4.0, `dexpage.h`, pure).** A 4×4 grid, 16 species a page, and each region starts on its
own page: Kanto 1–151 (10 pages, the last with 7 cells), Johto 152–251 (7) and Hoenn 252–386 (9), 26 in all
(`galPageCount`, `galCellDex`, `galPageOfDex`). The chevrons and swipes step one page, across regions too (a right
swipe from page 0 still closes it). Under the grid a pill reads the region and its page (`"JOHTO 2/7"`; region
names are not translated); tapping it (`GAL_GEN_HIT_*`, 200×48 from the grid's bottom edge, the back button wins
where they overlap) jumps to the next region's first page, Hoenn back to Kanto (`galNextGenPage`). The title is
`S_POKEDEX_FMT` `"POKEDEX %u/%u"` (registered / `DEX_COUNT`), also used on the empty-home screen. Tests:
`test_dex.cpp` (`dexpage.*`); renders `gallery*`, `gallery-last(-es)`, `gallery-kanto-end`, `gallery-gen-tap(-es)`.

**Type badges (backlog #23).** Glossy pill labels (dark 2 px outline, type colour with a lighter top half, white
outlined UPPER-CASE name) for the species' `type1`/`type2` (`DEX_TBL`, `TY_NONE` skipped, a repeated type shown once).
Colours are display data in `typebadge.h` (`TYPE_BADGE_FILL`, `typeBadgeGloss`), names in `TYPE_NAME` / `typeName()`
(`i18n.cpp`; ES has no accented capital I/O in the font, so PSIQUICO and DRAGON go bare). Drawing is `drawTypeBadge`
/ `drawTypeBadges` / `printOutlined` in `TamaPoke.ino` (next to `printT`), every pill `TYPE_BADGE_W` 136 wide.
Shown on the Pokédex detail view at y 316, **only for a registered species** (an unseen one must not leak its type),
on the card's Stats page in the band under the title (y 69, the slim 26 px pill), and in the zone picker
(`renderPicker`, `PICK_TYPE_Y` 69, `TYPE_BADGE_H` 28, using `encMapTypes`) under the zone name. The Profile page has none
(no room under the name without entering the rename tap zone). Renders `gallery-detail-dual(-es)`,
`card-stats-{fighting,dual,electric-es,psychic-es,dual-es}`, `picker-*`.

### Input routing

- **Touch.** `handleTouch` (`TamaPoke.ino:2425`) is polled every 20 ms and gated by the INT line. Coordinates are
  shifted by the orbit offset.
  - Some screens take raw presses first: bag (every press is a hit), waterfall (finger held), sled (taps do nothing, it is played by tilting),
    battle (any press charges the meter).
  - Everything else goes through a gesture machine (`gesture.h`, pure, tests `test_gesture.cpp`; values in
    `tuning.h` next to the dim steps). Each read goes to `touchStep`, which tracks the finger in `gTouch`; the
    gesture is decided **on lift** by `gestClassify` (v4.25):
    - lift: `getPoint()` returns 0 both on release and on a failed read, so one empty read does not end the
      gesture; it takes `TOUCH_LIFT_READS` 2 in a row (a dropped read used to split a swipe into a tap and a stub);
    - a swipe goes by its main axis: at least `SWIPE_MIN_PX` 95 (measured on the board: real swipes ≥ 109 px, a slipping tap 60-83 px) and `SWIPE_AXIS_X10` 12/10 of the other axis, in
      under `SWIPE_MAX_MS` 1200 → `onSwipe` `:2596` (horizontal) / `onSwipeV` `:2574` (vertical). Until v4.24 it
      was |dx| > 80 with |dy| < 70 in < 800 ms, so an arcing thumb swipe did nothing;
    - a tap (< `TAP_MAX_MS` 1500, < `TAP_SLOP_PX` 40 on both axes) → `onTap` `:2814`, at the touch-down point;
    - between the two (40-95 px, or diagonal) nothing happens. The duration ends at the last read with a finger;
    - `TOUCHLOG 1` prints a `GESTURE` line per lift (verdict, dx, dy, dt, reads, dropped reads, the largest gap
      between reads: how long a frame kept the touch unread); `TOUCHLOG 2` also every read.
    - the screens that read raw presses above reset `gTouch` (`touchReset`), so a gesture never spans them;
    - on the card's last page, a finger held on the red button (`relHoldDown` / `relHoldMove` / `relHoldUp`,
      `card_release.h`) fills it over `RELEASE_HOLD_MS` 2 s; leaving the button, moving more than `REL_SLOP_PX`
      (a swipe) or lifting resets it; when full the card closes and the release dialog opens (`holdFired`, so the
      lift does nothing). A tap on the button never closes the card. Greyed (no fill) for an egg, a vacant slot, an evolving pet or `busyEnding()` (`releaseCanHold`).
      (Until v3.24 a 3 s still hold on the pet in the yard opened the dialog; that trigger is gone.)
  - A touch on a dim screen or the saver only wakes it (`swallowGesture`).
  - **Screen off by PWR: only PWR turns it back on** (v4.24). `handleTouch` drops touches without reading the
    chip, `onBack` and `onBrightKey` return, and `idleWait` neither arms the touch INT, BOOT or USER as light-sleep
    wake sources nor stays awake for them (PWR is read from the PMU after each 200 ms timer wake). A shake or
    face-down already did nothing there.
- **BOOT key** = back. `onBack` (`:2715`) peels the topmost layer. Quitting a game or battle with BOOT pays nothing.
- **USER key** = brightness. `onBrightKey` (`:2705`) → `cycleBright` (4 levels, NVS `"bri"`).
- **PWR short.** `pwrPress` (`:1161`) cycles game → saver → off. Entering saver or off abandons a battle, an
  encounter, the waterfall, the sled and the two STR games (swinging bag, combos; v3.29). **PWR long (4 s)** turns the board off and the clock keeps time on both boards:
  - 2.16: the AXP2101 cuts the power (`setPowerKeyPressOffTime` 4 s in `pwrSetup`); the PCF85063 keeps time.
  - 1.75C (no clock chip, v4.28): the firmware does it. `pwrSetup` sets the PMU's own cut to 10 s (a failsafe
    for a frozen board) and enables its long-press (1.5 s, `PWR_LONG_IRQ_MS`) and edge IRQs; `pwrReadIrq` reads
    them every 250 ms and `PwrHold` (`pwrhold.h`, test `test_pwrhold.cpp`) fires once the key has been held
    `PWR_SOFTOFF_MS` (4 s; any edge after the long press is the release). `softPowerOff` (`TamaPoke.ino`) stamps
    `lastSeenEpoch`, saves (`saveNow`), puts the panel, touch (`touch.sleep`), IMU (`imuSleep`) and codec
    (`audioPowerDown`) to sleep, holds the amplifier pin low, waits for the key to be released and enters ESP32
    deep sleep (`offSleep`, which first disarms every wake source: light sleep leaves its timer armed), which keeps the system clock. Only PWR (GPIO3 high, ext0) wakes it: neither BOOT nor
    the touch panel. At the top of `setup`, before anything is started, the key must stay held for
    `PWR_ON_HOLD_MS` (2 s, `pwrOnHeld`), or the chip goes straight back to sleep with the screen dark. The clock
    then gets the RC oscillator's drift taken off (`offClockFix`, `SOFTOFF_DRIFT_PPM`; the time at power-off
    is kept in RTC memory), and `pet.syncClock` applies the time off (§13) as on the 2.16. Serial `OFF [s]` does
    the same (with `s`, a timer also wakes it, with no hold).
- **IMU.** In `imuTick`:
  - Shake → `onShake` (`:1098`): wakes the screen; with the screen on, the pet wakes grumpy or gets dizzy, and the
    yard egg wobbles and loses 5 min.
  - Face-down for 3 s → `onFaceDown` (`:1112`): the pet goes to bed if the hour is 20–06, and the screen goes dark.
  - Tilt drives the yard walk and the sled. The detectors read screen axes (+X right, +Y top, +Z out, the 2.16's
    chip axes); `imu.cpp` maps each board's chip axes to them with `BOARD_IMU_SCREEN_X/Y` (the 1.75C chip is
    turned 90°: screen X = −chip Y, screen Y = chip X; `test_imu_axes.cpp` pins the poses measured on it).

---

## 4. The pet simulation (per-minute tick)

### Data model (`PetLife` in `petlife.h`, `Pet` in `pet.h`)

| Group | Fields | Notes |
|---|---|---|
| Needs 0–100 | `fullness`, `joy`, `energy` (start 80/80/80), `poops` (≤ `POOP_MAX` 3, each with a pet-age stamp `poopAt[]`), `weight`. `hygiene` (v3.1) is kept for the save format only, always 100 | `lowestStat()` `petlife.h:176`; `mood()` `petlife.h:180` |
| Identity | `speciesId` (−1 = egg or vacant), `vacant`, `shiny`, `nick[12]`, `uid` (0 for egg/vacant), `berryKnown` | `isEgg()` is **also true for a vacant home**; use `isVacant()` |
| Time | `ageMinutes` (real age), `growMin` (level comes only from this), `lastSeenEpoch` | `level() = levelFor(growMin)` |
| Battle | `geneAtk/Def/Spe` (90–110), `trAtk/Def/Spe` (0–100) | §9 |
| Care | `careMistakes`, `mistakeCooldown`, `sleeping`, `satedUntil` (cake) | |
| Bond and records | `bond`, `bondToday/bondDay`, `streak`, `bestStreak`, `lastCareDay`; per pet `counted` (v3.4: which player medals it already counts for) | |
| Ending | `ceremony`, `lastEnd` (`CER_*` `pet.h:36`), `dying`, `dyingMin`, `neglectMin`, `deathMin`, `deathEgg` | `busyEnding()` blocks most actions |
| Egg | `eggTarget`, `eggShiny`, `eggTaps`, `eggPlaced`, `eggHeldFlag`, `eggCap`, `eggHeir` (v4.14); player-wide known-egg list `kegN/kegDex/kegShiny/kegOrigin` | §5 |
| Player-wide (survive a new pet) | steps, `items[]`, gifts, coins, badges, dex bitmaps, souvenirs, owned maps, high scores | |

### Two home pets (v3.0)

Home has two slots (`HOME_SLOTS`); each is a pet, an egg or vacant. Every per-pet field above lives in
`struct PetLife` (`petlife.h`), and `class Pet : public PetLife`, so `pet.fullness` and friends are **the focused
slot** (`pet.focusSlot`). The other slot is `pet.other`.

- `focus(s)` (`pet.cpp:15`) swaps the base subobject with `other`; nothing is saved. `home(s)` is a const view of
  slot s whatever the focus (the yard draws both pets with it), `slotRef(s)` a mutable one.
- Logic that must act per slot runs under an RAII `FocusGuard` (`pet.cpp:24`), which restores the focus: `tick`
  (per-slot part in `tickHome`), `update` (ceremony end), `syncClock`, `addSteps`/`goalReward`, `stageDone`,
  `encounterDone`, `store`/`wake`, `boxBoot`, `shaken`/`wakeGrumpy`/`sleepDeferred`. `onSlot(s, f)` does the same for
  UI actions on a given pet (poop tap, food). A nested guard for the other slot is refused (its body is skipped,
  `focusErrors++`; on the host it aborts).
- `save()`/`load()` never depend on focus: slot 0 uses the old keys, slot 1 the `hm1` blob (§13).
- The UI changes focus only with `uiFocus(s)` (`TamaPoke.ino:853`), refused while a game, battle, card, keyboard,
  dialog, gallery, Box screen, dying screen or ceremony is open (`uiModalOpen`). `homeFocusTick` (`:864`) moves the
  focus to a dying pet and away from a vacant slot.
- **Player-wide, not per pet:** the streak (`registerCare` gives each pet its own first-care bond through
  `careDay`, NVS `pcd` for slot 0), `lastEnd`, `starterPick`, steps, items, gifts, coins, Pokédex, badges, team,
  travel, encounter, `nightHold`, `morningWake`.
- Walk perks (JOY, weight, bond, goal levels) go to every awake hatched home pet; finds, eggs and coins once.
  Shake and face-down act on both. Hourly stage JOY goes to both home pets; wild-win JOY to the one that fought.
- Existing v2.x saves have no `hm1`: slot 1 starts vacant.

### One tick — `Pet::tick` `pet.cpp:555`, per slot in `tickHome` `:574`

```mermaid
flowchart TD
  A["tick, every 60 s"] --> B["travelCheck, encCheck (always run, once)"]
  B --> B2["then for each home slot (FocusGuard): tickHome"]
  B --> C{"dying?"}
  C -- yes --> C1["dyingMin++; at 60 min: diedNow"]
  C -- no --> D
  C1 --> D{"ceremony, dying, vacant or starter pick?"}
  D -- yes --> Z["return (time stops)"]
  D -- no --> E["ageMinutes++"]
  E --> F{"egg?"}
  F -- yes --> F1["hatch if yard timer is done"] --> Z
  F -- no --> G["nightMinute(hour); growMin++ unless asleep 23:00-09:00"]
  G --> H{"asleep?"}
  H -- yes --> H1["sleepMinute: ENE +6 (+7/8/10 with a bed), slow drain with floors; weight -1 per 30 min"] --> Z
  H -- no --> HM["homeMinute (v3.20): gym and toy, if owned"] --> I["FOOD -10 per 21 min (not while cake-full); every 3 min ENE -1 (-2 if weight > 50); 5 % poop if FOOD > 40; weight -1 per 15 min; every 6 min JOY -1, plus -1 every min if FOOD < 30; every POOP_JOY_EVERY 12 min JOY -= POOP_JOY_DRAIN[stale poops] (0/1/2/4; stale = older than 5 min)"]
  I --> J["goodTicks: 720 min with every need >= 40 gives DEF +1"]
  J --> K{"lowest need <= 10 and cooldown 0?"}
  K -- yes --> K1["slip-up: careMistakes++, cooldown 60, bond -1"]
  K -- no --> L
  K1 --> L["(after both slots) medalsUpdate: count, pay tiers in RAM"]
  L --> M{"all three needs = 0?"}
  M -- "bond > 0" --> M1["bond fades about 3.3/min (about 30 min)"]
  M -- "bond = 0" --> M2["deathMin++; at 30: startDying"]
  M -- no --> M3["reset neglect counters (lost bond stays lost)"]
```

**Sleep drain** (`sleepMinute`, `pet.cpp:1161`): ENE +6/min (`SLEEP_ENE_GAIN`), or `BED_ENE_GAIN[bed tier]` =
7 / 8 / 10 with a bed (v3.20, naps too).

| | FOOD, JOY |
|---|---|
| Day nap | −1 every 4 min (`NAP_FOOD_JOY_EVERY`), floors 30 / 35 |
| Night (22:00–09:00) | −1 every 16 min (`NIGHT_FOOD_JOY_EVERY`, v3.13), floor 50 |

`dropTo(v, d, floor)` (`pet.cpp:457`) applies the floors. No poops, stale-poop drain, slip-ups or neglect happen while asleep.

**Every ENE decrease goes through `Pet::eneDrop(d, floor, epoch)`** (v3.33, the Energy Drink, §11): the awake drain
(ENE and the overweight extra, now in one call), the offline replay's drain (with that minute's epoch), the four
minigame costs (`playResult`, `trainStrength`, `zenResult`, `guardResult`, `dashResult`), the legacy `play()`, and the autonomous gym
(`homeMinute`, which now takes the minute's epoch). Gym-session ticks go through the same drink via the `DrinkRef`
passed to `gymsAdvance`. Battles and encounters cost no ENE. Sets that are not decreases (Revive, death, debug
`NEED`, `ABANDON`, `NEGLECT`) are not routed.

### Sleep and night (needs the clock)

Constants are in `tuning.h`: `EVENING_HOUR` 20, `SLEEPY_HOUR` 22, `BED_HOUR` 23, `WAKE_HOUR` 9 (v3.11; was 8),
`NIGHT_RESLEEP_MIN` 30, `BED_BOND` 3.

- **22:00** `sleepy()` (`pet.h:279`): a "zzz" bubble. Putting the pet to bed now gives **+3 bond**, once a night
  (`goToBed`, `pet.cpp:1182`).
- **23:00** auto-sleep (`nightMinute`, `pet.cpp:1196`). If it is woken before 09:00, it sleeps again after 30 min
  awake. `nightHold` delays this while a game, battle, evolution or Box move is open.
- **09:00** a night sleep (`nightSleep`, set for bedtimes 20:00–08:59) wakes by itself and plays `SFX_MORNING`. A
  nap is not woken. A nap that reaches bed hours (23:00–08:59) becomes a night sleep. The Box keeps the
  difference (`REC_NIGHT`, v3.19; home slots use `nslp` / `HRF_NIGHT`): a napping pet woken out of the Box in the
  day keeps napping, a night sleeper woken out of it after 09:00 wakes on the next minute.
- Shaking the board while the pet sleeps calls `wakeGrumpy()` (`pet.cpp:1834`): −5 JOY.
- **Good-morning bonus (v3.20, beds).** `UpgSlot::sleptMin` (in `"upg"`, so a reboot mid-night keeps it) counts
  the minutes slept while `nightSleep`, saturating at `BED_MORNING_MIN_SLEEP` 360. Every sleep start (`goToBed`,
  the 23:00 auto-sleep, a pet coming out of the Box via `fromRecord`) and every wake (`toggleLight`, `wakeGrumpy`,
  any awake `nightMinute`) resets it. When the 09:00 auto-wake fires with the counter at 360 and a bed owned, the
  pet gets `BED_MORNING_JOY[tier]` = +5 / +10 / +15 JOY and the counter goes back to 0 (once a night). Live, it
  pushes `HE_MORNING` (a = JOY actually added) to the home event queue; offline it pays silently. A nap, a
  manual early wake or a shake wake pay nothing.

### Home upgrades in the tick (v3.20)

`Pet::homeMinute(h, day, live)` (`pet.cpp:2141`) runs once per awake minute of each home slot: from `tickHome`
right after the sleep branch (with `today()`), and from `syncHome`'s offline awake branch with the **replayed
minute's day** (`(seen + (i+1)*60) / 86400`), so the daily caps roll over correctly in a long replay. It does
nothing without a clock, at night (`nightHour`: 22:00–08:59), asleep, for an egg/vacant slot, during an ending,
an evolution or the starter pick, and (live only) while `nightHold` is set (game, battle, encounter, Box move).
It is not care: no streak, bond or coins.

- **Per-slot counters** `UpgSlot {uid, day, gymGains, toyPlays, sleptMin}` (`upgrade.h`), keyed by the pet's
  `uid`: `upgSlotNow()` (`pet.cpp:2120`) wipes them when the slot holds another pet. `day` resets `gymGains` and
  `toyPlays`, not `sleptMin`.
- **Gym** (tier g): each minute with every need ≥ `GYM_NEED_MIN` 40 adds 1 to the RAM-only `gymMin[slot]`; at
  `GYM_EVERY_MIN[g]` 60 / 45 / 30 the lowest of `trAtk/trDef/trSpe` still below `GYM_CAP[g]` 25 / 40 / 60 gets +1
  (`gymPick`, ties ATK → DEF → SPD; a stat above the cap is never lowered), ENE −`GYM_ENE_COST` 3 (`dropTo`, floor
  `GAME_FLOOR`), at most `GYM_DAY_MAX[g]` 4 / 6 / 8 a day. Live it pushes `HE_GYM` (a = 0/1/2); the "+1 ATK"
  popup already comes from `fxTrainW`.
- **Toy** (tier t): with JOY < `TOY_JOY_BELOW` 70, `random(100) < TOY_PLAY_CHANCE` 2 → +`TOY_JOY[t]` 3 / 4 / 5
  JOY, at most `TOY_DAY_MAX[t]` 3 / 5 / 7 a day. Live it pushes `HE_TOY` (a = JOY added).
- **Events** go to a RAM ring of `HOME_EVT_Q` 8 (`HomeEvtRing`, oldest dropped); the UI drains it with
  `takeHomeEvt` (`pet.cpp:2066`).

### Furniture by tap: the toy and gym sessions (`furn_use.h`)

Tapping the owned toy or gym in the yard lets the player pick a pet that uses it (UI in §7). The pure maths is in
`furn_use.h` (host tests `test/test_furn_use.cpp`); `Pet` holds the state. A pet can use furniture
(`Pet::furnPetWhy` `pet.cpp:2195`, reasons `FU_*`) when it is hatched, awake, not in an ending, dying or evolving,
and not already in a gym session. It is not care: no streak, bond, coins or medals.

- **Toy** (`Pet::toyTap` `:1966`): +`TOY_TAP_JOY[tier]` 10 / 15 / 20 JOY, then that pet waits `TOY_TAP_WAIT_MIN` 10
  minutes (RAM only, `toyTapUid/toyTapMs`, `millis`; a reboot clears it). During the wait a tap gives `FU_WAIT` and
  no JOY. No daily cap.
- **Gym session** (`gymSessStart` `:1995`): 1, 2 or 3 h of real time (`GYM_SESSION_HOURS`), needs a clock. Refused
  with no session when ATK, DEF and SPD are all at or above `GYM_CAP[tier]` (`FU_CAP`, checked first) or ENE is
  below `GYM_SESSION_ENE` 8 (`FU_TIRED`), or with less than `GYM_SESSION_EVERY_MIN` left before `BED_HOUR`
  (`FU_LATE`, `gymsMinToBed`; 0 at night). A duration that would run past `BED_HOUR` is refused (`gymHourFits`; 1 h
  always fits). The session is epoch-based like the cake: every `GYM_SESSION_EVERY_MIN`
  10 minutes since the start, `gymsAdvance` (`furn_use.h:134`) gives +1 to EACH of ATK, DEF and SPD still under the
  cap (stats at the cap are skipped, the others still rise; up to 3 points per tick and `gymsAdvance` returns
  them all; the autonomous gym keeps `gymPick`) and charges ENE once per tick: `GYM_SESSION_ENE` per hour split over the 6 ticks,
  the remainder kept in `eneAcc`, so each whole hour costs exactly 8 (1, 1, 2, 1, 1, 2). It is not limited by
  `GYM_DAY_MAX`. It ends early as soon as nothing is under the cap (`GSE_CAP`) or ENE can't pay the next tick
  without going under `GYM_SESSION_ENE_FLOOR` (= `GAME_FLOOR` 5; `GSE_TIRED`), and at the end time (`GSE_TIME`). The
  player can stop it from the pet menu (`gymSessStop`, ticks already due count, `GSE_STOP`).
- **Where it runs:** `gymSessMinute(epoch)` (`gymSessStepOf` `:2257`) right after `nightMinute` in `tickHome` (with
  `lastSeenEpoch`) and in `syncHome`'s offline replay (with that minute's epoch), so a 3 h gap replays the same 18
  points, and a pet that falls asleep in the replay stops at its bedtime. `gymSessSweep` (`:2303`, end of `tick()`
  and `syncClock`) cancels a running session whose slot is asleep, ending, dying, vacant, an egg, another uid or
  without a gym (`GSE_CANCEL`); `Pet::store` cancels it too (a Box move). An evolution does not stop it. While a
  session runs, the autonomous gym (`homeMinute`) is paused for that pet (no `gymMin`, no `HE_GYM`); its toy keeps
  playing on its own.
- **Clock set backwards** (`setClock`, or an RTC behind `seen` in `syncClock`): `gymSessRebase` / `gymsRebase`
  restarts the session at the new time with the time it had left (`lastTick = now`, `endEpoch = now + left`).
- **A training pet is busy:** `homeCanFight(s)` (= `canBattle()` and no session) gates the battle team, stage entry,
  the wild fighter and the Lure; `homeCanPlay` (minigames) excludes it too. A denied card says "<name> is training"
  (`furnTrainingToast`, drawn on the Play panel and the team screen too).
- **Energy Drink (v3.33):** the pet's drink (§11) is passed to `gymsAdvance` as a `DrinkRef` (`drinkRefOf(s)`): each
  tick's charge (`gymsTickCost`) goes through `drinkCut` at **that tick's epoch**, so it is 0 during the drink's
  first hour and a third (sharing the pet's remainder with its other ENE drains) in the next two; the `GSE_TIRED`
  check uses the same cut cost. `eneAcc` keeps splitting the undrunk cost, so the session's schedule doesn't change.
  The drink is allowed during a session (its main use): a low-ENE pet can drink and keep training.
- **Summary:** an ended session with points keeps `GS_DONE` and its `gained[3]` until the yard shows it
  (`takeGymSummary`, once); with no points it just ends (`GS_NONE`).
- **Save:** NVS `"gyms"` (§13).

### Care actions

| Action | Code | Effect |
|---|---|---|
| Plain berry | `feedFood(FOOD_PLAIN)` `pet.cpp:1191` | Free and unlimited: +20 FOOD (`PLAIN_BERRY_FOOD`) |
| Coloured berry (5 since v4.9; 6 in v3.2-v4.8) | `feedFood(FOOD_BERRY0..5)` | Spends one `IT_BERRY_*`: +30 FOOD, +3 JOY. The line's favourite (`favBerryOf(dex)` in `food.h`, from the **base form**, so it survives evolution; `berryBaseOf` uses the lowest gen 1 species of the line when it has one, so the v4.0 babies Pichu/Cleffa/Tyrogue... did not change the berry of existing Kanto pets, pinned by a test) gives +35 FOOD, +12 JOY, bond +2 and reveals it (`berryKnown`). Only the "known" bit is saved (`"fk"`, `REC_FAV6`), never the colour |
| Cake | `eatCake` `:910` (= `feedFood(FOOD_CAKE)`) | FOOD 100 and kept full for 180 min (`satedUntil`), +12 JOY, +12 weight |
| Tap a poop | `cleanPoop` `:1103` | Removes that poop (the only way, besides the waterfall); counts as the day's care; works asleep |
| Pet it (heart) | `caress` `:1125` | +20 JOY (`CARESS_JOY`); bond +1 at most every 15 min; awake only |
| Light | `toggleLight` `:1145` | Sleep or wake |
| Item | `useItem` `:1306` (gate `canUseItem` `:1293`) | Foods go through `feedFood` (Golden Berry +50 FOOD +15 JOY); vitamins +3 training; Rare Candy +1 level |

In the yard pet menu, food is applied **immediately when tapped** (`petFoodPick` calls `pet.feedFood`, plays `SFX_EAT`,
pops the heart, and updates the menu need bars right away), with a short `FEED_COOLDOWN_MS` (500 ms) cooldown between
consecutive feeds. `yardFeedFront` places the food in front of the pet purely as a cosmetic `YF_EAT` bite visual (§7).

### Bond, streak, medals

- **`registerCare()`** (`pet.cpp:527`) runs on the first care of each calendar day. It updates the streak (+1 if
  yesterday, else 1), gives bond +4 (outside the cap), and records milestones at 3, 7, 30 and 100 days.
- **`addBond()`** (`pet.cpp:554`) enforces `BOND_DAY_CAP` 10 per day. Outside the cap: the first care of the day,
  bedtime +3, walk goals, stage boss +5.
- **Bond losses:** −1 per slip-up (floor 1), and the neglect fade.
- **`careBonus()`** (`pet.cpp:520`) = min(streak, 30)/3 + bond/25, at most 14. It improves egg and shiny odds.

### Player medals (v3.4)

Per-pet medals are gone. 20 player medals (`medals.h`), each with Bronze / Silver / Gold at the thresholds in
`MEDAL_T` (`tuning.h`), paying `MEDAL_COINS` 25 / 75 / 200 with `addCoins(n, false)` (outside the daily cap).

- **Sources.** *Pet* medals (0-6: pets to Lv 10/25/50, bond 100, final form, in shape, favourite found) count each
  pet once: the pet carries `counted` bits (`pmc` for slot 0, `PetRecord.medals` with `REC_V3` for slot 1 and the
  Box), so Box moves never count it twice; a pet that grows in the Box counts when woken. *Event* medals
  (evolutions, farewells, 10 000-step days, wild wins, captures, trips, Playmates) bump a counter at the event; wild wins and
  captures remember the encounter id so a replay after a power cut doesn't count again. *Derived* medals (species,
  shinies, best streak, total steps, badges, souvenirs, hard badges) read live state.
- **`medalsUpdate()`** (`pet.cpp:738`) runs at the end of `tick` and `addSteps` and at the start of `save()`. It never
  writes flash: it counts, pays reached tiers and queues `MedalNews` banners (`FXB_MEDAL`: medal, tier, coins).
- **NVS `pm`** (`PlayerMedals`, version + CRC): tier paid per medal, counters, encounter ids, and a list of
  `{uid, bits}` recorded at migration for Box pets. Written before `cn`, so a power cut can lose a payout but never
  pay twice. If `pm` fails to write, `save()` stops there with `pendingSave`.
- **Migration** (`medalsMigrate` `:903`, in `begin()`): with **no** `pm` key, count both home pets and every Box
  record once, pay every reached tier in full and queue the banners, then remove the old `medal`/`tmedal` keys. An
  **existing but unreadable** `pm` is recounted without paying (tiers set to those reached). Any `PM_VER` bump needs a
  real migration. `PM_VER` is 2 since v3.22 (the 20th medal, Playmates). An old v1 `pm` (exactly 109 bytes, `ver` 1,
  valid CRC over the v1 layout; `pmV1Tiers` in `medals.h`) is recounted without paying, but keeps the 19 tiers it
  had paid: each tier is `max(recounted, v1 tier)`, so nothing already paid is lost or paid again. Its counters are
  not copied: event counters (Evolution, Farewell, Marathon, Wild, Catch, Trips) restart at 0, and reaching tiers
  1-2 again pays nothing, while a higher tier still pays once. Playmates starts at tier 0. A v1 blob with a bad CRC
  is treated like any unreadable `pm` (test `un_pm_v1_conserva_sus_tramos_sin_pagar`).
- **`PM_VER` 3 (backlog #7, the 21st medal, Hard champion `MD_HARD`).** A v2 `pm` (exactly 112 bytes, `ver` 2,
  valid CRC; `PM_V2_SIZE`) is **migrated whole** at load by `pmFromV2` (`medals.h`): the 20 paid tiers, the 20
  counters, `wildId`/`catchId` and the Box legacy list are copied; `MD_HARD` starts at tier 0 (it is derived, so
  it reads `"bdg2"`). It is not a recount (`medalsMigratedNow()` stays false, nothing is paid). `pmHave` stays
  false, so the next `save()` writes the 115-byte v3 blob; a power cut before that leaves the v2 blob, which
  migrates the same way next boot. A v2 blob with a bad CRC is recounted without paying, like any unreadable `pm`
  (tests `un_pm_v2_*` in `test_medals.cpp`).
  Downgrading to firmware below v4.3 is not supported for medals: v4.2 reads a 115-byte `pm` as damaged, recounts
  the derived medals and resets the event counters (evolutions, farewells, 10k days, wild wins, catches, trips,
  playmates), whose tiers are then paid again as they climb back.
- **Hard champion (backlog #7, `MD_HARD`, derived).** `hardBadgeCount()` (bits of `"bdg2"`), tiers 3 / 6 / 8. The
  normal badges keep counting only for Stage champion (`MD_STAGES`) and the hard ones only for this one. The
  USER medal list now has 5 pages of 5 rows (the last one holds Hard champion alone).
- **Playmates (v3.22, `MD_PLAYMATES`, event).** `palSceneSeen()` bumps it once per play scene or cheer-up seen in the
  yard (perk paid or not); thresholds `{10, 50, 200}`.

### Pals perks (v3.22, `docs/HOME_AND_PALS.md` FR-PALS.3/.4/.9)

`palPlayPerk(slot)` (after a play scene, `PAL_PLAY_JOY`, `PAL_PLAY_PAY_DAY` a day per pet) and `palCheerPerk(slot)`
(the cheered-up sad one, `PAL_CHEER_JOY`, `PAL_CHEER_DAY` a day) add JOY (clamp 100) to that slot's pet and return
the JOY actually added; 0 if the slot is vacant/an egg/asleep/ending, there is no clock, or the daily cap is used
(a full JOY still counts as paid). No bond, care, streak or coins. They act through `slotRef(slot)`, never moving the
focus. The counters are `PalSlot {uid, day, playsPaid, cheersPaid}` (`pal_perks.h`), reset when the uid or day
changes (`palRoll`); stored in NVS `pal`. Tests: `test/test_pal_perks.cpp`.

### Growth and level

- Level comes from `growMin`, which counts every minute alive (awake or asleep, and offline), except asleep from
  `BED_HOUR` 23 to `WAKE_HOUR` 9 (v4.37, `Pet::growsNow`, live and offline; naps, sleep before 23:00, being awake at
  night and a board with no clock still count). Care does not speed it up.
- **Awake drain** (v4.37): from full, FOOD empties in 3 h 30 (`FOOD_DRAIN` 10 per `FOOD_DRAIN_EVERY` 21 min,
  `Pet::foodDrainAt`), ENE in 5 h (1 per 3 min), JOY in about 3 h on average with hunger and uncleaned poops
  (1 per 6 min, +1 per min under 30 FOOD, poops every 12 min).
- **Cost per level** (`growth.h` `levelCost` `:56`): 20 min for levels 1–10, the `LV_COST[]` table for 11–90
  (20 → 120 min, log curve), and 120 min from 90. Max level is `LEVEL_MAX` = 100 (`levelFor` clamps any higher
  `growMin` to 100, `canUseItem(IT_RARECANDY)` requires `level() < LEVEL_MAX`).
- **Jumps:** `addLevels` keeps the bar fill. It is used by Rare Candy, walk goals (+1/+1/+2) and, via growth
  minutes, by stage bosses and wild wins (+60 min).
- **Migration:** `gcv` is the curve version. `migrateGrowthCurve` (`pet.cpp:4139`) converts the home pet, every Box
  slot and `boxT`, staged through `gmig` so it survives a power cut.
- **Level-up detection lives in the UI, not in `Pet`.** `fxLevelW` watches the level, `fxCollect` plays the jingle
  at once, and queues the banner for when the screen is visible.

---

## 5. Life cycle: eggs, evolution, endings

```mermaid
stateDiagram-v2
  state "Starter pick" as Starter
  state "Egg (yard, 2 h)" as Egg
  state "Hatched pet" as Pet
  state "In the Box (hibernating)" as Boxed
  state "Empty home (vacant)" as Vacant
  [*] --> Starter: first boot
  Starter --> Egg: choose 1 of 3 (Kanto/Johto/Hoenn), 3 taps
  Egg --> Pet: timer done, hatch()
  Pet --> Pet: evolve (button + user tap)
  Pet --> Boxed: store
  Boxed --> Pet: wake
  Pet --> Farewell: final form and 3 days, user releases it
  Pet --> Release: hold the card's Release button, then YES
  Pet --> Dying: all needs 0, bond faded, 30 more min
  Dying --> Pet: Revive within 60 min
  Dying --> Death: NO, or window expired
  Farewell --> Vacant: endLife, egg + 2 Lures to the Backpack
  Release --> Vacant: endLife
  Death --> Egg: Lv 50 or more, 60 %, egg of its line
  Death --> Vacant: otherwise
  Vacant --> Egg: Hatch button, walk egg
  Vacant --> Pet: wake a Box pet
```

### Eggs

- **`newEgg()`** (`pet.cpp:63`) picks the species (`pickEggSpecies` `:710`) and rolls the shiny, spending the Shiny
  Charm if held. `placeEgg()` then puts it in the yard. With 0 registered species, the starter pick runs instead.
- **Yard egg timer** (`eggtimer.h`): `EGG_HATCH_MIN` 120 real minutes from `eggPlaced`, running with the board off.
  A captured egg (`eggCap`, saved as `"ecap"` for slot 0 and `HRF_EGG_CAP` in `hm1` for slot 1) takes
  `CAPTURE_EGG_MIN` 30 instead (`eggHatchMinFor`, `eggMinutesLeft(..., cap)`): the hatch check, the offline
  replay, the cracks and the yard bubble all go through `Pet::eggMinutesLeftOf`, which passes the flag. The flag is
  cleared on hatch and when the home is vacated (an egg held in the incubator keeps it).
  Each shake (`Pet::shaken` `pet.cpp:1860`) takes 5 min off, at most once per 30 s and 60 min in total, and never
  more than half the egg's own timer (`eggShakeCapFor`: a capture egg saves at most 15 min, so it hatches no sooner
  than 15 min; the yard bubble's "shake it" hint uses the same cap). Crack stages come from `eggCracksFor(left, cap)` (a capture egg: one at 15 min left, two
  at 7).
- **Rarity** (`pickEggSpecies`):
  - After a death, only Common.
  - Otherwise rare = (27, or 45 after a farewell) + `careBonus()`.
  - Legendary = 0 until 25 species are registered, then (3, or 10 after a farewell) + `careBonus()/3`.
  - Inside a tier it prefers lines with unregistered members.
  - Tiers are `R_EVO/R_COMUN/R_RARO/R_LEGENDARIO/R_ENCUENTRO` (`dex.h:38`). `R_ENCUENTRO` species (Omanyte, Kabuto,
    Aerodactyl, Dratini, Mew and, from v4.0, the gen 2/3 legendaries 243–245, 249–251, 377–386) never come from eggs.
  - **Gen 2/3 (v4.0):** the draw walks the whole dex (1–`DEX_COUNT`, 386) into a `static int16_t cand[DEX_COUNT]`,
    so no tier is cut short (there are 135 Commons). The gen 2/3 starters (152, 155, 158, 252, 255, 258) are Common,
    like Bulbasaur, Charmander and Squirtle (`RARE -=` in `tools/dex_data.py`).
- **Shiny** (`shinyOdds` `pet.cpp:444`): 1 in (48 − careBonus), 1 in 24 after a farewell, never better than 1 in 8.
  The charm divides the odds by 3.
- **Colour (v2.4, `eggcolor.h`):** an egg is painted with the type colours of the species it holds.
  `drawEggAt(cx, cy, s, cracks, dex)` (`TamaPoke.ino:6470`) walks `SPR_EGG` and asks `eggCellColor()` for each
  body cell (`y` body, `Y` shade, `g` spots; the outline keeps `spriteColor`). One type: all its colour. Two
  types: `type1` upper-left, `type2` lower-right, mixed over `EGG_BLEND_HALF` cells either side of the diagonal
  `col + row == EGG_DIAG_MID`. Spots are the colour under them mixed 50 % with white. `dex 0` = the classic
  cream egg. Callers pass `pet.eggSpecies()` (yard, saver, Box "now"), `pet.speciesId` (hatch fx, already
  hatched), `pet.deathEggSpecies()` and the capture's base form. Grey ghosts and the Backpack icon stay
  classic: a Backpack egg has no species until it comes home (captured ones aside).
- **`hatch()`** (`pet.cpp:711`): genes 90–110 per stat, training, bond and `counted` reset, a new `uid`, the Pokédex
  registration, then save.
- **Where eggs come from:**
  - walking, one every 8 000–15 000 steps (§11);
  - a farewell;
  - a gift egg when there is no egg anywhere and the Box is empty;
  - a death egg;
  - stage loot (3 %);
  - a wild capture, hatching the base form at Lv 1. `captureBlock` refuses the Poké Ball for room (`CAP_NO_ROOM`) only
    when the Backpack holds `EGG_MAX` eggs (v4.17; before, also at 4 capture eggs or 9 known eggs).

### Known eggs and the egg picker (v4.14)

- **Known-egg list** (`docs/EGGS_V2.md` §4). The Backpack's eggs are still a count, `items[IT_EGG]`. Some of them
  are *known*: `kegN/kegDex/kegShiny/kegOrigin` (`pet.h`), in arrival order, up to `KEGG_MAX` 30 (v4.17; a
  save-format size in `pet.h`, not `tuning.h`, with `static_assert(KEGG_MAX >= EGG_MAX)`), so the list covers the
  whole Backpack: capture and heir eggs can each fill it, and no known egg turns into a mystery one while there is
  room. The only limit is `EGG_MAX` Backpack eggs (`captureBlock`, `addKnownEgg`). Origins `EGO_CAP` (a wild capture) and
  `EGO_HEIR` (the egg a pet left when it died). The rest, `mysteryEggs() = items[IT_EGG] - kegN`, have no species
  yet: it is drawn when they come home. Invariant (`kegFit`): `kegN <= items[IT_EGG]` (the last ones go); v4.17
  dropped the old `CAP_EGG_MAX` cap on capture entries. Accessors: `knownEggs()`,
  `knownEggSpecies/Shiny/Origin(i)`, `captureEggs()` / `captureEggSpecies(i)` (the i-th `EGO_CAP` entry).
  `kegPush(dex, sh, origin, front)` adds one (`captureWild` at the back; an incubator egg returning in `endLife`
  at the front). Saved as `cegg4` (v4.17), with `cegg3` and `cegg2` kept as mirrors for older firmware (§13).
- **Which egg comes out.** `bagEggOut(saveNow, pick)` / `hatchFromBag(pick)` / `eggToHome(save, pick)`: `pick` is
  an index into the known list, `EGG_PICK_MYSTERY` (draw a fresh egg with `newEgg()`, Shiny Charm as usual) or
  `EGG_PICK_FIRST` (the default: the first known egg, else a mystery one; `freeHome` used it until v4.15). A known egg calls
  `newEgg(save, dex, shiny, origin)`: its stored shiny roll, no charm, `eggCap`/`eggHeir` from the origin, so a
  capture egg keeps the 30-minute timer and an heir egg the normal 2 h. A pick that does not exist returns false
  and changes nothing.
- **Deleting a Backpack egg (v4.45).** Only in the view-only picker (`EGGPK_VIEW`): the red pill at the top, in
  place of the title (v4.46; `eggDelHit`, `eggpick.h`; the page line reads "Your eggs (n/N)") held `RELEASE_HOLD_MS`
  (`eggDelHoldFire`, same hold as the card's Release), then SI / NO (10 s). `Pet::deleteBagEgg(pick)` removes a
  known egg (by list index) or a mystery one; nothing is given back and the Pokédex and Shiny Charm are untouched.
  It writes the known list before `bpack`, so a cut leaves an extra mystery egg; if the list cannot be written,
  nothing is deleted. `canDeleteBagEgg` refuses the last egg when both homes are vacant and the Box is empty (a wrapped
  egg does not count: with no pet nothing can open it). The picker stays open and closes when the Backpack has no eggs. Serial `EGGDEL <i|M>`. Yard and
  Box eggs cannot be deleted. Tests: `test/test_eggs2.cpp`.
- **Heir flag.** `PetLife::eggHeir` is set by `newEgg` when `heir > 0` (the death egg) or by a known heir egg,
  cleared on hatch and when the home is vacated (an incubator egg keeps it, like `eggCap`). Saved as `"eheir"`
  (slot 0, next to `"ecap"`) and `HRF_EGG_HEIR` (`1 << 5`) in `hm1` flags (slot 1, same `HOME_REC_VER`: older
  firmware ignores the bit). `endLife` pushes an incubator egg with `eggCap` or `eggHeir` back to the list with its
  species, shiny and origin (before v4.14 an heir egg lost its species there). `boxBoot` rebuilds held eggs with
  `newEgg()`, whose held branch keeps every egg field, the flag included.
- **The picker** (`TamaPoke.ino`, `openEggPick` / `renderEggPick` / `eggPickTap`, pages in `eggpick.h`): one
  page per known egg (`drawEggAt` at scale 4 in its type colours, "Pikachu egg" `S_EGG_OF_FMT`, the origin
  `S_EGG_ORIG_CAP/HEIR`, the yard time from `eggHatchMinFor`), then one "Mystery egg xN" page (the cream egg with a
  "?"). Chevrons, swipe, `n/N` at `PICK_PAGER_Y` and the **Hatch** pill (`S_EGG_HATCH`) at `PICK_PILL_Y`, like
  the map picker. With one page only (a single choice) it acts at once. Entry points: the vacant home's "Hatch an
  egg (N)" (`EGGPK_HATCH`) and, v4.16, an empty Box slot's "Add an egg" (`openEggPickBox`, `EGGPK_BOX`, always shown
  even with one page, so an egg never enters the Box without its tap on the **To Box**
  pill, `eggPickToBox` → `boxPutEgg`; the Box closes while it is open and comes back with `closeEggPick`). From the
  Backpack (v4.16/v4.18) a tap on the egg cell always opens it view-only (`openEggView`, `EGGPK_VIEW`, no "Use?" confirm
  and no instant hatch with one page): `eggPickPills` (`eggpick.h`) shows **Hatch** whenever a home is vacant OR both
  homes are occupied and the Box has an empty slot (`eggViewCanHatch` → `canHatchFromBagTo`: if vacant, puts it straight
  into `vacantSlot()`; if full, `eggPickEvict` asks `S_BOX_WHICH_STORE` to store a home pet/egg to the first empty Box
  slot and place the egg there via `hatchFromBagTo`) and **To Box** whenever the Box has an empty slot (`eggViewCanBox`,
  the first empty slot; then back to the Backpack); with neither (8/8 full), the dim line `S_EGG_NO_ROOM`. Back returns
  to the Backpack.
  It closes if the slot stops being vacant or the eggs run out. The Backpack icon stays the classic egg and its
  count `eggsOwned()`.

### Evolution

- **`canEvolveNow()`** (`pet.cpp:742`) needs all of: hatched, awake, not busy, an evolution on this board
  (`!dexBoardFinal`, `artset.h`: on the 2.16 that is `evolvesTo != 0`; on the 1.75C Golbat, Onix, Chansey, Seadra,
  Scyther and Porygon have none, and they also count as final for the farewell and the medals),
  `level() >= evolveLevel + careMistakes`, and **every need ≥ 40 right now**.
- It never fires by itself. `wantEvolveButton()` shows the red button, and the user taps then confirms
  (`choiceKind == 1`). "Keep form" sets `evoDeclinedLv`, so it is offered again at the next level.
- **`evolve(target = 0)`** (`pet.cpp`):
  - Options come from `dexBoardEvoOptions` (`artset.h`): `dexEvoOptions` minus the species not on this board (on the
    1.75C Eevee keeps Vaporeon/Jolteon/Flareon, Gloom, Poliwhirl and Slowpoke become linear). The same list feeds
    the picker (`openEvoPick`), `evolve()`, `evolveForLevel` (wild and stage foes) and `lineHasUnregistered`.
  - **Branching evolutions (`EVO_BRANCH_TBL` / `dexEvoOptions` in `dex.h`, `evopick.h`):** Gloom (Vileplume/Bellossom), Poliwhirl (Poliwrath/Politoed), Slowpoke (Slowbro/Slowking), Eevee (Vaporeon/Jolteon/Flareon/Espeon/Umbreon), Tyrogue (Hitmonlee/Hitmonchan/Hitmontop), Wurmple (Silcoon/Cascoon), and Clamperl (Huntail/Gorebyss). All alternate evolutions are `R_EVO` with `base` pointing to their base species. Tapping Evolve on a branching pet opens the carousel picker (`evoPickOpen`, `openEvoPick` / `renderEvoPick` / `evoPickTap`), starting on the first unregistered branch, showing the live sprite (shiny if the pet is shiny), name, type badges, a `"NEW"` badge on unregistered forms, **Evolve**, and **Keep form** (`declineEvolve`). Calling `evolve(0)` (tests/fallback) still prefers an unregistered branch.
  - **Nincada → Ninjask (`DEX_NINCADA`, `DEX_SHEDINJA`, `SHEDINJA_EGG_LV = 20`):** always evolves linearly into Ninjask and, if the Backpack has room (`items[IT_EGG] < EGG_MAX`), adds a known `EGO_SHEDINJA` Shedinja egg (30-minute timer like capture eggs, inherits Nincada's shiny state, hatches at Lv 20).
  - The favourite berry comes from the base form (v3.2), so it never changes on evolution and `berryKnown` is kept.

### Endings

All endings go through `endLife(cer)` (`pet.cpp:332`), for the slot that ends (the other pet is not touched). It
moves that slot's waiting incubator egg to the Backpack, adds the gift egg if needed, and leaves the slot
**vacant**. With two slots (v3.0):

- Gifts are unwrapped into the Backpack only when no hatched pet is left at home.
- The gift egg comes only if the other slot is vacant, no egg is owned or wrapped, and the Box is empty
  (`boxHasAny`: a Box egg is an egg you own, v4.16).
- A death heir egg is placed in the same slot.
- When an egg moves to the Backpack, `saveBag()` writes `bpack` and the known-egg list **before** the slot's own save, so a power
  cut leaves at most an extra egg, never a lost one.

A vacant slot is filled with "Hatch an egg (N)" (`hatchFromBag` `pet.cpp:394`, through the egg picker since v4.14)
or a Box wake (a pet, or a Box egg, v4.16). **Storing a pet no longer pulls a Backpack egg home (v4.16, user
decision 2026-12-06):** `freeHome` brings back only an egg waiting in that slot's incubator, otherwise the slot goes
vacant and its button picks the next egg. An heir or capture egg waiting in the incubator goes back to the Backpack's known list with its
species (v4.14).
`eggsOwned()` counts the Backpack plus both slots' incubator eggs.

| Ending | Trigger | Code |
|---|---|---|
| Farewell (good) | Final form and `ageMinutes >= FAREWELL_AGE_MIN` (3 days); asleep too. No button since v3.27: `release()` runs `startFarewell()` instead of a plain release. `endLife` gives the egg and `FAREWELL_LURES` (2) Lures via `giveFound` (capped, saved before `vacate`) | `canFarewellNow` `:626`, `startFarewell` `:631` |
| Release (neutral) | Hold the red button on the card's last page 2 s (`RELEASE_HOLD_MS`), then YES | `release` `:701` |
| Death by neglect (bad) | All needs 0 (awake, board on): bond fades over ~30 min, then 30 more min | `startDying` `:644` rolls `deathEgg` (Lv ≥ 50, 60 %) |
| Revive | Dialog with a 60-minute real-time window (`REVIVE_LIMIT_MIN`); YES spends a Revive, needs → 50, bond stays 0, counts a slip-up | `revive` `:661`; `letGo` `:678` |

A death sets `lastEnd = CER_DEATH`, which curses the next random egg to Common. A farewell blesses it.
`CER_RUNAWAY` is dead code, kept only because old saves may hold it.

---

## 6. The Box

Since v4.20 the Box has **progression from 4 up to 30 slots** (v4.42; 12 from v4.20) (`BOX_START_SLOTS = 4`, `BOX_SLOTS = 30`, `BOX_PER_PAGE = 6` in `box.h`), displayed in **pages of 6** (3×2 grid, with `<` / `>` chevrons, horizontal swipe, and a `"1/5"` pager pill when more than 6 slots are owned; since v4.42 the Box reopens on the last page viewed until a restart). Swipes follow the Pokédex rule (v4.27, `boxSwipePage` `box.h:48`): left goes to the next page, right to the previous one, and right from page 0 goes home (with one page, right goes home and left does nothing). v4.26 had it mirrored (right paged forward), which felt backwards; until v4.25 a one-page Box closed on a left swipe. New players start with 4 slots (`boxCap = 4`, NVS `"bcap"`), and unlock 26 extra slots to buy in the Shop's Home page (`BOX_SLOT_PRICE` / `BOX_SLOT_REQ` in `tuning.h`, `boxSlotCheck` in `box.h`, `Pet::buyBoxSlot` in `pet.cpp`):
- Slots 5–6: available from the start, **400** coins each.
- Slot 7: after clearing the 4th normal gym (`badges` bit 3), **600** coins.
- Slot 8: after clearing the 8th normal gym (`badges` bit 7), **800** coins.
- Slots 9–12: after clearing the 2nd, 4th, 6th, and 8th hard mode gyms (`badges2` bits 1, 3, 5, 7), **800** coins each.
- Slots 13–30 (v4.42): **800** coins each, no gym of their own (slots are bought in order, so they come after slot 12).
Pets stay in the slot they were stored in. The travel setup and the team picker list Box pets strongest first (level,
then slot; `boxSortStrongest` in `box.h`, `boxSlotsByLevel` in `TamaPoke.ino`); the home pets stay at the top of the team
list. A full 30-slot Box takes about 120 of the ~504 NVS entries (about 4 per slot), which is why it is not 40.
Downgrading below v4.42 keeps `box12`–`box29` untouched but invisible, and clamps `bcap` to 12: paid empty slots above
the highest occupied one are forgotten. Back up the NVS first and boot v4.42 cleanly (no move cut off) before flashing
older firmware.
Legacy saves without `"bcap"` that already hold pets/eggs in slots ≥ 4 automatically raise `boxCap` on `boxBoot()` so no pet or egg is ever hidden.

Pets in the Box **hibernate**: no ageing, growth, drain or slip-ups. The one exception is that stage
and wild rewards and trips add growth directly to the slot record. Since v4.16 a slot can also hold a frozen **egg**
(see "Eggs in the Box" below): `boxState(k) == BOX_OK` means "occupied", `boxIsPet(k)` / `boxIsEgg(k)` say by what.

- **Record.** `PetRecord` (`box.h:113-129`) is 55 bytes packed, with a version and CRC16. It is valid only if the
  version is known, the CRC matches, `uid != 0` and the species is 1–`DEX_COUNT` (386 since v4.0; the record
  already held an `int16` species, so no migration). v4.16: version 2 (`PET_RECORD_VER_EGG`) is valid only with
  `REC_EGG` (bit 7) and a species 0–`DEX_COUNT`; `recordSeal` picks the version from `REC_EGG`, so pets stay version 1. An invalid slot shows "?" and is never
  loaded or overwritten; only `WIPE` or `BOXCLR` clears it.
- **What is stored.** Only the individual goes into the record. Streak, steps, Backpack, Pokédex and the incubator
  egg stay at home. Flag `REC_CARED` (v3.0) keeps "had its first care today" so a pet woken the same day doesn't get
  that bond twice. `REC_SLEEP` keeps it asleep and `REC_NIGHT` (v3.19, same record version) marks a night sleep
  rather than a nap (`PetLife::record` / `loadRecord`); a record from before v3.19 loads a sleeping pet as a nap.
  The cake effect and cooldowns are not saved.
- **RAM copies.** `pet.boxRec[]` and `boxSt[]` mean the UI never reads flash.
- **NVS keys.** `box0`–`box29` hold the slots (`slotKey` formats 1- and 2-digit indices), and `bcap` (v4.20) stores the
  owned slot count (`4..30`, written after `cn` in `save()`). `boxT` is a transfer copy whose presence means a move was cut off.
  `boxTs` (v3.0) names the home slot of a cut wake (absent = slot 0); bit `BOX_TS_SWAP` (`0x80`, v4.18) marks a swap
  with an occupied home slot (pet or egg). `eggH` is legacy (pre-v4.18 hidden incubator; migrated on boot by
  `boxBootLegacyHeld`). Also `vac` and `uid`. `GrowMig` (`"gmig"`) remains fixed at `GROW_MIG_SLOTS = 6` for pre-v1.50 saves.
- **Gates.** Every move names a home slot: `store(k, s)`, `wake(k, s)`, `canStore(k, s)`, `canWake(k, s)`; the
  one-argument forms use the focused slot. `canBoxMove()` = not ending, not evolving, not choosing a starter.
  `canStore` also needs an empty Box slot and a hatched pet (v4.16: or a yard egg, `canStoreEgg`). Pets on a trip
  cannot move. `canWake` (v4.18) is symmetric for pets and Box eggs: works on a vacant home slot OR swaps with a home
  pet or yard egg (rejects a 3-tap starter egg when `timedEggs` is on, and rejects stuck egg slots `boxEggStuck`).

**Power-cut-safe writes** (tested by `test/test_box.cpp` with a cut after every write). The rule is: write the full
copy of the moving pet first, delete the surplus last. A home slot commits at one key: `uid` for slot 0 (written
last among its keys), the atomic `hm1` blob for slot 1. At worst a pet exists twice, never zero times.

`save()` order (v3.4): `medalsUpdate()` in RAM → slot-0 keys (incl. `pcd`, `pmc`) → player keys → `uid` → `hm1`
(only if changed) → `pm` (only if changed) → `cn`/`cnD`/`cnT` (only if changed) → `bpack`/`bpk2`/`bpk3` → `ybgO2`/`ybg` →
`upg` (only if changed) → `pal` (only if changed) → `gifts` → `eggH` → `cegg2`/`cegg3`/`cegg4` → `ecap` → `eheir` → `enc` → `trvR` (v4.14: the list moves to just
before `bpack` when a known egg left the Backpack, §13). If the `hm1`, `pm` or coin write fails, `save()` stops there and
keeps `pendingSave`; coins are cached as saved only when all three coin keys were written, so a purchase is never
free.

| Move (home slot s) | Write order |
|---|---|
| Store A (pet or egg) into Box slot k | 1. `box k = A` (or `boxE` + `box k` for `storeEgg`) · 2. slot s goes vacant (`save()`, commit `uid` / `hm1`). A failed `hm1` write rolls RAM back and returns false |
| Wake B (pet or egg) into vacant slot s | 1. `boxTs = s` (slot 1 only) · 2. `boxT = B` · 3. B into s, `save()` · 4. clear Box slot k · 5. delete `boxT` · 6. delete `boxTs` |
| Swap B (pet or egg) with occupied slot s (pet or egg) | 1. `boxTs = s \| BOX_TS_SWAP` · 2. `boxT = B` · 3. `box k = home s` (pet or frozen egg record) · 4. B into s, `save()` · 5. delete `boxT` · 6. delete `boxTs` |

A failed commit keeps `boxT`/`boxTs`, so the next boot finishes or undoes the move.

`boxBoot()` (per slot in `boxBootSlot`) reconciles at boot. It reads `boxTs` (slot + `BOX_TS_SWAP`), finishes or
undoes a cut move in that slot (for swaps: if `B`'s uid is still in the Box, `writeSlot` never happened so undo;
otherwise `B` exists only in `boxT` so finish), makes a Box copy win over a duplicate in either home slot, vacates
slot 1 if it duplicates slot 0, and runs `boxBootLegacyHeld()` to migrate any legacy pre-v4.18 incubator egg
(`eggHeldFlag`) into an empty Box slot (or back to the Backpack if the Box is full).

### Eggs in the Box (v4.16, `docs/EGGS_V2.md` §5)

- **The record.** Same 55-byte `PetRecord`, version 2 + `REC_EGG` (`eggRecordOf`, `recordIsEgg`, `box.h`).
  `speciesId` = its species, or 0 for a Backpack mystery egg (drawn on wake); `REC_SHINY` its roll; `geneAtk` the
  origin (0, `EGO_CAP`, `EGO_HEIR`; `eggRecordOrigin`); `ageMinutes` the minutes left (0 = the whole timer, never
  placed); `trAtk` `eggTaps`; `trDef` the shake minutes already saved (so `eggShakeCapFor` still holds after a wake);
  a fresh `uid` from `newUid()` (which now avoids egg uids too, `boxUidUsed`). Only capture and heir eggs show a name
  (`eggRecordNamed`); a stored yard egg without an origin keeps its tint but reads "Mystery egg". Older firmware sees
  the slot as damaged ("?") and never overwrites it.
- **Frozen.** Nothing ticks a Box egg. A yard egg stored with `eggRecordOfHome` keeps `eggMinutesLeftOf` (at least 1);
  `eggFromRecord` puts it back with `eggPlaced = eggPlacedFor(now, total - left - saved)`, so the time left is the
  same (no clock: placed fresh, as `placeEgg`). A species-0 record draws with `pickEggSpecies` and the Shiny Charm,
  like a Backpack mystery egg; any other keeps species and shiny, so store/wake never re-rolls.
- **Pets-only code** uses `boxIsPet`: `slotOf` (so `teamSlotOf`, stage and wild rewards), `boxHasPets` (`encCanRoll`,
  `stagesCanOpen`), `canTravel`/`travelComplete`/the trip on boot, `lureBlock`, `medalsMigrate`, the growth-curve
  migration, and in `TamaPoke.ino` the team candidates, the stage's default team, `trvOkMask`, `trvBackSlot`, the
  travel window and the serial `MEDALS` box lines. `boxHasAny` (any `BOX_OK`) is the gift-egg rule
  (`releaseGivesEgg`, `endLife`). The vacant home's "Swipe right: the Box" hint counts eggs too (a Box egg wakes there).

| Egg move | Write order | `boxBoot` repair when cut |
|---|---|---|
| Store the yard egg of home s into Box k (`storeEgg`) | 1. `boxE` = `[s, k, uid]` · 2. `box k` = egg record · 3. slot s vacant, `save()` (`vac` / `hm1`) · 4. delete `boxE` | `boxBootEgg`: Box k holds the uid and home s is still an egg → clear Box k (the home egg is rebuilt from the record only if a cut slot-0 save already zeroed its `yegg`, with the saved `seen` time); home s vacant → keep. Delete `boxE` |
| Backpack egg (pick) into Box k (`boxPutEgg`) | 1. `boxE` = `[0xFE, k, uid, eggs before, known before, pick]` · 2. `box k` · 3. a known egg: `cegg2`/`cegg3`/`cegg4` first, then `bpack`/`bpk2`/`bpk3` (`putPack`) · 4. delete `boxE` | Backpack count unchanged → clear Box k, and if the list already lost the known egg, put it back at its index; count dropped → keep. Delete `boxE` |
| Wake / swap Box egg k into slot s (`wakeEgg`) | Vacant: 1. `boxTs` (slot 1) · 2. `boxT` = record · 3. `eggFromRecord`, `save()` · 4. clear Box k (if NVS refuses, `boxEggStuck` blocks `canWake(k)` for the session and `boxT` stays) · 5. delete `boxT`/`boxTs`. Occupied (v4.18 swap with pet or egg): 1. `boxTs = s \| BOX_TS_SWAP` · 2. `boxT` = record · 3. `box k` = home pet or frozen egg record · 4. `eggFromRecord`, `save()` · 5. delete `boxT`/`boxTs` | `boxBootSlot`: vacant wake as before; swap (`BOX_TS_SWAP`): if `boxUidUsed(t.uid)` then `writeSlot` never happened (undo, leave Box k intact), else finish `eggFromRecord(t)` + `save()` in home s |

`boxBootEgg` keeps `boxE` until the undo's `clearSlot` succeeds. `BOXE_LEN` 9 and `BOXE_BAG` `0xFE` are save-format
sizes (`box.h`). Tests: `test/test_boxeggs.cpp` (a cut after every
write for all three moves, record round-trip, time resumes, no re-roll, pets-only loops, gift egg).

**UI.** `boxTap` → `boxStartMove` (`BOXMV_STORE/WAKE/SWAP`). Storing with two storable homes asks which one goes in;
waking a pet or egg goes to the first vacant slot (`boxWakeTarget`), and if both homes are occupied (pets or eggs) asks
which one to swap with (`homeLabel` shows species for known eggs and remaining time `"Egg (45m)"` for mystery eggs).
The light animation plays for 600 ms, then `boxTick` calls `pet.store()` or `pet.wake()` while the last frame is on
screen. v4.16/v4.18: an egg slot is drawn by `drawBoxSlot` with `drawEggAt` (tinted, or cream with "?"), the name only
for capture and heir eggs (else "EGG") and the time left (`boxEggLeft`). Tapping it opens its card (`drawBoxEggAsk`:
name via `boxEggName`, time left, a **Wake** pill to the first vacant home, or direct **Swap with** `[Home 0] [Home 1]`
buttons when both homes are occupied). An empty slot with eggs in the Backpack: with nobody to store it opens the picker
in Box mode (`openEggPickBox`); with someone to store, a card with one button per storable home and **Add an egg**
(`boxAskAdd`, `drawBoxAddAsk`, `boxAddHit`). The store dialog asks `S_STORE_EGG_Q` ("Store the egg?") for a yard egg,
and its note says the home goes empty: `S_NO_EGG_NOTE` with no eggs at all, `S_HOME_EMPTY_NOTE` otherwise.

---

## 7. The yard (home screen)

Since v2.0 the home is a top-down 466×466 yard. `renderYardHome` (`TamaPoke.ino:13743`) does update and draw in one
call, every frame:

`yardSyncPets` (`:7874`) → `yardTick` (`:7960`) → `yardSyncThings` (`:8244`) → draw things, pets, Box appear,
bubble, food fx → `yardDrawHud` (`:8589`)

- **Walkers.** `YardWorld` (`yard.h`) holds `p[0]` and `p[1]`, home slots 0 and 1 (since v3.0 Box pets no longer
  walk), and `p[2]`, a returned traveller standing still with a suitcase and a "!". Sprites: `homeMon[2]`
  (`pmd` = the focused one), both loaded by `ensureMon`.
- **Yard egg size.** The yard egg is drawn at `YARD_EGG_S` 2 (`TamaPoke.ino`, about 34×46 px; it was 3 before),
  with `YARD_EGG_MID` (feet to sprite centre), the shadow `YARD_EGG_SHADOW_W` and the tap radius `YARD_EGG_HIT_R` 32
  (`yardEggAt`) following it; the bubble, the rare-egg star and the yard hatch fx use the same scale. Other screens
  draw eggs at their own scale.
- **Per slot.** Each slot has its own yard egg, poops (a tap cleans the owner's through `onSlot`), bubble (the two
  take turns when the pets are close), fx overlays and level-up banners. Food is tied to the pet's uid and dropped
  if it changes. Tapping a pet focuses it (`uiFocus`) and opens its menu (v3.3); releasing is on the card's last page
  (a long press on a pet does nothing since the Release page). The dock is enabled if either pet can use it; games and Backpack items ask which pet when both can.
- **Movement.** `yardStep` (`yard.h:627`) decides between idle, walk and gesture. Targets are random free cells
  reached by a BFS path over the walk mask, at 30 px/s, keeping 64 px between pets. Tilting the board makes the
  pet walk or slide downhill.
- **Walk mask.** The map's 15×15 grid of cells (38.4 px since v3.5; `yardWalk`, `:8833`) keeps only the largest
  connected region. On load, `yardMaskFrame` (`yard.h`) re-blocks cells outside the circle or under the clock/dock
  with the current map scale, so `.bin` masks made for another scale stay safe. Cells 0 and 14 are off-canvas.
  `yardWalkObj()` (`:12320`, v3.20) adds the owned furniture cells; `yardWalkNow()` (`:12396`) starts from it and also
  blocks the egg and the wild-encounter cells. The pet spawn uses `yardWalkObj()`; `yardSyncThings` uses
  `yardWalkThings()` (`yardBlockAboveObjects`: also the cell above the gym and toy, above both beds and beside the
  bed pair, since the 64 px sprites cover them; falls back to `yardWalkObj()` under `YARD_THINGS_MIN_FREE` free
  cells), so poops, gifts, the egg and the encounter never land on or half behind furniture. `yardDrawPets` draws
  eggs, food and furniture in y order among themselves and with the pets.
- **Home furniture (v3.20, `docs/HOME_AND_PALS.md` FR-HOME.5).** Beds, gym and toy (`pet.upgTier(UPG_*)`, 0-3) are
  drawn at fixed spots per map from `yard_spots.h`: `YARD_SPOTS[map]` (index 0 = the plain fallback floor) gives in
  cells the bed pair (left = slot 0, right = slot 1), the gym and the toy. `yardBlockObjects` blocks the owned ones;
  `yardObjFoot` gives the feet point (each bed is pushed `YARD_BED_DX` 14 px outward, so two sleepers are 66 px
  apart). `test/test_yard_spots.cpp` checks every map (the real `.bin` files from `tools/yard/out` or
  `TAMAPOKE_YARD_OUT`, skipped when missing, plus the fallback) with every combination of furniture: one walkable
  region, at least 30 free cells, a free neighbour for each object. `python3 tools/pack_yard.py --spots` draws the
  spots over the built `.bin` files (`NN-name_spots.png`); the packer's `_debug.png` shows them too.
  - Drawing: `yardDrawFurniture` (`:13159`) draws the owned tier's sprite (`SPR_BED1..3`, `SPR_GYM1..3`,
    `SPR_TOY1..3`, 32×32 at scale 2, feet at the cell centre) tinted by the hour like the map
    (`drawMapYardTint` + `yardTint565`), y-sorted with the pets through `YARD_OBJS` (a bed sorts 1 px above its
    feet, so its sleeper draws on top). The ball bounces while someone plays with it.
  - **Sleep in bed** (`yard.h`, `YardWorld.bed[]`, tasks `YT_*`): with a bed, a pet that falls asleep with the yard
    on screen walks to it (`yardSleepStep`, `yard.h:493`) when the path takes at most `BED_WALK_MAX_MS`, else it
    appears in it at once; a pet already asleep when the yard opens (`bedSnap`: first frame or back from another
    screen) is drawn in its bed. It lies there (`PMD_SLEEP`) glued to the bed point. On waking it walks out to the
    nearest free cell (`yardLeaveBed` `:545`; with an emote or a tilt it appears there). `yardAdvance` lets two pets
    in bed tasks pass closer than `YARD_MIN_DIST`. Without a bed nothing changes, and the logic sleep is never
    delayed (all of it is cosmetic).
  - **Visits.** `fxCollect` drains `pet.takeHomeEvt` every loop into `yardHomeEvt` (`:12483`). Only with the yard on
    screen (`yardOnScreen`) and the pet free (`yardPetFree`: no menu, food, emote, sad pose, sleep or other visit):
    `HE_GYM` walks to the gym (`yardVisit` `yard.h:593`, the free side cell nearest the object) and loops a workout
    gesture (Attack, else Hop/Pose/Nod) for `HOME_WORKOUT_MS` with a sweat drop; the "ATK +1" popup comes from
    `fxTrainW` as before (`fxPoseSlot` doesn't cut the visit). `HE_TOY` shows a JOY "+N" (`FXO_STAT`) and plays at
    the toy (Hop, else Pose/Nod/Breath) for `HOME_TOY_PLAY_MS`. `HE_MORNING` shows a JOY "+N", and the pet stretches
    (Pose, else Breath/Nod, at least `HOME_MORNING_MIN_MS`) with a sun once it is out of bed (`yardAfterBed`). If the
    other pet is using the same object, the visit waits up to `HOME_VISIT_WAIT_MS` (`yardVisitTick`); anything else
    drops it. Serial (UI side, for testing): `HEVT <kind> <slot> <a>` feeds an event; `UPG <line> <tier>` sets a tier.
  - **By tap (§4 "Furniture by tap").** `yardTap` checks `yardFurnAt` (`:12723`; the owned gym or toy, box =
    the 64×64 sprite + `YARD_FURN_HIT_PAD`, `yardFurnHit` in `yard_spots.h`) after the pet hit, so a pet in front
    wins. `furnTap` (`:12601`) cuts a pals scene, then: both pets can (`furnMask`) → the pet picker (`PICK_TOY` /
    `PICK_GYM`, subtitle = the furniture's tier name); one → that one; none → a red toast with the reason of the
    focus pet (else the other). Toy: `furnToyPlay` (`:12624`) applies `Pet::toyTap`, shows the JOY "+N" and starts the
    usual toy visit. Gym: `Pet::gymSessCan` first (cap / tired = red toast), then `PICK_GYMH`, a chooser with one
    card per `GYM_SESSION_HOURS` and its ENE cost (greyed, not selectable, past `BED_HOUR`, with a "Bedtime at
    23:00" note), the gym sprite and "Trains up to N" (`renderGymHours` `:10877`,
    geometry `gymHourCard` in `yard_panels.h`); a card calls `furnGymStart` (`:12643`, green toast "<name> trains
    for N h").
  - **The yard toast** (`furnToast` / `furnToastDraw` `:12538`): two lines (name, then what happened) above the dock
    for `FURN_TOAST_MS`, green or red; drawn after the pet menu and the HUD, so on top of everything.
  - **Training pet:** `yardFurnTick` (`:12691`, from `yardTick`) walks a pet with a running session to the gym and
    loops the workout gesture (with both training, the second aims `GYM_SIDE_DX` to the other side of the gym and
    faces it; `yardStartGymLoop`, `GYM_SESSION_LOOP_MS` at a time, restarted while the session
    runs and the pet is free: no menu open, food, hold, sad, bed task, scene or tilt). When the session stops it
    lets go of the gesture. `yardPetFree` is false for it (no autonomous visits) and `palsCtxNow` marks it busy (no
    scenes). Once a session ended with points and the yard is on screen with no toast up, it shows "<name>
    trained!" / "+N ATK +N DEF +N SPD". Tapping the pet still opens its menu: the first row becomes `PM_GYMSTOP`
    ("Stop" over the minutes left, gym sprite; `pmGymStopRow` `:11269`) in place of Sleep; it stops the session and
    closes the menu.
- **Pals scenes (v3.22, `docs/HOME_AND_PALS.md` FR-PALS.1-7).** `pals.h` is a pure scene director for the two home
  pets (host tests `test/test_pals.cpp`). `yardTick` (`:12893`) builds a `PalsCtx` from Pet (`palsCtxNow` `:12765`:
  hatched/egg, asleep, day nap vs night, busy = evolving/hatch/ceremony/dying, this frame's hold, sad pose, food phase,
  JOY, level, evolution stage via `palsStageOf`, gestures the sprite has, beds, toy foot, hour, and the blockers: a
  modal/banner/found/traveller notice/dark screen, the open pet menu, the tilt) and calls `palsStep` (`pals.h:1146`)
  right before `yardStep`; scenes only play with the yard on screen, and `bedSnap` (yard just reopened) drops any
  scene. **Off-screen buffer (FR-PALS.1):** with the screen off, dimmed or under the saver (`PalsCtx.unseen` =
  `!fxScreenAwake()`), `palsOffTick` (`TamaPoke.ino:12871`, called in `loop()` right after `fxCollect`, at most once per `PAL_OFF_TICK_MS` 1 s
  with the whole elapsed time as dt) runs `palsOffStep` (`pals.h:1092`): it advances
  `watch` in real time (and `palsStep` then doesn't, so dimmed-but-drawn frames aren't counted twice) and, when the
  play slot or the squabble clock is due and both pets are eligible from `PalsCtx` alone (`palsQueueOk` strict:
  awake, not busy/held/eating, plus each scene's own rule; the walkers don't move off screen, so "pet" is
  `hatched()`), pushes the scene id into `PalsState.q` (`PAL_BUFFER_MAX` 3, full drops the oldest) instead of
  starting it, and reschedules the clock as a start would; nothing eligible retries after `PAL_RETRY_S`. Only the
  slot scenes queue (`palsQueueable`: play, cheer, egg-sit, sit, bump, tug); sleep-together, food scenes and the
  greeting don't. Back on the yard, `bedSnap` sets `restAt = qAt = watch`, and from the next frame `palsStep` pops one
  at a time when `qAt` is reached and nothing blocks: a scene no longer valid (`palsQueueOk` non-strict: a pet gone,
  an egg, asleep, not sad any more, the hour...) is dropped; otherwise it goes through `palsStart` (all blockers); a
  refusal retries after `PAL_RETRY_S` and is dropped after `PAL_BUFFER_TRIES` 3. An entry older than
  `PAL_BUFFER_MAX_AGE_S` (3 h of `watch`, stamped in `PalsState.qT`) is dropped (`palsQueueExpire`, in both steps).
  `PAL_BUFFER_GAP_S` must be ≥ `PAL_REST_S` (static_assert in `tuning.h`): the pop sits behind the `restAt` gate. `palsEnd` sets `qAt = watch +
  PAL_BUFFER_GAP_S` (30 s), so queued scenes come at least 30 s apart. While the queue is non-empty the play slot and
  the squabble clock don't add a fresh scene. Perks are paid at the scene's end as usual, once per scene played. A scene takes its walkers with the task `YT_SCENE` (`yard.h:44`):
  `yardDecide` skips them, `yardAdvance` lets them come within their `sceneDist` (`PAL_NEAR_PX` 30) of the other
  home pet (never the traveller `p[2]`) instead of `YARD_MIN_DIST` 64, `scenePct` sets their speed, and a game gesture (`yardGesture`) clears the task, which aborts
  the scene. `yardPetFree` needs `YT_NONE`, so scenes block gym/toy visits, and a scene never starts during a visit
  or a bed task. Every end, abort or cancel releases both walkers (`palsRelease`: `YT_NONE`, idle `PAL_RELEASE_MS`).
  `palsStart` checks everything that can fail (where to stand, `palsBesideCheck`; the toy's two sides,
  `palsToyCells`) before taking any walker, so a refused start leaves both pets as they were. "Beside" cells
  (`palsBesideCell`) are never right of `avoidX` (the open menu column). The small feel timings and distances of each
  scene (`PAL_HOLD_MS`, `PAL_FOLLOW_MS`, `PAL_CHASE_FOLLOW_PX`, `PAL_TOY_REACH_PX`...) are in `tuning.h`'s PAL block.
  - Timers count yard-on-screen ms plus screen-off time (`PalsState.watch`; the gap while another screen is open
    doesn't count). A play slot comes every `PAL_SCENE_GAP_MIN_S`-`MAX_S`
    (12-28 min, ~3/h); at it the director tries, in order, cheer-up, a weighted play scene (`PAL_PLAY_W`: chase, hop,
    nuzzle, toy pass with a toy, escort with big & small), egg-sitting, then sitting by a sleeper; if none can start,
    the slot is tried again `PAL_RETRY_S` (60 s) later, not every frame. Squabbles (bump, tug) wait
    `PAL_SQUABBLE_GAP_S`-1.5x (at most 1/h); when neither can start they retry after `PAL_RETRY_S` on their own
    clock (`squabbleTry`), so the berry squabble stays due for the next food. Greeting: both awake, one walking, within `PAL_GREET_DIST` 90,
    `PAL_GREET_COOLDOWN_S` 180 s. After any scene, `PAL_REST_S` 30 s before the next (and the greeting waits its
    cooldown). Event scenes skip the slot: sleep together (the second pet falls asleep without beds) and food scenes.
  - Blockers (`palsBlocked`): modal, tilt, either pet busy, a pet menu open (except the food owner's menu during a
    food scene, since food is chosen there), food in flight (except food scenes). Abort (`palsKeepGoing`) also when a
    walker is taken by something else, stops being free, or the other pet's condition goes (woke, egg hatched...).
    A tap on a pet cancels the scene (`palsCancel` in `yardTap`) before its menu opens.
  - Scenes (`PS_*`, durations in `tuning.h`): greet (both stop, face, heart/note/"!", `PAL_GREET_MS`); chase (two
    legs at `PAL_CHASE_PCT`, roles swap, `PAL_CHASE_MS`); hop (both loop Hop together, `PAL_HOP_MS`); nuzzle (walk up,
    bump, hearts, `PAL_NUZZLE_MS`); toy pass (both to the toy's sides, kicks in turns, the ball bounces,
    `PAL_TOY_MS`); escort (big & small: the small leads at `PAL_ESCORT_PCT`, the big follows, `PAL_ESCORT_MS`); cheer
    (a pet with JOY < `PAL_CHEER_BELOW`, the other ≥ `PAL_CHEER_FROM`: the happy one walks over and nuzzles, hearts and
    type sparkles, `PAL_CHEER_MS`; a sad-pose pet is not moved); egg-sit (sits `PAL_SIDE_PX` from the other slot's
    egg, `PAL_EGGSIT_MS`); sit (from `EVENING_HOUR`, by a sleeper, `PAL_SIT_MS`); sleep together (no beds: the
    second sleeper walks beside the first, `PalsOut.holdFree` lets it walk while asleep; cosmetic); wait (big & small:
    food for the small one, the big walks over and waits). Menu food starts `YF_QUEUED` (target = the owner's feet)
    and is put down later (`YF_EAT`, in front of the owner): until it is eaten, wait and berry re-aim at the real
    food spot (`st.tx/ty` from `foodX/Y`). Squabbles: berry (food for A when the squabble slot is due
    and not big & small: B trots over with "!", pouts if in time, "..." when it's eaten, make-up hearts within
    `PAL_MAKEUP_S`; the food goes through `yardFoodEaten` untouched); bump (day nap only, `WAKE_HOUR`-`EVENING_HOUR`:
    a bump, a grumpy cloud for `PAL_BUMP_MS` while it keeps sleeping, "...", hearts; no Pet field changes); tug (toy:
    `PAL_TUG_MS` tug with pouts, make-up hearts, then a `PAL_TURN_MS` turn each). Big & small (`palsBigOf`): a higher
    evolution stage, or `PAL_BIG_LEVEL_GAP` levels more.
  - Perks: the director never touches Pet. A finished play scene sets `PalsOut.play[]` for both, a finished cheer-up
    `PalsOut.cheer` for the sad one; `palsApply` (`:12815`) calls `pet.palPlayPerk` / `palCheerPerk` (daily caps in
    Pet), shows a JOY "+N" (`FXO_STAT`) only if it gave something, and `pet.palSceneSeen()` once per finished play
    scene or cheer-up (Playmates medal). Greetings, care-without-perk scenes and squabbles pay nothing.
  - Drawing: emotes (`PalsState.emo[]`, `PalEmote` from `pal_fx.h`) are yard-local, never `PetLife::emote`.
    `yardDrawPalEmotes` (`:13066`, after the bubbles) draws each beside the head, on the side away from the other pet,
    through `yardDrawPalEmote` (`:6549`): the `pal_fx.h` sprites (`palEmoteSprite`, 16x16 icons at scale 2, the heart
    at 1) rising with `palFloat` (notes wobble); `PE_SPARKLE` is a `palBurst` of the pet's type particle
    (`palParticleOf(type1)`: flame, drop, leaf, bolt or star) tinted with `palTypeTint` (the type's egg colour). With beds and both asleep in them, every `PAL_ROLL_EVERY_S` one rolls `PAL_ROLL_PX` toward the other
    with a heart (`palsRollDx`); two sleepers together (`palsZzzTogether`) share one "Zzz" bubble.
- **Pet menu (v3.3).** Tapping a hatched pet opens a column on the right (`openPetMenu`): Sleep/Wake, Food, Care
  (heart), Status (card), plus Evolve when ready (no Farewell row since v3.27). The pet steps out from under the column and holds
  still (`yardMenuHold` `yard.h:964`, retried from geometry; it wins over the sad pose); `avoidX` keeps walks and
  tilt out of the column. Tapping the other pet switches the menu, anything else closes it; it closes after 30 s.
  Above the column (v3.8, `pmName`): the name, then (v3.9) a box the colour of the rows with the 3 needs, each a
  size-2 label (v3.10) and a 64 px bar (FOOD, JOY, ENE; the card's colours via `needBarColor`). Placed by
  `petMenuNameY` / `petMenuNeedsY` / `petMenuBoxX` / `petMenuNameRight` (`yard_panels.h`, `PM_NEED_*`),
  right-aligned and pulled in where the circle narrows. The head must stay under the HUD (`PM_HUD_BOTTOM` 58; v4.10: the wallet is gone, the battery remains):
  up to 4 rows the name is above the box and the column starts no higher than `PM_TOP_NAMED` (140); with 5 rows
  (Evolve, `PM_MAX` 5; `PM_FAREWELL` stays in the enum, unused) the name goes left of the box (`petMenuNameBeside`) and the column starts at
  `PM_TOP` (122) with a 3 px gap. The food list (`FOOD_PER_PAGE` 3 since v3.10) never passes 4 rows.
- **Food (v3.3, updated in `fix/immediate-feeding`).** The Food list (plain berry + owned foods, 3 per page since v3.10)
  applies `pet.feedFood(f)` **immediately** in `petFoodPick` (spends the item, updates the menu bars and `fxNeeds`, plays
  `SFX_EAT`, pops the heart) with a `FEED_COOLDOWN_MS` (500 ms, `tuning.h`, checked by `yardFeedReady` in `yard.h`)
  cooldown per slot (`yardLastFeedAt[slot]`). `yardFeedFront(slot, kind)` places/refreshes the food straight into
  `YF_EAT` in front of the pet (`yardFoodFront` `yard.h:894`, else the other side, else at its feet) purely as a
  cosmetic 900 ms bite visual — it never waits in `YF_QUEUED` for `yardUnderMenu` and is never frozen by `MOOD_EATING`.
  One cosmetic food per slot (`yardFood[slot]`, tagged with the pet's uid), cancelled if the pet sleeps, leaves or
  changes.
- **Poops, gifts, egg.** Counts are saved in NVS; positions are RAM-only and re-scattered at boot. Up to 3 gift boxes
  are shown out of 8 held.
  - A poop tap calls `pet.cleanPoop`.
  - A gift tap calls `openGiftTap` (`:14371`).
  - An egg tap shows the time left (the starter egg needs 3 taps instead).
- **Bubbles.** `yardEventMsg` (`:13564`) picks a recent event; otherwise `yardNeedList` (`:13577`) lists needs below
  25 in rotation. The neglect text replaces all of them.
- **HUD.** Battery and the dock (v4.10: no coin wallet on the yard; the balance shows in the Shop/Backpack and on the screensaver, §14): Play (amber), Bag (blue), Shop (pink, v3.3; `openShop()` opens the Bag screen on its Shop tab), and Link (teal, `openLink()`). The dock sits on an arc of 4 buttons: r 22 circles, hit r 26, centres on a 195 px circle (`yDockX/yDockY`, `yard_ui.h`; inner pair at ±50, +188; outer pair at ±122, +152), size-2 labels Games / Bag / Shop / Link above each (`S_DOCK_GAMES/BAG/SHOP/LINK`, hidden while a pet menu is open). The walk grid blocks `DOCK_ZONE` plus two label zones (`yard.h` `yardMaskFrame` = `tools/pack_yard.py`); `PM_BOTTOM` is the side buttons' drawn top (the dock does not respond while a pet menu is open) (`yDock`; `yardDockOff` greys Play when nobody can play or fight).
- **Panels** (`yard_panels.h`):
  - The Care panel is gone (v3.3): care is the pet menu.
  - Play: ball, battle, bag, sled, waterfall, travel. A minigame asks "Who plays?" (pet picker) when both home
    pets can play. With no home pet awake but someone who can fight (a sleeping home pet
    since v3.12, or a Box pet), Play jumps straight to the stages (`openPlayPanel`, `stagesCanOpen`).
- **Scale (v3.5, v3.8, v4.18).** The map is `YBG_ZOOM10` 24 (`yardbg.h`, 2.4x). Pets are `YARD_PET_SCALE10` 13
  (`yard.h`, on top of `yardPmdScale(vh)`: 2 for all sprites up to 52 px tall, 1 for huge ones), so 2.6x since v3.8,
  a bit bigger than the map (v3.5 had them equal at 12; v4.18 dropped the old 3x boost for `vh <= 16` that made small
  sprites like Taillow 3.9x).
- **Maps.** Files `/yard/NN.bin` on the SD in TPY1 format (`yardbg.h:9-12`, 240×240; since v3.5 its centre
  200×200 is zoomed 2.4x to 480, nearest neighbour, `yardBgSrcOf`; cell ↔ canvas via `yardCellOf` /
  `yardCellCenter` / `yardCellEdge`). `yardBg`
  keeps the whole 480×480 map (`yardBgExpandFull`); the canvas is its window at (7, 7) (`yardBgCanvasRow`), and
  since v2.5 the rest shows around the round frame on the 2.16 (§14). All yard logic, the walk mask and taps stay
  in canvas coordinates inside the circle. They are built by `tools/pack_yard.py`. There are 18 maps (`YARD_MAPS`), one
  per pet type: meadow (free, Normal), quarry (Rock), forest (Grass), beach (Water), ruins (Ghost), volcano (Fire),
  power plant (Electric), sky tower (Flying), toxic district (Poison), frozen glacier (Ice), dojo courtyard (Fighting),
  canyon dunes (Ground), astral sanctum (Psychic), amber hollow (Bug), dragon shrine (Dragon), moonlit hollow (Dark),
  iron foundry (Steel), enchanted glade (Fairy) (`ECO_MAP_PRICE` in `tuning.h`, checked by a `static_assert` there).
  Maps 6-18 (and updated 05-ruins) use the packer's extras (several `hue:` lines incl. `pale`/`pastel`, `sky:` void, a
  `decal:` layer of procedural painters). `MAP_BIOME` in `battleBiome` (`TamaPoke.ino`) gives a wild battle the backdrop
  of the map. Travel destinations remain `TRV_DESTS` = 9 (maps 1–9, 45 souvenirs).
  - `yardEnsureMap` (`:12122`) chooses, in order: the serial override, the shop preview, the travel preview, then
    `pet.yardMapWanted()`. Without the SD it falls back to map 1, then to a plain floor.
  - The palette is tinted by hour (`yardTintAt`), and the result is cached in PSRAM.

---

## 8. Minigames

All six games are launched from the Play panel (`playPanelTap` `TamaPoke.ino:10821`; v3.29: four cards on the top
row; v4.11: four below too, `PP_GUARD` in `yard_panels.h`, same card width; v4.13: laid out by stat in columns, top row
bag (ATK) | waterfall (DEF) | ball (SPD) | Battle, bottom row Combos (ATK) | GUARD (DEF) | sled (SPD) | Travel; the
`PP_*` enum order is the reading order of the cards, and nothing saved uses it). Each needs the pet awake and not an egg or
ending; the sled also needs the IMU.

```mermaid
flowchart LR
  A["Play card"] --> B["startX(): guards, xOpen = true"]
  B --> C["per frame: renderX() + logic (zenTick / dashTick also run in loop)"]
  C --> D{"end condition"}
  D -- "USER, PWR (v4.6: tapping the header no longer quits)" --> Q["close: no reward, no save"]
  D -- "game over" --> R["Pet::xResult(metric): train, needs, weight, bond +2, registerCare, coins, save"]
  R --> S["result screen 3.5-4 s"] --> Y["yard"]
```

| Game | Stat | Logic | Rules | Reward (`pet.cpp`) |
|---|---|---|---|---|
| Ball | SPD | `ballgame.h`; `startGame` `:4013`, `stepGame` `:4046` | Tap the ball to keep it up; 3 floor misses end it. Each non-final miss plays `SFX_MISS` (a low 190 ms falling thump) and a 450 ms UI animation (`BALL_MISS_MS`: dust puffs and a squashed ball at the floor, the lost life dot blinks; `missX`/`missTime`, UI constants, not balance); the final miss keeps the game-over sound. Speed 1.5× at 1 point (v3.16), rising linearly to 3.5× at 100 points (`BALL_SPEED_TOP_AT`, v3.17), 3.5× is the cap. "Tap the ball!" hint (`S_TAP_BALL`) until the first hit; the result shows the SPD gain (`gameGainShown`, from `playResult`'s return value; `BALL <n>` shows what it would give) | `playResult` `:1216`: SPD += score/5 (no per-session cap), JOY +3…+18, FOOD −3, ENE −(4 + score/5), weight −score/2, coins |
| Swinging bag (v3.29, replaced the 10 s mash bag) | ATK | `swinggame.h`; `startSack` `:4140`, `sackTick` `:4174` (run every loop pass and right before grading a tap), `renderSack` `:4200` | The bag swings like a pendulum (`SWING_AMP_DEG` 40°, a full swing 2000 ms at 0 points, linearly down to 1300 ms (`SWING_PERIOD_MIN_MS`) at 60 points (`SWING_SPEED_TOP_AT`), v3.30). Tap anywhere (v4.6: the header band too) as it passes the zone (v3.30: two drawn bands sized from the real windows, a wide green GOOD band and a narrow gold PERFECT core, the one under the bag brightens): bag centre within `SWING_PERFECT_PX` 30 px of the zone centre = PERFECT (3 pts), within `SWING_GOOD_PX` 70 = GOOD (2), farther = MISS. One scored tap per pass (a pass = extreme to extreme): a second tap while still in the zone is ignored, outside it is a miss, so mashing loses lives. From the 5th hit in a row (`SWING_COMBO_FROM`) each hit +1. A pass with no hit resets the combo (no life lost). 3 misses or 40 passes (`SWING_MAX_PASSES`, ~30 s) end it. Touch guard: in both STR games a press that starts within `STR_TAP_REARM_MS` (70 ms) of the previous release is ignored (a dropped `getPoint()` poll mid-touch is not a new tap; `handleTouch`; serial `TAP` bypasses it). Grade feedback for `SACK_GRADE_MS` 450 ms (UI constant): PERFECT = big gold text + star burst at the bag + knock 16 (v3.31, was 30) + `SFX_STAR`; GOOD = green text + knock 10 + `SFX_PLAY`; MISS = red text + white-edged red cross on the bag + blinking red ring, no knock. "xN" combo, lives dots, passes-left bar | `trainStrength(STR_SWING, score)` `:1238`: ATK += score/6 (`SWING_PTS_PER_ATK`), cap 18 (`STR_GAIN_MAX`), JOY +3 (with score > 0 only: a 0-point session gives no JOY/heart/bond/care, only the ENE/food cost), ENE −8, FOOD −3, weight −score/25, record `swingHi`, coins |
| Combos (v3.29) | ATK | `combogame.h`; `startCombo` `:4322`, `comboTick` `:4351`, `renderCombo` `:4424` | Simon with punches: three zones (left jab purple, right jab blue, uppercut green at the bottom centre; `comboZoneAt`), drawn on a generic gym backdrop (`drawComboBackdrop`, not the habitat scene). Each round: "Watch!" (round 1 shows "Match the sequence!" instead, `S_CB_MATCH`) pause 900 ms, the pet shows the series (each punch lit 520 ms, −30 ms per round down to 280, 180 ms gap), then "Your turn!". The series is fixed for the session and grows one punch per round (round 1 = 2, `COMBO_START_LEN`); never three equal punches in a row. A wrong punch or 3 s without a tap (`COMBO_INPUT_MS`) costs a life (`COMBO_LIVES` 2, dots under the round dots): phase `CB_FAIL` shows a big red X over the centre for `COMBO_FAIL_MS` 600 ms (wrong zone red, right one lit, input ignored); with a life left the SAME round is shown again from its start (`CBE_RETRY`), the second failure ends the session (`CBE_OVER`, result straight after the X). Round 10 (`COMBO_MAX_ROUNDS`) is the last (11 punches). Score = punches landed (partial rounds count); a punch of a round scores only the first time (`scoredInRound`), so replaying after a lost life doesn't farm points. Round clear plays `SFX_LEVELUP` | `trainStrength(STR_COMBO, score)` `:1238`: ATK += score/2 (`COMBO_PER_ATK`, cap 18 reached in round 8: 35 punches after round 7, 44 after round 8), JOY +3 (score > 0 only, like the swing), ENE −8, FOOD −3, weight −score/8, record `comboHi`, coins |
| Sled | SPD | `dashgame.h`; `startDash` `:5087` | Tilt to dodge rows. 2 s calibration takes the current angle as straight. Speed 1 + t/40 s, cap 3×. 3 hits end it | `dashResult` `:1316`: SPD += rows×`DASH_GAIN_NUM`/`DASH_GAIN_DEN` (3/8: 40 rows = 15, v3.32), cap `DASH_GAIN_MAX` 20, JOY +3…+18, FOOD −3, ENE −8, weight −rows/8, coins |
| Waterfall | DEF | `zengame.h`; `startZen` `:4796` | Hold to raise the gauge, release to lower it; stay in the band for 45 s. The band narrows; from 30 s it drifts (worth more, see the reward). Surges push it down. While the band drifts the second HUD line shows the live DEF in gold (was the bonus) | `zenResult` `:1269` (v4.11, one DEF number, no separate bonus): DEF += min(`DEF_GAIN_MAX` 18, (tenths in the still band + tenths in the drifting band × `ZEN_DRIFT_WEIGHT` 2) / `ZEN_TENTHS_PER_DEF` 30): a full-band session sums 300 + 150 × 2 = 600 (cap from 540, 90 %), 30 s still alone give 10, the user's v1.48 session (~28 s + ~12 s) 17. **Clears all poops of the pet that played** (v3.1), no weight burn, coins on the DEF. **Only a full session pays**; the result shows one `DEF +N` line |
| GUARD (v4.11) | DEF | `guardgame.h`; `startGuard` `:4501`, `guardTick` `:4538` (every loop pass and right before a tap), `renderGuard` `:4591` | The pet stands in the centre inside a shield ring (`GUARD_SHIELD_R` 96), on the combos' gym backdrop (`drawComboBackdrop`). Shots (pebble, ember, water orb) fly from the rim (`GUARD_RIM_R` 212) to the ring along one of N sectors: 4, 6 from shot 12 (`GUARD_SECTORS_6_AT`), 8 from shot 26; the rim flashes orange `GUARD_WARN_MS` 250 before each one moves. **Sector change** (v4.12): the first shot with the new count waits until every shot in the air has resolved, then a `GUARD_SECTOR_PAUSE_MS` 700 pause with no shots (taps ignored, so no life or combo at stake; the 40 shots are unchanged) announces it: `SFX_LEVEL`, the new count in red (`UI_BAR_BAD`, v4.13; gold is the PERFECT) above the ring for the whole pause, and for the first `GUARD_SECTOR_ANIM_MS` 300 the new dividers and the ring flash red as they grow from the ring to the rim (`guardInSectorPause`, `guardSectorAnim`; `secN` holds the current count). **Impact** (v4.12) is when the shot's centre reaches the ring (`GUARD_SHIELD_R`), not its edge; the PERFECT/GOOD windows are measured to that moment. Flight (rim to ring centre) 1720 → 810 ms (v4.12: was 1600 → 750 to the edge, same speed) and spawn gap 1400 → 600 ms, linear to shot 30 (`GUARD_SPEED_TOP_AT`, whole 10 ms steps); from shot 20 a 25 % share come in pairs from another sector 250 ms apart. Tap anywhere in a wedge (angle from the centre, not within 30 px of it; the `STR_TAP_REARM_MS` touch guard of the STR games applies, `handleTouch`) to raise the shield arc there for `GUARD_SHIELD_MS` 350. A shot meeting the raised arc is blocked: PERFECT if raised within `GUARD_PERFECT_MS` 120 of the impact (3 pts), else GOOD (2); from the 5th block in a row +1. A shot reaching the ring unblocked is a MISS (a life, `GUARD_LIVES` 3). One arc at a time: a new tap moves it, and an arc that blocks nothing (moved or timed out) is a whiff: it breaks the combo but costs no life, so mashing fails. A tap inside a visible live shot's own wedge raises the arc there with that shot's sector count (the one nearest its impact if several), so during the 4 → 6 → 8 change the drawn rim warning is what counts; elsewhere the count is the oldest live shot's (`guardCurSectors`), and an arc covers a shot on its wedge edge. 3 misses or 40 shots (`GUARD_MAX_SHOTS`, ~40 s) end it; losing the lives pays what was earned. Grade feedback like the swing (`SACK_GRADE_MS`): PERFECT = gold arc + star burst at the impact point + `SFX_STAR`; GOOD = green arc + `SFX_PLAY`; MISS = red ring blink, pet `PMD_HURT` and knock shake + `SFX_MISS`; whiff = grey arc 250 ms, silent. Name + hint (`S_GUARD_TITLE` / `S_GUARD_HINT`) under the pet until the first shot resolves; score, lives, "xN" combo, shots-left bar | `guardResult` `:1291`: DEF += min(score / `GUARD_PTS_PER_DEF` 6, `DEF_GAIN_MAX` 18) (108 points, e.g. 32 blocks with combo, reach the cap; a flawless PERFECT run makes 156), ENE −5, FOOD −2 (skipped while cake-full), JOY +3 and bond/care only with score > 0 (the STR games' rule), heart from 5 DEF, no weight burn, record `guardHi` (best score), coins on the score. The result screen is the STR games' (`drawStrResult(..., def = true)`: `DEF +N` in blue or `DEF MAX`) plus "N blocked, M perfect" (`S_GUARD_STATS_FMT`) |

**Timing (v3.23, `docs/SMOOTH_GAMES.md` step 2).** Games draw every `GAME_FRAME_MS` (60 ms, was 85) and nothing in
them moves "per frame" any more:

- Ball: already scaled by real time (`ballStepK`, steps of `GAME_PHYS_REF_MS` = 85 ms, at most 3 per frame); the pet
  that follows the ball is now `ballPetFollow` (same follow rate and cap per second at any frame rate).
- Sled, waterfall and GUARD (v4.11): fixed 10 ms steps run from every loop pass (`dashAdvance`, `zenAdvance`,
  `guardAdvance`; a late frame counts at most 250 ms), so they never depended on the frame; their render only draws.
- Swinging bag (v3.29): the swing phase advances by real `dt` (`swingAdvance`, a late frame counts at most 250 ms), so
  speed and grading don't depend on the frame; the hit shake decays `0.84` per 85 ms (`gameDecay`). Combos: the demo
  and the input timer run on `dt` too (`comboAdvance`).
- Battle, encounter and Box light: scheduled with `millis()` (`battleStep`, `battleShownHp`), unchanged.
- The yard planner uses `dt` (`yardTick`) and a 60 ms frame sits inside its `interval + 100` step cap.

**Coins** (`economy.h`): `coinsForGame` gives 0 if the metric is 0, else 3 + metric/div, at most 8. The divisors
are ball 10, swinging bag 15 (on its points), sled 10, waterfall 3 (on its DEF, 0..18; v4.11, was 2 on 0..11), combos 5 (on punches landed), GUARD 15 (on its points, v4.11). Paid with `addCoins(n, capped=true)`, which counts toward
`ECO_DAILY_CAP` 150.

Every game also gives bond +2 and `registerCare()`. The two STR games keep their own records in new NVS keys
(v3.29): `swh` (`swingHi`, best swinging-bag score) and `cbh` (`comboHi`, most punches landed); they default to 0, so no
migration. GUARD's record is `gdh` (`guardHi`, best score, v4.11), the same way. **DEF per session** is capped at
`DEF_GAIN_MAX` 18 in both DEF games (v4.11, like the STR games' `STR_GAIN_MAX`). The old mash-bag record (`strHi`, key `shi`) counted hits on another scale: it is still loaded and saved
unchanged but no longer shown or updated. FOOD and ENE are lowered with `dropTo` (floor 5); FOOD is
skipped while cake-full.

---

## 9. Battles and stages

### Engine (`battle.h`, pure, deterministic for a given seed)

- **Stats** (`makeFighter` `:90`, same formula as `Pet::calcStat` `pet.cpp:984`):
  - `maxHp = baseHp + L + 10`;
  - ATK/DEF/SPD = `base × gene/100 + L + training`;
  - L is capped at 100.
- **Damage** (`hitDamage` `:95`): a gen-1-style formula × type effectiveness × a roll of 85–100 %; a crit (1 in
  16) is ×1.5.
  - Each hit is **clamped to 2–60 % of the target's max HP** (70 % for a special), so a fight is never over in
    fewer than 3 attacks.
  - Immune gives 0 damage. In a stage, if neither side can hurt the other, hits count as ×0.25.
  - **Immunity is real, on purpose** (decided 2026-12-05, backlog #6): a pet whose every type the foe is immune
    to deals 0 damage for the whole fight (sudden-death recoil still applies, so it can still lose HP). This is
    intended, not a bug to balance away; the answer is team building (bring a pet that can hit the stage's types).
- **Types** (`typeHalves` `:40`, chart `TYPE_CHART` in `dex.h`): since v4.0 the **modern 18-type chart** (gen 6+,
  with Dark, Steel and Fairy), generated by `tools/gen_dex.py` from `tools/dex_chart.py`. The gen 1 quirks are gone
  (Ghost hits Psychic ×2, Bug and Poison no longer ×2 each other, Ice is resisted by Fire); Dragon→Fairy is ×0.
  All 386 species use their current typing (Clefairy is pure Fairy, Magnemite Electric/Steel, Jigglypuff and
  Mr. Mime gain Fairy). The new types sit at the end of the `TY_*` enum (`TY_SINIESTRO`, `TY_ACERO`, `TY_HADA`), so
  the old ids did not move. The attacker uses **the better of its two types** (`bestEff4`); the defender's two
  types multiply.
- **Order:** the faster fighter opens each round; ties are a coin flip.
- **Sudden death:** from attack 21 (`SUDDEN_DEATH_AT` 20, zero-based), DEF counts as 1 and an attacker whose target
  survives takes 10 % recoil.
- **Special** (`SpecialMeter` `:227`): 5 taps arm it, it adds +30 % power, then rests for 2 attacks. The player
  charges it by tapping during `BT_FIGHT`. The AI gets `aiTaps` per attack: minion 1 has 0, minion 2 has 1, the
  boss has 2, a wild foe has 1.
- **How the `.ino` drives it** (`TamaPoke.ino:9360-9700`): `battleStep` (`:14777`) calls `run.attack()` once every
  `ATTACK_MS` 1300. After a KO, `battleAfterKo` (`:14755`) calls `run.advance()`. Phases are `BT_INTRO` (VS card) →
  `BT_FIGHT` ↔ `BT_SWAP` → `BT_END` (7 s; taps ignored for the first 1.8 s).

### Stages (`stage.h`)

- **Menu.** The Play panel card "Battle" opens the Gym list (`openStages`) directly (`PANEL_BATTLE` was retired when Link moved to the 4th dock button). With nobody able to play, the Play button still goes straight to the list.

- **Definitions.** `STAGES[8]` holds each stage's level and training ranges, boss and minion pool. The
  table with levels and training is in the README. Backlog #7 adds `HARD_STAGES[8]` (same `StageDef`): one index
  space for the UI, the run and `Pet`: `0-7` normal, `8-15` hard (`STAGE_ALL` 16, `stageDef(i)` picks the table,
  `stageIsHard`, `stageFoeCount`). `STAGE_POOL_MAX` (12) only sizes this const flash table; it is
  not saved data.
- **Pools** (since the Gen 2/3 update): Gen 1 favourites mixed with Gen 2/3 species of the theme, in the form that
  fits the stage's level range. No legendaries and nothing from `ENC_EXCL` (`test_stage.cpp` checks both, plus the
  theme). Bosses are unchanged.

  | # | Theme | Minion pool |
  |---|---|---|
  | 1 | Grass | Oddish, Bellsprout, Paras, Exeggcute, Bulbasaur, Bayleef, Grovyle, Hoppip, Shroomish, Cacnea |
  | 2 | Water | Psyduck, Poliwhirl, Staryu, Horsea, Krabby, Goldeen, Shellder, Croconaw, Marshtomp, Azumarill, Corphish, Chinchou |
  | 3 | Rock / Ground | Graveler, Sandslash, Dugtrio, Marowak, Onix, Sudowoodo, Donphan, Pupitar, Lairon, Claydol |
  | 4 | Fire | Ninetales, Rapidash, Magmar, Flareon, Charmeleon, Typhlosion, Houndoom, Magcargo, Torkoal, Blaziken |
  | 5 | Electric | Raichu, Magneton, Electrode, Jolteon, Ampharos, Lanturn, Manectric, Plusle, Minun |
  | 6 | Ghost / Psychic | Haunter, Kadabra, Hypno, Mr. Mime, Jynx, Slowbro, Misdreavus, Banette, Dusclops, Gardevoir, Espeon, Sableye |
  | 7 | Poison / Bug | Arbok, Weezing, Golbat, Venomoth, Beedrill, Pinsir, Scyther, Ariados, Scizor, Heracross, Swalot, Seviper |
  | 8 | Dragon | Dragonair, Kingdra, Flygon, Altaria, Salamence; padding Gyarados, Charizard (Aerodactyl left: it is in `ENC_EXCL`) |
- **Foes.** `stageRollFoes` makes 2 minions of different species with a random level and training each,
  plus the fixed boss at the top level, and returns the foe count (`StageRun::foeN`). Foes have genes 100 and are
  never shiny. The normal stages' roll is unchanged (same random sequence).
- **Unlocking.** `stageUnlocked(s)` = `s == 0 || hasBadge(s−1)`; the first hard gym (8) needs all 8 normal badges
  (`allBadges()`), each next one the previous hard badge. `badges` is an 8-bit mask, NVS `"bdg"`, and belongs to
  the player; the hard badges are `badges2`, NVS `"bdg2"` (`hasBadge(8-15)`, `badgeMask2`, `hardBadgeCount`).

#### Hard gyms (backlog #7, design `docs/HARD_GYMS.md`)

- **Table** `HARD_STAGES` (README has the levels): Glacier Ice/Water (boss Lapras), Storm Fire/Electric
  (Blaziken), Jungle Grass/Ground (Venusaur), Dojo Fighting/Flying (Machamp), Mystic Psychic/Fairy (Gardevoir),
  Iron Steel/Rock (Aggron), Shadow Dark/Ghost (Tyranitar), Citadel Dragon/Steel (Salamence). Minion levels 80-100,
  training 80-96 (`trMin >= 80` is pinned by `test_stage.cpp`), boss at `lvMax` with `bossTr` 85-100. No
  legendaries, nothing from `ENC_EXCL`, every species has art and a theme type; no boss repeats a normal one.
- **4 foes:** 3 minions of different species + the boss (`HARD_FOES`; `StageRun::foes[STAGE_FOES_MAX]`). Minion AI
  taps `HARD_AI_TAPS_M` {1, 1, 2}, boss `PRACTICE_AI_TAPS`. Engine, team rules and immunity are unchanged.
- **Rewards** (`stageDone`, `tuning.h`): first clear `ECO_HARD_FIRST` 100 coins (outside the cap) and the badge
  in `"bdg2"`; the boss reward once per hard gym per day: `HARD_GROW_MIN` 90 and `HARD_BOND` 5 per team pet,
  `HARD_LOOT_N` 2 items (each a `rollBattleItem`, `StageReward::item2`), `ECO_HARD_REPEAT` 20 coins on a repeat
  (inside `ECO_DAILY_CAP`). The result card shows both gifts on one row and "+1.5 h" (`S_TEAM_REWARD_HARD`).
- **UI.** The gym list (`renderStages` / `stagesTap`) gets a page index `stagePage`; page 2 ("Hard gyms") exists
  only once `stageUnlocked(8)`. Two dots under the grid, chevrons, a tap on the grid's left/right edge or a
  horizontal swipe (`stagesSwipe`) flips it; the page is kept between opens. The first flip to page 2 in a boot
  with no hard badge shows the "Hard gyms are open!" toast (`hardOpenToasted`, RAM only). The USER badge page
  gets a 2nd page (`userBadgePage`, "Hard badges n/8", same 4x2) once the hard gyms are open or any hard badge is
  won; tap the "1/2" or swipe up/down. Badge icons: `BADGE_ICON[STAGE_ALL]`, the 8 hard ones `SPR_BADGE_H_*`
  (a shield split `/` in the two type colours, from `_badge_hard` in `tools/sprites.py`). Headers and serial use
  the shared number ("Gym 9" ... "Gym 16").
- **Team.** 1–4 fighters from the home pets (awake or asleep since v3.12; a sleeping one stays asleep) and the Box
  pets that are not travelling (`teamCanFight`
  `pet.cpp:1967`). The last team is pre-selected.

```mermaid
flowchart TD
  A["Play: Battle card, Battle panel: Gym card, openStages"] --> B{"stage unlocked?"}
  B -- no --> X["shake + deny sound"]
  B -- yes --> C["openTeam: pick 1-4 in order"]
  C --> D["startStage: StageRun.begin, team at full HP, 2 minions + boss"]
  D --> F["fight: one attack every 1.3 s, taps charge the special"]
  F -- "ally KO" --> G{"another ally?"}
  G -- yes --> H["next ally vs the SAME foe, both keep HP"] --> F
  G -- no --> L["lost: battleEnd(false)"]
  F -- "foe KO" --> I{"boss?"}
  I -- no --> J["same ally vs next foe, keeps HP"] --> F
  I -- yes --> K["cleared: battleEnd(true)"]
  K --> M["stageDone: JOY +3 (once per hour); first clear: badge + 50 coins; boss reward once per stage per day: whole team +60 growth min, +5 bond, 1 loot item, 10 coins on a repeat (hard gym: badge2 + 100, +90 min, 2 items, 20)"]
  L --> N["stageDone: JOY +3 (once per hour)"]
  F -. "USER, PWR, dying" .-> Q["closeBattle: nothing paid"]
```

- **Rewards.** `Pet::stageDone` pays once. It writes in a fixed order for power-cut safety: badge
  (`"bdg"` or `"bdg2"`) → daily mask → Box records → `save()`.
  - The daily boss mask is `stM`/`stD`, one bit per stage per day; the hard gyms use `stH` under the same day
    `stD` (`stageRewardMaskH`). `payStageDay` on a new day writes `stM = 0` and `stH = 0` (each only if set)
    **before** `stD`, then the stage's mask: a power cut loses at most one of today's rewards, never pays one twice
    (`corte_de_luz_en_un_experto`). Missing `"stH"`/`"bdg2"` = 0 (no migration); `save()` writes them only once
    they are non-zero or already exist. `clearStageDay` (serial `STAGEDAY`) clears both masks.
  - Box team members get their growth through `writeSlot`; they evolve once woken.
- **Loot** (`rollBattleItem` `:1733`, `BDROP_*` in `tuning.h`): cake 16, Golden Berry 18, vitamins 17, Lure 15 (v3.14; 10 -> 15 in v4.8), a coloured berry 8 (one of 5, no yellow since v4.9),
  Poké Ball 7, Rare Candy 7, Revive 5, charm 4, egg 3. It arrives as a wrapped gift, or straight into the Backpack when the home
  is vacant.

---

## 10. Wild encounters

`encounter.h` holds the pure rules; the state and rewards are in `pet.cpp`. Only **one in the yard at a time**, up to
6 a day (v3.11, v4.8): one from the base or a trip roll (`ENC_ROLL_SPAWNED` then closes both for the day) plus one per
walk tier (5 tiers since v4.8). A walk-tier spawn doesn't set `ENC_ROLL_SPAWNED`. A tier crossed while a wild is in the yard (also one
won with the ball still pending) rolls once the yard is free, the same day. `encStart` keeps each spawn's epoch
above the last medal ids, so two wilds in the same clock window both count for MD_WILD / MD_CATCH.

```mermaid
flowchart TD
  R1["Base roll 60 % at a minute hashed from the day, 09:00-20:00"] --> S
  R2["2 000 / 4 000 / 6 000 / 8 000 / 10 000 steps today: a 70 % roll at each (ENC_WALK_AT, v4.8)"] --> S
  R3["Trip returns: 3 % per hour of trip"] --> S
  S{"hit, and none spawned today?"} -- yes --> T["encStart: encRollWild (map types x3, 5 % exclusive), level = last cleared boss level +-15, shiny roll"]
  T --> U["Yard: bush, rock or sand shakes for 6 h"]
  U -- "tap" --> V["intro, then team picker with ONE fighter"]
  V --> W["startWild: StageRun.beginWild, stage rules, 1 foe"]
  W -- win --> Y["encounterDone(true): fighter +60 growth min, home pet +3 JOY, 50 % item to Backpack"]
  W -- "lose or quit" --> Z["it flees"]
  Y --> B1{"Throw a Poké Ball?"}
  B1 -- "Throw (has a ball, room for an egg)" --> C1["captureWild: always catches; ball -1, egg +1, hatches base form at Lv 1"]
  B1 -- NO --> D1["releaseWild"]
  U -. "6 h pass" .-> E1["vanishes"]
```

- **Rolls.** `Pet::encCheck` (`pet.cpp:2976`) is called from `tick`, `syncClock` and `addSteps`. It needs the clock
  set and someone able to fight.
- **Species (v4.19).** Normal (`R_COMUN`/`R_RARO`) draws use guaranteed percentage map-type matching (`encPickNormal`):
  **80 %** matching the active yard map's type (`ENC_MAP_MATCH_PCT`) for natural wild encounters, **100 %** (`ENC_LURE_MAP_MATCH_PCT`)
  when using a regular Lure (`IT_LURE`); plain ground (map 0) stays uniform. All 30 special species (`R_ENCUENTRO` in `dex.h`) are
  unified into three unlockable groups (`"unlk"`, `UNLK_*`), removed from mystery eggs and generic wilds until unlocked:
  - **Fossils (5)** — Omanyte, Kabuto, Aerodactyl, Lileep, Anorith (`ENC_FOSSILS`): unlock at `SHARD_FORGE_N` (5) Fossil Shards
    (`IT_SHARD`, found on walk finds `SHARD_WALK_PCT` 15 % and trips `TRV_SHARD_PCT` 10/20/35 %). Reaching 5 auto-forges 1 **Fossil Lure** (`IT_FOSSIL_LURE`). Natural wild rate once unlocked: `ENC_FOSSIL_PCT` (4 %).
  - **Pseudo-Legendaries (4)** — Dratini, Larvitar, Bagon, Beldum (`ENC_PSEUDOS`): unlock on clearing Normal Gym #8 (Dragon Gym, `PSEUDO_GYM_IDX` 7), gifting 1 **Dragon Lure** (`IT_DRAGON_LURE`); afterwards drop rarely from Dragon/Hard Gyms (`DRAGON_LURE_GYM_PCT` 15 %) and 6 h trips (`DRAGON_LURE_TRIP6_PCT` 10 %). Natural wild rate once unlocked: `ENC_PSEUDO_PCT` (4 %).
  - **Legendaries / Mythicals (21)** — Tier 1 Gen 1 (Articuno, Zapdos, Moltres, Mewtwo, Mew) at 15 Souvenirs + 4 Normal Badges; Tier 2 Gen 2 (6) at 25 Souvenirs + 8 Normal Badges; Tier 3 Gen 3 (10) at 35 Souvenirs + 4 Hard Badges. Unlocking each tier gifts 1 **Legendary Lure** (`IT_LEGEND_LURE`); once T1 is unlocked, extra drop rarely from Hard Gyms (`LEGEND_LURE_HARD_PCT` 10 %), 6 h trips (`LEGEND_LURE_TRIP6_PCT` 8 %) and 10k-step goals (`LEGEND_LURE_GOAL3_PCT` 15 %). Natural wild rate once T1 unlocked: `ENC_LEGEND_PCT` (2 %).
  - **Special Lures & Battles.** `useLure(it)` for `IT_FOSSIL_LURE`/`IT_DRAGON_LURE`/`IT_LEGEND_LURE` forces that group and picks **unregistered lines first** (uniform fallback once all unlocked species in that group are registered), warning in the Bag confirm card if the player has 0 Poké Balls. Legendaries allow up to **2 fighters** (`encMaxFighters`, `StageRun::beginWildTeam`), appear on the yard as a pulsing golden-violet mystic rift with `SFX_LEGEND` (Fossils: glowing amber rock; Pseudo-Legendaries: electric-blue shimmer). Progress is shown on the USER screen's 5th page (`USERP_UNLOCKS`).
- **Level.** The centre is the boss level of the highest stage cleared (10 with none); with any hard badge, the
  boss level of the highest hard gym cleared (`encTopHard`, `encLevelCenter(badges, badges2)`, capped by
  `ENC_LV_MAX_NORMAL`). From v4.13 the centre never exceeds `ENC_LV_MAX_NORMAL` (80) and the rolled level is capped per
  base species: 80 for normal species, 90 (`ENC_LV_MAX_LEGEND`) for Mew and the gen 2/3 legendaries
  (`encIsLegendWild`, `encLevelCap`; the cap uses the base picked before the level roll). Training stays that of the highest **normal** stage's minions (decided 2026-12-05). The species is
  evolved to fit the level (`evolveForLevel`).
- **State.** NVS `"enc"` (16 bytes). Written at once when a wild spawns (`encStart` calls `encPersist`, one write holding the wild and the
  day's `ENC_ROLL_SPAWNED` bit) and when the base roll misses (its roll bit; missed walk rolls stay deferred, steps never write on a miss), not left to the deferred save (backlog
  #18: a restart within ~2 min used to lose it and re-roll). Won/fled/captured already save at once; the 6 h expiry
  is recomputed from the clock at boot, so it needs no write. The object type depends on the map (`encMapObject`): sand
  for beach (4), dojo courtyard (11), and canyon dunes (12); bush for meadow (1), forest (3), amber hollow (14),
  enchanted glade (18), and plain floor; rock for the rest.
- **Map types** (`encMapTypes`, ×3 weight): 1-to-1 across all 18 types — meadow Normal, quarry Rock, forest Grass,
  beach Water, ruins Ghost, volcano Fire, power plant Electric, sky tower Flying, toxic district Poison, frozen glacier
  Ice, dojo courtyard Fighting, canyon dunes Ground, astral sanctum Psychic, amber hollow Bug, dragon shrine Dragon,
  moonlit hollow Dark, iron foundry Steel, enchanted glade Fairy.
- **Drops** (`WDROP_*` in `tuning.h`): cake 16, Golden Berry 16, a coloured berry 10 (no yellow since v4.9), Energy Drink 10 (v3.33), Lure 10 (v4.8), vitamins 19, Rare Candy 8, Revive 7, charm 4. A wild
  win never gives coins or Poké Balls.
- **Capture** (`captureBlock` `pet.cpp:3164`, `captureWild` `:3174`) fails only with no ball or no room (Backpack
  eggs at `EGG_MAX` 30; v4.17: no separate limit on capture eggs or on the known-egg list). You start with 3 balls (`BALL_START`); the Shop sells them for 100.

---

## 11. Steps, items, gifts and coins

### Steps

- **Counter** (`steps.h`): software peak detection on the QMI8658 FIFO (the chip's pedometer is dead on this
  board). It counts only after 8 steps in a row, then credits them minus the first 3 (`STEP_ENTRY_SKIP`, v4.24:
  pocketing the board as you set off), and pauses on a shake. The 1.75C reads the same detector (its IMU axes
  are mapped to the 2.16's, §3 "IMU"); its 100-step capture is `test/data/imu/walk-pocket-100-175c.csv`.
- **Flush.** `imuTick` calls `pet.addSteps()` every 30 s (`STEP_FLUSH_MS`).
- **`Pet::addSteps`** (`pet.cpp:1064`) never writes flash; it only marks a pending save. It gives:
  - Walk care, only if the pet is hatched and awake: +1 JOY per 100 steps (max 30 a day), −1 weight and +1 bond
    per 1 000.
  - Finds every 800–1 200 rewarded steps, up to 5 a day (`findItem` `:1657`): Golden Berry 19, cake 17, a coloured berry 10 (no yellow since v4.9), vitamin
    26, charm 10, Revive 5, Energy Drink 8 (v3.33), Lure 5 (v4.8). They arrive as **wrapped gifts**.
  - An egg every 8 000–15 000 steps. All steps count, even asleep. It goes straight home if the home is vacant,
    otherwise it is wrapped.
  - Goals 3 000 / 6 000 / 10 000 (`goalReward` `:1616`) give levels +1/+1/+2, JOY +10/+10/+15, bond 0/+2/+3,
    coins 10/20/40, a find on the first two, and a Marathon medal day on the third. Coins are always paid; the rest
    needs the pet awake.
  - Step coins (v4.8): 1 coin per `STEP_COIN_EVERY` (20) steps, counting only the first `STEP_COIN_MAX_STEPS` (10 000)
    of each day (max 500 a day). Stateless: paid as the difference of `min(stepsToday, MAX) / EVERY` before and after
    the call (`addCoins(x, false)`, outside the daily cap), only when the day is known. `rollStepDay` zeroes
    `stepsToday` first, so a new day starts at 0. Tests: `test_economy.cpp`.
  - Then `encCheck()`.

### Items and the Backpack

- **Item enum** `IT_*` (`pet.h:61`): GOLDEN, PROTEIN, IRON, CARBOS, CHARM, RARECANDY, EGG, CAKE, REVIVE, BALL, then
  BERRY_R, _B, _G, _Y, _P, _O (v3.2), LURE (v3.14), EDRINK (v3.33, id 17, `bpk3`'s 2nd byte). **It is a save format:** `items[]` is stored by position, the
  first `PACK_OLD` (10) in NVS `"bpack"`, the berries in `"bpk2"` (`PACK2_LEN` 6) and, from `PACK3_FIRST` (16, the
  Lure) on, `"bpk3"` (`PACK3_LEN` 8 bytes, one per item: 7 spare slots for future items), all written together by
  `putPack()` in that order. No blob ever grows, so older firmware still reads the ones it knows (`getBytes` reads
  nothing from a longer blob); a missing or wrong-size `bpk3` loads as 0 Lures, and bytes this firmware doesn't know
  are kept in `pack3Raw` and written back. New items go at the end, into `bpk3`'s spare slots.
  `economy.h` and `travel.h` have numeric tables checked by `static_assert`s (`pet.cpp:1507`).
- **No yellow berry (v4.9, backlog #21).** Players mixed it up with the Golden Berry, so it left the game, but
  `IT_BERRY_Y` (13), `FOOD_BERRY3`, its `bpk2` byte, sprite and strings stay (no save-format change; older firmware
  still reads 6 berries). `food.h`: `BERRY_GONE` 3 (yellow), `BERRY_GONE_TO` 5 (orange), `BERRY_OFFERED` 5,
  `berryOffered(i)` (the i-th colour that drops, skipping yellow) and `berryLive(c)` (yellow -> orange). Every
  coloured-berry roll (finds, boss loot, wild drops, trips) uses `berryOffered(random(BERRY_OFFERED))` (trips: from
  the seed, `% BERRY_OFFERED`). `favBerryOf` returns `berryLive(...)`, so lines whose favourite was yellow now love
  orange (feeding bonus, card hint and medals agree; a known favourite stays known). `Pet::load` turns held yellow
  berries into orange (`itemCap`, the rest is lost) and wrapped yellow gifts into orange, writing `bpk2`/`gifts`
  at once (idempotent, no flag); a pending trip result showing yellow is shown as orange. Yellow is not sold
  (price 0, not in `SHOP_ORDER`), has no Backpack cell (`BAG_ORDER` has `IT_COUNT - 1` cells) and never shows in
  the food list (`petFoods`). Tests: `test_food.cpp`, `test_shop.cpp`, `test_travel.cpp`, `test_gifts.cpp`,
  `test_encounter.cpp`.
- **Caps.** `itemCap(id)` (`economy.h`): `BERRY_MAX` 30 for each coloured berry (v3.11), `ENERGY_DRINK_MAX` 30 for
  the Energy Drink (v3.33), `EGG_MAX` 30 for eggs (v4.16; `endLife`, `captureBlock`, `addKnownEgg`, `setBagEggs` and
  serial `EGG` use it too; `bpack` stores the count in a byte, no migration), `GOLDEN_MAX` 40 for the Golden Berry, `ITEM_MAX` 9 for every other item; the charm is capped at 1. Gifts, finds, trip items, wild drops, the Shop and the NVS load clamp all use it.
- **Lure (v3.14).** `lureBlock` / `useLure` (`pet.cpp`): using one (Backpack → "Use LURE?" → `bagUseLure` in
  `TamaPoke.ino`) spawns a wild at once with `encStart(…, false)` (it doesn't close the day's base or travel roll)
  and opens the encounter screen (`openEncounter`); backing out leaves it in the yard for its 6 h. Refused, Lure kept
  (`LURE_*` codes): none held, starter pick / a ceremony or dying pet, no clock, nobody able to fight now, or a wild
  already shown (active, or won with the ball pending). It writes `"enc"` before the Backpack, so a power cut can at
  worst leave one Lure too many. Not sold; drops from bosses (15 %), wild wins (`WDROP_LURE` 10), walk finds (`ODDS_LURE` 5) and trips (weight 15 of 100).
- **Energy Drink (v3.33, `drink.h`).** Used on a home pet like a vitamin (`canUseItem` / `useItem`, so the Backpack's
  "Use?" card and, with two pets able to drink, the pet picker): ENE to `DRINK_ENE` 100 and a drink record for that
  slot, `{uid, start epoch}` in `drinkSlots[s]` (NVS `"edrk"`, §13), plus a RAM remainder `drinkAcc[s]`. Phases by
  real time (`drinkPhase(start, now)`): `DRK_FULL` for `DRINK_FULL_MIN` 60 min (every ENE decrease is 0), `DRK_SLOW`
  for the next `DRINK_SLOW_MIN` 120 min (each decrease d becomes `(acc + d) / DRINK_SLOW_DIV` 3, the rest stays in
  `acc`, so −1 every 2 min ends up −1 every 6 min), then `DRK_NONE` (`acc` back to 0). All ENE decreases are routed
  (§4, `eneDrop`; gym sessions through `DrinkRef`). Refused (`drinkWhy`, `DRW_*`): none held, egg / vacant, a
  dying pet or a ceremony, asleep, no clock (`eggClockKnown`). Allowed in a gym session and while evolving. A second
  drink while one is active restarts the 3 h and refills ENE. Counts as the day's care like the other items. The
  record only counts while the slot's `uid` matches; `store` and a `wake` swap (either way the pet goes to the Box) and `startDying` clear it (a Revive doesn't
  bring it back). Clock set backwards (`setClock`, `syncClock`): `drinkRebase` keeps the elapsed time, so the effect
  is never extended. Backpack: the last cell of page 1; a tap when nobody can drink plays "no" and the hint says why
  (`drinkHintStr`: `S_DRINK_NOCLOCK`, `S_DRINK_ASLEEP`, or what it does, `S_DRINK_HINT`). The pet menu's ENE bar is
  drink-blue (`UI_BAR_DRINK`) in the full phase and gets a blue outline in the slow one (`pmName`). Sources: Shop
  (`PRICE_ENERGY_DRINK` 50 for a pack of `ENERGY_DRINK_PACK` 3, cell 9 of page 1; the Zones card (`S_ZONES`) moved to
  `SHOP_BG_SLOT` 9), finds/gifts (`ODDS_EDRINK` 8), wild drops (`WDROP_EDRINK` 10), trips (weight 7). Not from boss
  loot. Every source goes through `itemCap`. Tests: `test/test_drink.cpp`.
- **Not used by hand:** the charm (it boosts the next egg's shiny odds), eggs (the egg cell opens the view-only egg
  picker, v4.16, §5), the Revive (offered at death) and the Poké Ball (thrown after a wild win).
- **Eggs (v4.14):** the count `items[IT_EGG]` (up to `EGG_MAX` 30, v4.16) plus the known-egg list (capture and heir eggs with their species,
  `cegg4`, plus the `cegg3`/`cegg2` mirrors); the rest are mystery eggs (§5). `saveBag()` writes `bpack` then the list.
- **Gifts:** `giveGift` (`pet.cpp:1676`) holds up to 8 wrapped gifts (NVS `"gifts"`); beyond that an item goes
  straight to the Backpack. `openGift` (`:1719`) opens the first gift that fits. `unwrapGifts` (`:1742`) empties
  them into the Backpack when the home is freed.

### Coins and the Shop

- **Storage.** `Pet::coins`, NVS `"cn"`, max 9 999. The daily cap counter is `coinToday`/`coinDay`.
- **Functions.** `addCoins(n, capped)` (`pet.cpp:1989`) only marks a pending save. `spendCoins` and `buyItem`
  (`:2015`, `:1464`) and `buyMap` save at once.
- **Home upgrades (v3.20, `upgrade.h`).** Three lines (beds, gym, toy), 3 tiers each, player-wide, prices
  `UPG_PRICE` in `tuning.h` (600/1000/1500, 800/1200/1800, 500/800/1200). `upgCheck(line, tier, coins)` checks
  bad line, then MAX, then coins; `buyUpgrade(line)` (`pet.cpp:2042`) buys the next tier only (tier 2 needs tier
  1), spends the coins and saves at once. `save()` writes `"cn"` before `"upg"`, so a power cut in between loses
  the tier, never gives it free. Tiers are read with `upgTier(line)`.
- **Prices** (`ECO_ITEM_PRICE` `economy.h:41`, values in `tuning.h`): Golden Berry 30, coloured berries 25 for a pack of `BERRY_PACK` 5 (v3.11, `shopPackOf`; the five on the Shop's 2nd page, no yellow since v4.9), Energy Drink 50 for a pack of `ENERGY_DRINK_PACK` 3 (v3.33), cake 40, vitamins 60, Revive 80, Poké Ball 100, Rare
  Candy 150. Maps 2-9 cost 150, 150, 200, 250, 250, 300, 350, 400 and maps 10-18 cost 400 (owned mask NVS `"ybgO2"`, u32, migrated from `"ybgO"`, u16). Purchases check, in order: not sold, then
  full (`have + pack > itemCap`), then not enough coins (`shopCheckItem`). Each Shop card (`shopCell`) shows
  the amount a purchase gives (x5 berries, x3 drinks, x1 the rest; a "Buy X x3?" too wide for the card goes on two lines), not how many you own (the confirm card shows that, `S_OWNED_FMT` "Owned: n/cap" under the pills, `BAG_ASK_OWNED_DY`); it turns warning-yellow when a
  purchase would not fit. Every successful purchase (item, map or home upgrade) shows the "Purchased!" toast and
  plays `SFX_BUY` (v3.21, a rising coin "cha-ching"; it was the level-up jingle before); a refused one plays `SFX_DENY`.
- **Home page (v3.20, HOME; v4.20: + Box Space).** The Shop pager has a third page, `Home` (`SHOP_PAGES` 3, `shopPageIsHome`, `shop.h`), reached by
  swiping past the item pages (the title changes from Shop to Home; the pager reads "3/3"). Four full-width cards
  (`HOME_CARD_H` 58, `HOME_CARD_GAP` 5): three upgrade lines (`homeCard`, `UPG_BED/GYM/TOY`: next tier's icon `upgIconDraw`,
  name `S_UPG_BED1 + 3*line + tier`, effect line `S_UPG_*_FX` with `upgEffectNum`, price `upgPriceNext` or gold **MAX** at
  tier 3) plus a fourth **Box Space** card (`homeBoxCard`, `boxCardKind`/`boxCardAsks` in `shop.h`, `S_BOX_SPACE`,
  `S_BOX_SLOTS_FMT`, `S_BOX_LOCK_GYM`/`S_BOX_LOCK_HARD`, `boxIconDraw`, `homeBoxAsk`, `shopBuyId = SHOP_BOX_ASK`,
  `Pet::buyBoxSlot()`). A tap on a buyable card opens a "Buy X for N?" confirm (10 s, only the Buy pill buys); locked or
  MAX cards do not open it. Serial `HOMESHOP` opens the Shop on this page; `SHOP` prints page and tiers. Tests: `test_shop.cpp`, `test_box.cpp`.

```mermaid
flowchart LR
  G["Minigames 3-8"] --> CAP{{"daily cap 150"}}
  SR["Stage repeat clear 10"] --> CAP
  CAP --> COINS[("coins, max 9999")]
  SB["Stage first clear 50"] --> COINS
  WG["Walk goals 10/20/40"] --> COINS
  WS["Steps: 1 per 20, first 10 000 of the day"] --> COINS
  TR["Trips 100/250/500"] --> COINS
  WF["Walk finds"] --> GIFT["wrapped gifts, max 8"]
  WE["Walk eggs"] --> GIFT
  BL["Boss loot"] --> GIFT
  GIFT -- "tap, or home freed" --> PACK[("Backpack, 9 per item, 30 per coloured berry and Energy Drinks")]
  WD["Wild win drops"] --> PACK
  TR -- "item" --> PACK
  TR -- "souvenir" --> COL[("Collection, 45")]
  COINS --> SHOP["Shop"] --> PACK
  COINS --> MAPS["Yard maps"] --> OWN[("owned maps: yard and trip destinations")]
  PACK -- "use" --> PET["pet: needs, training, level, Revive, capture"]
```

---

## 12. Travel and the Collection

- **Rules.** Only a Box pet travels (never the home pet), one trip at a time, to an owned map. Trips run on real RTC
  time, also with the board off, and need the clock set.
- **Code.** `canTravel` `pet.cpp:2446`, `startTravel` `:2460` (one 16-byte NVS record `"trv"` with a fixed seed),
  `travelCheck` `:2481` (from tick and syncClock), `travelComplete` `:2494`, `takeTravelResult` `:2568`.
- **Outcome.** `travelRoll` (`travel.h:91`) computes everything from the saved seed, so the result is the same
  whenever it is evaluated.

| Trip | Coins | Growth | Item | Souvenir | Log events |
|---|---|---|---|---|---|
| 1 h | 100 | 30 min | 25 % | 40 % | 1 |
| 3 h | 250 | 90 min | 50 % | 75 % | 2 |
| 6 h | 500 | 180 min | 100 % | 100 % | 3 |

  Durations `TRV_MIN`, coins `TRV_COINS` and growth `TRV_GROW` are in `tuning.h` (the long trip was 8 h for 400 coins
  until this change; a trip running across the update keeps its tier, so it simply ends at 6 h).

- **Souvenirs.** 45 in all since v3.15 (`SOUV_COUNT` = `TRV_DESTS` 9 × 5; ids 25-44 are maps 6-9), 5 per map
  (id = (map−1)·5 + i; i 0–1 common, 2–3 uncommon, 4 rare). A duplicate is rolled again once, then becomes +10
  coins. The owned mask is a `uint64_t` (`souvBit(id)` = `1ull << id`). Stored in NVS `"souv2"` (u64) and
  `"souvD"` (one u32 date per souvenir, 180 bytes). Icons: `tools/souvenirs.py` → `souvenir_icons.h`
  (`SOUV_ICON[45]`); names `S_SOUV_0 + id` (the ids must stay consecutive: `static_assert`s next to
  `souvDestName` in `TamaPoke.ino` check `S_MAP_*`, `S_SOUV_*` and `S_TRV_EV_*` against the tables).
- **Save migration (v3.15).** `Pet::load` takes `souvLoadMask` (`travel.h`): `"souv2"` if present, otherwise the
  old u32 `"souv"` (v2.0-v3.14, 25 bits) in the low bits. `Pet::save` writes `"souv2"` and then removes `"souv"`
  (a power cut in between leaves both; `"souv2"` wins). `"souvD"` kept its key and grew from 100 to 180 bytes:
  the load reads `getBytesLength` bytes (an old 100-byte blob fills the first 25 dates, the rest stay 0; a longer
  one from a future firmware is read through a temporary buffer and cut). Older firmware reading a v3.15 save
  loses the Collection (no `"souv"`, `"souvD"` too long). Tests: `test_travel.cpp`
  (`migracion_de_la_coleccion_de_v3_14`, `souvLoadMask_migra_la_mascara_de_32_bits`).
- **Collection screen** (USER page, v3.4; it was a Bag tab before). v3.15: two pages of 5 map rows (maps 1-5,
  maps 6-9; `SOUV_PAGES`, `souvPage`, `souvAt(page, x, y)` in `travel_ui.h`), with the "1/2" under the title
  (tap it: next page), the side chevrons of the background picker (`yChevronHit`) and a vertical swipe
  (`userSwipeV`). The title stays "Collection n/45".
- **Trip log templates** (`TRV_TPL_MASK`, `travel.h`): `uint16_t` since v3.15 (bits 0-8 the maps, `TRV_ARG` bit
  15, `TRV_ANY` `0x1FF`). 17 templates: maps 1-5 fit the same 13 as before (a trip running across the update keeps
  its log); maps 6-9 join some of them and each has its own (13-16: lava, static spark, gust of wind, smog).
  `TRV_SPECIES` has a row of Gen-1 species per map (fire, electric, flying, poison for 6-9).
- **Collector medal** (`MEDAL_T` in `tuning.h`): 5 / 20 / 45 since v3.15 (was 5 / 15 / 25), so a new player needs
  all 45 souvenirs for Gold. **Tiers already earned are kept** (`medalsUpdate` never lowers `pm.tier`): an old save
  with Silver at 15-19 souvenirs or Gold at 25 keeps it, and is neither paid again nor charged back. The Medals page
  copes with "paid tier above the reached tier" through `medalShownTier` / `medalNextShown` / `medalBarFill`
  (`medals.h`): the bar goes towards the first tier above both, starts at the reached tier's threshold, is full when
  Gold is paid, and never divides by zero. This holds for any medal whose thresholds are raised later.
- **Write order** in `travelComplete` (comment `:1558-1564`): growth goes to the Box record, then `"trv"` is
  removed, then coins, item and souvenir are paid, then the result is stored (`"trvR"`). Coins can never be paid
  twice after a power cut; growth can be (accepted).
- **Item pool** (`TRV_POOL_ID` `travel.h`, weights `TRV_POOL_W` in `tuning.h`): Golden Berry 10, cake 9, each
  vitamin 9, Rare Candy 9, Revive 5, Poké Ball 9, a coloured berry 9 (colour from the seed, no yellow since v4.9), Lure 15 (v3.14; 9 -> 15 in v4.8), Energy Drink 7 (v3.33; 10 -> 7 in v4.8).
- **Travel Eggs, Shards & Encounters (v4.19).** Completed trips roll a **destination-typed Travel Egg**
  (`TRV_EGG_PCT` 10 / 25 / 50 % for 1 / 3 / 6 h, `pickTravelEggSpecies(dest)` with unregistered-line bias), stored in
  `cegg4` as `EGO_TRAVEL` (type-colored egg with `"?"` and "Travel" tag in the Egg Picker, 2 h hatch), a **Fossil Shard**
  (`TRV_SHARD_PCT` 10 / 20 / 35 %), rare Dragon/Legendary Lures on 6 h trips when unlocked, and a wild encounter
  (`encTravelRoll(hours, r.dest)`) rolled against the **destination map** rather than the active yard background.

```mermaid
stateDiagram-v2
  state "In the Box" as Home
  state "Travelling" as Trip
  state "Back, waiting in the yard" as Back
  [*] --> Home
  Home --> Trip: startTravel, NVS trv, seed fixed
  Trip --> Trip: real time runs, board on or off
  Trip --> Back: travelComplete, everything paid
  Trip --> Home: pet gone from the Box, travelCancel
  Back --> Home: tap the suitcase, banner, takeTravelResult
```

**UI.** `openTravel` (`TamaPoke.ino:11516`) opens `PANEL_TRAVEL`. A running trip shows a countdown and a log
(`travelEvent`) and cannot be cancelled. The returned pet is found by `trvBackSlot` (`:11814`); the banner is
`drawReturnBanner` (`:11829`).

---

## 13. Persistence and offline catch-up

- **NVS namespace `"tamapoke"`** holds one key per field, not a single struct. See `Pet::save` (`pet.cpp:3209`) and
  `Pet::load` (`:3672`) for the full list. Common keys:
  - Needs: `full`, `joy`, `ene`, `poop`, `poopA` (slot 0's poop stamps, v3.1; missing = fresh). `hyg` is still written (100) but ignored.
  - Growth and time: `age`, `grow`, `seen`.
  - Care: `bond`, `strk`.
  - Items and gifts: `bpack`, `bpk2` (v3.2 berries), `bpk3` (v3.14 Lure, v3.33 Energy Drink and later items), `gifts`.
  - Favourite berry known: `fk` for slot 0 (v3.2; the old `bk` is ignored); `REC_FAV6` in the record for slot 1 and the Box.
  - Progress: `dexr2`/`dexs2` (v4.0, the Pokédex), `bdg`, `bdg2` (backlog #7, hard badges; missing = 0).
  - Stage day: `stD`, `stM` (normal) and `stH` (backlog #7, hard; missing = 0, nothing paid today).
  - **Pokédex (v4.0):** `dexr2` (registered) and `dexs2` (shiny registered), one bit per species, `DEX_BYTES`
    = `(DEX_COUNT + 8) / 8` = 49 B each (`pet.h`; a save size, so not in `tuning.h`). They replace the 19-byte
    `dexreg`/`dexsh` (151 bits). `loadDexBits` (`pet.cpp`): a new key wins; without it the old blob's 151 bits are
    copied (bit 152 of the old last byte cleared, bits past `DEX_COUNT` masked). If an old key exists at all,
    `saveDexBits` runs at once: it writes `dexs2` then `dexr2` and removes each old key only after its new one was
    written, so a power cut leaves both and the new one wins next boot. Each pair migrates on its own. A fresh
    save writes nothing here until its first `save()`. `save()` writes only the new keys (where `dexreg` was).
    A `dexr2` longer than `DEX_BYTES` (a later firmware with more species) is read cut down. A key that exists but
    reads short or fails sets `dexKeep[k]`: `saveDexBits` then leaves that key alone for the session, so a read
    error cannot overwrite the stored Pokédex with zeros.
  - Coins and yard: `cn`, `ybg`, `ybgO2` (migrated from `ybgO`).
  - Pals perks (v3.22): `pal`, one `PalSave` blob (`pal_perks.h`, 23 B: `ver`, per home slot
    `{uid u32, day u32, playsPaid u8, cheersPaid u8}`, CRC-16), written right after `upg`, only when it changed
    (`savePal`, copy in `palSaved`; an all-zero state with nothing written yet is not written either). A failed write
    sets `pendingSave` and the save carries on. Missing, another version or bad CRC = nothing paid today (no migration).
  - Furniture by tap (gym sessions): `gyms`, one `GymsSave` blob (`furn_use.h`, 41 B: `ver`, per home slot
    `{uid u32, endEpoch u32, lastTick u32, state u8, hours u8, gained[3] u8, eneAcc u8, why u8}`, CRC-16), written
    first thing in `save()`, before the pets' stats and ENE (slot 0 keys and `hm1`): a power cut in between loses the
    last tick's points, never pays them twice. Only when it changed (`saveGyms` `pet.cpp:2320`, copy in `gymsSaved`; not created while there
    has never been a session). A failed write sets `pendingSave`. Missing, another version, bad CRC or a bad state =
    no session (nothing to migrate: `upg`, `hm1` and `PetRecord` are untouched). The toy wait is RAM-only.
  - Energy Drink (v3.33): `edrk`, one `DrinkSave` blob (`drink.h`, 19 B: `ver`, per home slot `{uid u32, start u32}`,
    CRC-16), written in `save()` right after `gyms` and before the Backpack and the pets' ENE: a power cut in between
    leaves the drink active with the can not yet spent (one too many), never a spent can with no effect. Only when it
    changed (`saveDrink`, copy in `drinkSaved`; not created while no drink was ever taken). Missing (an older save),
    another version or bad CRC = no drink active; nothing to migrate (no existing blob changed size; the count is
    `bpk3`'s 2nd byte, which older saves hold as 0). The slow phase's remainder `drinkAcc` is RAM-only (a reboot loses
    at most 2/3 of a point). A finished drink stays written as an old start time until the next drink, Box move or death.
  - Home upgrades (v3.20): `upg`, one `UpgSave` blob (`upgrade.h`, 30 B: `ver`, 3 tiers, per home slot
    `{uid u32, day u32, gymGains u8, toyPlays u8, sleptMin u16}`, CRC-16). Written after `cn`, the backpack and `ybgO`/`ybg` (so a purchase is never free), only when
    it changed (`saveUpg`, copy in `upgSaved`); a failed write sets `pendingSave` and the save carries on (the next one retries).
    Missing, another version, bad CRC or a tier > 3 = nothing owned (no migration: a new save is expected). The
    gym's minute counter `gymMin` is RAM-only.
  - Systems: `trv`, `trvR`, `enc`, `souv2` (v3.15, u64; replaces the u32 `souv`, migrated on load), `souvD`, `team`, `cegg4`.
  - Known eggs (v4.17, §5): `cegg4` = `[n, (dex int16 LE, shiny u8, origin u8) × KEGG_MAX]`, 121 B (`CEGG4_LEN`),
    the whole list. Two **mirrors** for older firmware, written by `kegBlobs`/`saveKnownEggs` in this order, before
    `cegg4`: `cegg2` (v4.0-v4.13 format, `[n, (dex int16 LE, shiny) × CAP_EGG_MAX]`, 13 B) = the first ≤4 capture
    entries among the first `CEGG3_N` 9; `cegg3` (v4.14-v4.16 format, `[n, (dex, shiny, origin) × CEGG3_N]`, 37 B)
    = the first 9 entries. Together they are exactly what a v4.16 would save for that 9-entry list. Their `n` byte
    carries `CEGG_MIRROR` (0x80) on top of the count: older loaders stop at 4 / 9 entries anyway, and rewrite the
    byte without the mark, which is how this firmware tells "written by me" from "written later by older firmware".
    `cegg` (dex in one byte) is removed after a successful write.
  - `loadKnownEggs` (v4.17): `cegg4` wins. A mirror **with** the mark is ignored (a cut between it and `cegg4`: the
    list is the one from before that save, as if the cut came before the list writes) and rewritten. A mirror
    **without** the mark was written after us by older firmware (downgrade round trip), and is newer for the part
    of the list that firmware could see: an unmarked `cegg3` replaces the first 9 entries and the rest of `cegg4`
    (mystery eggs to it) follows; an unmarked `cegg2` swaps the capture entries it could see (the first ≤4 among the
    first 9, or among the unmarked `cegg3`'s entries) for its own, in order (fewer: the last of those go; more: extras
    at the end), heirs and later capture entries stay. Note: a v4.14-v4.16 round trip keeps at most 4 capture eggs
    known within the first 9 entries (its own `kegFit`), the extras become mystery eggs. Known window: a cut during
    the boot rewrite after such a merge (mirrors written, `cegg4` not yet) loses the merge, so the next boot uses the
    old `cegg4` (an egg opened on the older firmware can show as known again; egg count is right). Writing `cegg4`
    first would apply the merge twice, which is worse. Without `cegg4` (a v4.14-v4.16
    save, or a cut in its first migration) `cegg3` loads (any mark) plus the unmarked-`cegg2` check; without it,
    `cegg2` or the older `cegg` load as `EGO_CAP`. Entries with a species outside 1–`DEX_COUNT` or an unknown origin
    are skipped. Then `kegFit`, and if the stored blobs are not what `saveKnownEggs` would write now (migration,
    merge, stale mirrors) all three are rewritten. A new game with none of the keys writes nothing here. Tests:
    `test_eggs2.cpp` (migration from `cegg3`/`cegg2`, cut sweeps for a capture and a removal with a 12-egg list,
    v4.16 and v4.13 round trips, the mirror bytes).
  - Write order (v4.14): `save()` writes `bpack` before the list (an egg added to the Backpack: a cut leaves
    an egg without its species), except when a known egg left the Backpack since the last save (`kegOut`, set by
    `bagEggOut`): then the list goes first, right before `bpack`, so a cut leaves one extra mystery egg instead of
    trimming a known egg that stayed.
  - Home eggs: `ecap` (slot 0's egg is a capture egg), `eheir` (v4.14, slot 0's egg is an heir egg; ignored on load
    when slot 0 holds no egg and no incubator egg, e.g. older firmware hatched it); slot 1 keeps both as
    `HRF_EGG_CAP` / `HRF_EGG_HEIR` in `hm1`.
  - Box: `box0-5`, `boxT`, `boxTs` (v3.0), `eggH`, `vac`, `boxE` (v4.16: an egg move in progress, §6).
  - Home slot 1 (v3.0): `hm1`, one `HomeRec` blob (`homerec.h`, 97 B, version + CRC): kind (vacant/egg/pet), the
    `PetRecord`, egg/incubator fields, cake, dying and night state, `careDay`, poop stamps. Missing or invalid =
    slot 1 vacant. Slot 0's first-care day is `pcd` (missing = `lastCareDay`).
  - Identity and versions: `uid` (written last), `init`, `gcv`.
  - Kept outside `Pet`: `bri` (brightness), `vol` and `snd` (audio), `lang`.
- **Save cadence.**
  - User actions call `save()` at once (`persist(true)`).
  - Ticks, steps and IMU events only set `pendingSave`, plus a periodic mark every 5 ticks.
  - The loop calls `flushSave()` **only when the screen is dim or off, or the pet sleeps**, because an NVS write
    freezes both cores for about 1 s.
  - `lastSeenEpoch` is stamped into RAM every 30 s and saved with the next write.
- **Migrations.**
  - A new game writes `gcv` before `init`.
  - `migrateGrowthCurve` is staged through `gmig`.
  - The one-shot flags `rvg` (3 Revives) and `ballg` (3 Poké Balls) are written after the data, so a power cut
    re-runs them.
  - Old saves without a `uid` get one.
  - Player medals `pm`: v1 → recount keeping paid tiers; v2 → `pmFromV2` copies it whole, written as v3 by the
    next `save()` (backlog #7, §4 player medals).
  - Hard gyms (backlog #7): `bdg2` and `stH` are new keys read as 0 when missing; nothing to migrate.
- **Offline catch-up** (`Pet::syncClock`, `pet.cpp:276`, called once from `setup`). Minutes off = (RTC − `seen`)/60.
  - Travel and encounters are checked first.
  - The Revive window keeps counting.
  - It is skipped if under 2 min, ending or dying, starter pick or vacant. The cap is 14 days.
  - It replays minute by minute: age, the egg timer, growth, `nightMinute` at that minute's hour, and sleep drain or
    awake drain (the same beats as live, hungry JOY drain included) with **floors of 16** (`OFFLINE_FLOOR`, v3.11:
    above the need alarm's 15)
  - One poop per 240 awake minutes, made inside the replay so its stamp is right; the stale-poop JOY drain runs
    there too, with the same floor (v3.1).
  - Home upgrades (v3.20): the bed's ENE and morning bonus come through `sleepMinute`/`nightMinute`; the gym and
    toy run in the awake branch through `homeMinute(h, day of that minute, false)`. Offline minutes push no
    events.
  - Gym sessions: `gymSessMinute(that minute's epoch)` after `nightMinute`, so the ticks land at their real time and
    a pet put to bed by the replay stops training then.
  - Energy Drink (v3.33): the awake drain and the gym use that minute's epoch in `eneDrop`, so a replay crossing the
    drink's phases costs what it would have live.
  - **Not applied offline:** evolution (left ready for the user), slip-ups, neglect, death, weight burn and the
    12 h DEF bonus.

---

## 14. Power, screen, celebrations, audio

- **Idle ladder** (`power.h` `dimStageFor` `:54`): at `POWER_DIM1_MS` 4.5 min the screen dims (DIM_LOW); at `POWER_DIM2_MS` 5 min the **screensaver**
  starts (v4.1: it was 90 s / 2 min; both numbers live in `tuning.h`). `renderScreensaver` draws both home pets side by side (slot 0 left, placed by their real sprite widths: `saverPairScale` / `saverPairX` in `burnin.h`, x2 or x1 if the pair does not fit in `2 * SAVER_PAIR_HALF_W`; a lone pet is centred; an egg or a sleeping pet keeps its own picture, `saverDrawSlot`), the clock, today's walked steps (`S_SAVER_STEPS_FMT`, `walkStepsToday`) and, v4.10, the coin balance under them (v4.12: a half-bright coin icon (`SAVER_COINS_ICON_R` 12) and the number, size 3, same dim grey `0x8410`, centred together; no word; `SAVER_COINS_*` in `burnin.h`, the last line of the block) on a Lissajous path (`saverPos`, `SAVER_RX/RY` 40/36, so the whole block stays inside the round frame; `test_burnin.cpp` checks every corner, coins line included). Face-down drops the brightness to 8, with no saver.
- **Extra battery savings** (`BOARD_BATTERY_SAVER` in each board header, `PowerCtx.saver`; the 1.75C since v4.38,
  the 2.16 since v4.44, so both): auto screen-off, panel / touch / codec power-down, light sleep and amplifier off
  after 60 s, 80 MHz idle and the PWR wake pin. On the 2.16 USER also wakes an auto-off screen.
- **Auto screen-off** (`autoOffActive`, `power.h`): off USB and with no link open, the screen goes dark after
  `POWER_OFF_MS` (15 min untouched), or `POWER_OFF_ASLEEP_MS` (7 min) with the home pets asleep. Unlike PWR off
  (`screenOff`), a touch, BOOT, USER, a shake or PWR wakes it (the first touch only wakes). On USB the saver stays.
- **Dark screen** (`screenDark`: PWR or auto): brightness 0 also puts the panel in sleep-in (`displayOff`, back with
  `displayOn`, `updateBrightness`). With PWR off the touch chip sleeps too (`touch.sleep`, woken by `touch.reset`).
- **Brightness** (`brightnessFor` `:98`): the user level (4 levels, USER key) is the ceiling. On battery it is
  capped at 100 below 20 % and at 60 below 10 %.
- **Frame interval** (`frameIntervalMs` `:114`), checked top to bottom, first match wins:

  | State | Interval |
  |---|---|
  | Screen dark (PWR or auto) | 0 (no frames) |
  | A game or battle open | `GAME_FRAME_MS` 60 ms (v3.23, was 85; `tuning.h`; never doubled). Game physics runs on real time: `gametime.h` scales the per-frame bits by `dt / GAME_PHYS_REF_MS` (85) |
  | Saver, idle 5 min (`DIM_OFF`, `POWER_DIM2_MS`) | 1000 ms |
  | Pet asleep and idle 60 s (`POWER_CALM_MS`) | 500 ms |
  | Dimmed, idle 4.5 min (`DIM_LOW`, `POWER_DIM1_MS`) | 250 ms |
  | Idle 60 s (`POWER_CALM_MS`) | 150 ms |
  | Default | 100 ms |
  | Low battery | the above doubled (not in a game) |

- **Sleep** (`idleWait`, `lightSleepAllowed`): off USB, the CPU light-sleeps between frames from
  `POWER_CALM_MS` (60 s) untouched (not with a game open until the saver) and whenever PWR turned the screen off.
  Each sleep lasts to the next frame, at most `POWER_SLEEP_MS` (200 ms) lit or `POWER_SLEEP_DARK_MS` (1 s) dark.
  The PWR key (`BOARD_BTN_PWR_SENSE`) wakes it; touch, BOOT and USER too unless PWR turned the screen off. No sleep
  while a sound plays or a finger is down. Deep sleep is only the 1.75C's PWR 4 s soft off.
- **CPU clock:** `CPU_FAST_MHZ` (240) to draw, in games and with the link open; `CPU_IDLE_MHZ` (80) otherwise
  (`cpuIdleMhz`). APB stays at 80 MHz, so the buses don't change.
- **Burn-in** (`burnin.h`): the whole canvas orbits over 9 positions, 4 px apart, moving every 3 min. On the 1.75C
  (no margin around the canvas) a shifted canvas hangs off one edge. A vertical shift sends only the rows on the
  panel. A horizontal one goes out as one full-width window (`RoundCanvas::sendShifted`, `round_display.h`):
  `TpQspi::writeShiftedRows` (`qspi_fast.h`) moves each row inside the window while it byte-swaps it into the DMA
  buffers (`rowShiftSwap`, `rowshift.h`), so it costs the same as no shift (the library's clipped send went row
  by row: 53 ms against 25 on the board). The uncovered strip is sent black in every frame, and
  `RoundCanvas::forBands` paints it black once after the move.
- **Full-screen yard** (v2.5, `TP_FULL_YARD` in `ui_frame.h`, on when the panel is bigger than the 466 canvas). The
  yard home and the map picker call `yardShowFull()`, which hands `yardBg` to `RoundCanvas::showUnder` for that one
  flush. The round mask then copies the map into the canvas corners and blends the edge into it
  (`RoundMask::apply(fb, under, stride)`, `blend565`), so whatever was drawn is still cut at the same circle.
  The panel border (the bands around the canvas) is painted from the same map, following the orbit, and is only
  sent again when the map key, the tint or the canvas position changes; any other screen gets it black again.
  Serial `YARDFULL 0|1` switches it at runtime. On a round 466 panel (the 1.75) it is a no-op.
- **Celebrations** (`fx.h`):
  - `FxQueue fxq` shows level-up, player medal (v3.4: tier + coins; medal news leave 2 slots free for other
    events), streak milestone and walk goal one at a time, only when the screen is
    visible, and merges consecutive level-ups.
  - `FxOverlays fxo` draws the small "+N", heart, "ATK +3", deny shake and similar.
  - `FxWatch` watchers detect changes from any source.
  - Code: `fxCollect` (`TamaPoke.ino:6057`) every loop, `fxFrame` (`:6154`), `drawFxBanner` (`:6323`),
    `drawFxOverlays` (`:6582`).
- **Audio** (`audio.h`): `sfxPlay(Sfx)` queues a non-blocking sound to a FreeRTOS task on core 0. Ids include TAP,
  EAT, HATCH, EVOLVE, LEVELUP, MEDAL, DENY, BATTLE, HIT, WIN, LOSE, MORNING, WILD, …. There are 4 volume levels
  including off (`volume.h`, NVS `"vol"`). Since v3.34 sleep doesn't mute it: sounds play with both home pets asleep (v4.6: `amplifierWanted` no longer checks `sleeping`, so the amp is on and short beeps are not lost). The
  amplifier (NS4150B) is only switched off while idle (`audioSetIdle`, `amplifierWanted`: off USB after 60 s
  untouched) or at volume 0. `AUDIO_OFF_AFTER_MS` after going idle and quiet, the ES8311 and I2S are shut down too
  (`codecSleep`, `audio.cpp`); the next sound, or a touch, brings them back (`codecWake`). The wild-encounter
  chirp (`SFX_WILD`) still waits until a home pet is awake (`loop()`, `!pet.homeAsleep()`).
- **Need alarm (v3.11).** `NeedAlarm` / `needCritical` (`fx.h`), called in `loop()` after `fxCollect`: while any
  awake, hatched home pet that isn't ending or `neglected()` has `lowestStat() <= NEED_ALARM_AT` (15), `SFX_NEED`
  (two low beeps) plays every `NEED_ALARM_EVERY_MS` (2 s), also with the screen off (which blocks light sleep while it
  runs). `pet.nightHold` (game, battle, encounter, evolution, Box move) pauses it. `OFFLINE_FLOOR` (16) stays above
  the threshold, so a boot after time off doesn't start it. `SFX_ALERT` (three beeps) still marks a need hitting 0.

---

## 15. Data pipeline, sprites, i18n

```mermaid
flowchart LR
  DD["tools/dex_data.py (species, types, evolutions, rarity)"] --> GD["tools/gen_dex.py"]
  DS["tools/dex_stats.py (base stats)"] --> GD
  DN["tools/dex_names.py (from gen_names.py)"] --> GD
  GD --> DH[("dex.h, generated")]
  SP["tools/sprites.py"] -- emit --> SH[("species.h, generated: icons, fallback sprites")]
  SV["tools/souvenirs.py"] -- emit --> SI[("souvenir_icons.h")]
  DH --> FW["firmware"]
  SH --> FW
  SI --> FW
  PMD["PMD SpriteCollab"] -- pack_pmd.py --> MONS["tools/sdcard/mons/pNNN.bin, psNNN.bin"]
  MONS -- make_thumbs.py --> TH["thumbs.bin"]
  YM["tools/yard/maps"] -- pack_yard.py --> YB["/yard/NN.bin"]
  MONS -- "send_sd.py (serial PUT)" --> BOARD[("board SD")]
  TH -- send_sd.py --> BOARD
  YB -- "send_sd.py --yard" --> BOARD
  MONS -- pack_bundle.py --> PAK["web/sprites-kanto/johto/hoenn.pak + sprites.json"]
  PMD -- "check_sprites.py --emit" --> NA[("noart.h, generated")]
  NA --> FW
```

- **Species data.** Edit the Python sources, then run `python3 tools/gen_dex.py` and commit the regenerated `dex.h`
  with them. **Never hand-edit `dex.h` or `species.h`**: CI's `generated` job fails on any diff.
  - `DEX_TBL[DEX_COUNT + 1]` (1–386 since v4.0) holds the name, evolution (`uint16_t`), level, rarity, base
    stats, types, biome and base form (`int16_t`). `DEX_COUNT` is `len(DEX)`. `EEVEE_EVOS` lists Eevee's branches
    and `TYPE_CHART` the type chart (from `tools/dex_chart.py`).
  - **152–386 (v4.0)** were imported from the DylanPDao/TamaPoke fork (MIT) by `tools/import_gen23.py CLONE`
    (`uv run python -I`; kept for provenance, re-running it rewrites the same marked blocks). It also set the
    current typings and the cross-gen links in the gen 1 rows: Golbat→Crobat, Onix→Steelix, Scyther→Scizor,
    Seadra→Kingdra, Chansey→Blissey, Porygon→Porygon2, and the babies (Pichu, Cleffa, Igglybuff, Tyrogue,
    Smoochum, Elekid, Magby, Azurill, Wynaut) grow into their later forms. Evolutions past 386 are dropped
    (Magneton, Togetic and friends are final); branching lines keep one branch (Gardevoir, Glalie, Silcoon;
    Slowpoke stays →Slowbro, and Slowking, Politoed, Bellossom, Hitmontop and Cascoon are standalone bases).
  - `tools/gen_names.py` (PokéAPI) writes the FR/DE/JA/KO names of the whole dex to `tools/dex_names.py`.
  - `dexName()` returns the localised name.
  - Starters are `STARTER_DEX = {1,4,7}` (`TamaPoke.ino:321`).
- **Sprites** (`sdmon.cpp`). Species and their shinies are loaded from the SD into PSRAM (`PmdMon::load(int16_t)`,
  v4.0: no `uint8_t` cast, so ids past 255 load; the gen 2/3 sprite files and a 386-entry `thumbs.bin` come with
  the SD content: `tools/pack_pmd.py`, `make_thumbs.py` and `check_sprites.py` cover 1..`DEX_COUNT`).
  - `PmdMon` is the TPK2 multi-action sprite (`PMD_IDLE, WALKL, WALKR, SLEEP, EAT, HURT, ATTACK, POSE, HOP, NOD,
    BREATH, SIT, WALKU, WALKD`; ids are append-only).
  - `SdThumbs` holds the 40×40 thumbnails (`thumbs.bin`, one entry per species 1..`DEX_COUNT`; offset 0 = no sprite,
    `SdThumbs::get` returns null and the gallery draws the number cell).
  - All 386 species (Gen 1–3, normal + shiny, about 116 MB) are packed by `pack_pmd.py` (`152-251` or `--gen N`
    for a range; the range comes from `dex_data.DEX`, no literal). Loading them over serial `PUT` takes 100+ min,
    so the normal path is copying `tools/sdcard/mons/` onto the card with a reader (README, "Generate and load the
    sprites yourself").
  - **The 1.75C flash set.** The AMOLED-1.75C has no SD; its 25.9 MB `ffat` partition holds the normal sprites of
    the species in `tools/flash_set.txt` (default Kanto 1–151, 22.3 MB), `thumbs.bin`, `/mons/flashset.bin` and the 18 yard maps, no
    shiny files (`PmdMon::load` falls back from `psNNN` to `pNNN`). `uv run tools/pick_pets.py` opens a local browser UI to toggle
    any Gen 1–3 mix within the live 8 KiB cluster budget (~24.1 MiB for sprites), write `tools/flash_set.txt`, and build/flash the
    image. `uv run tools/flash_image.py --emit` writes the compiled-in default `flashset.h` (bitmap + `#include "flashset_rt.h"`);
    `uv run tools/flash_image.py [--flash]` stages the files plus `/mons/flashset.bin` (`"TPFS"` + `dexCount` + `speciesCount` + bitset,
    57 bytes) in `.pio/flashfs/`, builds the FAT volume (`tools/fat_build.py` under PlatformIO's Python, 8 KB clusters, every
    file read back), wraps it in ESP-IDF's wear-levelling layout (`wl_wrap`: dummy sector, volume, two 26-sector
    states, config, CRCs as `WL_Flash.cpp`), checks it fits and writes it with esptool after reading the chip's
    flash size. Not `pio run -t buildfs`: pioarduino's builder reserves 1-sector states, right only up to ~1 MB.
    `sdBegin` runs before `pet.begin()`, mounts without formatting first, and calls `sdLoadFlashSet()` (`sdmon.cpp`) to load
    `/mons/flashset.bin` into RAM (`flashset_rt.h`, falling back to `flashset.h` if absent/invalid; also reloaded on `sdDirty` in
    `ensureMon`), so swapping the pet roster only needs flashing the `ffat` image without rebuilding the firmware.
    If mounting fails `sdBegin` prints `FFat mount failed - formatting` and
    formats, so the image has to be written again. On that board `noart.h` ANDs `flashSetHas` into `speciesHasArt`, so every
    draw that already skipped species without art (eggs, wild, travel eggs, branch choice) skips them, and
    `artset.h` covers the rest: `dexBoardEvoOptions` / `dexBoardFinal` (no evolution into a species that has no
    file), `dexBoardBase` (capture, death and capture-preview eggs start at the first form on the board: Pikachu,
    not Pichu), `dexBoardRarity` (that first form takes its base's rarity, so Pikachu, Clefairy and Jigglypuff
    hatch as commons and Hitmonlee/Hitmonchan/Jynx/Electabuzz/Magmar as rares). `stage.h` drops off-board pool
    species (`stageBoardPool`) and swaps off-board bosses (`stageBossDex`, `STAGE_BOSS_ALT`: Blaziken → Arcanine,
    Gardevoir → Alakazam, Aggron → Rhydon, Tyranitar → Gengar, Salamence → Dragonite). A pool left with fewer than
    `HARD_FOES - 1` species takes the on-board ones of `STAGE_POOL_ALT` (Kanto: Hierro, Sombra and Ciudadela get
    6/6/5 themed Kanto minions), and with none at all, on-board species of the stage's types
    (`boardThemeSpecies`, `artset.h`, no legendaries or encounter exclusives). The starter screen shows only
    generations whose starters are on the board (`starterGensOnBoard`, `dexpage.h`; Kanto only, no pills); a set
    without them gets substitutes from `starterDex` (a common of the same type, else any common). The Pokédex
    counter's total is `boardSpeciesCount()` (151). Serial-forced species (`SPEC`, `ENC <dex>`, `KEGG`) are not filtered. On the 2.16 every `dexBoard*`
    returns what `dex.h` says (`test_flashset.cpp` pins it); the 1.75C checks run in `build/tamapoke_tests_175c`.
  - **`noart.h`** (generated by `tools/check_sprites.py --emit`, one HEAD per species on SpriteCollab's
    `AnimData.xml`): `NO_ART[]` and `speciesHasArt()`. Those species keep their dex numbers but are skipped by
    `pickEggSpecies` (`pet.cpp`), `encLineWeight` / `encPickBase` exclusives (`encounter.h`), and the Eevee branch
    choice (`evolve()`, `evolveForLevel` in `battle.h`). A line that evolves into one still evolves. Today SpriteCollab
    covers all of 1..386, so `NO_ART_COUNT` is 0; the test `las_especies_sin_arte_no_salen_de_huevos_ni_de_salvajes`
    guards it if the list grows.
  - **Web bundle.** `tools/pack_bundle.py` writes one pak per generation (`web/sprites-kanto.pak`, `-johto`, `-hoenn`;
    each under GitHub's 100 MB limit, with `thumbs.bin` in all three) and `web/sprites.json`; `web/index.html` lets
    the player tick generations and PUTs each pak in sequence (files already sent are skipped by name+size).
  - `ensureMon()` (`TamaPoke.ino:881`) reloads the sprite when the species, the shiny flag or the SD contents change.
- **Sprites drawn in code** (`tools/sprites.py` → `species.h`, `python3 tools/sprites.py emit`). One global
  single-char `PALETTE`; `validate()` rejects unknown chars and non-square sprites. Besides the 9 fallback species,
  they are the 16×16 icons (`ICON_*`, `BADGE_*`, gift, star) and the 32×32 yard things: `EGG`, `POOP`, `HEART`,
  `WILD_BUSH/ROCK/SAND` and (v3.20) the home furniture `BED1-3` (straw, cushion, royal), `GYM1-3` (log weights,
  dumbbell + punching bag, full training set) and `TOY1-3` (rubber ball, ball + tug rope, swing set), drawn at scale 2 in the
  yard (§7). Their palette chars `h H a j J x X e` were added for them.
  - **PALS emotes (v3.22).** 16×16 icons `ICON_NOTE`, `ICON_DOTS`, `ICON_POUT`, `ICON_GRUMPY`, `ICON_SPARK` (with
    `SPR_HEART` and the drawn "!" they are the `PalEmote` set) and 8×8 white type particles `PART_FLAME`,
    `PART_DROP`, `PART_LEAF`, `PART_BOLT`, `PART_STAR` (palette char `z`, light grey) that the yard tints with
    `drawMapTint`. `pal_fx.h` (pure, tests `test_pal_fx.cpp`) maps emote to sprite (`palEmoteSprite`), type to
    particle (`palParticleOf`, `palParticleSprite`), species to tint (`palTypeTint`, first type colour from
    `eggcolor.h`) and holds the motion (`palFloat` rise + blink-out, `palBurst` fan); `species.h` is host-safe.
- **i18n.** `i18n.h` has `enum Lang` (ES, EN, FR, DE, IT, PT, JA, KO) and `enum StrId`; `i18n.cpp` has
  `STRINGS[LANG_COUNT][STR_COUNT]`, with one block per language in the same order.
  - **To add a string:** add an `S_xxx` before `STR_COUNT`, add an entry at the same position in all 8 rows, then
    run `python3 tools/test_i18n_formats.py`. A short row compiles but crashes at runtime. Only EN and ES need care
    (CLAUDE.md).
  - **Latin-script text** uses single-byte CP437 octal escapes, not UTF-8, because centring uses `strlen*6`.
  - **JA and KO** use UTF-8 with U8g2 fonts (`applyLangFont` `TamaPoke.ino:3533`).

---

## 16. Serial debug commands

These are typed at 115200 baud and handled by `handleSerial()` (`TamaPoke.ino:1333`). `sdSerialCommand`
(`sdmon.cpp:345`) is tried first for `PUT`, `LS` and `SDINFO`. Every command answers `DONE`. They are the fastest way
to test on the board: `~/.platformio/penv/bin/python tools/board.py cmd STATS ...` sends them without restarting it
(skill `tamapoke-board-test`).

| Area | Commands |
|---|---|
| Pet state | `STATS` (full dump), `SPEC n`, `LVL n`, `AGE m` (4320 = farewell ready: `farewell=` in its reply is `canFarewellNow`, asleep included), `SHINY`, `NICK s`, `NEED i v` (0 food, 2 joy, 3 ene; 1 answers "hygiene removed"), `POOP`, `CAREDAY`, `REG`, `FEED f` (v3.2: 0 plain, 1-6 berries, 7 cake, 8 golden; STATS shows `berries=` and `fav0/fav1`) |
| Medals and USER page (v3.4) | `MEDALS` (every medal: value, tier, next threshold; counted bits per pet), `MEDAL i v` (set a pet or event medal's counter and pay), `USER [0-3]` (open the USER page) |
| Eggs | `HATCH`, `EGGD <dex>` (home egg's species, for its colour), `EGGT [min]`, `EGGS` (simulate 20 rolls, then the Backpack's known eggs as `egg i cap\|heir dex shiny` and `mystery N (bag M)`), `EGG [n]`, `KEGG <dex> <cap\|heir>` (v4.14: add a known egg to the Backpack, up to `EGG_MAX`; prints the list), `EGGPICK <i\|M>` (v4.14: hatch known egg i, or a mystery one, into the first vacant home slot (v4.15: the focus never stays on a vacant one); other arguments print the usage; logs `EGGPICK slot= pick= hatched\|refused`). The picker logs `EGGPICK open slot= pages=` / `EGGPICK close`; `EGGDEL <i\|M>` (v4.45: delete known egg i, or a mystery one, without the dialog; logs `EGGDEL pick= deleted\|refused`; the dialog logs `EGGDEL ask pick=`) |
| Endings | `BYE` (forces a farewell), `RELEASE` (a farewell if the pet is ready, v3.27), `ABANDON` (needs to 0), `NEGLECT m`, `DYING m`, `DIE`, `REVIVES [n]` |
| Time | `TIME [epoch]` (RTC + pet; on the 1.75C `TIME` also prints `boot reset= wake= clock=`: `esp_reset_reason`, the wake cause, the clock at boot), `RTCSET epoch` (RTC only, simulates time off), `RTCCAL [n]` (2.16: read or set the PCF85063 Offset register, -64..63, 4.34 ppm a step, positive slows a fast clock; kept in NVS `"rtccal"` and reapplied by `rtcBegin`; also prints `ctrl1`), `NIGHT`, `OFF [s]` (1.75C: the PWR 4 s soft off, on again by holding PWR 2 s; `s` = also wake by timer after s seconds) |
| Home slots (v3.0) | `FOCUS n` (the home pet the other commands act on); `STATS`, `BOX` and `EGGS` show both slots |
| Box | `BOX` (v4.16: egg slots as `boxk egg <dex\|?> <cap\|heir\|mystery> <min left> uid= shiny= taps= shake= stored=`), `STORE k [s]` (default: focused, or the other slot when only it can be stored; v4.16: a yard egg too), `WAKE k [s]` (default: first vacant, then an egg, then focused; a Box egg only into a vacant slot), `EGGBOX <i\|M> <k>` (v4.16: Backpack egg i, or a mystery one, into Box slot k; logs `EGGBOX box= pick= stored\|refused`), `BOXCAP n` (v4.20: set owned Box slots 4..30), `BOXFILL`, `BOXCLR k`, `NVS` |
| Games | `BALL [n]`, `BAG [points]` / `BAG?` (swinging bag at that speed), `COMBO [round]` / `COMBO?` (combos from that round; `COMBO?` prints the series, 0 left 1 right 2 uppercut), `GUARD [n]` / `GUARD?` (v4.11: GUARD from shot n, so its sectors, flight and gap; `GUARD?` prints time, shot, sectors, flight/gap, next spawn, lives, score, blocks, perfects, whiffs, combo, the shield and each live shot with its angle and ms to impact; `TAP x y` raises the arc, without the touch guard), `DASH? / DASH [s] / STEER deg\|OFF`, `ZEN? / ZEN [s] / HOLD 1\|0\|OFF` (`ZEN?` prints `def=` for the live DEF; `BAG`/`COMBO`/`GUARD`/`DASH`/`ZEN`/`BALL` here pay nothing); `STATS` prints the records as `rec ball= bag= combo= zen= guard= dash= oldbag=` |
| Battles | `BATTLE`, `STAGE n` (1-16; 9-16 = hard gyms, open even if locked), `STAGEDAY` (re-arm today's boss rewards, normal and hard), `BADGES mask` (normal), `BADGES2 mask` (hard); both print `badges= badges2= hoy= hoyH=` |
| Encounters | `ENC?`, `ENC [dex]`, `ENCEND`, `BALLS n`, `LURE` (use one and open the encounter), `LURE n` (set the count) |
| Energy Drink (v3.33) | `DRINK` (use one on the focused pet through `bagUseOn`; prints `drink: why=` (`DRW_*`) and `ITEM 17 slot=s used\|refused`), `DRINK n` (set the count, 0-30). Both, and `STATS`, print `drinks=` and per slot `drink slotS uid= start= phase=none\|full\|slow phaseLeft=Nmin left=Nmin acc= why=`; a refused Backpack tap logs `DRINK refused (why0/why1)` |
| Home upgrades (v3.20) | `UPG` (the 3 tiers and each slot's counters: uid, day, gym, toy, slept, gymMin; also the gym sessions), `UPG <line> <tier>` (0 bed, 1 gym, 2 toy; sets the tier, saved with the next flush) |
| Furniture by tap | `GYMS` (each slot's session: state, on, uid, hours, minutes left, points per stat, ENE remainder, end reason, and whether one could start now), `GYMS <slot> <h>` (start a session with the same checks; prints `GYMS start ... -> ok\|cap\|tired\|asleep…`), `GYMS stop <slot>`, `TOYP <slot>` (play with the toy: `TOY tap slot=s -> ok\|wait… joy=N`); in the hour chooser `PICK 0-2` picks a card; taps print `FURN tap gym\|toy`, `FURN deny slot=s <reason>`, `GYMS summary …` |
| Pals perks (v3.22) | `PALC` (each slot's uid, day, plays and cheers paid out of the daily caps, and the Playmates count), `PALC seen` (calls `palSceneSeen()`, +1 Playmates) |
| Pals scenes (v3.22) | `PAL` (director state: scene, phase, roles, watched time, seconds to the next play slot / squabble / greeting / rest, forced and armed scenes, the last refusal, scenes started, blocker, big & small, each slot's view), `PAL <scene>` (greet chase hop nuzzle toypass escort cheer eggsit sit sleep wait berry bump tug: forced on the next yard frame, ignoring the gaps but not the blockers; prints `PAL start …` or `PAL refused <scene>: <why>`; `berry`/`wait` without food are armed for the next feeding). `PAL` also prints the off-screen queue (`PAL queue n= next= tries=: …`); `PALQ <scene>` pushes a queueable scene (chase hop nuzzle toypass escort cheer eggsit sit bump tug) as if it had come due with the screen off. Logs `PAL start/end/abort`, `PAL perk play\|cheer slot= joy=`, `PAL queued <scene>` (off screen), `PAL queue start/refused/drop` |
| Release (card's last page) | `RELHOLD`: as if the red button had been held full for the focused pet: closes the card and opens the release dialog (then `TAP 168 278` = YES); `RELHOLD refused: vacant\|egg\|evolving\|ending` otherwise |
| Economy and travel | `COINS [n]`, `SHOP`, `BUY id`, `BUYMAP n`, `GIFTS`, `GIFT item`, `TRAVEL [slot map tier]`, `TRAVELT m`, `TRAVELEND`, `SOUV [mask]` (64-bit mask, `0x..` or decimal; printed as `%llX`) |
| Steps and IMU | `STEPS n`, `IMU`, `IMULOG s`, `IMUREC s` (record s seconds, max 300, to `/imurec.bin` on the SD / FFat, for an untethered walk), `IMUREC?` (print it as IMULOG CSV), `SHAKE`, `FACEDOWN [0]` |
| Pet menu (v3.3) | `MENU s` (open the menu for slot s; `MENU` prints the rows with their tap points), `PICK s` (choose in the pet picker); actions print `MENU s food\|care\|…`, `FOOD front …`, `PLAY <game> slot=s`, `ITEM <id> slot=s` |
| Screen and UI | `TAP x y` (simulated touch, mode-aware), `TOUCHLOG 0\|1\|2` (v4.25: a `GESTURE` line per lift, 2 also every read; RAM only, §3 "Input routing"), `BACK`, `PWR`, `SAVER`, `POWER` (light sleeps and time slept since boot, CPU MHz, panel off, codec on, PWR pin level), `GAL`, `BRIGHT [n]`, `ORBIT [n]`, `BIOME [n]`, `YARDBG [n]`, `YARDFULL 0\|1`, `YARDUI [p]`, `HEVT k s a` (v3.20 yard furniture, §7; tiers with `UPG`), `FX name`, `PERF` (scene / yard timings plus `frame game ...` and `frame all ...` lines: n, average and max period, whole `render()`, prep before the panel send, and the send, in us, since the last `PERF`, which resets them; `game` = frames drawn with a minigame / fight open, whose interval is `GAME_FRAME_MS`, 60 ms) |
| Link (ESP-NOW) | `TNAME [name]` (get/set trainer name, `"tname"`), `LINK` (dump radio/session/peers/MAC/seed), `LINKOPEN [battle\|playdate]` (open Link UI), `LINKBOT [battle\|playdate\|decline\|invite\|drop\|off]` (in-memory simulated peer for 1-board tests) |
| System | `HEALTH`, `VOL [n]`, `BEEP`, `WIPE` (factory reset + restart) |
| SD | `PUT path size`, `LS`, `SDINFO` |

---

## 17. Tests and developer workflow

- **Build and flash:** `pio run -e tamapoke [-t upload]`. `pio run -e bringup -t upload` flashes the hardware test.
  The AMOLED-1.75C: `pio run -e tamapoke175c [-t upload]`, then `uv run tools/flash_image.py --flash` for its
  sprites (§1 "Boards", §15).
  Versions are pinned in `platformio.ini` and `.github/workflows/ci.yml`.
- **Tuning:** change the value in `tuning.h`, then run the host tests.
  - Tests that check a mechanism read the value from `tuning.h`, so they keep passing (for example the egg timer,
    the per-minute drain, the encounter odds).
  - A few tests pin a deliberate design promise on purpose, and fail when a change breaks it. Example:
    `night.apagado_toda_la_noche_duerme_y_amanece` checks that a pet put to bed well cared for wakes with every
    need at 50 or more. If one fails, either the change is wrong or the promise changes: then update the test, the
    README's "Game manual" and this guide.
  - Values that set the size of something saved in flash (`GIFT_MAX`, `CAP_EGG_MAX`, `CEGG3_N`, `KEGG_MAX`, `BOXE_LEN`, item ids, the Box record)
    are not in `tuning.h` on purpose: changing them needs a save migration.
- **Host tests:** `./test/run_tests.sh [--asan]`, or `cd test && make [FILTER=name]`.
  - They compile `pet.cpp`, `i18n.cpp` and the pure headers against shims in `test/shim/` (Arduino, an in-memory
    NVS with power-cut simulation, a fake clock), with one `test_*.cpp` per module.
  - **A new pure header or test file must be added to `SOURCES` and the dependency list in `test/Makefile`.**
  - `make run175` (also run by `run_tests.sh`) builds `build/tamapoke_tests_175c` with `-D BOARD_AMOLED_175C` from
    the board-dependent tests only (`test_flashset.cpp`, `test_roundmask.cpp`, `test_burnin.cpp`, plus `pet.cpp`).
  - `test/test_tools.py` checks the tools, regenerates `dex.h` and replays IMU captures.
  - `tools/test_i18n_formats.py` checks the translation tables.
- **Screens on the PC:** `tools/render/render.sh [outdir] [scene…]` compiles the real `.ino` (via `ino2cpp.py`) and
  writes 480×480 PNGs to `.pio/render/screens/`. To render a new screen, add a scene to `tools/render/render.cpp`.
- **CI jobs:** arduino-cli build, PlatformIO build, render, generated-files diff, `ruff check tools/`, host tests
  with ASan, and i18n.
- **Release bump** (skill `tamapoke-release`; `tools/release.py bump X.Y` / `row` / `pointers --fix` / `check` do the
  mechanical parts): `FW_VERSION` (`TamaPoke.ino:81`), `web/manifest.json`, `CHANGELOG.md`, and
  `bash tools/build_web.sh` for `web/firmware/tamapoke.bin` (major updates only). `bump` also moves the version line
  at the top of this guide.
- **Board checks:** `docs/PENDING_TESTS.md` (numbered open checks) and `docs/DEVICE_TESTS.md` (procedures). EN and
  ES only.
- **Other docs:** `docs/NEXT_FEATURES.md` (FX/BOX spec),
  `docs/GAMEPLAY_TUNING.md`, `docs/NEW_GAMES.md`, `docs/FEATURES.md` (steps, motion tricks, link), `docs/AMOLED-2.16.md`
  (port notes), `docs/yard-prototype/DESIGN_YARD_UI.md`.

---

## 18. Gotchas and known doc/code mismatches

**Code gotchas**

1. **New balance numbers go in `tuning.h`,** not as a literal in the code or a `#define` in the module. Keep
   values that size saved data (NVS blobs, item ids) out of it.
2. **`.ino` prototype conversion.** The Arduino/PlatformIO converter puts auto-generated prototypes before struct
   definitions and skips pointer-returning functions. That is why some structs sit at the top of the file
   (`YardBody`), why `encOpen()` is a macro, and why some functions are forward-declared by hand.
3. **Never call `save()` from a tick, IMU or step path.** It freezes the board for about 1 s. Set `pendingSave`
   instead.
4. **`isEgg()` is true for a vacant home.** Check `isVacant()` first.
5. **Item ids and the `PetRecord` layout are save formats.** Only append new items, and bump `PET_RECORD_VER` with a
   migration if the record changes. (v4.16: Box eggs use version 2 with `REC_EGG`; pets stay version 1.)
6. **Box write order matters** (§6). Keep `eggH` before `boxT` and `uid` last in `save()`, and extend the power-cut
   loop in `test_box.cpp` when touching it.
7. **Evolution and farewell never auto-fire,** not even after offline catch-up.
8. **Hour windows differ by feature.** Sleepy and the night floors use 22–09, `nightSleep` starts at 20, face-down
   bedtime uses 20–06, and the night id is anchored at `WAKE_HOUR` (09:00). The RTC is read as local time, with no timezone.
9. **`travelCheck` and `encCheck` run before the tick's early return,** so they advance even when the home is vacant
   or dying.
10. **The daily coin cap applies only to games and repeat stage clears.** First clears, walk goals, step coins
   (`STEP_COIN_EVERY`, v4.8) and trips are uncapped.
11. **`practiceJoy` uses `millis()`,** so it resets on reboot. The daily boss mask uses the calendar day; with no
    clock, "day 0" lasts until the clock is set.
12. **Yard positions are RAM-only** (poops, gifts, egg, food) and are re-scattered on every boot.
13. **`wind.h` belongs to the old side-view scene,** not the v2.0 yard.

**README / comments versus code** (the code is the truth)

None known. The ones found when this guide was written (slip-up cooldown in the README, "7 días" farewell and "4 h"
egg comments, old battle and language numbers in `test/README.md`) were fixed right after. List any new mismatch
here until it is fixed.
