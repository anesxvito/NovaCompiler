#include "../include/Parser.h"
#include "../include/Type.h"

Parser::Parser(const std::vector<Token>& tokens) : tokens(tokens) {}

Token Parser::advance() {
    if (!isAtEnd()) current++;
    return previous();
}

bool Parser::check(TokenType type) const {
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

bool Parser::match(std::initializer_list<TokenType> types) {
    for (TokenType type : types) {
        if (check(type)) {
            advance();
            return true;
        }
    }
    return false;
}

Token Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    Token errorToken = peek();
    error(errorToken, message);
    // Always advance to prevent infinite loops
    if (!isAtEnd()) advance();
    return errorToken;
}

void Parser::error(const Token& token, const std::string& message) {
    errors.push_back("Line " + std::to_string(token.line) + ":" +
                    std::to_string(token.column) + " - Parse error: " + message);
}

void Parser::synchronize() {
    advance();
    while (!isAtEnd()) {
        if (previous().type == TokenType::SEMICOLON) return;
        switch (peek().type) {
            case TokenType::FN:
            case TokenType::LET:
            case TokenType::CONST:
            case TokenType::IF:
            case TokenType::WHILE:
            case TokenType::RETURN:
                return;
            default:
                advance();
        }
    }
}

std::shared_ptr<Type> Parser::parseType() {
    // Array type: [int], [string], etc.
    if (match(TokenType::LBRACKET)) {
        auto elementType = parseType();
        consume(TokenType::RBRACKET, "Expected ']' after array element type");
        return Type::Array(elementType);
    }

    if (match(TokenType::TYPE_INT)) return Type::Int();
    if (match(TokenType::TYPE_FLOAT)) return Type::Float();
    if (match(TokenType::TYPE_STRING)) return Type::String();
    if (match(TokenType::TYPE_BOOL)) return Type::Bool();
    if (match(TokenType::TYPE_VOID)) return Type::Void();

    // Function type
    if (match(TokenType::FN)) {
        consume(TokenType::LPAREN, "Expected '(' after 'fn'");
        std::vector<std::shared_ptr<Type>> paramTypes;

        if (!check(TokenType::RPAREN)) {
            do {
                paramTypes.push_back(parseType());
            } while (match(TokenType::COMMA));
        }

        consume(TokenType::RPAREN, "Expected ')' after parameters");
        consume(TokenType::ARROW, "Expected '->' after function parameters");
        auto returnType = parseType();

        return Type::Function(paramTypes, returnType);
    }

    // Struct type (just a name, fields will be resolved in semantic analysis)
    if (check(TokenType::IDENTIFIER)) {
        Token name = advance();
        // Create a placeholder struct type - will be resolved in semantic analysis
        return Type::Struct(name.lexeme, {});
    }

    error(peek(), "Expected type");
    return Type::Unknown();
}

std::unique_ptr<Program> Parser::parse() {
    return program();
}

std::unique_ptr<Program> Parser::program() {
    std::vector<std::unique_ptr<Stmt>> statements;

    while (!isAtEnd()) {
        try {
            statements.push_back(declaration());
        } catch (...) {
            synchronize();
        }
    }

    return std::make_unique<Program>(std::move(statements));
}

std::unique_ptr<Stmt> Parser::declaration() {
    if (match({TokenType::LET, TokenType::CONST})) {
        return varDeclaration();
    }
    if (match(TokenType::FN)) {
        return functionDeclaration();
    }
    if (match(TokenType::STRUCT)) {
        return structDeclaration();
    }
    return statement();
}

std::unique_ptr<Stmt> Parser::varDeclaration() {
    bool isConst = previous().type == TokenType::CONST;
    Token name = consume(TokenType::IDENTIFIER, "Expected variable name");

    std::shared_ptr<Type> type = nullptr;
    if (match(TokenType::COLON)) {
        type = parseType();
    }

    std::unique_ptr<Expr> initializer = nullptr;
    if (match(TokenType::ASSIGN)) {
        initializer = expression();
    }

    consume(TokenType::SEMICOLON, "Expected ';' after variable declaration");

    return std::make_unique<VarDecl>(name.lexeme, type, std::move(initializer),
                                     isConst, name.line, name.column);
}

