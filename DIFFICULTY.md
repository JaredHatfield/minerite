# Campaign difficulty

Run `.venv/bin/python scripts/difficulty.py` to inspect the estimated work for each board. The solver considers every row, column and colored region. It places a gem when only one cell remains in a unit. If there are no forced placements, it crosses off cells that conflict with every possible placement in a unit. When neither rule helps, it tries each cell in the smallest remaining unit, including paths that lead to contradictions.

Each pass costs one scan per remaining candidate cell. A cell belongs to three units and counts once. The score averages the total across four rotations and their reflections to reduce the effect of which row or column the solver checks first. A high score means more candidates to track over more steps. Player times can vary with the patterns they spot.

Boards progress from low to high scores within each size. Ties keep the original order. Each increase in size introduces a larger board with simpler deductions than the hardest board of the previous size. All 100 original puzzles remain in the campaign.

`make verify` checks the ordering, connectivity and unique solutions. It also checks the exact board order for version 3 saves and reconstructs the previous campaign using `src/legacy_levels.h` to verify that every old record maps to the same puzzle.
