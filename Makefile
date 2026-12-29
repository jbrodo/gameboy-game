# Uso: make GBDK_HOME=/percorso/di/gbdk
GBDK_HOME ?= $(HOME)/gbdk
LCC  = $(GBDK_HOME)/bin/lcc
ROM  = dist/panettiere.gb
SRCS = $(wildcard src/*.c)
OBJS = $(SRCS:src/%.c=obj/%.o)

# 0x1B = MBC5 + RAM + batteria, 1 banco di RAM (8 KB): adatto alla EverSave MBC5
LDFLAGS = -Wm-yt0x1B -Wm-ya1 -Wm-yn"PANETTIERE" -Wl-j -Wl-m

all: $(ROM)

$(ROM): $(OBJS)
	@mkdir -p dist
	$(LCC) $(LDFLAGS) -o $@ $(OBJS)
	@mv -f dist/*.map dist/*.noi dist/*.ihx obj/ 2>/dev/null || true

obj/%.o: src/%.c src/game.h src/tiles.h src/music.h
	@mkdir -p obj
	$(LCC) -Wa-l -c -o $@ $<

tiles:
	python3 tools/make_tiles.py

music:
	python3 tools/make_music.py

test: $(ROM)
	python3 tools/playtest.py

clean:
	rm -rf obj

.PHONY: all tiles music test clean
