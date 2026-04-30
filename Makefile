CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic
SRC_DIR = src
BUILD_DIR = build
TARGET = injection-detection

SRCS = $(SRC_DIR)/main.c \
       $(SRC_DIR)/detector.c \
       $(SRC_DIR)/database.c \
       $(SRC_DIR)/input.c

OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

.PHONY: all clean run test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	@echo "=== Test 1: Bezpecny SELECT ==="
	@echo "SELECT * FROM users" | ./$(TARGET)
	@echo ""
	@echo "=== Test 2: Tautology attack ==="
	@echo "' OR 1=1 --" | ./$(TARGET)
	@echo ""
	@echo "=== Test 3: Union-based ==="
	@echo "' UNION SELECT * FROM passwords --" | ./$(TARGET)
	@echo ""
	@echo "=== Test 4: Drop table ==="
	@echo "; DROP TABLE users --" | ./$(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)
