"""Generate connected regions around legal placements, then prove uniqueness."""
import random
from math import isqrt
from difficulty import score
import itertools
from pathlib import Path
from verify_puzzles import solve_all, is_connected

def generate(n,count):
    paths=[p for p in itertools.permutations(range(n)) if all(abs(a-b)>1 for a,b in zip(p,p[1:]))]
    neighbors=[[j for j in range(n*n) if abs(i%n-j%n)+abs(i//n-j//n)==1] for i in range(n*n)]
    boards=[]
    while len(boards)<count:
        path=random.choice(paths)
        small=random.sample(range(n),5 if n==9 else 3)
        cells=[-1]*(n*n)
        edges=[]
        for r,c in enumerate(path):
            i=r*n+c
            cells[i]=r
            edges.extend((i,j) for j in neighbors[i])
        while edges:
            k=random.randrange(len(edges))
            i,j=edges[k]
            edges[k]=edges[-1]
            edges.pop()
            if cells[j]<0 and not (n>=8 and cells[i] in small and cells.count(cells[i])>=1+int(cells[i]!=small[0])):
                cells[j]=cells[i]
                edges.extend((j,b) for b in neighbors[j] if cells[b]<0)
        if -1 in cells: continue
        if sum(cells.count(k)==1 for k in range(n))>1: continue
        grid=[cells[j:j+n] for j in range(0,n*n,n)]
        if len(solve_all(grid,n))==1 and cells not in boards:
            boards.append(cells)
    boards.sort(key=lambda b:min(b.count(k) for k in range(n)))
    return boards

if __name__=='__main__':
    random.seed(173)
    boards=[[int(i) for i in '331120331120331122351442354452555555']]
    for n,count in [(6,29),(7,35),(8,20),(9,15)]:
        boards+=generate(n,count)
        print(n,len(boards),flush=True)
    boards.sort(key=lambda b: (len(b), score(isqrt(len(b)), b)))
    Path('src/levels.txt').write_text(''.join(''.join(map(str,b))+'\n' for b in boards))
