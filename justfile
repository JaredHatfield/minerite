default:
  @just --list

sdk-install:
  python3 -m venv .venv
  .venv/bin/pip install ziglang==0.13.0 pillow

build:
  make

assets:
  make assets

verify:
  make verify

test:
  make test

run: build
  if test -d .tools/mGBA.app; then open -a "$PWD/.tools/mGBA.app" "$PWD/rom/panellogic.gba"; else open -a mGBA "$PWD/rom/panellogic.gba"; fi

clean:
  make clean
