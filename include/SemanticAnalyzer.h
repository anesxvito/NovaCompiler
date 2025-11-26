#pragma once
#include "AST.h"
#include "Type.h"
#include <map>
#include <vector>
#include <string>

class SemanticAnalyzer {
private:
    struct Symbol {
        std::string name;
        std::shared_ptr<Type> type;
        bool isConst;
        bool isInitialized;
    };

    std::vector<std::map<std::string, Symbol>> scopes;
    std::shared_ptr<Type> currentFunctionReturnType;
    int loopDepth = 0;

    // Struct type registry
    std::map<std::string, std::shared_ptr<Type>> structTypes;

    void beginScope();
    void endScope();
    void define(const std::string& name, std::shared_ptr<Type> type, bool isConst);
    Symbol* resolve(const std::string& name);
    std::shared_ptr<Type> resolveType(std::shared_ptr<Type> type);

    // Type checking
    void checkType(std::shared_ptr<Type> expected, std::shared_ptr<Type> actual,
                   int line, int column, const std::string& message);
    std::shared_ptr<Type> inferBinaryOpType(TokenType op, std::shared_ptr<Type> left,
                                            std::shared_ptr<Type> right);

    // Visit methods
    void analyzeProgram(Program* program);
    void analyzeStmt(Stmt* stmt);
    void analyzeVarDecl(VarDecl* decl);
    void analyzeFunctionDecl(FunctionDecl* decl);
    void analyzeStructDecl(StructDecl* decl);
    void analyzeBlockStmt(BlockStmt* stmt);
    void analyzeIfStmt(IfStmt* stmt);
    void analyzeWhileStmt(WhileStmt* stmt);
    void analyzeForStmt(ForStmt* stmt);
    void analyzeReturnStmt(ReturnStmt* stmt);
    void analyzeBreakStmt(BreakStmt* stmt);
    void analyzeContinueStmt(ContinueStmt* stmt);
    void analyzeExprStmt(ExprStmt* stmt);

    std::shared_ptr<Type> analyzeExpr(Expr* expr);
    std::shared_ptr<Type> analyzeIntegerLiteral(IntegerLiteral* expr);
    std::shared_ptr<Type> analyzeFloatLiteral(FloatLiteral* expr);
    std::shared_ptr<Type> analyzeStringLiteral(StringLiteral* expr);
    std::shared_ptr<Type> analyzeBoolLiteral(BoolLiteral* expr);
    std::shared_ptr<Type> analyzeNilLiteral(NilLiteral* expr);
    std::shared_ptr<Type> analyzeIdentifier(Identifier* expr);
    std::shared_ptr<Type> analyzeBinaryOp(BinaryOp* expr);
    std::shared_ptr<Type> analyzeUnaryOp(UnaryOp* expr);
    std::shared_ptr<Type> analyzeCallExpr(CallExpr* expr);
    std::shared_ptr<Type> analyzeAssignExpr(AssignExpr* expr);
    std::shared_ptr<Type> analyzeLambdaExpr(LambdaExpr* expr);
    std::shared_ptr<Type> analyzeStructLiteral(StructLiteral* expr);
    std::shared_ptr<Type> analyzeMemberAccessExpr(MemberAccessExpr* expr);
    std::shared_ptr<Type> analyzeMemberAssignExpr(MemberAssignExpr* expr);
    std::shared_ptr<Type> analyzeArrayLiteral(ArrayLiteral* expr);
    std::shared_ptr<Type> analyzeIndexExpr(IndexExpr* expr);
    std::shared_ptr<Type> analyzeIndexAssignExpr(IndexAssignExpr* expr);
    std::shared_ptr<Type> analyzePrefixOp(PrefixOp* expr);
    std::shared_ptr<Type> analyzePostfixOp(PostfixOp* expr);
    std::shared_ptr<Type> analyzeCompoundAssignExpr(CompoundAssignExpr* expr);
    std::shared_ptr<Type> analyzeMatchExpr(MatchExpr* expr);
    std::shared_ptr<Type> analyzeWildcardExpr(WildcardExpr* expr);

public:
    SemanticAnalyzer();
    void analyze(Program* program);

    // Error handling
    std::vector<std::string> errors;
    void error(int line, int column, const std::string& message);
};
