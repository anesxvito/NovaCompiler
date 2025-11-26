#include "../include/WASMCodeGen.h"
#include "../include/Type.h"
#include <iostream>

WASMCodeGenerator::WASMCodeGenerator() {}

void WASMCodeGenerator::indent() {
    for (int i = 0; i < indentLevel; i++) {
        code << "  ";
    }
}

void WASMCodeGenerator::emit(const std::string& str) {
    code << str;
}

void WASMCodeGenerator::emitLine(const std::string& str) {
    indent();
    code << str << "\n";
}

std::string WASMCodeGenerator::newLocal(const std::string& name) {
    int index = localCounter++;
    varToLocal[name] = index;
    return "$" + name;
}

std::string WASMCodeGenerator::newLabel(const std::string& prefix) {
    return "$" + prefix + std::to_string(labelCounter++);
}

std::string WASMCodeGenerator::getWASMType(Type* type) {
    if (!type) return "i32";

    switch (type->kind) {
        case TypeKind::INT:
        case TypeKind::BOOL:
            return "i32";
        case TypeKind::FLOAT:
            return "f64";
        default:
            return "i32";
    }
}

std::string WASMCodeGenerator::generate(Program* program) {
    // WebAssembly Text Format (WAT) Module
    code << "(module\n";
    indentLevel++;

    // Import print function from JavaScript
    emitLine(";; Import console.log from JavaScript");
    emitLine("(import \"console\" \"log\" (func $print (param i32)))");
    code << "\n";

    // Export main function
    emitLine(";; Main function");
    emitLine("(func $main (export \"main\")");
    indentLevel++;

    // Declare local variables
    for (const auto& var : localVars) {
        emitLine("(local " + var + " i32)");
    }

    generateProgram(program);

    indentLevel--;
    emitLine(")");

    indentLevel--;
    code << ")\n";

    return code.str();
}

void WASMCodeGenerator::generateProgram(Program* program) {
    // First pass: collect all variable declarations
    for (auto& stmt : program->statements) {
        if (auto* varDecl = dynamic_cast<VarDecl*>(stmt.get())) {
            std::string localName = newLocal(varDecl->name);
            localVars.push_back(localName);
        }
    }

    // Second pass: generate code
    for (auto& stmt : program->statements) {
        generateStmt(stmt.get());
    }
}

