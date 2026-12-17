from font import FONT_GLYPHS
from PIL import Image, ImageDraw
from jewels import stones, stone
import random

colors = '161630 262749 383861 fff8dc ffd253 ff5976 66eed3 9fa5d6 95cbff ff9998 f7d77c 82dfb0 c1a3ff ffaddd 68a5dc d47780 d9ae58 55b98e 9479ce dc80b5 09788b 18c8c3 98fff1 ffffff ffaf72 80e1e7 cc7957 46a1b9 ff8692 ffed95 57487d 404471 dce4f1 9da6c3'.split()
def emit(name,data,kind='unsigned char'):
    print('static const',kind,name+'[] __attribute__((aligned(4))) = {')
    for i in range(0,len(data),32):
        print(*data[i:i+32],sep=',',end=',\n')
    print('};')

def rgb(c):
    r,g,b=bytes.fromhex(c)
    return (r>>3)|((g>>3)<<5)|((b>>3)<<10)

print('#include "game.h"')
for _, ramp, _ in stones:
    colors.extend(ramp.split())
print('static const char *const names[] = {' + ','.join('"'+s[0]+'"' for s in stones) + '};')
emit('palette' ,list(map(rgb,colors)),'unsigned short')
font=[]
for i in range(32,91):
    rows=FONT_GLYPHS.get(chr(i),FONT_GLYPHS[' '])
    font.extend(int(s.replace('+','0').replace('.','0').replace('#','1'),2) for s in rows[:7])
emit('font',font)
gems=[stone(i) for i in range(10)]
emit("gem", b"".join(g.tobytes() for g in gems))
emit("small", b"".join(g.resize((13,11),Image.Resampling.NEAREST).tobytes() for g in gems))
sky=Image.new('L',(240,160),1)
d=ImageDraw.Draw(sky)
random.seed(12)
for i in range(95):
    x,y=random.randrange(240),random.randrange(160)
    d.point((x,y),2 if i%3 else 7)
    if i%9==0:
        d.line((x-1,y,x+1,y),6)
        d.line((x,y-2,x,y+2),3)
for layer,color in enumerate([2,0]):
    for x in range(-20,260,22):
        y=random.randrange(111,146)+layer*16
        d.polygon([(x-25,160),(x-8,y+7),(x,y),(x+9,y+8),(x+26,160)],color)
        d.polygon([(x,y),(x+9,y+8),(x+26,160),(x,160)],1)
emit("night",sky.tobytes())
logo = {
    'm': [0,0,54,73,73,73,73],
    'i': [2,0,2,2,2,2,2],
    'n': [0,0,30,17,17,17,17],
    'e': [0,0,14,17,31,16,15],
    'r': [0,0,23,24,16,16,16],
    't': [8,8,30,8,8,9,6],
}
x = 34
for ch in 'minerite':
    width = max(logo[ch]).bit_length()
    for j,row in enumerate(logo[ch]):
        for k in range(width):
            if row & (1 << (width - k - 1)):
                a,b = x + k*4, 44 + j*4
                d.rectangle((a,b+4,a+3,b+7),0)
                d.rectangle((a,b,a+3,b+3),[23,23,3,3,22,6,21][j])
    x += (width+1)*4
emit("sky",sky.tobytes())

from verify_puzzles import levels
with open('build/boards.bin','wb') as output:
    print('static const Puzzle puzzles[] = {')
    for n,cells,answer in levels():
        print('{',n,',',144//n,',{',*[],end='')
        print(*cells,sep=',',end='},{')
        print(*answer,sep=',',end='}},\n')
        bg=Image.new('L',(240,160),1)
        d=ImageDraw.Draw(bg)
        d.rounded_rectangle((3,3,155,156),5,2)
        d.rounded_rectangle((5,5,153,153),3,0)
        d.rounded_rectangle((159,5,235,154),6,0)
        d.rounded_rectangle((159,5,235,24),5,4)
        s=144//n
        for i,c in enumerate(cells):
            x,y=8+i%n*s,8+i//n*s
            w=s-(1 if i%n<n-1 and cells[i+1]==c else 2)
            h=s-(1 if i//n<n-1 and cells[i+n]==c else 2)
            light,dark=(8+c,14+c) if c<6 else (18+c,20+c)
            if c==8: light,dark=32,33
            d.rectangle((x,y,x+w-1,y+h-1),light)
            d.line((x,y+h-1,x+w-1,y+h-1),dark)
            d.line((x+w-1,y,x+w-1,y+h-1),dark)
            d.line((x+1,y+1,x+3,y+1),3)
            if w==s-1:
                d.line((x+w,y,x+w,y+h-1),dark)
            if h==s-1:
                d.line((x,y+h,x+w-1,y+h),dark)
        output.write(bg.tobytes())
    print('};')
