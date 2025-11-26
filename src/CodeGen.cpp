#include "../include/CodeGen.h"

CodeGenerator::CodeGenerator() {
    beginScope(); // Global scope
}

void CodeGenerator::beginScope() {
    locals.push_back(std::map<std::string, int>());
}

void CodeGenerator::endScope() {
    if (!locals.empty()) {
        int count = locals.back().size();
        for (int i = 0; i < count; i++) {
            chunk.emit(OpCode::POP);
        }
        localCount -= count;
        locals.pop_back();
    }
}

int CodeGenerator::declareLocal(const std::string& name) {
    if (locals.empty()) return -1;
    locals.back()[name] = localCount;
    return localCount++;
}

int CodeGenerator::resolveLocal(const std::string& name) {
    for (auto it = locals.rbegin(); it != locals.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) {
            return found->second;
        }
    }
    return -1;
}

int CodeGenerator::resolveGlobal(const std::string& name) {
    auto it = globals.find(name);
    if (it != globals.end()) {
        return it->second;
    }

    // Create new global
    int index = globals.size();
    globals[name] = index;
    return index;
}

void CodeGenerator::patchJump(int offset) {
    int jump = chunk.code.size() - offset - 1;
    chunk.code[offset].operand = jump;
}

BytecodeChunk CodeGenerator::generate(Program* program) {
    generateProgram(program);
    chunk.emit(OpCode::HALT);
    return chunk;
}

void CodeGenerator::generateProgram(Program* program) {
    for (auto& stmt : program->statements) {
        generateStmt(stmt.get());
    }
}

void CodeGenerator::generateStmt(Stmt* stmt) {
    if (auto* varDecl = dynamic_cast<VarDecl*>(stmt)) {
        generateVarDecl(varDecl);
    } else if (auto* funcDecl = dynamic_cast<FunctionDecl*>(stmt)) {
        generateFunctionDecl(funcDecl);
    } else if (auto* structDecl = dynamic_cast<StructDecl*>(stmt)) {
        generateStructDecl(structDecl);
    } else if (auto* blockStmt = dynamic_cast<BlockStmt*>(stmt)) {
        generateBlockStmt(blockStmt);
    } else if (auto* ifStmt = dynamic_cast<IfStmt*>(stmt)) {
        generateIfStmt(ifStmt);
    } else if (auto* whileStmt = dynamic_cast<WhileStmt*>(stmt)) {
        generateWhileStmt(whileStmt);
    } else if (auto* forStmt = dynamic_cast<ForStmt*>(stmt)) {
        generateForStmt(forStmt);
    } else if (auto* returnStmt = dynamic_cast<ReturnStmt*>(stmt)) {
        generateReturnStmt(returnStmt);
    } else if (auto* breakStmt = dynamic_cast<BreakStmt*>(stmt)) {
        generateBreakStmt(breakStmt);
    } else if (auto* continueStmt = dynamic_cast<ContinueStmt*>(stmt)) {
        generateContinueStmt(continueStmt);
    } else if (auto* exprStmt = dynamic_cast<ExprStmt*>(stmt)) {
        generateExprStmt(exprStmt);
    }
}

void CodeGenerator::generateVarDecl(VarDecl* decl) {
    if (decl->initializer) {
        generateExpr(decl->initializer.get());
    } else {
        chunk.emit(OpCode::PUSH_NIL);
    }

    if (locals.size() > 1) {
        // Local variable - value stays on stack
        declareLocal(decl->name);
    } else {
        // Global variable - store and pop
        int index = resolveGlobal(decl->name);
        chunk.emit(OpCode::STORE_GLOBAL, index);
        chunk.emit(OpCode::POP);  // Remove from evaluation stack
    }
}

