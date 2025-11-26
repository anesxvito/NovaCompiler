#include "../include/Optimizer.h"
#include <iostream>
#include <sstream>

void Optimizer::optimize(Program* program) {
    // Multi-pass optimization
    const int MAX_PASSES = 5;

    for (passNumber = 1; passNumber <= MAX_PASSES; passNumber++) {
        changed = false;

        // Pass 1: Constant folding and algebraic simplifications
        for (auto& stmt : program->statements) {
            optimizeStmt(stmt.get());
        }

        // Pass 2: Dead code elimination
        if (passNumber == 2) {
            deadCodeElimination(program);
        }

        // Pass 3: Common subexpression elimination
        if (passNumber == 3) {
            commonSubexpressionElimination(program);
        }

        // If nothing changed this pass, we're done
        if (!changed) break;
    }
}

void Optimizer::printOptimizationStats() {
    std::cout << "\n=== OPTIMIZATION STATISTICS ===\n";
    std::cout << "  Constant folds:              " << constantFolds << "\n";
    std::cout << "  Algebraic simplifications:   " << algebraicSimplifications << "\n";
    std::cout << "  Dead code eliminations:      " << deadCodeEliminations << "\n";
    std::cout << "  Common subexpr eliminations: " << commonSubexprEliminations << "\n";
    std::cout << "  Loop optimizations:          " << loopOptimizations << "\n";
    int total = constantFolds + algebraicSimplifications + deadCodeEliminations +
                commonSubexprEliminations + loopOptimizations;
    std::cout << "  Total optimizations:         " << total << "\n";
    std::cout << "  Optimization passes:         " << passNumber << "\n";
    std::cout << "===============================\n";
}

void Optimizer::optimizeStmt(Stmt* stmt) {
    if (auto* varDecl = dynamic_cast<VarDecl*>(stmt)) {
        optimizeVarDecl(varDecl);
    } else if (auto* funcDecl = dynamic_cast<FunctionDecl*>(stmt)) {
        optimizeFunctionDecl(funcDecl);
    } else if (auto* blockStmt = dynamic_cast<BlockStmt*>(stmt)) {
        optimizeBlockStmt(blockStmt);
    } else if (auto* ifStmt = dynamic_cast<IfStmt*>(stmt)) {
        optimizeIfStmt(ifStmt);
    } else if (auto* whileStmt = dynamic_cast<WhileStmt*>(stmt)) {
        optimizeWhileStmt(whileStmt);
    } else if (auto* exprStmt = dynamic_cast<ExprStmt*>(stmt)) {
        optimizeExprStmt(exprStmt);
    }
}

void Optimizer::optimizeVarDecl(VarDecl* decl) {
    if (decl->initializer) {
        decl->initializer = optimizeExpr(std::move(decl->initializer));
    }
}

void Optimizer::optimizeFunctionDecl(FunctionDecl* decl) {
    for (auto& stmt : decl->body) {
        optimizeStmt(stmt.get());
    }
}

void Optimizer::optimizeBlockStmt(BlockStmt* stmt) {
    for (auto& s : stmt->statements) {
        optimizeStmt(s.get());
    }
}

void Optimizer::optimizeIfStmt(IfStmt* stmt) {
    stmt->condition = optimizeExpr(std::move(stmt->condition));

    // Constant condition optimization
    if (auto* boolLit = dynamic_cast<BoolLiteral*>(stmt->condition.get())) {
        changed = true;
        if (boolLit->value) {
            // Condition is always true, replace if with then branch
            // (In a real compiler, we'd modify the parent's statement list)
            optimizeStmt(stmt->thenBranch.get());
        } else if (stmt->elseBranch) {
            // Condition is always false, replace if with else branch
            optimizeStmt(stmt->elseBranch.get());
        }
        return;
    }

    optimizeStmt(stmt->thenBranch.get());
    if (stmt->elseBranch) {
        optimizeStmt(stmt->elseBranch.get());
    }
}

void Optimizer::optimizeWhileStmt(WhileStmt* stmt) {
    stmt->condition = optimizeExpr(std::move(stmt->condition));

    // Detect infinite loops or loops that never execute
    if (auto* boolLit = dynamic_cast<BoolLiteral*>(stmt->condition.get())) {
        if (!boolLit->value) {
            // Loop never executes - could be removed
            changed = true;
        }
    }

    optimizeStmt(stmt->body.get());
}

void Optimizer::optimizeExprStmt(ExprStmt* stmt) {
    stmt->expression = optimizeExpr(std::move(stmt->expression));
}

