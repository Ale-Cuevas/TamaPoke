# Changelog

All notable changes to the firmware. Versions match the number shown at the
bottom of the clock/settings screen (swipe down) and `web/manifest.json`.

Updating from the web installer (`web/`) **without** ticking "Erase device"
keeps your Pokémon.

## [4.47] - 2026-12-31

### Changed
- **Bigger Hatch and To Box buttons** on the egg screen, easier to hit.

## [4.46] - 2026-12-31

### Changed
- **A clearer Backpack egg screen.** Delete moved to the top in place of the title, the page number now reads "Your eggs (1/6)", and where the egg came from and its time share one line (also when hatching or boxing an egg).

## [4.45] - 2026-12-31

### Added
- **You can delete eggs from the Backpack.** Tap the egg in the Backpack, pick one, hold the red Delete button for 2 s and confirm with Yes. You get nothing back. It is greyed out for your last egg when you have no pet or other egg anywhere.
- Serial command `EGGDEL <i|M>` (a known egg by number, or a mystery one), without the dialog.

## [4.44] - 2026-12-31

### Changed

- **Longer battery life on the AMOLED-2.16 too:** off USB, the screen now turns itself off after 15 minutes untouched
  (7 with the home pets asleep); a touch, shake, USER, BOOT or PWR wakes it. The panel, touch chip and sound chip power
  down when not needed, the CPU sleeps between frames after a minute and idles at 80 MHz.

### Added

- **`RTCCAL [n]` serial command (2.16):** reads or calibrates the clock chip's rate. The value is kept in the save.

## [4.43] - 2026-12-31

### Fixed

- **The `EGGBOX` serial command reaches every Box slot** (it only read one digit, so slots 10 and up were refused). No
  change in play.

## [4.42] - 2026-12-31

### Changed

- **The Box now holds up to 30 pets.** Slots 13 to 30 cost 800 coins each, bought one at a time in the Shop after
  slot 12. The Box reopens on the page you last viewed (until a restart).
- **Travel and team lists show your strongest Box pets first.** Pets stay in their Box slots.
- Saves are unchanged. `BOXCAP n` now accepts 4 to 30.

## [4.41] - 2026-12-30

### Fixed

- **1.75C: power-off no longer wakes by itself after battery use.** A timer left over from the idle sleep restarted the board within a second of powering off on battery.

## [4.40] - 2026-12-30

### Changed

- **The Backpack now holds 40 Golden Berries** (it held 9). Gifts, finds, trip items, wild drops and the Shop all stop at 40. The other items keep their limits.

## [4.39] - 2026-12-30

### Changed

- **Power-off only ends with PWR (AMOLED-1.75C only):** after holding PWR 4 s, turn it on by holding PWR about 2 s.
  BOOT no longer turns it on, and a short PWR press leaves the screen dark.

### Fixed

- **1.75C: the clock no longer runs ahead while powered off.** It gained about 10 minutes a day; most of that is now
  taken off when it turns on. The sound chip is also shut down before powering off.

## [4.38] - 2026-12-27

### Changed

- **Longer battery life (AMOLED-1.75C only):** off USB, the screen now turns itself off after 15 minutes untouched (7
  with the home pets asleep); a touch, shake, BOOT or PWR wakes it. The panel, touch chip and sound chip power down when
  not needed, the CPU sleeps between frames after a minute and idles at 80 MHz. The 2.16 behaves as before.
- **`POWER` serial command:** shows how long the board has slept and what is switched off.

## [4.37] - 2026-12-27

### Changed

- **Needs drain more slowly (`tuning.h`):** from full and awake, food now empties in 3 h 30 (was 1 h 40), energy in 5 h
  (was 3 h 20) and happiness in about 3 h (was about 1 h 25). Poops left lying drain happiness less often too.
- **Games cost and give less, to match:** every game takes less energy and food and gives less happiness. The ball game
  costs far less energy (4 + score/5, was 10 + score/2). Training, coins and bond are unchanged.
- **No XP while asleep at night:** a pet asleep between 23:00 and 9:00 no longer grows, with the board on or off. Naps
  and time awake still count.

## [4.36] - 2026-12-18

### Added

- **New-save welcome items (`tuning.h`, `pet.cpp`):** completing starter selection on a fresh save (`Pet::chooseStarter()`)
  now grants 1 wrapped egg gift in the home (`NEW_SAVE_GIFT_EGGS`, `IT_EGG`) and 1 Lure in the Backpack (`NEW_SAVE_LURES`,
  `IT_LURE`) when reaching the home screen for the first time.

## [4.35] - 2026-12-18

### Added

- **New-save 3-step onboarding & GBA trainer avatars (`tools/sprites.py`, `species.h`, `pet.h`, `link_proto.h`):**
  - **Step 1 — Trainer avatar:** new saves start by choosing between 20×20 GBA-style Boy (`SPR_TRAINER_BOY`) and Girl
    (`SPR_TRAINER_GIRL`) trainer sprites, persisted in NVS under `"tava"` (existing saves default to Boy; serial `TAVATAR <0|1>`).
  - **Step 2 — Trainer name:** immediately enters the trainer name (`"tname"`, used in Link games) via the on-screen keyboard
    (requires at least one non-space character; Back returns to avatar selection).
  - **Step 3 — Starter selection with 1.75C silhouettes (`dexpage.h`):** shows every generation with at least one starter
    present on the board; missing starters in a shown generation render as locked dark silhouettes (`"???"`) and play `SFX_DENY`
    on tap. Back returns to name entry.
  - **Link & Settings integration:** broadcasts the trainer avatar via `LINK_F_GIRL` (`1 << 3`, compatible with `LINK_PROTO_VER = 1`)
    and displays trainer sprites across Link screens (`LUI_MODE`, `LUI_SEARCH`, `LUI_INVITING`/`LUI_INVITED`, `LUI_CONNECTED`)
    plus a compact Trainer pill in Settings (`renderClock`) where both avatar and name can be edited anytime.

## [4.34] - 2026-12-18

### Added

- **AMOLED-1.75C custom Gen 1–3 pet picker & runtime `/mons/flashset.bin` (`flashset_rt.h`, `tools/pick_pets.py`):**
  - **Runtime species bitset on 1.75C:** `sdBegin()` now mounts `FFat` before `pet.begin()` and loads `/mons/flashset.bin`
    (`"TPFS"` header + 386-bit species mask) into RAM, falling back to the compiled-in `flashset.h` if missing or invalid
    (also reloaded on `sdDirty` in `ensureMon()`). Swapping the 1.75C's available species now only requires flashing the
    `ffat` sprite image — no firmware rebuild needed.
  - **Local browser pet picker (`uv run tools/pick_pets.py`):** zero-dependency web UI showing all 386 Gen 1–3 species
    with pixel-art thumbnails from `thumbs.bin`, live 8 KiB FAT cluster storage meter (~24.04 MiB usable for sprites),
    generation/search/selected filters, presets, one-click evolution-line toggling (including branched and cross-gen
    lines), and one-click Save / Build / Flash with live output streaming.
  - **`tools/flash_image.py`:** bundles `/mons/flashset.bin` into every `ffat` image and allows custom `tools/flash_set.txt`
    rosters without requiring `flashset.h` to be regenerated.

## [4.33] - 2026-12-18

### Fixed

- **Instant PvP Special Meter taps:** route `LUI_PVP_FIGHT` presses through the same direct press-down path in
  `handleTouch()` as Gym/Wild battles (`battleOpen()`), bypassing the lift-debounced gesture recognizer so rapid taps
  to charge the 5-pip Special Meter register 100 % reliably.

## [4.32] - 2026-12-18

### Added

- **Multiplayer Link 4v4 PvP Battles (`docs/LINK.md` §5, `pvp.h`):** two connected boards can now battle 1v1 up to 4v4
  over ESP-NOW.
  - **Parallel 1–4 team picker & rulesets:** pick 1–4 hatched pets from Home (awake or asleep) and Box (not travelling)
    in order and tap Ready. Supports **Open** (real levels capped at 100) and **Fair Lv 50** (all pets set to Lv 50,
    keeping species, genes, and real training).
  - **Synced combat & 6 s KO counter-pick (`PvpRun`):** Host runs the deterministic `Battle::beginCarry` engine and
    streams `LMSG_BT_TURN`; both players tap locally for their 5-pip Special Meter (`LMSG_BT_SPECIAL`, `+30%` power,
    2-attack cooldown), carry-over HP, and Sudden Death at attack 21. On KO with 2+ surviving pets, the knocked-out side
    gets a 6 s (`PVP_PICK_MS`) counter-pick overlay (`LMSG_BT_PICK`, defaults to next alive on timeout); with 1 left, it
    enters immediately. Off-board remote species (e.g. Gen 2/3 on a 1.75C) render scaled, window-clipped `thumbs.bin`
    sprites matching PMD fighter scale.
  - **Free entry, daily rewards & Rematch:** 0 ENE / 0 FOOD cost; up to 3 rewarded battles/day (tracked in NVS `"lnk"`
    independently of playdates) grant winner `+30` growth min, `+3` bond, home `+15` JOY, `+20` coins (loser `+15` growth
    min, `+1` bond, home `+5` JOY, `+5` coins), then friendly matches. Result screen offers **Rematch** / **Done**.
  - **Single-board `LINKBOT battle` (`PvpBot`):** full in-memory 4v4 opponent supporting Host and Guest roles + Rematch.

## [4.31] - 2026-12-18

### Added

- **Multiplayer Link 1v1 Playdates (`docs/LINK.md` §4, `playdate.h`):** two connected boards can now run a synced
  50-second playdate between any two hatched pets (Home or Box, not travelling).
  - **Parallel pet picker & Ready:** choose 1 hatched pet on each board, with a daily reward counter (`3/day` persisted
    in NVS `"lnk"` with CRC-16).
  - **Synced 50 s yard scene & live emotes:** shared-seed choreography (walk-in greet, 3–4 randomized activities —
    hop, chase, ball pass, nuzzle, type-particle sparkle show — 8 s gift exchange & unwrap, and goodbye) plus live tap
    emotes (`LMSG_PD_EMOTE`) shown on both screens. Off-board remote species (e.g. Gen 2/3 on a 1.75C) render their
    `thumbs.bin` sprite scaled up and foot-anchored to match PMD sprites.
  - **Free gifts, stats & Friendship Egg (`EGO_FRIEND = 5`):** up to 3 rewarded playdates/day grant `+20 JOY` (if Home),
    `+4 bond`, `+15 growth min` (Home or Box), 1 free Tamagotchi-style gift item weighted toward the friend's favourite
    berry (no Backpack items spent), and a Friendship Egg roll (`10%` at bond 0 to `60%` at bond 100 of the friend pet,
    board-agnostic species fallback). Stored in `cegg4` / `PetRecord` with no blob size change.
  - **Single-board `LINKBOT playdate`:** extended the in-memory test bot to send `PD_READY`, `PD_START`, and periodic
    `PD_EMOTE` frames.

## [4.30] - 2026-12-17

### Changed

- **Wider 4-icon home dock spacing:** spread the 4 dock buttons further apart along a larger bottom arc (radius 195 px,
  inner pair at ±50, +188, outer pair at ±122, +152) so the Spanish labels (`Juegos`, `Mochila`, `Tienda`, `Enlace`)
  have clear breathing room without overlapping each other, the neighbouring icons, or the 5-row pet menu. Updated the
  matching yard walk mask zones (`yard.h`, `tools/pack_yard.py`).
- **Spanish Playdate label:** changed the Spanish Link Playdate string from `"Cita"` to `"Cita de juegos"` (keeping
  `"Playdate"` in English) and added 2-line card wrapping plus tight header/subtitle fitting on the Link screens so the
  longer phrase stays readable at size 2.

## [4.29] - 2026-12-17

### Added

- **Multiplayer Link core (ESP-NOW) and 4-button home dock (`docs/LINK.md`).** Two nearby boards (2.16 and/or 1.75C)
  can now discover each other directly over ESP-NOW without a Wi-Fi router or pairing.
  - The home yard dock now has a 4th button (**Link** / **Enlace**, teal) alongside Games, Bag and Shop;
    **Play → Battle** now opens Gyms directly (retiring the old 2-card Battle submenu).
  - **Trainer Name:** prompted on first Link open and editable anytime via the Link screen pill (persisted in NVS
    `"tname"`, reusing the on-screen keyboard).
  - **Discovery, invite and rematch lobby:** pick Battle (with an Open / Fair Lv50 toggle) or Playdate, see nearby
    boards with their Trainer Name and lead pet thumbnail, send/accept 10 s invites, elect Host/Guest by MAC with a
    shared seed, stay connected for Rematch, and cleanly shut down the radio on exit or after 5 s of silence.
  - Serial debug commands: `TNAME [name]`, `LINK`, `LINKOPEN [battle|playdate]`, and `LINKBOT` (in-memory simulated
    peer for single-board testing).

## [4.28] - 2026-12-17

### Fixed

- **1.75C: turning the board off with PWR (hold 4 s) no longer freezes the game.** The 1.75C has no clock
  chip, so the power-off used to wipe the time: on the next start the clock had to be set again and the
  pets' time stood still while it was off. Now holding PWR 4 s puts the board into a deep sleep that keeps
  the clock running; a short PWR press turns it back on, the time is right, and the pets catch up on the time
  off (needs, sleep, growth, eggs) the same way as on the 2.16. The screen, touch, motion sensor and speaker are
  off while it sleeps. Holding PWR 10 s still cuts the power completely (for a frozen board); that one, or a
  flat battery, still loses the time.
- New serial commands on the 1.75C: `OFF` (same as holding PWR 4 s) and `OFF s` (also turns back on by itself
  after s seconds, for testing). `TIME` also prints how the board last started (`boot reset= wake= clock=`).

## [4.27] - 2026-12-17

### Changed

- **The Box turns its pages the same way as the Pokédex.** Swipe left for the next page and right for the previous
  one; swiping right on the first page takes you home. That holds with one page too: swipe right to leave. v4.26
  had the page swipes the other way round, which felt backwards next to the Pokédex.

## [4.26] - 2026-12-17

### Changed

- **The Box swipes like the Pokédex in a mirror.** The Box sits to the left of home, so with two pages you now swipe
  right for the next page and left for the previous one, and swiping left on the first page takes you home. Before,
  a left swipe closed a one-page Box but turned the page in a two-page Box, and swiping right (the way you came in)
  closed it.

## [4.25] - 2026-12-17

### Changed

- **Swipes are more reliable.** A swipe that curves a little, as a thumb swipe usually does, now counts by its main
  direction. Before, a long swipe with some vertical drift did nothing. A slow, deliberate drag (up to 1.2 s) also
  counts now. Swipes are still decided when you lift your finger.
- **A tap where your finger slips is no longer a swipe.** A swipe now needs about 1 cm of travel (95 px; measured
  on the board, real swipes go 110 px or more and slipping taps 60-85 px).

### Fixed

- **A swipe or press could break in two.** The touch chip sometimes skips one reading mid-gesture, and that was
  taken as lifting the finger: the swipe became a tap plus a short stub. One missed reading no longer ends the
  gesture.

### Added

- **Serial `TOUCHLOG 0|1|2`.** `1` prints a `GESTURE` line each time you lift your finger (what it was, how far
  and how long it moved, missed readings, the longest gap between readings); `2` also prints every reading.

## [4.24] - 2026-12-15

### Added

- **TamaPoke now runs on a second board, the Waveshare ESP32-S3-Touch-AMOLED-1.75C.** It has its own build
  (`pio run -e tamapoke175c`); the AMOLED-2.16 build is unchanged. The round 466 screen is used edge to edge.
  Because this board has no microSD slot, the sprites live in its 32 MB flash (`tools/flash_image.py --flash`),
  so only the species in its set (`tools/flash_set.txt`, Kanto 1–151 by default) appear there. Eggs, wild
  encounters, evolutions, starters and the stages only use those species, and the Pokédex counts only them.
- **No clock chip on the 1.75C.** The board keeps time while it has power. After a full power-off it asks you to
  set the clock again (also right after you pick your first Pokémon on a new save), and the clock can only move
  forward until you do.
- **The 1.75C has no USER key.** BOOT is Back, PWR switches views, and brightness is set on the settings screen.
- **Serial `IMUREC <s>` / `IMUREC?`.** These record the motion sensor for up to 5 minutes to the SD card (flash on
  the 1.75C), so a walk can be recorded without the USB cable, then print it in the same format as `IMULOG`.

### Changed

- **When PWR turns the screen off, only PWR turns it back on.** Touching the screen, BOOT and USER no longer wake
  it, so it stays dark in a pocket. In the screensaver a tap or BOOT still wakes it, as before.
- **Steps: pocketing the board no longer adds steps.** The first 3 steps of each walk no longer count, because
  putting the board in your pocket as you set off looked like about 3 steps. A 100-step walk now reads about 100.

### Fixed

- **Tilting works on the 1.75C.** Its motion sensor is mounted turned 90°, so tilting sideways did nothing and
  tipping it forward steered instead. The yard walk and the sled now follow a sideways tilt, as on the 2.16.
- **The burn-in shift on the 1.75C no longer slows the screen.** When the picture is shifted sideways it is sent
  in one go again (53 ms per frame → 25 ms).

## [4.23] - 2026-12-10

### Changed

- **BOOT is now Back, and USER cycles brightness.** The physical **BOOT** button now closes the topmost menu, card,
  or minigame (matching boards that only have PWR and BOOT buttons, such as the AMOLED-1.75), while the **USER** button
  steps through the 4 brightness levels. Both buttons still wake a dimmed or dark screen on the first press.

## [4.22] - 2026-12-10

### Added

- **Choose your starter's generation on a new save.** The starter selection screen now lets you switch between
  **KANTO** (Bulbasaur, Charmander, Squirtle), **JOHTO** (Chikorita, Cyndaquil, Totodile), and **HOENN** (Treecko,
  Torchic, Mudkip) by tapping the region pills at the bottom or swiping left/right.

## [4.21] - 2026-12-10

### Added

