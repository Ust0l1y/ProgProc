CC = gcc
CFLAGS = -O3 -Wall -Wextra -std=c11
OBJ = src/main.o src/registers.o src/commands.o
TARGET = emu

PHONY: run

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET) program.bin
	

clean:
	rm -f $(OBJ) $(TARGET)