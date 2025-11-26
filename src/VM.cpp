#include "../include/VM.h"
#include <iostream>
#include <cmath>
#include <algorithm>

VirtualMachine::VirtualMachine(const BytecodeChunk& chunk) : chunk(chunk) {
    globals.resize(100); // Pre-allocate global space
}

void VirtualMachine::push(const Value& value) {
    stack.push_back(value);
}

VirtualMachine::Value VirtualMachine::pop() {
    if (stack.empty()) {
        runtimeError("Stack underflow");
        return nullptr;
    }
    Value value = stack.back();
    stack.pop_back();
    return value;
}

VirtualMachine::Value VirtualMachine::peek(int distance) const {
    if (stack.size() <= distance) {
        return nullptr;
    }
    return stack[stack.size() - 1 - distance];
}

bool VirtualMachine::isTruthy(const Value& value) {
    if (std::holds_alternative<std::nullptr_t>(value)) return false;
    if (std::holds_alternative<bool>(value)) return std::get<bool>(value);
    if (std::holds_alternative<int64_t>(value)) return std::get<int64_t>(value) != 0;
    return true;
}

std::string VirtualMachine::valueToString(const Value& value) {
    if (std::holds_alternative<int64_t>(value)) {
        return std::to_string(std::get<int64_t>(value));
    } else if (std::holds_alternative<double>(value)) {
        return std::to_string(std::get<double>(value));
    } else if (std::holds_alternative<std::string>(value)) {
        return std::get<std::string>(value);
    } else if (std::holds_alternative<bool>(value)) {
        return std::get<bool>(value) ? "true" : "false";
    } else if (std::holds_alternative<StructInstance>(value)) {
        auto instance = std::get<StructInstance>(value);
        std::string result = "{ ";
        bool first = true;
        for (const auto& [fieldName, fieldValue] : instance->fields) {
            if (!first) result += ", ";
            first = false;
            result += fieldName + ": ";
            // Recursively convert field value to string
            result += valueToString(fieldValue);
        }
        result += " }";
        return result;
    } else if (std::holds_alternative<ArrayInstance>(value)) {
        auto array = std::get<ArrayInstance>(value);
        std::string result = "[";
        bool first = true;
        for (const auto& elem : array->elements) {
            if (!first) result += ", ";
            first = false;
            // Recursively convert element to string
            result += valueToString(elem);
        }
        result += "]";
        return result;
    } else if (std::holds_alternative<Closure>(value)) {
        auto closure = std::get<Closure>(value);
        return "<closure:" + closure->functionName + ">";
    } else {
        return "nil";
    }
}

void VirtualMachine::runtimeError(const std::string& message) {
    errors.push_back("Runtime error: " + message);
}

void VirtualMachine::addOp() {
    Value b = pop();
    Value a = pop();

    if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b)) {
        push(std::get<int64_t>(a) + std::get<int64_t>(b));
    } else if (std::holds_alternative<double>(a) || std::holds_alternative<double>(b)) {
        double aVal = std::holds_alternative<double>(a) ? std::get<double>(a) : std::get<int64_t>(a);
        double bVal = std::holds_alternative<double>(b) ? std::get<double>(b) : std::get<int64_t>(b);
        push(aVal + bVal);
    } else if (std::holds_alternative<std::string>(a) || std::holds_alternative<std::string>(b)) {
        push(valueToString(a) + valueToString(b));
    } else {
        runtimeError("Invalid operands for addition");
    }
}

void VirtualMachine::subOp() {
    Value b = pop();
    Value a = pop();

    if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b)) {
        push(std::get<int64_t>(a) - std::get<int64_t>(b));
    } else {
        double aVal = std::holds_alternative<double>(a) ? std::get<double>(a) : std::get<int64_t>(a);
        double bVal = std::holds_alternative<double>(b) ? std::get<double>(b) : std::get<int64_t>(b);
        push(aVal - bVal);
    }
}

