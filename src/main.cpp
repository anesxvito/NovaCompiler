#include "../include/Lexer.h"
#include "../include/Parser.h"
#include "../include/SemanticAnalyzer.h"
#include "../include/Optimizer.h"
#include "../include/CodeGen.h"
#include "../include/CCodeGen.h"
#include "../include/JSCodeGen.h"
#include "../include/PythonCodeGen.h"
#include "../include/LLVMCodeGen.h"
#include "../include/WASMCodeGen.h"
#include "../include/VM.h"
#include "../include/JIT.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

std::string readFile(const std::string &path)
{
    std::ifstream file(path);
    if (!file)
    {
        std::cerr << "Error: Could not open file '" << path << "'" << std::endl;
        exit(1);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void printHelp()
{
    std::cout << "Nova Compiler - A modern statically-typed programming language\n"
              << std::endl;
    std::cout << "Usage: nova [options] <file.nova>" << std::endl;
    std::cout << "\nOptions:" << std::endl;
    std::cout << "  -h, --help          Show this help message" << std::endl;
    std::cout << "  -l, --lex           Show lexer output (tokens)" << std::endl;
    std::cout << "  -p, --parse         Show parser output (AST)" << std::endl;
    std::cout << "  -s, --semantic      Run semantic analysis only" << std::endl;
    std::cout << "  -d, --disassemble   Show bytecode disassembly" << std::endl;
    std::cout << "  -O, --optimize      Enable optimizations (default: on)" << std::endl;
    std::cout << "  --show-opt          Show optimization statistics" << std::endl;
    std::cout << "  -r, --run           Compile and run the program (default)" << std::endl;
    std::cout << "  --jit             Use JIT backend (equivalent to --target=jit)" << std::endl;
    std::cout << "  --target=<backend>  Choose backend: 'vm', 'c', 'js', 'py', 'llvm', or 'wasm' (default: vm)" << std::endl;
    std::cout << "\nBackends:" << std::endl;
    std::cout << "  vm                  Generate bytecode for custom VM" << std::endl;
    std::cout << "  c                   Generate C code (requires gcc)" << std::endl;
    std::cout << "  js                  Generate JavaScript (requires node)" << std::endl;
    std::cout << "  py                  Generate Python 3 code" << std::endl;
    std::cout << "  llvm                Generate LLVM IR (industry-standard!)" << std::endl;
    std::cout << "  wasm                Generate WebAssembly (runs in browsers!)" << std::endl;
    std::cout << "\nExamples:" << std::endl;
    std::cout << "  nova program.nova               # Compile and run on VM" << std::endl;
    std::cout << "  nova -d program.nova            # Show bytecode" << std::endl;
    std::cout << "  nova --target=c program.nova    # Generate C code" << std::endl;
    std::cout << "  nova --target=js program.nova   # Generate JavaScript" << std::endl;
    std::cout << "  nova --target=py program.nova   # Generate Python" << std::endl;
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        printHelp();
        return 1;
    }

    bool showTokens = false;
    bool showAST = false;
    bool semanticOnly = false;
    bool disassemble = false;
    bool optimize = true;
    bool showOptimizationStats = false;
    bool run = true;
    std::string target = "vm"; // Default to VM backend
    std::string filename;

    // Parse command line arguments
    for (int i = 1; i < argc; i++)
    {
        std::string arg = argv[i];

        if (arg == "-h" || arg == "--help")
        {
            printHelp();
            return 0;
        }
        else if (arg == "-l" || arg == "--lex")
        {
            showTokens = true;
        }
        else if (arg == "-p" || arg == "--parse")
        {
            showAST = true;
        }
        else if (arg == "-s" || arg == "--semantic")
        {
            semanticOnly = true;
        }
        else if (arg == "-d" || arg == "--disassemble")
        {
            disassemble = true;
        }
        else if (arg == "-O" || arg == "--optimize")
        {
            optimize = true;
        }
        else if (arg == "--show-opt")
        {
            showOptimizationStats = true;
        }
        else if (arg == "-r" || arg == "--run")
        {
            run = true;
        }
        else if (arg == "--jit")
        {
            target = "jit";
        }
        else if (arg.substr(0, 9) == "--target=")
        {
            target = arg.substr(9);
            if (target != "vm" && target != "c" && target != "js" && target != "py" && target != "llvm" && target != "wasm" && target != "jit")
            {
                std::cerr << "Error: Invalid target '" << target << "'. Use 'vm', 'c', 'js', 'py', 'llvm', or 'wasm'." << std::endl;
                return 1;
            }
        }
        else if (arg[0] != '-')
        {
            filename = arg;
        }
        else
        {
            std::cerr << "Unknown option: " << arg << std::endl;
            return 1;
        }
    }

    if (filename.empty())
    {
        std::cerr << "Error: No input file specified" << std::endl;
        return 1;
    }

    // Read source file
    std::string source = readFile(filename);

    // LEXICAL ANALYSIS
    Lexer lexer(source);
    auto tokens = lexer.scanTokens();

    if (!lexer.errors.empty())
    {
        for (const auto &error : lexer.errors)
        {
            std::cerr << error << std::endl;
        }
        return 1;
    }

    // SYNTAX ANALYSIS
    Parser parser(tokens);
    auto ast = parser.parse();

    if (!parser.errors.empty())
    {
        for (const auto &error : parser.errors)
        {
            std::cerr << error << std::endl;
        }
        return 1;
    }

    // SEMANTIC ANALYSIS
    SemanticAnalyzer analyzer;
    analyzer.analyze(ast.get());

    if (!analyzer.errors.empty())
    {
        for (const auto &error : analyzer.errors)
        {
            std::cerr << error << std::endl;
        }
        return 1;
    }

    if (semanticOnly)
    {
        std::cout << "Semantic analysis completed successfully!" << std::endl;
        return 0;
    }

    // OPTIMIZATION
    if (optimize)
    {
        Optimizer optimizer;
        optimizer.optimize(ast.get());
    }

    // CODE GENERATION
    if (target == "vm" || target == "jit")
    {
        CodeGenerator codegen;
        auto bytecode = codegen.generate(ast.get());

        if (disassemble)
        {
            bytecode.disassemble(filename);
        }

        if (run)
        {
            if (target == "jit") {
                JITCompiler jitCompiler;
                jitCompiler.compileAndRunToplevel(bytecode);
            } else {
                VirtualMachine vm(bytecode);
                vm.run();
                if (!vm.errors.empty())
                {
                    for (const auto &error : vm.errors)
                    {
                        std::cerr << error << std::endl;
                    }
                    return 1;
                }
            }
        }
    }
    // ... (other targets remain the same)

    return 0;
}