- **Choose how a pet evolves.** Gloom, Poliwhirl, Slowpoke, Eevee, Tyrogue, Wurmple and Clamperl now open a picker
  when they evolve: browse the forms (NEW marks the ones you haven't registered), then tap Evolve, or Keep form to
  stay as you are. Nincada evolves into Ninjask and, if the Backpack has room, leaves a Shedinja egg behind (it hatches
  in 30 minutes at Lv.20).

### Changed

- **Spanish says "mascota" instead of "bicho".** The Revive hint in the Backpack ("Salva a una mascota moribunda"),
  the travel hint when the Box is empty and the five medal descriptions about your pets ("Mascotas al Nv.10" and so
  on) now say "mascota". The Bug type keeps its official Spanish name, BICHO.

### Fixed

- **Feeding from the pet menu is instant.** The food is eaten as soon as you tap it and the need bars update right
  away; the pet still takes a bite in the yard. A half-second pause between feeds stops double taps.

## [4.20] - 2026-12-09

### Added

- **The Box grows.** The Box starts with 4 slots and grows to 12: buy Box Space on the Shop's Home page. Slots 5 and 6
  cost 400 coins, slot 7 needs the 4th gym (600), slot 8 the 8th gym (800), and slots 9-12 the 2nd, 4th, 6th and 8th
  hard gyms (800 each). The Box shows 6 slots per page (swipe or tap the arrows) and the Team picker shows 8 per page.
  Saves from earlier versions keep every pet and egg they had in the Box. New serial command `BOXCAP n`.

### Changed

- **Backgrounds are now Zones.** The Shop card and the picker say Zones (ES "Zonas"), and the picker shows each zone's
  type badge under its name.
- **The Dragon Shrine zone costs 800 coins** instead of 400.

## [4.19] - 2026-12-08

### Changed

- **Wild pets match the zone.** 8 in 10 wild encounters are now a pet of the current zone's type, and a regular Lure
  always brings one (plain ground still mixes every type).

### Added

- **Special pets are unlocked, not random.** Fossils, pseudo-legendaries and legendaries no longer turn up in mystery
  eggs or ordinary wild encounters until you unlock their group:
  - Fossils (Omanyte, Kabuto, Aerodactyl, Lileep, Anorith): collect 5 Fossil Shards from walk finds and trips. The
    fifth forges a Fossil Lure.
  - Pseudo-legendaries (Dratini, Larvitar, Bagon, Beldum): beat the Dragon Gym (the 8th normal gym) for a Dragon Lure.
  - Legendaries, in three tiers: Gen 1 at 15 Souvenirs and 4 badges, Gen 2 at 25 Souvenirs and 8 badges, Gen 3 at 35
    Souvenirs and 4 hard-gym badges. Each tier gives a Legendary Lure.

  Once a group is unlocked it also appears now and then in the wild, and extra Dragon and Legendary Lures can drop
  from gyms, 6 h trips and the 10,000-step goal. The USER screen has a new Unlocks page that shows your progress.
- **Special Lures.** A Fossil, Dragon or Legendary Lure calls a pet from its group, unregistered ones first. You fight
  a legendary with up to 2 of your pets. Each group has its own sign in the yard: a glowing amber rock, a blue
  shimmer, or a golden-violet rift with its own sound.
- **Trips bring back more.** A trip can bring back an egg of the destination's type (10 / 25 / 50 % for 1 / 3 / 6 h;
  it hatches in 2 h and shows "?" and Travel in the egg picker) and a Fossil Shard (10 / 20 / 35 %). The trip's wild
  encounter now comes from the destination, not from your own zone.

## [4.18] - 2026-12-08

### Added

- **Nine new yard backgrounds, one for every type.** Frozen Glacier (Ice), Dojo Courtyard (Fighting), Canyon Dunes
  (Ground), Astral Sanctum (Psychic), Amber Hollow (Bug), Dragon Shrine (Dragon), Moonlit Hollow (Dark), Iron Foundry
  (Steel) and Enchanted Glade (Fairy), 400 coins each in the Shop. That makes 18. Saves from earlier versions keep the
  backgrounds they own.

### Changed

- **Each background has one type.** Wild pets on a background lean to its type, and every type now has a background
  of its own. The Ruins became the Ghost background, with gravestones and will-o'-wisps.
- **Pets stop at level 100.** A Rare Candy can no longer be used on a level-100 pet.
- **Hatch from the Backpack with both homes full.** The egg card's Hatch button also works when both homes are taken
  and the Box has room: it asks which pet or egg goes to the Box to make space.
- **Box swaps work for eggs too.** Waking a pet or an egg from the Box when both homes are taken asks which one to
  swap with, and an egg's card in the Box has a Swap button for each home. An egg left in the old hidden incubator
  moves into the Box, or back to the Backpack if the Box is full.
- **Spanish says "Liberar" instead of "Soltar"** when you release a pet.

### Fixed