void VirtualMachine::mulOp() {
    Value b = pop();
    Value a = pop();

    if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b)) {
        push(std::get<int64_t>(a) * std::get<int64_t>(b));
    } else {
        double aVal = std::holds_alternative<double>(a) ? std::get<double>(a) : std::get<int64_t>(a);
        double bVal = std::holds_alternative<double>(b) ? std::get<double>(b) : std::get<int64_t>(b);
        push(aVal * bVal);
    }
}

void VirtualMachine::divOp() {
    Value b = pop();
    Value a = pop();

    if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b)) {
        int64_t bVal = std::get<int64_t>(b);
        if (bVal == 0) {
            runtimeError("Division by zero");
            push(0);
            return;
        }
        push(std::get<int64_t>(a) / bVal);
    } else {
        double aVal = std::holds_alternative<double>(a) ? std::get<double>(a) : std::get<int64_t>(a);
        double bVal = std::holds_alternative<double>(b) ? std::get<double>(b) : std::get<int64_t>(b);
        if (bVal == 0.0) {
            runtimeError("Division by zero");
            push(0.0);
            return;
        }
        push(aVal / bVal);
    }
}

void VirtualMachine::modOp() {
    Value b = pop();
    Value a = pop();

    if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b)) {
        int64_t bVal = std::get<int64_t>(b);
        if (bVal == 0) {
            runtimeError("Modulo by zero");
            push(0);
            return;
        }
        push(std::get<int64_t>(a) % bVal);
    } else {
        runtimeError("Modulo requires integer operands");
    }
}

void VirtualMachine::negOp() {
    Value a = pop();

    if (std::holds_alternative<int64_t>(a)) {
        push(-std::get<int64_t>(a));
    } else if (std::holds_alternative<double>(a)) {
        push(-std::get<double>(a));
    } else {
        runtimeError("Invalid operand for negation");
    }
}

void VirtualMachine::eqOp() {
    Value b = pop();
    Value a = pop();
    push(a == b);
}

void VirtualMachine::neqOp() {
    Value b = pop();
    Value a = pop();
    push(a != b);
}

void VirtualMachine::ltOp() {
    Value b = pop();
    Value a = pop();

    if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b)) {
        push(std::get<int64_t>(a) < std::get<int64_t>(b));
    } else {
        double aVal = std::holds_alternative<double>(a) ? std::get<double>(a) : std::get<int64_t>(a);
        double bVal = std::holds_alternative<double>(b) ? std::get<double>(b) : std::get<int64_t>(b);
        push(aVal < bVal);
    }
}

void VirtualMachine::gtOp() {
    Value b = pop();
    Value a = pop();

    if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b)) {
        push(std::get<int64_t>(a) > std::get<int64_t>(b));
    } else {
        double aVal = std::holds_alternative<double>(a) ? std::get<double>(a) : std::get<int64_t>(a);
        double bVal = std::holds_alternative<double>(b) ? std::get<double>(b) : std::get<int64_t>(b);
        push(aVal > bVal);
    }
}

void VirtualMachine::lteOp() {
    Value b = pop();
    Value a = pop();

    if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b)) {
        push(std::get<int64_t>(a) <= std::get<int64_t>(b));
    } else {
        double aVal = std::holds_alternative<double>(a) ? std::get<double>(a) : std::get<int64_t>(a);
        double bVal = std::holds_alternative<double>(b) ? std::get<double>(b) : std::get<int64_t>(b);
        push(aVal <= bVal);
    }
}

void VirtualMachine::gteOp() {
    Value b = pop();
    Value a = pop();

    if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b)) {
        push(std::get<int64_t>(a) >= std::get<int64_t>(b));
    } else {
        double aVal = std::holds_alternative<double>(a) ? std::get<double>(a) : std::get<int64_t>(a);
        double bVal = std::holds_alternative<double>(b) ? std::get<double>(b) : std::get<int64_t>(b);
        push(aVal >= bVal);
    }
}

