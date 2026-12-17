# Working on minerite

minerite is an original Game Boy Advance puzzle cartridge. The user plays on a handheld and tests prototypes in mGBA. Design for a 240×160 display, physical buttons, fast restarts and readable pixel art. Keep the theme entirely about gemstones. Avoid animal mascots and references to other games in code, art, documentation and releases.

## Gameplay and controls

- One gem per row, column and colored region. Gems cannot touch diagonally. Correct placements lock only that cell. Never automatically mark excluded cells or overwrite other player marks. Each attempt starts with three hearts. Platinum requires all three hearts and no X marks or question marks at any time.
- Ten groups of ten boards unlock in order. Players may choose any board within an unlocked group. Require all ten clears to advance. Locked groups can be previewed. Keep the tutorial replayable from the title and pause menu.
- Use the D-pad for spatial movement, A to confirm and B to go back. In play, A places and B marks. Start pauses or resumes. Select also opens help in play. R toggles a question mark and L clears all question marks. L/R page through groups in the picker. Keep instructions in help so the playfield stays clear. Repeat movement only, never confirmations.
- Keep saved records compatible. SRAM uses byte writes. Version 3 uses four 1024-byte slots. Each keeps the version 2 layout and stores an eight-byte name at 505, color at 513 and migrated unlock floor at 514. Slot one imports version 1 or 2 using the permutation in src/legacy_levels.h and scratch SRAM at 4096 (3072 for interrupted older imports). Version 2 stores the signature and version at offsets 0–2, level at 3, medals at 4–103, little-endian 32-bit best times in centiseconds at 104–503 and the tutorial flag at 504. A zero time means no record. Save the fastest time independently of the highest medal. Pause timing outside play. Migrate existing saves when changing layout and test a reboot.

## Source map

- `src/boot.s` contains the cartridge header, ARM entry point, board data and SRAM signature. `src/gba.ld` places code and data in ROM and working memory in EWRAM. The runtime is freestanding. Initialize state explicitly and keep writable data out of ROM.
- `src/game.h` and `src/game.c` define the game state, input transitions, placement rules, group progression, tutorial and save format. `src/main.c` owns the frame loop, key repeat, timer, sound, palette and rendering. It draws into a Mode 4 buffer, transfers to the hidden page via DMA3 and switches pages at VBlank. Drawing helpers assume coordinates are inside the screen.
- `scripts/art.py`, `scripts/font.py` and `scripts/jewels.py` generate the palette, glyphs, stone sprites, puzzle definitions and backgrounds. Edit the generators, never `build/art.h` or `build/boards.bin`. Palette indices are shared with the renderer. `scripts/pack.py` extracts the ROM segment, fixes the header checksum and pads the image.
- `src/levels.txt` is the canonical campaign. One row-major region string per line, with zero-based region IDs. Levels 1–30 are 6×6, 31–65 are 7×7, 66–85 are 8×8 and 86–100 are 9×9. `scripts/verify_puzzles.py` verifies connected regions and a single solution. `scripts/levels.py` replaces the campaign when run. Only regenerate for intentional level changes. Reordering levels changes the meaning of saved records.

## Build and tooling

- This repository uses **Just** (`justfile`) as its command runner for all build, asset, verification, testing and cleanup tasks; do not use Make.
- Run commands from the repository root. Install Python 3 and Just. `just sdk-install` creates a local virtual environment with Pillow and the pinned Zig compiler. Local setup and CI both read `requirements.txt`. Dependabot checks Python packages and GitHub Actions every Monday. Test toolchain updates with a clean build and the emulator suite before merging.
- `just assets` generates `build/art.h` and `build/boards.bin`. `just build` writes `rom/minerite.gba`. `just run` launches the desktop mGBA app on macOS; elsewhere, open the ROM in a GBA emulator. `just clean` removes generated build artifacts.

## Testing and verification

- `just verify` checks the full puzzle set. `just test` builds, verifies, drives all 100 levels through mGBA and refreshes native screenshots. The test needs the mGBA **libretro core**. Set `MGBA_CORE` to its full shared library path or use the default `.tools/mgba_libretro.dylib`. The desktop app alone does not provide this test interface.
- After gameplay or rendering changes run `just clean && just test`. Inspect changed captures at native size, especially the 9×9 board, help, picker and result text. Keep meaningful native PNGs in `screenshots/native/`. Report any untested behavior when a dependency is unavailable.

## Repository and Git hygiene

- Keep compiled ROMs, save files, toolchains, temporary builds and emulator state out of Git. Preserve local saves when testing. The headless harness uses its own SRAM. Use a separate ROM filename for experiments that need a fresh user save.
- Use normal incremental commits for ongoing work.

## Distribution and CI

- GitHub Actions builds the ROM and verifies puzzles for main and pull requests. It uploads the ROM and SHA-256 checksum as an artifact. Publishing a GitHub Release triggers a build at its tag and attaches both files to the same release. A tag push alone does not trigger this job. Only publish when requested.
- Verify the downloaded checksum and use `PANEL_VERSION=vX.Y.Z TEST_ROM=/path/to/minerite.gba .venv/bin/python scripts/test_and_capture.py` to test the actual release asset.
- `scripts/version.py` uses `PANEL_VERSION` or the local Git ref. The title label is uppercase and limited to 26 characters. The linker retains the complete original ref in the ROM.

## Web player

- Keep the EmulatorJS version in `web/index.html` up to date with the latest stable release, and pin `loader.js` with a Subresource Integrity (`integrity` + `crossorigin="anonymous"`) hash so the browser refuses to execute it if the CDN script changes unexpectedly.
