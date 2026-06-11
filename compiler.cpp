#include <iostream>
#include <fstream>
#include <sstream>
#include <memory>
#include <map>
#include <vector>
#include <algorithm>
#include "parser.cpp"

void printEnhancedError(const ParserError& err, const Lexer& lexer) {
    // Red color for header, bold for labels
    std::cout << "\n\033[1;31m=== COMPILER ERROR ================================================\033[0m\n";
    std::cout << "\033[1;31m[!] Problem:\033[0m " << err.message << "\n";
    std::cout << "\033[1;33m[i] Location:\033[0m Line " << err.token.line << ", Column " << err.token.column << "\n\n";

    // Show source code context
    std::string lineContent = lexer.getLineContent(err.token.line);
    if (!lineContent.empty()) {
        std::cout << "  " << err.token.line << " | " << lineContent << "\n";
        std::cout << "    | ";
        for (int i = 1; i < err.token.column; ++i) {
            std::cout << " ";
        }
        std::cout << "\033[1;31m^\033[0m (Error detected here)\n";
    }

    std::cout << "\n\033[1;32m💡 Friendly Hint:\033[0m " << err.hint << "\n";
    std::cout << "\033[1;31m===================================================================\033[0m\n";
}

void executeRule(const std::shared_ptr<RuleNode>& rule, std::map<std::string, double>& env) {
    if (!rule || !rule->condition) return;
    
    std::string var = rule->condition->variable;
    std::string op = rule->condition->op;
    std::string valStr = rule->condition->value;
    
    if (env.find(var) == env.end()) {
        std::cout << "\033[1;33mSimulation Warning:\033[0m Sensor '" << var << "' is not initialized in the test environment.\n";
        return;
    }
    
    double sensorVal = env[var];
    double limitVal = 0.0;
    bool isNumericLimit = true;
    
    try {
        limitVal = std::stod(valStr);
    } catch (...) {
        isNumericLimit = false;
    }
    
    bool conditionMet = false;
    if (isNumericLimit) {
        if (op == ">") conditionMet = (sensorVal > limitVal);
        else if (op == "<") conditionMet = (sensorVal < limitVal);
        else if (op == ">=") conditionMet = (sensorVal >= limitVal);
        else if (op == "<=") conditionMet = (sensorVal <= limitVal);
        else if (op == "==") conditionMet = (sensorVal == limitVal);
        else if (op == "!=") conditionMet = (sensorVal != limitVal);
    } else {
        std::cout << "\033[1;33mSimulation Warning:\033[0m State comparisons are not fully simulated.\n";
    }
    
    std::cout << "\n\033[1;36m==================== ENVIRONMENT SIMULATION ========================\033[0m\n";
    std::cout << "Rule Checked: \"" << rule->ruleName << "\"\n";
    std::cout << "Sensor Inputs: " << var << " = " << sensorVal << "\n";
    std::cout << "Evaluating: " << var << " " << op << " " << valStr << " -> " 
              << (conditionMet ? "\033[1;32mMET\033[0m" : "\033[1;31mNOT MET\033[0m") << "\n";
    
    if (conditionMet) {
        std::cout << "\033[1;32mActions Triggered:\033[0m\n";
        for (const auto& action : rule->actions) {
            std::cout << "  ➡️ Set " << action->variable << " = " << action->value << "\n";
        }
    } else {
        std::cout << "\033[1;30mActions Bypassed (Condition not met)\033[0m\n";
    }
    std::cout << "\033[1;36m====================================================================\033[0m\n";
}

std::vector<std::string> parseCSVLine(const std::string& line) {
    std::vector<std::string> result;
    std::string current = "";
    bool inQuotes = false;
    for (char ch : line) {
        if (ch == '"') {
            inQuotes = !inQuotes;
        } else if (ch == ',' && !inQuotes) {
            result.push_back(current);
            current = "";
        } else {
            current += ch;
        }
    }
    result.push_back(current);
    return result;
}

