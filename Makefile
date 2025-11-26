# Nova Compiler Makefile

CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -I./include
LDFLAGS =

# Directories
SRC_DIR = src
INC_DIR = include
BUILD_DIR = build
BIN_DIR = bin

# Source files
SOURCES = $(filter-out $(SRC_DIR)/repl.cpp $(SRC_DIR)/profiler.cpp $(SRC_DIR)/jit-demo.cpp, $(wildcard $(SRC_DIR)/*.cpp))
OBJECTS = $(SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)

# REPL source files (reuses most objects, just different main)
REPL_OBJECTS = $(filter-out $(BUILD_DIR)/main.o, $(OBJECTS)) $(BUILD_DIR)/repl.o

# Profiler (standalone tool)
PROFILER_OBJECTS = $(BUILD_DIR)/profiler.o

# JIT Demo (reuses most objects, different main)
JIT_DEMO_OBJECTS = $(filter-out $(BUILD_DIR)/main.o, $(OBJECTS)) $(BUILD_DIR)/jit-demo.o

# Target executables
TARGET = $(BIN_DIR)/nova
REPL_TARGET = $(BIN_DIR)/nova-repl
PROFILER_TARGET = $(BIN_DIR)/nova-bench
JIT_DEMO_TARGET = $(BIN_DIR)/nova-jit

# Colors for output
GREEN = \033[0;32m
BLUE = \033[0;34m
NC = \033[0m # No Color

.PHONY: all clean run examples repl profiler jit-demo

all: $(TARGET) $(REPL_TARGET) $(PROFILER_TARGET) $(JIT_DEMO_TARGET)
	@echo "$(GREEN)✓ Build complete!$(NC)"
	@echo "$(BLUE)Run './bin/nova examples/01_prime_generator.nova' to test compiler$(NC)"
	@echo "$(BLUE)Or './bin/nova-repl' for interactive REPL$(NC)"
	@echo "$(BLUE)Or './bin/nova-bench examples/factorial.nova' to benchmark all backends$(NC)"
	@echo "$(BLUE)Or './bin/nova-jit' to see JIT compiler in action!$(NC)"

$(TARGET): $(OBJECTS) | $(BIN_DIR)
	@echo "$(BLUE)Linking $@...$(NC)"
	$(CXX) $(OBJECTS) -o $@ $(LDFLAGS)

$(REPL_TARGET): $(REPL_OBJECTS) | $(BIN_DIR)
	@echo "$(BLUE)Linking REPL $@...$(NC)"
	$(CXX) $(REPL_OBJECTS) -o $@ $(LDFLAGS)

$(PROFILER_TARGET): $(PROFILER_OBJECTS) | $(BIN_DIR)
	@echo "$(BLUE)Linking Profiler $@...$(NC)"
	$(CXX) $(PROFILER_OBJECTS) -o $@ $(LDFLAGS)

$(JIT_DEMO_TARGET): $(JIT_DEMO_OBJECTS) | $(BIN_DIR)
	@echo "$(BLUE)Linking JIT Demo $@...$(NC)"
	$(CXX) $(JIT_DEMO_OBJECTS) -o $@ $(LDFLAGS)

repl: $(REPL_TARGET)
	@echo "$(GREEN)✓ REPL built!$(NC)"
	@echo "$(BLUE)Run './bin/nova-repl' to start$(NC)"

profiler: $(PROFILER_TARGET)
	@echo "$(GREEN)✓ Profiler built!$(NC)"
	@echo "$(BLUE)Run './bin/nova-bench examples/factorial.nova' to benchmark$(NC)"

jit-demo: $(JIT_DEMO_TARGET)
	@echo "$(GREEN)✓ JIT Demo built!$(NC)"
	@echo "$(BLUE)Run './bin/nova-jit' to see JIT in action!$(NC)"

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	@echo "$(BLUE)Compiling $<...$(NC)"
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
	@echo "$(GREEN)✓ Clean complete$(NC)"

# Showcase Examples
.PHONY: ex1 ex2 ex3 ex4 ex5 ex6 ex7 ex8 ex9 ex10 all_examples

ex1: $(TARGET)
	@echo "$(BLUE)--- Running Example 01: Syntax, Types, and Variables ---$(NC)"
	./$(TARGET) examples/01_syntax_and_types.nova

ex2: $(TARGET)
	@echo "$(BLUE)--- Running Example 02: Operators ---$(NC)"
	./$(TARGET) examples/02_operators.nova

ex3: $(TARGET)
	@echo "$(BLUE)--- Running Example 03: Control Flow ---$(NC)"
	./$(TARGET) examples/03_control_flow.nova

ex4: $(TARGET)
	@echo "$(BLUE)--- Running Example 04: Functions and Recursion ---$(NC)"
	./$(TARGET) examples/04_functions_and_recursion.nova

ex5: $(TARGET)
	@echo "$(BLUE)--- Running Example 05: First-Class Functions ---$(NC)"
	./$(TARGET) examples/05_first_class_functions.nova

ex6: $(TARGET)
	@echo "$(BLUE)--- Running Example 06: Pattern Matching ---$(NC)"
	./$(TARGET) examples/06_pattern_matching.nova

ex7: $(TARGET)
	@echo "$(BLUE)--- Running Example 07: Structs ---$(NC)"
	./$(TARGET) examples/07_structs.nova

ex8: $(TARGET)
	@echo "$(BLUE)--- Running Example 08: Arrays ---$(NC)"
	./$(TARGET) examples/08_arrays.nova

ex9: $(TARGET)
	@echo "$(BLUE)--- Running Example 09: Multi-Backend Consistency ---$(NC)"
	./$(TARGET) examples/09_multi_backend_consistency.nova

ex10: $(TARGET)
	@echo "$(BLUE)--- Running Example 10: JIT vs. VM Benchmark (VM) ---$(NC)"
	time ./$(TARGET) examples/10_jit_vs_vm_benchmark.nova
	@echo "$(BLUE)--- Running Example 10: JIT vs. VM Benchmark (JIT) ---$(NC)"
	time ./$(TARGET) --jit examples/10_jit_vs_vm_benchmark.nova

all_examples: ex1 ex2 ex3 ex4 ex5 ex6 ex7 ex8 ex9 ex10

help:
	@echo "Nova Compiler - Makefile targets:"
	@echo ""
	@echo "Building:"
	@echo "  make              - Build all compiler binaries"
	@echo "  make clean        - Remove build artifacts"
	@echo ""
	@echo "Showcase Examples:"
	@echo "  make ex1          - Run Example 01: Syntax and Types"
	@echo "  make ex2          - Run Example 02: Operators"
	@echo "  make ex3          - Run Example 03: Control Flow"
	@echo "  make ex4          - Run Example 04: Functions and Recursion"
	@echo "  make ex5          - Run Example 05: First-Class Functions"
	@echo "  make ex6          - Run Example 06: Pattern Matching"
	@echo "  make ex7          - Run Example 07: Structs"
	@echo "  make ex8          - Run Example 08: Arrays"
	@echo "  make ex9          - Run Example 09: Multi-Backend Consistency"
	@echo "  make ex10         - Run Example 10: JIT vs. VM Benchmark"
	@echo "  make all_examples - Run all 10 showcase examples"
	@echo ""
	@echo "  make help         - Show this help message"