- **Small pets in the yard are no longer oversized.** Sprites with an idle height of 16 px or less (such as Taillow,
  Krabby, Diglett, Voltorb, Igglybuff, Trapinch, Spheal, and others) used to jump to integer scale 3 (3.9x with the
  yard's 1.3x multiplier), making them noticeably larger than bigger pets like Larvitar (2.6x). All normal and small
  sprites now share the same 2.6x scale in the yard; only huge sprites (> 52 px) scale down to 1.3x.

## [4.17] - 2026-12-08

### Fixed

- **Catching works until the Backpack holds 30 eggs.** After beating a wild pet, the Poké Ball no longer says
  "No room for another egg" once 4 capture eggs (or 9 capture and heir eggs) are waiting. Every egg in the Backpack,
  up to 30, keeps its species and shows by name in the egg picker. Saves from earlier versions carry over.

## [4.16] - 2026-12-06

### Added

- **Eggs in the Box.** An empty Box slot can hold an egg, so the 8 places (2 homes + 6 Box slots) can be eggs
  too. A Box egg is frozen: its timer doesn't run. Tap an empty slot and pick **Add an egg** to move one from the
  Backpack (the egg picker opens with **To Box**), or store the egg in your yard like a pet: it keeps the time it
  has left and carries on when you wake it. Tap a Box egg to see it (its name for capture and heir eggs, otherwise
  "Mystery egg", and the time left) and **Wake** it into an empty home; with both homes taken it says "Needs a free
  home". A mystery egg from the Backpack stays a mystery in the Box and gets its species when it wakes; an egg from
  the yard keeps its species and shiny roll, so moving it never re-rolls it.
- **Tap the egg in the Backpack to see your eggs without hatching them.** The picker shows **Hatch** only when a
  home is empty and **To Box** only when the Box has room (it goes to the first empty slot); with neither it is
  just a list.
- **You can now hold up to 30 eggs** in the Backpack (was 9). Up to 9 of them keep their name (capture and heir
  eggs); an heir egg beyond that counts as a mystery egg. Captures still stop at 4 waiting, and the Poké Ball also
  says there's no room while 9 named eggs are waiting, so a capture never turns into a mystery egg.
- **Serial:** `BOX` lists egg slots as `egg <dex|?> <cap|heir|mystery> <min left>`; `EGGBOX <i|M> <k>` puts
  Backpack egg i (or a mystery one) into Box slot k; `STORE <k> [s]` stores a yard egg and `WAKE <k> [s]` wakes a
  Box egg into an empty home.
- **Storing asks clearly:** storing the egg in your yard asks "Store the egg?", and the store dialog says "Home
  stays empty" whenever no egg is waiting to take its place.

### Changed

- **Storing a pet in the Box leaves its home empty;** pick the next egg with **Hatch an egg**. Only an egg that
  was waiting in that home's incubator comes back by itself.

Save data: a Box egg uses the same 55-byte slot record with version 2 (pets keep version 1). Older firmware
shows an egg slot as "?" and never overwrites it, so going back and forth keeps the egg. Going back to an older
firmware keeps at most 9 eggs in the Backpack (it caps the count on load); Box eggs survive as "?". A new key `boxE` marks
an egg move in progress; a power cut at any point leaves at most one extra egg, never a lost one.

## [4.15] - 2026-12-06

### Fixed

- **Serial `EGGPICK` hatches into the empty home slot** instead of refusing: the game moves the focus off an
  empty home on its own, so the old "focused slot must be vacant" rule could never pass on the board.

## [4.14] - 2026-12-06

### Added

- **Choose which egg to hatch.** "Hatch an egg (N)" on an empty home and the egg in the Backpack open an egg
  picker, one egg per page (arrows or swipe, then **Hatch**). With only one choice the egg comes home at once.
- **Known eggs are named.** An egg from a wild capture and the egg a pet leaves when it dies show their species
  ("Pikachu egg"), painted in its type colours, with where they came from (Wild capture / Heir egg) and how long
  they take in the yard (30 min / 2 h). The shiny roll stays a surprise. Walking, gift, farewell and stage eggs
  share one "Mystery egg xN" page: their species is still drawn when they come home.
- **Serial:** `EGGS` also lists the Backpack's known eggs and mystery count; `KEGG <dex> <cap|heir>` adds a
  known egg (debug); `EGGPICK <i|M>` hatches known egg i (or a mystery one) into the empty focused home.

### Fixed

- **An heir egg no longer forgets its species.** If the egg a pet left when it died was waiting in its incubator
  (you woke a Box pet) and went back to the Backpack, it became a random egg; now it stays that species.

Save data: the Backpack's capture eggs (`cegg2`) become the known-egg list `cegg3` on the first start, with
every capture egg kept. `cegg2` stays as a copy of the capture eggs, so an older firmware still sees them, and
coming back from one picks up the captures it changed while keeping the heir eggs.

## [4.13] - 2026-12-06

### Changed

- **Wild Pokémon top out at level 80,** and Mew and the Gen 2/3 legendaries at level 90 (they used to reach 100).
- **Play panel sorted by stat.** The top row is Swinging bag, Waterfall, Ball, Battle and the bottom row is
  Combos, GUARD, Sled, Travel, so each column trains the same stat (ATK, DEF, SPD).
- **GUARD's direction change is red.** The new dividers, the ring and the new number are red instead of gold, so
  they no longer look like a PERFECT.

## [4.12] - 2026-12-06

### Changed

- **Screensaver coins use the coin icon** instead of the word "coins".
- **GUARD gives a little more slack:** a shot hits when its centre reaches the shield ring, not its edge, so you
  have slightly more time to block.
- **GUARD announces new directions:** before switching from 4 to 6 and from 6 to 8 directions, the game waits for
  the shots in the air, pauses briefly and shows the new dividers in gold with the new number.

## [4.11] - 2026-12-06

### Added

- **GUARD (BLOQUEO in Spanish), a second DEF game.** Shots fly in from the edge of the screen toward your
  Pokémon; tap the part of the ring they come from to raise a shield. Block in the last moment for a PERFECT.
  4 directions at first, then 6 and 8, and later two shots at once. 40 shots or 3 misses; the DEF you earned is
  paid even if you run out of lives. Up to 18 DEF per session, plus coins. Serial `GUARD`.

### Changed

- **The waterfall gives one DEF number, up to 18.** Its separate bonus is folded into the main score (time in the
  drifting band counts double), so a great session now gives up to 18 DEF instead of 8 + 3.
- **The Games menu has 8 cards**: two for each stat, plus Battle and Travel.

## [4.10] - 2026-12-06

### Changed

- **Coins moved to the screensaver.** The home screen no longer shows the wallet at the top; the screensaver now
  shows your coins in dim grey under today's steps. The Shop and Backpack still show them.

## [4.9] - 2026-12-06

### Removed

- **No more yellow berry.** It looked too much like the Golden Berry. It is gone from the Shop, the Backpack, the
  food list and every drop (finds, gifts, trips, wild and gym loot). Yellow berries you already had become orange
  berries (up to the usual cap), wrapped yellow gifts become orange, and Pokémon whose favourite was yellow now
  love orange.

## [4.8] - 2026-12-06

### Changed

- **More wild Pokémon on walks.** Walking now rolls for a wild encounter at 2 000, 4 000, 6 000, 8 000 and 10 000
  steps (was 3 000 / 6 000 / 10 000), each with a 70 % chance (was 50 %).
- **Steps earn coins.** Every 20 steps give 1 coin, for the first 10 000 steps of each day (up to 500 coins a day,
  on top of the step-goal coins and outside the daily minigame cap).
- **Lures are more common.** They can now come from walk finds and gifts (5 %) and from wild battles (10 %), and
  are more likely as gym loot (10 → 15 %) and from trips.

## [4.7] - 2026-12-06

### Added

- **Type badges.** The Pokédex detail page and the Stats page of the pet card show the species' type(s) as coloured
  pills (FIRE / FUEGO, WATER / AGUA, ...), one colour per type. Unregistered species still show nothing.

## [4.6] - 2026-12-06

### Changed

- **Spanish battle text says "¡Es súper efectivo!"** and "No es muy efectivo..." instead of "Es muy eficaz!" /
  "No es muy eficaz...".
- **Minigames only close with the USER key.** Tapping the top of the screen no longer quits a game without a
  reward, so tapping the score in the ball game (or the ball when it flies up there) no longer closes it.

### Fixed

- **Sounds play again when both pets are asleep.** The amplifier was switched off while the pets slept and was too
  slow to wake for short sounds, so shop purchases and taps were silent. It now stays on while the screen is awake.

## [4.5] - 2026-12-06

### Changed

- **The home buttons are spread a little wider.** Games sits further left and Shop further right, still on the
  curve of the screen; Bag stays in the middle.

## [4.4] - 2026-12-05

### Fixed

- **A wild pet that just appeared is no longer lost if the board restarts right away.** The encounter (and the day's
  roll) is saved the moment it appears, so a restart within the first couple of minutes keeps it and the daily
  roll is not repeated.

## [4.3] - 2026-12-05

### Added

- **8 hard gyms.** Once all 8 gym badges are won, a second "Hard gyms" / "Gimnasios expertos" page opens in
  Games → Battle → Gym: Glacier (Ice/Water), Storm (Fire/Electric), Jungle (Grass/Ground), Dojo (Fighting/Flying),
  Mystic (Psychic/Fairy), Iron (Steel/Rock), Shadow (Dark/Ghost) and Citadel (Dragon/Steel). Each has **4 foes**
  (3 minions and the boss), levels 80 to 100 and training 80 or more, and needs the previous one. A first clear
  pays 100 coins, two gifts, a new badge, +1.5 h of growth and bond for the team; a repeat the next day pays 20.
- **Second badge page** for the 8 hard badges, and a new **Hard champion** medal (3 / 6 / 8 hard badges). Your
  medals are carried over as they are.
- Wild pets get stronger levels once you win hard badges (their training stays the same).

### Changed

- **Gen 2 and Gen 3 pets now fight in the 8 normal gyms** (Bayleef, Croconaw, Typhlosion, Ampharos, Gardevoir,
  Scizor, Flygon, Salamence and more). Bosses, levels and training are unchanged. Aerodactyl left the Dragon gym
  (it is a wild-only pet).
- Immunity stays real: a pet whose every type the foe is immune to does no damage. Build a team that can hit.

## [4.2] - 2026-12-05

### Changed

- **Same stat words in English and Spanish: ATK, DEF and SPD.** Spanish no longer says FUE/VEL or
  FUERZA/DEFENSA/VELOCIDAD, and English training results say "ATK +N" instead of "STR +N".
- **The home training furniture is now called "Training set" / "Entrenamiento"** (top tier "Training rig" /
  "Equipo completo"), so "Gym" only means the battle gyms.
- **New Battle menu.** The Stages card on the Games panel is now **Battle / Combate** and opens two choices:
  **Gym / Gimnasio** (the 8 stages, now called gyms) and **Multiplayer / Multijugador**, which says "Coming soon"
  until battles between two boards exist. Back from the gym list returns to the Battle menu.
- **Bigger home buttons with names.** The three buttons at the bottom of home are about 10 % bigger, follow the curve
  of the screen and have a label above each: Games / Juegos, Bag / Mochila, Shop / Tienda. The Play panel is now
  titled Games / Juegos. Pets no longer walk under the labels.

## [4.1] - 2026-12-05

### Changed

- **The Shop's buy window shows how many you already have** ("Owned: 3/30", "Tienes: 3/30"), so you can see
  whether the item is worth buying before you pay.
- **The screen saver now waits 5 minutes** instead of 2 (the screen dims 30 s before it), and it shows **both home
  pets** side by side plus **today's steps** under the clock. Two very wide pets are drawn at half size so they
  never overlap.

## [4.0] - 2026-12-05

### Added

- **235 new pets: all of Gen 2 (Johto, 152–251) and Gen 3 (Hoenn, 252–386).** The Pokédex now has 386 species.
  They hatch from eggs, appear in the wild and come as gifts alongside the Kanto ones. The Gen 2 and Gen 3
  legendaries (Raikou, Entei, Suicune, Lugia, Ho-Oh, Celebi, the Regis, Latias, Latios, Kyogre, Groudon,
  Rayquaza, Jirachi, Deoxys) only appear as rare wild pets, like Mewtwo and Mew. Species data and tooling come from
  the community fork [DylanPDao/TamaPoke](https://github.com/DylanPDao/TamaPoke).
- **New evolutions for Kanto pets.** Golbat → Crobat (Lv 25), Onix → Steelix, Scyther → Scizor, Seadra → Kingdra,
  Porygon → Porygon2 (Lv 40) and Chansey → Blissey (Lv 25). A pet already past that level is offered the
  evolution. Baby pets (Pichu, Cleffa, Igglybuff, Tyrogue, Smoochum, Elekid, Magby, Azurill, Wynaut) grow into
  their older forms, and Eevee can also become Espeon or Umbreon.
- **Pokédex pages by region.** The gallery shows Kanto (10 pages), Johto (7) and Hoenn (9); tap the region label
  under the grid to jump to the next region. The title reads `POKEDEX n/386`.

### Changed

- **Modern type chart with 18 types.** Dark, Steel and Fairy join the 15 Kanto types, and the chart follows today's
  rules (Ghost hits Psychic hard, Dragon does nothing to Fairy). Some Kanto pets changed type: Clefairy and Clefable
  are Fairy, Magnemite and Magneton are Electric/Steel, Jigglypuff, Wigglytuff and Mr. Mime gain Fairy. The power
  plant now favours Electric/Steel pets and the toxic district Poison/Dark.
- **Your save is upgraded on first start.** The Pokédex and the captured-egg queue move to a bigger format; nothing
  is lost. Flashing an older firmware afterwards shows an empty Pokédex.
- **SD card:** the sprite set is now about 120 MB (Gen 1–3, normal and shiny). Copy `tools/sdcard/mons/` to the card
  or use the web installer, which now loads one sprite pack per region (tick the ones you want).

## [3.34] - 2026-12-05

### Changed

- **Sound keeps working while both pets sleep.** Taps, menus, games and alerts used to go silent as soon as both home
  pets were asleep (the speaker amplifier was switched off). Now the board plays sounds as usual; the amplifier still
  turns off when idle to save battery. A wild pet in the yard still waits for a pet to wake before it chirps.

## [3.33] - 2026-12-02

### Changed

### Added

- **Energy Drink, a new Backpack item that keeps a pet going through a gym session.** Drinking one fills ENE to
  100; for the next hour ENE doesn't drop at all (the gym, minigames and the normal drain cost nothing), then for
  2 more hours it drops 3 times slower. A second drink refills ENE and restarts the 3 hours. It can't be given to a
  sleeping pet or with the clock unset. The ENE bar in the pet menu turns blue for the first hour and gets a blue
  outline for the slow 2 hours; the gym's hour cards show the ENE cost in blue while a drink is active.
- **Where to get it:** the Shop sells a pack of 3 for 50 coins (hold up to 30); it also comes from trips, wild
  battles and random finds. Serial: `DRINK` (give one to the focus pet), `DRINK n` (set the count); `STATS` shows
  the drink's phase and minutes left.

### Changed

- **Shop page 1:** the Energy Drink takes cell 9, so the Backgrounds card moves one place along.
- **Trip, wild-battle and find odds** make room for the drink (fewer Golden Berries, cakes and vitamins).

## [3.32] - 2026-11-30

### Changed

- **The sled run trains SPEED faster.** Each run now gives 3 SPEED for every 8 rows dodged, so a score of 40 earns about +15 SPEED (it was +10). The cap stays at +20 per run, now reached at 54 rows.

## [3.31] - 2026-11-30

### Changed

- **Gentler PERFECT shake.** A PERFECT hit still knocks the swinging bag harder than a GOOD one, but the shake is about half as strong as before.

## [3.30] - 2026-11-30

### Changed

- **Swinging bag: you can see the grade.** The hit zone shows a wide green GOOD band with a narrow gold PERFECT core. PERFECT now flashes big gold text with a star burst, a strong knock and a bright three-note chime; GOOD shows smaller green text; a MISS shows red text and a red X on the bag. The swing also speeds up sooner (top speed at 60 points instead of 90, and a bit faster).
- **Combos: two lives.** A wrong punch or a timeout shows a big red X for 0.6 s and costs a life, then the same round is shown again. The second mistake ends the session. Replayed punches don't score twice.
- **Combos look and sound.** Rounds start at 2 punches, a "Match the sequence!" message opens the game, a cleared round plays a cheerful rising jingle, the background is a plain gym for every Pokémon, the uppercut zone is green and the left jab is purple (red now means a wrong punch).

## [3.29] - 2026-11-30

### Changed

- **The training bag is now a timing game.** The bag swings in front of your Pokémon: tap when it passes through the glow. PERFECT gives 3 points, GOOD 2, five hits in a row start a combo bonus, and the swing speeds up as you score. 3 misses (or 40 swings) end it. ATK +1 per 6 points, up to +18. Sessions with no points give no joy or bond.

### Added

- **Combos, a second ATK training.** Your Pokémon shows a series of left jabs, right jabs and uppercuts; repeat it by tapping the three zones. Each round adds a punch (3 up to 12). A wrong punch or 3 s without a tap ends it. ATK +1 per 2 punches landed, up to +18. The Play panel now has 4 cards on top (ball, stages, bag, combos) and 3 below.
- Each game keeps its own record (best bag score, most punches). Serial: `BAG [points]`, `BAG?`, `COMBO [round]`, `COMBO?` (test runs, no reward).

## [3.28] - 2026-11-30

### Changed

- **Gym sessions train every stat.** Every 10 minutes of a gym session now gives +1 to each of ATK, DEF and SPD
  that is still under the gym's cap, instead of only the lowest one. The energy cost is unchanged (8 ENE per
  hour); the gym's own training while you're away still raises only the lowest stat.

## [3.27] - 2026-11-28

### Changed

- **A farewell now happens when you release a pet that is ready for it.** The Farewell button in the pet menu, the
  "!" over a ready pet and the "Stay together" dialog are gone. Releasing a pet in its final form that is at least
  3 days old (asleep too) plays the farewell instead of a plain goodbye: the farewell egg, the medal and the blessed
  next egg, as before.
- **Every farewell also gives 2 Lures** as a gift, next to the farewell egg (lost if the Lure slot is full, and the
  notice says so).

## [3.26] - 2026-11-28

### Changed

### Added

- **Tap the toy or the gym to use them.** In the yard, tap your toy or gym set, then choose the pet (the chooser is
  skipped when only one pet can go).
  - **Toy:** the pet walks over and plays, +10 / 15 / 20 JOY by toy tier. Then it waits 10 min before it can play
    again ("just played").
  - **Gym:** choose 1 h, 2 h or 3 h. The pet stays at the gym and gets +1 to its lowest training stat every
    10 min (6 points an hour), costing 8 ENE an hour. If all its stats are already above what this gym can train
    (25 / 40 / 60 by tier), or it's too tired, a message says so and it doesn't train. The session ends early at the
    cap or when ENE runs out, stops at bedtime (hours past 23:00 are greyed out), and keeps running with the screen
    off. While training the pet can't play minigames or battle, and its menu shows Stop with the minutes left. A
    summary of the points shows when it's done.
  - Serial: `GYMS <slot> <h>`, `GYMS`, `GYMS stop <slot>`, `TOYP <slot>`; `UPG` also prints sessions.

## [3.25] - 2026-11-28

### Changed

### Changed

- **Pet interactions wait for you.** Scenes between your two pets that come due while the screen is off (or dimmed,
  or on the saver) are saved in a queue of up to 3 and play when you turn the screen on, one at a time, 30 s
  apart. Scenes older than 3 h are dropped. Serial: `PAL` prints the queue, `PALQ <scene>` adds one.
- **Release has its own page.** Long-touching a pet no longer opens the release dialog. Open the pet's Status card
  and swipe to the new last page: hold the red "Hold to release" button until it fills up (2 s), then confirm in
  the "are you sure?" dialog. Serial: `RELHOLD` fills it for the focused pet.

## [3.24] - 2026-11-28

### Changed

### Changed

- **Trips pay more, and the long trip is 6 h.** A 1 h trip now brings 100 coins, 3 h brings 250 and the long trip,
  cut from 8 h to 6 h, brings 500. A pet already away on an 8 h trip comes back once 6 h have passed.
- **Captured Pokémon hatch in 30 min.** The egg you get from a wild capture now hatches in 30 minutes instead of
  2 hours (other eggs keep 2 h). Shaking still helps, but at most halves the time (15 min).
- **Smaller yard egg.** The egg in the yard is drawn a third smaller (2x instead of 3x), with a matching tap area
  and shadow.

## [3.23] - 2026-11-25

### Changed

- **Smoother minigames: about 17 fps instead of 11-12.** The ball, punching bag, sled, waterfall and battle now draw a
  frame every 60 ms instead of every 85 ms, and play at exactly the same speed as before: the pet following the ball
  and the bag's shake now run on the clock instead of per frame. The sled, waterfall and battle also no longer run a
  few percent slow, which they did when a frame took longer than 85 ms.
- **Faster screen updates everywhere.** Each frame now reaches the panel in about 25 ms instead of 57 (the next piece
  of the image is prepared while the previous one is being sent), so the yard and menus spend half the time on it.
- **`PERF` shows frame timing.** Two new lines, `frame game` and `frame all`: frame period, whole draw, prep and panel
  send (average and max since the last `PERF`).

## [3.22] - 2026-11-23

### Added

- **Your two pets now interact in the yard.** While you watch the yard, they greet each other when they meet
  (a heart, a note or a "!"), and two or three times an hour they play together: chase, hop in sync, nuzzle,
  kick the ball to each other if you own the toy, or the bigger one walks beside a much smaller friend. A happy
  pet cheers up a sad one, a pet sits by the other's egg or next to a friend napping in the evening, and two
  sleepers without beds curl up side by side (with beds, one sometimes rolls toward the other). Play scenes give
  both pets +3 JOY (4 a day each) and a cheer-up gives the sad one +8 JOY (2 a day). Sparkles take the colour
  and shape of the pet's type.
- **Harmless squabbles, now and then.** At most about once an hour: both want the same berry, an awake pet bumps
  a friend napping during the day (it stays asleep, just grumpy for a second), or both tug at the toy. They
  always make up with a heart a few seconds later, and nothing is lost.
- **New medal: Playmates** ("Companeros"), for play scenes and cheer-ups seen (10 / 50 / 200).
- Serial: `PAL` (director state), `PAL <scene>` (greet chase hop nuzzle toypass escort cheer eggsit sit sleep
  wait berry bump tug), `PALC` / `PALC seen` (perk counters, Playmates).

### Changed

- **Event-medal counters restart** (evolutions, farewells, marathon days, wild wins, captures, trips) because the
  medal data grew for Playmates. The tiers you already reached and the coins they paid are kept and are never
  paid twice.

## [3.21] - 2026-11-23

### Changed

- **Buying something in the Shop has its own sound.** Every purchase (items, yard maps and home upgrades) now plays
  a short coin "cha-ching" instead of the level-up jingle, so a confirmed purchase is easy to tell apart.

## [3.20] - 2026-11-23

### Added

- **Home upgrades: beds, a gym set and a toy.** Swipe past the item pages in the Shop to reach the new **Home**
  page. Each line has 3 tiers bought in order (beds 600/1000/1500, gym 800/1200/1800, toy 500/800/1200) and you
  keep them forever, for every pet. Beds make sleep restore energy faster (+7/+8/+10 a minute instead of +6) and
  give a good-morning JOY bonus (+5/+10/+15) after a full night that ends with the 09:00 wake-up. The gym set lets
  awake, well-cared-for pets train on their own: the lowest stat goes up by 1 every 60/45/30 minutes, up to
  25/40/60 and at most 4/6/8 points a day, for a little energy. The toy lets a pet that could be happier play on
  its own now and then (JOY +3/+4/+5, a few times a day). It all works with the screen off and while you're away.
- **Furniture in the yard.** What you buy shows up on every map: two beds side by side (one per pet), the gym and
  the toy. Pets walk to their bed when they fall asleep with the yard on screen and are found in it later, go
  work out at the gym (with the "ATK +1" popup), play with the toy, and stretch in the morning.
- Serial: `UPG` (tiers and today's counters), `UPG <line> <tier>`, `HOMESHOP` (opens the Home page), `HEVT <kind>
  <slot> <a>` (plays a yard visit).

### Fixed

- **Medal banners now show, and the poop sound plays.** Since the player medals arrived in v3.4 their banner was never shown (the coins
  were still paid), and the sound for a new poop almost never played.

Start a new save with this version: older saves aren't converted for these features.

## [3.19] - 2026-11-22

### Changed

### Fixed

- **A napping pet no longer wakes up right after leaving the Box.** The Box now remembers whether a pet was
  asleep for the night or just taking a nap. Before, every sleeping pet came out of the Box as a night sleeper,
  so one taken out during the day woke itself within a minute. Pets that were already asleep in the Box before
  this update come out as a nap: they keep sleeping until you wake them (or until night, then wake at 09:00).

## [3.18] - 2026-11-22

### Added

- **Feedback when the ball drops in the ball game.** A low "thud" plays, the ball squashes flat on the ground and
  kicks up a little dust puff, and the life you just lost flashes. The last miss keeps the game-over sound.

## [3.17] - 2026-11-22

### Changed

- **The ball game speeds up faster.** It still starts at 1.5x, but now reaches its top speed of 3.5x at 100 points
  (it was 3x at 120).

### Added

- **"Tap the ball!" hint** at the start of the ball game, until your first hit.
- **The ball game's result shows the SPD your pet gained** ("SPD +N", or a note when SPD is already at the max), like
  the sled.

## [3.16] - 2026-11-22

### Changed

- **The ball game starts 50 % faster.** The ball now starts at 1.5x speed instead of 1x, so the opening isn't slow
  any more. It still speeds up by the same amount with every point and reaches the same top speed (3x), now at
  120 points instead of 159.

## [3.15] - 2026-11-22

### Added

- **Four new yard backgrounds: Volcano, Power Plant, Sky Tower and Toxic District.** Buy them in the Shop for
  250, 300, 350 and 400 coins. A lava lake with glowing cracks, a power plant with pylons and yellow crystals, a
  stone platform above the clouds, and a factory district with smokestacks and a bubbling sludge river.
- **Nine travel destinations.** The new maps are trip destinations too, each with its own wild Pokémon on the road
  and a new trip event (lava, static spark, gust of wind, smog). Wild encounters favour Fire/Rock on the Volcano,
  Electric on the Power Plant, Flying on the Sky Tower and Poison in the Toxic District.
- **20 new souvenirs (45 in all).** Ember, obsidian, battery, magnet, gale feather, wind chime, gas mask, rusted
  crown and more. The Collection now has two pages: tap the arrows or the "1/2" label, or swipe up/down.

### Changed

- **Collector medal: Gold now means all 45 souvenirs** (tiers 5 / 20 / 45). Tiers you already earned are kept.
- Your souvenirs move to a bigger save slot on the first boot (kept with their dates). Going back to an older
  firmware loses the Collection.
- The new maps are files on the SD card (`/yard/06.bin`-`09.bin`, built with `tools/pack_yard.py`, sent with
  `tools/send_sd.py --yard`); without them the yard shows the meadow.

## [3.14] - 2026-11-22

### Added

- **Lure.** A new Backpack item (ES: Cebo) that calls a wild pet: use it and a wild encounter starts at once, straight
  into the intro and the fighter picker. If you back out, the wild pet waits in the yard for 6 hours like any other.
  It doesn't use up the day's own encounter. It can't be used while a wild pet is already out (the hint says so), and
  the Lure is kept. Lures aren't sold: about 1 in 10 boss items and 1 in 10 trip items is a Lure (the other drops
  are a little rarer to make room). Serial `LURE` (use one) and `LURE n` (set how many you have).
- Older firmware ignores Lures: if you go back a version you keep your other items, and the Lures come back when
  you update again. A Lure still wrapped as a gift, or in a trip result you haven't opened, is lost on the way back.

## [3.13] - 2026-11-22

### Changed

- **Nights are more restful.** Asleep between 22:00 and 09:00, FOOD and JOY now drop 1 every 16 minutes (it was every
  8), so a pet put to bed full at 23:00 wakes up at 9:00 with about 62 instead of 50. Daytime naps don't change.

## [3.12] - 2026-11-22

### Changed

- **Sleeping pets can fight.** In the stages' team picker (and when you face a wild pet) you can now pick any pet
  that isn't on a trip, including a sleeping one; it stays asleep after the battle. With every home pet asleep,
  the Play button now opens the stages instead of being greyed out.

## [3.11] - 2026-11-22

### Changed

- **More wild encounters.** The day's roll is now **60 %** (it was 30 %). Walking adds a **50 %** roll at
  **3,000, 6,000 and 10,000 steps**, and each one can bring another wild pet even after the day's first, so a big
  walking day can bring up to four. Only one waits in the yard at a time: a roll that comes due while one is there
  waits until it's gone. Serial `ENC?` now shows the three walk rolls (`walk=a/b/c`).
- **Pets wake up at 9:00** instead of 8:00, still with the "good morning" tune.
- **Needs drain half as fast.** Awake, FOOD drops 1 a minute and ENERGY and JOY 1 every 2 minutes (a hungry pet
  loses 1 more JOY a minute). Naps and nights slow down the same way, so sleep is still a rest. With the board off,
  needs stop at 16.
- **Trips pay more:** 50 coins for 1 h, 150 for 3 h and 400 for 8 h (about 50 an hour; it was 15 / 40 / 90).
- **Berries come in packs of 5.** In the Shop, 25 coins now buy 5 berries of a colour, and you can keep up to 30 of
  each colour (other items still stop at 9). Each Shop card now shows how many you get for the price (x5, or x1)
  instead of how many you have; a card turns yellow when the pack won't fit. Going back to an older firmware cuts
  berries above 9.

### Added

- **Need alarm.** When a need of an awake pet drops to 15 or less, the board plays two low beeps every 2 seconds,
  also with the screen off, until you take care of it. It waits while a game, battle or encounter is open, stays
  quiet while the pet sleeps or at volume 0, and stops once every need is at 0. (It keeps the board awake while it
  rings, so it costs some battery.)

## [3.10] - 2026-11-18

### Changed

- **Bigger need labels.** FOOD / JOY / ENE (COM / FEL / ENE) in the pet menu's need box are now the normal text
  size, so they're easy to read; the bars stay the same. To make room, the 4-row menu sits a little lower, the
  Food list shows 3 foods per page (plus Back), and when the Evolve or Farewell button is showing the pet's name
  moves to the left of the box.

## [3.9] - 2026-11-18

### Changed

- **Need bars in a box.** The pet menu's need bars now sit in a small dark box, the same colour as the menu
  buttons, with a label before each one (FOOD, JOY, ENE / COM, FEL, ENE). The bars are shorter and more spaced
  out, so they read better over the yard. With a 5-row menu (Evolve or Farewell, or the food list) the buttons sit
  a little lower and closer together to make room.

## [3.8] - 2026-11-18

### Added

- **Need bars in the pet menu.** Tapping a pet now shows three small bars under its name, above the menu: food,
  happiness and energy, in that order and with the same colours as the Status card (green, amber, red; the cake
  colour while it's full). They update live while the menu is open, also on the food list.

### Changed

- **Bigger pets in the yard.** Pets are drawn at 2.6x instead of 2.4x (about 8 % bigger, the nearest step to
  10 %), a little larger than the map.

## [3.7] - 2026-11-18

### Changed

- **Back to the 3.5 yard.** The 4.4x zoom of 3.6 was too big: pets and the map go back to 2.4x, the whole yard
  fits on the screen again, and the scrolling camera and the off-screen arrows are gone. Same game as 3.5.
  Re-send the maps (`tools/send_sd.py --yard`) so their stored walk masks match again.

## [3.6] - 2026-11-18

### Changed

- **Big pets in a scrolling yard.** Pets in the yard are about 80 % bigger (4.4x), and the map is drawn at the
  same scale, so it is now bigger than the screen: the view follows the pet in focus and slides around the whole
  map. Poops, gifts, eggs, food and the wild-encounter bush grew to match. Pets can now also walk under the clock
  and the dock; only the outer edge of each map is off limits. Pets keep the same pace relative to the map.

### Added

- **Arrows to things off screen.** Anything outside the view gets an arrow on the edge of the circle with its
  icon: the other pet (its picture, or a speech bubble when it has something to say), an egg, a poop, a gift or
  the red marks of a wild encounter. Tap the other pet's arrow to switch to it; tap any other arrow and the view
  goes there for 5 seconds so you can tap it. Serial: `MARK tap ...` is logged.
- Re-send the maps to the SD (`tools/send_sd.py --yard`) to open up the cells under the old clock and dock spots;
  older map files still work.

## [3.5] - 2026-11-18

### Changed

- **Bigger yard: pets and map at the same scale.** Pets in the yard are about 10 % bigger (2.4x instead of 2.2x)
  and the yard map is 20 % bigger (2.4x instead of 2x), so a map pixel and a pet pixel are now the same size. The
  map zooms into its centre, so a strip of about one tile around the edge is no longer shown; the walkable area
  follows (larger cells, still inside the circle and clear of the clock and the dock). No SD update is needed, but
  re-sending the maps (`tools/send_sd.py --yard`) keeps their stored walk masks in step.

## [3.4] - 2026-11-18

### Added

- **Player medals that pay coins.** 19 medals for everything you do across all your pets, each with Bronze,
  Silver and Gold (25, 75 and 200 coins): raising pets to Lv 10 / 25 / 50, best friends (bond 100), final forms,
  pets in shape, favourite berries found, evolutions, farewells, the Pokédex, shinies, your best care streak, total
  steps, 10 000-step days, stage badges, wild wins, captures, trips and souvenirs. A banner shows each new tier and
  its coins. Medals reached before this update are counted from your pets at home and in the Box and paid at once.
- **The USER page.** Swipe up in the yard: four pages for Medals (tap one for its tiers and your progress), Walk
  (your steps), Badges and the Collection.
- Serial: `MEDALS`, `MEDAL i v`, `USER [page]`.

### Changed

- **The pet card has two pages:** Profile (now with slip-ups and when it can evolve) and Stats. Open it with Status
  in the pet's menu. The old per-pet medals, Progress and Walk pages are gone.
- Badges moved from the Box (now one page) and the Collection from the Bag (now just your items) to the USER page.

## [3.3] - 2026-11-18

### Changed

- **Tap a pet to care for it.** A small menu opens on the right of the yard: Sleep (or Wake), Food, Care (the
  heart, +20 JOY), Status (its card), and Evolve or Farewell when the pet is ready (a "!" floats over it). The pet
  steps out from under the menu and waits. Tap the other pet to switch, tap anywhere else to close.
- **Food appears in front of the pet.** Pick the plain berry or one of your foods from the list (4 per page, with
  counts and a star on the favourite) and the pet eats it right there, no walking.
- **New dock: Play, Bag, Shop.** The Care button and panel are gone (care is the pet menu now). The Shop has its own
  button; the Bag keeps your items and the Collection.
- **"Who plays?"** With two pets that can play, a minigame first asks which one; Backpack items (vitamins, Rare
  Candy, foods) ask which pet when both can use them.
- Serial: `MENU s` opens a pet's menu (and lists its rows with tap points), `PICK s` chooses in the picker.

## [3.2] - 2026-11-18

### Added

- **Six coloured berries to collect.** Red, blue, green, yellow, pink and orange berries are now Backpack items.
  Buy them in the Shop (25 coins each, on its second page) or find them on walks, as stage loot, after wild wins
  and from trips. A coloured berry gives more FOOD and a little JOY than the plain one.
- **Each family has a favourite berry.** It is hidden until the pet eats it, and it stays the same through
  evolution. The favourite gives extra FOOD, JOY and bond, and the card then shows it. Favourites changed with the
  new colours, so every pet has to discover its own again.
- Serial `FEED f` (0 plain, 1-6 berries, 7 cake, 8 Golden Berry) feeds the selected pet; `STATS` lists your berries.

### Changed

- **The plain berry is the only free food.** The Care panel shows it plus the first three foods you own (berries,
  cake, Golden Berry, with how many you have). A food you drop is spent only when the pet eats it.
- The Bag and the Shop have a second page for the berries (swipe, or tap "1/2").
- Cake and Golden Berry come a little less often from walks, stages, wild wins and trips, to make room for berries.

## [3.1] - 2026-11-17

### Changed

- **No more hygiene: one less bar to watch with two pets.** Pets now have three needs (FOOD, JOY, ENE). The bath
  is gone from the Care panel, and the card and the bubbles no longer mention cleanliness.
- **Old poops make a pet sad.** A poop left on the grass for more than 5 minutes starts draining JOY: 1 every 3
  minutes with one old poop, 2 with two, 4 with three. Tap poops to clean them (the bath no longer does). Nothing
  drains while the pet sleeps.
- **The waterfall washes the area.** A full waterfall session clears every poop of the pet that played, instead of
  giving hygiene.
- **The heart gives +20 JOY** (was +5); the bond from petting is unchanged.
- Serial `NEED 1` now answers that hygiene was removed; `STATS` no longer prints it.

## [3.0] - 2026-11-17

### Added

- **Two pets live at home at once.** Home now has two places. Both pets get hungry, tired and bored, poop,
  sleep, grow, slip up and can die, each on its own. After updating, your pet stays in the first place and the
  second one is empty: fill it by waking a pet from the Box (it goes to the empty place, or asks which pet to swap
  with) or by hatching an egg from the Backpack. Each place can also hold its own egg, hatching on its own timer.
- Tap a pet to see its card; the Care and Play panels then look after that pet. Long-press the pet you want to
  release. Both pets can join a stage team. Walking gives its JOY, bond and goal levels to both awake pets; finds,
  eggs and coins come once. The first care of the day gives bond to each pet; the daily streak counts once.
- Serial: `FOCUS n` (which home pet the other commands act on), `STORE k [s]`, `WAKE k [s]` (Box moves for home
  place `s`); `STATS`, `BOX` and `EGGS` show both places.

### Changed

- Box pets no longer walk in the yard; only the two home pets do (and a pet back from a trip, with its suitcase).

**Going back to v2.x loses the pet in the second place** (older firmware doesn't know about it). Store it in the
Box first if you plan to downgrade.

## [2.6] - 2026-11-17

### Fixed

- **A hungry pet eats the food you give it.** When a need was low (for example FOOD under 25) the pet stood still
  in its sad pose and the berry or cake dropped from the Care panel stayed on the grass, so only a Golden Berry
  from the Backpack helped. Now the pet gets up, walks to the food and eats it as usual; it goes back to its sad
  pose afterwards if a need is still low.

## [2.5] - 2026-11-17

### Changed

- **The yard fills the whole 2.16" screen.** The map now reaches the corners and the edges of the square panel
  instead of sitting in a black circle. Nothing else moves: pets, poop, gifts, the egg, bubbles, the HUD, the
  dock and every tap stay inside the same round area, and anything drawn there is still cut at the circle. The
  border follows the burn-in orbit and the day/night tint. The map picker in the Shop shows maps the same way.
  Every other screen keeps the round look with black around it. On the round 1.75" board nothing changes.
- Serial `YARDFULL 0|1`: turns the full-screen yard off and on, to compare.

## [2.4] - 2026-11-17

### Added

- **Eggs show the type of the pet inside.** A one-type egg is all in that type's colour (Grass green, Fire
  orange, Water blue, Electric yellow, Flying sky blue...; Normal keeps the old cream). A two-type egg has the
  first type in the upper-left and the second in the lower-right, blending along a diagonal ( / ) through the
  middle: Zapdos (Electric/Flying) is yellow at the top-left and sky blue at the bottom-right. The spots are a
  pale tint of the colour under them. This covers the yard egg, the hatch, the egg left by a death, the
  screensaver, the Box's "now at home" egg and the captured egg. Eggs in the Backpack keep the classic look:
  their pet isn't decided until they come home (captured ones excepted).
- Serial `EGGD <dex>`: the egg at home becomes that species, to check its colours.

## [2.3] - 2026-11-17

### Added

- **Pet it from the Care panel.** A third card, a heart, sits next to the light and the bath (the three now
  line up with the food row). Tap it: back in the yard the pet gets +5 JOY ("JOY +5"), a heart and "It likes
  it!", its happy pose and the heart sound; bond +1 at most every 15 min, as the old tap on the pet gave
  before v2.0 turned that tap into the stat card. No limit and no cost; grey (and it shakes) while the pet
  sleeps or is in the bath.

## [2.2] - 2026-11-17

### Added

- **Wild encounters.** Once in a while something moves in the yard: a bush (Meadow, Forest), a rock (Quarry,
  Ruins) or a lump of sand (Beach) that shakes every couple of seconds with two red curved marks on each side,
  and an excited jingle plays when it appears (it waits until the pet wakes up). It stays for 6 h. Tap it: two
  black bands close in and the wild pet appears in a circle ("A wild PIDGEY appeared!", its level). A tap
  opens the team picker for **one** fighter (home or Box), then a normal battle with the stage rules against
  one foe. Win: the fighter gets 1 h of growth (+3 JOY for the home pet), and half the time the wild pet drops
  an item (cake, golden berry, a vitamin, Rare Candy, Revive or charm; never coins or balls) straight into the
  Backpack. Lose (or quit the fight): it flees.
- **How often.** At most one per day. A 10 % roll at a random time between 9:00 and 20:00; walking 6,000 steps
  that day adds a roll that brings the day to 25 %; every trip that comes back adds 3 % per hour travelled
  (1 h 3 %, 3 h 9 %, 8 h 24 %). Rolls missed with the board off happen when it turns on.
- **Wild level and species.** The level is centred on the boss level of the highest stage you have cleared
  (10 with none) and spreads up to ±15, mostly close to the centre; the species evolves to fit that level.
  Lines whose type fits the yard map are 3× as likely (water on the Beach, rock/ground in the Quarry and
  Ruins, bug/grass in the Forest, normal/grass on the Meadow). Shiny odds are the egg's.
- **Exclusive species.** Omanyte, Kabuto, Aerodactyl, Dratini and Mew no longer hatch from random eggs: 5 % of
  encounters are one of them (Mew the rarest), and their object sparkles in the yard. Pets you already own
  keep them.
- **Poké Ball.** A new item (shop 100 coins, stage boss loot 8 %, travel finds). After a win the same screen
  asks "Throw a Poké Ball?" (Throw / NO): a throw always catches. The ball flies, closes with a flash, shakes
  three times and clicks; an egg goes into the Backpack and hatches the **first form** of the caught pet's line
  at Lv 1, shiny if it was. Captured eggs come out of the Backpack before random ones; up to 4 can wait. Every
  save gets 3 Poké Balls once. With no balls or no room for an egg, the screen says so.
- New save keys `enc`, `cegg`, `ecap`, `ballg`. Serial `ENC [dex]`, `ENC?`, `ENCEND`, `BALLS [n]`.

### Changed

- **Backpack 4 × 3.** The Backpack and the Shop grids have 4 columns (the Poké Ball is the 10th item). The
  Backgrounds card is the 9th slot of the Shop.
- **Boss loot:** cake 35 → 27 % to make room for the Poké Ball (8 %). **Travel items:** golden berry 40 → 30 %,
  Poké Ball 10 %.

## [2.1] - 2026-11-17

### Added

- **Travel (phase Y5).** A new card in the Play panel sends a Box pet on a trip to one of your backgrounds for
  1 h, 3 h or 8 h (one trip at a time, real time, also with the board off; needs the clock set). The trip view
  shows a countdown, the destination with the pet in it, and a log of 1-3 things that happened. While away the
  pet can't be woken, join a battle team or wander in the yard; the Box shows a suitcase and the time left. Back
  home, a banner shows what it brought: coins (15 / 40 / 90), growth for the traveller (30 / 90 / 240 game
  minutes), sometimes an item, and often a souvenir. New save keys `trv`, `trvR`, `souv`, `souvD`. Serial
  `TRAVEL`, `TRAVEL <slot> <map> <0-2>`, `TRAVELT <min>`, `TRAVELEND`, `SOUV [mask]`.
- **Collection.** A third Bag tab (the Bag tabs are now icons: items, shop, collection) with the 25 souvenirs,
  5 per background (the last of each row is rare, with a gold frame). Unfound ones are silhouettes; tap one for
  its name, place, rarity and the day it was found. A souvenir you already have turns into 10 coins.
- **Travel return in the yard.** The pet back from a trip waits in the yard, standing still, with its suitcase
  and a "!" bubble; tapping it (or the bubble) opens the banner of what it brought, so a stray touch can't close
  it unseen. Taps in the first 0.7 s after the banner opens are ignored. If the pet is no longer in the Box, the
  banner shows on its own as before.

### Changed

- **Yard HUD without the clock.** The big clock on the yard clashed with the return banner; it is gone and
  the coin count moved up, just below the battery (the time is still in Settings).
- **Bigger yard pets.** Pets in the yard are drawn 10 % larger (2.2x instead of 2x, with a fractional-scale
  sprite draw).

## [2.0] - 2026-11-16

**The yard.** A new look and home (design: `docs/yard-prototype/DESIGN_YARD_UI.md`): the pet lives in a top-down
pixel-art yard with a floating HUD and a 3-button dock, menus are dark panels, and coins buy items and yard
backgrounds in a Shop. Updating keeps your Pokémon, items and Box; you start with 0 coins and the meadow.
To see the maps, pack them and send them to the SD card (`tools/pack_yard.py`, `tools/send_sd.py --yard`;
see the README); without them the yard is a flat ground. The re-packed sprites (walking up and down) are in the
new `web/sprites.pak` / `tools/send_sd.py`; old sprite files still work.

### Added

- **Yard UI kit (phase Y0).** The dark-panel and world-HUD pieces of the new look (`yard_ui.h` + "kit del patio" in
  the sketch): panel disc, title, cards, pills, coin badge, chevrons, pager, round back button, 3-button dock,
  green toast, speech bubble and HP bar. Every tap zone is at least 48 px and inside the round frame (host test).
  A demo screen shows them (serial `YARDUI [0-2]`: shop panel, home HUD, stage); nothing else changes yet.
  The dock is icons only: labels are unreadable at size 1 and overlap at size 2 ("Mochila").
- **Yard backgrounds pipeline (phase Y1b).** `tools/pack_yard.py` turns text maps (`tools/yard/maps/NN-name.txt`,
  15x15 tiles) and a legend (`tools/yard/legends/sunnyside.txt`) into `TPY1` files: a 240x240 indexed image, its
  RGB565 palette and a 15x15 walk mask (objects, water, the round edge and the HUD zones are blocked), plus a round
  preview and a debug image. Two maps so far (01 meadow, 02 quarry, about 58 KB each). The Sunnyside World tile pack
  is not in git (its licence forbids repackaging): unzip it into `tools/yard/tilesets/sunnyside/`. Run the script with
  `uv run --no-project --with pillow` (Debian's Pillow on Python 3.14 crashes in `resize`).
  `yardbg.h` reads and checks the files on the board, expands them to the 466x466 canvas, answers "can a pet stand
  here", and tints the palette for dawn, dusk and night. `tools/send_sd.py --yard` sends them to `/yard/NN.bin`;
  the board now accepts `PUT yard/...` and `LS` lists both folders.

- **The yard home (phase Y2, `TP_YARD`, on by default).** The home is now a top-down map from the SD card
  (`/yard/NN.bin`) picked by the species biome: meadow, quarry, forest, beach or ruins (maps 03-05 are new). Dawn,
  dusk and night tint the map. Without the SD map: a flat ground in the biome colour. The home pet and the first
  Box pet (still hibernating) wander on the walkable cells (`yard.h`), sleep where they stand and drift when the
  board is tilted. The HUD is the clock, the battery and a 3-button dock: Care, Play, Bag. No more need bars,
  name or status line: the pet says how it is in a speech bubble, cycling every second when several needs are low.
  Poops drop where the pet stands and gifts lie on the grass; tap them as before. Tap the pet for its card (the
  Box pet opens the Box). Serial `YARDBG n` forces a map (0 = the chosen one, 255 = fallback); `PERF` shows the yard
  timings. The egg, the empty home and the farewell/Revive screens are unchanged for now.
- **World actions (phase Y3).**
  - Pets walk up and down with their back or front sprite (new PMD actions 12 WalkUp and 13 WalkDown, stored after
    the counted actions so older firmware still reads the new SD files). All sprites were re-packed (SD and
    `web/sprites.pak` +12 %); Cubone and Ditto pick up upstream SpriteCollab updates.
  - Food from the Care panel drops into the yard: the pet sees it ("!"), walks over, eats it, and only then the
    berry or cake takes effect. One item at a time; it waits if you leave the yard, and is cancelled (nothing used)
    if the pet falls asleep.
  - Eggs sit in the yard and hatch 2 h after they are placed (real time, also while the board is off). Each shake
    (once every 30 s) takes 5 min off, up to 1 h, so the fastest hatch is 1 h (first built as 4 h / 2 h; halved
    after trying it on the board). Tapping the egg shows the time left or "Shake me!"; cracks show with 1 h and
    30 min left. The very first starter egg still hatches with 3 taps. New save keys `yegg` / `ysav`;
    an egg already in progress from an older version finishes the old way. Serial `EGGT <min>`, `HATCH`.
- **Tweaks after the first look on the board.** The ruins map (05, power plant and ruins biomes) is now a ghostly
  purple with lavender mist (`tools/pack_yard.py` gained optional `hue:`, `tint:` and `mist:` lines per map). The
  dock buttons are 72 px apart instead of 56, with a 16 px dead gap between their tap zones. The stat card's first
  page shows the 4 need bars (food, joy, energy, hygiene) under the portrait, since the yard has no bars.
- **Care and Play panels.** The FOOD/PLAY/CARE popups became two dark panels opened from the dock: Care (berries,
  cake, light, bath) and Play (ball, stages, sack, sled, waterfall). They don't close by themselves; a refused
  card shakes inside the panel.
- **Coins and the Shop (phase Y4).**
  - Coins (`economy.h`, first numbers to tune): each minigame pays 3-8 by result, a stage's first clear 50 and a
    repeat clear 10 (once per stage per day), walk goals 10 / 20 / 40. Games and repeat clears stop at 150 coins a
    day; first clears and walk goals always pay. Max 9999. The yard shows the balance under the clock and every
    result screen shows "+N" with a coin.
  - The Bag has two tabs, ITEMS and SHOP (tap or swipe). The Shop sells golden berries 30, cake 40, protein, iron
    and carbos 60, Revive 80 and rare candy 150 (eggs and the charm are not sold), with a confirm card, a
    "Purchased!" toast, and "Not enough coins" / "Backpack full" when it can't.
  - Backgrounds: a picker previews each yard map on the whole screen (`<` `>` or swipe). Backgrounds belong to the
    player, not the pet: everyone starts with the meadow, and a map bought (150-250) stays yours with every pet
    and egg that lives at home. The yard shows the chosen map; it no longer follows the species biome (first
    built with the biome map free for each pet; changed after the board test, so maps feel like progress).
  - New save keys `cn`, `cnD`, `cnT`, `ybg`, `ybgO` (an old save starts at 0 coins). Serial `COINS [n]`, `SHOP`,
    `BUY <item>`, `BUYMAP <n>`; `STATS` shows coins and maps.

### Changed

- **Menus on the dark panel (phase Y1).** Backpack, the 5 stat-card pages, the rename keyboard, the Box, the badges,
  the Pokédex, settings, the stage list, the team picker and the stage battle now use the yard look: near-black
  disc, white title, rounded cards, green/red pills, and a round blue back button at the bottom that does what the
  USER key does. Paged screens show `<` `>` chevrons (same as the swipe) and a "1/2" counter. Nothing else changes:
  same content, actions and battle engine.
  - Settings: "swipe up: cancel" is gone (the back button cancels); the version text is smaller.
  - Battle: HP bars with numbers on top, the fight in a window on the stage's biome (taken from the stage boss),
    a two-line log, the special meter and the team strip below. The VS card and the result use cards.
  - Badges sit on a light plate (their dark outlines vanished on the panel); unseen Pokédex entries are slate
    silhouettes; the use-item question uses green Use / red No pills.

### Removed

- **The old side-view home** (cream panel with four bars, four buttons, name and status lines, code-drawn biome
  scenery behind the pet) and the `TP_YARD` build switch: the yard is the only home. The biome scenery is still
  drawn behind the evolution, farewell and Revive scenes and in battles. A long press on an empty home no longer
  opens the release dialog. The status lines only the old home used ("It's happy", "So full!"...) are gone.

## [1.68] - 2026-11-15

### Fixed

- **A pet put to bed at 20:00-21:59 woke up by itself a minute later.** Going to bed from 20:00 counts as a night's
  sleep, but the morning wake-up treated any hour before 22:00 as morning. It now only wakes up by itself from 08:00
  to 19:59, so a pet put to bed in the evening sleeps through to 08:00 (also while the board is off).

## [1.67] - 2026-11-15

### Added

- **Sudden death.** A stage fight that goes past 20 attacks (counted per pairing, so it starts again for each new
  pair of pets) enters sudden death from the 21st attack: the defender's DEF counts as 1, and every attack also
  hurts its own attacker for **10 % of its max HP (at least 1)**, even when the hit does nothing (an immune target).
  The hit lands first: if it knocks the defender out the attacker wins and takes no recoil; otherwise the recoil is
  applied and, if it knocks the attacker out, the other side wins (a double KO is impossible). The screen shows
  "Sudden death!" from the 20th attack's end and "Recoil!" when the attacker's own bar drops, after the defender's.
  The longest stage fight measured over the sampled pairs went from 142 attacks (a level-5 mirror of two tanky
  pets) to 23. Attacks before the 21st, and the 15-attack practice cap, are unchanged. Serial prints one
  `battle: SD #<n> dmg <d> recoil <r> hp <a>/<b>` line per sudden-death attack.

## [1.66] - 2026-11-15

### Changed

- **Attacks use the stronger of the two types.** A dual-type pet (or foe) now attacks with whichever of its two
  types does more against the target, so a weak or immune first type no longer holds it back (Pidgey's Flying
  against a Grass type, for example). A single-type pet is unchanged. Two pets only count as "immune to each
  other" when neither has any type that can hit the other.
- **Wider hit limits.** Each hit now takes **2-60 %** of the target's max HP (it was 5-25 %), and **70 %** for a
  special (it was 30 %), so type advantage and level gaps count for more. A KO can now come in 2 hits (it was at
  least 4), so a very one-sided fight is over in 3 attacks. The 85-100 % roll and the 1-in-16 critical are as
  before. Over all 151 x 151 pets the average hits per KO went from 7.1 / 5.9 / 4.8 to 6.9 / 5.3 / 3.9 (levels
  5 / 30 / 100).

## [1.65] - 2026-11-15

### Added

- **Battle stages.** The Play menu's battle button opens a list of **8 stages**, each with 3 enemies in a row (two
  minions from a themed pool, then a fixed boss at the top level of the range):

  | # | Stage | Minion level | Minion training (each stat) | Boss (level, training) |
  |---|---|---|---|---|
  | 1 | Grass | 15-20 | 20-35 | Ivysaur, Lv 20, 40 |
  | 2 | Water | 25-30 | 30-40 | Wartortle, Lv 30, 50 |
  | 3 | Rock / Ground | 35-40 | 50-55 | Golem, Lv 40, 60 |
  | 4 | Fire | 40-45 | 60-65 | Arcanine, Lv 45, 65 |
  | 5 | Electric | 50-55 | 60-65 | Electabuzz, Lv 55, 65 |
  | 6 | Ghost / Psychic | 60-65 | 60-65 | Gengar, Lv 65, 70 |
  | 7 | Poison / Bug | 65-70 | 60-65 | Nidoking, Lv 70, 70 |
  | 8 | Dragon | 70-80 | 70-75 | Dragonite, Lv 80, 80 |

  Stage 1 is open; clearing stage N opens N+1, and cleared stages can be replayed. A tile is grey and says
  "Locked" (a tap shakes it with the deny sound), shows its level range when open, or has a green border and its
  badge when cleared; an amber dot marks a stage whose reward is still available today.
- **A team of 1 to 4 pets.** After the stage, a picker shows the home pet and every pet in the Box: tap to add
  (a number shows the order), tap again to remove (the rest move up one), a fifth is refused with the deny sound,
  a sleeping home pet is greyed out. The last team comes pre-selected. **Start** begins.
- **The stage run.** The team fights in order and HP is **not** restored inside a stage: when an ally faints the
  next one comes in against the same foe at its remaining HP, and when a foe faints the same ally carries on with
  what it has left. Fights go to a knockout (no 15-attack cap, no draws). The stage is lost when all allies have
  fainted. The ally's HP box has one pip per team member, the foe's has a "1/3", "2/3" or BOSS tag, and a caption
  ("Next rival" / "Go, X!") shows while the next fighter walks in. Taps charge the special as before and only
  count during the fight. The first foe never uses a special, the second uses it sparingly, the boss at the old
  practice rate. USER, PWR or the dying dialog during a run forfeit it with no reward; nothing is saved mid-run.
- **Boss reward, once per day per stage:** every pet of the team (boxed and fainted ones too) gets **+60 growth
  minutes** and **+5 bond** (outside the daily bond cap), plus one item from the battle loot table, guaranteed,
  as a wrapped gift (straight to the Backpack with the home empty). A boxed pet that passes its evolution level
  evolves when it's woken.
- **Badges.** The first clear of a stage earns its badge (ES: insignia), which is not the same as a pet's
  Medals. The Box has a **second page** with the 8 badges (swipe right from the Box, swipe left to go back, page
  dots): cleared ones in colour, the rest a grey silhouette and "???".
- Any finished run, won or lost, gives the home pet +3 JOY, at most once an hour. With an egg, a sleeping pet or an
  empty home, Play opens the stages directly if the Box has pets.
- Save: `bdg` (badges), `stD` / `stM` (the day and the stages already paid that day), `team` (the last team).
  About 6 NVS entries; no migration.
- Serial: `STAGE <1-8>` starts that stage even if it's locked (with the last team, or the home pet and the Box
  pets in slot order); `STAGEDAY` makes today's boss rewards available again; `BADGES [mask]` prints the badge
  mask (and with a number, sets it).

