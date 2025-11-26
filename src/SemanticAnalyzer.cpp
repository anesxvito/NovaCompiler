#include "../include/SemanticAnalyzer.h"
#include <set>
#include <algorithm>
#include <iostream>

SemanticAnalyzer::SemanticAnalyzer() {
    beginScope(); // Global scope

    // Define built-in functions
    // print: fn(any) -> void (we'll accept any type for simplicity)
    auto printType = Type::Function({Type::Int()}, Type::Void());
    define("print", printType, true);

    // Math functions
    auto absType = Type::Function({Type::Int()}, Type::Int());
    define("abs", absType, true);

    auto maxType = Type::Function({Type::Int(), Type::Int()}, Type::Int());
    define("max", maxType, true);

    auto minType = Type::Function({Type::Int(), Type::Int()}, Type::Int());
    define("min", minType, true);

    // String conversion functions
    auto parseIntType = Type::Function({Type::String()}, Type::Int());
    define("parseInt", parseIntType, true);

    auto toStringType = Type::Function({Type::Int()}, Type::String());
    define("toString", toStringType, true);

    // String manipulation functions
    auto toUpperType = Type::Function({Type::String()}, Type::String());
    define("toUpper", toUpperType, true);

    auto toLowerType = Type::Function({Type::String()}, Type::String());
    define("toLower", toLowerType, true);
}

void SemanticAnalyzer::beginScope() {
    scopes.push_back(std::map<std::string, Symbol>());
}

void SemanticAnalyzer::endScope() {
    scopes.pop_back();
}

void SemanticAnalyzer::define(const std::string& name, std::shared_ptr<Type> type, bool isConst) {
    if (scopes.empty()) {
        error(0, 0, "Internal error: No scope available");
        return;
    }

    auto& currentScope = scopes.back();
    if (currentScope.find(name) != currentScope.end()) {
        error(0, 0, "Variable '" + name + "' already defined in this scope");
        return;
    }

    Symbol sym;
    sym.name = name;
    sym.type = type;
    sym.isConst = isConst;
    sym.isInitialized = true;

    currentScope[name] = sym;
}

SemanticAnalyzer::Symbol* SemanticAnalyzer::resolve(const std::string& name) {
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) {
            return &found->second;
        }
    }
    return nullptr;
}

void SemanticAnalyzer::error(int line, int column, const std::string& message) {
    errors.push_back("Line " + std::to_string(line) + ":" + std::to_string(column) +
                    " - Semantic error: " + message);
}

void SemanticAnalyzer::checkType(std::shared_ptr<Type> expected, std::shared_ptr<Type> actual,
                                 int line, int column, const std::string& message) {
    if (!expected->equals(*actual)) {
        error(line, column, message + ". Expected " + expected->toString() +
              ", got " + actual->toString());
    }
}

std::shared_ptr<Type> SemanticAnalyzer::inferBinaryOpType(TokenType op,
                                                          std::shared_ptr<Type> left,
                                                          std::shared_ptr<Type> right) {
    switch (op) {
        case TokenType::PLUS:
            // Numeric addition
            if (left->kind == TypeKind::INT && right->kind == TypeKind::INT)
                return Type::Int();
            if ((left->kind == TypeKind::FLOAT || left->kind == TypeKind::INT) &&
                (right->kind == TypeKind::FLOAT || right->kind == TypeKind::INT))
                return Type::Float();
            // String concatenation
            if (left->kind == TypeKind::STRING || right->kind == TypeKind::STRING)
                return Type::String();
            return Type::Unknown();

        case TokenType::MINUS:
        case TokenType::STAR:
        case TokenType::SLASH:
        case TokenType::PERCENT:
            if (left->kind == TypeKind::INT && right->kind == TypeKind::INT)
                return Type::Int();
            if ((left->kind == TypeKind::FLOAT || left->kind == TypeKind::INT) &&
                (right->kind == TypeKind::FLOAT || right->kind == TypeKind::INT))
                return Type::Float();
            return Type::Unknown();

        case TokenType::EQ:
        case TokenType::NEQ:
            // Allow comparison of any types (strings, numbers, bools)
            return Type::Bool();

        case TokenType::LT:
        case TokenType::GT:
        case TokenType::LTE:
        case TokenType::GTE:
            // Numeric comparison only
            if ((left->kind == TypeKind::INT || left->kind == TypeKind::FLOAT) &&
                (right->kind == TypeKind::INT || right->kind == TypeKind::FLOAT))
                return Type::Bool();
            return Type::Unknown();

        case TokenType::AND:
        case TokenType::OR:
            return Type::Bool();

        default:
            return Type::Unknown();
    }
}

