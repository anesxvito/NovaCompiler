#pragma once
#include <memory>
#include <vector>
#include <string>
#include "Token.h"

// Forward declarations
class Type;

// Base AST Node
class ASTNode {
public:
    int line, column;
    std::shared_ptr<Type> inferredType;

    ASTNode(int line = 0, int column = 0) : line(line), column(column) {}
    virtual ~ASTNode() = default;
};

// Expressions
class Expr : public ASTNode {
public:
    using ASTNode::ASTNode;
};

class IntegerLiteral : public Expr {
public:
    int value;
    IntegerLiteral(int value, int line, int column) : Expr(line, column), value(value) {}
};

class FloatLiteral : public Expr {
public:
    double value;
    FloatLiteral(double value, int line, int column) : Expr(line, column), value(value) {}
};

class StringLiteral : public Expr {
public:
    std::string value;
    StringLiteral(const std::string& value, int line, int column) : Expr(line, column), value(value) {}
};

class BoolLiteral : public Expr {
public:
    bool value;
    BoolLiteral(bool value, int line, int column) : Expr(line, column), value(value) {}
};

class NilLiteral : public Expr {
public:
    NilLiteral(int line, int column) : Expr(line, column) {}
};

class Identifier : public Expr {
public:
    std::string name;
    Identifier(const std::string& name, int line, int column) : Expr(line, column), name(name) {}
};

class BinaryOp : public Expr {
public:
    std::unique_ptr<Expr> left;
    TokenType op;
    std::unique_ptr<Expr> right;

    BinaryOp(std::unique_ptr<Expr> left, TokenType op, std::unique_ptr<Expr> right, int line, int column)
        : Expr(line, column), left(std::move(left)), op(op), right(std::move(right)) {}
};

class UnaryOp : public Expr {
public:
    TokenType op;
    std::unique_ptr<Expr> operand;

    UnaryOp(TokenType op, std::unique_ptr<Expr> operand, int line, int column)
        : Expr(line, column), op(op), operand(std::move(operand)) {}
};

class CallExpr : public Expr {
public:
    std::unique_ptr<Expr> callee;
    std::vector<std::unique_ptr<Expr>> arguments;

    CallExpr(std::unique_ptr<Expr> callee, std::vector<std::unique_ptr<Expr>> arguments, int line, int column)
        : Expr(line, column), callee(std::move(callee)), arguments(std::move(arguments)) {}
};

class AssignExpr : public Expr {
public:
    std::string name;
    std::unique_ptr<Expr> value;

    AssignExpr(const std::string& name, std::unique_ptr<Expr> value, int line, int column)
        : Expr(line, column), name(name), value(std::move(value)) {}
};

// Struct instantiation: Point { x: 10, y: 20 }
class StructLiteral : public Expr {
public:
    std::string structName;
    struct FieldInit {
        std::string name;
        std::unique_ptr<Expr> value;
    };
    std::vector<FieldInit> fields;

    StructLiteral(const std::string& structName, std::vector<FieldInit> fields, int line, int column)
        : Expr(line, column), structName(structName), fields(std::move(fields)) {}
};

// Member access: p.x
class MemberAccessExpr : public Expr {
public:
    std::unique_ptr<Expr> object;
    std::string memberName;

    MemberAccessExpr(std::unique_ptr<Expr> object, const std::string& memberName, int line, int column)
        : Expr(line, column), object(std::move(object)), memberName(memberName) {}
};

// Member assignment: p.x = 10
class MemberAssignExpr : public Expr {
public:
    std::unique_ptr<Expr> object;
    std::string memberName;
    std::unique_ptr<Expr> value;

    MemberAssignExpr(std::unique_ptr<Expr> object, const std::string& memberName,
                     std::unique_ptr<Expr> value, int line, int column)
        : Expr(line, column), object(std::move(object)), memberName(memberName),
          value(std::move(value)) {}
};

class LambdaExpr : public Expr {
public:
    struct Parameter {
        std::string name;
        std::shared_ptr<Type> type;
    };

