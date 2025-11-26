#pragma once
#include "AST.h"
#include <string>
#include <sstream>
#include <unordered_map>
#include <vector>

// WebAssembly Text Format (WAT) Code Generator
// Generates .wat files that can be converted to .wasm
class WASMCodeGenerator {
private:
    std::stringstream code;
    int indentLevel = 0;
    int localCounter = 0;
    int labelCounter = 0;

    std::unordered_map<std::string, int> varToLocal;
    std::vector<std::string> localVars;

    void indent();
    void emit(const std::string& str);
    void emitLine(const std::string& str);

    std::string newLocal(const std::string& name);
    std::string newLabel(const std::string& prefix);
    std::string getWASMType(Type* type);

    // Code generation
    void generateProgram(Program* program);
    void generateStmt(Stmt* stmt);
    void generateVarDecl(VarDecl* decl);
    void generateBlockStmt(BlockStmt* stmt);
    void generateIfStmt(IfStmt* stmt);
    void generateWhileStmt(WhileStmt* stmt);
    void generateReturnStmt(ReturnStmt* stmt);
    void generateBreakStmt(BreakStmt* stmt);
    void generateContinueStmt(ContinueStmt* stmt);
    void generateExprStmt(ExprStmt* stmt);

    void generateExpr(Expr* expr);
    void generateIntegerLiteral(IntegerLiteral* expr);
    void generateFloatLiteral(FloatLiteral* expr);
    void generateStringLiteral(StringLiteral* expr);
    void generateBoolLiteral(BoolLiteral* expr);
    void generateNilLiteral(NilLiteral* expr);
    void generateIdentifier(Identifier* expr);
    void generateBinaryOp(BinaryOp* expr);
    void generateUnaryOp(UnaryOp* expr);
    void generateCallExpr(CallExpr* expr);
    void generateAssignExpr(AssignExpr* expr);

public:
    WASMCodeGenerator();
    std::string generate(Program* program);
};
