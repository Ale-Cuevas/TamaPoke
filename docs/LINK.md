# Multiplayer Link: 4v4 Battles & Playdates

> **Design spec (2026-12-17).** Built in three incremental branches off `main`:
> 1. `feat/link-core` — 4th yard dock button, Trainer Name, ESP-NOW transport + pure protocol (`link_proto.h`), single-board `LINKBOT`, discovery/invite/connected/rematch lobby UI.
> 2. `feat/link-playdate` — 1v1 Playdate (pet picker, 50 s synced scene + live emotes, free Tamagotchi-style gifts, Friendship Egg `EGO_FRIEND`, daily caps).
> 3. `feat/link-battle` — 4v4 PvP Battle (parallel team picker + Ready, Open vs Fair Lv 50 toggle, `PvpRun` + 6 s KO counter-pick, daily caps, Rematch).

---

## 1. Entry Point, Navigation & Identity

- **Home yard dock (`yard_ui.h`):** 4 arc buttons along the bottom circle: **Games | Bag | Shop | Link** (`Y_DOCK_N = 4`).
- **Gyms shortcut:** `Play → Battle` opens Gyms (`openStages()`) directly. The old 2-card `PANEL_BATTLE` submenu (Gym + greyed Multiplayer) is retired.
- **Trainer Identity:**
  - **Trainer Name:** Stored in `Pet::trainerName[12]` (max 11 chars + NUL, same sanitized character set as pet nicknames `A-Z`, `.`, `-`, space-free or uppercase keyboard chars), persisted under NVS key `"tname"`. Set during new-save onboarding (Step 2) or edited anytime from Link / Settings / serial `TNAME <name>`.
  - **Trainer Avatar:** Stored in `Pet::trainerAvatar` (`0 = Boy`, `1 = Girl`), persisted under NVS key `"tava"` (defaults to `0` on legacy saves). Chosen during new-save onboarding (Step 1), editable anytime from Link (`LUI_MODE`) or Settings (`renderClock`) or via serial `TAVATAR <0|1>`, and broadcast in `HELLO` / `INVITE` via `LINK_F_GIRL` (`1 << 3`, compatible with `LINK_PROTO_VER = 1`).
- **Mode-First Flow:** Tapping **Link** opens the mode chooser (**Battle** | **Playdate**) with your Trainer Name pill above. Picking a mode opens the nearby radar for that mode.
- **Battery & Power Guards:**
  - Opening Link below `LINK_MIN_BATTERY` (10 %) is refused with a toast.
  - The Wi-Fi / ESP-NOW radio runs **only** while the Link radar, invite dialog, or an active session is open; it stops (`esp_now_deinit()` + `WiFi.mode(WIFI_OFF)`) immediately on exit.
  - While the radio is on: no screen dimming, no light sleep, active frame pacing (`PowerCtx.linkOpen`), and `flushSave()` is deferred until the radio turns off (avoiding ~1 s flash-write stalls mid-link).
  - Auto-closes the radar after `LINK_IDLE_MS` (120 s) with no connection.

---

## 2. Transport & Protocol (`link_proto.h`, `link.h` / `link.cpp`)

- **Transport:** ESP-NOW on fixed `LINK_CHANNEL` (1), `WIFI_STA`, `WiFi.persistent(false)`, `WiFi.setSleep(false)`, peers registered on `WIFI_IF_STA`, frames strictly ≤ 250 bytes (ESP-NOW v1 safe). No router, AP, or phone required.
- **Layering:**
  - `link_proto.h`: pure, header-only, host-tested (`test/test_link.cpp`). Packet packing/unpacking, strict untrusted-input sanitization, reliable ACK/retransmit queue, nearby peer table, Host election, shared seed, session state machine, and the in-memory `LinkBot` simulated peer.
  - `link.h` / `link.cpp`: ESP-NOW hardware glue (`<WiFi.h>` / `<esp_now.h>` stay strictly inside `link.cpp`; stubbed in `tools/render/stubs.cpp`). Recv callback on Wi-Fi task copies frames into a FreeRTOS queue drained on `loop()`.
