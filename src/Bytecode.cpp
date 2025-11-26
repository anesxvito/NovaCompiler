#include "../include/Bytecode.h"
#include <iostream>
#include <iomanip>

std::string opcodeToString(OpCode opcode) {
    switch (opcode) {
        case OpCode::PUSH_INT: return "PUSH_INT";
        case OpCode::PUSH_FLOAT: return "PUSH_FLOAT";
        case OpCode::PUSH_STRING: return "PUSH_STRING";
        case OpCode::PUSH_BOOL: return "PUSH_BOOL";
        case OpCode::PUSH_NIL: return "PUSH_NIL";
        case OpCode::POP: return "POP";
        case OpCode::DUP: return "DUP";
        case OpCode::ADD: return "ADD";
        case OpCode::SUB: return "SUB";
        case OpCode::MUL: return "MUL";
        case OpCode::DIV: return "DIV";
        case OpCode::MOD: return "MOD";
        case OpCode::NEG: return "NEG";
        case OpCode::EQ: return "EQ";
        case OpCode::NEQ: return "NEQ";
        case OpCode::LT: return "LT";
        case OpCode::GT: return "GT";
        case OpCode::LTE: return "LTE";
        case OpCode::GTE: return "GTE";
        case OpCode::AND: return "AND";
        case OpCode::OR: return "OR";
        case OpCode::NOT: return "NOT";
        case OpCode::LOAD_LOCAL: return "LOAD_LOCAL";
        case OpCode::STORE_LOCAL: return "STORE_LOCAL";
        case OpCode::LOAD_GLOBAL: return "LOAD_GLOBAL";
        case OpCode::STORE_GLOBAL: return "STORE_GLOBAL";
        case OpCode::JUMP: return "JUMP";
        case OpCode::JUMP_IF_FALSE: return "JUMP_IF_FALSE";
        case OpCode::JUMP_IF_TRUE: return "JUMP_IF_TRUE";
        case OpCode::CALL: return "CALL";
        case OpCode::RETURN: return "RETURN";
        case OpCode::MAKE_CLOSURE: return "MAKE_CLOSURE";
        case OpCode::CALL_CLOSURE: return "CALL_CLOSURE";
        case OpCode::GET_CAPTURED: return "GET_CAPTURED";
        case OpCode::SET_CAPTURED: return "SET_CAPTURED";
        case OpCode::ALLOC_STRUCT: return "ALLOC_STRUCT";
        case OpCode::GET_FIELD: return "GET_FIELD";
        case OpCode::SET_FIELD: return "SET_FIELD";
        case OpCode::ALLOC_ARRAY: return "ALLOC_ARRAY";
        case OpCode::ARRAY_GET: return "ARRAY_GET";
        case OpCode::ARRAY_SET: return "ARRAY_SET";
        case OpCode::ARRAY_LENGTH: return "ARRAY_LENGTH";
        case OpCode::ARRAY_PUSH: return "ARRAY_PUSH";
        case OpCode::ARRAY_POP: return "ARRAY_POP";
        case OpCode::STRING_LENGTH: return "STRING_LENGTH";
        case OpCode::STRING_SUBSTRING: return "STRING_SUBSTRING";
        case OpCode::PRINT: return "PRINT";
        case OpCode::ABS: return "ABS";
        case OpCode::MAX: return "MAX";
        case OpCode::MIN: return "MIN";
        case OpCode::PARSE_INT: return "PARSE_INT";
        case OpCode::TO_STRING: return "TO_STRING";
        case OpCode::TO_UPPER: return "TO_UPPER";
        case OpCode::TO_LOWER: return "TO_LOWER";
        case OpCode::HALT: return "HALT";
        default: return "UNKNOWN";
    }
}

void BytecodeChunk::disassemble(const std::string& name) const {
    std::cout << "=== " << name << " ===" << std::endl;

    for (size_t i = 0; i < code.size(); i++) {
        std::cout << std::setw(4) << std::setfill('0') << i << " ";
        std::cout << std::setw(20) << std::left << std::setfill(' ')
                  << opcodeToString(code[i].opcode);

        if (std::holds_alternative<int>(code[i].operand) && std::get<int>(code[i].operand) != 0) {
            std::cout << " " << std::get<int>(code[i].operand);
        } else if (std::holds_alternative<double>(code[i].operand)) {
            std::cout << " " << std::get<double>(code[i].operand);
        } else if (std::holds_alternative<std::string>(code[i].operand)) {
            std::cout << " '" << std::get<std::string>(code[i].operand) << "'";
        } else if (std::holds_alternative<bool>(code[i].operand)) {
            std::cout << " " << (std::get<bool>(code[i].operand) ? "true" : "false");
        }

        std::cout << std::endl;
    }

    std::cout << std::endl;
}

void BytecodeChunk::disassembleInstruction(int offset) const {
    std::cout << std::setw(4) << std::setfill('0') << offset << " ";
    std::cout << std::setw(20) << std::left << std::setfill(' ')
                << opcodeToString(code[offset].opcode);

    if (std::holds_alternative<int>(code[offset].operand) && std::get<int>(code[offset].operand) != 0) {
        std::cout << " " << std::get<int>(code[offset].operand);
    } else if (std::holds_alternative<double>(code[offset].operand)) {
        std::cout << " " << std::get<double>(code[offset].operand);
    } else if (std::holds_alternative<std::string>(code[offset].operand)) {
        std::cout << " '" << std::get<std::string>(code[offset].operand) << "'";
    } else if (std::holds_alternative<bool>(code[offset].operand)) {
        std::cout << " " << (std::get<bool>(code[offset].operand) ? "true" : "false");
    }

    std::cout << std::endl;
}