void SemanticAnalyzer::analyze(Program* program) {
    analyzeProgram(program);
}

void SemanticAnalyzer::analyzeProgram(Program* program) {
    for (auto& stmt : program->statements) {
        analyzeStmt(stmt.get());
    }
}

void SemanticAnalyzer::analyzeStmt(Stmt* stmt) {
    if (auto* varDecl = dynamic_cast<VarDecl*>(stmt)) {
        analyzeVarDecl(varDecl);
    } else if (auto* funcDecl = dynamic_cast<FunctionDecl*>(stmt)) {
        analyzeFunctionDecl(funcDecl);
    } else if (auto* structDecl = dynamic_cast<StructDecl*>(stmt)) {
        analyzeStructDecl(structDecl);
    } else if (auto* blockStmt = dynamic_cast<BlockStmt*>(stmt)) {
        analyzeBlockStmt(blockStmt);
    } else if (auto* ifStmt = dynamic_cast<IfStmt*>(stmt)) {
        analyzeIfStmt(ifStmt);
    } else if (auto* whileStmt = dynamic_cast<WhileStmt*>(stmt)) {
        analyzeWhileStmt(whileStmt);
    } else if (auto* forStmt = dynamic_cast<ForStmt*>(stmt)) {
        analyzeForStmt(forStmt);
    } else if (auto* returnStmt = dynamic_cast<ReturnStmt*>(stmt)) {
        analyzeReturnStmt(returnStmt);
    } else if (auto* breakStmt = dynamic_cast<BreakStmt*>(stmt)) {
        analyzeBreakStmt(breakStmt);
    } else if (auto* continueStmt = dynamic_cast<ContinueStmt*>(stmt)) {
        analyzeContinueStmt(continueStmt);
    } else if (auto* exprStmt = dynamic_cast<ExprStmt*>(stmt)) {
        analyzeExprStmt(exprStmt);
    }
}

std::shared_ptr<Type> SemanticAnalyzer::resolveType(std::shared_ptr<Type> type) {
    // If it's a struct type with no fields (placeholder from parser), resolve it
    if (type->kind == TypeKind::STRUCT && type->structFields.empty()) {
        auto it = structTypes.find(type->structName);
        if (it != structTypes.end()) {
            return it->second;
        }
    }
    return type;
}

void SemanticAnalyzer::analyzeVarDecl(VarDecl* decl) {
    std::shared_ptr<Type> initType = nullptr;

    if (decl->initializer) {
        initType = analyzeExpr(decl->initializer.get());
    }

    // Type inference
    if (!decl->type) {
        if (initType) {
            decl->type = initType;
        } else {
            error(decl->line, decl->column,
                  "Cannot infer type for variable '" + decl->name + "' without initializer");
            return;
        }
    } else {
        // Resolve struct types
        decl->type = resolveType(decl->type);
    }

    // Type checking
    if (initType && !decl->type->equals(*initType)) {
        error(decl->line, decl->column,
              "Type mismatch in initialization of '" + decl->name + "'");
    }

    define(decl->name, decl->type, decl->isConst);
}

void SemanticAnalyzer::analyzeFunctionDecl(FunctionDecl* decl) {
    // Create function type
    std::vector<std::shared_ptr<Type>> paramTypes;
    for (auto& param : decl->parameters) {
        paramTypes.push_back(param.type);
    }
    auto funcType = Type::Function(paramTypes, decl->returnType);

    define(decl->name, funcType, true);

    // Analyze function body
    beginScope();

    auto savedReturnType = currentFunctionReturnType;
    currentFunctionReturnType = decl->returnType;

    for (auto& param : decl->parameters) {
        define(param.name, param.type, false);
    }

    for (auto& stmt : decl->body) {
        analyzeStmt(stmt.get());
    }

    currentFunctionReturnType = savedReturnType;
    endScope();
}

