#include "../include/PythonCodeGen.h"
#include "../include/Type.h"

PythonCodeGenerator::PythonCodeGenerator() {}

void PythonCodeGenerator::indent() {
    for (int i = 0; i < indentLevel; i++) {
        code << "    ";
    }
}

void PythonCodeGenerator::emit(const std::string& str) {
    code << str;
}

void PythonCodeGenerator::emitLine(const std::string& str) {
    indent();
    code << str << std::endl;
}

std::string PythonCodeGenerator::operatorToPython(TokenType op) {
    switch (op) {
        case TokenType::PLUS: return "+";
        case TokenType::MINUS: return "-";
        case TokenType::STAR: return "*";
        case TokenType::SLASH: return "//";  // Integer division
        case TokenType::PERCENT: return "%";
        case TokenType::EQ: return "==";
        case TokenType::NEQ: return "!=";
        case TokenType::LT: return "<";
        case TokenType::GT: return ">";
        case TokenType::LTE: return "<=";
        case TokenType::GTE: return ">=";
        case TokenType::AND: return "and";
        case TokenType::OR: return "or";
        case TokenType::NOT: return "not ";
        default: return "?";
    }
}

std::string PythonCodeGenerator::generate(Program* program) {
    code << "# Generated from Nova to Python\n";
    code << "# Run with: python3 <filename>.py\n\n";

    generateProgram(program);

    return code.str();
}

void PythonCodeGenerator::generateProgram(Program* program) {
    for (auto& stmt : program->statements) {
        generateStmt(stmt.get());
    }
}

