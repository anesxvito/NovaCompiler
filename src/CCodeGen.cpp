#include "../include/CCodeGen.h"
#include "../include/Type.h"
#include <iostream>

CCodeGenerator::CCodeGenerator() {}

void CCodeGenerator::indent() {
    for (int i = 0; i < indentLevel; i++) {
        code << "    ";
    }
}

void CCodeGenerator::emit(const std::string& str) {
    code << str;
}

void CCodeGenerator::emitLine(const std::string& str) {
    indent();
    code << str << std::endl;
}

std::string CCodeGenerator::newTemp() {
    return "_t" + std::to_string(tempVarCounter++);
}

std::string CCodeGenerator::newLabel() {
    return "_L" + std::to_string(labelCounter++);
}

std::string CCodeGenerator::typeToC(std::shared_ptr<Type> type) {
    if (!type) return "int";

    switch (type->kind) {
        case TypeKind::INT: return "int";
        case TypeKind::FLOAT: return "double";
        case TypeKind::STRING: return "char*";
        case TypeKind::BOOL: return "int";
        case TypeKind::VOID: return "void";
        default: return "int";
    }
}

std::string CCodeGenerator::operatorToC(TokenType op) {
    switch (op) {
        case TokenType::PLUS: return "+";
        case TokenType::MINUS: return "-";
        case TokenType::STAR: return "*";
        case TokenType::SLASH: return "/";
        case TokenType::PERCENT: return "%";
        case TokenType::EQ: return "==";
        case TokenType::NEQ: return "!=";
        case TokenType::LT: return "<";
        case TokenType::GT: return ">";
        case TokenType::LTE: return "<=";
        case TokenType::GTE: return ">=";
        case TokenType::AND: return "&&";
        case TokenType::OR: return "||";
        case TokenType::NOT: return "!";
        default: return "?";
    }
}

std::string CCodeGenerator::generate(Program* program) {
    // Generate C headers
    declarations << "#include <stdio.h>\n";
    declarations << "#include <stdlib.h>\n";
    declarations << "#include <string.h>\n\n";

    // Forward declarations for globals
    declarations << "// Global variables\n";

    // Generate main function start
    code << "int main() {\n";
    indentLevel++;

    generateProgram(program);

    // Generate main function end
    emitLine("return 0;");
    indentLevel--;
    code << "}\n";

    // Combine declarations and code
    return declarations.str() + code.str();
}

void CCodeGenerator::generateProgram(Program* program) {
    for (auto& stmt : program->statements) {
        generateStmt(stmt.get());
    }
}

