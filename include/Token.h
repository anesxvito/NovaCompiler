#pragma once
#include <string>
#include <map>

enum class TokenType {
    // Literals
    INTEGER, FLOAT, STRING, TRUE, FALSE, NIL,

    // Identifiers and keywords
    IDENTIFIER,
    LET, CONST, FN, IF, ELSE, WHILE, FOR, RETURN, BREAK, CONTINUE,
    STRUCT, ENUM, MATCH, IMPORT, EXPORT,

    // Types
    TYPE_INT, TYPE_FLOAT, TYPE_STRING, TYPE_BOOL, TYPE_VOID,

    // Operators
    PLUS, MINUS, STAR, SLASH, PERCENT,
    EQ, NEQ, LT, GT, LTE, GTE,
    AND, OR, NOT,
    ASSIGN, PLUS_EQ, MINUS_EQ, STAR_EQ, SLASH_EQ,
    PLUS_PLUS, MINUS_MINUS,
    ARROW, FAT_ARROW,

    // Delimiters
    LPAREN, RPAREN, LBRACE, RBRACE, LBRACKET, RBRACKET,
    SEMICOLON, COMMA, DOT, COLON, DOUBLE_COLON,
    UNDERSCORE,

    // Special
    END_OF_FILE, INVALID
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int column;

    // For literals
    union {
        int intValue;
        double floatValue;
    };
    std::string stringValue;

    Token(TokenType type = TokenType::INVALID, std::string lexeme = "", int line = 0, int column = 0)
        : type(type), lexeme(lexeme), line(line), column(column), intValue(0) {}
};

// Keyword map
static const std::map<std::string, TokenType> keywords = {
    {"let", TokenType::LET},
    {"const", TokenType::CONST},
    {"fn", TokenType::FN},
    {"if", TokenType::IF},
    {"else", TokenType::ELSE},
    {"while", TokenType::WHILE},
    {"for", TokenType::FOR},
    {"return", TokenType::RETURN},
    {"break", TokenType::BREAK},
    {"continue", TokenType::CONTINUE},
    {"struct", TokenType::STRUCT},
    {"enum", TokenType::ENUM},
    {"match", TokenType::MATCH},
    {"import", TokenType::IMPORT},
    {"export", TokenType::EXPORT},
    {"true", TokenType::TRUE},
    {"false", TokenType::FALSE},
    {"nil", TokenType::NIL},
    {"int", TokenType::TYPE_INT},
    {"float", TokenType::TYPE_FLOAT},
    {"string", TokenType::TYPE_STRING},
    {"bool", TokenType::TYPE_BOOL},
    {"void", TokenType::TYPE_VOID}
};
