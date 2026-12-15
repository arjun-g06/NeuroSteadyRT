CC = qcc
CFLAGS = -O2 -Wall -Wextra -std=c11 -Iinclude
LDLIBS = -lm
TARGET = neurosteady
SRC = src/main.c src/sensor.c src/filter.c
all: $(TARGET)
$(TARGET): $(SRC) include/neuro.h
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDLIBS)
clean:
	rm -f $(TARGET) neurosteady.csv
.PHONY: all clean