void VirtualMachine::andOp() {
    Value b = pop();
    Value a = pop();
    push(isTruthy(a) && isTruthy(b));
}

void VirtualMachine::orOp() {
    Value b = pop();
    Value a = pop();
    push(isTruthy(a) || isTruthy(b));
}

void VirtualMachine::notOp() {
    Value a = pop();
    push(!isTruthy(a));
}

void VirtualMachine::executeInstruction() {
    const Instruction& instr = chunk.code[ip++];

    switch (instr.opcode) {
        case OpCode::PUSH_INT:
            push(static_cast<int64_t>(std::get<int>(instr.operand)));
            break;

        case OpCode::PUSH_FLOAT:
            push(std::get<double>(instr.operand));
            break;

        case OpCode::PUSH_STRING:
            push(std::get<std::string>(instr.operand));
            break;

        case OpCode::PUSH_BOOL:
            push(std::get<bool>(instr.operand));
            break;

        case OpCode::PUSH_NIL:
            push(nullptr);
            break;

        case OpCode::POP:
            pop();
            break;

        case OpCode::DUP: {
            Value top = peek();
            push(top);
            break;
        }

        case OpCode::ADD: addOp(); break;
        case OpCode::SUB: subOp(); break;
        case OpCode::MUL: mulOp(); break;
        case OpCode::DIV: divOp(); break;
        case OpCode::MOD: modOp(); break;
        case OpCode::NEG: negOp(); break;

        case OpCode::EQ: eqOp(); break;
        case OpCode::NEQ: neqOp(); break;
        case OpCode::LT: ltOp(); break;
        case OpCode::GT: gtOp(); break;
        case OpCode::LTE: lteOp(); break;
        case OpCode::GTE: gteOp(); break;

        case OpCode::AND: andOp(); break;
        case OpCode::OR: orOp(); break;
        case OpCode::NOT: notOp(); break;

        case OpCode::LOAD_LOCAL: {
            int index = std::get<int>(instr.operand);

            // Calculate actual stack position (frame-relative)
            int actualIndex = index;
            if (!callStack.empty()) {
                actualIndex = callStack.back().stackBase + index;
            }

            if (actualIndex < stack.size()) {
                push(stack[actualIndex]);
            } else {
                runtimeError("Invalid local variable index");
            }
            break;
        }

        case OpCode::STORE_LOCAL: {
            int index = std::get<int>(instr.operand);
            Value value = peek();

            // Calculate actual stack position (frame-relative)
            int actualIndex = index;
            if (!callStack.empty()) {
                actualIndex = callStack.back().stackBase + index;
            }

            if (actualIndex < stack.size()) {
                stack[actualIndex] = value;
            } else {
                runtimeError("Invalid local variable index");
            }
            break;
        }

        case OpCode::LOAD_GLOBAL: {
            int index = std::get<int>(instr.operand);
            if (index < globals.size()) {
                push(globals[index]);
            } else {
                runtimeError("Invalid global variable index");
            }
            break;
        }

        case OpCode::STORE_GLOBAL: {
            int index = std::get<int>(instr.operand);
            Value value = peek();
            if (index < globals.size()) {
                globals[index] = value;
            } else {
                runtimeError("Invalid global variable index");
            }
            break;
        }

        case OpCode::JUMP: {
            int offset = std::get<int>(instr.operand);
            ip += offset;
            break;
        }

        case OpCode::JUMP_IF_FALSE: {
            Value condition = pop();
            if (!isTruthy(condition)) {
                int offset = std::get<int>(instr.operand);
                ip += offset;
            }
            break;
        }

        case OpCode::JUMP_IF_TRUE: {
            Value condition = pop();
            if (isTruthy(condition)) {
                int offset = std::get<int>(instr.operand);
                ip += offset;
            }
            break;
        }

        case OpCode::PRINT: {
            Value value = pop();
            std::cout << valueToString(value) << std::endl;
            break;
        }

        // Math built-in functions
        case OpCode::ABS: {
            Value val = pop();
            if (std::holds_alternative<int64_t>(val)) {
                int64_t n = std::get<int64_t>(val);
                push(n < 0 ? -n : n);
            } else {
                runtimeError("abs() requires integer argument");
            }
            break;
        }

        case OpCode::MAX: {
            Value b = pop();
            Value a = pop();
            if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b)) {
                int64_t x = std::get<int64_t>(a);
                int64_t y = std::get<int64_t>(b);
                push(x > y ? x : y);
            } else {
                runtimeError("max() requires two integer arguments");
            }
            break;
        }

        case OpCode::MIN: {
            Value b = pop();
            Value a = pop();
            if (std::holds_alternative<int64_t>(a) && std::holds_alternative<int64_t>(b)) {
                int64_t x = std::get<int64_t>(a);
                int64_t y = std::get<int64_t>(b);
                push(x < y ? x : y);
            } else {
                runtimeError("min() requires two integer arguments");
            }
            break;
        }

        // String conversion functions
        case OpCode::PARSE_INT: {
            Value val = pop();
            if (std::holds_alternative<std::string>(val)) {
                std::string str = std::get<std::string>(val);
                try {
                    int64_t result = std::stoll(str);
                    push(result);
                } catch (...) {
                    runtimeError("parseInt() failed to parse '" + str + "'");
                }
            } else {
                runtimeError("parseInt() requires string argument");
            }
            break;
        }

        case OpCode::TO_STRING: {
            Value val = pop();
            if (std::holds_alternative<int64_t>(val)) {
                int64_t n = std::get<int64_t>(val);
                push(std::to_string(n));
            } else {
                runtimeError("toString() requires integer argument");
            }
            break;
        }

        // String manipulation functions
        case OpCode::TO_UPPER: {
            Value val = pop();
            if (std::holds_alternative<std::string>(val)) {
                std::string str = std::get<std::string>(val);
                for (char& c : str) {
                    c = std::toupper(c);
                }
                push(str);
            } else {
                runtimeError("toUpper() requires string argument");
            }
            break;
        }

        case OpCode::TO_LOWER: {
            Value val = pop();
            if (std::holds_alternative<std::string>(val)) {
                std::string str = std::get<std::string>(val);
                for (char& c : str) {
                    c = std::tolower(c);
                }
                push(str);
            } else {
                runtimeError("toLower() requires string argument");
            }
            break;
        }

        case OpCode::CALL: {
            // Get function name from operand
            std::string funcName = std::get<std::string>(instr.operand);

            // Look up function in function table
            const FunctionInfo* funcInfo = chunk.findFunction(funcName);
            if (!funcInfo) {
                runtimeError("Undefined function '" + funcName + "'");
                break;
            }

            // Create call frame
            CallFrame frame;
            frame.returnAddress = ip;  // ip already points to next instruction (incremented during fetch)
            frame.stackBase = stack.size() - funcInfo->paramCount;  // Parameters are already on stack
            frame.functionName = funcName;
            callStack.push_back(frame);

            // Jump to function start
            ip = funcInfo->address;
            break;
        }

        case OpCode::RETURN: {
            // Get return value from top of stack
            Value returnValue = nullptr;
            if (!stack.empty()) {
                returnValue = pop();
            }

            // Pop call frame
            if (callStack.empty()) {
                // Top-level return - halt execution
                ip = chunk.code.size();
                break;
            }

            CallFrame frame = callStack.back();
            callStack.pop_back();

            // Restore stack (pop locals and parameters)
            while (stack.size() > frame.stackBase) {
                stack.pop_back();
            }

            // Push return value
            push(returnValue);

            // Return to caller
            ip = frame.returnAddress;
            break;
        }

        case OpCode::ALLOC_STRUCT: {
            std::string structName = std::get<std::string>(instr.operand);

            // Find struct metadata
            const StructInfo* structInfo = chunk.findStruct(structName);
            if (!structInfo) {
                runtimeError("Undefined struct type: " + structName);
                return;
            }

            // Allocate new struct instance
            auto instance = std::make_shared<StructInstanceImpl>();

            // Initialize all fields to nullptr
            for (const auto& fieldName : structInfo->fieldNames) {
                instance->fields[fieldName] = nullptr;
            }

            // Push struct instance onto stack
            push(instance);
            break;
        }

        case OpCode::GET_FIELD: {
            std::string fieldName = std::get<std::string>(instr.operand);

            // Pop struct instance from stack
            Value structVal = pop();

            if (!std::holds_alternative<StructInstance>(structVal)) {
                runtimeError("GET_FIELD requires struct instance");
                return;
            }

            auto instance = std::get<StructInstance>(structVal);

            // Get field value
            auto it = instance->fields.find(fieldName);
            if (it == instance->fields.end()) {
                runtimeError("Undefined field: " + fieldName);
                return;
            }

            // Push field value directly (already a VM Value)
            push(it->second);
            break;
        }

        case OpCode::SET_FIELD: {
            std::string fieldName = std::get<std::string>(instr.operand);

            // Stack: [struct_instance, value]
            Value value = pop();
            Value structVal = pop();

            if (!std::holds_alternative<StructInstance>(structVal)) {
                runtimeError("SET_FIELD requires struct instance");
                return;
            }

            auto instance = std::get<StructInstance>(structVal);

            // Set field value directly (already a VM Value, supports nested structs!)
            instance->fields[fieldName] = value;

            // Push struct instance back (for chaining)
            push(structVal);
            break;
        }

        case OpCode::ALLOC_ARRAY: {
            // Operand is the size of the array
            int size = std::get<int>(instr.operand);

            // Allocate new array instance
            auto array = std::make_shared<ArrayInstanceImpl>();
            array->elements.resize(size, nullptr);  // Initialize with nil

            // Push array onto stack
            push(array);
            break;
        }

        case OpCode::ARRAY_GET: {
            // Stack: [array, index]
            Value indexVal = pop();
            Value arrayVal = pop();

            if (!std::holds_alternative<ArrayInstance>(arrayVal)) {
                runtimeError("ARRAY_GET requires array instance");
                return;
            }

            if (!std::holds_alternative<int64_t>(indexVal)) {
                runtimeError("Array index must be an integer");
                return;
            }

            auto array = std::get<ArrayInstance>(arrayVal);
            int64_t index = std::get<int64_t>(indexVal);

            if (index < 0 || index >= static_cast<int64_t>(array->elements.size())) {
                runtimeError("Array index out of bounds");
                return;
            }

            // Push element value
            push(array->elements[index]);
            break;
        }

        case OpCode::ARRAY_SET: {
            // Stack: [array, index, value]
            Value value = pop();
            Value indexVal = pop();
            Value arrayVal = pop();

            if (!std::holds_alternative<ArrayInstance>(arrayVal)) {
                runtimeError("ARRAY_SET requires array instance");
                return;
            }

            if (!std::holds_alternative<int64_t>(indexVal)) {
                runtimeError("Array index must be an integer");
                return;
            }

            auto array = std::get<ArrayInstance>(arrayVal);
            int64_t index = std::get<int64_t>(indexVal);

            if (index < 0 || index >= static_cast<int64_t>(array->elements.size())) {
                runtimeError("Array index out of bounds");
                return;
            }

            // Set element value
            array->elements[index] = value;

            // Push array back (for chaining)
            push(arrayVal);
            break;
        }

        case OpCode::ARRAY_LENGTH: {
            // Pop array or string from stack
            Value val = pop();

            if (std::holds_alternative<ArrayInstance>(val)) {
                auto array = std::get<ArrayInstance>(val);
                push(static_cast<int64_t>(array->elements.size()));
            } else if (std::holds_alternative<std::string>(val)) {
                std::string str = std::get<std::string>(val);
                push(static_cast<int64_t>(str.length()));
            } else {
                runtimeError("length() requires array or string");
                return;
            }
            break;
        }

        case OpCode::ARRAY_PUSH: {
            // Stack: [array, value]
            Value value = pop();
            Value arrayVal = pop();

            if (!std::holds_alternative<ArrayInstance>(arrayVal)) {
                runtimeError("ARRAY_PUSH requires array instance");
                return;
            }

            auto array = std::get<ArrayInstance>(arrayVal);
            array->elements.push_back(value);

            // Push nil (push returns nothing)
            push(nullptr);
            break;
        }

        case OpCode::ARRAY_POP: {
            // Pop array from stack
            Value arrayVal = pop();

            if (!std::holds_alternative<ArrayInstance>(arrayVal)) {
                runtimeError("ARRAY_POP requires array instance");
                return;
            }

            auto array = std::get<ArrayInstance>(arrayVal);

            if (array->elements.empty()) {
                runtimeError("Cannot pop from empty array");
                return;
            }

            // Get last element and remove it
            Value lastElement = array->elements.back();
            array->elements.pop_back();

            // Push the popped value
            push(lastElement);
            break;
        }

        case OpCode::STRING_LENGTH: {
            // Pop string from stack
            Value strVal = pop();

            if (!std::holds_alternative<std::string>(strVal)) {
                runtimeError("STRING_LENGTH requires string");
                return;
            }

            std::string str = std::get<std::string>(strVal);

            // Push length as integer
            push(static_cast<int64_t>(str.length()));
            break;
        }


        case OpCode::MAKE_CLOSURE: {
            // Get function name from operand
            std::string funcName = std::get<std::string>(instr.operand);

            // Look up function in function table
            const FunctionInfo* funcInfo = chunk.findFunction(funcName);
            if (!funcInfo) {
                runtimeError("Undefined function '" + funcName + "'");
                break;
            }

            // Create a closure object
            auto closure = std::make_shared<ClosureImpl>();
            closure->functionAddress = funcInfo->address;
            closure->paramCount = funcInfo->paramCount;
            closure->functionName = funcName;

            // TODO: Capture variables from current scope
            // For now, we create a simple closure without captured variables

            // Push closure onto stack
            push(closure);
            break;
        }

        case OpCode::CALL_CLOSURE: {
            int argCount = std::get<int>(instr.operand);

            // Closure is under the arguments on the stack
            Value closureVal = peek(argCount);

            if (!std::holds_alternative<Closure>(closureVal)) {
                runtimeError("CALL_CLOSURE requires a closure object");
                break;
            }

            auto closure = std::get<Closure>(closureVal);

            if (argCount != closure->paramCount) {
                runtimeError("Expected " + std::to_string(closure->paramCount) +
                             " arguments but got " + std::to_string(argCount));
                break;
            }

            // Create call frame
            CallFrame frame;
            frame.returnAddress = ip;
            frame.stackBase = stack.size() - argCount;
            frame.functionName = closure->functionName;
            frame.closure = closure;
            callStack.push_back(frame);

            // Jump to function start
            ip = closure->functionAddress;
            break;
        }

        case OpCode::HALT:
            ip = chunk.code.size();
            break;

        default:
            runtimeError("Unknown opcode");
            break;
    }
}

void VirtualMachine::run() {
    while (ip < chunk.code.size() && errors.empty()) {
        executeInstruction();
    }

    if (!errors.empty()) {
        std::cerr << "Runtime errors occurred:" << std::endl;
        for (const auto& error : errors) {
            std::cerr << error << std::endl;
        }
    }
}


