#include "../include/LLVMCodeGen.h"
#include "../include/Type.h"
#include <iostream>

LLVMCodeGenerator::LLVMCodeGenerator() {}

void LLVMCodeGenerator::indent() {
    for (int i = 0; i < indentLevel; i++) {
        code << "  ";
    }
}

void LLVMCodeGenerator::emit(const std::string& str) {
    code << str;
}

void LLVMCodeGenerator::emitLine(const std::string& str) {
    indent();
    code << str << "\n";
}

std::string LLVMCodeGenerator::newTemp() {
    return "%t" + std::to_string(tempCounter++);
}

std::string LLVMCodeGenerator::newLabel(const std::string& prefix) {
    return prefix + std::to_string(labelCounter++);
}

std::string LLVMCodeGenerator::getLLVMType(Type* type) {
    if (!type) return "i32";  // Default to int

    switch (type->kind) {
        case TypeKind::INT:
            return "i32";
        case TypeKind::FLOAT:
            return "double";
        case TypeKind::BOOL:
            return "i1";
        case TypeKind::STRING:
            return "i8*";  // Pointer to char
        case TypeKind::VOID:
            return "void";
        default:
            return "i32";
    }
}

std::string LLVMCodeGenerator::generate(Program* program) {
    // First pass: generate code (this will populate stringConstants)
    std::stringstream bodyCode;
    std::swap(code, bodyCode);

    indentLevel = 1;
    code << "entry:\n";
    generateProgram(program);
    emitLine("ret i32 0");

    std::string body = code.str();
    code.str("");
    code.clear();

    // Now emit the full program with string constants
    // LLVM IR Header
    code << "; ModuleID = 'nova'\n";
    code << "target triple = \"x86_64-pc-linux-gnu\"\n\n";

    // Declare external functions
    code << "; External function declarations\n";
    code << "declare i32 @printf(i8*, ...)\n";
    code << "declare i32 @sprintf(i8*, i8*, ...)\n";
    code << "declare noalias i8* @malloc(i64)\n\n";

    // String format for printing
    code << "@.str.int = private unnamed_addr constant [4 x i8] c\"%d\\0A\\00\", align 1\n";
    code << "@.str.float = private unnamed_addr constant [4 x i8] c\"%f\\0A\\00\", align 1\n";
    code << "@.str.string = private unnamed_addr constant [4 x i8] c\"%s\\0A\\00\", align 1\n";

    // Emit string constants
    for (const auto& str : stringConstants) {
        code << str.name << " = private unnamed_addr constant ["
             << str.length << " x i8] c\"" << str.value << "\\00\", align 1\n";
    }
    code << "\n";

    // Generate main function
    code << "define i32 @main() {\n";
    code << body;
    code << "}\n";

    return code.str();
}

void LLVMCodeGenerator::generateProgram(Program* program) {
    for (auto& stmt : program->statements) {
        generateStmt(stmt.get());
    }
}

void LLVMCodeGenerator::generateStmt(Stmt* stmt) {
    if (auto* varDecl = dynamic_cast<VarDecl*>(stmt)) {
        generateVarDecl(varDecl);
    } else if (auto* blockStmt = dynamic_cast<BlockStmt*>(stmt)) {
        generateBlockStmt(blockStmt);
    } else if (auto* ifStmt = dynamic_cast<IfStmt*>(stmt)) {
        generateIfStmt(ifStmt);
    } else if (auto* whileStmt = dynamic_cast<WhileStmt*>(stmt)) {
        generateWhileStmt(whileStmt);
    } else if (auto* returnStmt = dynamic_cast<ReturnStmt*>(stmt)) {
        generateReturnStmt(returnStmt);
    } else if (auto* breakStmt = dynamic_cast<BreakStmt*>(stmt)) {
        generateBreakStmt(breakStmt);
    } else if (auto* continueStmt = dynamic_cast<ContinueStmt*>(stmt)) {
        generateContinueStmt(continueStmt);
    } else if (auto* exprStmt = dynamic_cast<ExprStmt*>(stmt)) {
        generateExprStmt(exprStmt);
    }
}

void LLVMCodeGenerator::generateVarDecl(VarDecl* decl) {
    std::string reg = newTemp();
    varToRegister[decl->name] = reg;
    varTypes[decl->name] = decl->type;

    if (decl->initializer) {
        std::string value = generateExpr(decl->initializer.get());
        std::string llvmType = getLLVMType(decl->type.get());

        // Allocate stack space
        emitLine(reg + " = alloca " + llvmType);

        // Store initial value
        emitLine("store " + llvmType + " " + value + ", " + llvmType + "* " + reg);
    }
}

void LLVMCodeGenerator::generateBlockStmt(BlockStmt* stmt) {
    for (auto& s : stmt->statements) {
        generateStmt(s.get());
    }
}

