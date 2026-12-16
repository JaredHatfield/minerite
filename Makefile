PY = .venv/bin/python
ZIG = $(PY) -m ziglang
ROM = rom/panellogic.gba
GENERATED = build/version.h build/game.elf build/art.h build/art.h.tmp build/boards.bin $(ROM)
.PHONY: all assets test clean verify FORCE
all: $(ROM)
assets: build/art.h build/boards.bin
build/boards.bin: build/art.h
	@test -f $@ || $(PY) scripts/art.py > build/art.h
build/art.h: scripts/art.py scripts/font.py scripts/jewels.py src/levels.txt scripts/verify_puzzles.py
	mkdir -p build
	$(PY) scripts/art.py > $@.tmp && mv $@.tmp $@
# The ref can change without any source timestamps changing.
$(ROM): FORCE build/art.h build/boards.bin
	$(PY) scripts/version.py
	$(ZIG) cc -target arm-freestanding-eabi -mcpu=arm7tdmi -O2 -nostdlib -Ibuild -Isrc -Wl,-T,src/gba.ld src/boot.s src/*.c -o build/game.elf
	mkdir -p rom
	$(PY) scripts/pack.py
verify:
	$(PY) scripts/verify_puzzles.py
test: all verify
	$(PY) scripts/test_and_capture.py
clean:
	for file in $(GENERATED); do if test -f "$$file"; then unlink "$$file"; fi; done