std::unique_ptr<Stmt> Parser::functionDeclaration() {
    Token name = consume(TokenType::IDENTIFIER, "Expected function name");

    consume(TokenType::LPAREN, "Expected '(' after function name");

    std::vector<FunctionDecl::Parameter> parameters;
    if (!check(TokenType::RPAREN)) {
        do {
            Token paramName = consume(TokenType::IDENTIFIER, "Expected parameter name");
            consume(TokenType::COLON, "Expected ':' after parameter name");
            auto paramType = parseType();
            parameters.push_back({paramName.lexeme, paramType});
        } while (match(TokenType::COMMA));
    }

    consume(TokenType::RPAREN, "Expected ')' after parameters");

    std::shared_ptr<Type> returnType = Type::Void();
    if (match(TokenType::ARROW)) {
        returnType = parseType();
    }

    consume(TokenType::LBRACE, "Expected '{' before function body");

    std::vector<std::unique_ptr<Stmt>> body;
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        body.push_back(declaration());
    }

    consume(TokenType::RBRACE, "Expected '}' after function body");

    return std::make_unique<FunctionDecl>(name.lexeme, std::move(parameters),
                                          returnType, std::move(body),
                                          name.line, name.column);
}

std::unique_ptr<Stmt> Parser::structDeclaration() {
    Token name = consume(TokenType::IDENTIFIER, "Expected struct name");

    consume(TokenType::LBRACE, "Expected '{' after struct name");

    std::vector<StructDecl::Field> fields;
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        Token fieldName = consume(TokenType::IDENTIFIER, "Expected field name");
        consume(TokenType::COLON, "Expected ':' after field name");
        auto fieldType = parseType();

        fields.push_back({fieldName.lexeme, fieldType});

        // Accept either semicolon or comma as field separator
        if (!check(TokenType::RBRACE)) {
            if (!match(TokenType::SEMICOLON) && !match(TokenType::COMMA)) {
                error(peek(), "Expected ';', ',', or '}' after struct field");
            }
        }
    }

    consume(TokenType::RBRACE, "Expected '}' after struct fields");

    return std::make_unique<StructDecl>(name.lexeme, std::move(fields),
                                        name.line, name.column);
}

std::unique_ptr<Stmt> Parser::statement() {
    if (match(TokenType::IF)) return ifStatement();
    if (match(TokenType::WHILE)) return whileStatement();
    if (match(TokenType::FOR)) return forStatement();
    if (match(TokenType::RETURN)) return returnStatement();
    if (match(TokenType::BREAK)) return breakStatement();
    if (match(TokenType::CONTINUE)) return continueStatement();
    if (match(TokenType::LBRACE)) return blockStatement();
    return expressionStatement();
}

std::unique_ptr<Stmt> Parser::blockStatement() {
    std::vector<std::unique_ptr<Stmt>> statements;

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        statements.push_back(declaration());
    }

    consume(TokenType::RBRACE, "Expected '}' after block");

    auto token = previous();
    return std::make_unique<BlockStmt>(std::move(statements), token.line, token.column);
}

std::unique_ptr<Stmt> Parser::ifStatement() {
    consume(TokenType::LPAREN, "Expected '(' after 'if'");
    auto condition = expression();
    consume(TokenType::RPAREN, "Expected ')' after condition");

    auto thenBranch = statement();
    std::unique_ptr<Stmt> elseBranch = nullptr;

    if (match(TokenType::ELSE)) {
        elseBranch = statement();
    }

    auto token = previous();
    return std::make_unique<IfStmt>(std::move(condition), std::move(thenBranch),
                                    std::move(elseBranch), token.line, token.column);
}

std::unique_ptr<Stmt> Parser::whileStatement() {
    consume(TokenType::LPAREN, "Expected '(' after 'while'");
    auto condition = expression();
    consume(TokenType::RPAREN, "Expected ')' after condition");

    auto body = statement();

    auto token = previous();
    return std::make_unique<WhileStmt>(std::move(condition), std::move(body),
                                       token.line, token.column);
}

std::unique_ptr<Stmt> Parser::forStatement() {
    Token forToken = previous();
    consume(TokenType::LPAREN, "Expected '(' after 'for'");

    // Parse initializer: can be var declaration or expression or empty
    std::unique_ptr<Stmt> initializer;
    if (match(TokenType::SEMICOLON)) {
        // No initializer
        initializer = nullptr;
    } else if (match(TokenType::LET) || match(TokenType::CONST)) {
        // Variable declaration
        initializer = varDeclaration();
    } else {
        // Expression statement
        auto expr = expression();
        consume(TokenType::SEMICOLON, "Expected ';' after loop initializer");
        initializer = std::make_unique<ExprStmt>(std::move(expr), expr->line, expr->column);
    }

    // Parse condition (optional)
    std::unique_ptr<Expr> condition;
    if (!check(TokenType::SEMICOLON)) {
        condition = expression();
    }
    consume(TokenType::SEMICOLON, "Expected ';' after loop condition");

    // Parse increment (optional)
    std::unique_ptr<Expr> increment;
    if (!check(TokenType::RPAREN)) {
        increment = expression();
    }
    consume(TokenType::RPAREN, "Expected ')' after for clauses");

    // Parse body
    auto body = statement();

    return std::make_unique<ForStmt>(std::move(initializer), std::move(condition),
                                     std::move(increment), std::move(body),
                                     forToken.line, forToken.column);
}