void CodeGenerator::generateFunctionDecl(FunctionDecl* decl) {
    currentFunctionName = decl->name;
    // Emit JUMP to skip over function body (will be patched later)
    chunk.emit(OpCode::JUMP, 0);
    int skipJump = chunk.code.size() - 1;

    // Record function start address
    int functionStart = chunk.code.size();

    // Begin new scope for function body
    beginScope();
    int savedLocalCount = localCount;
    localCount = 0;

    // Declare parameters as local variables
    for (auto& param : decl->parameters) {
        declareLocal(param.name);
    }

    // Generate function body
    for (auto& stmt : decl->body) {
        generateStmt(stmt.get());
    }

    // Ensure function ends with RETURN
    // Check if last instruction is already RETURN
    bool hasReturn = false;
    if (!chunk.code.empty()) {
        hasReturn = (chunk.code.back().opcode == OpCode::RETURN);
    }

    if (!hasReturn) {
        // Add implicit return nil
        chunk.emit(OpCode::PUSH_NIL);
        chunk.emit(OpCode::RETURN);
    }

    // Record function metadata
    int paramCount = decl->parameters.size();
    int funcLocalCount = localCount;
    chunk.addFunction(decl->name, paramCount, functionStart, funcLocalCount);

    // End function scope, but don't pop locals as RETURN does that.
    locals.pop_back();
    localCount = savedLocalCount;

    // Patch the JUMP to skip the function body
    patchJump(skipJump);
    currentFunctionName = "";
}

void CodeGenerator::generateBlockStmt(BlockStmt* stmt) {
    beginScope();
    for (auto& s : stmt->statements) {
        generateStmt(s.get());
    }
    endScope();
}

void CodeGenerator::generateIfStmt(IfStmt* stmt) {
    generateExpr(stmt->condition.get());

    // Jump to else branch if condition is false
    chunk.emit(OpCode::JUMP_IF_FALSE, 0);
    int thenJump = chunk.code.size() - 1;

    // Generate then branch
    generateStmt(stmt->thenBranch.get());

    if (stmt->elseBranch) {
        // Jump over else branch
        chunk.emit(OpCode::JUMP, 0);
        int elseJump = chunk.code.size() - 1;

        // Patch then jump to point here (start of else)
        patchJump(thenJump);

        // Generate else branch
        generateStmt(stmt->elseBranch.get());

        // Patch else jump to point here (after else)
        patchJump(elseJump);
    } else {
        patchJump(thenJump);
    }
}

void CodeGenerator::generateWhileStmt(WhileStmt* stmt) {
    int loopStart = chunk.code.size();

    // Push loop context for break/continue
    LoopContext ctx;
    ctx.continueTarget = loopStart;
    loopStack.push_back(ctx);

    generateExpr(stmt->condition.get());

    chunk.emit(OpCode::JUMP_IF_FALSE, 0);
    int exitJump = chunk.code.size() - 1;

    // JUMP_IF_FALSE pops the condition automatically

    if (auto* block = dynamic_cast<BlockStmt*>(stmt->body.get())) {
        generateBlockStmt(block);
    } else {
        generateStmt(stmt->body.get());
    }

    // Jump back to loop start
    int offset = chunk.code.size() - loopStart + 1;
    chunk.emit(OpCode::JUMP, -offset);

    // Patch exit jump (condition is already popped by JUMP_IF_FALSE)
    patchJump(exitJump);

    // Patch all break jumps to here (after loop)
    LoopContext& context = loopStack.back();
    for (int breakJump : context.breakJumps) {
        patchJump(breakJump);
    }

    // Pop loop context
    loopStack.pop_back();
}

void CodeGenerator::generateForStmt(ForStmt* stmt) {
    // Desugar: for (init; cond; incr) { body }
    // becomes: { init; while (cond) { body; incr; } }

    // Begin new scope for loop variable
    beginScope();

    // Generate initializer
    if (stmt->initializer) {
        generateStmt(stmt->initializer.get());
    }

    // Loop start
    int loopStart = chunk.code.size();

    // Push loop context for break/continue
    // Continue should jump to increment section
    LoopContext ctx;
    ctx.continueTarget = loopStart;  // Will be updated after body
    loopStack.push_back(ctx);

    // Generate condition (default to true if no condition)
    if (stmt->condition) {
        generateExpr(stmt->condition.get());
    } else {
        // Infinite loop: always true
        chunk.emit(OpCode::PUSH_BOOL, true);
    }

    // Jump out if condition is false
    chunk.emit(OpCode::JUMP_IF_FALSE, 0);
    int exitJump = chunk.code.size() - 1;

    // JUMP_IF_FALSE pops the condition automatically

    // Generate body
    generateStmt(stmt->body.get());

    // Increment section (continue should jump here)
    int incrementStart = chunk.code.size();
    loopStack.back().continueTarget = incrementStart;

    // Generate increment
    if (stmt->increment) {
        generateExpr(stmt->increment.get());
        chunk.emit(OpCode::POP);  // Discard increment result
    }

    // Jump back to loop start
    int offset = chunk.code.size() - loopStart + 1;
    chunk.emit(OpCode::JUMP, -offset);

    // Patch exit jump (condition is already popped by JUMP_IF_FALSE)
    patchJump(exitJump);

    // Patch all break jumps to here (after loop)
    LoopContext& context = loopStack.back();
    for (int breakJump : context.breakJumps) {
        patchJump(breakJump);
    }

    // Pop loop context
    loopStack.pop_back();

    // End scope
    endScope();
}