void CCodeGenerator::generateStmt(Stmt* stmt, bool /*needsSemicolon*/) {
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

void CCodeGenerator::generateVarDecl(VarDecl* decl) {
    std::string cType = typeToC(decl->type);

    indent();
    if (decl->isConst) {
        code << "const ";
    }
    code << cType << " " << decl->name;

    if (decl->initializer) {
        code << " = " << generateExpr(decl->initializer.get());
    } else {
        // Default initialization
        if (decl->type && decl->type->kind == TypeKind::INT) {
            code << " = 0";
        } else if (decl->type && decl->type->kind == TypeKind::FLOAT) {
            code << " = 0.0";
        } else if (decl->type && decl->type->kind == TypeKind::BOOL) {
            code << " = 0";
        } else if (decl->type && decl->type->kind == TypeKind::STRING) {
            code << " = \"\"";
        }
    }

    code << ";\n";
}

void CCodeGenerator::generateFunctionDecl(FunctionDecl* decl) {
    std::string returnType = typeToC(decl->returnType);
    std::string funcHeader = returnType + " " + decl->name + "(";
    for (size_t i = 0; i < decl->parameters.size(); ++i) {
        funcHeader += typeToC(decl->parameters[i].type) + " " + decl->parameters[i].name;
        if (i < decl->parameters.size() - 1) {
            funcHeader += ", ";
        }
    }
    funcHeader += ")";

    // Add to declarations to be placed at the top of the file
    declarations << funcHeader << ";\n";

    // Now, generate the function body
    code << "\n" << funcHeader << " {\n";
    indentLevel++;
    for (auto& stmt : decl->body) {
        generateStmt(stmt.get());
    }
    indentLevel--;
    code << "}\n";
}

void CCodeGenerator::generateBlockStmt(BlockStmt* stmt) {
    emitLine("{");
    indentLevel++;

    for (auto& s : stmt->statements) {
        generateStmt(s.get());
    }

    indentLevel--;
    emitLine("}");
}

void CCodeGenerator::generateIfStmt(IfStmt* stmt) {
    indent();
    code << "if (" << generateExpr(stmt->condition.get()) << ") ";

    if (dynamic_cast<BlockStmt*>(stmt->thenBranch.get())) {
        code << "\n";
        generateStmt(stmt->thenBranch.get(), false);
    } else {
        code << "\n";
        indentLevel++;
        generateStmt(stmt->thenBranch.get());
        indentLevel--;
    }

    if (stmt->elseBranch) {
        emitLine("else ");
        if (dynamic_cast<BlockStmt*>(stmt->elseBranch.get()) ||
            dynamic_cast<IfStmt*>(stmt->elseBranch.get())) {
            generateStmt(stmt->elseBranch.get(), false);
        } else {
            indentLevel++;
            generateStmt(stmt->elseBranch.get());
            indentLevel--;
        }
    }
}

void CCodeGenerator::generateWhileStmt(WhileStmt* stmt) {
    indent();
    code << "while (" << generateExpr(stmt->condition.get()) << ") ";

    if (dynamic_cast<BlockStmt*>(stmt->body.get())) {
        code << "\n";
        generateStmt(stmt->body.get(), false);
    } else {
        code << "\n";
        indentLevel++;
        generateStmt(stmt->body.get());
        indentLevel--;
    }
}

void CCodeGenerator::generateReturnStmt(ReturnStmt* stmt) {
    indent();
    code << "return";
    if (stmt->value) {
        code << " " << generateExpr(stmt->value.get());
    }
    code << ";\n";
}

void CCodeGenerator::generateBreakStmt(BreakStmt* /*stmt*/) {
    emitLine("break;");
}

void CCodeGenerator::generateContinueStmt(ContinueStmt* /*stmt*/) {
    emitLine("continue;");
}

void CCodeGenerator::generateExprStmt(ExprStmt* stmt) {
    indent();
    code << generateExpr(stmt->expression.get()) << ";\n";
}

std::string CCodeGenerator::generateExpr(Expr* expr) {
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

    return "0";
}

std::string CCodeGenerator::generateBlockExpr(BlockExpr* expr) {
    std::string result = "({\n";
    indentLevel++;
    for (auto& stmt : expr->statements) {
        generateStmt(stmt.get());
    }
    indentLevel--;
    result += "})";
    return result;
}

std::string CCodeGenerator::generateIntegerLiteral(IntegerLiteral* expr) {
    return std::to_string(expr->value);
}

std::string CCodeGenerator::generateFloatLiteral(FloatLiteral* expr) {
    return std::to_string(expr->value);
}

std::string CCodeGenerator::generateStringLiteral(StringLiteral* expr) {
    return "\"" + expr->value + "\"";
}

std::string CCodeGenerator::generateBoolLiteral(BoolLiteral* expr) {
    return expr->value ? "1" : "0";
}

std::string CCodeGenerator::generateNilLiteral(NilLiteral* /*expr*/) {
    return "0";
}

std::string CCodeGenerator::generateIdentifier(Identifier* expr) {
    return expr->name;
}

std::string CCodeGenerator::generateBinaryOp(BinaryOp* expr) {
    std::string left = generateExpr(expr->left.get());
    std::string right = generateExpr(expr->right.get());
    std::string op = operatorToC(expr->op);

    return "(" + left + " " + op + " " + right + ")";
}

std::string CCodeGenerator::generateUnaryOp(UnaryOp* expr) {
    std::string operand = generateExpr(expr->operand.get());
    std::string op = operatorToC(expr->op);

    return "(" + op + operand + ")";
}

std::string CCodeGenerator::generateCallExpr(CallExpr* expr) {
    // Special handling for print
    if (auto* ident = dynamic_cast<Identifier*>(expr->callee.get())) {
        if (ident->name == "print" && expr->arguments.size() == 1) {
            std::string arg = generateExpr(expr->arguments[0].get());

            // Determine the type to print correctly
            auto* argExpr = expr->arguments[0].get();
            if (argExpr->inferredType) {
                switch (argExpr->inferredType->kind) {
                    case TypeKind::INT:
                    case TypeKind::BOOL:
                        return "printf(\"%d\\n\", " + arg + ")";
                    case TypeKind::FLOAT:
                        return "printf(\"%f\\n\", " + arg + ")";
                    case TypeKind::STRING:
                        return "printf(\"%s\\n\", " + arg + ")";
                    default:
                        return "printf(\"%d\\n\", " + arg + ")";
                }
            }

            // Default to integer
            return "printf(\"%d\\n\", " + arg + ")";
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

std::string CCodeGenerator::generateAssignExpr(AssignExpr* expr) {
    std::string value = generateExpr(expr->value.get());
    return "(" + expr->name + " = " + value + ")";
}
