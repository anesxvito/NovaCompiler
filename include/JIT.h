#ifndef JIT_H
#define JIT_H

#include <vector>
#include <cstdint>
#include <cstddef>
#include <unordered_map>
#include <variant>
#include "Bytecode.h"

extern "C" void print_integer(int64_t value);
extern "C" void print_string(const char* value);

// Represents the types the JIT knows about
enum class JITType {
    INT,
    STRING,
    BOOL,
    NIL
};

// x86-64 registers
enum class X64Register {
    RAX = 0,  // Return value, temp
    RCX = 1,  // Temp
    RDX = 2,  // Temp
    RBX = 3,  // Temp
    RSP = 4,  // Stack pointer (don't use)
    RBP = 5,  // Base pointer
    RSI = 6,  // Temp
    RDI = 7,  // First argument
    R8  = 8,  // Temp
    R9  = 9,  // Temp
    R10 = 10, // Temp
    R11 = 11, // Temp
};

// Represents a compiled native function
struct CompiledFunction {
    void* code;           // Pointer to executable native code
    size_t codeSize;      // Size of generated code
    int callCount;        // Number of times called (for profiling)
    bool isJITCompiled;   // Whether this function is JIT compiled
};

class JITCompiler {
private:
    std::vector<uint8_t> codeBuffer;  // Buffer for generated x86-64 code
    std::unordered_map<std::string, CompiledFunction> compiledFunctions;
    std::unordered_map<std::string, void*> functionAddresses;  // Map function names to native code addresses
    
    // Compile-time tracking of types on the stack and in variables
    std::vector<JITType> jitStack;
    std::unordered_map<int, JITType> variableTypes; // Maps stack offset to type

    // Executable memory management
    void* allocateExecutableMemory(size_t size);
    void freeExecutableMemory(void* ptr, size_t size);

    // x86-64 code emission helpers
    void emitByte(uint8_t byte);
    void emitBytes(const std::vector<uint8_t>& bytes);
    void emitInt32(int32_t value);
    void emitInt64(int64_t value);

    // x86-64 instruction emission
    void emitPrologue(int stackFrameSize);  // Dynamic stack frame size
    void emitEpilogue();
    void emitReturn();
    void emitCall(void* targetAddress);  // Emit a native call to an address

    // Move immediate to register: mov reg, imm
    void emitMovImm64(X64Register reg, int64_t value);

    // Arithmetic operations: reg = reg op reg
    void emitAdd(X64Register dest, X64Register src);
    void emitSub(X64Register dest, X64Register src);
    void emitMul(X64Register reg);  // RAX = RAX * reg
    void emitDiv(X64Register reg);  // RAX = RAX / reg

    // Stack operations
    void emitPush(X64Register reg);
    void emitPop(X64Register reg);

    // Memory operations
    void emitMovToStack(int offset, X64Register reg);    // Store reg to [rbp - offset]
    void emitMovFromStack(X64Register reg, int offset);  // Load [rbp - offset] to reg

    // Comparison operations
    void emitCmp(X64Register reg1, X64Register reg2);    // Compare two registers
    void emitTest(X64Register reg, X64Register reg2);    // Test (AND without storing)

    // Control flow
    void emitJump(int32_t offset);                       // Unconditional jump (JMP)
    void emitJumpIfZero(int32_t offset);                 // Jump if zero (JE)
    void emitJumpIfNotZero(int32_t offset);              // Jump if not zero (JNE)

    // Set flags based on comparison
    void emitSetLess(X64Register dest);                  // Set if less (SETL)
    void emitSetGreater(X64Register dest);               // Set if greater (SETG)
    void emitSetLessEqual(X64Register dest);             // Set if less or equal (SETLE)
    void emitSetGreaterEqual(X64Register dest);          // Set if greater or equal (SETGE)
    void emitSetEqual(X64Register dest);                 // Set if equal (SETE)
    void emitSetNotEqual(X64Register dest);              // Set if not equal (SETNE)

    // Generate code for bytecode chunk (or a portion of it)
    bool compileChunk(const BytecodeChunk& chunk, int paramCount, size_t startIndex = 0, size_t endIndex = SIZE_MAX);

public:
    JITCompiler();
    ~JITCompiler();

    // Compile a function to native code
    CompiledFunction* compileFunction(const std::string& name, const BytecodeChunk& chunk);

    // Compile all functions in a bytecode chunk
    bool compileAllFunctions(const BytecodeChunk& chunk);

    // Get compiled function (returns nullptr if not compiled)
    CompiledFunction* getCompiledFunction(const std::string& name);

    // Check if function should be JIT compiled (based on call count)
    bool shouldJITCompile(int callCount);

    // Execute compiled native code
    int64_t executeNative(CompiledFunction* func);

    // Compile and run the main function from a bytecode chunk
    void compileAndRunToplevel(const BytecodeChunk& chunk);

    // Statistics
    void printJITStats();

    static constexpr int JIT_THRESHOLD = 100;  // Compile after 100 calls
};

#endif // JIT_H