std::unique_ptr<Stmt> Parser::returnStatement() {
    Token keyword = previous();
    std::unique_ptr<Expr> value = nullptr;

    if (!check(TokenType::SEMICOLON)) {
        value = expression();
    }

    consume(TokenType::SEMICOLON, "Expected ';' after return value");

    return std::make_unique<ReturnStmt>(std::move(value), keyword.line, keyword.column);
}

std::unique_ptr<Stmt> Parser::breakStatement() {
    Token keyword = previous();
    consume(TokenType::SEMICOLON, "Expected ';' after 'break'");
    return std::make_unique<BreakStmt>(keyword.line, keyword.column);
}

std::unique_ptr<Stmt> Parser::continueStatement() {
    Token keyword = previous();
    consume(TokenType::SEMICOLON, "Expected ';' after 'continue'");
    return std::make_unique<ContinueStmt>(keyword.line, keyword.column);
}

std::unique_ptr<Stmt> Parser::expressionStatement() {
    auto expr = expression();
    consume(TokenType::SEMICOLON, "Expected ';' after expression");
    auto token = previous();
    return std::make_unique<ExprStmt>(std::move(expr), token.line, token.column);
}

std::unique_ptr<Expr> Parser::expression() {
    return assignment();
}

std::unique_ptr<Expr> Parser::assignment() {
    auto expr = logicalOr();

    if (match(TokenType::ASSIGN)) {
        Token equals = previous();
        auto value = assignment();

        if (auto* ident = dynamic_cast<Identifier*>(expr.get())) {
            return std::make_unique<AssignExpr>(ident->name, std::move(value),
                                               equals.line, equals.column);
        }

        // Handle member assignment: p.x = 10
        if (auto* member = dynamic_cast<MemberAccessExpr*>(expr.get())) {
            auto object = std::move(member->object);
            std::string memberName = member->memberName;
            return std::make_unique<MemberAssignExpr>(std::move(object), memberName,
                                                       std::move(value),
                                                       equals.line, equals.column);
        }

        // Handle array index assignment: arr[0] = 5
        if (auto* indexExpr = dynamic_cast<IndexExpr*>(expr.get())) {
            auto array = std::move(indexExpr->array);
            auto index = std::move(indexExpr->index);
            return std::make_unique<IndexAssignExpr>(std::move(array), std::move(index),
                                                     std::move(value), equals.line, equals.column);
        }

        error(equals, "Invalid assignment target");
    }

    // Compound assignments: +=, -=, *=, /=
    if (match({TokenType::PLUS_EQ, TokenType::MINUS_EQ, TokenType::STAR_EQ, TokenType::SLASH_EQ})) {
        Token op = previous();
        auto value = assignment();

        if (auto* ident = dynamic_cast<Identifier*>(expr.get())) {
            return std::make_unique<CompoundAssignExpr>(ident->name, op.type, std::move(value),
                                                        op.line, op.column);
        }

        // For now, compound assignment on members is not supported
        // User should write: obj.field = obj.field + value

        error(op, "Invalid compound assignment target");
    }

    return expr;
}

