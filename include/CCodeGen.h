#pragma once
#include "AST.h"
#include <string>
#include <sstream>
#include <set>

class CCodeGenerator {
private:
    std::stringstream code;
    std::stringstream declarations;
    std::set<std::string> globalVars;
    int indentLevel = 0;
    int tempVarCounter = 0;
    int labelCounter = 0;

    void indent();
    void emit(const std::string& str);
    void emitLine(const std::string& str);
    std::string newTemp();
    std::string newLabel();

    void generateProgram(Program* program);
    void generateStmt(Stmt* stmt, bool needsSemicolon = true);
    void generateVarDecl(VarDecl* decl);
    void generateFunctionDecl(FunctionDecl* decl);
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
    std::string generateBlockExpr(BlockExpr* expr);

    std::string typeToC(std::shared_ptr<Type> type);
    std::string operatorToC(TokenType op);

public:
    CCodeGenerator();
    std::string generate(Program* program);
};
