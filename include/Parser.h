#pragma once
#include "Token.h"
#include "AST.h"
#include <vector>
#include <memory>

class Parser {
private:
    std::vector<Token> tokens;
    int current = 0;

    bool isAtEnd() const { return peek().type == TokenType::END_OF_FILE; }
    Token peek() const { return tokens[current]; }
    Token previous() const { return tokens[current - 1]; }
    Token advance();
    bool check(TokenType type) const;
    bool match(TokenType type);
    bool match(std::initializer_list<TokenType> types);
    Token consume(TokenType type, const std::string& message);

    // Parsing methods
    std::unique_ptr<Program> program();
    std::unique_ptr<Stmt> declaration();
    std::unique_ptr<Stmt> varDeclaration();
    std::unique_ptr<Stmt> functionDeclaration();
    std::unique_ptr<Stmt> structDeclaration();
    std::unique_ptr<Stmt> statement();
    std::unique_ptr<Stmt> blockStatement();
    std::unique_ptr<Stmt> ifStatement();
    std::unique_ptr<Stmt> whileStatement();
    std::unique_ptr<Stmt> forStatement();
    std::unique_ptr<Stmt> returnStatement();
    std::unique_ptr<Stmt> breakStatement();
    std::unique_ptr<Stmt> continueStatement();
    std::unique_ptr<Stmt> expressionStatement();

    std::unique_ptr<Expr> expression();
    std::unique_ptr<Expr> assignment();
    std::unique_ptr<Expr> logicalOr();
    std::unique_ptr<Expr> logicalAnd();
    std::unique_ptr<Expr> equality();
    std::unique_ptr<Expr> comparison();
    std::unique_ptr<Expr> term();
    std::unique_ptr<Expr> factor();
    std::unique_ptr<Expr> unary();
    std::unique_ptr<Expr> call();
    std::unique_ptr<Expr> primary();
    std::unique_ptr<Expr> lambda();
    std::unique_ptr<Expr> matchExpr();
    std::unique_ptr<Expr> matchArmExpression();

    std::shared_ptr<Type> parseType();

public:
    Parser(const std::vector<Token>& tokens);
    std::unique_ptr<Program> parse();

    // Error handling
    std::vector<std::string> errors;
    void error(const Token& token, const std::string& message);
    void synchronize();
};
