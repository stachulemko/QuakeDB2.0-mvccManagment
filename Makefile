# Makefile for QuakeDB 2.0 MVCC Management
# Compiler and flags
CXX = g++
CC = gcc
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -g
CFLAGS = -std=c11 -Wall -Wextra -O2 -g


# Project directories
SRC_DIR = src
BUILD_DIR = build
BIN_DIR = bin
EXTERNAL_DIR = external
TEST_DIR = test

# Include directories
INCLUDES = -I$(SRC_DIR) -I$(EXTERNAL_DIR) \
           -I$(EXTERNAL_DIR)/memory-mgmt/src \
           -I$(EXTERNAL_DIR)/bufforing-stm/src \
           -I$(EXTERNAL_DIR)/roleModel/src

# Find all source files
CPP_SOURCES = $(shell find $(SRC_DIR) -name "*.cpp" -o -name "*.cc" -o -name "*.cxx" 2>/dev/null)
C_SOURCES = $(shell find $(SRC_DIR) -name "*.c" 2>/dev/null)

# Find external sources (excluding tests and main.cpp files)
EXTERNAL_CPP_SOURCES = $(shell find $(EXTERNAL_DIR) -name "*.cpp" -o -name "*.cc" -o -name "*.cxx" 2>/dev/null | grep -v "/tests/" | grep -v "/test/" | grep -v "/main\.cpp$$")
EXTERNAL_C_SOURCES = $(shell find $(EXTERNAL_DIR) -name "*.c" 2>/dev/null | grep -v "/tests/" | grep -v "/test/" | grep -v "/main\.c$$")

# All sources combined
ALL_CPP_SOURCES = $(CPP_SOURCES) $(EXTERNAL_CPP_SOURCES)
ALL_C_SOURCES = $(C_SOURCES) $(EXTERNAL_C_SOURCES)

# Object files
CPP_OBJECTS = $(ALL_CPP_SOURCES:%.cpp=$(BUILD_DIR)/%.o)
CPP_OBJECTS := $(CPP_OBJECTS:%.cc=$(BUILD_DIR)/%.o)
CPP_OBJECTS := $(CPP_OBJECTS:%.cxx=$(BUILD_DIR)/%.o)

C_OBJECTS = $(ALL_C_SOURCES:%.c=$(BUILD_DIR)/%.o)

ALL_OBJECTS = $(CPP_OBJECTS) $(C_OBJECTS)

# Target executable
TARGET = $(BIN_DIR)/quakedb

# Test sources and objects
TEST_SOURCES = $(shell find $(TEST_DIR) -name "*.cpp" -o -name "*.cc" -o -name "*.cxx" -o -name "*.c" 2>/dev/null)
TEST_OBJECTS = $(TEST_SOURCES:%.cpp=$(BUILD_DIR)/%.o)
TEST_OBJECTS := $(TEST_OBJECTS:%.cc=$(BUILD_DIR)/%.o)
TEST_OBJECTS := $(TEST_OBJECTS:%.cxx=$(BUILD_DIR)/%.o)
TEST_OBJECTS := $(TEST_OBJECTS:%.c=$(BUILD_DIR)/%.o)
TEST_TARGET = $(BIN_DIR)/test_quakedb
TEST_LDFLAGS = -lgtest -lgtest_main -pthread

# Default target
.PHONY: all clean test install help directories

all: directories $(TARGET)

# Create necessary directories
directories:
	@mkdir -p $(BUILD_DIR)
	@mkdir -p $(BIN_DIR)
	@mkdir -p $(BUILD_DIR)/$(SRC_DIR)
	@mkdir -p $(BUILD_DIR)/$(EXTERNAL_DIR)
	@mkdir -p $(BUILD_DIR)/$(TEST_DIR)
	@find $(SRC_DIR) -type d -exec mkdir -p $(BUILD_DIR)/{} \; 2>/dev/null || true
	@find $(EXTERNAL_DIR) -type d -exec mkdir -p $(BUILD_DIR)/{} \; 2>/dev/null || true
	@find $(TEST_DIR) -type d -exec mkdir -p $(BUILD_DIR)/{} \; 2>/dev/null || true