### Changed

- `BATTLE` is now an alias of `STAGE 1`.

### Removed

- The practice battle: one random 1-vs-1 fight with a 15-attack cap and draws, its 70 % loot chance and its
  limit of 5 a day. `BATTLE <dex>` no longer exists.

## [1.64] - 2026-11-15

### Changed

- **A Revive has 1 hour.** While the pet is dying the header counts the minutes left ("42 min left" /
  "Quedan 42 min"; "It's very weak!" when there are no Revives). The hour is real time: it also runs with the
  board off. When it's up, the bye sound plays (board on) and the dialog says "X has died..." / "X ha
  muerto..." and "No Revive in time" / "No llegó el Revivir", with only OK. OK is the same ending as NO: the
  rain, "It has passed away...", and the egg of its line from level 50 (60 %). A restart keeps the count
  (`dym`).
- Serial: `DYING <min>` sets the minutes already spent dying (60 = too late); `STATS` prints `dym=`.

## [1.63] - 2026-11-15

### Added

- **The night routine** (it needs the clock; with no time set nothing changes):
  - From **22:00** the pet is **sleepy**: a thought bubble with "zzz" next to its head and "Getting sleepy..." /
    "Tiene sueño...".
  - **Put it to bed** while it's sleepy (moon, or face-down) and it gains **+3 bond**, once a night and outside
    the daily bond cap. Going to bed from 20:00 also counts as a night's sleep.
  - At **23:00** it goes to bed **by itself** (no bond). Not in the middle of a game, a battle, an evolution or a
    Box move: it waits until that ends. Woken before 08:00 (sun or a shake), it falls asleep again after
    **30 minutes** awake.
  - **Asleep at night** (22:00–08:00) the needs drain half as fast as in a nap, with higher floors: FOOD and JOY
    −1 every 4 min down to 50, HYG −1 every 6 min down to 55. A pet put to bed well cared for wakes up with every
    bar at 50 or more.
  - At **08:00** it **wakes up by itself** with a short rising tune (also with the screen dark). An afternoon nap
    isn't woken, unless it lasts into the night.
  - With the board off, the night goes the same way (bed at 23:00, wake at 08:00, no sound).
  - Serial `NIGHT` prints `hour sleepy sleep nslp nawake bedn night bond`.