void CodeGenerator::generateReturnStmt(ReturnStmt* stmt) {
    if (stmt->value) {
        generateExpr(stmt->value.get());
    } else {
        chunk.emit(OpCode::PUSH_NIL);
    }
    chunk.emit(OpCode::RETURN);
}

void CodeGenerator::generateBreakStmt(BreakStmt* /*stmt*/) {
    if (loopStack.empty()) {
        // Error: break outside loop (should be caught by semantic analysis)
        return;
    }

    // Emit a jump to be patched later (to loop end)
    chunk.emit(OpCode::JUMP, 0);
    int breakJump = chunk.code.size() - 1;

    // Record this break jump to patch later
    loopStack.back().breakJumps.push_back(breakJump);
}

void CodeGenerator::generateContinueStmt(ContinueStmt* /*stmt*/) {
    if (loopStack.empty()) {
        // Error: continue outside loop (should be caught by semantic analysis)
        return;
    }

    // Jump to the continue target (loop start or increment)
    int target = loopStack.back().continueTarget;
    int offset = chunk.code.size() - target + 1;
    chunk.emit(OpCode::JUMP, -offset);
}

void CodeGenerator::generateExprStmt(ExprStmt* stmt) {
    // Check if this is a print call (print doesn't leave a value on the stack)
    bool isPrintCall = false;
    if (auto* call = dynamic_cast<CallExpr*>(stmt->expression.get())) {
        if (auto* ident = dynamic_cast<Identifier*>(call->callee.get())) {
            if (ident->name == "print") {
                isPrintCall = true;
            }
        }
    }

    generateExpr(stmt->expression.get());

    // Only pop if the expression leaves a value on the stack
    if (!isPrintCall) {
        chunk.emit(OpCode::POP);
    }
}

void CodeGenerator::generateExpr(Expr* expr) {
    if (auto* intLit = dynamic_cast<IntegerLiteral*>(expr)) {
        generateIntegerLiteral(intLit);
    } else if (auto* floatLit = dynamic_cast<FloatLiteral*>(expr)) {
        generateFloatLiteral(floatLit);
    } else if (auto* strLit = dynamic_cast<StringLiteral*>(expr)) {
        generateStringLiteral(strLit);
    } else if (auto* boolLit = dynamic_cast<BoolLiteral*>(expr)) {
        generateBoolLiteral(boolLit);
    } else if (auto* nilLit = dynamic_cast<NilLiteral*>(expr)) {
        generateNilLiteral(nilLit);
    } else if (auto* ident = dynamic_cast<Identifier*>(expr)) {
        generateIdentifier(ident);
    } else if (auto* binOp = dynamic_cast<BinaryOp*>(expr)) {
        generateBinaryOp(binOp);
    } else if (auto* unOp = dynamic_cast<UnaryOp*>(expr)) {
        generateUnaryOp(unOp);
    } else if (auto* call = dynamic_cast<CallExpr*>(expr)) {
        generateCallExpr(call);
    } else if (auto* assign = dynamic_cast<AssignExpr*>(expr)) {
        generateAssignExpr(assign);
    } else if (auto* structLit = dynamic_cast<StructLiteral*>(expr)) {
        generateStructLiteral(structLit);
    } else if (auto* memberAccess = dynamic_cast<MemberAccessExpr*>(expr)) {
        generateMemberAccessExpr(memberAccess);
    } else if (auto* memberAssign = dynamic_cast<MemberAssignExpr*>(expr)) {
        generateMemberAssignExpr(memberAssign);
    } else if (auto* arrayLit = dynamic_cast<ArrayLiteral*>(expr)) {
        generateArrayLiteral(arrayLit);
    } else if (auto* indexExpr = dynamic_cast<IndexExpr*>(expr)) {
        generateIndexExpr(indexExpr);
    } else if (auto* indexAssign = dynamic_cast<IndexAssignExpr*>(expr)) {
        generateIndexAssignExpr(indexAssign);
    } else if (auto* prefixOp = dynamic_cast<PrefixOp*>(expr)) {
        generatePrefixOp(prefixOp);
    } else if (auto* postfixOp = dynamic_cast<PostfixOp*>(expr)) {
        generatePostfixOp(postfixOp);
    } else if (auto* compoundAssign = dynamic_cast<CompoundAssignExpr*>(expr)) {
        generateCompoundAssignExpr(compoundAssign);
    } else if (auto* lambda = dynamic_cast<LambdaExpr*>(expr)) {
        generateLambdaExpr(lambda);
    } else if (auto* matchExpr = dynamic_cast<MatchExpr*>(expr)) {
        generateMatchExpr(matchExpr);
    } else if (auto* wildcardExpr = dynamic_cast<WildcardExpr*>(expr)) {
        generateWildcardExpr(wildcardExpr);
    } else if (auto* blockExpr = dynamic_cast<BlockExpr*>(expr)) {
        generateBlockExpr(blockExpr);
    }
}

