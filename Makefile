CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99

TARGET  = atomc
SRC     = src/lexer.c

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $<

# Run all test programs through the lexer
test: $(TARGET)
	@for f in tests/*.c; do \
		echo "--- $$f ---"; \
		./$(TARGET) "$$f"; \
		echo; \
	done

clean:
	rm -f $(TARGET)