## [1.62] - 2026-11-15

### Changed

- **The Revive looks like a yellow crystal** (it was a golden feather): a slanted shard with a white shine at
  the top, in the Backpack's bottom-right slot. (v1.61 is kept for the OTA update.)

## [1.60] - 2026-11-14

### Changed

- **Neglect can kill the pet; the runaway is gone.** With all four needs at 0 (awake, board on), the
  status says "It feels abandoned..." and the **bond drains from full to 0 in 30 minutes** (10 every
  3 min; a lower bond empties sooner). With the bond at 0 ("It's very weak!"), **30 more minutes** and
  the pet is dying. Feeding, playing or anything that lifts a need above 0 stops the count, but the
  bond lost stays lost. Asleep or with the board off it never counts (the needs don't reach 0 there),
  and the count survives a restart.
- **The Revive dialog.** When the pet is dying the bye sound plays, any open screen closes, and the
  home shows the pet as a dark silhouette in the rain with a dialog: "X is dying..." and "Use a Revive?
  (N)". It has no time limit and nothing else works until you answer (USER doesn't close it).
  - **YES** spends a Revive: FOOD, JOY, ENE and HYG come back to 50, "Revived!", the bond stays at 0
    and it counts as a slip-up. A Revive still wrapped as a gift on the floor counts too (gifts can't
    be opened while it's dying).
  - **NO**, or **OK** when there are no Revives left, is the end: rain, the pet fades out, "It has passed
    away...". Then the home is empty, as after any ending (a gift egg with no eggs and nobody in the Box).
  - A restart while the dialog waits, or in the middle of the ending, comes back to the dialog.
- **An egg of its line.** From level 50 a death has a 60 % chance of leaving an egg of the pet's
  first form, which goes straight home ("It left an egg..."). The roll happens when the pet starts
  dying, so restarting doesn't change it. An egg that was waiting in the incubator goes to the Backpack.
- A death curses the next random egg (only commons), as the runaway did.

### Removed

- The runaway button ("X feels abandoned...") and its ending. A save that ended in a runaway still
  gets the commons-only egg.
- Serial `RUN`. `ABANDON` now just sets the four needs to 0. New: `NEGLECT <min>` (fast-forward the
  count, 0-60), `DIE` (the dialog now); `STATS` prints `ngl= dth= dying= degg= revive=`.

## [1.59] - 2026-11-14

### Added

- **The Revive** (a golden feather), a new Backpack item. It isn't used by hand: from v1.60 it's
  offered when a neglected pet is dying, to save it. A tap on it in the Backpack says "Saves a dying
  pet". A new game starts with **3**, and a save from before v1.59 gets its 3 once, the first boot
  after updating. Up to 9, like the other items.
- Where to find more: walk finds and the step goals' bonus finds (5 %; the Golden Berry goes from 40 %
  to 35 %) and battle loot (5 %; the cake goes from 40 % to 35 %). Gifts take it as item 8.
- Serial: `REVIVES [n]` (how many, or set n), `STATS` prints `revive=`, `GIFT 8` wraps one.

### Changed

- **The Backpack is a 3 × 3 grid** (it was 4 × 2) to fit the Revive: berry, cake, Rare Candy /
  Protein, Iron, Carbos / Shiny Charm, egg, Revive.

### Note

- **Don't downgrade below v1.59 with this save.** The Backpack grew to 9 items, and older firmware
  reads it as empty and overwrites it.

## [1.58] - 2026-11-14

### Added

- **Tap a poop to clean it.** Each poop on the floor goes away with a tap (sparkles where it was, the
  tap sound, +10 HYG), and the others stay where they are; the next one fills the empty spot. It works
  with the pet asleep too, and it counts as the day's care for the streak. The bath is still there to
  clean everything at once (HYG to 100, +1 bond). Serial: `TAP 70 282` / `116 282` / `162 282`.

### Changed

- **The pet poops less.** The chance is 5 % a minute while awake with FOOD above 40 (one every ~20 min);
  it was 15 % (one every ~7 min). Time off still adds one every 4 hours.

## [1.57] - 2026-11-14

### Added

- **The favourite berry is marked.** Once you've discovered your pet's favourite berry, the food menu
  frames it in gold with a small star, so you don't have to remember it for each pet.

### Fixed

- **A favourite "known" after evolving could be the wrong berry.** The favourite comes from the
  species, so it usually changes when the pet evolves, but the discovered flag stayed. Now, when
  evolving changes the favourite, it becomes a secret again (the card says "BERRY ???", no star) and
  the status says "Its tastes changed!" once the animation ends. If the favourite stays the same, it
  stays known. The Berry medal is kept.
- A gift that doesn't fit no longer blocks the others: a tap opens the first one that fits (only when
  none fits does the popup say "Backpack full").
- The Box's "Store?" dialog and the release dialog counted only the eggs in the Backpack: with a
  wrapped egg they said "No egg: home stays empty", and then the egg came home. They count it now.
- The end of a battle writes the save once (loot and joy together) instead of twice; the loot count is
  written after the gifts, so a power cut can't spend a loot without the gift.
- No "No cake" hint when the cake is refused for another reason (the pet fell asleep with the menu
  open). A tap on the food menu's right edge (1 px) no longer fed a berry that doesn't exist.
- The first boot after updating no longer logs an error for the missing `gifts` key.

### Note

- **Don't downgrade below v1.54 with this save.** The Backpack grew to 8 items (the cake), and older
  firmware reads the longer Backpack as empty and overwrites it.

## [1.56] - 2026-11-14

### Added

- **Battle loot.** Winning a practice battle has a 70 % chance of bringing an item home, at most 5 a
  day (the count survives a restart and starts again at midnight). It arrives as a gift on the home
  floor; the result shows "A gift at home!" with a gift box under "YOU WIN!". The loot table:
  cake 40 %, Golden Berry 25 %, Protein / Iron / Carbos 7 % each, Rare Candy 7 % (the only way to get
  one again since v1.36), Shiny Charm 4 % (a cake if you already hold one) and egg 3 %, the rarest.
  Losing or a draw gives no loot. The +3 JOY once an hour is unchanged.
- Serial: the `battle:` line after a battle prints the loot and today's count.

## [1.55] - 2026-11-14

### Changed

- **Finds arrive as gifts.** What the pet finds on a walk (and the goals' bonus finds and the eggs
  found walking) no longer pops up by itself: it waits on the home screen floor, to the right, as a
  white box with a red ribbon (up to 3 in a pile, "+N" for more, gently bobbing). Tap one with the
  pet awake: the pet poses with a heart, "GIFT!" shows the item, and it goes into the Backpack.
  Opening gives no stats, so it can't be farmed.
  - Asleep, or with an egg at home, gifts wait (a tap plays the deny sound).
  - A gift that doesn't fit (9 of that item) shows "Backpack full" and **stays wrapped** instead of
    being lost. A second Shiny Charm still becomes a Golden Berry.
  - Up to 8 gifts wait unopened and survive a restart (NVS key `gifts`). With 8 waiting, a new find
    goes straight into the Backpack with the old popup.
  - When the home is left empty (release, farewell, runaway, storing in the Box) gifts unwrap into
    the Backpack by themselves. A wrapped egg counts as one of your eggs: the release dialog won't
    promise a gift egg, and storing a pet brings a wrapped egg home.
- An egg found with the home empty still goes straight home.

### Added

- Serial: `GIFTS` (the queue) and `GIFT <item>` (add one: 0 Golden Berry, 1 Protein, 2 Iron,
  3 Carbos, 4 Shiny Charm, 5 Rare Candy, 6 Egg, 7 Cake).

## [1.54] - 2026-11-14

### Changed

- **The cake replaces the candy.** The food menu's 4th slot was a candy nobody could make out. It is
  now a **cake**, and cakes are limited: you find them walking (20 % of finds; the Golden Berry goes
  from 55 % to 40 %, vitamins from 35 % to 30 %) and, from v1.56, in battles. A cake fills FOOD to
  100 and keeps it there for **3 hours**: the bar turns pink, the status says "So full!", games
  don't cost food, and the time also counts while the board is off. It adds +12 JOY and +12 weight,
  as the candy did. The slot shows a red badge with how many you have; with none it's grey, and a tap
  shakes FOOD and says "No cake: walk or battle". Cakes can also be eaten from the Backpack.
- A pet stored in the Box comes back without the cake's effect; a new pet never inherits it.
- Serial: `STATS` prints `cake=` (in the Backpack) and `sated=` (minutes left).

## [1.53] - 2026-11-14

### Changed

- **A Backpack button.** The bottom row is now Food, Play, **Care** and **Backpack**. The Backpack
  opens its own screen: every item with its count (greyed when you have none), the Shiny Charm
  framed while held, eggs counting the one waiting in the incubator, and a hint. Tap an item to
  use it, as before. It also opens while the pet sleeps, to look (nothing can be used asleep).
  The stat card's WALK page keeps the steps, the goals and today's finds, without the item row.
- **Care holds Sleep and Clean.** The Care button (a heart) opens a two-slot menu like the Play
  menu: the moon puts the pet to sleep, the bubbles give it a bath. Asleep, Care is the button that
  still works (as Light did): its menu shows a sun to wake it, and the bath greyed out.

## [1.52] - 2026-11-11

### Changed

- **Volume in four steps.** The sound switch on the clock/settings screen is now a volume pill
  (speaker and three bars): off, low, medium (the old volume) and high. Tap it to cycle; the tap
  plays at the new volume. The brightness pill moved to the middle and is a little narrower. A saved
  "sound off" stays off, "sound on" becomes medium. Serial: `VOL [n]`.

### Added

- **Sounds you notice without looking.** A falling "plop" when the pet poops, and three short high
  beeps when food, hygiene, happiness or energy runs out. Both play with the screen dimmed, in the
  screensaver or off, but not while it sleeps or for what happened while the board was off.
  Serial: `POOP`, `NEED <0-3> [v]`.

## [1.51] - 2026-11-11

### Changed

- **Faster levels.** Lv 11–89 now take 20 → 120 min per level (was 20 → 180), and from Lv 90 each
  level takes 2 h instead of 3 h. Lv 1–10 stay at 20 min. Lv 36 comes in about 34 h (was 47 h), Lv 90
  in 5.5 days (was 8.1). Your pet, and the ones in the Box, keep their level and how full the bar is:
  the save is converted once on the first boot, safely against a power cut.

## [1.50] - 2026-11-11

### Changed

- **Screensaver sooner, at your brightness.** It now comes after 2 minutes untouched instead of 5,
  and uses the brightness level you picked (BOOT or the sun pill) instead of a fixed 40, still capped
  on low battery. The slower frame rate and CPU light sleep also start at 2 minutes. Dimming at 90 s
  and face-down are unchanged.

## [1.49] - 2026-11-07

### Added

- **Training bars on the stat card.** The Battle page now has a thin bar under ATK, DEF and SPD
  showing that stat's training (0–100, with the number on the right, or "MAX" at 100), and a
  "thin bar: training" line under the bars. The big number is the battle stat (species, genes,
  level and training), which keeps growing with level; the thin bar is only the trained part, the
  one that stops at 100. A low-level pet can show a modest ATK while its training is already full,
  which is why the bag said "STR MAX" and looked like a bug.

