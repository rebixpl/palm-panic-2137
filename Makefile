APP := Palm Panic.app
ROOT := $(APP)/Contents
BIN := Palm\ Panic.app/Contents/MacOS/PalmPanic
.PHONY: all run check clean
all: $(BIN)
$(BIN): $(wildcard src/*.s) $(wildcard audio/*.mp3) Info.plist Makefile
	mkdir -p "$(ROOT)/MacOS" "$(ROOT)/Resources/audio" build
	clang -arch arm64 -g -Isrc src/main.s -o "$@" -framework Cocoa -framework OpenGL -framework CoreText -framework CoreGraphics -framework AVFoundation -framework QuartzCore
	cp Info.plist "$(ROOT)/"
	cp audio/*.mp3 "$(ROOT)/Resources/audio/"
	codesign --force --sign - "$(APP)"
run: all
	open "$(APP)"
check: all
	"$(ROOT)/MacOS/PalmPanic" --test
clean:
	rm -rf "$(APP)" build