void SemanticAnalyzer::analyzeStructDecl(StructDecl* decl) {

    // Check if struct name already exists
    if (structTypes.find(decl->name) != structTypes.end()) {
        error(decl->line, decl->column, "Struct '" + decl->name + "' already defined");
        return;
    }

    // Calculate field offsets and create struct type
    std::vector<Type::StructField> fields;
    int offset = 0;
    std::set<std::string> fieldNames;

    for (auto& field : decl->fields) {

        // Check for duplicate field names
        if (fieldNames.find(field.name) != fieldNames.end()) {
            error(decl->line, decl->column,
                  "Duplicate field '" + field.name + "' in struct '" + decl->name + "'");
            continue;
        }
        fieldNames.insert(field.name);

        // Resolve field type if it's a struct type
        auto resolvedType = resolveType(field.type);
        fields.push_back({field.name, resolvedType, offset});
        offset += 8;  // All fields are 8 bytes (int64 or pointer)
    }

    auto structType = Type::Struct(decl->name, fields);
    structTypes.emplace(decl->name, structType);
}

void SemanticAnalyzer::analyzeBlockStmt(BlockStmt* stmt) {
    beginScope();
    for (auto& s : stmt->statements) {
        analyzeStmt(s.get());
    }
    endScope();
}

void SemanticAnalyzer::analyzeIfStmt(IfStmt* stmt) {
    auto condType = analyzeExpr(stmt->condition.get());
    checkType(Type::Bool(), condType, stmt->line, stmt->column,
              "If condition must be boolean");

    analyzeStmt(stmt->thenBranch.get());
    if (stmt->elseBranch) {
        analyzeStmt(stmt->elseBranch.get());
    }
}

void SemanticAnalyzer::analyzeWhileStmt(WhileStmt* stmt) {
    auto condType = analyzeExpr(stmt->condition.get());
    checkType(Type::Bool(), condType, stmt->line, stmt->column,
              "While condition must be boolean");

    loopDepth++;
    analyzeStmt(stmt->body.get());
    loopDepth--;
}

void SemanticAnalyzer::analyzeForStmt(ForStmt* stmt) {
    // Create a new scope for the for loop (initializer variables are scoped to the loop)
    beginScope();

    // Analyze initializer
    if (stmt->initializer) {
        analyzeStmt(stmt->initializer.get());
    }

    // Analyze condition
    if (stmt->condition) {
        auto condType = analyzeExpr(stmt->condition.get());
        checkType(Type::Bool(), condType, stmt->line, stmt->column,
                  "For loop condition must be boolean");
    }

    // Analyze increment
    if (stmt->increment) {
        analyzeExpr(stmt->increment.get());
    }

    // Analyze body with loop depth tracking
    loopDepth++;
    analyzeStmt(stmt->body.get());
    loopDepth--;

    endScope();
}

void SemanticAnalyzer::analyzeReturnStmt(ReturnStmt* stmt) {
    if (!currentFunctionReturnType) {
        error(stmt->line, stmt->column, "Return statement outside of function");
        return;
    }

    if (stmt->value) {
        auto valueType = analyzeExpr(stmt->value.get());
        checkType(currentFunctionReturnType, valueType, stmt->line, stmt->column,
                  "Return type mismatch");
    } else {
        checkType(currentFunctionReturnType, Type::Void(), stmt->line, stmt->column,
                  "Return type mismatch");
    }
}

void SemanticAnalyzer::analyzeBreakStmt(BreakStmt* stmt) {
    if (loopDepth == 0) {
        error(stmt->line, stmt->column, "Break statement outside of loop");
    }
}

void SemanticAnalyzer::analyzeContinueStmt(ContinueStmt* stmt) {
    if (loopDepth == 0) {
        error(stmt->line, stmt->column, "Continue statement outside of loop");
    }
}

