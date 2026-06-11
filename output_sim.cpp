#include <iostream>
#include <cstdlib>
#include <string>

int main() {
    std::cout << "\033[1;35m====================================================================\033[0m\n";
    std::cout << "\033[1;35m               SMARTENV COMPILER DEMO & SIMULATOR                  \033[0m\n";
    std::cout << "\033[1;35m====================================================================\033[0m\n\n";

    // Step 1: Build the compiler
    std::cout << "Step 1: Compiling the SmartEnv compiler from source...\n";
    std::string buildCmd = "g++ -std=c++17 compiler.cpp -o env_compiler";
    std::cout << "Running command: " << buildCmd << "\n";
    int buildResult = std::system(buildCmd.c_str());
    if (buildResult != 0) {
        std::cerr << "Build failed. Make sure g++ is installed and supports C++17.\n";
        return 1;
    }
    std::cout << "\033[1;32mBuild Successful! Binary 'env_compiler' created.\033[0m\n\n";

    // Step 2: Test Case 1 (Valid Temp Rule)
    std::cout << "Step 2: Simulating valid Temperature Rule (test1_temp_rule.txt)...\n";
    std::cout << "Case A: temp = 25.0 (No action expected)\n";
    std::system("./env_compiler test1_temp_rule.txt temp 25.0");
    std::cout << "\nCase B: temp = 32.5 (Actions expected)\n";
    std::system("./env_compiler test1_temp_rule.txt temp 32.5");

    // Step 3: Test Case 2 (Valid CO2 Rule)
    std::cout << "\nStep 3: Simulating valid CO2 Rule (test2_co2_rule.txt)...\n";
    std::cout << "Case A: co2 = 800 (No action expected)\n";
    std::system("./env_compiler test2_co2_rule.txt co2 800");
    std::cout << "\nCase B: co2 = 1200 (Actions expected)\n";
    std::system("./env_compiler test2_co2_rule.txt co2 1200");

    // Step 4: Test Case 3 (Valid Humidity Rule)
    std::cout << "\nStep 4: Simulating valid Humidity Rule (test3_humidity_rule.txt)...\n";
    std::cout << "Case A: humidity = 35.0 (Actions expected)\n";
    std::system("./env_compiler test3_humidity_rule.txt humidity 35.0");

    // Step 5: Test Case 5 (Syntax Errors Demonstration)
    std::cout << "\nStep 5: Compiling invalid file (test5_syntax_error.txt) with multiple errors...\n";
    std::cout << "This demonstrates panic-mode recovery and friendly, color-coded error rendering.\n";
    std::system("./env_compiler test5_syntax_error.txt");

    std::cout << "\n\033[1;35m====================================================================\033[0m\n";
    std::cout << "\033[1;35m               DEMO & SIMULATION COMPLETED SUCCESSFULLY             \033[0m\n";
    std::cout << "\033[1;35m====================================================================\033[0m\n";

    return 0;
}
