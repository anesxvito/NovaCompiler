#include "JIT.h"
#include <sys/mman.h>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <unordered_map>
#include <unordered_set>
#include <tuple>

extern "C" void print_integer(int64_t value) {
    std::cout << value << std::endl;
}

extern "C" void print_string(const char* value) {
    std::cout << value << std::endl;
}

JITCompiler::JITCompiler() {
    codeBuffer.reserve(4096);
}

JITCompiler::~JITCompiler() {
    // Free all compiled functions
    for (auto& pair : compiledFunctions) {
        if (pair.second.code) {
            freeExecutableMemory(pair.second.code, pair.second.codeSize);
        }
    }
}

void* JITCompiler::allocateExecutableMemory(size_t size) {
    // Allocate memory with read, write, and execute permissions
    void* mem = mmap(nullptr, size,
                     PROT_READ | PROT_WRITE | PROT_EXEC,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (mem == MAP_FAILED) {
        std::cerr << "Failed to allocate executable memory!" << std::endl;
        return nullptr;
    }

    return mem;
}

void JITCompiler::freeExecutableMemory(void* ptr, size_t size) {
    if (ptr) {
        munmap(ptr, size);
    }
}

void JITCompiler::emitByte(uint8_t byte) {
    codeBuffer.push_back(byte);
}

void JITCompiler::emitBytes(const std::vector<uint8_t>& bytes) {
    for (uint8_t b : bytes) {
        codeBuffer.push_back(b);
    }
}

void JITCompiler::emitInt32(int32_t value) {
    emitByte(value & 0xFF);
    emitByte((value >> 8) & 0xFF);
    emitByte((value >> 16) & 0xFF);
    emitByte((value >> 24) & 0xFF);
}

void JITCompiler::emitInt64(int64_t value) {
    for (int i = 0; i < 8; i++) {
        emitByte((value >> (i * 8)) & 0xFF);
    }
}

void JITCompiler::emitPrologue(int stackFrameSize) {
    // push rbp
    emitByte(0x55);

    // mov rbp, rsp
    emitBytes({0x48, 0x89, 0xE5});

    // sub rsp, stackFrameSize (allocate stack space for locals)
    if (stackFrameSize > 0) {
        // Align to 16 bytes for x86-64 ABI
        int alignedSize = ((stackFrameSize + 15) / 16) * 16;

        emitBytes({0x48, 0x81, 0xEC});
        emitInt32(alignedSize);

        // Zero-initialize the stack frame
        // mov rax, 0
        emitMovImm64(X64Register::RAX, 0);

        // Zero out all slots
        int numSlots = alignedSize / 8;
        for (int i = 0; i < numSlots; i++) {
            // mov [rbp - offset], rax
            emitMovToStack((i + 1) * 8, X64Register::RAX);
        }
    }
}

void JITCompiler::emitEpilogue() {
    // mov rsp, rbp
    emitBytes({0x48, 0x89, 0xEC});

    // pop rbp
    emitByte(0x5D);
}

void JITCompiler::emitReturn() {
    // ret
    emitByte(0xC3);
}

void JITCompiler::emitCall(void* targetAddress) {
    // We need to emit a call to an absolute address
    // Since we're generating position-independent code, we'll use:
    // mov rax, address
    // call rax

    // movabs rax, targetAddress
    emitMovImm64(X64Register::RAX, reinterpret_cast<int64_t>(targetAddress));

    // call rax (FF /2)
    emitBytes({0xFF, 0xD0});
}

void JITCompiler::emitMovImm64(X64Register reg, int64_t value) {
    // movabs reg, imm64
    // REX.W + B8+r
    uint8_t rexW = 0x48;  // REX.W prefix for 64-bit
    uint8_t regCode = static_cast<uint8_t>(reg);

    if (regCode >= 8) {
        rexW |= 0x01;  // REX.B for extended registers
        regCode -= 8;
    }

    emitByte(rexW);
    emitByte(0xB8 + regCode);
    emitInt64(value);
}

void JITCompiler::emitAdd(X64Register dest, X64Register src) {
    // add dest, src
    // REX.W + 01 /r
    uint8_t rexW = 0x48;
    uint8_t destCode = static_cast<uint8_t>(dest);
    uint8_t srcCode = static_cast<uint8_t>(src);

    if (srcCode >= 8) {
        rexW |= 0x04;  // REX.R
        srcCode -= 8;
    }
    if (destCode >= 8) {
        rexW |= 0x01;  // REX.B
        destCode -= 8;
    }

    emitByte(rexW);
    emitByte(0x01);
    // ModR/M byte: 11 (register mode) + src<<3 + dest
    emitByte(0xC0 | (srcCode << 3) | destCode);
}

void JITCompiler::emitSub(X64Register dest, X64Register src) {
    // sub dest, src
    // REX.W + 29 /r
    uint8_t rexW = 0x48;
    uint8_t destCode = static_cast<uint8_t>(dest);
    uint8_t srcCode = static_cast<uint8_t>(src);

    if (srcCode >= 8) {
        rexW |= 0x04;
        srcCode -= 8;
    }
    if (destCode >= 8) {
        rexW |= 0x01;
        destCode -= 8;
    }

    emitByte(rexW);
    emitByte(0x29);
    emitByte(0xC0 | (srcCode << 3) | destCode);
}

void JITCompiler::emitMul(X64Register reg) {
    // imul rax, reg (signed multiply: RAX = RAX * reg)
    // REX.W + 0F AF /r
    uint8_t rexW = 0x48;
    uint8_t regCode = static_cast<uint8_t>(reg);

    if (regCode >= 8) {
        rexW |= 0x01;  // REX.B for source register
        regCode -= 8;
    }

    emitByte(rexW);
    emitBytes({0x0F, 0xAF});
    // ModR/M: 11 (register mode) + RAX (000) << 3 + reg
    emitByte(0xC0 | (0 << 3) | regCode);  // RAX is destination (000 in reg field)
}

void JITCompiler::emitDiv(X64Register reg) {
    // idiv reg (signed divide, RAX = RDX:RAX / reg)
    // First clear RDX (sign extend RAX into RDX)
    // cqo (sign extend RAX to RDX:RAX)
    emitBytes({0x48, 0x99});

    // idiv reg
    uint8_t rexW = 0x48;
    uint8_t regCode = static_cast<uint8_t>(reg);

    if (regCode >= 8) {
        rexW |= 0x01;
        regCode -= 8;
    }

    emitByte(rexW);
    emitByte(0xF7);
    emitByte(0xF8 | regCode);  // /7 for IDIV
}

void JITCompiler::emitPush(X64Register reg) {
    // push reg
    uint8_t regCode = static_cast<uint8_t>(reg);

    if (regCode >= 8) {
        emitByte(0x41);  // REX.B
        regCode -= 8;
    }

    emitByte(0x50 + regCode);
}

void JITCompiler::emitPop(X64Register reg) {
    // pop reg
    uint8_t regCode = static_cast<uint8_t>(reg);

    if (regCode >= 8) {
        emitByte(0x41);  // REX.B
        regCode -= 8;
    }

    emitByte(0x58 + regCode);
}

void JITCompiler::emitMovToStack(int offset, X64Register reg) {
    // mov [rbp + offset], reg
    // Note: offset can be positive (above RBP, for parameters) or negative (below RBP, for locals)
    // But we encode it as a signed displacement
    // REX.W + 89 /r
    uint8_t rexW = 0x48;
    uint8_t regCode = static_cast<uint8_t>(reg);

    if (regCode >= 8) {
        rexW |= 0x04;  // REX.R
        regCode -= 8;
    }

    emitByte(rexW);
    emitByte(0x89);  // MOV r/m64, r64

    // The displacement is signed, so:
    // - If offset is -16, we want [rbp + 16] (parameter), displacement = +16
    // - If offset is 8, we want [rbp - 8] (local), displacement = -8
    int8_t disp8;
    if (offset < 0) {
        // Parameter: [rbp + abs(offset)]
        disp8 = static_cast<int8_t>(-offset);
    } else {
        // Local: [rbp - offset]
        disp8 = static_cast<int8_t>(-offset);
    }

    emitByte(0x45 | (regCode << 3));  // ModR/M: 8-bit disp + RBP
    emitByte(static_cast<uint8_t>(disp8));
}

void JITCompiler::emitMovFromStack(X64Register reg, int offset) {
    // mov reg, [rbp + offset]
    // Note: offset can be positive (above RBP, for parameters) or negative (below RBP, for locals)
    // But we encode it as a signed displacement
    // REX.W + 8B /r
    uint8_t rexW = 0x48;
    uint8_t regCode = static_cast<uint8_t>(reg);

    if (regCode >= 8) {
        rexW |= 0x04;  // REX.R
        regCode -= 8;
    }

    emitByte(rexW);
    emitByte(0x8B);  // MOV r64, r/m64

    // The displacement is signed, so:
    // - If offset is -16, we want [rbp + 16] (parameter), displacement = +16
    // - If offset is 8, we want [rbp - 8] (local), displacement = -8
    int8_t disp8;
    if (offset < 0) {
        // Parameter: [rbp + abs(offset)]
        disp8 = static_cast<int8_t>(-offset);
    } else {
        // Local: [rbp - offset]
        disp8 = static_cast<int8_t>(-offset);
    }

    emitByte(0x45 | (regCode << 3));  // ModR/M: 8-bit disp + RBP
    emitByte(static_cast<uint8_t>(disp8));
}

void JITCompiler::emitCmp(X64Register reg1, X64Register reg2) {
    // cmp reg1, reg2
    // REX.W + 39 /r (CMP r/m64, r64)
    uint8_t rexW = 0x48;
    uint8_t reg1Code = static_cast<uint8_t>(reg1);
    uint8_t reg2Code = static_cast<uint8_t>(reg2);

    if (reg2Code >= 8) {
        rexW |= 0x04;  // REX.R
        reg2Code -= 8;
    }
    if (reg1Code >= 8) {
        rexW |= 0x01;  // REX.B
        reg1Code -= 8;
    }

    emitByte(rexW);
    emitByte(0x39);  // CMP
    emitByte(0xC0 | (reg2Code << 3) | reg1Code);
}

void JITCompiler::emitTest(X64Register reg1, X64Register reg2) {
    // test reg1, reg2
    // REX.W + 85 /r
    uint8_t rexW = 0x48;
    uint8_t reg1Code = static_cast<uint8_t>(reg1);
    uint8_t reg2Code = static_cast<uint8_t>(reg2);

    if (reg2Code >= 8) {
        rexW |= 0x04;
        reg2Code -= 8;
    }
    if (reg1Code >= 8) {
        rexW |= 0x01;
        reg1Code -= 8;
    }

    emitByte(rexW);
    emitByte(0x85);  // TEST
    emitByte(0xC0 | (reg2Code << 3) | reg1Code);
}

void JITCompiler::emitJump(int32_t offset) {
    // jmp offset (near jump, 32-bit relative offset)
    // E9 cd
    emitByte(0xE9);
    emitInt32(offset);
}

void JITCompiler::emitJumpIfZero(int32_t offset) {
    // jz/je offset (jump if zero/equal)
    // 0F 84 cd
    emitBytes({0x0F, 0x84});
    emitInt32(offset);
}

void JITCompiler::emitJumpIfNotZero(int32_t offset) {
    // jnz/jne offset (jump if not zero/not equal)
    // 0F 85 cd
    emitBytes({0x0F, 0x85});
    emitInt32(offset);
}

void JITCompiler::emitSetLess(X64Register dest) {
    // setl dest (set byte if less)
    // 0F 9C /0
    uint8_t regCode = static_cast<uint8_t>(dest);

    if (regCode >= 8) {
        emitByte(0x41);  // REX for extended register
        regCode -= 8;
    }

    emitBytes({0x0F, 0x9C});
    emitByte(0xC0 | regCode);
}

void JITCompiler::emitSetGreater(X64Register dest) {
    // setg dest (set byte if greater)
    // 0F 9F /0
    uint8_t regCode = static_cast<uint8_t>(dest);

    if (regCode >= 8) {
        emitByte(0x41);
        regCode -= 8;
    }

    emitBytes({0x0F, 0x9F});
    emitByte(0xC0 | regCode);
}

void JITCompiler::emitSetLessEqual(X64Register dest) {
    // setle dest (set byte if less or equal)
    // 0F 9E /0
    uint8_t regCode = static_cast<uint8_t>(dest);

    if (regCode >= 8) {
        emitByte(0x41);
        regCode -= 8;
    }

    emitBytes({0x0F, 0x9E});
    emitByte(0xC0 | regCode);
}

void JITCompiler::emitSetGreaterEqual(X64Register dest) {
    // setge dest (set byte if greater or equal)
    // 0F 9D /0
    uint8_t regCode = static_cast<uint8_t>(dest);

    if (regCode >= 8) {
        emitByte(0x41);
        regCode -= 8;
    }

    emitBytes({0x0F, 0x9D});
    emitByte(0xC0 | regCode);
}

void JITCompiler::emitSetEqual(X64Register dest) {
    // sete dest (set byte if equal)
    // 0F 94 /0
    uint8_t regCode = static_cast<uint8_t>(dest);

    if (regCode >= 8) {
        emitByte(0x41);
        regCode -= 8;
    }

    emitBytes({0x0F, 0x94});
    emitByte(0xC0 | regCode);
}

void JITCompiler::emitSetNotEqual(X64Register dest) {
    // setne dest (set byte if not equal)
    // 0F 95 /0
    uint8_t regCode = static_cast<uint8_t>(dest);

    if (regCode >= 8) {
        emitByte(0x41);
        regCode -= 8;
    }

    emitBytes({0x0F, 0x95});
    emitByte(0xC0 | regCode);
}

bool JITCompiler::compileChunk(const BytecodeChunk& chunk, int paramCount, size_t startIndex, size_t endIndex) {
    // Enhanced compilation with support for variables and control flow
    std::vector<X64Register> registerStack;
    jitStack.clear();
    variableTypes.clear();

    std::vector<X64Register> availableRegs = {
        X64Register::RBX, X64Register::RCX, X64Register::RDX,
        X64Register::RSI, X64Register::RDI, X64Register::R8,
        X64Register::R9, X64Register::R10, X64Register::R11
    };
    int regIndex = 0;

    // Map local variable indices to stack offsets (in bytes from RBP)
    std::unordered_map<int, int> localOffsets;
    std::unordered_map<int, int> globalOffsets;
    int maxLocalIndex = -1;
    int maxGlobalIndex = -1;

    // Track jump locations for patching
    std::unordered_map<size_t, size_t> instructionOffsets;
    std::vector<std::tuple<size_t, size_t, bool>> jumpsToPath;

    const std::vector<Instruction>& code = chunk.code;

    if (endIndex == SIZE_MAX || endIndex > code.size()) {
        endIndex = code.size();
    }

    // First pass: scan for local and global variables to determine stack frame size
    for (size_t i = startIndex; i < endIndex; i++) {
        const Instruction& instr = code[i];
        if (instr.opcode == OpCode::LOAD_LOCAL || instr.opcode == OpCode::STORE_LOCAL) {
            int localIndex = std::get<int>(instr.operand);
            if (localIndex > maxLocalIndex) maxLocalIndex = localIndex;
        }
        if (instr.opcode == OpCode::LOAD_GLOBAL || instr.opcode == OpCode::STORE_GLOBAL) {
            int globalIndex = std::get<int>(instr.operand);
            if (globalIndex > maxGlobalIndex) maxGlobalIndex = globalIndex;
        }
    }
    
    const int CALL_FRAME_BASE = 16;
    for (int i = 0; i <= maxLocalIndex; i++) {
        if (i < paramCount) {
            localOffsets[i] = -(CALL_FRAME_BASE + i * 8);
        } else {
            localOffsets[i] = (i - paramCount + 1) * 8;
        }
    }
    for (int i = 0; i <= maxGlobalIndex; i++) {
        int numActualLocals = std::max(0, maxLocalIndex - paramCount + 1);
        globalOffsets[i] = (numActualLocals + i + 1) * 8;
    }

    // Second pass: compile instructions
    for (size_t i = startIndex; i < endIndex; i++) {
        const Instruction& instr = code[i];
        OpCode op = instr.opcode;
        instructionOffsets[i] = codeBuffer.size();

        switch (op) {
            case OpCode::PUSH_INT: {
                int64_t value = std::get<int>(instr.operand);
                X64Register reg = availableRegs[regIndex++ % availableRegs.size()];
                emitMovImm64(reg, value);
                registerStack.push_back(reg);
                jitStack.push_back(JITType::INT);
                break;
            }

            case OpCode::PUSH_STRING: {
                std::string value = std::get<std::string>(instr.operand);
                char* str = new char[value.length() + 1];
                strcpy(str, value.c_str());
                
                X64Register reg = availableRegs[regIndex++ % availableRegs.size()];
                emitMovImm64(reg, reinterpret_cast<int64_t>(str));
                registerStack.push_back(reg);
                jitStack.push_back(JITType::STRING);
                break;
            }

             case OpCode::PUSH_BOOL: {
                bool value = std::get<bool>(instr.operand);
                X64Register reg = availableRegs[regIndex++ % availableRegs.size()];
                emitMovImm64(reg, value ? 1 : 0);
                registerStack.push_back(reg);
                jitStack.push_back(JITType::BOOL);
                break;
            }

            case OpCode::PUSH_NIL: {
                X64Register reg = availableRegs[regIndex++ % availableRegs.size()];
                emitMovImm64(reg, 0);
                registerStack.push_back(reg);
                jitStack.push_back(JITType::NIL);
                break;
            }

            case OpCode::ADD:
            case OpCode::SUB:
            case OpCode::MUL:
            case OpCode::DIV: {
                if (registerStack.size() < 2) return false;
                jitStack.pop_back(); jitStack.pop_back();

                X64Register right = registerStack.back(); registerStack.pop_back();
                X64Register left = registerStack.back();
                
                if (op == OpCode::ADD) emitAdd(left, right);
                else if (op == OpCode::SUB) emitSub(left, right);
                else if (op == OpCode::MUL) {
                    emitMovImm64(X64Register::RAX, 0); emitAdd(X64Register::RAX, left);
                    emitMul(right);
                    registerStack.back() = X64Register::RAX;
                } else { // DIV
                    emitMovImm64(X64Register::RAX, 0); emitAdd(X64Register::RAX, left);
                    emitDiv(right);
                    registerStack.back() = X64Register::RAX;
                }
                jitStack.push_back(JITType::INT);
                break;
            }
            
            case OpCode::LT: case OpCode::GT: case OpCode::LTE:
            case OpCode::GTE: case OpCode::EQ: case OpCode::NEQ: {
                if (registerStack.size() < 2) return false;
                jitStack.pop_back(); jitStack.pop_back();

                X64Register right = registerStack.back(); registerStack.pop_back();
                X64Register left = registerStack.back(); registerStack.pop_back();

                emitCmp(left, right);
                X64Register resultReg = X64Register::RAX;
                emitMovImm64(resultReg, 0);
                if (op == OpCode::LT) emitSetLess(resultReg);
                else if (op == OpCode::GT) emitSetGreater(resultReg);
                else if (op == OpCode::LTE) emitSetLessEqual(resultReg);
                else if (op == OpCode::GTE) emitSetGreaterEqual(resultReg);
                else if (op == OpCode::EQ) emitSetEqual(resultReg);
                else if (op == OpCode::NEQ) emitSetNotEqual(resultReg);

                registerStack.push_back(resultReg);
                jitStack.push_back(JITType::BOOL);
                break;
            }

            case OpCode::STORE_LOCAL: {
                if (registerStack.empty()) return false;
                int localIndex = std::get<int>(instr.operand);
                int offset = localOffsets[localIndex];
                variableTypes[offset] = jitStack.back();
                emitMovToStack(offset, registerStack.back());
                break;
            }

            case OpCode::LOAD_LOCAL: {
                int localIndex = std::get<int>(instr.operand);
                int offset = localOffsets[localIndex];
                X64Register reg = availableRegs[regIndex++ % availableRegs.size()];
                emitMovFromStack(reg, offset);
                registerStack.push_back(reg);
                jitStack.push_back(variableTypes.count(offset) ? variableTypes[offset] : JITType::INT);
                break;
            }
            
            case OpCode::STORE_GLOBAL: {
                if (registerStack.empty()) return false;
                int globalIndex = std::get<int>(instr.operand);
                int offset = globalOffsets[globalIndex];
                variableTypes[offset] = jitStack.back();
                emitMovToStack(offset, registerStack.back());
                break;
            }

            case OpCode::LOAD_GLOBAL: {
                int globalIndex = std::get<int>(instr.operand);
                int offset = globalOffsets[globalIndex];
                X64Register reg = availableRegs[regIndex++ % availableRegs.size()];
                emitMovFromStack(reg, offset);
                registerStack.push_back(reg);
                jitStack.push_back(variableTypes.count(offset) ? variableTypes[offset] : JITType::INT);
                break;
            }

            case OpCode::JUMP: {
                int offset = std::get<int>(instr.operand);
                jumpsToPath.push_back({codeBuffer.size(), i + 1 + offset, offset > 0});
                emitJump(0);
                break;
            }

            case OpCode::JUMP_IF_FALSE: {
                if (registerStack.empty()) return false;
                X64Register condReg = registerStack.back();
                // NOTE: We PEEK here, not POP. The value must remain for the loop body.

                emitTest(condReg, condReg);
                int offset = std::get<int>(instr.operand);
                jumpsToPath.push_back({codeBuffer.size(), i + 1 + offset, offset > 0});
                emitJumpIfZero(0);
                break;
            }

            case OpCode::POP: {
                if ((i + 1 < code.size()) && (code[i + 1].opcode == OpCode::HALT || code[i + 1].opcode == OpCode::RETURN)) {
                    // Keep value for return
                } else {
                    if (!registerStack.empty()) {
                        registerStack.pop_back();
                        jitStack.pop_back();
                    }
                }
                break;
            }
            
            case OpCode::PRINT: {
                if (registerStack.empty() || jitStack.empty()) return false;
                
                X64Register reg = registerStack.back(); registerStack.pop_back();
                JITType type = jitStack.back(); jitStack.pop_back();

                emitMovImm64(X64Register::RDI, 0);
                emitAdd(X64Register::RDI, reg);
                
                if (type == JITType::STRING) {
                    emitCall((void*)print_string);
                } else {
                    emitCall((void*)print_integer);
                }
                break;
            }

            case OpCode::HALT:
            case OpCode::RETURN: {
                 if (!registerStack.empty()) {
                    X64Register resultReg = registerStack.back();
                    if (resultReg != X64Register::RAX) {
                        emitMovImm64(X64Register::RAX, 0);
                        emitAdd(X64Register::RAX, resultReg);
                    }
                } else {
                    emitMovImm64(X64Register::RAX, 0);
                }
                if(op == OpCode::RETURN) {
                    emitEpilogue();
                    emitReturn();
                }
                break;
            }

            default:
                std::cerr << "Unsupported opcode in JIT: " << static_cast<int>(op) << std::endl;
                return false;
        }
    }

    // Third pass: patch all jump instructions
    for (const auto& [jumpLocation, targetBytecodeIndex, isForward] : jumpsToPath) {
        if (instructionOffsets.find(targetBytecodeIndex) == instructionOffsets.end()) {
             // This can happen if a jump targets an instruction that was not compiled (e.g. out of range)
             // For a simple single-pass JIT this might be an error.
            return false;
        }
        size_t targetNativeOffset = instructionOffsets[targetBytecodeIndex];
        bool isCondJump = (codeBuffer[jumpLocation] == 0x0F);
        size_t jumpInstrSize = isCondJump ? 6 : 5;
        int32_t relativeOffset = targetNativeOffset - (jumpLocation + jumpInstrSize);
        
        size_t offsetLocation = jumpLocation + (jumpInstrSize - 4);
        memcpy(&codeBuffer[offsetLocation], &relativeOffset, 4);
    }

    return true;
}

CompiledFunction* JITCompiler::compileFunction(const std::string& name, const BytecodeChunk& chunk) {
    // Look up function info
    const FunctionInfo* funcInfo = chunk.findFunction(name);
    int paramCount = 0;
    int localCount = 0;
    size_t startIndex = 0;
    size_t endIndex = chunk.code.size();

    if (funcInfo) {
        paramCount = funcInfo->paramCount;
        localCount = funcInfo->localCount;
        startIndex = funcInfo->address;

        // Find the end of this function
        // Strategy: Find the last RETURN opcode before the next function starts
        size_t nextFunctionStart = chunk.code.size();

        // Find the next function's start address
        for (const auto& nextFunc : chunk.functions) {
            if (nextFunc.address > startIndex && nextFunc.address < nextFunctionStart) {
                nextFunctionStart = nextFunc.address;
            }
        }

        // Find the last RETURN before the next function
        size_t lastReturn = SIZE_MAX;
        for (size_t i = startIndex; i < nextFunctionStart; i++) {
            if (chunk.code[i].opcode == OpCode::RETURN) {
                lastReturn = i;
            }
        }

        if (lastReturn != SIZE_MAX) {
            endIndex = lastReturn + 1;  // Include the RETURN
        } else {
            // No RETURN found (shouldn't happen for valid functions)
            endIndex = nextFunctionStart;
        }
    }

    codeBuffer.clear();

    std::cout << "  JIT: Compiling function '" << name << "' to native x86-64..." << std::endl;
    if (funcInfo) {
        std::cout << "       Parameters: " << paramCount << ", Locals: " << localCount << std::endl;
        std::cout << "       Bytecode range: [" << startIndex << ", " << endIndex << ")" << std::endl;
    }

    // For recursive functions, we need to add a placeholder address before compilation
    // We'll allocate a large buffer, compile into it, then allocate the right size
    const size_t MAX_FUNCTION_SIZE = 4096;  // Maximum function size
    void* tempMem = allocateExecutableMemory(MAX_FUNCTION_SIZE);
    if (!tempMem) {
        return nullptr;
    }

    // Store temporary address for self/forward references
    void* oldAddress = nullptr;
    if (functionAddresses.find(name) != functionAddresses.end()) {
        oldAddress = functionAddresses[name];
    }
    functionAddresses[name] = tempMem;

    // Calculate stack frame size for actual local variables (not including parameters)
    // Parameters are passed on the stack, so we only need space for locals
    int stackFrameSize = localCount * 8;

    // Emit function prologue with dynamic stack frame size
    emitPrologue(stackFrameSize);

    // Compile the bytecode chunk
    if (!compileChunk(chunk, paramCount, startIndex, endIndex)) {
        std::cout << "  ⚠️  JIT: Failed to compile (falling back to interpreter)" << std::endl;
        // Restore old address or remove placeholder
        if (oldAddress) {
            functionAddresses[name] = oldAddress;
        } else {
            functionAddresses.erase(name);
        }
        freeExecutableMemory(tempMem, MAX_FUNCTION_SIZE);
        return nullptr;
    }

    // Emit function epilogue
    emitEpilogue();
    emitReturn();

    // Get actual code size
    size_t codeSize = codeBuffer.size();

    if (codeSize > MAX_FUNCTION_SIZE) {
        std::cout << "  ⚠️  Function too large (" << codeSize << " > " << MAX_FUNCTION_SIZE << ")" << std::endl;
        if (oldAddress) {
            functionAddresses[name] = oldAddress;
        } else {
            functionAddresses.erase(name);
        }
        freeExecutableMemory(tempMem, MAX_FUNCTION_SIZE);
        return nullptr;
    }

    // Copy generated code to the temporary memory
    memcpy(tempMem, codeBuffer.data(), codeSize);

    // For now, we'll just use the temporary memory (it's larger than needed, but works)
    void* execMem = tempMem;

    // DEBUG: Dump generated machine code
    // std::cout << "  DEBUG: Generated machine code for '" << name << "':" << std::endl;
    // for (size_t i = 0; i < codeSize && i < 256; i++) {
    //     if (i % 16 == 0) std::cout << "  " << std::hex << std::setw(4) << std::setfill('0') << i << ": ";
    //     printf("%02x ", codeBuffer[i]);
    //     if (i % 16 == 15 || i == codeSize - 1) std::cout << std::endl;
    // }
    // std::cout << std::dec << std::endl;

    // Create compiled function entry
    CompiledFunction compiled;
    compiled.code = execMem;
    compiled.codeSize = codeSize;
    compiled.callCount = 0;
    compiled.isJITCompiled = true;

    compiledFunctions[name] = compiled;
    functionAddresses[name] = execMem;  // Store function address for CALL

    std::cout << "  ✓ JIT: Compiled " << codeSize << " bytes of native code" << std::endl;

    return &compiledFunctions[name];
}

bool JITCompiler::compileAllFunctions(const BytecodeChunk& chunk) {
    std::cout << "\nJIT: Compiling all functions in chunk..." << std::endl;
    std::cout << "    Found " << chunk.functions.size() << " function(s)" << std::endl;

    // Compile each function in the chunk
    for (const auto& funcInfo : chunk.functions) {
        CompiledFunction* compiled = compileFunction(funcInfo.name, chunk);
        if (!compiled) {
            std::cout << "  ⚠️  Failed to compile function '" << funcInfo.name << "'" << std::endl;
            return false;
        }
    }

    std::cout << "✓ Successfully compiled all functions!\n" << std::endl;
    return true;
}

CompiledFunction* JITCompiler::getCompiledFunction(const std::string& name) {
    auto it = compiledFunctions.find(name);
    if (it != compiledFunctions.end()) {
        return &it->second;
    }
    return nullptr;
}

bool JITCompiler::shouldJITCompile(int callCount) {
    return callCount >= JIT_THRESHOLD;
}

int64_t JITCompiler::executeNative(CompiledFunction* func) {
    if (!func || !func->code) {
        return 0;
    }

    // Cast to function pointer and call it
    typedef int64_t (*NativeFunc)();
    NativeFunc nativeFunc = reinterpret_cast<NativeFunc>(func->code);

    return nativeFunc();
}

void JITCompiler::compileAndRunToplevel(const BytecodeChunk& chunk) {
    codeBuffer.clear();

    // Scan for max local/global to determine stack size
    int maxLocalIndex = -1;
    int maxGlobalIndex = -1;
    for (const auto& instr : chunk.code) {
        if (instr.opcode == OpCode::LOAD_LOCAL || instr.opcode == OpCode::STORE_LOCAL) {
            int localIndex = std::get<int>(instr.operand);
            if (localIndex > maxLocalIndex) maxLocalIndex = localIndex;
        }
        if (instr.opcode == OpCode::LOAD_GLOBAL || instr.opcode == OpCode::STORE_GLOBAL) {
            int globalIndex = std::get<int>(instr.operand);
            if (globalIndex > maxGlobalIndex) maxGlobalIndex = globalIndex;
        }
    }
    int stackFrameSize = (maxLocalIndex + 1 + maxGlobalIndex + 1) * 8;
    
    emitPrologue(stackFrameSize);
    if (!compileChunk(chunk, 0)) { // 0 params for top-level
        std::cerr << "JIT compilation of top-level code failed." << std::endl;
        return;
    }
    emitEpilogue();
    emitReturn();

    void* mem = allocateExecutableMemory(codeBuffer.size());
    if (!mem) return;
    
    memcpy(mem, codeBuffer.data(), codeBuffer.size());

    CompiledFunction func = {mem, codeBuffer.size(), 1, true};
    executeNative(&func);

    freeExecutableMemory(mem, codeBuffer.size());
}

void JITCompiler::printJITStats() {
    std::cout << "\n=== JIT COMPILATION STATISTICS ===" << std::endl;
    std::cout << "Total functions JIT compiled: " << compiledFunctions.size() << std::endl;

    for (const auto& pair : compiledFunctions) {
        std::cout << "  • " << pair.first << ": "
                  << pair.second.codeSize << " bytes native code" << std::endl;
    }
    std::cout << "===================================" << std::endl;
}