void LLVMCodeGenerator::generateIfStmt(IfStmt* stmt) {
    std::string condReg = generateExpr(stmt->condition.get());

    std::string thenLabel = newLabel("if.then");
    std::string elseLabel = newLabel("if.else");
    std::string endLabel = newLabel("if.end");

    // Branch based on condition
    if (stmt->elseBranch) {
        emitLine("br i1 " + condReg + ", label %" + thenLabel + ", label %" + elseLabel);
    } else {
        emitLine("br i1 " + condReg + ", label %" + thenLabel + ", label %" + endLabel);
    }

    // Then branch
    code << "\n" << thenLabel << ":\n";
    generateStmt(stmt->thenBranch.get());
    emitLine("br label %" + endLabel);

    // Else branch
    if (stmt->elseBranch) {
        code << "\n" << elseLabel << ":\n";
        generateStmt(stmt->elseBranch.get());
        emitLine("br label %" + endLabel);
    }

    // End
    code << "\n" << endLabel << ":\n";
}

void LLVMCodeGenerator::generateWhileStmt(WhileStmt* stmt) {
    std::string condLabel = newLabel("while.cond");
    std::string bodyLabel = newLabel("while.body");
    std::string endLabel = newLabel("while.end");

    // Jump to condition
    emitLine("br label %" + condLabel);

    // Condition
    code << "\n" << condLabel << ":\n";
    std::string condReg = generateExpr(stmt->condition.get());
    emitLine("br i1 " + condReg + ", label %" + bodyLabel + ", label %" + endLabel);

    // Body
    code << "\n" << bodyLabel << ":\n";
    generateStmt(stmt->body.get());
    emitLine("br label %" + condLabel);

    // End
    code << "\n" << endLabel << ":\n";
}

void LLVMCodeGenerator::generateReturnStmt(ReturnStmt* stmt) {
    if (stmt->value) {
        std::string value = generateExpr(stmt->value.get());
        emitLine("ret i32 " + value);
    } else {
        emitLine("ret void");
    }
}

void LLVMCodeGenerator::generateBreakStmt(BreakStmt*) {
    emitLine("; break (TODO: track loop labels)");
}

void LLVMCodeGenerator::generateContinueStmt(ContinueStmt*) {
    emitLine("; continue (TODO: track loop labels)");
}

void LLVMCodeGenerator::generateExprStmt(ExprStmt* stmt) {
    generateExpr(stmt->expression.get());
}

std::string LLVMCodeGenerator::generateExpr(Expr* expr) {
    if (auto* intLit = dynamic_cast<IntegerLiteral*>(expr)) {
        return generateIntegerLiteral(intLit);
    } else if (auto* floatLit = dynamic_cast<FloatLiteral*>(expr)) {
        return generateFloatLiteral(floatLit);
    } else if (auto* strLit = dynamic_cast<StringLiteral*>(expr)) {
        return generateStringLiteral(strLit);
    } else if (auto* boolLit = dynamic_cast<BoolLiteral*>(expr)) {
        return generateBoolLiteral(boolLit);
    } else if (auto* nilLit = dynamic_cast<NilLiteral*>(expr)) {
        return generateNilLiteral(nilLit);
    } else if (auto* ident = dynamic_cast<Identifier*>(expr)) {
        return generateIdentifier(ident);
    } else if (auto* binOp = dynamic_cast<BinaryOp*>(expr)) {
        return generateBinaryOp(binOp);
    } else if (auto* unOp = dynamic_cast<UnaryOp*>(expr)) {
        return generateUnaryOp(unOp);
    } else if (auto* call = dynamic_cast<CallExpr*>(expr)) {
        return generateCallExpr(call);
    } else if (auto* assign = dynamic_cast<AssignExpr*>(expr)) {
        return generateAssignExpr(assign);
    }

    return "0";
}

std::string LLVMCodeGenerator::generateIntegerLiteral(IntegerLiteral* expr) {
    return std::to_string(expr->value);
}

std::string LLVMCodeGenerator::generateFloatLiteral(FloatLiteral* expr) {
    return std::to_string(expr->value);
}

std::string LLVMCodeGenerator::generateStringLiteral(StringLiteral* expr) {
    // Create a global string constant
    std::string strName = "@.str." + std::to_string(stringCounter++);
    int strLen = expr->value.length() + 1;  // +1 for null terminator

    // Add to header (we'll store and emit later or emit inline)
    // For now, emit the global string constant
    std::string escaped = expr->value;
    // Escape special characters for LLVM
    size_t pos = 0;
    while ((pos = escaped.find("\\", pos)) != std::string::npos) {
        escaped.replace(pos, 1, "\\\\");
        pos += 2;
    }
    while ((pos = escaped.find("\n", pos)) != std::string::npos) {
        escaped.replace(pos, 1, "\\0A");
        pos += 3;
    }

    // Store string for later emission in header
    stringConstants.push_back({strName, escaped, strLen});

    // Return a getelementptr to access the string
    std::string temp = newTemp();
    emitLine(temp + " = getelementptr [" + std::to_string(strLen) + " x i8], [" +
             std::to_string(strLen) + " x i8]* " + strName + ", i32 0, i32 0");
    return temp;
}

