CC := gcc
CFLAGS := -g -O3 -Wall -Wextra -Werror=vla -std=gnu11 -pthread
CPPFLAGS := -Isrc/modules -Isrc/modules/concurrency -Isrc/modules/graph -Isrc/modules/utils # -fsanitize=thread
SOURCES := $(wildcard src/*.c src/modules/*/*.c)

msf.out: $(SOURCES) $(wildcard src/modules/*/*.h)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ -lm

.PHONY: clean
clean:
	rm -f msf.out
