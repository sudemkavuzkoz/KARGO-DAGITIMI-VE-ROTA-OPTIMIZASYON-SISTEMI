CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -O2 -Iinclude
LDFLAGS = -lm
GUI_LDFLAGS = -mwindows -lcomctl32 -lgdi32 -luser32 -lm

CORE_SRCS = src/ortak.c src/arayuz.c src/kargo.c src/bagli_liste.c \
            src/hash_tablosu.c src/oncelik_kuyrugu.c src/graf.c \
            src/trie.c src/bst.c src/islem_yigiti.c src/teslimat_kuyrugu.c \
            src/siralama.c src/dosya_islemleri.c src/sistem.c

GUI_SRCS = src/gui.c src/gui_gorsel.c src/gui_main.c

APP_BIN = kargo_sistemi.exe
GUI_BIN = kargo_gui.exe
TEST_BIN = test_birim.exe
MEM_BIN = test_bellek.exe

all: $(APP_BIN) $(GUI_BIN) $(TEST_BIN)

$(APP_BIN): $(CORE_SRCS) src/main.c
	$(CC) $(CFLAGS) $(CORE_SRCS) src/main.c -o $(APP_BIN) $(LDFLAGS)

$(GUI_BIN): $(CORE_SRCS) $(GUI_SRCS)
	$(CC) $(CFLAGS) $(CORE_SRCS) $(GUI_SRCS) -o $(GUI_BIN) $(GUI_LDFLAGS)

$(TEST_BIN): $(CORE_SRCS) tests/test_birim.c
	$(CC) $(CFLAGS) $(CORE_SRCS) tests/test_birim.c -o $(TEST_BIN) $(LDFLAGS)

$(MEM_BIN): $(CORE_SRCS) tests/test_birim.c tests/bellek_izleyici.c
	$(CC) $(CFLAGS) -DBELLEK_DENETIM -include tests/bellek_izleyici.h $(CORE_SRCS) tests/test_birim.c tests/bellek_izleyici.c -o $(MEM_BIN) $(LDFLAGS)

gui: $(GUI_BIN)
	./$(GUI_BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

memcheck: $(MEM_BIN)
	./$(MEM_BIN)

run: $(APP_BIN)
	./$(APP_BIN)

clean:
	rm -f $(APP_BIN) $(GUI_BIN) $(TEST_BIN) $(MEM_BIN) *.o