void CodeGenerator::generateBlockExpr(BlockExpr* expr) {
    beginScope();
    for (auto& stmt : expr->statements) {
        generateStmt(stmt.get());
    }
    endScope();
}

void CodeGenerator::generateIntegerLiteral(IntegerLiteral* expr) {
    chunk.emit(OpCode::PUSH_INT, expr->value);
}

void CodeGenerator::generateFloatLiteral(FloatLiteral* expr) {
    chunk.emit(OpCode::PUSH_FLOAT, expr->value);
}

void CodeGenerator::generateStringLiteral(StringLiteral* expr) {
    chunk.emit(OpCode::PUSH_STRING, expr->value);
}

void CodeGenerator::generateBoolLiteral(BoolLiteral* expr) {
    chunk.emit(OpCode::PUSH_BOOL, expr->value);
}

void CodeGenerator::generateNilLiteral(NilLiteral* /*expr*/) {
    chunk.emit(OpCode::PUSH_NIL);
}

void CodeGenerator::generateIdentifier(Identifier* expr) {
    int local = resolveLocal(expr->name);
    if (local != -1) {
        chunk.emit(OpCode::LOAD_LOCAL, local);
    } else {
        int global = resolveGlobal(expr->name);
        chunk.emit(OpCode::LOAD_GLOBAL, global);
    }
}

void CodeGenerator::generateBinaryOp(BinaryOp* expr) {
    generateExpr(expr->left.get());
    generateExpr(expr->right.get());

    switch (expr->op) {
        case TokenType::PLUS: chunk.emit(OpCode::ADD); break;
        case TokenType::MINUS: chunk.emit(OpCode::SUB); break;
        case TokenType::STAR: chunk.emit(OpCode::MUL); break;
        case TokenType::SLASH: chunk.emit(OpCode::DIV); break;
        case TokenType::PERCENT: chunk.emit(OpCode::MOD); break;
        case TokenType::EQ: chunk.emit(OpCode::EQ); break;
        case TokenType::NEQ: chunk.emit(OpCode::NEQ); break;
        case TokenType::LT: chunk.emit(OpCode::LT); break;
        case TokenType::GT: chunk.emit(OpCode::GT); break;
        case TokenType::LTE: chunk.emit(OpCode::LTE); break;
        case TokenType::GTE: chunk.emit(OpCode::GTE); break;
        case TokenType::AND: chunk.emit(OpCode::AND); break;
        case TokenType::OR: chunk.emit(OpCode::OR); break;
        default: break;
    }
}

void CodeGenerator::generateUnaryOp(UnaryOp* expr) {
    generateExpr(expr->operand.get());

    switch (expr->op) {
        case TokenType::MINUS: chunk.emit(OpCode::NEG); break;
        case TokenType::NOT: chunk.emit(OpCode::NOT); break;
        default: break;
    }
}

