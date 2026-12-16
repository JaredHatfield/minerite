"""Estimate deduction effort from candidates alone, without looking at the answer."""

def effort(n, cells):
    units = [set() for _ in range(3*n)]
    for i, region in enumerate(cells):
        units[i//n].add(i)
        units[n+i%n].add(i)
        units[2*n+region].add(i)
    conflicts = []
    for i, region in enumerate(cells):
        adjacent = {j for j in range(n*n)
                    if abs(i//n-j//n) == 1 and abs(i%n-j%n) == 1}
        conflicts.append(units[i//n] | units[n+i%n] | units[2*n+region] | adjacent)

    def search(remaining):
        if not remaining or not all(remaining):
            return 0
        smallest = min(remaining, key=len)
        work = sum(map(len, remaining))
        if len(smallest) > 1:
            # If every possible location in a unit rules out a cell, cross it off.
            marks = set()
            for unit in remaining:
                marks.update(set.intersection(*(conflicts[i] for i in unit)) - unit)
            if marks.intersection(set.union(*remaining)):
                return work + search([unit - marks for unit in remaining])
        # Forced placement, or try all alternatives to prove uniqueness.
        for i in smallest:
            work += search([unit - conflicts[i] for unit in remaining if i not in unit])
        return work

    return search(units) // 3


def score(n, cells):
    # Average over eight orientations to reduce bias from row-first tie breaking.
    total = 0
    rows = [cells[i:i+n] for i in range(0, n*n, n)]
    for _ in range(4):
        total += effort(n, [v for row in rows for v in row])
        total += effort(n, [v for row in rows for v in reversed(row)])
        rows = list(zip(*reversed(rows)))
    return total / 8


if __name__ == '__main__':
    from verify_puzzles import levels

    print('Level  Size  Candidate scans')
    for index, (n, cells, _) in enumerate(levels(), 1):
        print(f'{index:5}  {n}x{n}   {score(n, cells):7.3f}')
