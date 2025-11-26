#pragma once
#include "AST.h"
#include "Bytecode.h"
#include <map>
#include <vector>

class CodeGenerator {
private:
    BytecodeChunk chunk;
    std::map<std::string, int> globals;
    std::vector<std::map<std::string, int>> locals;
    int localCount = 0;

    // Loop context for break/continue
    struct LoopContext {
        int continueTarget;  // Jump target for continue (loop start or increment)
        std::vector<int> breakJumps;  // Positions of break jumps to patch later
    };
    std::vector<LoopContext> loopStack;
    std::string currentFunctionName;

    void beginScope();
    void endScope();
    int declareLocal(const std::string& name);
    int resolveLocal(const std::string& name);
    int resolveGlobal(const std::string& name);

    void generateProgram(Program* program);
    void generateStmt(Stmt* stmt);
    void generateVarDecl(VarDecl* decl);
    void generateFunctionDecl(FunctionDecl* decl);
    void generateStructDecl(StructDecl* decl);
    void generateBlockStmt(BlockStmt* stmt);
    void generateIfStmt(IfStmt* stmt);
    void generateWhileStmt(WhileStmt* stmt);
    void generateForStmt(ForStmt* stmt);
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
    void generateStructLiteral(StructLiteral* expr);
    void generateMemberAccessExpr(MemberAccessExpr* expr);
    void generateMemberAssignExpr(MemberAssignExpr* expr);
    void generateArrayLiteral(ArrayLiteral* expr);
    void generateIndexExpr(IndexExpr* expr);
    void generateIndexAssignExpr(IndexAssignExpr* expr);
    void generatePrefixOp(PrefixOp* expr);
    void generatePostfixOp(PostfixOp* expr);
    void generateCompoundAssignExpr(CompoundAssignExpr* expr);
    void generateLambdaExpr(LambdaExpr* expr);
    void generateMatchExpr(MatchExpr* expr);
    void generateWildcardExpr(WildcardExpr* expr);
    void generateBlockExpr(BlockExpr* expr);

    // Patch jump instruction
    void patchJump(int offset);

    // Lambda counter for unique names
    int lambdaCounter = 0;

public:
    CodeGenerator();
    BytecodeChunk generate(Program* program);
};