## [1.48] - 2026-11-07

Stat rewards of the new games, tuned after a few sessions.

### Changed

- **Sled run: 1 SPD per 6 rows dodged** (was 4), so a long run of 50 rows gives about +8; the cap
  stays +18. (The "+4" seen after a 50-row run in v1.47 was the training cap: speed training was
  at 96 and stops at 100. Next time it shows "SPD MAX".)
- **Waterfall gives much less DEF:** the normal part gives 1 point per 3.5 s in the band (was 2 s),
  up to +8 (was +15), and the moving band's bonus 1 point per 4 s (was 1.5 s), up to +3 (was +10).
  A very good 45 s session now gives about 8 + 3 instead of 14 + 8.

## [1.47] - 2026-11-07

### Changed

- **Waterfall: 45 s, with a bonus part.** For the first 30 s it plays as before. Then the green band
  starts drifting slowly up or down and back (the direction changes from session to session), and
  the time you keep the gauge in it gives **bonus DEF**: 1 point per 1.5 s, up to +10. The normal
  part still gives up to +15, so a perfect session gives +25. While the band moves, "BONUS +N"
  replaces the record line and counts up; the result shows the bonus line, which is included in
  the "DEF +N" above it.

### Fixed

- **"STR +0" after a full training bag.** It wasn't a bug in the count: each stat's training stops
  at 100, and a pet already there has nothing left to gain. The bag now says **"STR MAX"** in that
  case, and the waterfall and the sled run say "DEF MAX" / "SPD MAX".

## [1.46] - 2026-11-07

### Changed

- **Waterfall: back to 30 s sessions.** The band keeps v1.45's slow narrowing (the pace that would
  reach the narrowest band at 60 s), so a session ends with the band only halfway there: from
  34–66 at the start to about 39–61 at 30 s. The surges also speed up at that slower pace. The
  rest of v1.45 stays: a slower gauge and a wider band at the start.

## [1.45] - 2026-11-07

Both new games are easier, after the first plays on the board.

### Changed

- **Sled run:**
  - It starts 15 % slower (136 px/s instead of 160). The ramp is the same: 2× at 40 s, 3× at 80 s.
  - Obstacles are 20 % narrower (40–112 px instead of 50–140).
  - Easier to see: the slope is lighter, every obstacle has a dark outline, and the colours were
    picked for contrast against each habitat. The dark green bush that hid on grass is now magenta;
    it's a dark fir on snow and red lava on the volcano. Rocks are darker, and ice blocks a deeper
    blue.
- **Waterfall:**
  - The gauge moves 15 % slower: hold, fall, top speed and the surges' push.
  - The green band starts 30 % wider (31 % of the gauge instead of 24 %).
  - A session lasts **60 s** instead of 30, and the band narrows slowly over the whole minute: it
    reaches its narrowest (12 %) at the 60 s mark. Surges speed up over the minute too. Defence
    is still 1 point per 2 s in the band, up to +15 per session.

## [1.44] - 2026-11-07

A new game in PLAY: ride a sled down a slope and tilt the board to dodge, to train SPEED.

### Added

