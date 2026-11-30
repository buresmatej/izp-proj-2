CC = cc
CFLAGS = -std=c23 -Wall -Wextra -Werror -pedantic
TARGET = figsearch
SRC = figsearch.c

main: $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -rf test-*
