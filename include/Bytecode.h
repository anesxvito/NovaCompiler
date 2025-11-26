#pragma once
#include <vector>
#include <string>
#include <variant>
#include <cstdint>

enum class OpCode : uint8_t {
    // Stack operations
    PUSH_INT,
    PUSH_FLOAT,
    PUSH_STRING,
    PUSH_BOOL,
    PUSH_NIL,
    POP,
    DUP,  // Duplicate top of stack

    // Arithmetic
    ADD,
    SUB,
    MUL,
    DIV,
    MOD,
    NEG,

    // Comparison
    EQ,
    NEQ,
    LT,
    GT,
    LTE,
    GTE,

    // Logical
    AND,
    OR,
    NOT,

    // Variables
    LOAD_LOCAL,    // Load from local variable
    STORE_LOCAL,   // Store to local variable
    LOAD_GLOBAL,   // Load from global variable
    STORE_GLOBAL,  // Store to global variable

    // Control flow
    JUMP,          // Unconditional jump
    JUMP_IF_FALSE, // Jump if top of stack is false
    JUMP_IF_TRUE,  // Jump if top of stack is true

    // Functions
    CALL,          // Call function
    RETURN,        // Return from function
    MAKE_CLOSURE,  // Create a closure (captures variables)
    CALL_CLOSURE,  // Call a closure
    GET_CAPTURED,  // Get captured variable from closure
    SET_CAPTURED,  // Set captured variable in closure

    // Structs
    ALLOC_STRUCT,  // Allocate a new struct instance
    GET_FIELD,     // Get a field from a struct
    SET_FIELD,     // Set a field in a struct

    // Arrays
    ALLOC_ARRAY,   // Allocate a new array
    ARRAY_GET,     // Get element at index
    ARRAY_SET,     // Set element at index
    ARRAY_LENGTH,  // Get array length
    ARRAY_PUSH,    // Push element to array
    ARRAY_POP,     // Pop element from array

    // Strings
    STRING_LENGTH,    // Get string length
    STRING_SUBSTRING, // Get substring(start, end)

    // Built-in functions
    PRINT,         // Built-in print function

    // Math functions
    ABS,           // Absolute value
    MAX,           // Maximum of two values
    MIN,           // Minimum of two values

    // String conversion functions
    PARSE_INT,     // Parse string to int
    TO_STRING,     // Convert int to string

    // String manipulation functions
    TO_UPPER,      // Convert string to uppercase
    TO_LOWER,      // Convert string to lowercase

    // Other
    HALT           // Stop execution
};

struct Instruction {
    OpCode opcode;
    std::variant<int, double, std::string, bool> operand;

    Instruction(OpCode op) : opcode(op), operand(0) {}

    template<typename T>
    Instruction(OpCode op, T value) : opcode(op), operand(value) {}
};

// Function metadata for runtime lookups
struct FunctionInfo {
    std::string name;
    int paramCount;
    int address;  // Bytecode address where function starts
    int localCount;  // Number of local variables (for stack frame)
};

// Struct metadata for runtime allocations
struct StructInfo {
    std::string name;
    std::vector<std::string> fieldNames;  // Field names in order
    int fieldCount;
};

class BytecodeChunk {
public:
    std::vector<Instruction> code;
    std::vector<std::string> constants;
    std::vector<FunctionInfo> functions;  // Function table
    std::vector<StructInfo> structs;  // Struct definitions

    void emit(OpCode opcode) {
        code.push_back(Instruction(opcode));
    }

    template<typename T>
    void emit(OpCode opcode, T operand) {
        code.push_back(Instruction(opcode, operand));
    }

    int addConstant(const std::string& value) {
        constants.push_back(value);
        return constants.size() - 1;
    }

    void addFunction(const std::string& name, int paramCount, int address, int localCount) {
        functions.push_back({name, paramCount, address, localCount});
    }

    const FunctionInfo* findFunction(const std::string& name) const {
        for (const auto& func : functions) {
            if (func.name == name) {
                return &func;
            }
        }
        return nullptr;
    }

    void addStruct(const std::string& name, const std::vector<std::string>& fieldNames) {
        structs.push_back({name, fieldNames, static_cast<int>(fieldNames.size())});
    }

    const StructInfo* findStruct(const std::string& name) const {
        for (const auto& s : structs) {
            if (s.name == name) {
                return &s;
            }
        }
        return nullptr;
    }

    void disassemble(const std::string& name) const;
    void disassembleInstruction(int offset) const;
};

std::string opcodeToString(OpCode opcode);
