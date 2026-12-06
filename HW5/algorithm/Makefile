ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  EXE := .exe
  MKDIR_P = if not exist "$(subst /,\,$(1))" mkdir "$(subst /,\,$(1))"
  RM_RF = if exist "$(subst /,\,$(1))" rmdir /s /q "$(subst /,\,$(1))"
  RM_F = if exist "$(subst /,\,$(1))" del /f /q "$(subst /,\,$(1))"
else
  SHELL := /bin/bash
  EXE :=
  MKDIR_P = mkdir -p $(1)
  RM_RF = $(RM) -rf $(1)
  RM_F = $(RM) -f $(1)
endif
APP_NAME ?= myapp
# Default build type (debug, release, test)
BUILD ?= test

# Set the directories for build and source files
TEST_DIR ?= tests
SRC_DIR ?= src
BUILD_BASE_DIR ?= build

# Flags for hardening and security
# https://best.openssf.org/Compiler-Hardening-Guides/Compiler-Options-Hardening-Guide-for-C-and-C++.html
CFLAGS ?= -Wall -Wextra -O2 -fPIE -MMD -MP
CFLAGS += -Wformat -Wformat=2 -Wconversion -Wsign-conversion -Wimplicit-fallthrough
CFLAGS += -fstack-protector-strong
CFLAGS += -Werror=format-security -Werror=implicit -Werror=incompatible-pointer-types -Werror=int-conversion

# For threading uncomment the next line
#LDFLAGS ?= -pthread

# Build configurations
ifeq ($(BUILD),release)
  BUILD_DIR := $(BUILD_BASE_DIR)/release
  TARGET ?= $(BUILD_DIR)/$(APP_NAME)$(EXE)
else ifeq ($(BUILD),debug)
  CFLAGS := -g -O0 -DDEBUG -fno-omit-frame-pointer -fsanitize=address
  LDFLAGS += -fsanitize=address
  BUILD_DIR := $(BUILD_BASE_DIR)/debug
  TARGET ?= $(BUILD_DIR)/$(APP_NAME)_d$(EXE)
else ifeq ($(BUILD),test)
  CFLAGS := -g -O0 -DTEST -fprofile-arcs -ftest-coverage
  LDFLAGS += -fprofile-arcs -ftest-coverage
  BUILD_DIR := $(BUILD_BASE_DIR)/tests
  TEST_TARGET ?= $(BUILD_DIR)/$(APP_NAME)_t$(EXE)
else ifeq ($(BUILD),debug-test)
  CFLAGS := -g -O0 -DDEBUG -DTEST -fno-omit-frame-pointer -fsanitize=address
  LDFLAGS += -fsanitize=address
  BUILD_DIR := $(BUILD_BASE_DIR)/debug-test
  TEST_TARGET ?= $(BUILD_DIR)/$(APP_NAME)_td$(EXE)
else
  $(error Invalid build type: $(BUILD))
endif

# Collect all source files and their object files
SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.c.o,$(SRCS))
DEPS := $(OBJS:.o=.d)
# Collect all the test source files and their object files
TEST_SRCS := $(wildcard $(TEST_DIR)/*.c $(TEST_DIR)/*/*.c)
TEST_OBJS := $(patsubst $(TEST_DIR)/%.c,$(BUILD_DIR)/%.c.o,$(TEST_SRCS))
TEST_DEPS := $(TEST_OBJS:.o=.d)

# Link the object files to create the final executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ $(LDFLAGS)

# Line the object files to create the test executable
$(TEST_TARGET): $(OBJS) $(TEST_OBJS)
	$(CC) $(CFLAGS) $(OBJS) $(TEST_OBJS) -o $@ $(LDFLAGS)

# Compile object files from source files
$(BUILD_DIR)/%.c.o: $(SRC_DIR)/%.c
	$(call MKDIR_P,$(dir $@))
	$(CC) $(CFLAGS) -c $< -o $@

# Compile object files from test source files
$(BUILD_DIR)/%.c.o: $(TEST_DIR)/%.c
	$(call MKDIR_P,$(dir $@))
	$(CC) $(CFLAGS) -c $< -o $@


# Targets for running tests and cleaning up
.PHONY: release debug test debug-test all clean print check report report-txt leak leak-test
# These targets allow you to build in different modes without changing the BUILD variable
# You can run `make debug`, `make release`, etc.
# Each target will set the BUILD variable and call the main Makefile target
release:
	$(MAKE) BUILD=release
debug:
	$(MAKE) BUILD=debug
test:
	$(MAKE) BUILD=test
debug-test:
	$(MAKE) BUILD=debug-test

ifeq ($(OS),Windows_NT)
all:
	@if exist "$(SRC_DIR)\main.c" ( \
		$(MAKE) BUILD=debug && \
		$(MAKE) BUILD=release && \
		$(MAKE) BUILD=test && \
		$(MAKE) BUILD=debug-test \
	) else ( \
		echo No main.c found in $(SRC_DIR). Skipping debug and release builds. && \
		$(MAKE) BUILD=test && \
		$(MAKE) BUILD=debug-test \
	)

