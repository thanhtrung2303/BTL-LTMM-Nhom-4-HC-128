# Build and test HC-128 on Linux or MSYS2 UCRT64.
# pipefail prevents tee from hiding a failing test executable.
SHELL := bash
.SHELLFLAGS := -o pipefail -c

SRC_DIR = src
INC_DIR = include
BUILD_DIR = build
TEST_DIR = tests
RESULTS_DIR = results

CC = gcc
CPPFLAGS = -I$(INC_DIR) -I$(SRC_DIR)
CFLAGS = -Wall -Wextra -O2

# Strict flags for TV09 test binaries.
TV09_CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
TV09_SANITIZER_CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer
TV09_CPPFLAGS = -I$(INC_DIR) -I$(SRC_DIR) -Itools/reference

TV09_PRODUCTION_SOURCES = \
	src/hc128_init.c \
	src/hc128_core.c \
	src/hc128_stream.c \
	src/hc128_helpers.c
TV09_PRODUCTION_HEADERS = include/hc128.h src/hc128_internal.h
TV09_ORACLE_SOURCES = tools/reference/hc128_oracle.c
TV09_ORACLE_HEADERS = tools/reference/hc128_oracle.h

TARGET = $(BUILD_DIR)/hc128
TEST_TARGET = $(BUILD_DIR)/test_hc128
TV09_API_TARGET = $(BUILD_DIR)/test_tv09_api
TV09_ORACLE_TARGET = $(BUILD_DIR)/test_oracle_kat
TV09_DIFFERENTIAL_TARGET = $(BUILD_DIR)/test_tv09_differential

TV09_API_SANITIZER_TARGET = $(BUILD_DIR)/test_tv09_api_sanitize
TV09_ORACLE_SANITIZER_TARGET = $(BUILD_DIR)/test_oracle_kat_sanitize
TV09_DIFFERENTIAL_SANITIZER_TARGET = $(BUILD_DIR)/test_tv09_differential_sanitize

.PHONY: all test test-kat test-tv09-api test-oracle-kat \
	test-tv09-differential test-tv09-sanitize bench clean

all: $(BUILD_DIR) $(TARGET) $(TEST_TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)
	mkdir -p $(RESULTS_DIR)

$(RESULTS_DIR):
	mkdir -p $(RESULTS_DIR)

$(TARGET): | $(BUILD_DIR)
	@echo "Building main executable placeholder..."
	touch $(TARGET)

$(TEST_TARGET): $(TEST_DIR)/test_runner.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(TEST_DIR)/test_runner.c -o $(TEST_TARGET)

# The aggregate test runs the existing runner and all TV09 normal tests.
test: $(TEST_TARGET) test-tv09-api test-oracle-kat test-tv09-differential | $(RESULTS_DIR)
	@echo "Running existing test runner..."
	./$(TEST_TARGET) 2>&1 | tee $(RESULTS_DIR)/test_log.txt

test-kat:
	@echo "KAT test placeholder" > $(RESULTS_DIR)/kat_log.txt

$(TV09_API_TARGET): $(TEST_DIR)/test_tv09_api.c $(TV09_PRODUCTION_SOURCES) $(TV09_PRODUCTION_HEADERS) | $(BUILD_DIR)
	$(CC) $(TV09_CPPFLAGS) $(TV09_CFLAGS) $(TEST_DIR)/test_tv09_api.c $(TV09_PRODUCTION_SOURCES) -o $@

test-tv09-api: $(TV09_API_TARGET) | $(RESULTS_DIR)
	./$(TV09_API_TARGET) 2>&1 | tee $(RESULTS_DIR)/tv09_api_log.txt

$(TV09_ORACLE_TARGET): tools/reference/test_oracle_kat.c $(TV09_ORACLE_SOURCES) $(TV09_ORACLE_HEADERS) | $(BUILD_DIR)
	$(CC) $(TV09_CPPFLAGS) $(TV09_CFLAGS) tools/reference/test_oracle_kat.c $(TV09_ORACLE_SOURCES) -o $@