std::string LLVMCodeGenerator::generateBoolLiteral(BoolLiteral* expr) {
    return expr->value ? "1" : "0";
}

std::string LLVMCodeGenerator::generateNilLiteral(NilLiteral*) {
    return "null";
}

std::string LLVMCodeGenerator::generateIdentifier(Identifier* expr) {
    std::string varReg = varToRegister[expr->name];
    std::string temp = newTemp();

    // Get the variable's type
    auto typeIt = varTypes.find(expr->name);
    std::string llvmType = (typeIt != varTypes.end()) ?
                           getLLVMType(typeIt->second.get()) : "i32";

    emitLine(temp + " = load " + llvmType + ", " + llvmType + "* " + varReg);

    return temp;
}

std::string LLVMCodeGenerator::generateBinaryOp(BinaryOp* expr) {
    std::string left = generateExpr(expr->left.get());
    std::string right = generateExpr(expr->right.get());
    std::string temp = newTemp();

    // For comparison operators, use the operand type (left/right), not result type
    std::string operandType = getLLVMType(expr->left->inferredType.get());
    std::string op = operatorToLLVM(expr->op, expr->left->inferredType.get());

    emitLine(temp + " = " + op + " " + operandType + " " + left + ", " + right);

    return temp;
}

std::string LLVMCodeGenerator::generateUnaryOp(UnaryOp* expr) {
    std::string operand = generateExpr(expr->operand.get());
    std::string temp = newTemp();

    if (expr->op == TokenType::MINUS) {
        emitLine(temp + " = sub i32 0, " + operand);
    } else if (expr->op == TokenType::NOT) {
        emitLine(temp + " = xor i1 " + operand + ", 1");
    }

    return temp;
}

std::string LLVMCodeGenerator::generateCallExpr(CallExpr* expr) {
    // Special handling for print
    if (auto* ident = dynamic_cast<Identifier*>(expr->callee.get())) {
        if (ident->name == "print" && expr->arguments.size() == 1) {
            std::string arg = generateExpr(expr->arguments[0].get());

            // Determine type of argument
            Type* argType = expr->arguments[0]->inferredType.get();
            std::string formatPtr = newTemp();
            std::string result = newTemp();

            if (argType && argType->kind == TypeKind::STRING) {
                // Print string
                emitLine(formatPtr + " = getelementptr [4 x i8], [4 x i8]* @.str.string, i32 0, i32 0");
                emitLine(result + " = call i32 (i8*, ...) @printf(i8* " + formatPtr + ", i8* " + arg + ")");
            } else if (argType && argType->kind == TypeKind::FLOAT) {
                // Print float
                emitLine(formatPtr + " = getelementptr [4 x i8], [4 x i8]* @.str.float, i32 0, i32 0");
                emitLine(result + " = call i32 (i8*, ...) @printf(i8* " + formatPtr + ", double " + arg + ")");
            } else {
                // Print integer (default)
                emitLine(formatPtr + " = getelementptr [4 x i8], [4 x i8]* @.str.int, i32 0, i32 0");
                emitLine(result + " = call i32 (i8*, ...) @printf(i8* " + formatPtr + ", i32 " + arg + ")");
            }

            return result;
        }
    }

    return "0";
}

std::string LLVMCodeGenerator::generateAssignExpr(AssignExpr* expr) {
    std::string value = generateExpr(expr->value.get());
    std::string varReg = varToRegister[expr->name];

    emitLine("store i32 " + value + ", i32* " + varReg);

    return value;
}

std::string LLVMCodeGenerator::operatorToLLVM(TokenType op, Type* type) {
    bool isFloat = (type && type->kind == TypeKind::FLOAT);

    switch (op) {
        case TokenType::PLUS:
            return isFloat ? "fadd" : "add";
        case TokenType::MINUS:
            return isFloat ? "fsub" : "sub";
        case TokenType::STAR:
            return isFloat ? "fmul" : "mul";
        case TokenType::SLASH:
            return isFloat ? "fdiv" : "sdiv";
        case TokenType::PERCENT:
            return "srem";
        case TokenType::EQ:
            return isFloat ? "fcmp oeq" : "icmp eq";
        case TokenType::NEQ:
            return isFloat ? "fcmp one" : "icmp ne";
        case TokenType::LT:
            return isFloat ? "fcmp olt" : "icmp slt";
        case TokenType::GT:
            return isFloat ? "fcmp ogt" : "icmp sgt";
        case TokenType::LTE:
            return isFloat ? "fcmp ole" : "icmp sle";
        case TokenType::GTE:
            return isFloat ? "fcmp oge" : "icmp sge";
        case TokenType::AND:
            return "and";
        case TokenType::OR:
            return "or";
        default:
            return "add";
    }
}
