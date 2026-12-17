"""Drive mGBA via libretro, recording real video output."""
import ctypes as c
import os
from pathlib import Path
from PIL import Image
from verify_puzzles import levels

core = c.CDLL(os.getenv('MGBA_CORE', '.tools/mgba_libretro.dylib'))
callbacks = []
def bind(name, result, args, fn):
    callback = c.CFUNCTYPE(result, *args)(fn)
    callbacks.append(callback)
    getattr(core, 'retro_set_' + name)(callback)

ptr, uint, size = c.c_void_p, c.c_uint, c.c_size_t
def env(cmd, data):
    if cmd == 10:
        assert c.c_int.from_address(data).value == 2
        return True
    return False

def video(data, w, h, pitch):
    global screen
    if data:
        screen = Image.frombytes('RGB', (w,h), c.string_at(data, pitch*h), 'raw','BGR;16',pitch)

bind('environment',c.c_bool,[uint,ptr],env)
bind('video_refresh',None,[ptr,uint,uint,size],video)
bind('audio_sample',None,[c.c_short]*2,lambda *_: None)
bind('audio_sample_batch',size,[ptr,size],lambda _,n:n)
bind('input_poll',None,[],lambda: None)
bind('input_state',c.c_short,[uint]*4,lambda port,dev,index,key: int(key in held))
core.retro_init()
rom = Path(os.getenv('TEST_ROM', 'rom/minerite.gba')).read_bytes()
if os.getenv('PANEL_VERSION'):
    assert ('minerite ' + os.environ['PANEL_VERSION']).encode() + b'\0' in rom
assert (sum(rom[160:190])+25)%256 == 0
info = (ptr*4)(None,c.cast(c.c_char_p(rom),ptr),len(rom),None)
core.retro_load_game.restype = c.c_bool
assert core.retro_load_game(info)

def run(key=-1,n=6):
    global held
    held = key if isinstance(key, tuple) else (key,)
    for _ in range(n):
        core.retro_run()

def tap(key):
    run(key)
    run()

def capture(name):
    screen.save(f'screenshots/native/{name}.png')


def restart():
    for key in (2,5,8):
        tap(key)

core.retro_get_memory_data.restype = ptr

def saved(slot=0):
    return c.string_at(core.retro_get_memory_data(0) + slot * 1024, 515)

def reboot():
    core.retro_reset()
    run(n=60)

run(n=60)
tap(8)
# Enter JADE and choose green.
for key in (5,8,4,8,7,7,7,8,7,8,11,11,11):
    tap(key)
capture('13_editor')
tap(3)
assert saved()[505:509] == b'JADE' and saved()[513] == 3
run(n=30)
capture('01_title')
tap(3)
capture('08_tutorial')
# B on the first page backs out without consuming the first-run lesson.
lesson = screen.crop((16,35,108,126))
tap(0)
assert screen.crop((16,35,108,126)) != lesson
tap(3)
assert screen.crop((16,35,108,126)) == lesson
for _ in range(4):
    tap(8)
capture('09_levels')
# Left wraps inside the top row. Shoulder paging keeps the same column.
def selected(col,row):
    r,g,b = screen.getpixel((10+45*col,45+36*row))
    return r>220 and g>170 and b<130

tap(6)
assert selected(4,0)
tap(5)
assert selected(4,1)
tap(11)
assert selected(4,1)
tap(10)
tap(7)
tap(4)
assert selected(0,0)
# Holding a direction repeats after the initial delay.
run(7,20)
run()
assert selected(2,0)
tap(6)
tap(6)
tap(11)
capture('10_locked')
locked=screen.copy()
tap(8)
assert screen.crop((6,119,234,155))==locked.crop((6,119,234,155))
tap(10)
tap(8)
capture('02_gameplay_start')
initial = screen.crop((0,0,156,160))
for key in (2,3):
    tap(key)
    assert screen.crop((0,0,156,160)) != initial
    capture('07_help')
    tap(key)
    assert screen.crop((0,0,156,160)) == initial
