CC = gcc
CFLAGS = -Wall -Wextra -Iinclude

SRC = src/hash.c
TEST = test/test_hash.c

OBJ = $(SRC:.c=.o)
TESTOBJ = $(TEST:.c=.o)

EXEC = teste.exe

all: $(EXEC)

$(EXEC): $(OBJ) $(TESTOBJ)
	$(CC) $(OBJ) $(TESTOBJ) -o $(EXEC)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

test/%.o: test/%.c
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	$(EXEC)

clean:
	del src\*.o test\*.o $(EXEC)