void CodeGenerator::generateCallExpr(CallExpr* expr) {
    // Check if this is a method call (obj.method())
    auto* memberAccess = dynamic_cast<MemberAccessExpr*>(expr->callee.get());
    if (memberAccess) {
        // Generate the object
        generateExpr(memberAccess->object.get());

        // Handle built-in methods
        std::string methodName = memberAccess->memberName;

        // Array methods
        if (methodName == "push") {
            // arr.push(value) - Stack: [array, value]
            if (expr->arguments.size() != 1) {
                // Error: push requires exactly 1 argument
                return;
            }
            generateExpr(expr->arguments[0].get());
            chunk.emit(OpCode::ARRAY_PUSH);
            return;
        } else if (methodName == "pop") {
            // arr.pop() - Stack: [array]
            if (expr->arguments.size() != 0) {
                // Error: pop requires no arguments
                return;
            }
            chunk.emit(OpCode::ARRAY_POP);
            return;
        } else if (methodName == "length") {
            // arr.length() or str.length() - Stack: [array/string]
            if (expr->arguments.size() != 0) {
                // Error: length requires no arguments
                return;
            }
            // We need to determine if it's array or string at runtime
            // For now, we'll emit both opcodes and let the VM figure it out
            // Actually, we'll use a single opcode that works for both
            chunk.emit(OpCode::ARRAY_LENGTH);  // Works for both arrays and strings
            return;
        } else if (methodName == "substring") {
            // str.substring(start, end) - Stack: [string, start, end]
            if (expr->arguments.size() != 2) {
                // Error: substring requires exactly 2 arguments
                return;
            }
            generateExpr(expr->arguments[0].get());
            generateExpr(expr->arguments[1].get());
            chunk.emit(OpCode::STRING_SUBSTRING);
            return;
        }

        // If we get here, it's not a built-in method
        // Fall through to error
        return;
    }

    // Check if calling a direct identifier
    auto* ident = dynamic_cast<Identifier*>(expr->callee.get());
    if (ident) {
        // Special case for built-in functions
        if (ident->name == "print") {
            for (auto& arg : expr->arguments) {
                generateExpr(arg.get());
                chunk.emit(OpCode::PRINT);
            }
            return;
        }

        // Math functions
        if (ident->name == "abs") {
            generateExpr(expr->arguments[0].get());
            chunk.emit(OpCode::ABS);
            return;
        }

        if (ident->name == "max") {
            generateExpr(expr->arguments[0].get());
            generateExpr(expr->arguments[1].get());
            chunk.emit(OpCode::MAX);
            return;
        }

        if (ident->name == "min") {
            generateExpr(expr->arguments[0].get());
            generateExpr(expr->arguments[1].get());
            chunk.emit(OpCode::MIN);
            return;
        }

        // String conversion functions
        if (ident->name == "parseInt") {
            generateExpr(expr->arguments[0].get());
            chunk.emit(OpCode::PARSE_INT);
            return;
        }

        if (ident->name == "toString") {
            generateExpr(expr->arguments[0].get());
            chunk.emit(OpCode::TO_STRING);
            return;
        }

        // String manipulation functions
        if (ident->name == "toUpper") {
            generateExpr(expr->arguments[0].get());
            chunk.emit(OpCode::TO_UPPER);
            return;
        }

        if (ident->name == "toLower") {
            generateExpr(expr->arguments[0].get());
            chunk.emit(OpCode::TO_LOWER);
            return;
        }

        // Check if this is a recursive call
        if (ident->name == currentFunctionName) {
            for (auto& arg : expr->arguments) {
                generateExpr(arg.get());
            }
            chunk.emit(OpCode::CALL, ident->name);
            return;
        }

        // Check if this is a known function
        if (chunk.findFunction(ident->name)) {
            // It's a named function
            for (auto& arg : expr->arguments) {
                generateExpr(arg.get());
            }
            chunk.emit(OpCode::CALL, ident->name);
            return;
        }

        // Check if this is a local or global variable (could be a closure)
        int local = resolveLocal(ident->name);
        int global = (local == -1) ? resolveGlobal(ident->name) : -1;

        if (local != -1 || global != -1) {
            // This is a variable, could be a closure
            // Load it first, then call as closure
            generateExpr(expr->callee.get());  // Load the variable

            // Push arguments
            for (auto& arg : expr->arguments) {
                generateExpr(arg.get());
            }

            // Call as closure
            chunk.emit(OpCode::CALL_CLOSURE, (int)expr->arguments.size());
            return;
        }

        // Fallback for safety, though semantic analysis should prevent this
        // This case would be an undeclared function
        for (auto& arg : expr->arguments) {
            generateExpr(arg.get());
        }
        chunk.emit(OpCode::CALL, ident->name);
        return;
    }

    // Otherwise, it's a first-class function call (calling a closure)
    // Evaluate the callee expression (should produce a closure on the stack)
    generateExpr(expr->callee.get());

    // Push arguments onto stack
    for (auto& arg : expr->arguments) {
        generateExpr(arg.get());
    }

    // Emit CALL_CLOSURE to call the closure
    chunk.emit(OpCode::CALL_CLOSURE, (int)expr->arguments.size());
}

