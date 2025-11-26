#pragma once
#include "AST.h"
#include <string>
#include <sstream>
#include <unordered_map>
#include <vector>

// LLVM IR Code Generator
// Generates LLVM Intermediate Representation
class LLVMCodeGenerator {
private:
    std::stringstream code;
    int indentLevel = 0;
    int tempCounter = 0;
    int labelCounter = 0;
    int stringCounter = 0;
    std::unordered_map<std::string, std::string> varToRegister;
    std::unordered_map<std::string, std::shared_ptr<Type>> varTypes;

    // Store string constants for emission in header
    struct StringConstant {
        std::string name;
        std::string value;
        int length;
    };
    std::vector<StringConstant> stringConstants;

    void indent();
    void emit(const std::string& str);
    void emitLine(const std::string& str);

    std::string newTemp();
    std::string newLabel(const std::string& prefix);
    std::string getLLVMType(Type* type);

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

    std::string generateExpr(Expr* expr);
    std::string generateIntegerLiteral(IntegerLiteral* expr);
    std::string generateFloatLiteral(FloatLiteral* expr);
    std::string generateStringLiteral(StringLiteral* expr);
    std::string generateBoolLiteral(BoolLiteral* expr);
    std::string generateNilLiteral(NilLiteral* expr);
    std::string generateIdentifier(Identifier* expr);
    std::string generateBinaryOp(BinaryOp* expr);
    std::string generateUnaryOp(UnaryOp* expr);
    std::string generateCallExpr(CallExpr* expr);
    std::string generateAssignExpr(AssignExpr* expr);

    std::string operatorToLLVM(TokenType op, Type* type);

public:
    LLVMCodeGenerator();
    std::string generate(Program* program);
};
