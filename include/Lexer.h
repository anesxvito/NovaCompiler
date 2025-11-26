#pragma once
#include "Token.h"
#include <vector>
#include <string>

class Lexer {
private:
    std::string source;
    std::vector<Token> tokens;
    int start = 0;
    int current = 0;
    int line = 1;
    int column = 1;

    bool isAtEnd() const { return current >= source.length(); }
    char advance();
    char peek() const;
    char peekNext() const;
    bool match(char expected);

    void addToken(TokenType type);
    void addToken(TokenType type, const std::string& lexeme);

    void scanToken();
    void string();
    void number();
    void identifier();
    void skipWhitespace();
    void skipComment();

public:
    Lexer(const std::string& source);
    std::vector<Token> scanTokens();

    // Error handling
    std::vector<std::string> errors;
    void error(const std::string& message);
};