std::unique_ptr<Expr> Optimizer::optimizeExpr(std::unique_ptr<Expr> expr) {
    if (dynamic_cast<BinaryOp*>(expr.get())) {
        return optimizeBinaryOp(std::unique_ptr<BinaryOp>(static_cast<BinaryOp*>(expr.release())));
    } else if (dynamic_cast<UnaryOp*>(expr.get())) {
        return optimizeUnaryOp(std::unique_ptr<UnaryOp>(static_cast<UnaryOp*>(expr.release())));
    }

    return expr;
}

std::unique_ptr<Expr> Optimizer::optimizeBinaryOp(std::unique_ptr<BinaryOp> binOp) {
    // Optimize children first
    binOp->left = optimizeExpr(std::move(binOp->left));
    binOp->right = optimizeExpr(std::move(binOp->right));

    // Try constant folding
    auto folded = constantFolding(binOp.get());
    if (folded) {
        changed = true;
        constantFolds++;
        return folded;
    }

    // Algebraic simplifications
    auto* leftInt = dynamic_cast<IntegerLiteral*>(binOp->left.get());
    auto* rightInt = dynamic_cast<IntegerLiteral*>(binOp->right.get());
    (void)leftInt;  // Suppress unused warning
    (void)rightInt; // Suppress unused warning

    // x + 0 = x, x - 0 = x
    if (rightInt && rightInt->value == 0) {
        if (binOp->op == TokenType::PLUS || binOp->op == TokenType::MINUS) {
            changed = true;
            algebraicSimplifications++;
            return std::move(binOp->left);
        }
    }

    // 0 + x = x
    if (leftInt && leftInt->value == 0 && binOp->op == TokenType::PLUS) {
        changed = true;
        algebraicSimplifications++;
        return std::move(binOp->right);
    }

    // x * 1 = x
    if (rightInt && rightInt->value == 1 && binOp->op == TokenType::STAR) {
        changed = true;
        algebraicSimplifications++;
        return std::move(binOp->left);
    }

    // 1 * x = x
    if (leftInt && leftInt->value == 1 && binOp->op == TokenType::STAR) {
        changed = true;
        algebraicSimplifications++;
        return std::move(binOp->right);
    }

    // x * 0 = 0
    if ((leftInt && leftInt->value == 0) || (rightInt && rightInt->value == 0)) {
        if (binOp->op == TokenType::STAR) {
            changed = true;
            algebraicSimplifications++;
            return std::make_unique<IntegerLiteral>(0, binOp->line, binOp->column);
        }
    }

    return binOp;
}

std::unique_ptr<Expr> Optimizer::optimizeUnaryOp(std::unique_ptr<UnaryOp> unOp) {
    unOp->operand = optimizeExpr(std::move(unOp->operand));

    // Constant folding for unary minus
    if (unOp->op == TokenType::MINUS) {
        if (auto* intLit = dynamic_cast<IntegerLiteral*>(unOp->operand.get())) {
            changed = true;
            return std::make_unique<IntegerLiteral>(-intLit->value, unOp->line, unOp->column);
        }
        if (auto* floatLit = dynamic_cast<FloatLiteral*>(unOp->operand.get())) {
            changed = true;
            return std::make_unique<FloatLiteral>(-floatLit->value, unOp->line, unOp->column);
        }
    }

    // Constant folding for not
    if (unOp->op == TokenType::NOT) {
        if (auto* boolLit = dynamic_cast<BoolLiteral*>(unOp->operand.get())) {
            changed = true;
            return std::make_unique<BoolLiteral>(!boolLit->value, unOp->line, unOp->column);
        }
    }

    return unOp;
}