# Reopen the lesson from the pause menu and return to the same board.
for key in (2,4,8):
    tap(key)
assert screen.getpixel((10,10))[0]<40
for key in (3,0):
    tap(key)
assert screen.crop((0,0,156,160)) == initial
first = next(levels())[2]
def move(delta):
    for _ in range(abs(delta)):
        tap(7 if delta > 0 else 6)

move(next(c for c in range(6) if c != first[0]))
tap(8)
capture('04_gameplay_conflict')
# A dug hole stays empty and cannot cost another heart.
tap(8)
assert screen.getpixel((162,32))[0] < 230
# Restart with a deterministic three misses.
restart()
col = 0
for miss in [i for i in range(6) if i != first[0]][:3]:
    move(miss-col)
    col = miss
    tap(8)
assert screen.getpixel((162,32))[0] > 230
capture('16_collapse')
tap(8)
assert screen.crop((0,0,156,160)) == initial

def tile(r,c):
    return screen.crop((13+c*24,13+r*24,25+c*24,25+r*24)).tobytes()

empty = [tile(0,c) for c in range(3)]
for key in (11,7,11,7,0):
    tap(key)
notes = [tile(0,c) for c in range(3)]
assert all(a != b for a,b in zip(empty,notes))
capture('17_notes')
tap(10)
assert [tile(0,c) for c in range(3)] == empty[:2]+notes[2:]
restart()
# Paint across the row, then retrace the same cells without lifting B.
blank = [tile(0,c) for c in range(6)]
run(0)
run((0,7),42)
run(0)
marked = [tile(0,c) for c in range(6)]
assert all(a != b for a,b in zip(blank,marked))
run((0,6),42)
run()
assert marked == [tile(0,c) for c in range(6)]
tap(0)
assert tile(0,0) == blank[0]
restart()
for column in range(6):
    if column != first[0] and column < 2:
        tap(0)
    if column == first[0]:
        break
    tap(7)

def other_cells():
    return [tile(r,c) for r in range(6) for c in range(6) if (r,c)!=(0,first[0])]

before = other_cells()
run(8,8)
capture('14_discovery')
effect = tile(0, first[0])
run(n=30)
assert effect != tile(0, first[0])
assert other_cells() == before
gem = tile(0, first[0])
run(0)
run((0,5))
run((0,4))
run()
assert tile(0,first[0]) == gem
tap(5)
move(first[1]-first[0])
tap(8)
run(n=30)
capture('03_gameplay_midgame')
restart()
for i,(n,cells,solution) in enumerate(levels()):
    col = 0
    for row,target in enumerate(solution):
        if row:
            tap(5)
        for _ in range(abs(target-col)):
            tap(7 if target>col else 6)
        col = target
        tap(8)
        if i==85 and row==4:
            capture('06_expert')
    run(n=30)
    if not i:
        capture('05_victory')
    r,g,b=screen.getpixel((162,32))
    if not (g>210 and b>170 and saved()[4+i] == 4):
        screen.save('build/error.png')
        raise AssertionError((i,r,g,b))
    tap(8)
    if i%10==9:
        run(n=20)
        if i==9:
            capture('11_unlock')
        tap(8)
        if i<99:
            tap(8)
data=saved()
assert data[:3]==b'PL\x03' and data[504]==1
assert all(data[4:104])
assert all(int.from_bytes(data[j:j+4],'little') for j in range(104,504,4))
reboot()
tap(5)
tap(8)
tap(3)
tap(3)
assert screen.crop((16,35,108,126)) == lesson
tap(3)
tap(0)
tap(0)
tap(5)
tap(8)
tap(3)
tap(0)
assert saved(1)[504] == 1 and saved(2)[504] == 0
assert not any(saved(1)[4:504]) and not any(saved(2)[4:504])
reboot()
capture('15_profiles')
# Cancel edits, then commit a change and check that all records survive.
for key in (2,0,11,2):
    tap(key)
