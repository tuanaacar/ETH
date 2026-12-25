CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2 -pthread
TARGET = proje
SRC = src/main.c src/config.c src/buffer.c src/worker.c

all: $(TARGET)
$(TARGET): $(SRC) src/common.h
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)
clean:
	rm -f $(TARGET)
.PHONY: all clean
