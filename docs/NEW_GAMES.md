# Two new games: Dash (tilt, sled, trains SPD) and Waterfall (hold, trains DEF)

Asked for on 2026-11-07, on top of v1.41 (main `b2f98b6`). Today PLAY has three games:
ball (`startGame()`), battle (`startPractice()`) and the training bag (`startSack()`, trains ATK).
This spec adds two more, each training one stat:

| Code | Game | Input | Trains | Size | Version |
|------|------|-------|--------|------|---------|
| **DASH** | The pet rides a sled down a slope; tilt the board to dodge obstacles that come faster and faster | IMU tilt (accelerometer) | **SPD** (`trSpe`) | M–L | given at merge |
| **ZEN** | The pet meditates under a waterfall; hold the screen to keep its focus gauge in the middle band | Touch held / released | **DEF** (`trDef`) | M | given at merge |

v1.42 is taken by OTA (branch `feature/ota`, not merged yet). Give each game its version when it
merges, in merge order (v1.43, v1.44 if OTA goes first).

"Gyroscope" in the request means tilting the board. The firmware reads only the QMI8658's
accelerometer (`imu.h`), and tilt is the direction of gravity, so no gyroscope is needed. The
gravity direction is also steadier than an integrated gyro, which drifts.

---

## Contents

- [Shared: PLAY menu, power, records, tests](#shared-play-menu-power-records-tests)
- [Task DASH: tilt to dodge](#task-dash-tilt-to-dodge)
- [Task ZEN: meditate under the waterfall](#task-zen-meditate-under-the-waterfall)
- [Order and parallel work](#order-and-parallel-work)
- [Open questions](#open-questions)
- [Second DEF game (backlog #8) — proposal](#second-def-game-backlog-8--proposal)

---

## Shared: PLAY menu, power, records, tests

### PLAY menu with 5 slots

- **FR-G.1** The PLAY menu goes from 3 slots to 5: **ball | battle | bag | dash | waterfall**.
  Change `PLAY_MENU_W` (`TamaPoke.ino:133`) from `3 * PLAY_MENU_SLOT` to `5 * PLAY_MENU_SLOT`, so the
  menu is 330 px wide (x 68–398). At y 288–352 the round screen is about 400 px wide, so it fits.
  Add slots 3 and 4 to the tap handler (`TamaPoke.ino:1262`) and the menu drawing
  (`TamaPoke.ino:2101`).
- **FR-G.2** Two new 16×16 icons go in `species.h` next to `SPR_ICON_SACK`, drawn at 3× like the
  others:
  - `SPR_ICON_DASH`: a running shoe or speed lines.
  - `SPR_ICON_ZEN`: a waterfall over a rock.
- **FR-G.3** Each game refuses to start the way the others do: egg, asleep, during a ceremony →
  `return`. DASH also refuses when `imuPresent()` is false. Its icon is greyed out, and a tap gives
  `SFX_DENY` and the `FXO_DENY` shake, like battle when `!pet.canBattle()`.

### Power and screen while playing

The ball game keeps the screen awake because the player keeps tapping. In DASH nobody touches the
screen, and in ZEN the finger stays down without new touch events. So:

- **FR-G.4** `powerCtx()` (`TamaPoke.ino:544`) adds `dashOpen || zenOpen` to `c.gameOpen`, so both
  games draw at 85 ms frames.
- **FR-G.5** While either game is open, `lastInteract` is refreshed every frame. The screen never
  dims to `POWER_DIM1_MS` or goes to the screensaver in the middle of a run.
- **FR-G.6** While DASH is open:
  - the face-down detector doesn't dim the screen. Someone playing on their back holds the screen
    facing down.
  - the home tilt reactions (the pet walking or sliding, `TamaPoke.ino:520`/`531`) are off. Add
    `dashOpen`/`zenOpen` to every list that already checks `gameOpen || sackOpen || battleOpen()`.
- **FR-G.7** PWR short press and a tap on the header (y < 72) quit with no reward, like ball and bag.

### Records and save

- **FR-G.8** Two new player-wide records, next to `gameHi`/`strHi` (`pet.h:162`):
  - `dashHi` (`uint16_t`, NVS key `"dhi"`): most obstacles dodged in one run.
  - `zenHi` (`uint16_t`, key `"zhi"`): most focus time in one session, in tenths of a second.

  They are player fields like the other records (FR-BOX.7): the Box doesn't store them. That's 2
  more NVS entries, well inside the budget (`NEXT_FEATURES.md`, "the NVS budget"). Old saves load
  with 0.

### Code layout and tests (both games)

- **FR-G.9** All game rules go in a pure header, like `ballgame.h`: `dashgame.h` and `zengame.h`,
  with host tests in `test/test_dashgame.cpp` and `test/test_zengame.cpp`, added to `test/Makefile`.
  The sketch only draws, reads input and calls these functions.
- **FR-G.10** The reward goes in `Pet` (`pet.cpp`, next to `trainStrength()`), returns the stat
  points that actually went in (capped at 100, like the v1.33 fix in `trainStrength`), and is
  covered in `test/test_pet.cpp`.
- **FR-G.11** Every new text goes in `i18n.h`/`i18n.cpp` for all 8 languages. The buffer sizes are
  checked by `TestBuffersDeTexto` in `test/test_tools.py`. Japanese is the longest; size buffers for
  it.
- **FR-G.12** `tools/render/render.cpp` gets scenes for each game: playing, early and late (fast or
  narrow), and the result screen. These go in the render sheet so the look can be checked without
  the board.
- **FR-G.13** Serial commands for board checks. They only change what's on screen: no reward, no
  record, nothing saved (like `BALL n` with `gameNoSave`). The board has the user's real pet. See
  the commands in each task.

---

## Task DASH: tilt to dodge

### Goal

The pet rides a sled down a slope toward the viewer. It stays in the middle of the screen, and
the ground scrolls up past it. Tilting the board left or right steers the sled across the track to
dodge obstacles coming up from the bottom. Obstacles come faster the longer the run lasts, until the
third hit. It trains SPD.

**Why a sled (decided 2026-11-07).** The SD sprites have no running-toward-the-viewer animation.
Idle and Sit already face the viewer (sheet row 0), but a pet idling while the ground races past
looks like it hops in place. In a sled the pet sits still for a reason. The sled hides its legs,
and steering by leaning fits the tilt control. A downhill slope also explains going faster and
faster. So DASH needs **no new sprites, no SD repack and no loader change**. The sled is drawn with
primitives, so it can lean into turns even though sprites can't rotate (`blit.h`). Its hitbox is
the same for every species, so a big pet isn't harder to steer than a small one.

The board is held in the hand at any angle, from upright to lying face up. Each run starts with a
short calibration that takes the angle the player is holding as "straight".

### How tilt is read today, and why the game needs its own reading

- `TiltEstimator` (`motion.h:148`) low-pass filters gravity (`TILT_TAU_MS` = 250 ms) and gives
  `deg = asin(gx / |g|)`. This is the side-to-side angle, with + meaning the right side is down.
  Because it uses only the X part of gravity, **it doesn't depend on pitch**. It reads the same
  with the board upright, slanted back, or flat face up. Only the zero point differs, and the
  calibration takes care of that.
- It is too slow for a game:
  - 250 ms filter;
  - `side` waits `TILT_HOLD_MS` = 500 ms;
  - when the screen is lit the FIFO is read every `FIFO_READ_LIT_MS` = 100 ms.

  All that adds up to 300–600 ms of lag.

### Requirements

**Input and calibration**

- **FR-DASH.1 Fast roll.** `ImuPipeline` gets a second, fast roll output: the same
  `asin(gx·sign/|g|)` with its own low-pass `DASH_TILT_TAU_MS`. `imu.h` exposes it as
  `float imuRollFast()`. While DASH is open, `imuPoll` reads the FIFO every `DASH_FIFO_MS`, through
  a new `imuSetFast(bool)` that the game turns on when it starts and off when it ends.
- **FR-DASH.2 Calibration at start.** Starting DASH shows the pet standing, a 3-2-1 countdown and
  "Hold it the way you'll play" (`DASH_CAL_MS`). The baseline is the mean of `imuRollFast()` over
  the last second of the countdown.
  - If that second moves too much (standard deviation > `DASH_CAL_MAX_SD`), show "Hold still" and
    restart the countdown.
  - After 2 restarts, accept the baseline anyway, so a shaky hand still gets to play.
  - Every run calibrates again. Nothing is saved.
- **FR-DASH.3 Steering.** Use `rel = roll − baseline`.
  - Up to `DASH_DEAD_DEG` it counts as straight.
  - From there to `DASH_FULL_DEG` it maps linearly to a steer value of 0…1; beyond that it stays at
    1. The sign follows the tilt: right side down = run right.
  - Steering sets the **sideways speed**: `steer × DASH_LAT_MAX`. That speed rises with the run
    speed as `sqrt(speedFactor)`, so dodging stays possible at 3×.
  - A steer value that sets the pet's position directly would make the pet shake with the hand, and
    a face-up hold has little room to tilt. Speed control is easier to hold.
- **FR-DASH.4** While DASH is open, the step counter is paused (`StepCounter::pause`), so tilting
  back and forth doesn't count as steps.

**Camera, track and pet**

- **FR-DASH.5** The sled and pet are drawn at a fixed screen spot: x = `CX`, the sled's bottom at
  `DASH_PET_Y`. It is centred left to right. It sits a little above the middle of the screen, so
  more track is visible ahead. The world moves, the sled doesn't. The sled has a sideways position
  `px` on a track of
  ±`DASH_HALF_W`. On screen, an object at track x is drawn at `CX + (x − px)`. Tilting slides the
  track and obstacles the other way.
- **FR-DASH.6** The track edges are drawn (grass, cliff, or the biome's border). `px` stops at the
  edges with a small bump, but it doesn't count as a hit.
- **FR-DASH.7** The ground scrolls up at the run speed. It has texture marks (tufts, pebbles,
  stripes) so the speed shows. The sled leaves two runner tracks behind it (above it on screen),
  which bend when it steers. From 2× on, add speed lines at the sides.
  - Colours come from the home biome (`homeBiome()`), with a night version like
    `drawGameScene()`.
  - Draw it all with primitives, like the training bag. No new image assets.
- **FR-DASH.8 Pet in a sled.** The pet rides a sled drawn with primitives. No new sprites.
  - **Pet sprite:** `PMD_SIT` if the card has it, else `PMD_IDLE`. Both face the viewer (sheet
    row 0). `PMD_HURT` on a hit (FR-DASH.11).
  - **Draw order:** sled back and seat, then the pet, then the sled's front lip over the pet's lower
    body. The lip covers the feet, so the sprite's resting pose looks like sitting. A tall pet sticks
    out of the top, which is fine.
  - **Size:** the sled's width follows the sprite's visible width (`PmdAct` w and `base`, times the
    draw scale) plus a margin, clamped to `DASH_SLED_W_MIN`–`DASH_SLED_W_MAX`. Only the drawing
    scales. The hitbox doesn't (FR-DASH.11).
  - **Shape:** a rounded body, a raised front lip and two runners, seen from the front at a slight
    angle from above. Colours come from the home biome palette (a red wooden sled on snow, a
    darker wood on grass or sand…), with a night version.
  - **Lean:** the sled tilts up to `DASH_SLED_LEAN_DEG` toward the turn, in proportion to the steer
    value. It's a rotated polygon, which is cheap. The pet sprite can't rotate: it shifts 2–4 px
    toward the turn and 1–2 px down on the low side.
  - **Speed feel:** a small bounce every few hundred ms, faster at higher speed, and snow or dust
    puffs from the runners from 2× on.

**Obstacles**

- **FR-DASH.9** Obstacles come in **rows** that spawn just below the bottom edge and scroll up with
  the ground.
  - Each row has 1–2 obstacles, `DASH_OBS_W_MIN`–`DASH_OBS_W_MAX` wide.
  - Kinds by biome: rock, log, bush, puddle, ice block… Drawn with primitives, 2–3 kinds per biome.
    They are all the same to the rules.
- **FR-DASH.10 Always passable.** Every row leaves at least one gap of `DASH_GAP_MIN` (the pet's
  hitbox plus a margin).
  - The middle of the next row's gap must be reachable: the sideways distance to it must be at
    most `0.7 × lateral max × time between rows`.
  - The generator is a pure function with a seed (`dashNextRow(rng, prevGapX, speedFactor)`). Host
    tests run 10 000 rows at every speed and check both rules.
- **FR-DASH.11 Hits.** The hitbox is the sled's, a fixed `DASH_HIT_W` × `DASH_HIT_H` box at the
  sled's spot, the same for every species and whatever size the sled is drawn. Obstacle boxes are
  shrunk by `DASH_HIT_SHRINK` to be fair.
  - A hit costs one of 3 hearts and plays `PMD_HURT` and `SFX_DENY`.
  - The sled jolts sideways, the screen shakes for 4 px, and sled and pet blink, invulnerable, for
    `DASH_INVULN_MS`.
  - The run speed doesn't change.
- **FR-DASH.12 Score** = rows that went past the pet without a hit. A row hit during the
  invulnerable time still counts as dodged. It is shown big at the top with the record under it,
  like the ball game, and the hearts under that.

**Faster and faster**

- **FR-DASH.13** Run speed is `v = DASH_V0 × f(t)`, where t is the run time without the
  calibration, `f(t) = min(1 + t / DASH_DOUBLE_S, DASH_SPEED_MAX)`. 2× at 40 s, top 3× at 80 s.
- **FR-DASH.14** Rows also get closer together: the spacing goes linearly from
  `DASH_ROW_GAP_START` px at 1× to `DASH_ROW_GAP_END` px at 3×. Rows per second therefore rise
  faster than the speed itself. Rows with 2 obstacles also get more common: the chance
  `DASH_DOUBLE_P` goes from 0.15 at 1× to 0.6 at 3×.
- **FR-DASH.15** Time steps are fixed and capped, like `ballStepK`, so the game runs at the same
  speed whatever the frame time is. A late frame counts as at most 3 steps.

**End and reward**

- **FR-DASH.16** The third hit ends the run. The result screen stays 4 s, like the ball game:
  "Dodged N", record or "New record!", and "+N SPD".
- **FR-DASH.17** `uint8_t Pet::dashResult(uint16_t dodged)`:
  - SPD: `gain = min(dodged / DASH_PER_POINT, DASH_GAIN_MAX)` into `trSpe` (capped at 100), and
    returns what went in.
  - Energy `dropTo(energy, 12, 5)`, fullness `dropTo(fullness, 5, 5)`.
  - Weight `−dodged / DASH_WEIGHT_DIV`.
  - Joy `+5 + min(dodged, 15) × 2`.
  - Heart if `dodged ≥ 10`.
  - `addBond(2)`, `registerCare()`, `save()`.
  - Record `dashHi`. Use `fxSnap`/`fxNeeds` so the "+N" effects show on the home screen afterwards.
- **FR-DASH.18 Serial** (screen only, FR-G.13):
  - `DASH` starts a no-save run.
  - `DASH <s>` starts it at the speed of second s (`DASH 40` → 2×).
  - `STEER <deg>` replaces the tilt with a fixed angle relative to the baseline; `STEER OFF` goes
    back to the real tilt.
  - `IMU` prints `rollFast` and the baseline too.

### Constants (starting values, tune on the board)

| Constant | Value | Note |
|---|---|---|
| `DASH_TILT_TAU_MS` | 60 | fast roll filter |
| `DASH_FIFO_MS` | 40 | FIFO read while playing (62.5 Hz → ~2–3 samples per read) |
| `DASH_CAL_MS` | 2000 | countdown; baseline = mean of the last 1000 ms |
| `DASH_CAL_MAX_SD` | 4° | "Hold still" above this |
| `DASH_DEAD_DEG` / `DASH_FULL_DEG` | 3° / 22° | steering dead zone / full steer |
| `DASH_LAT_MAX` | 300 px/s | sideways speed at full steer, 1× |
| `DASH_HALF_W` | 170 px | half the track width |
| `DASH_PET_Y` | 200 | sled bottom on screen (CY = 233) |
| `DASH_HIT_W` / `DASH_HIT_H` | 60 / 34 px | sled hitbox, the same for every species |
| `DASH_SLED_W_MIN` / `_MAX` | 70 / 150 px | drawn sled width, follows the sprite |
| `DASH_SLED_LEAN_DEG` | 12° | sled tilt at full steer |
| `DASH_HIT_SHRINK` | 15 % | obstacle box shrink |
| `DASH_V0` | 160 px/s | starting speed |
| `DASH_DOUBLE_S` / `DASH_SPEED_MAX` | 40 s / 3× | speed ramp |
| `DASH_ROW_GAP_START` / `_END` | 260 / 170 px | row spacing at 1× / 3× |
| `DASH_GAP_MIN` | 110 px | free gap in every row |
| `DASH_OBS_W_MIN` / `_MAX` | 50 / 140 px | obstacle width |
| `DASH_INVULN_MS` | 1200 | after a hit |
| `DASH_PER_POINT` / `DASH_GAIN_MAX` | 4 / 18 | SPD: 1 point per 4 dodged, same cap as the bag |
| `DASH_WEIGHT_DIV` | 8 | weight burn |

### Acceptance

- Host tests (`test_dashgame.cpp`):
  - steering curve: dead zone, linear part, the cap, the sign;
  - speed ramp (1× at 0 s, 2× at 40 s, 3× at 80 s and after);
  - row spacing;
  - generator rules over 10 000 rows (FR-DASH.10);
  - hitbox overlap cases;
  - fixed-step physics doesn't change with frame time;
  - calibration: mean, the shaky case, 2 retries then accept.
- `test_motion.cpp`: the fast roll is pitch-independent. Replay `test/data/imu/` captures. Synthetic
  gravity at 0°, 45° and 90° pitch with the same roll gives the same `rollFast`.
- Sled size (pure function): clamps at both ends, follows the sprite width in between; the hitbox
  doesn't change with it.
- `test_pet.cpp`: `dashResult` gains and cap, stat cap at 100, record, refused while an egg or
  during a ceremony.
- Render sheet: early run, 3× run with speed lines, a hit (blink), result. Sleds with a tiny pet
  (Caterpie), a huge one (Onix) and a flying one (Pidgey), leaning left and right, in a snow
  habitat and a grass one, by day and by night.
- Board: the user plays held upright, slanted and flat face up. Each one must steer the same after
  calibration. A run at 1× is easy. At 2× (≈ 40 s) it's hard, but every row can be dodged. Frame
  time stays ≤ 85 ms (serial `scene`).

### Built in v1.44

- Rules in `dashgame.h` (fixed 10 ms steps, seeded rows, the sled's fixed hitbox), 15 host tests in
  `test/test_dashgame.cpp` (10 000 rows per speed always passable; a player who heads for each gap gets
  through 2 minutes up to 3× without a hit), reward in `Pet::dashResult()` with 3 tests; record `dashHi`
  (NVS `"dhi"`). Fast roll `FastRoll` in `motion.h` with 3 tests (pitch-independent at 0°, 45°, 90°).
- Changed while building, from the renders:
  - `DASH_PET_Y` is **225**, not 200: at 200 the score box covered the pet. The look-ahead is 241 px.
  - The score box is compact (the number, then the record with the hearts beside it).
  - The pet rides in its **Idle** animation, not Sit: some Sit animations (Pikachu's) face away.
  - The sled is a round tub with a curved front lip and a runner base (a first try with flat boxes looked
    like a bench).
  - Hits play `SFX_HIT`, and every 10 rows dodged `SFX_PLAY`.
- Double rows put their gap nearer the middle, so both obstacles fit: the share of double rows now
  follows `DASH_DOUBLE_P`.
- On the board: draw ~26 ms + 61 ms panel push per frame.

---

## Task ZEN: meditate under the waterfall

### Goal

The pet sits in a pool under a waterfall, eyes closed, concentrating. The concentration gauge
**rises while the screen is touched and falls when it's released**. The goal is to keep it in a
band around the middle for the whole session. Too low, the water knocks the pet out of focus. Too
high, it gets restless. The water gets stronger and the band narrows as the session goes on. It
trains DEF, the stat for standing firm.

### Requirements

**Scene**

- **FR-ZEN.1 Waterfall.** Drawn with primitives, the same in every biome; it's a trip, not the
  home:
  - dark rock walls left and right;
  - a water column about 150 px wide down the middle from the top edge, with lighter streaks
    scrolling down fast;
  - a pool at the bottom with foam circles where the water lands;
  - the pet on a flat rock in the pool, under the falling water, centred at about y 260.

  There is a night palette (`sceneHour()` like `drawGameScene()`).
- **FR-ZEN.2 Pet sprite by state** (fallback `PMD_IDLE` for any action the card lacks):
  - **in the band:** `PMD_SIT`, or `PMD_BREATH` (DeepBreath) if it has one, plus a soft glow ring
    that grows while the focus lasts;
  - **below the band:** `PMD_HURT` flinch, with spray bursting off the pet;
  - **above the band:** `PMD_HOP`, restless, with a small "!" over it.

**Gauge and control**

- **FR-ZEN.3 Gauge.** A vertical bar at the right (x ≈ 392–412, y ≈ 120–346). Holding pushes it
  up, and up means more focus.
  - The track is grey. The target band is green, and it turns brighter while the gauge is inside
    it.
  - A marker line shows the current value.
- **FR-ZEN.4 Feel: inertia, not a plain rate.** The concentration `c` (0–100) has a speed `vc`.
  - Holding accelerates it up by `ZEN_PUSH`. Releasing pulls it down by `ZEN_PULL`.
  - Damping `ZEN_DAMP`, and `|vc| ≤ ZEN_VMAX`.
  - At 0 or 100 it stops (`vc = 0`).

  With a plain "up while held, down when released" rate, quick taps are enough to stay in the band.
  With inertia it takes skill to stop the gauge in time (the fishing-bar feel), and the player
  learns to feather the touch.
- **FR-ZEN.5 Input.** Any touch held below the header counts. Read the touch state at the loop's
  rate (the `pressed` flag in the touch handler, `TamaPoke.ino:983`), not only on touch-down.
  Physics uses fixed steps of ≤ 50 ms, like `ballStepK`.
- **FR-ZEN.6 Session.** `ZEN_INTRO_MS` intro, "Keep the gauge in the green", then `ZEN_SESSION_MS`
  of play. `c` starts at 50 and `vc` at 0. A thin time bar under the header counts down, like the
  bag's.

**Harder over the session**

- **FR-ZEN.7 Narrowing band.** The band is centred at 50. Its width goes linearly from
  `ZEN_BAND_START` to `ZEN_BAND_END` over the session.
- **FR-ZEN.8 Water surges.** From `ZEN_SURGE_FROM_MS` on, a surge comes every
  `ZEN_SURGE_GAP_MAX` → `ZEN_SURGE_GAP_MIN` ms (random within ±25 %, more often later).
  - A surge kicks the gauge down: `vc −= ZEN_SURGE_KICK`, from 25 → 40 over the session.
  - **Each surge is shown `ZEN_SURGE_WARN_MS` before it hits**: a white swell at the top of the
    water column. A good player can start holding early.
  - It plays a splash sound (`SFX_` reuse is fine).
- **FR-ZEN.9** Surge timing comes from a seeded RNG inside `zengame.h`, so host tests can replay a
  whole session.

**Score, end and reward**

- **FR-ZEN.10 Score** = total time inside the band, in tenths of a second (0–300 for 30 s). It is
  shown live as "Focus 12.3 s" at the top, and the record under it.
- **FR-ZEN.11 Result** (3.5 s, like the bag): "Focus 23.4 s", record or "New record!", "+N DEF".
- **FR-ZEN.12** `uint8_t Pet::zenResult(uint16_t focusTenths)`:
  - DEF: `gain = min(focusTenths / ZEN_TENTHS_PER_POINT, ZEN_GAIN_MAX)` into `trDef` (capped at
    100), and returns what went in.
  - Energy `dropTo(energy, 8, 5)`, fullness `dropTo(fullness, 3, 5)`, joy `+6`.
  - **The waterfall washes the pet:** hygiene `+ZEN_WASH` (capped at 100), only after a full
    session. Quitting early (header tap, PWR) gives nothing, like every game. It shows as "+10" on
    the hygiene bar through `fxSnap`/`fxNeeds`, and the result screen says "Clean!" under the DEF
    line. Decided 2026-11-07.
  - Heart if focus ≥ 20 s.
  - `addBond(2)`, `registerCare()`, `save()`.
  - Record `zenHi`.

  It doesn't burn weight: sitting still isn't exercise. The 12 h good care that gives +1 DEF
  (`pet.cpp:261`) stays as it is.
- **FR-ZEN.13 Serial** (screen only, FR-G.13):
  - `ZEN` starts a no-save session.
  - `ZEN <s>` starts it at second s (narrow band, strong surges).
  - `HOLD 1` / `HOLD 0` fakes the finger down or up.
  - `ZEN?` prints `c`, `vc`, the band, the next surge time and the focus so far.

### Constants (starting values, tune on the board)

| Constant | Value | Note |
|---|---|---|
| `ZEN_SESSION_MS` / `ZEN_INTRO_MS` | 30000 / 1500 | |
| `ZEN_PUSH` / `ZEN_PULL` | 220 / 180 %/s² | hold / release |
| `ZEN_DAMP` | 1.5 /s | `vc *= exp(−ZEN_DAMP·dt)` |
| `ZEN_VMAX` | 60 %/s | |
| `ZEN_BAND_START` / `_END` | 24 / 12 | band width in %: 38–62 at the start, 44–56 at the end |
| `ZEN_SURGE_FROM_MS` | 5000 | |
| `ZEN_SURGE_GAP_MAX` / `_MIN` | 6000 / 3000 ms | |
| `ZEN_SURGE_KICK` | 25 → 40 %/s | |
| `ZEN_SURGE_WARN_MS` | 400 | the swell before a surge |
| `ZEN_TENTHS_PER_POINT` / `ZEN_GAIN_MAX` | 20 / 15 | DEF: 1 point per 2 s in the band, 15 for a perfect session |
| `ZEN_WASH` | 10 | hygiene after a full session; a bath stays the real clean |

### Acceptance

- Host tests (`test_zengame.cpp`):
  - holding from 50 goes up and releasing goes down;
  - inertia: after a release the gauge keeps rising for a moment;
  - stops at 0/100;
  - band width at 0 s, 15 s and 30 s;
  - surge times grow more frequent and each warning comes `ZEN_SURGE_WARN_MS` before its kick;
  - focus counts only inside the band;
  - fixed-step physics gives the same result at 30 ms and 85 ms frames;
  - a scripted "bang-bang" player (hold below 50, release above) scores > 60 % at the start values.
    That shows the game can be won, not that it is trivial.
- `test_pet.cpp`: `zenResult` gains and cap, stat cap at 100, hygiene +`ZEN_WASH` capped at 100,
  record, refused while an egg or
  during a ceremony.
- Render sheet: intro, mid-session in the band (glow), below the band (spray), a surge warning,
  result.
- Board: the user plays three sessions. The first is learnable. Staying in the band in the last 10 s
  is hard but possible. Holding the finger down doesn't dim the screen.

### Built in v1.43

- Rules in `zengame.h` (fixed 10 ms steps, seeded surges), 15 host tests in `test/test_zengame.cpp`,
  reward in `Pet::zenResult()` with 4 tests in `test_pet.cpp`; record `zenHi` (NVS `"zhi"`).
- The physics runs in `zenTick()` on every loop pass, not only on frames, so a short touch between two
  85 ms frames still counts.
- Look, from the renders: the warning is a white wave that runs down the water and reaches the pet as
  the surge hits (a swell at the top covered the score). A darker patch of deeper water behind the pet
  keeps blue pets visible. In the band the pet uses DeepBreath if its sprite has it, else Sit.
- On the board: draw 24 ms + 61 ms panel push per frame (the push is the same for every full-screen
  game). A scripted serial player stayed 29.3 s of 30 in the band.

---

## Tuned in v1.45 (after the first plays)

The user's feedback on 2026-11-07: steering felt right, but both games were too hard.

- **DASH:**
  - `DASH_V0` 160 → **136** (15 % slower; the 2× at 40 s ramp is unchanged).
  - `DASH_OBS_W_MIN/MAX` 50/140 → **40/112** (20 % narrower).
  - Visibility: the slope is lighter (`lerp(soil, white, 7/16)`), and every obstacle has a 2 px dark
    outline. The colours were chosen against each habitat's slope (≥ 3:1 by luminance, 6–13:1 with
    the outline): the bush is magenta (a fir on snow, red lava on the volcano), rocks are darker
    slate, ice blocks deeper blue. The dark green bush was hard to see on grass.
- **ZEN:**
  - `ZEN_PUSH`, `ZEN_PULL`, `ZEN_VMAX` and the surge kicks are × 0.85 (187, 153, 51, 21.25 → 34).
  - `ZEN_BAND_START` 24 → **31.2** (+30 %).
  - `ZEN_SESSION_MS` 30 000 → **60 000**: the band narrows slowly and reaches `ZEN_BAND_END` at the
    60 s mark, as asked; the surges ramp over the minute too.
  - Reward unchanged: 1 DEF per 2 s in the band, cap 15, so 30 s of focus out of 60 maxes it.

**v1.46:** the user kept the waterfall at **30 s** sessions. `ZEN_RAMP_MS` = 60 000 keeps the slow pace for
the band and the surges (`zenProgress()` runs on it), so at the end of a session the band is only halfway
narrowed: 31.2 → 21.6 (about 39–61).

**v1.47:** sessions are **45 s** (`ZEN_SESSION_MS`). From `ZEN_DRIFT_FROM_MS` = 30 s the band's centre
moves `50 ± ZEN_DRIFT_AMP·sin(2π·(t−30 s)/ZEN_DRIFT_PERIOD_MS)` (22 %, 12 s: at most ~11.5 %/s; the
direction is seeded per session). Time in the moving band counts toward the record as usual and also
gives **bonus DEF**: 1 per 1.5 s (`ZEN_BONUS_TENTHS_PER_POINT`), up to `ZEN_BONUS_MAX` = 10, on top of the
normal part's 15 (`zenTotalGain()`; `Pet::zenResult(focus, drift)`). A full training stat now shows
"STR/DEF/SPD MAX" instead of "+0".

**v1.48, rewards:** `DASH_PER_POINT` 4 → **6** (50 rows ≈ +8 SPD; the user had seen +4 because speed
training hit its 100 cap). ZEN: `ZEN_TENTHS_PER_POINT` 20 → **35** with `ZEN_GAIN_MAX` 15 → **8**;
`ZEN_BONUS_TENTHS_PER_POINT` 15 → **40** with `ZEN_BONUS_MAX` 10 → **3**. A session with ~28 s + ~12 s in
the band gives 8 + 3 (it gave 14 + 8).

## Order and parallel work

The two games don't depend on each other. Each runs on its own branch off `main`, after or beside
OTA, following the shared checklist in `GAMEPLAY_TUNING.md`:
- version bump, `CHANGELOG.md`, `README.md` games list;
- `PENDING_TESTS.md` / `DEVICE_TESTS.md` rows;
- `test/run_tests.sh`, `tools/render/render.sh`, `pio run -e tamapoke`;
- serial checks on the board;
- `--no-ff` merge.

Leave French out of the board checklists.

They only conflict on the shared parts: the PLAY menu (FR-G.1/2), `powerCtx()` and the "game open"
lists (FR-G.4–6), and the new `Pet` record fields. The first branch to merge adds the 5-slot menu
with the other slot showing nothing yet. The second fills its slot in.

**Either order works.** With the sled, neither game needs SD changes, so both are firmware only.
ZEN is still the smaller one (touch only), so it's a good first branch for the 5-slot menu and the
power rules. DASH adds the IMU fast path (FR-DASH.1) on top.

**A separate small fix, not needed for DASH:** the sprite loader (`sdmon.cpp:43`) rejects a whole
sprite file if it holds an action id it doesn't know. If a future pack adds an action, older
firmware would lose that pet's sprite. Skipping unknown ids instead keeps future SD packs safe.
Worth doing on any branch that touches `sdmon.cpp`.

Board safety: the board has the user's real pet. Do the gameplay checks with the no-save serial
commands. A real run that gives stats is the user's choice, or use the NVS backup and restore
(esptool `read_flash`/`write_flash 0x9000 0x5000`).

---

## Decided (user, 2026-11-07)

1. **The ball game keeps training SPD.** `playResult()` (`pet.cpp:606`) doesn't change. Ball and
   DASH both train SPD.
2. **The waterfall washes the pet:** hygiene +`ZEN_WASH` after a full session (FR-ZEN.12).
3. **No habitat-specific vehicles for now.** The same sled in every habitat, recoloured from its
   palette (FR-DASH.8). The user will think about a way to include all the habitats. Until then,
   keep the sled drawing in one function (`drawSled(x, y, w, leanDeg, palette)`), so a per-habitat
   vehicle can replace it later without touching the rules or the fixed hitbox.

## Open questions

1. **Gauge shape in ZEN:** a vertical bar (FR-ZEN.3), or an arc around the bottom of the round
   screen. The bar is simpler to draw and read. An arc can come later if the bar looks out of place.

---

## Second DEF game (backlog #8) — proposal

Written 2026-12-06 on top of v4.5 (main `2397e6e`). **Built as concept A (GUARD) for v4.11** on branch
`feature/guard-game`; the user's answers are in "Decisions (2026-12-06)" at the end of this section and override
the text above them. SPD has two games (ball
`ballgame.h`, sled `dashgame.h`) and ATK has two (swinging bag `swinggame.h`, combos `combogame.h`), but DEF has only
the waterfall (`zengame.h`). Three concepts follow; **the user picks one** (`Needs decision`).

Every concept keeps the current games' conventions (`docs/GAME_LOGIC.md` section 8):

- Rules in a pure header with host tests; the sketch only draws and reads input (FR-G.9).
- Fixed 10 ms logic steps advanced by real `dt` from every loop pass (like `zenAdvance`/`dashAdvance`), so the
  60 ms `GAME_FRAME_MS` render never changes the rules; a late frame counts at most 250 ms (`SWING_LATE_MAX_MS`).
- A seeded xorshift RNG inside the header (like `zenRand`/`comboRand`), so a whole session replays in tests.
- **USER exits** with no reward; a tap on the header does nothing (the direction of backlog #24; the waterfall
  still quits on a header tap at `TamaPoke.ino:1492`, not this task's to change).
- Reward in `Pet` next to `zenResult` (`pet.cpp:1133`), returning the DEF that really went in (`trDef` capped at
  100), "DEF MAX" when training is full, plus a no-save serial command (FR-G.13).
- **DEF per session ≈ the waterfall's:** 8 base + 3 bonus = **11 at most**; ENE −8, FOOD −3 (skipped while
  cake-full), JOY +6, coins on the DEF gained with divisor 2 (like `ECO_DIV_ZEN`). DEF games burn no weight.
  Clearing poops stays the waterfall's own perk.

### Concept A — GUARD: block from the ring (reflex, touch)

**Mechanic.** The pet stands in the centre inside a ring-shaped shield (radius ≈ 95 px). Projectiles (pebbles,
embers, water orbs, drawn with primitives) fly from the screen edge toward the pet along one of N sectors; a flash
on the rim marks each one `GUARD_WARN_MS` before it moves. Tapping a sector raises the shield arc there for
`GUARD_SHIELD_MS`. A shot that meets a raised arc is **blocked**: a **PERFECT parry** if the arc went up in the last
`GUARD_PERFECT_MS` before impact, else GOOD. A shot that reaches the pet is a **MISS** (one life). Only one arc is up
at a time (a new tap moves it), and an arc that blocks nothing is a "whiff": it breaks the combo but costs no life.
Mashing every sector fails, because the arc keeps jumping away from the real shot.

- **Controls:** tap anywhere inside a wedge (angle from the centre, radius ≥ 30 px); the `STR_TAP_REARM_MS` touch
  guard applies as in the STR games.
- **Ramp:** 4 sectors → 6 (from shot `GUARD_SECTORS_6_AT`) → 8 (from `GUARD_SECTORS_8_AT`); flight time and spawn
  gap shrink linearly to their minimums at shot `GUARD_SPEED_TOP_AT`; from `GUARD_DOUBLE_FROM` a share of shots come
  in pairs from different sectors, `GUARD_DOUBLE_STAGGER_MS` apart (tap one, then the other).
- **Session:** `GUARD_MAX_SHOTS` 40 shots or `GUARD_LIVES` 3 misses, ~45-50 s for a good player. Ending on lives
  pays (like the swing and combos); only USER pays nothing.
- **Reward:** DEF = `min(blocks / GUARD_BLOCKS_PER_DEF, GUARD_GAIN_MAX)` +
  `min(perfects / GUARD_PERFECTS_PER_BONUS, GUARD_BONUS_MAX)`. 32 blocks max the base, 12 perfects the bonus; a
  normal run (~22 blocks, ~5 perfects) gives 5 + 1. Score 0 gives no JOY, bond or care (the STR games' rule).
- **Look and sound:** the shot's shadow grows as it nears. PERFECT = gold arc flash, star burst, `SFX_STAR`, big
  `S_GRADE_PERFECT` (the swing's grade visuals for `SACK_GRADE_MS`); GOOD = green arc + `SFX_PLAY`; MISS = red flash,
  pet in `PMD_HURT`, knock shake (`gameDecay`) + `SFX_MISS`; whiff = grey arc, silent. Score and record at the top,
  lives dots and a shots-left bar like the swing.
- **Reuse:** the swing's grade text, burst, knock and tap guard; combo's seeded RNG and phase structure; an `atan2`
  zone hit like `comboZoneAt`; the STR games' result screen.
- **Risks:** the finger may cover a shot on its way in (any radius counts, so the player can tap near the centre,
  and the rim flash shows the sector early); 8 sectors are 45° wedges, small but larger than the combo zones; the
  20 ms touch poll eats into a 120 ms perfect window, so tune it on the board.

| Constant (`tuning.h`) | Value | Note |
|---|---|---|
| `GUARD_LIVES` / `GUARD_MAX_SHOTS` | 3 / 40 | |
| `GUARD_SECTORS_6_AT` / `_8_AT` | 12 / 26 | shot index; 4 sectors before |
| `GUARD_FLIGHT_START_MS` / `_MIN_MS` | 1600 / 750 | rim to shield |
| `GUARD_GAP_START_MS` / `_MIN_MS` | 1400 / 600 | between spawns |
| `GUARD_SPEED_TOP_AT` | 30 | shot where both reach their minimum |
| `GUARD_DOUBLE_FROM` / `_PCT` / `_STAGGER_MS` | 20 / 25 / 250 | pairs, never the same sector |
| `GUARD_WARN_MS` | 250 | rim flash before a shot moves |
| `GUARD_SHIELD_MS` / `GUARD_PERFECT_MS` | 350 / 120 | arc up time / perfect window before impact |
| `GUARD_BLOCKS_PER_DEF` / `GUARD_GAIN_MAX` | 4 / 8 | |
| `GUARD_PERFECTS_PER_BONUS` / `GUARD_BONUS_MAX` | 4 / 3 | |
| `GUARD_ENE_COST` / `GUARD_FOOD_COST` / `GUARD_JOY` | 8 / 3 / 6 | as the waterfall |
| `ECO_DIV_GUARD` | 2 | coins on DEF gained, as `ECO_DIV_ZEN` |

### Concept B — BRACE: a rhythm of blows (timing, tap + hold)

**Mechanic.** The pet braces in the centre while blows come at it as **approach rings** shrinking from the rim to
the pet's outline (the osu! idea, which suits a round screen). A thin white ring is a **jab**: tap as it touches. A
thick blue ring with a trailing band is a **heavy blow**: press as it touches and **hold** until the band has passed
(400-1200 ms). A **guard meter** drains while the finger is down and refills while it is up, so holding all the time
runs it dry (guard broken: the next blow is a miss). Blows sit on a seeded beat grid, so the session has a rhythm.

- **Controls:** touch anywhere below the header. Press time is graded (PERFECT ±`BRACE_PERFECT_MS` 60, GOOD
  ±`BRACE_GOOD_MS` 140); a heavy blow also needs the release after its end minus `BRACE_RELEASE_SLACK_MS` 80. The
  held state is read like the waterfall's (FR-ZEN.5).
- **Ramp:** tempo `BRACE_BPM_START` 80 → `BRACE_BPM_END` 120; heavy blows get more frequent and longer; off-beat
  jabs in the second half.
- **Session:** fixed `BRACE_SESSION_MS` 45 s, no lives; **only a full session pays** (the waterfall's rule).
- **Reward:** points (PERFECT 3, GOOD 2, a heavy held to the end +2); DEF = `min(points / BRACE_PTS_PER_DEF 10, 8)`
  + `min(heavies held / BRACE_HEAVY_PER_BONUS 4, 3)`; ENE/FOOD/JOY/coins as above.
- **Look and sound:** rings tinted by grade on contact, a stance pose while bracing (`PMD_BREATH`/`PMD_SIT`
  fallback, as the waterfall), `PMD_HURT` on a miss; the guard meter as an arc at the bottom. The beat is visual first
  (sound lags behind the I2S buffer); `SFX_HIT` on a block, `SFX_STAR` on PERFECT, `SFX_OOPS` on guard broken.
- **Reuse:** the swing's grade visuals and window logic; the waterfall's held-touch reading and full-session flow;
  combo's seeded schedule.
- **Risks:** the closest to the swinging bag (both are "tap on time"), so ATK and DEF would feel alike; a rhythm game
  without tight audio sync can feel off; the hold-with-stamina rule needs a clear one-line hint.

### Concept C — HOLD THE LINE: lean into the storm (tilt)

**Mechanic.** The pet stands on a narrow ledge in a storm. Gusts come from the left or right (streaks and an arrow
warn `LINE_WARN_MS` 500 before) and push its balance `b` (−100…100, with inertia like the waterfall's gauge). Tilting
the board toward the gust leans the pet into it and pushes `b` back. Keep `b` inside a centre band; at ±100 the pet
stumbles (1.5 s wobble, no score) but stays on the ledge: nothing is dodged, the pet stands firm.

- **Controls:** IMU tilt (`imuTiltDeg` through the sled's fast path and 2 s calibration, FR-DASH.1). Refused
  without the IMU: greyed card + `SFX_DENY`, like the sled. Touch does nothing.
- **Ramp:** gusts get stronger and more frequent, the band narrows (like `ZEN_BAND_*`); from 30 s a "storm" sends
  gusts from both sides in a row (bonus time, like the waterfall's drift).
- **Session:** fixed 45 s, only a full session pays.
- **Reward:** the waterfall's formula under its own names: `LINE_TENTHS_PER_POINT` 35 / `LINE_GAIN_MAX` 8 on time in
  the band, `LINE_BONUS_TENTHS_PER_POINT` 40 / `LINE_BONUS_MAX` 3 during the storm.
- **Look and sound:** rain and wind streaks, the pet leaning with the tilt, a balance bar at the bottom; a gust
  sound (new SFX, or `SFX_OOPS`), `SFX_MISS` on a stumble.
- **Reuse:** most of `zengame.h` (band, surges as gusts, seeded warnings, fixed steps) and the sled's calibration;
  the sled's power rules (no face-down dimming, `lastInteract` refreshed, home tilt reactions off, FR-G.6).
- **Risks:** mechanically a twin of the waterfall ("keep a value in a band for 45 s"), so little variety; a second
  tilt game; unplayable on a board without the IMU.

### Recommendation: Concept A (GUARD)

- **Most distinct from the waterfall:** the waterfall is calm and continuous (hold/release); GUARD is reflex and
  spatial. That matches the other stats, where each pair mixes two kinds of play (SPD: reflex + tilt; ATK: timing +
  memory). C would be a second band-keeping game, B an echo of the swinging bag.
- **Made for the round screen:** shots run from the rim to the centre, sectors are natural wedges.
- **Clearly DEF:** you block and parry; nothing is dodged.
- **Touch only:** works without the IMU (unlike C) and needs no audio sync (unlike B).
- **Cheap:** grade visuals, tap guard, seeded RNG, result screen and reward shape already exist.

### Integration notes (for the chosen concept; names use GUARD)

- **Play panel, 8th card.** Add `PP_GUARD` after `PP_ZEN`, before `PP_TRAVEL` (`yard_panels.h:17`): ball | stages |
  bag | combos on top, **sled | waterfall | guard | travel** below. `playPanelCard` (`yard_panels.h:25`) already
  centres `PP_COUNT − PP_ROW1_N` cards, so the bottom row grows to 4 with no layout change: 4 × 88 + 3 × 8 = 376 px,
  x 45–421 (`Y_CX` 233), y 236–336, the same width as the top row; its far corners sit ≈ 217 px from the screen
  centre, inside the 240 px circle. `PP_TRAVEL` moves from 6 to 7: panel indices are not saved and the render scenes
  use the names, but grep for literal indices.
- **Card and icon:** `panelCardDraw(PP_GUARD, SPR_ICON_GUARD, T(S_STAT_DEF))` next to `TamaPoke.ino:8589`; the same
  icon in `GAME_ICON[PP_COUNT]` (`TamaPoke.ino:8789`, the pet-picker title). `SPR_ICON_GUARD` is a new 16×16 in
  `species.h` next to `SPR_ICON_ZEN`: a round shield with a spark striking it. Guards in `panelItemOn` /
  `playSlotsMask` (`TamaPoke.ino:~8498-8524`) as the waterfall's; dispatch next to `startDash` (`~8629`).
- **"Game open" lists:** add `guardOpen` wherever `zenOpen` is checked: `TamaPoke.ino:618, 684, 860, 873, 886`
  (`powerCtx`: 60 ms frames), `927, 2045, 2075, 2177` (USER exit), `2923, 3767` (`anyGameOpen`), `8949, 11759`.
- **Record:** `guardHi` (`uint16_t`, most blocks in one session) in `pet.h` next to `zenHi`, NVS key **`"gdh"`**,
  default 0. One new key, like `swh`/`cbh` in v3.29: **not a save-format change** (no saved blob or struct grows), no
  migration; the Box doesn't store player records.
- **Coins:** `ECO_GUARD` appended before `ECO_GAMES` in `economy.h` (the enum is not saved), `ECO_DIV_GUARD` in
  `tuning.h`.
- **Strings (all 8 rows of `i18n.cpp`):** hint "Block where it comes from!" / "¡Para el golpe por donde viene!";
  result "Blocked %u" / "Parados %u" and "Parries %u" / "Paradas perfectas %u"; grades reuse `S_GRADE_*`. Run
  `tools/test_i18n_formats.py`.
- **Serial (no save):** `GUARD` starts a session, `GUARD <n>` starts at shot n (8 sectors, fast), `GUARD?` prints
  shot, sectors, flight/gap, lives, blocks, perfects and the next spawn.
- **Render (`tools/render/render.cpp`):** intro, early (4 sectors), late (8 sectors + a pair), PERFECT, MISS,
  result, `play-tap-guard`, `pick-game-guard`, and the Play panel with 8 cards (EN, ES).
- **Docs when built:** `GAME_LOGIC.md` section 8 (table, coin divisors, intro "all five games"), section 0, serial
  list; `README.md` games list; a `PENDING_TESTS.md` row (EN/ES).

### Tests to write

- `test/test_guardgame.cpp` (add to `SOURCES` and the deps in `test/Makefile`): sector from a touch angle at the
  wedge edges for 4/6/8 sectors; flight and gap ramps at shot 0, at `GUARD_SPEED_TOP_AT` and after; same seed = same
  schedule; pairs only from `GUARD_DOUBLE_FROM`, never in one sector; PERFECT/GOOD/MISS at each window edge; one arc
  at a time; a whiff breaks the combo without costing a life; 3 misses or 40 shots end it; the same session at 10 ms
  and 60 ms frames gives the same result; a late frame is capped. Design promises (say so in a comment): a scripted
  perfect player reaches 8 + 3; a "tap every sector in turn" masher scores under a third of that.
- `test/test_pet.cpp`: `guardResult` base and bonus caps read from `tuning.h`; `trDef` capped at 100 returns the real
  gain; record `guardHi`; coins via `ECO_GUARD`; score 0 gives no JOY or bond; refused while an egg or ending.
- `test/test_economy.cpp`: its loop over `ECO_GAMES` covers the new game.

### Open questions for the user

1. **Which concept:** A (recommended), B or C?
2. **Per-session cap:** keep DEF at 11 (8 + 3) like the waterfall, while ATK gives up to 18 and SPD up to 20?
   Raising it would mean raising the waterfall too.
3. **Paying on lives:** A pays when lives run out (the STR games' rule), the waterfall only for a full session. Keep
   A's rule?
4. **Backdrop:** the pet's habitat scene (dimmed) or a generic arena like the combos' gym backdrop?
5. **Name:** "Guard" / "Escudo", or another?

### Decisions (2026-12-06)

The user's answers to the open questions; where they differ from the proposal above, they win.

1. **Concept A, GUARD**, as proposed: shots from the rim along 4 → 6 → 8 sectors, tap the wedge to raise the shield
   arc, PERFECT in the last window before impact, else GOOD; one arc at a time; an arc that blocks nothing breaks the
   combo; 40 shots or 3 misses.
2. **DEF per session max 18, like the ATK games, for both DEF games** (`DEF_GAIN_MAX` in `tuning.h`). Each game pays
   **one DEF number**: no separate bonus.
   - Waterfall: DEF = (tenths in the still band + tenths in the drifting band × `ZEN_DRIFT_WEIGHT` 2) /
     `ZEN_TENTHS_PER_DEF` 30, cap 18. A full-band session sums 600 (cap from 540, 90 %), the still 30 s alone give 10,
     a ~28 s + ~12 s session 17. The result screen shows one `DEF +N`; while the band drifts the HUD shows the live DEF
     in gold. Coins on the DEF with `ECO_DIV_ZEN` 3 (was 2 on 0..11).
   - GUARD: score = 3 per PERFECT, 2 per GOOD, +1 from the 5th block in a row (the swing's shape); DEF = score /
     `GUARD_PTS_PER_DEF` 6, cap 18 (108 points; a flawless PERFECT run makes 156, a flawless all-GOOD run 116). Coins
     on the score with `ECO_DIV_GUARD` 15 (like the swing). The record `guardHi` is the best **score** (not blocks),
     NVS key `"gdh"`.
3. **Losing all 3 lives early pays what was earned** (the STR games' rule); a 0-score session gives no JOY, heart, bond
   or care, only the ENE/FOOD cost. USER quits with nothing.
4. **Backdrop:** the combos' gym arena (`drawComboBackdrop`). **Name:** "GUARD" in English, "BLOQUEO" in Spanish
   (`S_GUARD_TITLE`, shown with the hint until the first shot resolves).