assert saved() == data
for key in (2,0,8,11,3):
    tap(key)
assert saved()[505:509] == b'JADA' and saved()[513] == 4
assert saved()[:505] == data[:505]
data = saved()
tap(3)
run(n=10)
capture('12_saved')
assert saved()==data
# Replay level 100 slowly. Best time must survive the slower clear.
def replay(delay,hold):
    tap(8)
    run(n=delay)
    col=0
    def press(key):
        run(key,n=hold)
        run(n=hold)
    for row,target in enumerate(solution):
        if row:
            press(5)
        for _ in range(abs(target-col)):
            press(7 if target>col else 6)
        col=target
        press(8)
    run(n=30)
    assert screen.getpixel((162,32))[1]>210
    tap(0)

replay(180,6)
assert saved()[500:504]==data[500:504]
replay(15,4)
assert 0<int.from_bytes(saved()[500:504],'little')<int.from_bytes(data[500:504],'little')
# Slot four, title sequence, then a normal replay with an erased X.
reboot()
for key in (4,8,3,4,4,5,5,6,7,6,7):
    tap(key)
armed = screen.crop((0,119,240,156))
tap(8)  # Early A must not open the tutorial.
assert screen.crop((0,119,240,156)) == armed
tap(0)
pending = screen.crop((0,119,240,156))
assert pending != armed
tap(0)  # Duplicate B must not return to profiles.
assert screen.crop((0,119,240,156)) == pending
title_logo = screen.crop((20,44,220,76))
tap(8)
run(n=100)
assert screen.crop((20,44,220,76)) == title_logo
assert screen.crop((0,119,240,156)) != pending
tap(3)
capture('19_practice')
banner = screen.crop((0,119,240,156))
run(n=100)
assert screen.crop((0,119,240,156)) != banner
tap(10)
tap(8)
assert saved(3)[3] == 90 and saved(3)[514] == 0
reboot()
for key in (4,8,3,3,8,0,0):
    tap(key)
col = 0
for row,target in enumerate(first):
    if row:
        tap(5)
    move(target-col)
    col = target
    tap(8)
run(n=30)
assert saved(3)[4] == 3
capture('18_rival')
# A question mark costs platinum even if toggled off or cleared with L.
# A fresh attempt without notes can still earn platinum.
for level,misses,notes,award in (
    (1,1,(11,),2), (2,2,(11,),1), (3,0,(11,),3),
    (4,0,(11,11),3), (5,0,(11,10),3), (6,0,(),4),
):
    tap(8)
    for key in notes:
        tap(key)
    answer = list(levels())[level][2]
    col = 0
    for miss in [i for i in range(6) if i != answer[0]][:misses]:
        move(miss-col)
        col = miss
        tap(8)
    for row,target in enumerate(answer):
        if row:
            tap(5)
        move(target-col)
        col = target
        tap(8)
    run(n=30)
    assert saved(3)[4+level] == award
fourth = saved(3)
# Simulate cartridges from both legacy formats. Original board 1 is now
# board 21. A completed Ruby collection must still grant access to Topaz.
for version in (1,2):
    legacy = bytearray(1024)
    legacy[:3] = b'PL' + bytes([version])
    legacy[4:14] = bytes([3]+[2]*9)
    legacy[104:108] = (12345).to_bytes(4,'little')
    legacy[504] = 1
    c.memmove(core.retro_get_memory_data(0),bytes(legacy),len(legacy))
    reboot()
    converted = saved()
    assert converted[:3] == b'PL\x03'
    assert converted[24] == 3 and sum(converted[4:104]) == 21
    assert converted[514] == 1
    assert converted[504] == version-1
    assert int.from_bytes(converted[184:188],'little') == (version-1)*12345
    reboot()
    assert saved() == converted and saved(3) == fourth
core.retro_unload_game()
core.retro_deinit()
print('All boards cleared in mGBA')