void CodeGenerator::generateAssignExpr(AssignExpr* expr) {
    generateExpr(expr->value.get());

    int local = resolveLocal(expr->name);
    if (local != -1) {
        chunk.emit(OpCode::STORE_LOCAL, local);
    } else {
        int global = resolveGlobal(expr->name);
        chunk.emit(OpCode::STORE_GLOBAL, global);
    }
}

// Struct support

void CodeGenerator::generateStructDecl(StructDecl* decl) {
    // Register struct metadata with bytecode chunk
    std::vector<std::string> fieldNames;
    for (const auto& field : decl->fields) {
        fieldNames.push_back(field.name);
    }
    chunk.addStruct(decl->name, fieldNames);
    // Struct declarations don't emit runtime code
}

void CodeGenerator::generateStructLiteral(StructLiteral* expr) {
    // Allocate struct: ALLOC_STRUCT <structName>
    chunk.emit(OpCode::ALLOC_STRUCT, expr->structName);

    // For each field initialization, we need to:
    // 1. Keep struct on stack
    // 2. Push value
    // 3. SET_FIELD (which pops both but pushes struct back)

    for (const auto& fieldInit : expr->fields) {
        // Generate field value
        generateExpr(fieldInit.value.get());

        // SET_FIELD <fieldName>
        // Expects: [struct, value] on stack
        // After: struct remains on stack
        chunk.emit(OpCode::SET_FIELD, fieldInit.name);
    }

    // Struct instance remains on stack
}

void CodeGenerator::generateMemberAccessExpr(MemberAccessExpr* expr) {
    // Generate code to get the struct instance on stack
    generateExpr(expr->object.get());
    
    // GET_FIELD <fieldName>
    chunk.emit(OpCode::GET_FIELD, expr->memberName);
    
    // Field value is now on stack
}

void CodeGenerator::generateMemberAssignExpr(MemberAssignExpr* expr) {
    // Generate code to get the struct instance on stack
    generateExpr(expr->object.get());
    
    // Generate the new value
    generateExpr(expr->value.get());
    
    // SET_FIELD <fieldName>
    chunk.emit(OpCode::SET_FIELD, expr->memberName);
    
    // Value remains on stack for chained assignments
}

// Array support

void CodeGenerator::generateArrayLiteral(ArrayLiteral* expr) {
    int size = expr->elements.size();

    // Allocate array with size
    chunk.emit(OpCode::ALLOC_ARRAY, size);

    // Array is now on stack
    // For each element, we need to set it: ARRAY_SET expects [array, index, value]
    for (int i = 0; i < size; i++) {
        // Push index
        chunk.emit(OpCode::PUSH_INT, i);

        // Generate element value
        generateExpr(expr->elements[i].get());

        // Now stack has: [array, index, value]
        // ARRAY_SET will pop index and value, leaving array on stack
        chunk.emit(OpCode::ARRAY_SET);

        // After ARRAY_SET, array is back on stack for next iteration
        // But ARRAY_SET pushes array back, so we're good!
    }

    // Array with all elements set remains on stack
}

void CodeGenerator::generateIndexExpr(IndexExpr* expr) {
    // Generate array expression
    generateExpr(expr->array.get());

    // Generate index expression
    generateExpr(expr->index.get());

    // ARRAY_GET expects: [array, index]
    chunk.emit(OpCode::ARRAY_GET);
}

