# Panel Logic for Game Boy Advance

A gem placement puzzle with 100 boards for Game Boy Advance.

[Play in your browser](https://jaredhatfield.github.io/panellogic/) with EmulatorJS and mGBA. Click Start Game, then press Z to choose a save slot. Use the arrow keys to move, Z for A, X for B, V for Select and Q/E for L/R.

[Download the latest ROM](https://github.com/JaredHatfield/panellogic/releases/latest/download/panellogic.gba) and open it in mGBA or copy it to a GBA flash cartridge with SRAM support. The title screen shows the build version. [All releases and checksums](https://github.com/JaredHatfield/panellogic/releases) are available on GitHub.

![Title](screenshots/native/01_title.png) ![First board](screenshots/native/03_gameplay_midgame.png) ![Expert board](screenshots/native/06_expert.png)

Place one gem in each row, column and colored region. Gems cannot touch diagonally. A correct placement locks just that gem. Tap B to toggle an X or hold B and move to mark a path. Retracing a path keeps the marks in place. Each miss costs one of three hearts. Earn gold by solving without a miss or hint. The game saves your best medal and fastest time independently for every board, including assisted clears. Time pauses in help and the tutorial.

## Player profiles

![Save slots](screenshots/native/15_profiles.png) ![Name and color](screenshots/native/13_editor.png) ![Finding a gem](screenshots/native/14_discovery.png)

Choose one of three save slots with the D-pad and A. Each shows your name, favorite color, highest unlocked gemstone and total clears. Press Select to edit an existing profile. Use the D-pad and A to enter up to eight characters, B to erase, L/R to change color and Start to save. Select cancels. Press B on the title screen to change players.

Older saves move into slot one automatically. The puzzles have been reordered by [estimated difficulty](DIFFICULTY.md) within each board size. Medals and times follow their original puzzles, so previously cleared boards may appear in different groups. You keep access to unlocked groups. Back up an older save before upgrading if you plan to play the previous ROM again.

## Gem collection

![Level picker](screenshots/native/09_levels.png) ![Group unlocked](screenshots/native/11_unlock.png) ![Saved times](screenshots/native/12_saved.png)

Start with Ruby. Play its ten levels in any order. Clear all ten to unlock Topaz, then work through Emerald, Sapphire, Amethyst, Aquamarine, Garnet, Peridot, Tourmaline and Diamond. Each stone has its own cut and palette. You can preview locked groups and replay any unlocked level to improve your time.

## Controls

The first time each player presses Start on the title screen, a four-page tutorial demonstrates the rules on a sample board. Use A to advance, B to go back or Start to skip.

| Input | Action |
| --- | --- |
| A / Start on title | Open level select |
| Select on title | Replay the tutorial |
| L / R on level select | Change gem groups without moving the selection |
| D-pad on level select | Move within a row or switch rows to see a board’s record |
| A / B on level select | Play / return to title |
| D-pad in play | Move one cell or hold to repeat |
| A | Place a gem |
| B | Tap to toggle an X or hold and move to mark multiple cells |
| Select, Start, L or R in play | Open or close help and pause play |
| Up / Down in help | Choose Resume, Use Hint, Restart, Levels or Tutorial |
| A / B in help | Confirm / return to play |
| A / B after a result | Next unfinished board or retry / return to level select |

One hint per attempt places a gem for you.

Levels 1–30 use 6×6 boards, 31–65 use 7×7, 66–85 use 8×8 and 86–100 use 9×9. Every board has connected regions and exactly one solution.

## Build and test

With Python 3, Make and Just installed, run `just sdk-install` followed by `just build`. On macOS, `just run` opens mGBA. The build uses Zig's ARM compiler and Pillow for the pixel art.

Run `make verify` to solve all boards. Run `MGBA_CORE=/path/to/mgba_libretro.so make test` to play the campaign in the emulator and refresh the screenshots. On macOS the default core path is `.tools/mgba_libretro.dylib`.

GitHub Actions builds and verifies the campaign on pushes to main and pull requests. Branch builds display the branch name. For a local versioned build use `PANEL_VERSION=v0.1.0 make`.

## Publish a release

Create a release on GitHub, select the target commit and a new tag such as `v0.1.0`, then publish. The [GBA workflow](https://github.com/JaredHatfield/panellogic/actions/workflows/gba.yml) builds the tagged source, checks that the exact tag is embedded and uploads `panellogic.gba` and `SHA256SUMS` to that release. A draft or tag push alone does not publish assets. If an upload fails, rerun the release workflow run.

Download both files into the same directory and run `shasum -a 256 -c SHA256SUMS` to verify the ROM.