- **Host Election & Seed:**
  - **Host** = board with the lexicographically lower 6-byte MAC address (`linkIsHost`).
  - **Shared seed** = deterministic hash of `(hostNonce, guestNonce)` exchanged in `INVITE` / `ACCEPT`.
- **Reliability:**
  - 11-byte header: magic `'T','P'`, `protoVer` (`LINK_PROTO_VER = 1`), `type`, `sessionId` (u16), `seq` (u16), `ack` (u16), `payloadLen` (u8).
  - Acked frames resend every `LINK_RESEND_MS` (300 ms), up to `LINK_RESEND_TRIES` (10). Duplicates filtered by `seq`.
  - Keep-alive `PING` every `LINK_PING_MS` (1000 ms) while in a session.
  - `LINK_SILENCE_MS` (5000 ms) without any peer frame ends the session with *"Connection lost"* and no rewards.
- **Discovery & Invite:**
  - Broadcast `HELLO` every `LINK_HELLO_MS` (500 ms) while searching: mode (`LMODE_BATTLE` / `LMODE_PLAYDATE`), flags (`LINK_F_BUSY`, `LINK_F_FAIR`, `LINK_F_ALL_ART`), `trainerName`, `leadDex`, `leadShiny`, `leadLv`.
  - Up to `LINK_PEERS_MAX` (4) nearby boards shown; entries expire after `LINK_PEER_TTL_MS` (3500 ms) of silence.
  - Boards with a mismatched `protoVer` show dimmed (*"Update firmware"*); boards in the other mode show dimmed with their mode name.
  - Tapping a matching peer sends `INVITE` (10 s timeout, `LINK_INVITE_MS`); the peer gets an Accept / Decline dialog.
- **Rematch / Done:**
  - At the end of a session, both boards can tap **Rematch** (sends `LMSG_REMATCH` with `want = 1`). When both agree, the session stays connected and jumps straight back to team/pet selection with fresh nonces. Tapping **Done** (or Back) sends `BYE` and turns off the radio.

---

## 3. Cross-Board Compatibility (Board-Agnostic, Never Gen-Tied)