void CodeGenerator::generateIndexAssignExpr(IndexAssignExpr* expr) {
    // Generate array expression
    generateExpr(expr->array.get());

    // Generate index expression
    generateExpr(expr->index.get());

    // Generate value expression
    generateExpr(expr->value.get());

    // ARRAY_SET expects: [array, index, value]
    chunk.emit(OpCode::ARRAY_SET);
}

void CodeGenerator::generatePrefixOp(PrefixOp* expr) {
    // Prefix increment/decrement: ++x or --x
    // 1. Load variable value
    // 2. Push 1
    // 3. Add or subtract
    // 4. Duplicate result
    // 5. Store back to variable
    // 6. Updated value remains on stack

    int local = resolveLocal(expr->varName);

    // Load current value
    if (local != -1) {
        chunk.emit(OpCode::LOAD_LOCAL, local);
    } else {
        int global = resolveGlobal(expr->varName);
        chunk.emit(OpCode::LOAD_GLOBAL, global);
    }

    // Push 1
    chunk.emit(OpCode::PUSH_INT, 1);

    // Perform operation
    if (expr->op == TokenType::PLUS_PLUS) {
        chunk.emit(OpCode::ADD);
    } else { // MINUS_MINUS
        chunk.emit(OpCode::SUB);
    }

    // Duplicate result so it stays on stack after store
    chunk.emit(OpCode::DUP);

    // Store back to variable
    if (local != -1) {
        chunk.emit(OpCode::STORE_LOCAL, local);
    } else {
        int global = resolveGlobal(expr->varName);
        chunk.emit(OpCode::STORE_GLOBAL, global);
    }
}

void CodeGenerator::generatePostfixOp(PostfixOp* expr) {
    // Postfix increment/decrement: x++ or x--
    // 1. Load variable value
    // 2. Duplicate it (this will be the return value)
    // 3. Push 1
    // 4. Add or subtract
    // 5. Store back to variable
    // 6. Old value remains on stack

    int local = resolveLocal(expr->varName);

    // Load current value
    if (local != -1) {
        chunk.emit(OpCode::LOAD_LOCAL, local);
    } else {
        int global = resolveGlobal(expr->varName);
        chunk.emit(OpCode::LOAD_GLOBAL, global);
    }

    // Duplicate it (this is the return value - the old value)
    chunk.emit(OpCode::DUP);

    // Push 1
    chunk.emit(OpCode::PUSH_INT, 1);

    // Perform operation
    if (expr->op == TokenType::PLUS_PLUS) {
        chunk.emit(OpCode::ADD);
    } else { // MINUS_MINUS
        chunk.emit(OpCode::SUB);
    }

    // Store back to variable (stores the new value from top of stack)
    if (local != -1) {
        chunk.emit(OpCode::STORE_LOCAL, local);
    } else {
        int global = resolveGlobal(expr->varName);
        chunk.emit(OpCode::STORE_GLOBAL, global);
    }

    // Pop the new value, leaving old value on stack
    chunk.emit(OpCode::POP);
}

void CodeGenerator::generateCompoundAssignExpr(CompoundAssignExpr* expr) {
    // Compound assignment: x += 5, x -= 3, etc.
    // Desugar to: x = x op value
    // 1. Load variable
    // 2. Generate value
    // 3. Perform operation
    // 4. Duplicate result
    // 5. Store back
    // 6. Result remains on stack

    int local = resolveLocal(expr->name);

    // Load current value
    if (local != -1) {
        chunk.emit(OpCode::LOAD_LOCAL, local);
    } else {
        int global = resolveGlobal(expr->name);
        chunk.emit(OpCode::LOAD_GLOBAL, global);
    }

    // Generate right-hand side
    generateExpr(expr->value.get());

    // Perform operation
    switch (expr->op) {
        case TokenType::PLUS_EQ:
            chunk.emit(OpCode::ADD);
            break;
        case TokenType::MINUS_EQ:
            chunk.emit(OpCode::SUB);
            break;
        case TokenType::STAR_EQ:
            chunk.emit(OpCode::MUL);
            break;
        case TokenType::SLASH_EQ:
            chunk.emit(OpCode::DIV);
            break;
        default:
            break;
    }

    // Duplicate result so it stays on stack after store
    chunk.emit(OpCode::DUP);

    // Store back to variable
    if (local != -1) {
        chunk.emit(OpCode::STORE_LOCAL, local);
    } else {
        int global = resolveGlobal(expr->name);
        chunk.emit(OpCode::STORE_GLOBAL, global);
    }

    // Pop the stored value, leaving the duplicate as the expression result
    chunk.emit(OpCode::POP);
}

