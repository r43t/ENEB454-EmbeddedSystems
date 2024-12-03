CC = gcc
CFLAGS = -Wall -g

# Object files
OBJS = main.o game.o draw.o

# Output file
TARGET = game

# Rule to build the final executable
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

# Rule to compile main.c
main.o: main.c game.h draw.h
	$(CC) $(CFLAGS) -c main.c

# Rule to compile game.c
game.o: game.c game.h
	$(CC) $(CFLAGS) -c game.c

# Rule to compile draw.c
draw.o: draw.c draw.h
	$(CC) $(CFLAGS) -c draw.c

# Clean rule (optional if you decide to use it later)
# clean:
#   rm -f $(OBJS) $(TARGET)