# Build the main target
$(TARGET): $(ALL_OBJECTS)
	@echo "Linking $@..."
	@$(CXX) $(ALL_OBJECTS) -o $@ $(LDFLAGS)
	@echo "Build complete: $@"

# Build test target
$(TEST_TARGET): $(filter-out $(BUILD_DIR)/$(SRC_DIR)/main.o, $(ALL_OBJECTS)) $(TEST_OBJECTS)
	@echo "Linking test executable $@..."
	@$(CXX) $(filter-out $(BUILD_DIR)/$(SRC_DIR)/main.o, $(ALL_OBJECTS)) $(TEST_OBJECTS) -o $@ $(LDFLAGS) $(TEST_LDFLAGS)
	@echo "Test build complete: $@"

# Compile C++ source files
$(BUILD_DIR)/%.o: %.cpp
	@echo "Compiling $<..."
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/%.o: %.cc
	@echo "Compiling $<..."
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/%.o: %.cxx
	@echo "Compiling $<..."
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile C source files
$(BUILD_DIR)/%.o: %.c
	@echo "Compiling $<..."
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Test target
test: directories $(TEST_TARGET)
	@echo "Running tests..."
	@./$(TEST_TARGET)

# Run the main program
run: $(TARGET)
	@echo "Running $(TARGET)..."
	@./$(TARGET)

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	@rm -rf $(BUILD_DIR)
	@rm -rf $(BIN_DIR)
	@echo "Clean complete."

# Install target (optional, modify as needed)
install: $(TARGET)
	@echo "Installing $(TARGET) to /usr/local/bin..."
	@sudo cp $(TARGET) /usr/local/bin/
	@echo "Installation complete."

# Debug build
debug: CXXFLAGS += -DDEBUG -g3 -O0
debug: CFLAGS += -DDEBUG -g3 -O0
debug: clean directories $(TARGET)

# Release build
release: CXXFLAGS += -DNDEBUG -O3
release: CFLAGS += -DNDEBUG -O3
release: clean directories $(TARGET)

# Show help
help:
	@echo "Available targets:"
	@echo "  all       - Build the main executable (default)"
	@echo "  test      - Build and run tests"
	@echo "  run       - Build and run the main executable"
	@echo "  clean     - Remove all build artifacts"
	@echo "  debug     - Build with debug flags"
	@echo "  release   - Build with release optimization"
	@echo "  install   - Install the executable to /usr/local/bin"
	@echo "  help      - Show this help message"
	@echo ""
	@echo "Variables:"
	@echo "  CXX       - C++ compiler (default: g++)"
	@echo "  CC        - C compiler (default: gcc)"
	@echo "  CXXFLAGS  - C++ compiler flags"
	@echo "  CFLAGS    - C compiler flags"
	@echo "  LDFLAGS   - Linker flags"

# Show project status
status:
	@echo "Project Status:"
	@echo "  Source files (C++): $(words $(ALL_CPP_SOURCES))"
	@echo "  Source files (C):   $(words $(ALL_C_SOURCES))"
	@echo "  Test files:         $(words $(TEST_SOURCES))"
	@echo "  Build directory:    $(BUILD_DIR)"
	@echo "  Binary directory:   $(BIN_DIR)"
	@echo "  Target executable:  $(TARGET)"
	@echo ""
	@echo "C++ Sources:"
	@$(foreach src,$(ALL_CPP_SOURCES),echo "  $(src)";)
	@echo ""
	@echo "C Sources:"
	@$(foreach src,$(ALL_C_SOURCES),echo "  $(src)";)

# Force rebuild
rebuild: clean all

# Dependency tracking (optional, advanced feature)
-include $(ALL_OBJECTS:.o=.d)

# Generate dependency files
$(BUILD_DIR)/%.d: %.cpp
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -MM -MT $(@:.d=.o) $< > $@

$(BUILD_DIR)/%.d: %.cc
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -MM -MT $(@:.d=.o) $< > $@

$(BUILD_DIR)/%.d: %.cxx
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -MM -MT $(@:.d=.o) $< > $@

$(BUILD_DIR)/%.d: %.c
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(INCLUDES) -MM -MT $(@:.d=.o) $< > $@