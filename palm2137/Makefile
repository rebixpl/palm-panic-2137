APP := Palm Panic 2137.app
OUT := $(APP)/Contents
EXE := Palm\ Panic\ 2137.app/Contents/MacOS/Palm2137
BLENDER := /Applications/Blender.app/Contents/MacOS/Blender
.PHONY: all run check models inspect
all: $(EXE)
$(EXE): $(wildcard src/* assets/* voices/*.mp3 ../audio/*.mp3) Makefile Info.plist
	mkdir -p build "$(OUT)/MacOS" "$(OUT)/Resources/assets" "$(OUT)/Resources/audio"
	clang++ -std=c++20 -arch arm64 -O3 -Wall -Wextra -fobjc-arc src/*.cpp src/main.mm -framework Metal -framework MetalKit -framework Cocoa -framework QuartzCore -framework AVFoundation -framework CoreText -o "$@"
	cp Info.plist "$(OUT)/"
	cp src/palm.metal "$(OUT)/Resources/"
	cp assets/*.mesh assets/*.png "$(OUT)/Resources/assets/"
	cp ../audio/*.mp3 voices/*.mp3 "$(OUT)/Resources/audio/"
	codesign --force --sign - "$(APP)"
run: all
	open "$(APP)"
check: all
	mkdir -p build
	"$(OUT)/MacOS/Palm2137" --test
models:
	"$(BLENDER)" -b --factory-startup --python-exit-code 1 --python art/garage.py
inspect:
	mkdir -p build
	"$(BLENDER)" -b art/PalmGarage.blend --python-exit-code 1 --python art/inspect.py

.PHONY: scenery inspect-scenery
scenery:
	mkdir -p build
	"$(BLENDER)" -b --factory-startup --python-exit-code 1 --python art/scenery.py
inspect-scenery:
	mkdir -p build
	"$(BLENDER)" -b art/PalmCity.blend --python-exit-code 1 --python art/inspect_city.py

.PHONY: island
island:
	"$(BLENDER)" -b --factory-startup --python-exit-code 1 --python art/island.py

.PHONY: party
party:
	"$(BLENDER)" -b --factory-startup --python-exit-code 1 --python art/party.py

.PHONY: inspect-heads
inspect-heads:
	mkdir -p build
	"$(BLENDER)" -b art/Party.blend --python-exit-code 1 --python art/inspect_heads.py

.PHONY: astra
astra:
	"$(BLENDER)" -b --factory-startup --python-exit-code 1 --python art/astra.py