int findColumnIndex(const std::vector<std::string>& headers, const std::string& varName) {
    std::string lowerVar = varName;
    for (char& c : lowerVar) c = std::tolower(c);
    
    for (size_t i = 0; i < headers.size(); ++i) {
        std::string lowerHeader = headers[i];
        for (char& c : lowerHeader) c = std::tolower(c);
        
        if (lowerVar == "temp" || lowerVar == "temperature") {
            if (lowerHeader.find("temp") != std::string::npos || lowerHeader.find("temperature") != std::string::npos) {
                return i;
            }
        }
        else if (lowerVar == "co2" || lowerVar == "carbon") {
            if (lowerHeader.find("co2") != std::string::npos || lowerHeader.find("carbon") != std::string::npos) {
                return i;
            }
        }
        else if (lowerVar == "humidity") {
            if (lowerHeader.find("humidity") != std::string::npos) {
                return i;
            }
        }
        else {
            if (lowerHeader.find(lowerVar) != std::string::npos) {
                return i;
            }
        }
    }
    return -1;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <source_file.txt> [sensor_variable] [sensor_value]\n";
        std::cerr << "       " << argv[0] << " <source_file.txt> -dataset <dataset_file.csv>\n";
        return 1;
    }

    std::string filepath = argv[1];
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filepath << "\n";
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();
    file.close();

    std::cout << "Compiling: " << filepath << "...\n";

    Lexer lexer(source);
    Parser parser(lexer);

    std::shared_ptr<RuleNode> ast = parser.parse();

    if (parser.hasErrors()) {
        std::cout << "\n\033[1;31m🔴 Compilation Failed: Found " << parser.getErrors().size() << " error(s).\033[0m\n";
        for (const auto& err : parser.getErrors()) {
            printEnhancedError(err, lexer);
        }
        return 1;
    }

    std::cout << "\n\033[1;32m🟢 Compilation Successful!\033[0m\n\n";
    std::cout << "--- Abstract Syntax Tree (AST) ---\n";
    ast->print(0);
    std::cout << "----------------------------------\n";

    // Dataset Simulation Mode
    if (argc >= 4 && std::string(argv[2]) == "-dataset") {
        std::string datasetPath = argv[3];
        std::ifstream csvFile(datasetPath);
        if (!csvFile.is_open()) {
            std::cerr << "Error: Could not open dataset file " << datasetPath << "\n";
            return 1;
        }
        
        std::string line;
        // Read headers
        std::getline(csvFile, line);
        std::vector<std::string> headers = parseCSVLine(line);
        
        // Handle metadata row if empty
        if (headers.empty() || (headers[0].empty() && headers.size() > 1)) {
            std::getline(csvFile, line);
            headers = parseCSVLine(line);
        }
        
        int dateIdx = -1, timeIdx = -1, varIdx = -1;
        for (size_t i = 0; i < headers.size(); ++i) {
            std::string h = headers[i];
            for (char& c : h) c = std::tolower(c);
            if (h.find("date") != std::string::npos) dateIdx = i;
            else if (h.find("time") != std::string::npos) timeIdx = i;
        }
        
        std::string targetVar = ast->condition ? ast->condition->variable : "";
        varIdx = findColumnIndex(headers, targetVar);
        
        if (varIdx == -1) {
            std::cerr << "Error: Could not find column in CSV for variable '" << targetVar << "'\n";
            return 1;
        }
        
        std::cout << "\n\033[1;35mStarting Simulation using compiler-based dataset parser...\033[0m\n";
        std::cout << "Monitoring variable: '" << targetVar << "' in column: '" << headers[varIdx] << "'\n";
        std::cout << "--------------------------------------------------------------------\n";
        
        int rowNumber = 1;
        int triggerCount = 0;
        int errorCount = 0;
        
        while (std::getline(csvFile, line)) {
            rowNumber++;
            if (line.empty()) continue;
            
            std::vector<std::string> row = parseCSVLine(line);
            if (row.size() <= static_cast<size_t>(varIdx)) continue;
            
            std::string dateVal = (dateIdx != -1 && dateIdx < row.size()) ? row[dateIdx] : "";
            std::string timeVal = (timeIdx != -1 && timeIdx < row.size()) ? row[timeIdx] : "";
            std::string timestamp = dateVal + " " + timeVal;
            
            std::string valStr = row[varIdx];
            valStr.erase(std::remove(valStr.begin(), valStr.end(), '%'), valStr.end());
            valStr.erase(std::remove(valStr.begin(), valStr.end(), ' '), valStr.end());
            valStr.erase(std::remove(valStr.begin(), valStr.end(), '\r'), valStr.end());
            valStr.erase(std::remove(valStr.begin(), valStr.end(), '\n'), valStr.end());
            
            double sensorVal = 0.0;
            try {
                sensorVal = std::stod(valStr);
            } catch (...) {
                errorCount++;
                std::cout << "\n\033[1;31m=== DATASET VALUE ERROR ===========================================\033[0m\n";
                std::cout << "\033[1;31m[!] Problem:\033[0m Sensor value '" << row[varIdx] << "' is not a valid number.\n";
                std::cout << "\033[1;33m[i] Location:\033[0m Dataset Row " << rowNumber << " (Timestamp: " << timestamp << ")\n";
                std::cout << "\033[1;33m[i] Column:\033[0m '" << headers[varIdx] << "'\n";
                std::cout << "💡 \033[1;32mFriendly Hint:\033[0m Ensure the dataset contains only numeric values for sensor columns.\n";
                std::cout << "\033[1;31m===================================================================\033[0m\n\n";
                continue;
            }
            
            // Evaluate condition
            std::string op = ast->condition->op;
            std::string limitStr = ast->condition->value;
            double limitVal = std::stod(limitStr);
            
            bool conditionMet = false;
            if (op == ">") conditionMet = (sensorVal > limitVal);
            else if (op == "<") conditionMet = (sensorVal < limitVal);
            else if (op == ">=") conditionMet = (sensorVal >= limitVal);
            else if (op == "<=") conditionMet = (sensorVal <= limitVal);
            else if (op == "==") conditionMet = (sensorVal == limitVal);
            else if (op == "!=") conditionMet = (sensorVal != limitVal);
            
            if (conditionMet) {
                triggerCount++;
                std::cout << "[" << timestamp << "] \033[1;32mTriggered:\033[0m \"" << ast->ruleName << "\" (Value: " << sensorVal << ") -> Actions executed:\n";
                for (const auto& action : ast->actions) {
                    std::cout << "  ➡️ Set " << action->variable << " = " << action->value << "\n";
                }
            }
        }
        
        std::cout << "\n--------------------------------------------------------------------\n";
        std::cout << "Simulation Completed over " << rowNumber << " rows.\n";
        std::cout << "Total Triggers: " << triggerCount << "\n";
        std::cout << "Total Data Errors detected by Compiler: " << errorCount << "\n";
        std::cout << "--------------------------------------------------------------------\n";
        return 0;
    }
    // Single Value Simulation Mode
    else if (argc >= 4) {
        std::string sensorVar = argv[2];
        double sensorVal = 0.0;
        try {
            sensorVal = std::stod(argv[3]);
        } catch (...) {
            std::cout << "\n\033[1;31m=== SIMULATION INPUT ERROR ========================================\033[0m\n";
            std::cout << "[!] Invalid simulation value: '" << argv[3] << "' is not a valid number.\n";
            std::cout << "💡 Hint: Please provide a valid integer or decimal number for sensor values.\n";
            std::cout << "===================================================================\n";
            return 1;
        }
        
        std::map<std::string, double> env;
        env[sensorVar] = sensorVal;
        
        executeRule(ast, env);
    } else {
        std::cout << "\n(Pro-Tip: Pass sensor variables and values to simulate execution)\n";
        std::cout << "Example: " << argv[0] << " " << filepath << " temp 32.5\n";
    }

    return 0;
}
