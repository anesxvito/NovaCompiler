#include "../include/Lexer.h"
#include <cctype>

Lexer::Lexer(const std::string& source) : source(source) {}

char Lexer::advance() {
    column++;
    return source[current++];
}

char Lexer::peek() const {
    if (isAtEnd()) return '\0';
    return source[current];
}

char Lexer::peekNext() const {
    if (current + 1 >= source.length()) return '\0';
    return source[current + 1];
}

bool Lexer::match(char expected) {
    if (isAtEnd()) return false;
    if (source[current] != expected) return false;
    current++;
    column++;
    return true;
}

void Lexer::addToken(TokenType type) {
    std::string text = source.substr(start, current - start);
    tokens.push_back(Token(type, text, line, column - text.length()));
}

void Lexer::addToken(TokenType type, const std::string& lexeme) {
    tokens.push_back(Token(type, lexeme, line, column - lexeme.length()));
}

void Lexer::error(const std::string& message) {
    errors.push_back("Line " + std::to_string(line) + ":" + std::to_string(column) +
                    " - Error: " + message);
}

void Lexer::skipWhitespace() {
    while (!isAtEnd()) {
        char c = peek();
        switch (c) {
            case ' ':
            case '\r':
            case '\t':
                advance();
                break;
            case '\n':
                line++;
                column = 0;
                advance();
                break;
            case '/':
                if (peekNext() == '/') {
                    skipComment();
                } else {
                    return;
                }
                break;
            default:
                return;
        }
    }
}

void Lexer::skipComment() {
    while (peek() != '\n' && !isAtEnd()) {
        advance();
    }
}

void Lexer::string() {
    std::string value;
    while (peek() != '"' && !isAtEnd()) {
        if (peek() == '\n') {
            line++;
            column = 0;
        }
        if (peek() == '\\') {
            advance();
            char escaped = advance();
            switch (escaped) {
                case 'n': value += '\n'; break;
                case 't': value += '\t'; break;
                case 'r': value += '\r'; break;
                case '\\': value += '\\'; break;
                case '"': value += '"'; break;
                default: value += escaped; break;
            }
        } else {
            value += advance();
        }
    }

    if (isAtEnd()) {
        error("Unterminated string");
        return;
    }

    advance(); // Closing "

    Token token(TokenType::STRING, value, line, column - value.length() - 2);
    token.stringValue = value;
    tokens.push_back(token);
}

void Lexer::number() {
    while (isdigit(peek())) advance();

    bool isFloat = false;
    if (peek() == '.' && isdigit(peekNext())) {
        isFloat = true;
        advance(); // consume '.'
        while (isdigit(peek())) advance();
    }

    std::string text = source.substr(start, current - start);
    if (isFloat) {
        Token token(TokenType::FLOAT, text, line, column - text.length());
        token.floatValue = std::stod(text);
        tokens.push_back(token);
    } else {
        Token token(TokenType::INTEGER, text, line, column - text.length());
        token.intValue = std::stoi(text);
        tokens.push_back(token);
    }
}

void Lexer::identifier() {
    while (isalnum(peek()) || peek() == '_') advance();

    std::string text = source.substr(start, current - start);

    // Check for standalone underscore (wildcard pattern)
    if (text == "_") {
        addToken(TokenType::UNDERSCORE, text);
        return;
    }

    // Check if it's a keyword
    auto it = keywords.find(text);
    TokenType type = (it != keywords.end()) ? it->second : TokenType::IDENTIFIER;

    addToken(type, text);
}

void Lexer::scanToken() {
    char c = advance();

    switch (c) {
        // Single character tokens
        case '(': addToken(TokenType::LPAREN); break;
        case ')': addToken(TokenType::RPAREN); break;
        case '{': addToken(TokenType::LBRACE); break;
        case '}': addToken(TokenType::RBRACE); break;
        case '[': addToken(TokenType::LBRACKET); break;
        case ']': addToken(TokenType::RBRACKET); break;
        case ',': addToken(TokenType::COMMA); break;
        case '.': addToken(TokenType::DOT); break;
        case ';': addToken(TokenType::SEMICOLON); break;
        case '%': addToken(TokenType::PERCENT); break;

        // One or two character tokens
        case '+':
            if (match('+')) {
                addToken(TokenType::PLUS_PLUS);
            } else if (match('=')) {
                addToken(TokenType::PLUS_EQ);
            } else {
                addToken(TokenType::PLUS);
            }
            break;
        case '-':
            if (match('-')) {
                addToken(TokenType::MINUS_MINUS);
            } else if (match('=')) {
                addToken(TokenType::MINUS_EQ);
            } else if (match('>')) {
                addToken(TokenType::ARROW);
            } else {
                addToken(TokenType::MINUS);
            }
            break;
        case '*':
            addToken(match('=') ? TokenType::STAR_EQ : TokenType::STAR);
            break;
        case '/':
            addToken(match('=') ? TokenType::SLASH_EQ : TokenType::SLASH);
            break;
        case '!':
            addToken(match('=') ? TokenType::NEQ : TokenType::NOT);
            break;
        case '=':
            if (match('=')) {
                addToken(TokenType::EQ);
            } else if (match('>')) {
                addToken(TokenType::FAT_ARROW);
            } else {
                addToken(TokenType::ASSIGN);
            }
            break;
        case '<':
            addToken(match('=') ? TokenType::LTE : TokenType::LT);
            break;
        case '>':
            addToken(match('=') ? TokenType::GTE : TokenType::GT);
            break;
        case '&':
            if (match('&')) {
                addToken(TokenType::AND);
            } else {
                error("Unexpected character '&'");
            }
            break;
        case '|':
            if (match('|')) {
                addToken(TokenType::OR);
            } else {
                error("Unexpected character '|'");
            }
            break;
        case ':':
            addToken(match(':') ? TokenType::DOUBLE_COLON : TokenType::COLON);
            break;

        // Literals
        case '"': string(); break;

        default:
            if (isdigit(c)) {
                number();
            } else if (isalpha(c) || c == '_') {
                identifier();
            } else {
                error(std::string("Unexpected character: '") + c + "'");
            }
            break;
    }
}

std::vector<Token> Lexer::scanTokens() {
    while (!isAtEnd()) {
        start = current;
        skipWhitespace();
        if (!isAtEnd()) {
            start = current;
            scanToken();
        }
    }

    tokens.push_back(Token(TokenType::END_OF_FILE, "", line, column));
    return tokens;
}
