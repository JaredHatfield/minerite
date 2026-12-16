#!/usr/bin/env python3
"""
Verify every puzzle in src/levels.txt:
  1. All regions are present and 4-connected.
  2. Exhaustive backtracking finds EXACTLY ONE valid solution under Panel Logic rules:
     - 1 item per row
     - 1 item per column
     - 1 item per colored region
     - No two items touching orthogonally or diagonally
"""

from collections import deque
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

def is_connected(grid, n=6):
    for reg in range(n):
        cells = [(r, c) for r in range(n) for c in range(n) if grid[r][c] == reg]
        if not cells:
            return False, f"Region {reg} is empty"
        q = deque([cells[0]])
        seen = {cells[0]}
        while q:
            r, c = q.popleft()
            for dr, dc in [(-1, 0), (1, 0), (0, -1), (0, 1)]:
                nr, nc = r + dr, c + dc
                if (nr, nc) in cells and (nr, nc) not in seen:
                    seen.add((nr, nc))
                    q.append((nr, nc))
        if len(seen) != len(cells):
            return False, f"Region {reg} is disconnected"
    return True, "OK"

def solve_all(grid, n=6):
    solutions = []
    cols = [False] * n
    regs = [False] * n
    placed = []

    def backtrack(r):
        if r == n:
            solutions.append(list(placed))
            return
        for c in range(n):
            reg = grid[r][c]
            if cols[c] or regs[reg]:
                continue
            if r > 0 and abs(placed[r - 1] - c) <= 1:
                continue
            cols[c] = True
            regs[reg] = True
            placed.append(c)
            backtrack(r + 1)
            placed.pop()
            cols[c] = False
            regs[reg] = False

    backtrack(0)
    return solutions

def levels():
    boards = (ROOT/'src/levels.txt').read_text().splitlines()
    assert len(set(boards)) == len(boards) == 100
    for index, line in enumerate(boards):
        n = 6 if index < 30 else 7 if index < 65 else 8 if index < 85 else 9
        assert len(line) == n*n and all(0 <= int(v) < n for v in line)
        cells = list(map(int,line))
        grid = [cells[i:i+n] for i in range(0,len(line),n)]
        assert is_connected(grid,n)[0], index
        answer, = solve_all(grid,n)
        yield n,cells,answer


def verify_campaign():
    from hashlib import sha256
    from difficulty import score

    boards = []
    previous = (0, 0)
    for index, (n, cells, _) in enumerate(levels(), 1):
        current = (n, score(n, cells))
        assert previous <= current, f"Difficulty drops at level {index}"
        previous = current
        boards.append(''.join(map(str, cells)) + '\n')

    # Reconstruct the original campaign from the same table used in SRAM migration.
    header = (ROOT / 'src/legacy_levels.h').read_text()
    table = header.split('{')[1].split('}')[0]
    legacy = [int(v) for v in table.split(',') if v.strip()]
    assert sorted(legacy) == list(range(100))
    old = ''.join(boards[i] for i in legacy)
    assert sha256(old.encode()).hexdigest() == (
        '0aadd2606b9ad6665675d56cd2bd168428ccc4d075201c33dcac8287da6d60f4'
    ), "Legacy save mapping no longer matches the v1/v2 campaign"
    assert sha256(''.join(boards).encode()).hexdigest() == (
        'ee464b801db7e10d396a859616b8eb2adcd60a347e6eef094f1ff311b894a9ee'
    ), "Changing the v3 campaign requires a save migration"


if __name__ == '__main__':
    verify_campaign()
    print('100 connected boards with unique solutions, difficulty order and save mapping verified')
