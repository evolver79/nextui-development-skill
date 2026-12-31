CC = aarch64-linux-gnu-gcc
CFLAGS = -O2 -march=armv8-a -mtune=cortex-a53 -Wall -Wextra $(shell pkg-config --cflags sdl2)

MyTool.pak/mytool: src/main.c
	$(CC) $(CFLAGS) -o $@ $< -lSDL2 -lm -Wl,--as-needed
	aarch64-linux-gnu-strip $@
	@v=$$(aarch64-linux-gnu-objdump -T $@ | grep -o 'GLIBC_[0-9.]*' | sort -Vu | tail -1); echo "needs $$v"; \
	  [ "$$(printf '%s\nGLIBC_2.31\n' "$$v" | sort -V | tail -1)" = GLIBC_2.31 ] || { echo "too new for the devices"; rm $@; exit 1; }