    std::vector<Parameter> parameters;
    std::shared_ptr<Type> returnType;
    std::vector<std::unique_ptr<class Stmt>> body;
    std::vector<std::string> capturedVars;  // Variables captured from enclosing scope

    LambdaExpr(std::vector<Parameter> params, std::shared_ptr<Type> returnType,
               std::vector<std::unique_ptr<class Stmt>> body, int line, int column)
        : Expr(line, column), parameters(std::move(params)), returnType(returnType),
          body(std::move(body)) {}
};

// A block of statements that is treated as an expression.
class BlockExpr : public Expr {
public:
    std::vector<std::unique_ptr<Stmt>> statements;

    BlockExpr(std::vector<std::unique_ptr<Stmt>> stmts, int line, int column)
        : Expr(line, column), statements(std::move(stmts)) {}
};

// Statements
class Stmt : public ASTNode {
public:
    using ASTNode::ASTNode;
};

class ExprStmt : public Stmt {
public:
    std::unique_ptr<Expr> expression;
    ExprStmt(std::unique_ptr<Expr> expr, int line, int column)
        : Stmt(line, column), expression(std::move(expr)) {}
};

class VarDecl : public Stmt {
public:
    std::string name;
    std::shared_ptr<Type> type;
    std::unique_ptr<Expr> initializer;
    bool isConst;

    VarDecl(const std::string& name, std::shared_ptr<Type> type,
            std::unique_ptr<Expr> initializer, bool isConst, int line, int column)
        : Stmt(line, column), name(name), type(type),
          initializer(std::move(initializer)), isConst(isConst) {}
};

class FunctionDecl : public Stmt {
public:
    struct Parameter {
        std::string name;
        std::shared_ptr<Type> type;
    };

    std::string name;
    std::vector<Parameter> parameters;
    std::shared_ptr<Type> returnType;
    std::vector<std::unique_ptr<Stmt>> body;

    FunctionDecl(const std::string& name, std::vector<Parameter> params,
                 std::shared_ptr<Type> returnType, std::vector<std::unique_ptr<Stmt>> body,
                 int line, int column)
        : Stmt(line, column), name(name), parameters(std::move(params)),
          returnType(returnType), body(std::move(body)) {}
};

class BlockStmt : public Stmt {
public:
    std::vector<std::unique_ptr<Stmt>> statements;

    BlockStmt(std::vector<std::unique_ptr<Stmt>> stmts, int line, int column)
        : Stmt(line, column), statements(std::move(stmts)) {}
};

class IfStmt : public Stmt {
public:
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> thenBranch;
    std::unique_ptr<Stmt> elseBranch;

    IfStmt(std::unique_ptr<Expr> condition, std::unique_ptr<Stmt> thenBranch,
           std::unique_ptr<Stmt> elseBranch, int line, int column)
        : Stmt(line, column), condition(std::move(condition)),
          thenBranch(std::move(thenBranch)), elseBranch(std::move(elseBranch)) {}
};

class WhileStmt : public Stmt {
public:
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> body;

    WhileStmt(std::unique_ptr<Expr> condition, std::unique_ptr<Stmt> body, int line, int column)
        : Stmt(line, column), condition(std::move(condition)), body(std::move(body)) {}
};

class ForStmt : public Stmt {
public:
    std::unique_ptr<Stmt> initializer;  // Can be VarDecl or ExprStmt
    std::unique_ptr<Expr> condition;     // Can be null for infinite loop
    std::unique_ptr<Expr> increment;     // Can be null
    std::unique_ptr<Stmt> body;

    ForStmt(std::unique_ptr<Stmt> initializer, std::unique_ptr<Expr> condition,
            std::unique_ptr<Expr> increment, std::unique_ptr<Stmt> body, int line, int column)
        : Stmt(line, column), initializer(std::move(initializer)), condition(std::move(condition)),
          increment(std::move(increment)), body(std::move(body)) {}
};

class ReturnStmt : public Stmt {
public:
    std::unique_ptr<Expr> value;