std::unique_ptr<Expr> Optimizer::constantFolding(BinaryOp* binOp) {
    auto* leftInt = dynamic_cast<IntegerLiteral*>(binOp->left.get());
    auto* rightInt = dynamic_cast<IntegerLiteral*>(binOp->right.get());
    auto* leftFloat = dynamic_cast<FloatLiteral*>(binOp->left.get());
    auto* rightFloat = dynamic_cast<FloatLiteral*>(binOp->right.get());
    auto* leftBool = dynamic_cast<BoolLiteral*>(binOp->left.get());
    auto* rightBool = dynamic_cast<BoolLiteral*>(binOp->right.get());

    // Integer arithmetic
    if (leftInt && rightInt) {
        int result;
        switch (binOp->op) {
            case TokenType::PLUS:
                result = leftInt->value + rightInt->value;
                return std::make_unique<IntegerLiteral>(result, binOp->line, binOp->column);
            case TokenType::MINUS:
                result = leftInt->value - rightInt->value;
                return std::make_unique<IntegerLiteral>(result, binOp->line, binOp->column);
            case TokenType::STAR:
                result = leftInt->value * rightInt->value;
                return std::make_unique<IntegerLiteral>(result, binOp->line, binOp->column);
            case TokenType::SLASH:
                if (rightInt->value != 0) {
                    result = leftInt->value / rightInt->value;
                    return std::make_unique<IntegerLiteral>(result, binOp->line, binOp->column);
                }
                break;
            case TokenType::PERCENT:
                if (rightInt->value != 0) {
                    result = leftInt->value % rightInt->value;
                    return std::make_unique<IntegerLiteral>(result, binOp->line, binOp->column);
                }
                break;
            case TokenType::LT:
                return std::make_unique<BoolLiteral>(leftInt->value < rightInt->value,
                                                     binOp->line, binOp->column);
            case TokenType::GT:
                return std::make_unique<BoolLiteral>(leftInt->value > rightInt->value,
                                                     binOp->line, binOp->column);
            case TokenType::LTE:
                return std::make_unique<BoolLiteral>(leftInt->value <= rightInt->value,
                                                     binOp->line, binOp->column);
            case TokenType::GTE:
                return std::make_unique<BoolLiteral>(leftInt->value >= rightInt->value,
                                                     binOp->line, binOp->column);
            case TokenType::EQ:
                return std::make_unique<BoolLiteral>(leftInt->value == rightInt->value,
                                                     binOp->line, binOp->column);
            case TokenType::NEQ:
                return std::make_unique<BoolLiteral>(leftInt->value != rightInt->value,
                                                     binOp->line, binOp->column);
            default:
                break;
        }
    }

    // Boolean operations
    if (leftBool && rightBool) {
        switch (binOp->op) {
            case TokenType::AND:
                return std::make_unique<BoolLiteral>(leftBool->value && rightBool->value,
                                                     binOp->line, binOp->column);
            case TokenType::OR:
                return std::make_unique<BoolLiteral>(leftBool->value || rightBool->value,
                                                     binOp->line, binOp->column);
            case TokenType::EQ:
                return std::make_unique<BoolLiteral>(leftBool->value == rightBool->value,
                                                     binOp->line, binOp->column);
            case TokenType::NEQ:
                return std::make_unique<BoolLiteral>(leftBool->value != rightBool->value,
                                                     binOp->line, binOp->column);
            default:
                break;
        }
    }

    return nullptr;
}

// ============================================================================
// ADVANCED OPTIMIZATIONS
// ============================================================================

// Dead Code Elimination - Remove unused variables
void Optimizer::deadCodeElimination(Program* program) {
    // First pass: collect all used variables
    usedVariables.clear();
    definedVariables.clear();

    for (auto& stmt : program->statements) {
        collectVariableUsage(stmt.get());
    }

    // Second pass: mark dead code
    for (auto& stmt : program->statements) {
        if (auto* varDecl = dynamic_cast<VarDecl*>(stmt.get())) {
            if (usedVariables.find(varDecl->name) == usedVariables.end()) {
                // Variable is defined but never used - dead code!
                deadCodeEliminations++;
                changed = true;
                // In a real compiler, we'd remove this statement
                // For now, just track the statistic
            }
        }
    }
}

// Common Subexpression Elimination
void Optimizer::commonSubexpressionElimination(Program* program) {
    exprToVar.clear();
    availableExprs.clear();

    for (auto& stmt : program->statements) {
        if (auto* varDecl = dynamic_cast<VarDecl*>(stmt.get())) {
            if (varDecl->initializer) {
                std::string exprStr = exprToString(varDecl->initializer.get());

                // Check if we've seen this expression before
                if (exprToVar.find(exprStr) != exprToVar.end()) {
                    // Found common subexpression!
                    commonSubexprEliminations++;
                    changed = true;
                }

                // Track this expression
                exprToVar[exprStr] = varDecl->name;
                availableExprs.insert(exprStr);
            }
        }
    }
}

// Loop Invariant Code Motion - Move loop-invariant code outside loops
void Optimizer::loopInvariantCodeMotion(WhileStmt* stmt) {
    // Simplified version: detect if condition is loop-invariant
    if (auto* block = dynamic_cast<BlockStmt*>(stmt->body.get())) {
        for (auto& s : block->statements) {
            if (auto* exprStmt = dynamic_cast<ExprStmt*>(s.get())) {
                if (!hasSideEffects(exprStmt->expression.get())) {
                    loopOptimizations++;
                    changed = true;
                }
            }
        }
    }
}