std::unique_ptr<Expr> Parser::logicalOr() {
    auto expr = logicalAnd();

    while (match(TokenType::OR)) {
        Token op = previous();
        auto right = logicalAnd();
        expr = std::make_unique<BinaryOp>(std::move(expr), op.type,
                                         std::move(right), op.line, op.column);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::logicalAnd() {
    auto expr = equality();

    while (match(TokenType::AND)) {
        Token op = previous();
        auto right = equality();
        expr = std::make_unique<BinaryOp>(std::move(expr), op.type,
                                         std::move(right), op.line, op.column);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::equality() {
    auto expr = comparison();

    while (match({TokenType::EQ, TokenType::NEQ})) {
        Token op = previous();
        auto right = comparison();
        expr = std::make_unique<BinaryOp>(std::move(expr), op.type,
                                         std::move(right), op.line, op.column);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::comparison() {
    auto expr = term();

    while (match({TokenType::GT, TokenType::GTE, TokenType::LT, TokenType::LTE})) {
        Token op = previous();
        auto right = term();
        expr = std::make_unique<BinaryOp>(std::move(expr), op.type,
                                         std::move(right), op.line, op.column);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::term() {
    auto expr = factor();

    while (match({TokenType::MINUS, TokenType::PLUS})) {
        Token op = previous();
        auto right = factor();
        expr = std::make_unique<BinaryOp>(std::move(expr), op.type,
                                         std::move(right), op.line, op.column);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::factor() {
    auto expr = unary();

    while (match({TokenType::SLASH, TokenType::STAR, TokenType::PERCENT})) {
        Token op = previous();
        auto right = unary();
        expr = std::make_unique<BinaryOp>(std::move(expr), op.type,
                                         std::move(right), op.line, op.column);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::unary() {
    if (match({TokenType::NOT, TokenType::MINUS})) {
        Token op = previous();
        auto right = unary();
        return std::make_unique<UnaryOp>(op.type, std::move(right), op.line, op.column);
    }

    // Prefix increment/decrement: ++x, --x
    if (match({TokenType::PLUS_PLUS, TokenType::MINUS_MINUS})) {
        Token op = previous();
        Token varName = consume(TokenType::IDENTIFIER, "Expected variable name after prefix operator");
        return std::make_unique<PrefixOp>(op.type, varName.lexeme, op.line, op.column);
    }

    return call();
}

std::unique_ptr<Expr> Parser::call() {
    auto expr = primary();

    while (true) {
        if (match(TokenType::LPAREN)) {
            Token paren = previous();
            std::vector<std::unique_ptr<Expr>> arguments;

            if (!check(TokenType::RPAREN)) {
                do {
                    arguments.push_back(expression());
                } while (match(TokenType::COMMA));
            }

            consume(TokenType::RPAREN, "Expected ')' after arguments");
            expr = std::make_unique<CallExpr>(std::move(expr), std::move(arguments),
                                             paren.line, paren.column);
        } else if (match(TokenType::DOT)) {
            Token dot = previous();
            Token memberName = consume(TokenType::IDENTIFIER, "Expected member name after '.'");
            expr = std::make_unique<MemberAccessExpr>(std::move(expr), memberName.lexeme,
                                                       dot.line, dot.column);
        } else if (match(TokenType::LBRACKET)) {
            Token bracket = previous();
            auto index = expression();
            consume(TokenType::RBRACKET, "Expected ']' after array index");
            expr = std::make_unique<IndexExpr>(std::move(expr), std::move(index),
                                               bracket.line, bracket.column);
        } else if (match({TokenType::PLUS_PLUS, TokenType::MINUS_MINUS})) {
            // Postfix increment/decrement: x++, x--
            Token op = previous();
            if (auto* ident = dynamic_cast<Identifier*>(expr.get())) {
                return std::make_unique<PostfixOp>(op.type, ident->name, op.line, op.column);
            } else {
                error(op, "Postfix operator requires a variable");
            }
        } else {
            break;
        }
    }

    return expr;
}

std::unique_ptr<Expr> Parser::primary() {
    if (match(TokenType::TRUE)) {
        Token token = previous();
        return std::make_unique<BoolLiteral>(true, token.line, token.column);
    }
    if (match(TokenType::FALSE)) {
        Token token = previous();
        return std::make_unique<BoolLiteral>(false, token.line, token.column);
    }
    if (match(TokenType::NIL)) {
        Token token = previous();
        return std::make_unique<NilLiteral>(token.line, token.column);
    }

    if (match(TokenType::INTEGER)) {
        Token token = previous();
        return std::make_unique<IntegerLiteral>(token.intValue, token.line, token.column);
    }

    if (match(TokenType::FLOAT)) {
        Token token = previous();
        return std::make_unique<FloatLiteral>(token.floatValue, token.line, token.column);
    }

    if (match(TokenType::STRING)) {
        Token token = previous();
        return std::make_unique<StringLiteral>(token.stringValue, token.line, token.column);
    }

    // Array literal: [1, 2, 3]
    if (match(TokenType::LBRACKET)) {
        Token bracket = previous();
        std::vector<std::unique_ptr<Expr>> elements;

        if (!check(TokenType::RBRACKET)) {
            do {
                elements.push_back(expression());
            } while (match(TokenType::COMMA));
        }

        consume(TokenType::RBRACKET, "Expected ' after array elements");
        return std::make_unique<ArrayLiteral>(std::move(elements), bracket.line, bracket.column);
    }

    if (match(TokenType::IDENTIFIER)) {
        Token token = previous();

        // Check for struct literal: Point { x: 10, y: 20 }
        // Only treat as struct literal if identifier starts with uppercase (struct name convention)
        if (check(TokenType::LBRACE) && !token.lexeme.empty() && isupper(token.lexeme[0])) {
            advance();  // consume '{'

            std::vector<StructLiteral::FieldInit> fields;
            while (!check(TokenType::RBRACE) && !isAtEnd()) {
                Token fieldName = consume(TokenType::IDENTIFIER, "Expected field name");
                consume(TokenType::COLON, "Expected ':' after field name");
                auto fieldValue = expression();

                fields.push_back({fieldName.lexeme, std::move(fieldValue)});

                if (!check(TokenType::RBRACE)) {
                    consume(TokenType::COMMA, "Expected ',' or '}' after field");
                }
            }

            consume(TokenType::RBRACE, "Expected '}' after struct fields");

            return std::make_unique<StructLiteral>(token.lexeme, std::move(fields),
                                                   token.line, token.column);
        }

        return std::make_unique<Identifier>(token.lexeme, token.line, token.column);
    }

    if (match(TokenType::LPAREN)) {
        auto expr = expression();
        consume(TokenType::RPAREN, "Expected ')' after expression");
        return expr;
    }

    // Block expression
    if (match(TokenType::LBRACE)) {
        Token bracket = previous();
        std::vector<std::unique_ptr<Stmt>> statements;
        while (!check(TokenType::RBRACE) && !isAtEnd()) {
            statements.push_back(declaration());
        }
        consume(TokenType::RBRACE, "Expected '}' after block expression");
        return std::make_unique<BlockExpr>(std::move(statements), bracket.line, bracket.column);
    }


    // Lambda expression
    if (match(TokenType::FN)) {
        return lambda();
    }

    // Match expression
    if (match(TokenType::MATCH)) {
        return matchExpr();
    }

    error(peek(), "Expected expression");
    return std::make_unique<IntegerLiteral>(0, 0, 0); // Error recovery
}

std::unique_ptr<Expr> Parser::lambda() {
    Token token = previous();
    consume(TokenType::LPAREN, "Expected '(' after 'fn'");

    std::vector<LambdaExpr::Parameter> parameters;
    if (!check(TokenType::RPAREN)) {
        do {
            Token paramName = consume(TokenType::IDENTIFIER, "Expected parameter name");
            consume(TokenType::COLON, "Expected ':' after parameter name");
            auto paramType = parseType();
            parameters.push_back({paramName.lexeme, paramType});
        } while (match(TokenType::COMMA));
    }

    consume(TokenType::RPAREN, "Expected ')' after parameters");

    std::shared_ptr<Type> returnType = Type::Void();
    if (match(TokenType::ARROW)) {
        returnType = parseType();
    }

    consume(TokenType::LBRACE, "Expected '{' before lambda body");

    std::vector<std::unique_ptr<Stmt>> body;
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        body.push_back(declaration());
    }

    consume(TokenType::RBRACE, "Expected '}' after lambda body");

    return std::make_unique<LambdaExpr>(std::move(parameters), returnType,
                                        std::move(body), token.line, token.column);
}

std::unique_ptr<Expr> Parser::matchArmExpression() {
    return assignment();
}

std::unique_ptr<Expr> Parser::matchExpr() {
    Token matchToken = previous();

    // Parse scrutinee (the expression being matched)
    auto scrutinee = expression();

    consume(TokenType::LBRACE, "Expected '{' after match expression");

    // Parse match arms
    std::vector<MatchExpr::MatchArm> arms;

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        // Parse pattern (literal or wildcard)
        std::unique_ptr<Expr> pattern;

        if (match(TokenType::UNDERSCORE)) {
            // Wildcard pattern
            Token wildcard = previous();
            pattern = std::make_unique<WildcardExpr>(wildcard.line, wildcard.column);
        } else {
            // Literal pattern (integer, string, bool, etc.)
            pattern = primary();
        }

        // Expect =>
        consume(TokenType::FAT_ARROW, "Expected '=>' after pattern");

        // Parse value expression
        auto value = matchArmExpression();

        // Add arm
        MatchExpr::MatchArm arm;
        arm.pattern = std::move(pattern);
        arm.value = std::move(value);
        arms.push_back(std::move(arm));

        // Optional comma
        if (!check(TokenType::RBRACE)) {
            if (!match(TokenType::COMMA)) {
                error(peek(), "Expected ',' or '}' after match arm");
            }
        }
    }

    consume(TokenType::RBRACE, "Expected '}' after match arms");

    return std::make_unique<MatchExpr>(std::move(scrutinee), std::move(arms),
                                       matchToken.line, matchToken.column);
}