void SemanticAnalyzer::analyzeExprStmt(ExprStmt* stmt) {
    analyzeExpr(stmt->expression.get());
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeExpr(Expr* expr) {
    if (auto* intLit = dynamic_cast<IntegerLiteral*>(expr)) {
        return analyzeIntegerLiteral(intLit);
    } else if (auto* floatLit = dynamic_cast<FloatLiteral*>(expr)) {
        return analyzeFloatLiteral(floatLit);
    } else if (auto* strLit = dynamic_cast<StringLiteral*>(expr)) {
        return analyzeStringLiteral(strLit);
    } else if (auto* boolLit = dynamic_cast<BoolLiteral*>(expr)) {
        return analyzeBoolLiteral(boolLit);
    } else if (auto* nilLit = dynamic_cast<NilLiteral*>(expr)) {
        return analyzeNilLiteral(nilLit);
    } else if (auto* ident = dynamic_cast<Identifier*>(expr)) {
        return analyzeIdentifier(ident);
    } else if (auto* binOp = dynamic_cast<BinaryOp*>(expr)) {
        return analyzeBinaryOp(binOp);
    } else if (auto* unOp = dynamic_cast<UnaryOp*>(expr)) {
        return analyzeUnaryOp(unOp);
    } else if (auto* call = dynamic_cast<CallExpr*>(expr)) {
        return analyzeCallExpr(call);
    } else if (auto* assign = dynamic_cast<AssignExpr*>(expr)) {
        return analyzeAssignExpr(assign);
    } else if (auto* lambda = dynamic_cast<LambdaExpr*>(expr)) {
        return analyzeLambdaExpr(lambda);
    } else if (auto* structLit = dynamic_cast<StructLiteral*>(expr)) {
        return analyzeStructLiteral(structLit);
    } else if (auto* memberAccess = dynamic_cast<MemberAccessExpr*>(expr)) {
        return analyzeMemberAccessExpr(memberAccess);
    } else if (auto* memberAssign = dynamic_cast<MemberAssignExpr*>(expr)) {
        return analyzeMemberAssignExpr(memberAssign);
    } else if (auto* arrayLit = dynamic_cast<ArrayLiteral*>(expr)) {
        return analyzeArrayLiteral(arrayLit);
    } else if (auto* indexExpr = dynamic_cast<IndexExpr*>(expr)) {
        return analyzeIndexExpr(indexExpr);
    } else if (auto* indexAssign = dynamic_cast<IndexAssignExpr*>(expr)) {
        return analyzeIndexAssignExpr(indexAssign);
    } else if (auto* prefixOp = dynamic_cast<PrefixOp*>(expr)) {
        return analyzePrefixOp(prefixOp);
    } else if (auto* postfixOp = dynamic_cast<PostfixOp*>(expr)) {
        return analyzePostfixOp(postfixOp);
    } else if (auto* compoundAssign = dynamic_cast<CompoundAssignExpr*>(expr)) {
        return analyzeCompoundAssignExpr(compoundAssign);
    } else if (auto* matchExpr = dynamic_cast<MatchExpr*>(expr)) {
        return analyzeMatchExpr(matchExpr);
    } else if (auto* wildcardExpr = dynamic_cast<WildcardExpr*>(expr)) {
        return analyzeWildcardExpr(wildcardExpr);
    }

    return Type::Unknown();
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeIntegerLiteral(IntegerLiteral* expr) {
    expr->inferredType = Type::Int();
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeFloatLiteral(FloatLiteral* expr) {
    expr->inferredType = Type::Float();
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeStringLiteral(StringLiteral* expr) {
    expr->inferredType = Type::String();
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeBoolLiteral(BoolLiteral* expr) {
    expr->inferredType = Type::Bool();
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeNilLiteral(NilLiteral* expr) {
    expr->inferredType = Type::Nil();
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeIdentifier(Identifier* expr) {
    auto* symbol = resolve(expr->name);
    if (!symbol) {
        error(expr->line, expr->column, "Undefined variable '" + expr->name + "'");
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    expr->inferredType = symbol->type;
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeBinaryOp(BinaryOp* expr) {
    auto leftType = analyzeExpr(expr->left.get());
    auto rightType = analyzeExpr(expr->right.get());

    auto resultType = inferBinaryOpType(expr->op, leftType, rightType);

    if (resultType->kind == TypeKind::UNKNOWN) {
        error(expr->line, expr->column,
              "Invalid operands for binary operator");
    }

    expr->inferredType = resultType;
    return resultType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeUnaryOp(UnaryOp* expr) {
    auto operandType = analyzeExpr(expr->operand.get());

    if (expr->op == TokenType::NOT) {
        checkType(Type::Bool(), operandType, expr->line, expr->column,
                  "Operand of '!' must be boolean");
        expr->inferredType = Type::Bool();
    } else if (expr->op == TokenType::MINUS) {
        if (operandType->kind != TypeKind::INT && operandType->kind != TypeKind::FLOAT) {
            error(expr->line, expr->column, "Operand of '-' must be numeric");
        }
        expr->inferredType = operandType;
    }

    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeCallExpr(CallExpr* expr) {
    // Special handling for built-in print function (accepts any type)
    if (auto* ident = dynamic_cast<Identifier*>(expr->callee.get())) {
        if (ident->name == "print") {
            // Print accepts any single argument
            if (expr->arguments.size() != 1) {
                error(expr->line, expr->column,
                      "print() expects exactly 1 argument, got " +
                      std::to_string(expr->arguments.size()));
            } else {
                analyzeExpr(expr->arguments[0].get()); // Analyze but don't check type
            }
            expr->inferredType = Type::Void();
            return expr->inferredType;
        }
    }

    // Check if this is a method call on array or string
    if (auto* memberAccess = dynamic_cast<MemberAccessExpr*>(expr->callee.get())) {
        auto objectType = analyzeExpr(memberAccess->object.get());
        std::string methodName = memberAccess->memberName;

        // Array methods
        if (objectType && objectType->kind == TypeKind::ARRAY) {
            if (methodName == "push") {
                // push(element) -> void
                if (expr->arguments.size() != 1) {
                    error(expr->line, expr->column,
                          "push() expects exactly 1 argument, got " +
                          std::to_string(expr->arguments.size()));
                } else {
                    auto argType = analyzeExpr(expr->arguments[0].get());
                    checkType(objectType->elementType, argType, expr->line, expr->column,
                              "push() argument type mismatch");
                }
                expr->inferredType = Type::Void();
                return expr->inferredType;
            } else if (methodName == "pop") {
                // pop() -> element type
                if (expr->arguments.size() != 0) {
                    error(expr->line, expr->column,
                          "pop() expects no arguments, got " +
                          std::to_string(expr->arguments.size()));
                }
                expr->inferredType = objectType->elementType;
                return expr->inferredType;
            } else if (methodName == "length") {
                // length() -> int
                if (expr->arguments.size() != 0) {
                    error(expr->line, expr->column,
                          "length() expects no arguments, got " +
                          std::to_string(expr->arguments.size()));
                }
                expr->inferredType = Type::Int();
                return expr->inferredType;
            }
        }

        // String methods
        if (objectType && objectType->kind == TypeKind::STRING) {
            if (methodName == "length") {
                // length() -> int
                if (expr->arguments.size() != 0) {
                    error(expr->line, expr->column,
                          "length() expects no arguments, got " +
                          std::to_string(expr->arguments.size()));
                }
                expr->inferredType = Type::Int();
                return expr->inferredType;
            } else if (methodName == "substring") {
                // substring(start, end) -> string
                if (expr->arguments.size() != 2) {
                    error(expr->line, expr->column,
                          "substring() expects exactly 2 arguments, got " +
                          std::to_string(expr->arguments.size()));
                } else {
                    auto startType = analyzeExpr(expr->arguments[0].get());
                    auto endType = analyzeExpr(expr->arguments[1].get());
                    checkType(Type::Int(), startType, expr->line, expr->column,
                              "substring() start index must be int");
                    checkType(Type::Int(), endType, expr->line, expr->column,
                              "substring() end index must be int");
                }
                expr->inferredType = Type::String();
                return expr->inferredType;
            }
        }
    }

    auto calleeType = analyzeExpr(expr->callee.get());

    if (calleeType->kind != TypeKind::FUNCTION) {
        error(expr->line, expr->column, "Expression is not callable");
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    if (expr->arguments.size() != calleeType->paramTypes.size()) {
        error(expr->line, expr->column,
              "Wrong number of arguments. Expected " +
              std::to_string(calleeType->paramTypes.size()) +
              ", got " + std::to_string(expr->arguments.size()));
    } else {
        for (size_t i = 0; i < expr->arguments.size(); i++) {
            auto argType = analyzeExpr(expr->arguments[i].get());
            checkType(calleeType->paramTypes[i], argType, expr->line, expr->column,
                      "Argument type mismatch");
        }
    }

    expr->inferredType = calleeType->returnType;
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeAssignExpr(AssignExpr* expr) {
    auto* symbol = resolve(expr->name);
    if (!symbol) {
        error(expr->line, expr->column, "Undefined variable '" + expr->name + "'");
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    if (symbol->isConst) {
        error(expr->line, expr->column,
              "Cannot assign to constant variable '" + expr->name + "'");
    }

    auto valueType = analyzeExpr(expr->value.get());
    checkType(symbol->type, valueType, expr->line, expr->column,
              "Assignment type mismatch");

    expr->inferredType = symbol->type;
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeLambdaExpr(LambdaExpr* expr) {
    std::vector<std::shared_ptr<Type>> paramTypes;
    for (auto& param : expr->parameters) {
        paramTypes.push_back(param.type);
    }

    auto funcType = Type::Function(paramTypes, expr->returnType);

    beginScope();

    auto savedReturnType = currentFunctionReturnType;
    currentFunctionReturnType = expr->returnType;

    for (auto& param : expr->parameters) {
        define(param.name, param.type, false);
    }

    for (auto& stmt : expr->body) {
        analyzeStmt(stmt.get());
    }

    currentFunctionReturnType = savedReturnType;
    endScope();

    expr->inferredType = funcType;
    return funcType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeStructLiteral(StructLiteral* expr) {

    // Check if struct type exists
    auto structTypeIt = structTypes.find(expr->structName);
    if (structTypeIt == structTypes.end()) {
        error(expr->line, expr->column, "Undefined struct type '" + expr->structName + "'");
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    auto structType = structTypeIt->second;

    // Safety check
    if (!structType || structType->kind != TypeKind::STRUCT) {
        error(expr->line, expr->column, "Internal error: invalid struct type");
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }


    // Check that all fields are provided and match struct definition
    std::set<std::string> providedFields;
    for (auto& fieldInit : expr->fields) {
        // Check for duplicate field initializers
        if (providedFields.find(fieldInit.name) != providedFields.end()) {
            error(expr->line, expr->column,
                  "Duplicate initialization of field '" + fieldInit.name + "'");
            continue;
        }
        providedFields.insert(fieldInit.name);

        // Find field in struct definition
        bool found = false;
        std::shared_ptr<Type> fieldType = nullptr;

        for (const auto& field : structType->structFields) {
            if (field.name == fieldInit.name) {
                found = true;
                fieldType = field.type;
                break;
            }
        }

        if (!found) {
            error(expr->line, expr->column,
                  "Struct '" + expr->structName + "' has no field '" + fieldInit.name + "'");
            continue;
        }

        // Type check the field value
        auto valueType = analyzeExpr(fieldInit.value.get());
        checkType(fieldType, valueType, expr->line, expr->column,
                  "Type mismatch for field '" + fieldInit.name + "'");
    }

    // Check that all required fields are initialized
    for (const auto& field : structType->structFields) {
        if (providedFields.find(field.name) == providedFields.end()) {
            error(expr->line, expr->column,
                  "Missing initialization for field '" + field.name + "'");
        }
    }

    expr->inferredType = structType;
    return structType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeMemberAccessExpr(MemberAccessExpr* expr) {
    auto objectType = analyzeExpr(expr->object.get());

    // Handle built-in methods for arrays and strings
    if (objectType && objectType->kind == TypeKind::ARRAY) {
        // Array methods: push, pop, length
        if (expr->memberName == "push" || expr->memberName == "pop" || expr->memberName == "length") {
            // Return a function type (we'll handle this as a special case in CallExpr analysis)
            expr->inferredType = Type::Unknown(); // Method reference
            return expr->inferredType;
        }
        error(expr->line, expr->column,
              "Array has no method '" + expr->memberName + "'");
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    if (objectType && objectType->kind == TypeKind::STRING) {
        // String methods: length, substring
        if (expr->memberName == "length" || expr->memberName == "substring") {
            // Return a function type (we'll handle this as a special case in CallExpr analysis)
            expr->inferredType = Type::Unknown(); // Method reference
            return expr->inferredType;
        }
        error(expr->line, expr->column,
              "String has no method '" + expr->memberName + "'");
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    // Check if object is a struct type
    if (!objectType || objectType->kind != TypeKind::STRUCT) {
        error(expr->line, expr->column,
              "Member access requires struct type, got " +
              (objectType ? objectType->toString() : "unknown"));
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    // Find the member in the struct
    for (const auto& field : objectType->structFields) {
        if (field.name == expr->memberName) {
            expr->inferredType = field.type;
            return field.type;
        }
    }

    error(expr->line, expr->column,
          "Struct '" + objectType->structName + "' has no member '" + expr->memberName + "'");
    expr->inferredType = Type::Unknown();
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeMemberAssignExpr(MemberAssignExpr* expr) {
    auto objectType = analyzeExpr(expr->object.get());

    // Check if object is a struct type
    if (!objectType || objectType->kind != TypeKind::STRUCT) {
        error(expr->line, expr->column,
              "Member assignment requires struct type, got " +
              (objectType ? objectType->toString() : "unknown"));
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    // Find the member in the struct
    for (const auto& field : objectType->structFields) {
        if (field.name == expr->memberName) {
            // Type check the assigned value
            auto valueType = analyzeExpr(expr->value.get());
            checkType(field.type, valueType, expr->line, expr->column,
                      "Type mismatch in member assignment");

            expr->inferredType = field.type;
            return field.type;
        }
    }

    error(expr->line, expr->column,
          "Struct '" + objectType->structName + "' has no member '" + expr->memberName + "'");
    expr->inferredType = Type::Unknown();
    return expr->inferredType;
}

// Array semantic analysis

std::shared_ptr<Type> SemanticAnalyzer::analyzeArrayLiteral(ArrayLiteral* expr) {
    if (expr->elements.empty()) {
        // Empty array - can't infer type
        error(expr->line, expr->column, "Empty array literals require type annotation");
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    // Analyze first element to get array type
    auto elemType = analyzeExpr(expr->elements[0].get());

    // Check that all elements have same type
    for (size_t i = 1; i < expr->elements.size(); i++) {
        auto currentType = analyzeExpr(expr->elements[i].get());
        if (!elemType->equals(*currentType)) {
            error(expr->line, expr->column,
                  "Array elements must have same type. Expected " + elemType->toString() +
                  ", got " + currentType->toString());
        }
    }

    expr->inferredType = Type::Array(elemType);
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeIndexExpr(IndexExpr* expr) {
    auto arrayType = analyzeExpr(expr->array.get());
    auto indexType = analyzeExpr(expr->index.get());

    // Check that we're indexing an array
    if (arrayType->kind != TypeKind::ARRAY) {
        error(expr->line, expr->column,
              "Cannot index non-array type " + arrayType->toString());
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    // Check that index is an integer
    if (indexType->kind != TypeKind::INT) {
        error(expr->line, expr->column,
              "Array index must be int, got " + indexType->toString());
    }

    // Return element type
    expr->inferredType = arrayType->elementType;
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeIndexAssignExpr(IndexAssignExpr* expr) {
    auto arrayType = analyzeExpr(expr->array.get());
    auto indexType = analyzeExpr(expr->index.get());
    auto valueType = analyzeExpr(expr->value.get());

    // Check that we're indexing an array
    if (arrayType->kind != TypeKind::ARRAY) {
        error(expr->line, expr->column,
              "Cannot index non-array type " + arrayType->toString());
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    // Check that index is an integer
    if (indexType->kind != TypeKind::INT) {
        error(expr->line, expr->column,
              "Array index must be int, got " + indexType->toString());
    }

    // Check that value matches element type
    if (!arrayType->elementType->equals(*valueType)) {
        error(expr->line, expr->column,
              "Type mismatch in array assignment. Expected " +
              arrayType->elementType->toString() + ", got " + valueType->toString());
    }

    expr->inferredType = valueType;
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzePrefixOp(PrefixOp* expr) {
    // Lookup the variable
    Symbol* sym = resolve(expr->varName);
    if (!sym) {
        error(expr->line, expr->column, "Undefined variable '" + expr->varName + "'");
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    // Check that it's a numeric type
    if (sym->type->kind != TypeKind::INT && sym->type->kind != TypeKind::FLOAT) {
        error(expr->line, expr->column,
              "Prefix operator requires numeric type, got " + sym->type->toString());
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    // Check that it's not const
    if (sym->isConst) {
        error(expr->line, expr->column, "Cannot modify const variable '" + expr->varName + "'");
    }

    expr->inferredType = sym->type;
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzePostfixOp(PostfixOp* expr) {
    // Lookup the variable
    Symbol* sym = resolve(expr->varName);
    if (!sym) {
        error(expr->line, expr->column, "Undefined variable '" + expr->varName + "'");
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    // Check that it's a numeric type
    if (sym->type->kind != TypeKind::INT && sym->type->kind != TypeKind::FLOAT) {
        error(expr->line, expr->column,
              "Postfix operator requires numeric type, got " + sym->type->toString());
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    // Check that it's not const
    if (sym->isConst) {
        error(expr->line, expr->column, "Cannot modify const variable '" + expr->varName + "'");
    }

    expr->inferredType = sym->type;
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeCompoundAssignExpr(CompoundAssignExpr* expr) {
    // Lookup the variable
    Symbol* sym = resolve(expr->name);
    if (!sym) {
        error(expr->line, expr->column, "Undefined variable '" + expr->name + "'");
        expr->inferredType = Type::Unknown();
        return expr->inferredType;
    }

    // Check that it's not const
    if (sym->isConst) {
        error(expr->line, expr->column, "Cannot assign to const variable '" + expr->name + "'");
    }

    // Analyze the right-hand side value
    auto valueType = analyzeExpr(expr->value.get());

    // Determine the operator for type checking
    TokenType binaryOp;
    switch (expr->op) {
        case TokenType::PLUS_EQ: binaryOp = TokenType::PLUS; break;
        case TokenType::MINUS_EQ: binaryOp = TokenType::MINUS; break;
        case TokenType::STAR_EQ: binaryOp = TokenType::STAR; break;
        case TokenType::SLASH_EQ: binaryOp = TokenType::SLASH; break;
        default: binaryOp = TokenType::PLUS; break;
    }

    // Infer the result type of the operation
    auto resultType = inferBinaryOpType(binaryOp, sym->type, valueType);

    // Check that the result type matches the variable type
    if (!sym->type->equals(*resultType)) {
        error(expr->line, expr->column,
              "Type mismatch in compound assignment. Cannot assign " +
              resultType->toString() + " to " + sym->type->toString());
    }

    expr->inferredType = sym->type;
    return expr->inferredType;
}


std::shared_ptr<Type> SemanticAnalyzer::analyzeMatchExpr(MatchExpr* expr) {
    // Analyze the scrutinee (expression being matched)
    auto scrutineeType = analyzeExpr(expr->scrutinee.get());

    if (expr->arms.empty()) {
        error(expr->line, expr->column, "Match expression must have at least one arm");
        return Type::Unknown();
    }

    // Analyze each arm and ensure all patterns match the scrutinee type
    std::shared_ptr<Type> resultType = nullptr;
    bool hasWildcard = false;

    for (auto& arm : expr->arms) {
        // Check if this is a wildcard pattern
        if (dynamic_cast<WildcardExpr*>(arm.pattern.get())) {
            hasWildcard = true;
        } else {
            // Analyze pattern and check it matches scrutinee type
            auto patternType = analyzeExpr(arm.pattern.get());
            if (!scrutineeType->equals(*patternType)) {
                error(arm.pattern->line, arm.pattern->column,
                      "Pattern type does not match scrutinee type");
            }
        }

        // Analyze value expression
        auto valueType = analyzeExpr(arm.value.get());

        // All arms must return the same type
        if (!resultType) {
            resultType = valueType;
        } else if (!resultType->equals(*valueType)) {
            error(arm.value->line, arm.value->column,
                  "All match arms must return the same type");
        }
    }

    expr->inferredType = resultType ? resultType : Type::Unknown();
    return expr->inferredType;
}

std::shared_ptr<Type> SemanticAnalyzer::analyzeWildcardExpr(WildcardExpr* expr) {
    // Wildcard matches any type
    expr->inferredType = Type::Unknown();
    return expr->inferredType;
}