leak:
	@if exist "build\debug\$(APP_NAME)_d$(EXE)" ( \
		set ASAN_OPTIONS=detect_leaks=1 && build\debug\$(APP_NAME)_d$(EXE) lookup tables/example.txt 132.178.227.50 8.8.8.8 10.1.2.5 10.1.2.200 \
	) else ( \
		echo Build the debug target first by running 'make debug'. && \
		exit /b 1 \
	)

leak-test:
	@if exist "build\debug-test\$(APP_NAME)_td$(EXE)" ( \
		set ASAN_OPTIONS=detect_leaks=1 && build\debug-test\$(APP_NAME)_td$(EXE) \
	) else ( \
		echo Build the debug target first by running 'make debug-test'. && \
		exit /b 1 \
	)

check:
	@if exist "build\tests\$(APP_NAME)_t$(EXE)" ( \
		build\tests\$(APP_NAME)_t$(EXE) \
	) else ( \
		echo Build the test target first by running 'make test'. && \
		exit /b 1 \
	)
else
all:
	@if [[ -e $(SRC_DIR)/main.c ]]; then \
		$(MAKE) BUILD=debug; \
		$(MAKE) BUILD=release; \
		$(MAKE) BUILD=test; \
		$(MAKE) BUILD=debug-test; \
		echo "Builds completed. You can run the application with: ./build/release/$(APP_NAME)"; \
		echo "You can run the debug build with: ./build/debug/$(APP_NAME)_d"; \
		echo "You can run the test build with: ./build/tests/$(APP_NAME)_t"; \
		echo "You can run the debug-test build with: ./build/debug-test/$(APP_NAME)_td"; \
	else \
		echo "No main.c found in $(SRC_DIR). Skipping debug and release builds."; \
		$(MAKE) BUILD=test; \
		$(MAKE) BUILD=debug-test; \
		echo "Test builds completed. You can run the test build with: ./build/tests/$(APP_NAME)_t"; \
		echo "You can run the debug-test build with: ./build/debug-test/$(APP_NAME)_td"; \
	fi

leak:
	@if [[ -e ./build/debug/$(APP_NAME)_d ]]; then \
		ASAN_OPTIONS="detect_leaks=1" ./build/debug/$(APP_NAME)_d lookup tables/example.txt 132.178.227.50 8.8.8.8 10.1.2.5 10.1.2.200; \
	else \
		echo "Build the debug target first by running 'make debug'."; \
		exit 1; \
	fi

leak-test:
	@if [[ -e ./build/debug-test/$(APP_NAME)_td ]]; then \
		ASAN_OPTIONS="detect_leaks=1" ./build/debug-test/$(APP_NAME)_td; \
	else \
		echo "Build the debug target first by running 'make debug-test'."; \
		exit 1; \
	fi

check:
	@if [[ -e ./build/tests/$(APP_NAME)_t ]]; then \
		./build/tests/$(APP_NAME)_t; \
	else \
		echo "Build the debug target first by running 'make test'."; \
		exit 1; \
	fi
endif

_all-exe: debug release debug-test test

_all-text: test debug-test

help:
	@echo "Usage: make [target]"
	@echo "Available targets:"
	@echo "  all         - Builds debug, release, and test targets"
	@echo "  release     - Build the application in release mode (default)"
	@echo "  debug       - Build the application in debug mode"
	@echo "  test        - Build the unit tests"
	@echo "  check       - Run tests and check results"
	@echo "  leak        - Check for memory leaks in executable debug mode"
	@echo "  leak-test   - Check for memory leaks in unit tests debug mode"
	@echo "  clean       - Remove build artifacts"
	@echo "  print       - Print build variables for MakeFile debugging"
	@echo "  help        - Show this help message"


clean:
	$(call RM_RF,$(BUILD_BASE_DIR))
	$(call RM_F,submission-report.md)

# Print the build configuration and variables for debugging build issues
print:
	@echo "---- Build Configuration ----"
	@echo "Building in $(BUILD) mode"
	@echo "Build directory: $(BUILD_DIR)"
	@echo "CFLAGS: $(CFLAGS)"
	@echo "LDFLAGS: $(LDFLAGS)"
	@echo "---- Source Information ----"
	@echo "App Target: $(TARGET)"
	@echo "App source files: $(SRCS)"
	@echo "App object files: $(OBJS)"
	@echo "App dependencies: $(DEPS)"
	@echo "---- Test Information ----"
	@echo "Test target: $(TEST_TARGET)"
	@echo "Test source files: $(TEST_SRCS)"
	@echo "Test object files: $(TEST_OBJS)"
	@echo "Test Dependencies: $(TEST_DEPS)"


# Include the dependency files if they exist
# This allows for automatic dependency tracking
-include $(DEPS) $(TEST_DEPS)