void WASMCodeGenerator::generateStmt(Stmt* stmt) {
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

void WASMCodeGenerator::generateVarDecl(VarDecl* decl) {
    if (decl->initializer) {
        generateExpr(decl->initializer.get());
        emitLine("local.set $" + decl->name);
    }
}

void WASMCodeGenerator::generateBlockStmt(BlockStmt* stmt) {
    for (auto& s : stmt->statements) {
        generateStmt(s.get());
    }
}

void WASMCodeGenerator::generateIfStmt(IfStmt* stmt) {
    generateExpr(stmt->condition.get());
    emitLine("(if");
    indentLevel++;
    emitLine("(then");
    indentLevel++;
    generateStmt(stmt->thenBranch.get());
    indentLevel--;
    emitLine(")");

    if (stmt->elseBranch) {
        emitLine("(else");
        indentLevel++;
        generateStmt(stmt->elseBranch.get());
        indentLevel--;
        emitLine(")");
    }

    indentLevel--;
    emitLine(")");
}

void WASMCodeGenerator::generateWhileStmt(WhileStmt* stmt) {
    std::string loopLabel = newLabel("loop");
    std::string endLabel = newLabel("end");

    emitLine("(block " + endLabel);
    indentLevel++;
    emitLine("(loop " + loopLabel);
    indentLevel++;

    // Check condition
    generateExpr(stmt->condition.get());
    emitLine("i32.eqz");
    emitLine("br_if " + endLabel);

    // Body
    generateStmt(stmt->body.get());

    // Continue loop
    emitLine("br " + loopLabel);

    indentLevel--;
    emitLine(")");
    indentLevel--;
    emitLine(")");
}

void WASMCodeGenerator::generateReturnStmt(ReturnStmt* stmt) {
    if (stmt->value) {
        generateExpr(stmt->value.get());
    }
    emitLine("return");
}

void WASMCodeGenerator::generateBreakStmt(BreakStmt*) {
    emitLine(";; break");
}

void WASMCodeGenerator::generateContinueStmt(ContinueStmt*) {
    emitLine(";; continue");
}

void WASMCodeGenerator::generateExprStmt(ExprStmt* stmt) {
    // Check if it's a print call
    bool isPrintCall = false;
    if (auto* call = dynamic_cast<CallExpr*>(stmt->expression.get())) {
        if (auto* ident = dynamic_cast<Identifier*>(call->callee.get())) {
            if (ident->name == "print") {
                isPrintCall = true;
            }
        }
    }

    generateExpr(stmt->expression.get());

    // Drop result if not a print call (print doesn't leave value on stack)
    if (!isPrintCall) {
        emitLine("drop");
    }
}

void WASMCodeGenerator::generateExpr(Expr* expr) {
    if (auto* intLit = dynamic_cast<IntegerLiteral*>(expr)) {
        generateIntegerLiteral(intLit);
    } else if (auto* floatLit = dynamic_cast<FloatLiteral*>(expr)) {
        generateFloatLiteral(floatLit);
    } else if (auto* strLit = dynamic_cast<StringLiteral*>(expr)) {
        generateStringLiteral(strLit);
    } else if (auto* boolLit = dynamic_cast<BoolLiteral*>(expr)) {
        generateBoolLiteral(boolLit);
    } else if (auto* nilLit = dynamic_cast<NilLiteral*>(expr)) {
        generateNilLiteral(nilLit);
    } else if (auto* ident = dynamic_cast<Identifier*>(expr)) {
        generateIdentifier(ident);
    } else if (auto* binOp = dynamic_cast<BinaryOp*>(expr)) {
        generateBinaryOp(binOp);
    } else if (auto* unOp = dynamic_cast<UnaryOp*>(expr)) {
        generateUnaryOp(unOp);
    } else if (auto* call = dynamic_cast<CallExpr*>(expr)) {
        generateCallExpr(call);
    } else if (auto* assign = dynamic_cast<AssignExpr*>(expr)) {
        generateAssignExpr(assign);
    }
}

void WASMCodeGenerator::generateIntegerLiteral(IntegerLiteral* expr) {
    emitLine("i32.const " + std::to_string(expr->value));
}

void WASMCodeGenerator::generateFloatLiteral(FloatLiteral* expr) {
    emitLine("f64.const " + std::to_string(expr->value));
}

void WASMCodeGenerator::generateStringLiteral(StringLiteral*) {
    emitLine("i32.const 0 ;; string literal");
}

void WASMCodeGenerator::generateBoolLiteral(BoolLiteral* expr) {
    emitLine("i32.const " + std::string(expr->value ? "1" : "0"));
}

void WASMCodeGenerator::generateNilLiteral(NilLiteral*) {
    emitLine("i32.const 0");
}

void WASMCodeGenerator::generateIdentifier(Identifier* expr) {
    emitLine("local.get $" + expr->name);
}

void WASMCodeGenerator::generateBinaryOp(BinaryOp* expr) {
    generateExpr(expr->left.get());
    generateExpr(expr->right.get());

    std::string wasmType = getWASMType(expr->left->inferredType.get());
    std::string prefix = (wasmType == "f64") ? "f64" : "i32";

    switch (expr->op) {
        case TokenType::PLUS:
            emitLine(prefix + ".add");
            break;
        case TokenType::MINUS:
            emitLine(prefix + ".sub");
            break;
        case TokenType::STAR:
            emitLine(prefix + ".mul");
            break;
        case TokenType::SLASH:
            emitLine(prefix + (wasmType == "f64" ? ".div" : ".div_s"));
            break;
        case TokenType::PERCENT:
            emitLine("i32.rem_s");
            break;
        case TokenType::EQ:
            emitLine(prefix + ".eq");
            break;
        case TokenType::NEQ:
            emitLine(prefix + ".ne");
            break;
        case TokenType::LT:
            emitLine(prefix + (wasmType == "f64" ? ".lt" : ".lt_s"));
            break;
        case TokenType::GT:
            emitLine(prefix + (wasmType == "f64" ? ".gt" : ".gt_s"));
            break;
        case TokenType::LTE:
            emitLine(prefix + (wasmType == "f64" ? ".le" : ".le_s"));
            break;
        case TokenType::GTE:
            emitLine(prefix + (wasmType == "f64" ? ".ge" : ".ge_s"));
            break;
        case TokenType::AND:
            emitLine("i32.and");
            break;
        case TokenType::OR:
            emitLine("i32.or");
            break;
        default:
            emitLine(";; unknown operator");
            break;
    }
}

void WASMCodeGenerator::generateUnaryOp(UnaryOp* expr) {
    generateExpr(expr->operand.get());

    if (expr->op == TokenType::MINUS) {
        emitLine("i32.const -1");
        emitLine("i32.mul");
    } else if (expr->op == TokenType::NOT) {
        emitLine("i32.eqz");
    }
}

void WASMCodeGenerator::generateCallExpr(CallExpr* expr) {
    // Special handling for print
    if (auto* ident = dynamic_cast<Identifier*>(expr->callee.get())) {
        if (ident->name == "print" && expr->arguments.size() == 1) {
            generateExpr(expr->arguments[0].get());
            emitLine("call $print");
            return;
        }
    }

    emitLine(";; function call");
}

void WASMCodeGenerator::generateAssignExpr(AssignExpr* expr) {
    generateExpr(expr->value.get());
    emitLine("local.tee $" + expr->name);
}
