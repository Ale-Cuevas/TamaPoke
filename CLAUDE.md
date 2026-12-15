# TamaPoke

## Git workflow: feature branches

- **Every new feature starts on its own branch** off `main` (e.g. `feat/<short-name>` or `fix/<short-name>`). Never develop new features directly on `main`.
- Implement and test the feature on the branch first (host tests via `test/run_tests.sh`, previews/renders as needed, and board testing if required).
- **Once tested and confirmed**, update `CHANGELOG.md` (bumping `FW_VERSION` in `TamaPoke.ino` for firmware changes so every merge into `main` is recorded in the changelog), merge the branch into `main`, push `main`, and flash the merged `main` firmware (plus any updated SD assets) to the board.

## Game logic guide: `docs/GAME_LOGIC.md`

- Read `docs/GAME_LOGIC.md` first for how the game works and where each part lives (files, functions, `file:line`
  pointers, serial commands, tests). Open the source only for the parts the task touches; don't re-read the whole
  repo to rebuild the picture.
- **Any commit that changes game logic updates `docs/GAME_LOGIC.md` in the same commit**: the affected section,
  any pointers that moved, and the version line at the top (`tools/release.py bump` moves it). If line numbers drift, prefer fixing them to
  leaving them stale.

## Backlog: `docs/BACKLOG.md`

- Read `docs/BACKLOG.md` when choosing what to work on next. New ideas go in Later as one line. When a change
  ships, delete its line (the CHANGELOG records it). Items marked `Needs decision` wait for the user.

## Balance numbers: `tuning.h`

- Every balance number (drain rates, timers, odds, rewards, prices) lives in `tuning.h`. New ones go there too, not
  as a literal in the code or a `#define` in a module.
- Keep values that size saved data (NVS blobs, item ids, the Box record) out of it: changing those needs a save
  migration.
- A test that checks a mechanism reads the value from `tuning.h`. A test that pins a design promise on purpose says
  so in a comment.

## Languages: English and Spanish only

The firmware has 8 languages (ES, EN, FR, DE, IT, PT, JA, KO), but only **English and Spanish** matter for now.

- Renders, layout checks and board test lists (`docs/PENDING_TESTS.md`, `docs/DEVICE_TESTS.md`) cover EN and ES only.
  Don't ask for checks in any other language on the board. French will never be of interest.
- New strings still need an entry in every language row of `i18n.cpp` (the table and
  `tools/test_i18n_formats.py` require it), but a plain translation is enough; don't spend time polishing them.
- Bugs that only affect other languages (for example Korean text not being centred) aren't worth raising or
  fixing unless asked.

## Subagents (`.claude/agents`)

**The main agent does the work itself by default**: read `docs/GAME_LOGIC.md` §0 and only the source the task
touches, edit, iterate with `cd test && make FILTER=name`, and run `tools/ci_local.sh` before merging. Every
subagent starts cold and re-reads the same files, so use one only where it clearly pays off:

| When | Agent | Why |
|---|---|---|
| Two or more independent features at once | `implementer`, each in its own worktree | Real parallel work |
| Board sessions with long serial logs | `tester` | Keeps the logs out of the main context |
| Broad searches where only the answer matters and the main agent won't edit those files | `reader` (Haiku) or Explore | Cheap |
| Changes to saved data: NVS structs, blob sizes, item ids, migrations, Box writes, offline catch-up | `reviewer` | Bugs that lose the real pet and that host tests may miss |

- Never send a `reader` to files you are about to edit: you will read them anyway.
- When a subagent reports, check `git diff` and the test / `ci_local` output; don't re-read the sources it read.
- **No reviewer by default.** The host tests plus `tools/ci_local.sh` are the gate. The reviewer runs for the
  saved-data cases above, or when the user asks.
- Verification by risk: balance numbers, strings and UI tweaks → filtered tests, a render if a screen changed,
  `ci_local`. A new mechanic → also a host test that reads its values from `tuning.h`. Saved data → also the
  reviewer and a backup/restore check on the board.
- A subagent gets a self-contained prompt: goal, files, and the rules from this file that apply.
