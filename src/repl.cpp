#include "../include/Lexer.h"
#include "../include/Parser.h"
#include "../include/SemanticAnalyzer.h"
#include "../include/Optimizer.h"
#include "../include/CodeGen.h"
#include "../include/Bytecode.h"
#include "../include/VM.h"
#include <iostream>
#include <string>
#include <sstream>
#include <vector>

// REPL State
struct REPLState {
    std::vector<std::string> history;
    std::vector<std::string> statements; // Accumulate all statements
    bool showTokens = false;
    bool showAST = false;
    bool showBytecode = false;
    bool optimize = true;
};


void printHelp() {
    std::cout << "\nAvailable Commands:\n";
    std::cout << "  help              Show this help message\n";
    std::cout << "  exit, quit        Exit the REPL\n";
    std::cout << "  clear             Clear screen\n";
    std::cout << "  history           Show command history\n";
    std::cout << "  :tokens [on|off]  Toggle token display\n";
    std::cout << "  :ast [on|off]     Toggle AST display\n";
    std::cout << "  :bytecode [on|off] Toggle bytecode display\n";
    std::cout << "  :optimize [on|off] Toggle optimization\n";
    std::cout << "\nExamples:\n";
    std::cout << "  let x: int = 5 + 3;\n";
    std::cout << "  print(x * 2);\n";
    std::cout << "  let y: int = 10;\n";
    std::cout << "  print(x + y);\n\n";
}

bool handleCommand(const std::string& input, REPLState& state) {
    if (input == "help") {
        printHelp();
        return true;
    } else if (input == "exit" || input == "quit") {
        std::cout << "\nGoodbye!\n\n";
        return false;
    } else if (input == "clear") {
        std::cout << "\033[2J\033[1;1H"; // ANSI clear screen
        return true;
    } else if (input == "history") {
        std::cout << "\nCommand History:\n";
        for (size_t i = 0; i < state.history.size(); i++) {
            std::cout << "  " << (i+1) << ". " << state.history[i] << "\n";
        }
        std::cout << "\n";
        return true;
    } else if (input == ":tokens on") {
        state.showTokens = true;
        std::cout << "Token display enabled\n";
        return true;
    } else if (input == ":tokens off") {
        state.showTokens = false;
        std::cout << "Token display disabled\n";
        return true;
    } else if (input == ":ast on") {
        state.showAST = true;
        std::cout << "AST display enabled\n";
        return true;
    } else if (input == ":ast off") {
        state.showAST = false;
        std::cout << "AST display disabled\n";
        return true;
    } else if (input == ":bytecode on") {
        state.showBytecode = true;
        std::cout << "Bytecode display enabled\n";
        return true;
    } else if (input == ":bytecode off") {
        state.showBytecode = false;
        std::cout << "Bytecode display disabled\n";
        return true;
    } else if (input == ":optimize on") {
        state.optimize = true;
        std::cout << "Optimization enabled\n";
        return true;
    } else if (input == ":optimize off") {
        state.optimize = false;
        std::cout << "Optimization disabled\n";
        return true;
    }

    return true; // Continue REPL
}

void evaluateLine(const std::string& input, REPLState& state) {
    // Skip empty lines
    if (input.empty()) return;

    // Check if it's a command
    if (!handleCommand(input, state)) {
        return;
    }

    // Add to history
    state.history.push_back(input);

    // If the line doesn't end with semicolon and isn't a command, skip it
    if (input[0] == ':' || input == "help" || input == "exit" ||
        input == "quit" || input == "clear" || input == "history") {
        return;
    }

    // Add statement to accumulated statements
    state.statements.push_back(input);

    // Combine all statements into one program
    std::string program;
    for (const auto& stmt : state.statements) {
        program += stmt + "\n";
    }

    try {
        // Lexical Analysis
        Lexer lexer(program);
        auto tokens = lexer.scanTokens();

        if (state.showTokens) {
            std::cout << "\n[Tokens]\n";
            for (const auto& token : tokens) {
                std::cout << "  " << static_cast<int>(token.type) << ": " << token.lexeme << "\n";
            }
        }

        // Parsing
        Parser parser(tokens);
        auto ast = parser.parse();

        if (state.showAST) {
            std::cout << "\n[AST]\n";
            std::cout << "  Program with " << ast->statements.size() << " statement(s)\n";
        }

        // Semantic Analysis
        SemanticAnalyzer analyzer;
        analyzer.analyze(ast.get());

        // Optimization
        if (state.optimize) {
            Optimizer optimizer;
            optimizer.optimize(ast.get());
        }

        // Code Generation
        CodeGenerator codegen;
        BytecodeChunk chunk = codegen.generate(ast.get());

        if (state.showBytecode) {
            std::cout << "\n[Bytecode]\n";
            chunk.disassemble("REPL");
        }

        // Execute
        VirtualMachine vm(chunk);
        vm.run();

        // Show any errors
        if (!vm.errors.empty()) {
            std::cout << "\n[Runtime Errors]\n";
            for (const auto& error : vm.errors) {
                std::cout << "  " << error << "\n";
            }
        }

    } catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
    }
}

int main() {
    REPLState state;

    std::cout << "--- Nova REPL v1.0 ---" << std::endl;
    std::cout << "Type 'help' for commands or 'exit' to quit." << std::endl;


    std::string line;
    std::string multilineBuffer;
    bool inMultiline = false;

    while (true) {
        // Print prompt
        if (inMultiline) {
            std::cout << "...  ";
        } else {
            std::cout << ">>> ";
        }

        // Read line
        if (!std::getline(std::cin, line)) {
            // EOF (Ctrl+D)
            std::cout << "\n\nGoodbye!\n\n";
            break;
        }

        // Trim leading/trailing whitespace
        size_t start = line.find_first_not_of(" \t");
        size_t end = line.find_last_not_of(" \t");
        if (start == std::string::npos) {
            line = "";
        } else {
            line = line.substr(start, end - start + 1);
        }

        // Check if it's a command (commands execute immediately, no multiline)
        bool isCommand = (!line.empty() && line[0] == ':') ||
                        line == "help" || line == "exit" || line == "quit" ||
                        line == "clear" || line == "history";

        // Check for multiline input (doesn't end with semicolon)
        // BUT: commands should execute immediately
        if (!isCommand && !line.empty() && line.back() != ';' && line.back() != '}') {
            multilineBuffer += line + " ";
            inMultiline = true;
            continue;
        } else if (inMultiline) {
            multilineBuffer += line;
            line = multilineBuffer;
            multilineBuffer.clear();
            inMultiline = false;
        }

        // Evaluate
        evaluateLine(line, state);

        // Check if we should exit
        if (line == "exit" || line == "quit") {
            break;
        }
    }

    return 0;
}
