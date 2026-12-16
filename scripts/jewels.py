"""Faceted stones with individual cuts and four-tone ramps."""
from PIL import Image, ImageDraw

# Coordinates follow each stone clockwise from the upper left.
stones = [
    ("RUBY", "850e46 ce1747 ff4665 ffa3a9", [(4,0),(12,0),(16,5),(14,10),(8,14),(2,10),(0,5)]),
    ("TOPAZ", "944318 e0810f ffbd16 fff58c", [(8,0),(15,4),(15,10),(8,14),(1,10),(1,4)]),
    ("EMERALD", "075753 038f63 19df86 a9ffbb", [(4,0),(12,0),(15,3),(15,11),(12,14),(4,14),(1,11),(1,3)]),
    ("SAPPHIRE", "182389 234cd7 3d91ff 9bdeff", [(5,0),(11,0),(15,3),(16,7),(13,12),(8,14),(3,12),(0,7),(1,3)]),
    ("AMETHYST", "501384 8931cf bc60ff f4bdff", [(8,0),(14,4),(14,11),(8,14),(2,11),(2,4)]),
    ("AQUAMARINE", "005080 0397ae 13dcdf 9affff", [(3,1),(13,1),(16,4),(16,10),(13,13),(3,13),(0,10),(0,4)]),
    ("GARNET", "610b34 a81129 e23231 ff9075", [(8,0),(16,6),(12,13),(4,13),(0,6)]),
    ("PERIDOT", "3a6514 739e0c b6e924 f6ffa1", [(8,0),(16,7),(8,14),(0,7)]),
    ("TOURMALINE", "8c1468 d32989 ff68b9 ffc8f0", [(6,0),(10,0),(15,5),(15,10),(12,13),(8,14),(4,13),(1,10),(1,5)]),
    ("DIAMOND", "435694 779dd3 c7eaff ffffff", [(4,0),(12,0),(16,5),(8,14),(0,5)]),
]

def stone(index):
    points = stones[index][2]
    base = 34 + index * 4
    image = Image.new('L', (17,15))
    draw = ImageDraw.Draw(image)
    face = [(4+x//2, 3+y//2) for x,y in points]
    for i,(x,y) in enumerate(points):
        shade = 3 if y<=3 else 0 if x>=10 else 1
        draw.polygon([points[i-1],(x,y),face[i],face[i-1]], base+shade)
        draw.line(((x,y),face[i]),base+(1 if y<7 else 2))
    draw.polygon(face,base+2)
    draw.line(points+[points[0]],24)
    draw.line((5,5,7,3),23)
    draw.point((5,3),23)
    return image
