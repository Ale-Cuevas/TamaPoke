# TamaPoke — Agent Rules

Follow the project instructions in `CLAUDE.md` and keep `docs/GAME_LOGIC.md` updated in the same commit as any game-logic change.

## Git workflow: feature branches

- **Every new feature starts on its own branch** off `main` (e.g. `feat/<short-name>` or `fix/<short-name>`). Never develop new features directly on `main`.
- Implement and test the feature on the branch first (host tests via `test/run_tests.sh`, previews/renders as needed, and board testing if required).
- **Once tested and confirmed**, update `CHANGELOG.md` (bumping `FW_VERSION` in `TamaPoke.ino` for firmware changes so every merge into `main` is recorded in the changelog), merge the branch into `main`, push `main`, and flash the merged `main` firmware (plus any updated SD assets) to the board.
