#pragma once
#include "Bytecode.h"
#include <vector>
#include <variant>
#include <string>
#include <map>
#include <memory>

class VirtualMachine {
public:
    // Forward declare for recursive definition
    struct StructInstanceImpl;
    struct ArrayInstanceImpl;
    struct ClosureImpl;
    using StructInstance = std::shared_ptr<StructInstanceImpl>;
    using ArrayInstance = std::shared_ptr<ArrayInstanceImpl>;
    using Closure = std::shared_ptr<ClosureImpl>;

// Using std::variant for dynamic typing
using Value = std::variant<
    int64_t,
    double,
    std::string,
    bool,
    std::nullptr_t,
    std::shared_ptr<StructInstanceImpl>,
    std::shared_ptr<ArrayInstanceImpl>,
    std::shared_ptr<ClosureImpl>
>;

    // Struct instance implementation (supports nested structs)
    struct StructInstanceImpl {
        std::map<std::string, Value> fields;
    };

    // Array instance implementation (supports nested arrays and structs)
    struct ArrayInstanceImpl {
        std::vector<Value> elements;
    };

    // Closure instance (function + captured environment)
    struct ClosureImpl {
        int functionAddress;           // Address of the function code
        int paramCount;                // Number of parameters
        std::map<std::string, Value> capturedVars;  // Captured variables from enclosing scope
        std::string functionName;      // For debugging
    };

    // Call frame for function calls
    struct CallFrame {
        int returnAddress;     // Where to return to after function completes
        int stackBase;         // Base pointer for this frame's locals
        std::string functionName;  // For debugging
        Closure closure;       // The closure being executed (nullptr for regular functions)
    };

private:
    BytecodeChunk chunk;
    std::vector<Value> stack;
    std::vector<Value> globals;
    std::vector<CallFrame> callStack;  // Function call stack
    int ip = 0; // Instruction pointer

    Value pop();
    void push(const Value& value);
    Value peek(int distance = 0) const;

    bool isTruthy(const Value& value);
    std::string valueToString(const Value& value);

    void executeInstruction();

    // Arithmetic operations
    void addOp();
    void subOp();
    void mulOp();
    void divOp();
    void modOp();
    void negOp();

    // Comparison operations
    void eqOp();
    void neqOp();
    void ltOp();
    void gtOp();
    void lteOp();
    void gteOp();

    // Logical operations
    void andOp();
    void orOp();
    void notOp();

public:
    VirtualMachine(const BytecodeChunk& chunk);
    void run();

    // Runtime errors
    std::vector<std::string> errors;
    void runtimeError(const std::string& message);
};
