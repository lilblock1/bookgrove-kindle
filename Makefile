# BookGrove Kindle native scaffold.
# Use a Kindle-compatible hard-float compiler/sysroot and matching FBInk library.
CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c11
CPPFLAGS ?=
LDFLAGS ?=
FBINK_CFLAGS ?=
FBINK_LIBS ?= -lfbink
OUT ?= build/bookgrove
SOURCES = src/main.c src/library.c src/render.c src/input.c src/touch.c src/settings.c
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean check
all: $(OUT)

$(OUT): $(OBJECTS)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(OBJECTS) $(LDFLAGS) $(FBINK_LIBS) -o $@

src/%.o: src/%.c src/kindle_shelf.h
	$(CC) $(CPPFLAGS) $(FBINK_CFLAGS) $(CFLAGS) -c $< -o $@

# Host-only compile syntax check. This does not create a runnable Kindle binary.
check:
	$(CC) -std=c11 -Wall -Wextra -Itests/stubs -fsyntax-only $(SOURCES)

clean:
	rm -f $(OBJECTS) $(OUT)