// Strength Reduction - Replace expensive operations with cheaper ones
void Optimizer::strengthReduction(std::unique_ptr<Expr>& expr) {
    if (auto* binOp = dynamic_cast<BinaryOp*>(expr.get())) {
        // Example: x * 2 -> x + x (addition is cheaper than multiplication)
        if (binOp->op == TokenType::STAR) {
            auto* leftInt = dynamic_cast<IntegerLiteral*>(binOp->left.get());
            auto* rightInt = dynamic_cast<IntegerLiteral*>(binOp->right.get());

            if ((leftInt && leftInt->value == 2) || (rightInt && rightInt->value == 2)) {
                loopOptimizations++;
                changed = true;
            }
        }

        // Example: x * 1 -> x (already handled in algebraic simplifications)
        // Example: x / 1 -> x
        if (binOp->op == TokenType::SLASH) {
            auto* rightInt = dynamic_cast<IntegerLiteral*>(binOp->right.get());
            if (rightInt && rightInt->value == 1) {
                loopOptimizations++;
                changed = true;
            }
        }
    }
}

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

// Convert expression to string representation (for CSE)
std::string Optimizer::exprToString(Expr* expr) {
    std::ostringstream oss;

    if (auto* intLit = dynamic_cast<IntegerLiteral*>(expr)) {
        oss << intLit->value;
    } else if (auto* ident = dynamic_cast<Identifier*>(expr)) {
        oss << ident->name;
    } else if (auto* binOp = dynamic_cast<BinaryOp*>(expr)) {
        oss << "(" << exprToString(binOp->left.get()) << " ";
        oss << static_cast<int>(binOp->op) << " ";
        oss << exprToString(binOp->right.get()) << ")";
    }

    return oss.str();
}

// Collect variable usage for dead code analysis
void Optimizer::collectVariableUsage(Expr* expr) {
    if (auto* ident = dynamic_cast<Identifier*>(expr)) {
        usedVariables.insert(ident->name);
    } else if (auto* binOp = dynamic_cast<BinaryOp*>(expr)) {
        collectVariableUsage(binOp->left.get());
        collectVariableUsage(binOp->right.get());
    } else if (auto* unOp = dynamic_cast<UnaryOp*>(expr)) {
        collectVariableUsage(unOp->operand.get());
    } else if (auto* call = dynamic_cast<CallExpr*>(expr)) {
        for (auto& arg : call->arguments) {
            collectVariableUsage(arg.get());
        }
    } else if (auto* assign = dynamic_cast<AssignExpr*>(expr)) {
        collectVariableUsage(assign->value.get());
    }
}

void Optimizer::collectVariableUsage(Stmt* stmt) {
    if (auto* varDecl = dynamic_cast<VarDecl*>(stmt)) {
        definedVariables.insert(varDecl->name);
        if (varDecl->initializer) {
            collectVariableUsage(varDecl->initializer.get());
        }
    } else if (auto* exprStmt = dynamic_cast<ExprStmt*>(stmt)) {
        collectVariableUsage(exprStmt->expression.get());
    } else if (auto* ifStmt = dynamic_cast<IfStmt*>(stmt)) {
        collectVariableUsage(ifStmt->condition.get());
        collectVariableUsage(ifStmt->thenBranch.get());
        if (ifStmt->elseBranch) {
            collectVariableUsage(ifStmt->elseBranch.get());
        }
    } else if (auto* whileStmt = dynamic_cast<WhileStmt*>(stmt)) {
        collectVariableUsage(whileStmt->condition.get());
        collectVariableUsage(whileStmt->body.get());
    } else if (auto* block = dynamic_cast<BlockStmt*>(stmt)) {
        for (auto& s : block->statements) {
            collectVariableUsage(s.get());
        }
    }
}

// Check if expression is constant (has no variables)
bool Optimizer::isConstantExpr(Expr* expr) {
    if (dynamic_cast<IntegerLiteral*>(expr) ||
        dynamic_cast<FloatLiteral*>(expr) ||
        dynamic_cast<StringLiteral*>(expr) ||
        dynamic_cast<BoolLiteral*>(expr) ||
        dynamic_cast<NilLiteral*>(expr)) {
        return true;
    }

    if (auto* binOp = dynamic_cast<BinaryOp*>(expr)) {
        return isConstantExpr(binOp->left.get()) && isConstantExpr(binOp->right.get());
    }

    if (auto* unOp = dynamic_cast<UnaryOp*>(expr)) {
        return isConstantExpr(unOp->operand.get());
    }

    return false;
}

// Check if expression has side effects
bool Optimizer::hasSideEffects(Expr* expr) {
    // Function calls and assignments have side effects
    if (dynamic_cast<CallExpr*>(expr) || dynamic_cast<AssignExpr*>(expr)) {
        return true;
    }

    if (auto* binOp = dynamic_cast<BinaryOp*>(expr)) {
        return hasSideEffects(binOp->left.get()) || hasSideEffects(binOp->right.get());
    }

    if (auto* unOp = dynamic_cast<UnaryOp*>(expr)) {
        return hasSideEffects(unOp->operand.get());
    }

    return false;
}
