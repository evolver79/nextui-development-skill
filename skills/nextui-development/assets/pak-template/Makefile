# Runs in the build image (package.sh, shots.sh). The program in the pak is stripped; build/mytool.debug is the same one with line numbers,
# for crash.sh: keep the one from each release.
CC = aarch64-linux-gnu-gcc
CFLAGS = -O2 -g -march=armv8-a -mtune=cortex-a53 -Wall -Wextra $(shell pkg-config --cflags sdl2)
L = /usr/lib/aarch64-linux-gnu
# Only SDL2 comes from the device; SDL2_ttf, FreeType and what they need are built in
LIBS = $L/libSDL2_ttf.a $L/libfreetype.a $L/libpng16.a $L/libbrotlidec.a $L/libbrotlicommon.a $L/libz.a -lSDL2 -lm -Wl,--as-needed
SRC = $(wildcard src/*.c)

MyTool.pak/mytool: $(SRC) $(wildcard src/*.h) Makefile
	$(CC) $(CFLAGS) -o build/mytool.debug $(SRC) $(LIBS)
	aarch64-linux-gnu-strip -o $@ build/mytool.debug
	@v=$$(aarch64-linux-gnu-objdump -T $@ | grep -o 'GLIBC_[0-9.]*' | sort -Vu | tail -1); echo "needs $$v and:" $$(aarch64-linux-gnu-readelf -d $@ | sed -n 's/.*NEEDED.*\[\(.*\)\]/\1/p'); \
	  [ "$$(printf '%s\nGLIBC_2.31\n' "$$v" | sort -V | tail -1)" = GLIBC_2.31 ] || { echo "too new for the devices"; rm $@; exit 1; }