void CodeGenerator::generateLambdaExpr(LambdaExpr* expr) {
    // Generate a unique name for this lambda
    std::string lambdaName = "__lambda" + std::to_string(lambdaCounter++);

    // Emit JUMP to skip over the lambda body during linear execution
    chunk.emit(OpCode::JUMP, 0);
    int skipJump = chunk.code.size() - 1;

    // Record the lambda function start address
    int lambdaStart = chunk.code.size();

    // Begin new scope for lambda parameters and body
    beginScope();

    // Declare parameters as locals
    for (auto& param : expr->parameters) {
        declareLocal(param.name);
    }

    // Generate lambda body
    for (auto& stmt : expr->body) {
        generateStmt(stmt.get());
    }

    // Ensure lambda ends with RETURN
    // If the last instruction is not RETURN, add implicit return nil
    if (chunk.code.empty() || chunk.code.back().opcode != OpCode::RETURN) {
        chunk.emit(OpCode::PUSH_NIL);
        chunk.emit(OpCode::RETURN);
    }

    // Record lambda metadata in function table
    int paramCount = expr->parameters.size();
    chunk.addFunction(lambdaName, paramCount, lambdaStart, localCount);

    endScope();

    // Patch the JUMP to skip the lambda body
    patchJump(skipJump);

    // Now emit MAKE_CLOSURE instruction to create the closure object
    // The MAKE_CLOSURE instruction will:
    // 1. Create a closure with the function address
    // 2. Capture any free variables from the current scope
    // 3. Push the closure object onto the stack

    // For simplicity, we'll emit the lambda name and let the VM look it up
    chunk.emit(OpCode::MAKE_CLOSURE, lambdaName);

    // TODO: For full closure support, we need to:
    // 1. Analyze which variables from outer scopes are referenced in the lambda
    // 2. Emit instructions to push those captured values
    // 3. Store them in the closure object
    // For now, this creates a simple closure without captured variables
}


void CodeGenerator::generateMatchExpr(MatchExpr* expr) {
    // Match expressions compile to a series of if-else checks
    // For each arm, we compare scrutinee with pattern and jump to value if equal

    // Generate scrutinee once and store it temporarily
    generateExpr(expr->scrutinee.get());
    // Scrutinee is now on top of stack

    std::vector<int> endJumps;  // Track jumps to end of match

    for (size_t i = 0; i < expr->arms.size(); i++) {
        auto& arm = expr->arms[i];

        // Check if this is the last arm
        bool isLast = (i == expr->arms.size() - 1);

        // Check if this is a wildcard pattern
        bool isWildcard = dynamic_cast<WildcardExpr*>(arm.pattern.get()) != nullptr;

        if (isWildcard) {
            // Wildcard matches everything - pop scrutinee and evaluate value
            chunk.emit(OpCode::POP);  // Pop scrutinee
            generateExpr(arm.value.get());
            break;  // Wildcard should be last, we're done
        }

        // Duplicate scrutinee for comparison
        chunk.emit(OpCode::DUP);

        // Generate pattern
        generateExpr(arm.pattern.get());

        // Compare: scrutinee == pattern
        chunk.emit(OpCode::EQ);

        // If not equal, jump to next arm
        chunk.emit(OpCode::JUMP_IF_FALSE, 0);
        int nextArmJump = chunk.code.size() - 1;

        // Pattern matched! Pop scrutinee and evaluate value
        chunk.emit(OpCode::POP);  // Pop scrutinee
        generateExpr(arm.value.get());

        // Jump to end of match
        if (!isLast) {
            chunk.emit(OpCode::JUMP, 0);
            endJumps.push_back(chunk.code.size() - 1);
        }

        // Patch jump to next arm
        patchJump(nextArmJump);
    }

    // Patch all end jumps to here
    for (int jumpAddr : endJumps) {
        patchJump(jumpAddr);
    }
}

void CodeGenerator::generateWildcardExpr(WildcardExpr* /*expr*/) {
    // Wildcard shouldn't be generated as a standalone expression
    // It's only used within match expressions
    // For safety, push a placeholder
    chunk.emit(OpCode::PUSH_NIL);
}

