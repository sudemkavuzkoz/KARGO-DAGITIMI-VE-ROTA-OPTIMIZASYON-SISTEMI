CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -pedantic -O2 -Iinclude
LDFLAGS = -lm

CORE_SRCS = src/ortak.c src/arayuz.c src/kargo.c src/bagli_liste.c \
            src/hash_tablosu.c src/oncelik_kuyrugu.c src/graf.c \
            src/dosya_islemleri.c src/sistem.c

APP_BIN = kargo_sistemi.exe
TEST_BIN = test_birim.exe

all: $(APP_BIN) $(TEST_BIN)

$(APP_BIN): $(CORE_SRCS) src/main.c
	$(CC) $(CFLAGS) $(CORE_SRCS) src/main.c -o $(APP_BIN) $(LDFLAGS)

$(TEST_BIN): $(CORE_SRCS) tests/test_birim.c
	$(CC) $(CFLAGS) $(CORE_SRCS) tests/test_birim.c -o $(TEST_BIN) $(LDFLAGS)

test: $(TEST_BIN)
	./$(TEST_BIN)

run: $(APP_BIN)
	./$(APP_BIN)

clean:
	rm -f $(APP_BIN) $(TEST_BIN) *.o