test-oracle-kat: $(TV09_ORACLE_TARGET) | $(RESULTS_DIR)
	./$(TV09_ORACLE_TARGET) 2>&1 | tee $(RESULTS_DIR)/oracle_kat_log.txt

$(TV09_DIFFERENTIAL_TARGET): $(TEST_DIR)/test_tv09_differential.c $(TV09_PRODUCTION_SOURCES) $(TV09_PRODUCTION_HEADERS) $(TV09_ORACLE_SOURCES) $(TV09_ORACLE_HEADERS) | $(BUILD_DIR)
	$(CC) $(TV09_CPPFLAGS) $(TV09_CFLAGS) $(TEST_DIR)/test_tv09_differential.c $(TV09_PRODUCTION_SOURCES) $(TV09_ORACLE_SOURCES) -o $@

test-tv09-differential: $(TV09_DIFFERENTIAL_TARGET) | $(RESULTS_DIR)
	./$(TV09_DIFFERENTIAL_TARGET) 2>&1 | tee $(RESULTS_DIR)/tv09_differential_log.txt

$(TV09_API_SANITIZER_TARGET): $(TEST_DIR)/test_tv09_api.c $(TV09_PRODUCTION_SOURCES) $(TV09_PRODUCTION_HEADERS) | $(BUILD_DIR)
	$(CC) $(TV09_CPPFLAGS) $(TV09_SANITIZER_CFLAGS) $(TEST_DIR)/test_tv09_api.c $(TV09_PRODUCTION_SOURCES) -o $@

$(TV09_ORACLE_SANITIZER_TARGET): tools/reference/test_oracle_kat.c $(TV09_ORACLE_SOURCES) $(TV09_ORACLE_HEADERS) | $(BUILD_DIR)
	$(CC) $(TV09_CPPFLAGS) $(TV09_SANITIZER_CFLAGS) tools/reference/test_oracle_kat.c $(TV09_ORACLE_SOURCES) -o $@

$(TV09_DIFFERENTIAL_SANITIZER_TARGET): $(TEST_DIR)/test_tv09_differential.c $(TV09_PRODUCTION_SOURCES) $(TV09_PRODUCTION_HEADERS) $(TV09_ORACLE_SOURCES) $(TV09_ORACLE_HEADERS) | $(BUILD_DIR)
	$(CC) $(TV09_CPPFLAGS) $(TV09_SANITIZER_CFLAGS) $(TEST_DIR)/test_tv09_differential.c $(TV09_PRODUCTION_SOURCES) $(TV09_ORACLE_SOURCES) -o $@

# Run on Linux with GCC AddressSanitizer and UndefinedBehaviorSanitizer.
test-tv09-sanitize: $(TV09_API_SANITIZER_TARGET) $(TV09_ORACLE_SANITIZER_TARGET) $(TV09_DIFFERENTIAL_SANITIZER_TARGET) | $(RESULTS_DIR)
	ASAN_OPTIONS=detect_leaks=1 ./$(TV09_API_SANITIZER_TARGET) 2>&1 | tee $(RESULTS_DIR)/tv09_api_sanitize_log.txt
	ASAN_OPTIONS=detect_leaks=1 ./$(TV09_ORACLE_SANITIZER_TARGET) 2>&1 | tee $(RESULTS_DIR)/oracle_kat_sanitize_log.txt
	ASAN_OPTIONS=detect_leaks=1 ./$(TV09_DIFFERENTIAL_SANITIZER_TARGET) 2>&1 | tee $(RESULTS_DIR)/tv09_differential_sanitize_log.txt

bench: | $(RESULTS_DIR)
	@echo "Running benchmark..."
	@echo "Benchmark placeholder" > $(RESULTS_DIR)/bench_log.txt

clean:
	rm -rf $(BUILD_DIR) $(RESULTS_DIR)
