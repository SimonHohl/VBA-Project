CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic
SRC_DIR = src
BUILD_DIR = build
TEST_DIR = tests
TARGET = injection-detection
TEST_TARGET = run-tests

# CUnit (Homebrew)
CUNIT_CFLAGS = -I/opt/homebrew/include
CUNIT_LDFLAGS = -L/opt/homebrew/lib -lcunit

# Source files (without main.c for tests)
SRCS = $(SRC_DIR)/main.c \
       $(SRC_DIR)/detector.c \
       $(SRC_DIR)/database.c \
       $(SRC_DIR)/input.c

LIB_SRCS = $(SRC_DIR)/detector.c \
            $(SRC_DIR)/database.c \
            $(SRC_DIR)/input.c

TEST_SRCS = $(TEST_DIR)/test_main.c \
            $(TEST_DIR)/test_detector.c \
            $(TEST_DIR)/test_input.c \
            $(TEST_DIR)/test_database.c

OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
LIB_OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(LIB_SRCS))
TEST_OBJS = $(patsubst $(TEST_DIR)/%.c,$(BUILD_DIR)/%.o,$(TEST_SRCS))

# Coverage objects (compiled with --coverage)
COV_LIB_OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/cov_%.o,$(LIB_SRCS))
COV_TEST_OBJS = $(patsubst $(TEST_DIR)/%.c,$(BUILD_DIR)/cov_%.o,$(TEST_SRCS))

.PHONY: all clean run test test-demo coverage coverage-report

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/%.o: $(TEST_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CUNIT_CFLAGS) -c -o $@ $<

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

run: $(TARGET)
	./$(TARGET)

# ---- CUnit tests ----
$(TEST_TARGET): $(LIB_OBJS) $(TEST_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(CUNIT_LDFLAGS)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

# ---- Original demo tests ----
test-demo: $(TARGET)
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

# ---- Coverage (gcov) ----
$(BUILD_DIR)/cov_%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CUNIT_CFLAGS) --coverage -c -o $@ $<

$(BUILD_DIR)/cov_%.o: $(TEST_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CUNIT_CFLAGS) --coverage -c -o $@ $<

coverage: $(COV_LIB_OBJS) $(COV_TEST_OBJS)
	$(CC) $(CFLAGS) --coverage -o $(TEST_TARGET)-cov $^ $(CUNIT_LDFLAGS)
	./$(TEST_TARGET)-cov
	@echo ""
	@echo "=== Coverage Summary (gcov) ==="
	gcov $(BUILD_DIR)/cov_detector.gcno $(BUILD_DIR)/cov_database.gcno $(BUILD_DIR)/cov_input.gcno
	@echo ""
	@echo "Coverage .gcov files generated in project root."
	@echo "To get an HTML report, install lcov: brew install lcov"
	@echo "Then run: make coverage-report"

coverage-report: coverage
	lcov --capture --directory $(BUILD_DIR) --output-file $(BUILD_DIR)/coverage.info
	lcov --remove $(BUILD_DIR)/coverage.info '/usr/*' --output-file $(BUILD_DIR)/coverage.info
	genhtml $(BUILD_DIR)/coverage.info --output-directory $(BUILD_DIR)/coverage-html
	@echo ""
	@echo "=== HTML coverage report generated ==="
	@echo "Open: $(BUILD_DIR)/coverage-html/index.html"

clean:
	rm -rf $(BUILD_DIR) $(TARGET) $(TEST_TARGET) $(TEST_TARGET)-cov *.gcov
