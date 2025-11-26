#pragma once
#include "AST.h"
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>

class Optimizer {
private:
    bool changed = false;
    int passNumber = 0;

    // Optimization statistics
    int constantFolds = 0;
    int algebraicSimplifications = 0;
    int deadCodeEliminations = 0;
    int commonSubexprEliminations = 0;
    int loopOptimizations = 0;

    // CSE (Common Subexpression Elimination) tracking
    std::unordered_map<std::string, std::string> exprToVar;
    std::unordered_set<std::string> availableExprs;

    // Dead code tracking
    std::unordered_set<std::string> usedVariables;
    std::unordered_set<std::string> definedVariables;

    std::unique_ptr<Expr> optimizeExpr(std::unique_ptr<Expr> expr);
    std::unique_ptr<Expr> constantFolding(BinaryOp* binOp);
    std::unique_ptr<Expr> optimizeBinaryOp(std::unique_ptr<BinaryOp> binOp);
    std::unique_ptr<Expr> optimizeUnaryOp(std::unique_ptr<UnaryOp> unOp);

    void optimizeStmt(Stmt* stmt);
    void optimizeVarDecl(VarDecl* decl);
    void optimizeFunctionDecl(FunctionDecl* decl);
    void optimizeBlockStmt(BlockStmt* stmt);
    void optimizeIfStmt(IfStmt* stmt);
    void optimizeWhileStmt(WhileStmt* stmt);
    void optimizeExprStmt(ExprStmt* stmt);

    // Advanced optimizations
    void deadCodeElimination(Program* program);
    void commonSubexpressionElimination(Program* program);
    void loopInvariantCodeMotion(WhileStmt* stmt);
    void strengthReduction(std::unique_ptr<Expr>& expr);

    // Helper functions
    std::string exprToString(Expr* expr);
    void collectVariableUsage(Expr* expr);
    void collectVariableUsage(Stmt* stmt);
    bool isConstantExpr(Expr* expr);
    bool hasSideEffects(Expr* expr);

public:
    void optimize(Program* program);
    void printOptimizationStats();
};