Never check generation numbers (`dex <= 151`). Always use `speciesOnBoard(dex)` / `dexBoardBase(dex)` ([artset.h](file:///home/ale/projects/TamaPoke/artset.h)) so any custom Gen 1–3 mix flashed to the 1.75C via `tools/flash_set.txt` works automatically:

- **Sprites:** All 386 species are allowed in Battles and Playdates. When loading a remote pet, try `PmdMon::load(dex, shiny)`; if the file is absent on that board's storage, render its 40×40 thumbnail from `thumbs.bin` scaled up with lunge/hop/flinch motion.
- **Friendship Eggs:** If `speciesOnBoard(dexBoardBase(friendDex))` is false (not in the receiving board's pool), fall back to a random on-board base species of the same `type1` (else `type2`, else any on-board non-legendary base).

---

## 4. Playdates (Branch 2: `feat/link-playdate`)

- **Selection:** Connect first → both boards pick **1 hatched pet** from Home or Box (not travelling) in parallel and tap **Ready**.
- **Scene (`PLAYDATE_MS` = 50 000 ms default, 45–60 s in `tuning.h`):**
  - Live synced yard scene on both screens (your pet left, friend's pet right).
  - Shared-seed choreographed timeline reusing `pals.h`-style actions and `pal_fx.h` emotes/type-particles:
    1. Walk in & greet (~5 s)
    2. 3–4 randomized activities (~32 s: hop, chase, ball pass, nuzzle, sparkle show)
    3. **Live interaction:** tapping sends live `LMSG_PD_EMOTE` hearts/notes/sparkles shown on both screens.
    4. **Gift exchange (~8 s):** both pets pull out and unwrap free Tamagotchi-style gifts (no Backpack items spent; rolled from a playdate gift table weighted toward the friend pet's favourite berry + treats/vitamins/drinks).
    5. Wave goodbye & walk back (~5 s) → Result screen (**Play Again** / **Done**).
- **Rewards & Daily Cap (`PLAYDATE_REWARD_CAP_DAY = 3`):**
  - Chosen pet: +20 JOY (if home), +4 bond, +15 growth min (written to Box record if a Box pet went).
  - 1 free gift item (wrapped gift in yard, or Backpack if full/home vacant).
  - **Friendship Egg roll:** linear with the **gifting (friend) pet's bond** from `FEGG_BASE_PCT` (10 %) at bond 0 to **`FEGG_MAX_PCT` (60 %)** at bond 100:
    `chance = FEGG_BASE_PCT + (friendBond * (FEGG_MAX_PCT - FEGG_BASE_PCT)) / 100`.
    Non-legendary / non-`R_ENCUENTRO` friend lines yield `dexBoardBase(friendDex)` if `speciesOnBoard(base)` holds; otherwise (off-board species or legendary) fall back to a random on-board non-legendary base species of the friend's `type1` (else `type2`, else any on-board base). Stored in `cegg4` as `EGO_FRIEND = 5` (no blob size change) if Backpack has room (`items[IT_EGG] < EGG_MAX`).
  - After 3 rewarded playdates/day: friendly scene & live emotes only (no rewards/gift/egg).

---

## 5. Multiplayer Battles (Branch 3: `feat/link-battle`)

- **Selection:** Connect first → both boards pick **1–4 pets** from Home (awake or asleep) + Box (not travelling) in parallel and tap **Ready**.
- **Ruleset Toggle (set on Battle lobby/invite):**
  - **Open:** Real levels (capped at 100) + real training.
  - **Fair Lv 50:** All pets set to Lv 50, keeping species, genes, and real training (0–100).
- **Combat (`PvpRun` built on `battle.h`):**
  - Host runs the deterministic engine, schedules attacks every `ATTACK_MS` (1300 ms), sends `LMSG_BT_TURN`.
  - Both players tap locally for their 5-pip Special Meter (+30 % power, 2-attack cooldown); guest sends `LMSG_BT_SPECIAL`.
  - Carry-over HP and Sudden Death at attack 21 of a pairing.
  - **KO Counter-Pick:** On KO, if the knocked-out side has **2+ surviving pets**, they get a `PVP_PICK_MS` (6 s) overlay to choose who enters next (sends `LMSG_BT_PICK`; defaults to next surviving pet on timeout; opponent sees *"Opponent choosing..."*). With 1 pet left, it enters immediately.
- **Costs & Rewards (`PVP_REWARD_CAP_DAY = 3`):**
  - Free to enter (0 ENE / 0 FOOD).
  - Winner: team +30 growth min, +3 bond, home +15 JOY, +20 coins.
  - Loser: team +15 growth min, +1 bond, home +5 JOY, +5 coins.
  - After 3 rewarded battles/day: friendly matches, no rewards.
- **Post-Battle:** Result screen with **Rematch** / **Done**.

---

## 6. Persistence & Medals

- **No new Player Medals** (solo players keep 100 % medal completion; no `PM_VER` migration).
- **NVS keys:**
  - `"tname"` — Trainer Name (string, up to 11 chars).
  - `"tava"` — Trainer Avatar (`uint8_t`, `0 = Boy`, `1 = Girl`).
  - `"lnk"` — Daily reward cap blob (added in Branch 2/3: `ver`, `day`, `battlesToday`, `playdatesToday`, CRC-16).
  - `EGO_FRIEND = 5` in `cegg4` / `PetRecord` (added in Branch 2; reuses existing known-egg format with no size change).