- **Sled run** (fourth slot of the PLAY menu, `docs/NEW_GAMES.md` Task DASH). The pet rides a sled
  in the middle of the screen while the slope scrolls up past it; **tilt the board** left or right
  to steer around rows of rocks, logs and bushes coloured like your pet's habitat. Three hits and
  the run ends.
  - Each run starts with a 3-2-1 countdown that takes the way you hold the board as "straight":
    upright, slanted or lying face up all work the same. If your hand shakes it says "Hold still"
    and counts again (twice at most).
  - The slope speeds up the whole run: twice as fast at 40 s, three times at 80 s, and the rows come
    closer together and more often two at a time. Every row always leaves a gap you can reach.
  - The sled leans into turns and leaves runner tracks; from 2× there are speed lines and snow or
    dust from the runners. A hit jolts the sled and the pet blinks for 1.2 s.
  - Score: rows dodged (record kept). The run gives **SPD +1 per 4 rows** (up to +18, like the bag),
    burns a little weight and tires the pet. Quitting early (the top of the screen, USER, PWR) gives
    nothing.
  - Without an IMU the slot is grey and refuses, like the battle slot.
  - While the run lasts the IMU is read every 40 ms with a faster tilt filter, the step counter is
    paused (tilting isn't walking), and the screen doesn't dim.
- The pet sits in a sled drawn from shapes, so no new sprites or SD card update are needed.
- Serial: `DASH [s]` (a run with no reward; with s it skips the calibration and starts at that
  second's speed), `DASH?` (state and frame time), `STEER <deg>` / `STEER OFF` (fixed tilt);
  `IMU` prints the fast roll; `STATS` adds `dash=` to the records.

### Fixed

- Serial `TAP` now reaches the training bag, the waterfall and the sled run the way a finger does,
  and a game started over serial can't open on top of another one.

## [1.43] - 2026-11-07

A new game in PLAY: meditate under a waterfall to train DEFENSE. (1.42 is the Wi-Fi update, still
on its own branch.)

### Added

- **Waterfall** (fifth slot of the PLAY menu, `docs/NEW_GAMES.md` Task ZEN). The pet sits on a rock
  under a waterfall. **Hold the screen** and its focus gauge rises; **let go** and it falls. Keep
  it in the green band in the middle for 30 s.
  - The gauge has momentum: it keeps moving for a moment after you change, so you learn to let go
    before it reaches the band, not when it gets there.
  - The band narrows from 24 % to 12 % over the session, and from 5 s on the waterfall sends
    **surges** that knock the gauge down, more often and stronger later. Each one shows first as
    a white wave running down the water and reaching the pet as it hits.
  - In the band the pet meditates with a calm aura; below it the water splashes it out of focus;
    above it, it gets restless ("!").
  - Score: seconds in the band (shown live, best kept as a record). A full session gives
    **DEF +1 per 2 s** in the band (up to +15) and **washes the pet** (+10 hygiene), costs a little
    energy and food, and doesn't burn weight. Quitting early (the top of the screen, USER, PWR)
    gives nothing.
  - The screen doesn't dim while you hold it.
- The PLAY menu has room for five games now (ball, battle, bag, an empty slot for the next game,
  waterfall).
- Serial: `ZEN [s]` (a session with no reward, optionally from second s), `ZEN?` (state and frame
  time), `HOLD 1` / `HOLD 0` / `HOLD OFF` (fake finger); `STATS` prints the game records
  (`rec ball=… bag=… zen=…`).

## [1.41] - 2026-11-07

No egg comes home by itself after an ending: you hatch it from the empty home.

### Changed

- **No "Use an egg?" question after a release.** After trying v1.40 on the board, the question was
  redundant: the empty home already has its **Hatch an egg (N)** button. Now every ending
  (release, farewell, runaway) leaves the home empty:
  - the egg that was waiting from the Box goes into the Backpack (with a full Backpack it can't,
    and comes home instead);
  - the farewell's reward egg goes into the Backpack ("GIFT!"; lost with a full Backpack, which
    the popup says);
  - with no egg and nobody in the Box, the gift egg goes into the Backpack too.
  
  With eggs, the empty home shows "Your eggs are waiting!" and the button. Storing a pet in the Box
  still brings an egg home, as in v1.39.
- The gift egg is now an ordinary Backpack egg: like any egg out of the Backpack, it spends the
  Shiny Charm if you hold one.
- Serial: `RELEASE EGG` / `RELEASE EMPTY` are gone (`RELEASE` stays).

## [1.40] - 2026-11-07

Releasing a pet no longer brings an egg you didn't know you had, and you can't end up with nothing.

### Fixed

- **An egg came home after a release "from nowhere".** It was the egg that waits in the
  incubator when you wake a pet from the Box (v1.37). v1.39 limited eggs, but that waiting egg
  stayed invisible. Now it counts as one of your eggs: the WALK page's egg slot includes it, and
  so does the new release question.

### Changed

- **Releasing asks about the egg** (dropped again in v1.41). After "Release X? YES", if you have any egg (the waiting one
  or the Backpack), a second dialog asks "Use an egg?": **Hatch an egg (N)** (the waiting one
  first, then one from the Backpack) or **Leave home empty** (the eggs stay; the waiting egg
  moves into the Backpack, and its hidden species is rolled again when it comes out). With a
  full Backpack and an egg waiting, "Leave home empty" is greyed out. With no answer within 12 s,
  or USER, nothing is released.
- **A gift egg instead of nothing.** When a pet leaves (release, farewell or runaway) and you have
  no egg and nobody in the Box to wake, a new egg comes home with a "GIFT!" popup. It's a normal
  roll: the Shiny Charm is kept. The "Release?" dialog says "A new egg will come" then, and still
  "No egg: home stays empty" when the Box has someone. A store never gives one (the stored pet
  is in the Box).
- **The farewell leaves an egg.** The good ending puts an egg in the Backpack ("GIFT!"), so a
  farewell is always followed by an egg: the waiting one if there was one (the gift then stays in
  the Backpack), else the gift itself. With a full Backpack it still comes home; only with an egg
  waiting *and* a full Backpack is it lost ("Backpack full"). It's given when the goodbye ends,
  not when it starts: a power cut during the goodbye brings the pet back, without an egg.
- **The empty home can hold eggs.** After "Leave home empty" it shows "Your eggs are waiting!" and
  a **Hatch an egg (N)** button. A restart and `EGG <n>` no longer pull an egg home by
  themselves. An egg found on a walk still goes straight home.

### Added

- Serial: `RELEASE`, `RELEASE EGG`, `RELEASE EMPTY` (release with no dialogs); `AGE <min>` (the
  pet's age, to make a final form ready for its farewell). `EGG` also prints
  `held=` (the waiting egg), `owned=` (all your eggs) and `boxPets=`.
- Strings in all eight languages. Render scenes: `release-boxed`, `release-choice` (+ `-ja`,
  `-de`, `-full`), `home-vacant-eggs` (+ `-ja`, `-es`), `farewell-gift`.

### Saves and power cuts

- No new keys. The release choice lives with the goodbye, which isn't saved.
- "Leave home empty" with an egg waiting writes the Backpack before `eggH`: a cut between the two
  leaves one egg too many, never one lost (host test: a cut after every write).

## [1.39] - 2026-11-07

Limited eggs: you find them by walking.

### Changed

- **Eggs are no longer free.** After the starter, an egg only comes from walking: one every
  8000–15000 steps, rolled at random each time. At 5000 steps a day that's about **3 a week** (300
  simulated weeks: 3.04 on average, never fewer than 2 or more than 4 in a week). Every step
  counts, with the pet asleep, an egg at home or the home empty, and apart from the daily cap of
  finds. A found egg shows the usual "FOUND!" popup and goes into the Backpack (up to 9; a 10th is
  lost, "Backpack full").
- **An ending or a store no longer rolls a new egg.** When home becomes free, the egg that was
  waiting comes back (as in v1.37); else one comes out of the Backpack and is rolled then (the
  Shiny Charm is spent on it); else **the home stays empty**.
- The Store and Release dialogs say "No egg: home stays empty" when that will happen.

### Added

- **The empty home:** "NO EGG / Walk to find an egg!", a grey egg where the egg would be, today's
  steps and the Pokédex, and "Swipe right: the Box" when the Box has someone to wake. Nothing ages
  or hatches; a tap gets the deny sound; the screensaver shows only the clock. Waking a pet from the
  Box fills it; so does finding an egg, which goes straight home. In the Box, "Now: Empty".
- **Eggs in the Backpack:** a 7th slot on the WALK page (slots 52 px wide, were 60), the hint
  "Eggs hatch when home is free", and a 16×16 egg icon for the popup.
- Serial: `EGG` (eggs in the Backpack, steps to the next, empty home), `EGG <n>` (set the Backpack
  to n eggs, for tests); `STATS` and `BOX` print the same. `TAP <x> <y>`: a tap through the same
  path as a finger (used to check the v1.38 result lock on the board).
- Strings in all eight languages.

### Saves and power cuts

- New keys: `vac` (empty home, written just before `uid`), `eRem` / `eAt` (steps toward the next
  egg); the Backpack gets a 7th byte. A v1.38 save keeps its pet or egg and starts counting toward
  an egg with the first step.
- `bpack` is now written right **after** `uid`: a store that takes an egg from the Backpack and is cut
  before `uid` comes back from its slot copy with the Backpack untouched. A cut exactly between
  `uid` and `bpack` leaves the egg home and one egg still in the Backpack: one too many, never one
  lost (host test).
- Waking from an egg now writes `eggH` before `boxT`, so a wake cut before the woken pet's `uid`
  tells an egg (rebuilt from the incubator, as before) from an empty home (stays empty). Waking into
  an empty home and storing into one are covered by the cut-after-every-write tests.

## [1.38] - 2026-11-06

Battle polish, from playing the practice battles.

### Changed

- **The result can't be closed by accident.** For 1.8 s after a battle ends, the result screen
  ignores taps. You usually arrive there tapping fast to charge the special, and the next tap closed
  the result before you could see it. "tap: back" appears when a tap works again. The USER key still
  closes it right away, and it still closes by itself after 7 s.
- **The special meter is five arrows, `> > > > >`**, instead of five round pips (same colours: white
  empty, yellow charged, blinking when the special is ready, grey outlines while it rests).
- **A "Tap!" box** sits after the arrows while a tap counts, so you know when to start tapping. It
  goes away when the meter is full or resting. In all eight languages.

## [1.37] - 2026-11-06

The Box ([NEXT_FEATURES.md, Task BOX](docs/NEXT_FEATURES.md#task-box-store-a-pet-raise-another)):
store a pet, raise another, and swap back any time.

### Added

- **The Box.** Swipe right from home, from the pet or from the egg: 6 slots where pets
  **hibernate**. Each slot shows the pet dimmed with a "z", its name, level and a star if it's
  shiny; "Now" below shows the active pet. Swipe left, tap the title or press USER to go back.
  - **Store:** tap an empty slot ("+") and confirm. The pet goes in and an egg takes its place:
    the egg that was waiting, or a new one. Storing isn't an ending, so the next egg's odds don't
    change. A sleeping pet can be stored and comes back asleep.
  - **Wake:** tap a stored pet and confirm. With a hatched pet active the two swap places in that
    slot (a full box can still swap), and the dialog says who goes in. With an egg active, the egg
    **waits as it is** (species, shiny roll, cracks) and comes back after the next store or
    ending; a small sleeping egg next to "Now" shows it. Storing and waking never re-roll an egg
    or spend the Shiny Charm twice.
  - **Hibernation is total:** a stored pet doesn't age, grow, get hungry or slip up, also while
    the board is off. Each pet keeps its bond, its own daily bond cap and its medals; streak,
    steps, finds, goals, the Backpack, records and the Pokédex stay with the player.
  - Not while the pet is evolving or saying goodbye. A tap that can't work (an empty slot with
    the egg active, a damaged slot) shakes the slot with the deny sound.
- **Effects:** after YES, a light flies between the pet at "Now" and the slot (two cross in a
  swap) in 0.6 s, with a falling or rising sparkle sound. The last frame already shows the result
  and stays on screen while the move is saved (40–180 ms on the board, loading the sprite included). Back home, the active pet (or egg) comes out of
  a light. Celebrations of the other pet still waiting (a level-up, a medal) are dropped; the
  streak and goal banners stay.
- **Each pet has a `uid`**, rolled when it hatches (the Link's friend list can use it later).
- **Damaged slots** (bad CRC, unknown record version) show "?" and are never loaded or
  overwritten; only `WIPE` or `BOXCLR` clears them.
- Serial: `BOX` (each slot's uid, species, level, CRC, and the waiting egg), `STORE <k>` /
  `WAKE <k>` (slot 0–5, like YES without the light), `BOXFILL` (made-up pets in the empty slots, with the medals their level and species already earn),
  `BOXCLR <k>`, `NVS` (used and free NVS entries), `FX box` (the home effect alone). `STATS` ends
  with `box used=… uid=… eggHeld=…`.
- Strings for the Box in all eight languages.

### Changed

- **Side swipes split:** left opens the Pokédex (as any side swipe did), right opens the Box.
- After an ending, the egg that was waiting comes back instead of a new roll.

### Power cuts

Moving a pet writes to flash at once, and a cut at any moment never loses a pet. Every move first
writes a whole copy of the pet being moved, the active pet's `uid` is the last key `save()`
writes, and the boot finishes or undoes a move that was cut:
- store: the slot copy first, then the egg. Cut before the egg's `uid` is written, the pet comes
  back from its slot copy (the spec cleared the slot instead; the active keys can be half
  overwritten by then, and the host tests showed that loses the pet);
- wake: a transfer copy (`boxT`) first. Cut before the woken pet's `uid` is written, the swap is
  finished from `boxT`, or the egg is rebuilt from the incubator (it only loses its minutes).

The host tests cut the power after every single write of a store, a store with a waiting egg, a
swap and a wake with an egg, and boot twice: every pet is there exactly once, unchanged.

### Updating

A save from v1.36 loads with an empty box, and the current pet gets its `uid`. The Box should
take about 4 NVS entries per slot (24 when full) of the ~500; `NVS` measures it on the board.

### Fixed

- `tools/test_i18n_formats.py` expected 8 medals since the Marathon medal (v1.25) made 9; it reads
  `MED_COUNT` from `pet.h` now.

## [1.36] - 2026-11-06

Walking speeds up levelling ([GAMEPLAY_TUNING.md, #6 STEPLV](docs/GAMEPLAY_TUNING.md#6-steplv-walking-speeds-up-levelling)).

### Changed

- **The daily step goals give levels:** 3000 → +1, 6000 → +1, 10000 → +2, so up to 4 a day.
  The level bar keeps how full it was and the pet doesn't age. Several goals crossed at once
  give all their levels together.
- The goal banner shows "+1 Lv" / "+2 Lv" (or the total, "+4 Lv", when the goals came
  together); the level-up animation and jingle play as well, one after the other.
- **The 10000 goal no longer gives a Rare Candy**: the +2 levels replace it. Its joy, bond
  and the Marathon medal stay. Candies already in the Backpack still work (+1).
- As with every walking reward, a goal crossed while the pet sleeps gives no levels: it only
  marks the day and the streak.
- `FX goal` / `FX goal3` show the banners with "+1 Lv" / "+2 Lv".

## [1.35] - 2026-11-06

Level pace ([GAMEPLAY_TUNING.md, #5 CURVE](docs/GAMEPLAY_TUNING.md#5-curve-the-level-pace-follows-how-hard-the-pet-is-to-raise)):
until now every level took one hour of age, from Lv 1 to Lv 999.

### Changed

- **Each level costs more than the last**, as a stronger pet is harder to raise:
  - Lv 1–10: 20 min per level;
  - Lv 11–89: a log curve, `20 + 160 · ln(L − 10) / ln 80` minutes, from 20 up to 180;
  - Lv 90 on: 3 h per level.

  First evolutions come sooner (Lv 16 after ~8 h instead of 15 h), later ones take longer
  (Lv 36 after ~2 days instead of 1.5). Three days of growth are Lv 46; Lv 90 takes ~8 days.
- **Levels come from a growth counter, not from age.** It runs with the age once the pet has
  hatched (awake, asleep and while powered off), and the Rare Candy pushes it ahead. Age stays
  real time: the days on the card and the 3-day farewell don't move when a candy is eaten.
- **Rare Candy:** still +1 level, and now the level bar keeps how full it was (it used to jump
  to the start of the next level). It no longer ages the pet.
- **Progress card:** the bar and "N min to Lv.X" follow the cost of the current level
  (20–180 min). At Lv 999 the bar stays full with no "next level" line.
- **Serial:** `LVL n` now puts the pet at the start of level n (it used to give level n + 1,
  through the age). `STATS` prints a new line, `grow=… lv=… into=…/… age=…`.

### Updating

A pet from an earlier version keeps its level and how full its bar was: the save has no
growth yet, so it's worked out once from the age (old level = 1 + age / 60) and saved from
then on.

## [1.34] - 2026-11-06

All the games in one menu
([GAMEPLAY_TUNING.md, #4 GAMES](docs/GAMEPLAY_TUNING.md#4-games-all-games-in-the-play-menu)).

### Changed

- **The training bag moves into the PLAY menu**, next to the ball game and the practice
  battle. The menu has three slots now (ball | crossed swords | red bag), the same size as
  the food menu's. The bag works as before: 10 s of hits, trains STRENGTH.
- **The stat card's Battle page** loses its "Train strength" button. The four bars (ATK,
  DEF, SPD, WGT) spread over the page, and a tap anywhere closes the card as on the other
  pages.

### Added

- `ICON_SACK`: a 16×16 red bag icon in `tools/sprites.py` (regenerated `species.h`).

### Removed

- The `S_TRAIN_STR` string, in all eight languages.

## [1.33] - 2026-11-06

The ball game speeds up all the time
([GAMEPLAY_TUNING.md, #1 BALL](docs/GAMEPLAY_TUNING.md#1-ball-the-ball-game-speeds-up-all-the-time)).
Until now three ramps (the ball's sideways drift, gravity and the tap's lift) grew with the
score, but they all stopped by score 48, and because gravity and lift grew together the time
in the air barely changed. Past ~48 points the game stayed the same.

### Changed

- **One speed for the whole game.** The ball always follows the arc it had at score 1, and
  the whole simulation runs faster as the score rises: 1× at 1 point, 1.49× at 40, **2× at
  80** (the same arc in half the time), and it keeps rising at the same rate up to 3× at
  159 points. The pet chasing the ball speeds up with it.
- The ball's arc is now an exact parabola for any step length, so a slow frame no longer
  changes its path (a frame that comes very late still counts as at most 3 steps, before
  the speed factor).
- The saved high score stays as it was, set under the old ramps.

### Added

- `ballgame.h`: the game's speed, constants and physics as pure logic, with host tests
  (`test/test_ballgame.cpp`).
- Serial command `BALL <score>`: opens the ball game at that score, to feel 1×, 1.5× and 2×
  without playing up to them. A game opened that way doesn't touch the record or give
  rewards.

## [1.32] - 2026-11-06

PWR cycle ([GAMEPLAY_TUNING.md, #3 PWR](docs/GAMEPLAY_TUNING.md#3-pwr-game--screensaver--off--game)):
the screensaver only came after 5 minutes untouched.

### Changed

- **A short PWR press moves to the next of three views:** the game → the screensaver → screen off
  → the game. Until now it only switched the screen off and on.
  - The 5-minute screensaver counts as the screensaver, so one press turns the screen off. A
    dimmed (90 s) or face-down screen counts as the game.
  - The PWR screensaver is the 5-minute one: brightness 40, one frame a second, light sleep on
    battery, amplifier off. A touch, USER, BOOT or a shake wakes it, as before.
  - Eating, a heart, an evolution or a ceremony wakes a dimmed screen by itself, but no longer
    a screensaver you put on with PWR.
  - A battle quits (no reward) when PWR goes to the screensaver, as it did when it went off. The
    ball game and the bag freeze and carry on when woken, as with the screen off.
  - Holding PWR for 4 s still powers the board off.

### Added

- `PWR` over serial: the same as a short press; prints the new view (`on`, `saver`, `off`).

## [1.31] - 2026-11-06

Sleep brightness ([GAMEPLAY_TUNING.md, #2 LIT](docs/GAMEPLAY_TUNING.md#2-lit-the-screen-stays-as-bright-while-the-pet-sleeps)):
with the pet asleep the screen was too dark to see.

### Changed

- **The screen is as bright with the pet asleep as awake.** `brightnessFor()` no longer looks at
  sleep: the level you picked (BOOT), 60 when dimmed after 90 s and 40 on the screensaver after
  5 min. Until now a sleeping pet dropped them to 25, 10 and 16. `SAVER_BRIGHT_SLEEP` is gone.
- The screensaver clock keeps its usual gray while the pet sleeps (it was a darker gray).
- Unchanged: the night scene still draws with the lights off, a sleeping pet left alone still
  draws at 2 fps, the speaker amplifier stays off, and the low-battery caps still apply. Left
  untouched overnight the screen still dims and goes to the screensaver; the only lasting cost is
  the mostly-black screensaver at 40 instead of 16.

## [1.30] - 2026-11-05

Feedback effects ([NEXT_FEATURES.md, Task FX](docs/NEXT_FEATURES.md#task-fx-feedback-for-what-the-pet-does)):
until now a level-up only beeped (even with the screen off), the bars jumped, and a medal
earned with the screen off was never seen.

### Added

- **Level-up animation and sound.** Every level-up, whatever caused it (the hour, time
  powered off, a Rare Candy, `LVL`), plays a new rising jingle (`SFX_LEVELUP`) and then, on
  the home screen:
  - sparkles rise around the pet;
  - it does its pose;
  - a "LEVEL UP!" pill shows "Lv.13", or "Lv.12 > Lv.18" for several levels at once;
  - the level in the header flashes;
  - for the last 1.5 s the pill shows the ATK/DEF/SPD gained.

  The jingle plays **as soon as the level is reached**, even with the screen off, and
  doesn't turn the screen on. The animation waits until someone can see it and is then
  silent. With the pet asleep there's no jingle; animation and sound come when it wakes.
- **One celebration at a time.** Level-up, medal, streak milestone and step goal banners
  queue in that order. Each banner's time starts when it's shown, not when it's earned:
  - a medal earned with the screen off is no longer lost;
  - the Lv.10 medal now follows the level-up instead of drawing over it.

  Banners slide in from above. Medals and the 10000-step goal add confetti. The evolve,
  farewell and runaway buttons wait while a banner is up. The streak milestone now has a
  sound.
- **Needs bars slide** to their new value instead of jumping. Feeding, the bath, items, the
  minigame and the training bag float a green "+N" (or red "−N") up from each bar that
  changed by 3 or more.
- **Small effects:**
  - a little heart with "+N" when bond rises (at most every 10 s);
  - "ATK +3" (or DEF/SPD) with an attack when training rises: vitamins, the bag, the
    minigame;
  - a "!" bubble and a soft falling sound (`SFX_OOPS`) when a care slip-up is counted,
    only with the screen on;
  - a hatching effect: the egg shakes, the shell bursts with a white flash, and the pet
    appears posing;
  - tapped buttons look pressed;
  - FOOD, PLAY and BATH shake (with the deny sound) when they can't be used: asleep, or
    already bathing.
- `FX <effect>` over serial shows any effect without changing the save. `PERF` adds the
  effects' draw time, and `STATS` adds the queue and why it waits. 21 tests in
  `test/test_fx.cpp`, 6 more in `test/test_pet.cpp`, and 23 render scenes.

### Changed

- Vitamins close the Pokémon card like the Golden Berry and the Rare Candy, so you see the
  "ATK +3".
- `Pet` no longer times or plays its celebrations. Medals and milestones are flags the UI
  collects (`takeMedal()`, `takeMilestone()`). Level-up, medal and hatch sounds moved to the
  UI.
- Two medals earned before either is shown both get their banner. Before, the second
  overwrote the first.

## [1.29] - 2026-11-05

### Changed

- **The screensaver's clock is three times bigger** (text size 9, was 3): it
  was hard to read from a distance. The pet and the clock now drift over a
  smaller area (±50 px, was ±112 / ±96) so the wider clock never reaches the
  round edge; the test checks the clock's and the pet's corners, not a circle.

## [1.28] - 2026-11-05

AMOLED burn-in protection: the background and the UI chrome were static, and the
only protection was idle dimming.

### Added

- **Pixel orbit.** Every 3 minutes the whole picture moves 4 px to the next of 9
  positions around its usual place (`burnin.h`), so no fixed edge (header,
  bars, buttons, horizon) burns into the same pixels. Positions stay even, as
  the CO5300 needs; the strip the picture uncovers is painted black on the
  panel, static screens are sent again at the new place, and taps are mapped
  through the current position.
- **Screensaver.** After 5 minutes untouched the screen no longer shows the
  whole scene at brightness 8: it goes black with the pet (its idle or sleep
  animation) and the clock drifting slowly around the circle, at brightness 40
  (16 while the pet sleeps, never above your level). A touch, USER, BOOT or a
  shake brings back what was open, the first touch only waking. Face-down keeps
  the old dark screen. Frame rate (1 fps) and light sleep are unchanged.
- `SAVER` and `ORBIT [n]` over serial; `HEALTH` prints the orbit step and
  whether the screensaver is on. Tests in `test/test_burnin.cpp` (even, in-panel
  positions, small steps; the screensaver stays inside the circle and moves
  slowly) and `test_power.cpp`; render scenes for the screensaver and a moved
  picture.

## [1.27] - 2026-11-05

### Added

- **Three new backgrounds**, for the types that all shared the meadow:
  - **Power plant** (electric: Pikachu, Magnemite, Voltorb, Jolteon, Zapdos…):
    a skyline behind the hill with a chimney puffing smoke, two pylons with
    cables that sway in the wind and a spark every ~7 s; at night the windows
    light up and a few blink.
  - **Swamp** (poison: Ekans, Nidoran, Grimer, Koffing…): a murky pond with
    ripples and bubbles that rise and pop, reeds swaying, a bare tree.
  - **Ruins** (ghost and psychic: Gastly, Abra, Drowzee, Mewtwo…): broken stone
    pillars and a fallen one under a violet-tinted sky, with floating wisps
    (more at night).
  Normal, fighting and flying stay in the meadow. The minigame, the training bag
  and the battle field use the new biomes' ground colours. Each draws within
  2 ms of the beach on the board (`PERF`).

### Changed

- `dex.h` carries biomes 6–8 (`tools/gen_dex.py`'s `TYPE_BIOME`); 34 species
  moved. A pet keeps its species, so it just wakes up somewhere new.

## [1.26] - 2026-11-05

### Added

- **The meadow is tall grass that sways.** The meadow background (normal,
  electric, fighting, poison, psychic and ghost types, and the egg) used to have
  four static tufts. It now has a jagged edge of grass along the hill, tufts of
  fanned blades with flowers in the middle, and a front row of tufts drawn over
  the pet's feet. Everything sways with `wind.h`: a gentle back-and-forth,
  out of phase across the screen, plus a gust that sweeps from left to right
  every 12 s. At night the grass and flowers darken with the rest.
- The forest's conifer tips sway with the same wind.
- `BIOME <n>` over serial previews another biome on the home screen without
  touching the pet or the save (`BIOME` alone goes back); `PERF` prints the
  background's draw time. On the board the meadow takes 16.7 ms against the
  beach's 14.8 ms.
- `test/test_wind.cpp`: the sway stays in range, is the same for the same
  instant, the gust crosses left to right, and neighbouring columns move out of
  phase. Render scenes for the meadow mid-gust and at dusk.

## [1.25] - 2026-11-05

Saves from v1.24 load as they are: a goal already reached today counts as the
3000 one, and the Backpack gets an empty Rare Candy slot.

### Added

- **Step goals at 3000, 6000 and 10000.** Each fires once a day, in order: 3000
  as before (+10 JOY, a bonus find, a streak day); 6000 gives +10 JOY, +2 bond
  and a bonus find; 10000 gives +15 JOY, +3 bond and a **Rare Candy**, and the
  first time the **Marathon** medal (the 9th). The goals' bond comes on top of
  the daily bond cap and their gifts on top of the 5 random finds a day. If one
  batch of steps crosses several goals, all of them pay out and the banner
  shows the highest; the 10000 banner is larger, with three flags and the candy.
- **Rare Candy**, a new Backpack item (at most 9), only from the 10000 goal:
  using it gives +1 level, which can make the pet ready to evolve.
- The WALK page's ring fills toward the next goal (`/6000`, `/10000`), with a
  flag per goal reached; FINDS shows the random finds out of 5 and `+n` for the
  goals' gifts. The Backpack has 6 slots, slightly narrower.
- `STEPS` and `STATS` over serial print the goal reached today, the gift finds
  and the Rare Candy count.

### Changed

- The found-item popups now keep the newest when more than 8 pile up with the
  screen dark (they used to keep the oldest 6 and drop the rest), so the Rare
  Candy's popup isn't lost. The items always reach the Backpack either way.

## [1.24] - 2026-11-05

Practice battles, part 3a of the link task in
[docs/FEATURES.md](docs/FEATURES.md#3a-battle-engine-and-practice-battle): the
battle engine, its screen, and a battle against a simulated opponent on one
board. Saves from v1.23 load as they are.

### Added

- **Practice battle**, from the new PLAY menu (ball game | battle) or `BATTLE
  [<dex>]` over serial. An automatic battle against a line of your egg rarity at
  your level ±3, with average genes and your average training: a VS card with
  an intro jingle, the pets walk in, then one attack every 1.3 s with the PMD
  Attack and Hurt animations, HP bars, and captions (super effective, not very
  effective, no effect, critical, special). Your pet stands bottom-left, the
  opponent top-right. The result screen shows the winner posing.
- **The special attack:** tapping the battle screen fills a 5-pip meter; when
  full, your next attack has 30 % more power, a flash and a shake, then the
  meter rests for 2 attacks. Taps during the intro don't count.
- **Reward:** +3 JOY at most once an hour, win or lose; USER quits with none.
- `battle.h`, the pure engine (shared with the coming linked battles): card
  stats with the level capped at 100, Gen 1 damage, every hit 5–25 % of max HP
  (30 % for a special), 1 in 16 critical, faster first, 15 attacks at most,
  deterministic for a seed (xorshift32).
- **Gen 1 types:** the Pokédex gets Flying and the second type of the 62
  dual-type species (`TYPE2` in `tools/dex_data.py`), plus each line's base form;
  `dex.h` carries `type1`, `type2` and `base`. Battles use the full 15-type
  chart, with its Gen 1 quirks.
- Sounds: the intro jingle and hit, critical, special, win and lose effects. A
  crossed-swords icon for the menu. The new texts in all 8 languages.
- Tests: `test/test_battle.cpp` (type spot checks, damage clamps, the special
  and its cooldown, turn order, determinism, and all 151×151 pairings at levels
  5, 30 and 100: every battle lasts 7–15 attacks and the clearly stronger pet
  wins), the type and base fields in `test_dex.cpp` and `test_tools.py`, the
  practice reward in `test_pet.cpp`. Render scenes for the menu, the VS card,
  the field, a special, the result and a draw.

### Changed

- The FOOD menu is now one of two pop-up menus (`menuKind`), and neither lets a
  horizontal swipe open the Pokédex on top of it any more.
- `audio.cpp`'s effect table is sized by its entries and checked against
  `SFX_COUNT`: a sound added to the enum and not to the table no longer
  compiles (it used to play silence).
## [1.23] - 2026-11-05

### Added

- **Brightness levels.** The BOOT key, unused by the game until now, steps
  through 4 levels (50 / 100 / 150 / 220): a sun and 4 dots show the level for
  a moment, and the 4th press goes back to the dimmest. The clock screen
  (swipe down) has the same control as a sun pill between sound and language.
  The level is saved (`bri`, written 3 s after the last change) and kept across
  restarts; BOOT also wakes the board from light sleep, and on a dim or dark
  screen the first press only wakes it. `BRIGHT [n]` over serial reads or sets
  it; the `HEALTH` log prints it.

### Changed

- The idle dimming (60, then 8) and the sleeping pet's 25 never go above the
  chosen level. The fixed 145 on battery / 180 on USB is gone: the default level
  is 150 either way.

## [1.22] - 2026-11-05

After a day on the board, weight never left 0 and bond filled far too fast.
Saves from v1.21 load as they are.

### Changed

- **Weight burns off slowly.** Weight is still extra fat (0 = fit), but the pet
  burns 1 every 15 minutes awake and every 30 asleep, instead of 1 every 3
  minutes: a candy (+12) used to vanish in 36 minutes and now lasts about 3
  hours. Steps burn 1 per 1000 (was 250), the minigame `score / 2` (was
  `score × 2`) and the training bag `hits / 10` (was `hits / 3`).
- **Bond takes about 8 days to max.** The daily cap through care is 10 (was
  20), plus 4 for the first care of the day: at most 14 a day, so 100 on day 8
  of full care instead of day 5.
- **Petting gives bond once every 15 minutes.** JOY and the heart still come on
  every tap; ten taps in a row used to fill half the day's cap.

### Fixed

- A +2 bond one point below the daily cap no longer goes past it.
- The README's bond cap ("+8/day", from before v1.4) and firmware badge (v1.20).

## [1.21] - 2026-11-04

### Changed

- **Steps start counting after 8 in a row, not 4.** On the board, 100 steps
  counted by hand in a pocket came out as 114: taking the board out of the
  pocket to look at it, or moving it after stopping, made bursts of 4 that
  passed the old entry. With 8 they count nothing, while every recorded walk
  and run counts the same. Walks shorter than 8 steps no longer count.

### Added

- `tools/imu_capture.py` records a walk from the running game over USB
  (`IMULOG`, without restarting the board) into `test/data/imu/`, with the
  game's own count. Four new captures there: 100-step walks in a pocket and
  in the hand, another hand walk, and taking the board out of a pocket to look
  at it. On the board, v1.21 counts the 100 steps in the hand as 105.

### Fixed

- `tools/imu_replay.py` read `IMULOG` output only after deleting its closing
  `[imulog] end` line by hand; it now skips any line that isn't a sample.

## [1.20] - 2026-11-04

Steps and the motion tricks, from the board's QMI8658 IMU (Tasks 1 and 2 of
[docs/FEATURES.md](docs/FEATURES.md), shipped together). Saves from v1.19 load
as they are: the new counters and the Backpack start at zero.

### Added

- **Steps.** The accelerometer runs all the time (±8 g, 62.5 Hz, gyro and the
  chip's low-pass filter off) and the game reads its FIFO with its own chunked
  reader, once a second while the screen is dark and every 100 ms while it is
  lit. Steps are counted in software (`steps.h`; the chip's pedometer counts
  nothing on this board): 4 in a row before counting starts, and a shake pauses
  it. Steps today (reset at midnight) and a lifetime total are the player's.
- **Walk care** while the pet is hatched and awake: +1 JOY per 100 steps (max
  +30 a day), −1 weight per 250, +1 bond per 1000. A **daily goal** of 3000
  steps gives +10 JOY, a bonus find and a day of streak, with a banner.
- **Finds and the Backpack.** Every 800–1200 rewarded steps (max 5 a day) the
  pet finds a Golden Berry, a vitamin (Protein / Iron / Carbos: +3 ATK / DEF /
  SPD training) or a Shiny Charm (×3 shiny odds for the next egg). A popup shows
  each find; the Backpack holds 9 of each.
- **WALK page**, the stat card's 5th: steps today with a ring toward the goal,
  the total, today's finds and the Backpack; tap an item to use it. Without an
  IMU it says so.
- **Motion tricks** (`motion.h`): shake to light the screen, and with it lit to
  wake a sleeping pet (grumpy) or make an awake one dizzy; lay the board
  face-down for 3 s to put the screen (and at night the pet) to sleep; tilt it
  and the pet walks or slides downhill. Spoilers in the README.
- New icons (Golden Berry, the three vitamins, Shiny Charm, goal flag) in
  `tools/sprites.py`, and the new texts in all 8 languages.
- Serial: `STEPS <n>`, `IMU`, `IMULOG <s>`, `SHAKE`, `FACEDOWN [0]`; `STATS`
  prints the steps and the Backpack.
- Tests: `test/test_steps.cpp` and `test/test_motion.cpp` run the detectors on
  the recorded captures in `test/data/imu/` and on synthetic signals; the walk
  rules, the Backpack, the charm and the reactions are in `test/test_pet.cpp`.
  Render scenes for the WALK page, the popups and the reactions.

### Changed

- **I2C at 400 kHz** (`BOARD_I2C_HZ`), up from Wire's 100 kHz default, so a
  second of IMU samples reads in about 10 ms instead of 36.
- The daily bond cap now resets at midnight (`bondDay`); before, yesterday's
  cap held until the first care of the day.

### Added (since 1.19, before the steps)

- **USER button = back.** It closes the screen or dialog on top: gallery detail →
  grid → home, stat card, rename keyboard (name not saved), clock screen (time not
  applied), minigame and bag (quit without reward), and the feed / release /
  evolve / farewell dialogs. On a dim or dark screen the first press only wakes it,
  and it also wakes the board from light sleep. `BACK` over serial does the same.

- **Feature spec** ([docs/FEATURES.md](docs/FEATURES.md)) for the next three
  tasks: steps counted from the IMU, motion easter eggs, and playdates and
  battles between two boards. The first two are in this release.

- **Bring-up: IMU probe.** After the Phase 1 checks the bring-up firmware runs
  the QMI8658 the way the steps and motion features will, shows it in big type,
  records labelled 15 s captures to the SD card (BOOT; USER picks the label) and
  dumps registers or tests the FIFO over serial. What it found is in
  `docs/FEATURES.md` ("Measured on the board"); the captures are in
  `test/data/imu/` and `tools/imu_replay.py` replays them through the prototype
  step and shake detectors.

### Changed (since 1.19, before the steps)

- **Quieter sound:** the DAC volume drops from 0 dB to -10 dB (about half as
  loud).

## [1.19] - 2026-11-04

The port to the **Waveshare ESP32-S3-Touch-AMOLED-2.16** (square 480x480
AMOLED). This version targets the 2.16" board only; v1.18 and earlier are for
the round 1.75". Details and sources: [docs/AMOLED-2.16.md](docs/AMOLED-2.16.md).

### Changed

- **Round screen on a square panel.** The game still draws its 466x466 round
  UI; the display layer places it on the 480x480 panel and frames it with an
  anti-aliased round mask, so it looks like the original with black around it
  (black AMOLED pixels are off). `-D TP_ROUND_FRAME=0` shows the square canvas.
- Board support for the 2.16": `board_amoled_216.h` replaces `pin_config.h`;
  panel offsets 0/0 and MADCTL 0xA0; CST9220 touch with its own axis mapping,
  converted to the game's coordinates; no PMU rail is touched (the 1.75" needed
  BLDO1 for the panel); 4.2 V charge target as in Waveshare's demo.
- QSPI clock back to 40 MHz, the speed Waveshare's demo runs this panel at
  (`BOARD_LCD_QSPI_HZ`). The 1.75" ran at 80 MHz, about 10 ms faster per
  frame; it can return once the 2.16" panel is shown to be clean at 80 MHz.
- Built with PlatformIO (`platformio.ini`), with the platform, core and every
  library pinned. arduino-cli still builds it, with the same versions in CI.

### Added

- `bringup/`: a hardware test firmware for a new board (panel, touch, PMU,
  IMU, RTC, buttons, microSD), flashed with `pio run -e bringup -t upload`.
- `tools/render/`: renders every screen on the PC as the PNG the panel would
  show, from the real drawing code.
- `test/test_roundmask.cpp`: the round frame's geometry and edge.
- [docs/DEVICE_TESTS.md](docs/DEVICE_TESTS.md): what to check on the board.

### Fixed

- The daily streak badge was drawn in a corner outside the round screen and
  never showed. It now sits next to the battery icon.
- A two-finger touch could write past the touch coordinates: SensorLib returns
  every finger the chip reports, not just the one asked for.

## [1.18] - 2026-10-27

Three contributions from **ViezeVingertjes** (PRs #25, #26 and #27), merged together.

### Added

- **Battery percentage from a LiPo discharge curve** (`batcurve.h`). On battery
  the figure comes from a typical single-cell curve over a smoothed voltage, and
  only goes down while discharging, so the charge-inflated voltage right after
  unplugging does not raise it. On USB or while charging the PMU's own gauge is
  still used.
- **Safe power-off.** When the smoothed voltage stays under 3.30 V for 30 s (and
  not in the first 30 s after boot) the pet is saved and the PMU powers off. The
  PMU is also set to cut at 3.1 V as a backstop. Assumes a 4.2 V LiPo/Li-ion
  cell, like the one the board is designed for.
- **Power policy** (`power.h`): the frame rate follows activity (10 fps in use,
  down to 1 fps when the screen is almost off, 2 fps while the pet sleeps
  untouched), static screens (keyboard, clock, card pages 2-4, starter choice)
  are painted once, the speaker amplifier is off while the pet sleeps or the
  screen is dimmed, and under 20 % battery the brightness is capped and frames
  are slower. About 68 % fewer frames reach the panel over 10 idle minutes.
- **Light sleep** with the screen off or almost off, on battery only. A touch
  wakes it. Never with USB connected, so the serial port for the SD card stays
  available.

### Changed

- Sprites are drawn as runs of equal pixels instead of one rectangle per pixel
  (same output, far fewer draw calls), and `loop()` yields 1 ms on passes that
  do not draw.
- The pet walks by real time, so a lower frame rate does not slow it down.
- Battery is read over I2C every 10 s instead of 2 s when the screen is off.

## [1.17] - 2026-09-18

### Added

- **Korean, the eighth language.** Full UI (85 strings), the three medal name
  lengths and the 151 gen-1 species names, on the same `STRINGS[LANG][StrId]`
  structure as every other language. The text measurement centralised in 1.15
  carries almost all of it; the four byte-based spots a UTF-8 row turned up are
  listed under Fixed.
- `u8g2_font_unifont_t_korean2` for Hangul, selected per language in
  `applyLangFont()` rather than through a single `CJK_FONT`. The Korean added
  uses 296 distinct syllables, all of them in KS X 1001, the 2350-syllable set
  that matches the size of `korean2`; `korean1` holds 478. Coverage was checked
  as membership in KS X 1001 rather than by walking the font table, and the
  ASCII in the strings is assumed present. Not yet checked on the board:
  whether `CJK_SIZE_DIV` suits `korean2` as it does the Japanese subset.

### Fixed

- **The release dialog could cut a Korean name mid-character.**
  `renderRelease()` built into `char q[28]`. `"%s 놓아줄까요?"` is 17 bytes
  before the name, so names of four syllables or more (34 of the 151) did not
  fit, and `snprintf` truncated inside a 3-byte sequence, leaving a tail the
  font cannot decode. Now 48; the longest case needs 33 bytes including the
  terminator.
- **Three places sized and positioned text with `strlen()`**, which counts
  bytes: the stat-card header, the species name under a nickname, and the
  gallery detail header. On a UTF-8 row the centring offset and the auto-shrink
  threshold worked off a byte count rather than a width. All three now go
  through `textW()` / `centerX()`. With the classic font `textW()` returns
  `strlen()*6*size`, the same expression as before, so the six Latin languages
  land on the same coordinate at the same size, checked at every length from 1
  to 25.
- **Three Japanese texts were cut short**, all already in 1.15 and 1.16.
  Their buffers were sized when every string was one byte per character, and
  `snprintf` truncates without a trace. The minigame record read `きろく 2`
  with a best of 219, since `char rec[12]` left room for one digit. The streak
  milestone banner never fit at all: `"%u にちれんぞく！"` passes 20 bytes with a
  single digit, and the cut landed mid-character. The streak line on the stat
  card lost digits from 100 days on. The release dialog fixed above was the
  fourth.
- **Every formatted text is now checked against its buffer, in all eight
  languages.** A new test in `test/test_tools.py` finds each
  `snprintf(buf, sizeof(buf), T(...))` in the sketch, reads the size of `buf`,
  and computes the worst case per language from the argument types (5 digits
  for `%u`/`%d`, 10 for `%lu`, and a declared maximum for each `%s`). It is what
  caught the three above, and it would have caught all four. To keep it passing
  by type rather than by typical value, four more buffers get headroom they had
  not yet needed: the medal count, the next-level line, the evolution countdown
  and the profile line.
- **`tools/test_i18n_formats.py` reads only the first `len(LANGS)` language
  blocks**, and `LANGS` listed six, so later rows were skipped without a
  warning. It now lists all eight, and the docstring notes that it needs to
  stay complete.
- **`test/test_i18n.cpp`'s `LANG_NAME[LANG_COUNT]` had six entries**, fewer
  than `LANG_COUNT`, so every entry past the sixth was null. Four of the tests
  build a label from `LANG_NAME[lang]` on every iteration, not only when a
  check fails, so each run passed a null pointer to `%s`. Now lists all eight.

## [1.16] - 2026-09-09

### Fixed

- **Japanese was silently dropping every `！` and `？`.** 21 exclamation marks
  and 4 question marks — a quarter of the Japanese strings, including the mood
  line on the main screen (`ごきげん！` rendered as `ごきげん`). The cause is that
  `u8g2_font_unifont_t_japanese1` carries kana and kanji but no CJK punctuation
  at all — no `！？。、「」` — and `Arduino_GFX` draws nothing for a glyph it can't
  find, without even advancing the cursor, so the loss is invisible in the
  source and on screen. Switched to `japanese3`, the only U8g2 Japanese font
  that has them. Same unifont family: the metrics header is byte-identical and
  all 226 codepoints the firmware uses have byte-identical bitmaps, so nothing
  moves. Costs 102 KB of flash (705 KB → 810 KB, 22% → 25% of the app
  partition); RAM is unchanged.
- **Nidoran♀ and Nidoran♂ both showed as ニドラン in Japanese**, leaving #29
  and #32 indistinguishable in the Pokédex. No U8g2 unifont subset carries
  ♀ (U+2640) or ♂ (U+2642) — not `japanese*`, `korean*` or `chinese*` — and
  `Arduino_GFX` draws nothing for a glyph it can't find, without even
  advancing the cursor. `gen_names.py` already substituted F and M on the
  Latin path; it now does the same on the UTF-8 one, so the names read
  ニドランF and ニドランM. Convention chosen by @usakomint, who preferred it
  over ニドラン(女)/(男) as closer to a species name and shorter on a small
  round screen.

Both confirmed on hardware by @usakomint, who also — without knowing it —
supplied the evidence for the first one: the missing `！` was visible in a
photo he posted of the v1.15 main screen.

## [1.15] - 2026-09-08

### Added

- **Japanese.** UI, medals and all 151 species names in katakana (フシギダネ,
  ピカチュウ). Selectable from the settings screen like any other language.

### Changed

- Text measurement and cursor positioning are now centralized (`textW()`,
  `centerX()`, `setCur()`, `setSize()`, `printT()`), replacing ~180 sites that
  assumed one byte per character and a fixed 6 px width. Latin languages render
  identically — the equivalence is arithmetic, not approximate. This is what
  makes CJK possible without a per-language branch at every draw site, and
  Chinese and Korean now only need their strings.
- Bar positions on the stat card and the care row are derived from the width of
  the widest translated label instead of fixed coordinates, so they stay aligned
  in any language. With Latin labels the numbers come out identical to before.
- New dependency: **U8g2**, for its CJK font data only.

Japanese font handling, readability and layout were all tuned against real
hardware by @usakomint, who found and diagnosed every issue in the process.

## [1.11] - 2026-09-07

### Fixed

- **The whole loop froze for exactly 1 second when touching the screen.**
  `touch.getPoint()` hung on a sleeping CST9217 for the ESP32 I2C driver's
  default 1000 ms timeout, which `Wire.setTimeOut(50)` doesn't bound because
  SensorLib doesn't route through it. Most visible in the ball minigame, where
  taps come fast and two or three stalls ran together — reported as "freezes for
  2–3 seconds on ball tap". An address-only Wire transaction before the read
  fixes it. Measured on hardware over equivalent play (~470 touch reads): 5
  stalls in 60 s before, 0 after. Reported by @gingsiro.

## [1.10] - 2026-09-07

### Fixed

- TPK2 sprites with zero-length frame durations spun `pmdFrameAt()` forever,
  hanging the render loop. These files arrive over USB, so they aren't trusted
  input: durations are clamped at load time and the loop is bounded regardless.
- `thumbs.bin` was mapped into PSRAM without bounding its size or checking that
  the offsets it contains point inside what was actually read. A truncated file
  (plausible — the transfer takes minutes) could read past the allocation.
- The serial `PUT` handler ignored `f.write()`'s return value, so a full SD card
  still reported `DONE` while leaving a truncated file behind. It also took the
  destination path straight from the serial line, so a crafted `PUT` could write
  anywhere on the card; writes are now confined to `/mons/`.
- Touches just outside the Pokédex grid and the on-screen keyboard were treated
  as cell 0. The guard divided first and then checked for a negative index, but
  integer division truncates toward zero, so it never saw one. On a round screen
  that strip is exactly where a finger lands near the edge.

All four from @ajtudela.

## [1.9] - 2026-09-07

### Fixed

- All ~13 game timers compared `millis()` against an absolute deadline, which
  gives the wrong answer once `millis()` wraps at ~49.7 days of uptime: a timer
  could stay active forever, or a ceremony cut off instantly.
- The sprite transfer restarted from scratch on every attempt. It now records
  each confirmed file, so a reload after a dropped connection doesn't redo the
  full ~40 MB / ~10 min.
- Minigame physics advanced per frame rather than per unit of time, so the ball
  fell measurably slower with a large sprite on screen (Charizard) than a small
  one (Diglett) — high scores weren't comparable between species.

### Security

- `esp-web-tools` was loaded from a floating `@10` range with no integrity
  check. Pinned to 10.4.0 with a verified sha384 SRI hash.

All from @ajtudela.

## [1.8] - 2026-09-07

### Fixed

- **The level counter wrapped to 0 after ~10.6 days of play.** `level()`
  returned `uint8_t` and, at 60 minutes per level, the level is the hour count —
  so it rolled over at 256. Reachable in ordinary play, since "stay together"
  postpones the farewell indefinitely. Now `uint16_t`, capped at 999.
- Two related truncations found while fixing it: `calcStat()` took the level as
  `uint8_t`, so stats would have overflowed anyway; and `canEvolveNow()` compared
  against `(uint8_t)(evolveLevel + careMistakes)`, which wrapped with many care
  mistakes and let evolution happen early. The stat card already computed that
  threshold as `int`, so the screen and the actual check could disagree.

Diagnosed by @ajtudela.

## [1.7] - 2026-09-07

### Fixed

- **The UI had no accents, and the assumption behind that was wrong.** The code
  stated in two places that the font had none. In fact `glcdfont.h` is a full
  256-glyph CP437 table and `write()` doesn't filter bytes ≥ 0x80. Spanish now
  has its tildes and ñ, German its umlauts, French its accents. Characters are
  written as single bytes in octal, never UTF-8, because the UI centres with
  `strlen(t) * 6`. Only strings whose length was unchanged were touched.
  Uppercase accented vowels other than É aren't in CP437, so `EVOLUCION` and
  `PROGRES` stay unaccented, as do Portuguese ã/õ.
- German grammar, from the same contributor: "Wähle deinen Starter" (accusative),
  "Leb wohl" as two words, "Entwicklung" rather than "Entwickelt", and more.

Discovered by @danielberndt.

## [1.6] - 2026-09-07

### Fixed

- **Short sound effects were inaudible.** The amplifier was switched on 8 ms
  before each effect, far less than the NS4150B needs to settle, so a 35 ms tap
  finished before the speaker woke up. The boot jingle survived because it's
  ~440 ms — which is why sound seemed to work at startup and nowhere else. The
  amplifier now stays powered while sound is on and the pet is awake, matching
  Waveshare's reference. Notes and amplitude are unchanged: this doesn't alter
  the sound design, it just makes it audible.

Diagnosed by @djyf1.

## [1.5] - 2026-08-19

### Added

- Localized Pokémon names in French and German (Bulbizarre, Bisasam…). Only
  those two differ in gen 1; Spanish, Italian and Portuguese officially use the
  English names. Names come from PokéAPI via `tools/gen_names.py`.

## [1.4] - 2026-08-07

### Fixed

- **Bond was mathematically stuck.** It could gain at most 12 points a day, but
  a single care mistake cost 3 and could repeat every 30 minutes — up to 144 a
  day. With poops draining hygiene, mistakes chained and bond never recovered.
  Two players independently reported it pinned at exactly 10, which is the
  first-day ceiling of 13 minus one mistake. Daily cap 8 → 20, penalty 3 → 1,
  cooldown 30 → 60 min.

## [1.3] - 2026-08-07

### Fixed

- **The egg hatched by itself during starter selection.** Game time kept running
  while the starter screen was open, so taking more than 3 minutes to choose
  meant the egg hatched into the species already rolled — no egg animation, and
  the player's choice ignored. Three community reports matched (Pikachu twice,
  Eevee once). Time now freezes until a starter is chosen.

## [1.2] - 2026-06

### Added

- Firmware version shown at the bottom of the clock/settings screen.
