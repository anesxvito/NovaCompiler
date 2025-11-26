#include <iostream>
#include <chrono>
#include <string>
#include <vector>
#include <iomanip>
#include <algorithm>
#include <cstdio>

struct BenchmarkResult {
    std::string backend;
    double compileTime;
    double runTime;
    double totalTime;
    bool success;
    std::string output;
};

std::string exec(const std::string& cmd) {
    char buffer[128];
    std::string result = "";

    FILE* pipe = popen((cmd + " 2>&1").c_str(), "r");
    if (!pipe) return "ERROR";

    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result += buffer;
    }

    pclose(pipe);
    return result;
}

double measureTime(const std::string& cmd) {
    auto start = std::chrono::steady_clock::now();
    exec(cmd);
    auto end = std::chrono::steady_clock::now();

    std::chrono::duration<double, std::milli> duration = end - start;
    return duration.count();
}

BenchmarkResult benchmarkBackend(const std::string& filename, const std::string& backend) {
    BenchmarkResult result;
    result.backend = backend;
    result.success = true;

    std::string compileCmd = "./bin/nova --target=" + backend + " " + filename;
    std::string runCmd = "";

    // Measure compilation time
    auto compileStart = std::chrono::steady_clock::now();
    std::string compileOutput = exec(compileCmd);
    auto compileEnd = std::chrono::steady_clock::now();

    std::chrono::duration<double, std::milli> compileDuration = compileEnd - compileStart;
    result.compileTime = compileDuration.count();

    // Check if compilation succeeded
    if (compileOutput.find("error") != std::string::npos ||
        compileOutput.find("Error") != std::string::npos) {
        result.success = false;
        result.runTime = 0;
        result.totalTime = result.compileTime;
        return result;
    }

    // Measure run time (if applicable)
    if (backend == "vm") {
        runCmd = "./bin/nova " + filename;
    } else {
        // Other backends already compile and run
        result.runTime = 0; // Included in compile time
        result.totalTime = result.compileTime;
        return result;
    }

    auto runStart = std::chrono::steady_clock::now();
    result.output = exec(runCmd);
    auto runEnd = std::chrono::steady_clock::now();

    std::chrono::duration<double, std::milli> runDuration = runEnd - runStart;
    result.runTime = runDuration.count();
    result.totalTime = result.compileTime + result.runTime;

    return result;
}

void printBenchmarkResults(const std::vector<BenchmarkResult>& results) {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════════════════════════════╗\n";
    std::cout << "║                                                                              ║\n";
    std::cout << "║                    🚀 NOVA COMPILER BENCHMARK RESULTS 🚀                     ║\n";
    std::cout << "║                                                                              ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════════════════════╝\n";
    std::cout << "\n";

    // Print header
    std::cout << std::left << std::setw(15) << "Backend"
              << std::right << std::setw(15) << "Compile (ms)"
              << std::setw(15) << "Run (ms)"
              << std::setw(15) << "Total (ms)"
              << std::setw(15) << "Status" << "\n";
    std::cout << std::string(75, '=') << "\n";

    // Find fastest
    double fastestTime = 999999;
    std::string fastestBackend = "";
    for (const auto& r : results) {
        if (r.success && r.totalTime < fastestTime) {
            fastestTime = r.totalTime;
            fastestBackend = r.backend;
        }
    }

    // Print results
    for (const auto& r : results) {
        std::string backendName = r.backend;
        if (r.backend == fastestBackend) {
            backendName += " ⚡";
        }

        std::cout << std::left << std::setw(15) << backendName
                  << std::right << std::setw(15) << std::fixed << std::setprecision(2) << r.compileTime
                  << std::setw(15) << std::fixed << std::setprecision(2) << r.runTime
                  << std::setw(15) << std::fixed << std::setprecision(2) << r.totalTime
                  << std::setw(15) << (r.success ? "✓" : "✗") << "\n";
    }

    std::cout << std::string(75, '=') << "\n";

    // Performance comparison
    std::cout << "\nPerformance Analysis:\n";
    std::cout << "  Fastest backend: " << fastestBackend << " (" << std::fixed << std::setprecision(2) << fastestTime << " ms)\n";

    // Calculate relative speeds
    for (const auto& r : results) {
        if (r.success && r.backend != fastestBackend) {
            double ratio = r.totalTime / fastestTime;
            std::cout << "  " << r.backend << " is " << std::fixed << std::setprecision(2) << ratio << "x slower\n";
        }
    }

    std::cout << "\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <file.nova>\n";
        std::cerr << "Example: " << argv[0] << " examples/factorial.nova\n";
        return 1;
    }

    std::string filename = argv[1];

    std::cout << "\n🔥 Benchmarking Nova compiler with " << filename << "...\n";
    std::cout << "Testing all 6 backends...\n\n";

    std::vector<std::string> backends = {"vm", "c", "js", "py", "llvm", "wasm"};
    std::vector<BenchmarkResult> results;

    for (const auto& backend : backends) {
        std::cout << "Benchmarking " << backend << " backend... ";
        std::cout.flush();

        BenchmarkResult result = benchmarkBackend(filename, backend);
        results.push_back(result);

        if (result.success) {
            std::cout << "✓ (" << std::fixed << std::setprecision(2) << result.totalTime << " ms)\n";
        } else {
            std::cout << "✗ Failed\n";
        }
    }

    printBenchmarkResults(results);

    return 0;
}
