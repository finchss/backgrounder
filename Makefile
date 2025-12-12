CC = musl-gcc
CFLAGS = -Wall -Wextra -O2 -static
TARGET = backgrounder
SRC = backgrounder.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)