    ReturnStmt(std::unique_ptr<Expr> value, int line, int column)
        : Stmt(line, column), value(std::move(value)) {}
};

class BreakStmt : public Stmt {
public:
    BreakStmt(int line, int column) : Stmt(line, column) {}
};

class ContinueStmt : public Stmt {
public:
    ContinueStmt(int line, int column) : Stmt(line, column) {}
};

// Pattern matching
class MatchExpr : public Expr {
public:
    struct MatchArm {
        std::unique_ptr<Expr> pattern;  // Pattern to match (literal or wildcard)
        std::unique_ptr<Expr> value;    // Value to return if matched
    };

    std::unique_ptr<Expr> scrutinee;  // Expression being matched
    std::vector<MatchArm> arms;        // Match arms

    MatchExpr(std::unique_ptr<Expr> scrutinee, std::vector<MatchArm> arms, int line, int column)
        : Expr(line, column), scrutinee(std::move(scrutinee)), arms(std::move(arms)) {}
};

// Wildcard pattern: _
class WildcardExpr : public Expr {
public:
    WildcardExpr(int line, int column) : Expr(line, column) {}
};

// Struct declaration: struct Point { x: int, y: int }
class StructDecl : public Stmt {
public:
    struct Field {
        std::string name;
        std::shared_ptr<Type> type;
    };

    std::string name;
    std::vector<Field> fields;

    StructDecl(const std::string& name, std::vector<Field> fields, int line, int column)
        : Stmt(line, column), name(name), fields(std::move(fields)) {}
};

// Program (root node)
class Program : public ASTNode {
public:
    std::vector<std::unique_ptr<Stmt>> statements;

    Program(std::vector<std::unique_ptr<Stmt>> stmts)
        : statements(std::move(stmts)) {}
};

// Array literal: [1, 2, 3]
class ArrayLiteral : public Expr {
public:
    std::vector<std::unique_ptr<Expr>> elements;

    ArrayLiteral(std::vector<std::unique_ptr<Expr>> elements, int line, int column)
        : Expr(line, column), elements(std::move(elements)) {}
};

// Array indexing: arr[0]
class IndexExpr : public Expr {
public:
    std::unique_ptr<Expr> array;
    std::unique_ptr<Expr> index;

    IndexExpr(std::unique_ptr<Expr> array, std::unique_ptr<Expr> index, int line, int column)
        : Expr(line, column), array(std::move(array)), index(std::move(index)) {}
};

// Array index assignment: arr[0] = 5
class IndexAssignExpr : public Expr {
public:
    std::unique_ptr<Expr> array;
    std::unique_ptr<Expr> index;
    std::unique_ptr<Expr> value;

    IndexAssignExpr(std::unique_ptr<Expr> array, std::unique_ptr<Expr> index,
                    std::unique_ptr<Expr> value, int line, int column)
        : Expr(line, column), array(std::move(array)), index(std::move(index)),
          value(std::move(value)) {}
};

// Prefix increment/decrement: ++x, --x
class PrefixOp : public Expr {
public:
    TokenType op;  // PLUS_PLUS or MINUS_MINUS
    std::string varName;

    PrefixOp(TokenType op, const std::string& varName, int line, int column)
        : Expr(line, column), op(op), varName(varName) {}
};

// Postfix increment/decrement: x++, x--
class PostfixOp : public Expr {
public:
    TokenType op;  // PLUS_PLUS or MINUS_MINUS
    std::string varName;

    PostfixOp(TokenType op, const std::string& varName, int line, int column)
        : Expr(line, column), op(op), varName(varName) {}
};

// Compound assignment: +=, -=, *=, /=
class CompoundAssignExpr : public Expr {
public:
    std::string name;
    TokenType op;  // PLUS_EQ, MINUS_EQ, STAR_EQ, SLASH_EQ
    std::unique_ptr<Expr> value;

    CompoundAssignExpr(const std::string& name, TokenType op, std::unique_ptr<Expr> value,
                       int line, int column)
        : Expr(line, column), name(name), op(op), value(std::move(value)) {}
};