void PythonCodeGenerator::generateStmt(Stmt* stmt) {
    if (auto* varDecl = dynamic_cast<VarDecl*>(stmt)) {
        generateVarDecl(varDecl);
    } else if (auto* funcDecl = dynamic_cast<FunctionDecl*>(stmt)) {
        generateFunctionDecl(funcDecl);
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

void PythonCodeGenerator::generateFunctionDecl(FunctionDecl* decl) {
    indent();
    code << "def " << decl->name << "(";
    for (size_t i = 0; i < decl->parameters.size(); ++i) {
        code << decl->parameters[i].name;
        if (i < decl->parameters.size() - 1) {
            code << ", ";
        }
    }
    code << "):\n";

    indentLevel++;
    for (auto& stmt : decl->body) {
        generateStmt(stmt.get());
    }
    indentLevel--;
    code << "\n";
}


void PythonCodeGenerator::generateVarDecl(VarDecl* decl) {
    indent();
    code << decl->name;

    if (decl->initializer) {
        code << " = " << generateExpr(decl->initializer.get());
    }

    code << "\n";
}

void PythonCodeGenerator::generateBlockStmt(BlockStmt* stmt) {
    // Python doesn't have explicit blocks, just indentation
    for (auto& s : stmt->statements) {
        generateStmt(s.get());
    }
}

void PythonCodeGenerator::generateIfStmt(IfStmt* stmt) {
    indent();
    code << "if " << generateExpr(stmt->condition.get()) << ":\n";

    indentLevel++;
    if (auto* block = dynamic_cast<BlockStmt*>(stmt->thenBranch.get())) {
        generateBlockStmt(block);
    } else {
        generateStmt(stmt->thenBranch.get());
    }
    indentLevel--;

    if (stmt->elseBranch) {
        emitLine("else:");
        indentLevel++;
        if (auto* block = dynamic_cast<BlockStmt*>(stmt->elseBranch.get())) {
            generateBlockStmt(block);
        } else if (dynamic_cast<IfStmt*>(stmt->elseBranch.get())) {
            // elif handling
            generateStmt(stmt->elseBranch.get());
        } else {
            generateStmt(stmt->elseBranch.get());
        }
        indentLevel--;
    }
}

void PythonCodeGenerator::generateWhileStmt(WhileStmt* stmt) {
    indent();
    code << "while " << generateExpr(stmt->condition.get()) << ":\n";

    indentLevel++;
    if (auto* block = dynamic_cast<BlockStmt*>(stmt->body.get())) {
        generateBlockStmt(block);
    } else {
        generateStmt(stmt->body.get());
    }
    indentLevel--;
}

void PythonCodeGenerator::generateReturnStmt(ReturnStmt* stmt) {
    indent();
    code << "return";
    if (stmt->value) {
        code << " " << generateExpr(stmt->value.get());
    }
    code << "\n";
}

void PythonCodeGenerator::generateBreakStmt(BreakStmt* /*stmt*/) {
    emitLine("break");
}

void PythonCodeGenerator::generateContinueStmt(ContinueStmt* /*stmt*/) {
    emitLine("continue");
}

void PythonCodeGenerator::generateExprStmt(ExprStmt* stmt) {
    // Special handling for assignment expressions - Python doesn't allow (x = y) syntax
    if (auto* assign = dynamic_cast<AssignExpr*>(stmt->expression.get())) {
        indent();
        code << assign->name << " = " << generateExpr(assign->value.get()) << "\n";
    } else {
        indent();
        code << generateExpr(stmt->expression.get()) << "\n";
    }
}

std::string PythonCodeGenerator::generateExpr(Expr* expr) {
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
    } else if (auto* blockExpr = dynamic_cast<BlockExpr*>(expr)) {
        return generateBlockExpr(blockExpr);
    }

    return "None";
}

std::string PythonCodeGenerator::generateBlockExpr(BlockExpr* expr) {
    std::string result = "(() => {\n";
    indentLevel++;
    for (auto& stmt : expr->statements) {
        generateStmt(stmt.get());
    }
    indentLevel--;
    result += "})()";
    return result;
}

std::string PythonCodeGenerator::generateIntegerLiteral(IntegerLiteral* expr) {
    return std::to_string(expr->value);
}

std::string PythonCodeGenerator::generateFloatLiteral(FloatLiteral* expr) {
    return std::to_string(expr->value);
}

std::string PythonCodeGenerator::generateStringLiteral(StringLiteral* expr) {
    return "\"" + expr->value + "\"";
}

std::string PythonCodeGenerator::generateBoolLiteral(BoolLiteral* expr) {
    return expr->value ? "True" : "False";
}

std::string PythonCodeGenerator::generateNilLiteral(NilLiteral* /*expr*/) {
    return "None";
}

std::string PythonCodeGenerator::generateIdentifier(Identifier* expr) {
    return expr->name;
}

std::string PythonCodeGenerator::generateBinaryOp(BinaryOp* expr) {
    std::string left = generateExpr(expr->left.get());
    std::string right = generateExpr(expr->right.get());
    std::string op = operatorToPython(expr->op);

    return "(" + left + " " + op + " " + right + ")";
}

std::string PythonCodeGenerator::generateUnaryOp(UnaryOp* expr) {
    std::string operand = generateExpr(expr->operand.get());
    std::string op = operatorToPython(expr->op);

    return "(" + op + operand + ")";
}

std::string PythonCodeGenerator::generateCallExpr(CallExpr* expr) {
    // Special handling for print
    if (auto* ident = dynamic_cast<Identifier*>(expr->callee.get())) {
        if (ident->name == "print" && expr->arguments.size() == 1) {
            std::string arg = generateExpr(expr->arguments[0].get());
            return "print(" + arg + ")";
        }
    }

    // General function call
    std::string callee = generateExpr(expr->callee.get());
    std::string args;
    for (size_t i = 0; i < expr->arguments.size(); ++i) {
        args += generateExpr(expr->arguments[i].get());
        if (i < expr->arguments.size() - 1) {
            args += ", ";
        }
    }
    return callee + "(" + args + ")";
}

std::string PythonCodeGenerator::generateAssignExpr(AssignExpr* expr) {
    std::string value = generateExpr(expr->value.get());
    return "(" + expr->name + " = " + value + ")";
}
