# SmartEnv Rule Compiler

A custom, library-free C++ compiler and simulation engine for the **SmartEnv** environmental rule language (DSL). Built to implement rule-based climate controls (temperature, CO2, humidity) for IoT sensors, this project is designed to address key academic compiler design challenges: **minimizing communication gaps**, **preventing novice programmer frustration**, and **recovering from syntax errors without cascading** using structured panic-mode synchronization.

---

## 💻 What We Built

This project is a complete, self-contained compiler pipeline written in modular C++17 without any third-party parser generators (e.g. Lex/Yacc, Flex/Bison).

1. **Token State-Machine Lexer (`lexer.cpp`)**:
   * Implements a finite state machine (FSM) to tokenize source code.
   * Tracks line and column positions precisely.
   * Emits clear lexical errors (e.g., unclosed strings, double decimal points in floats).

2. **Recursive Descent Parser (`parser.cpp`)**:
   * Validates token streams against a formal EBNF grammar specification.
   * Generates a structured Abstract Syntax Tree (AST).
   * Implements **Panic-Mode Error Recovery** to skip to statement boundaries (`;`) or block markers (`end`) to catch subsequent real errors without cascading compiler crashes.

3. **Compiler Driver & Diagnostics Engine (`compiler.cpp`)**:
   * The main executable entry point.
   * Renders color-coded, visual diagnostics with carets (`^`) pointing to errors alongside beginner-friendly hints.
   * Houses the environmental rule execution simulator.

4. **Natively Integrated Dataset Parser**:
   * Natively parses large CSV files inside C++ to validate, stream, and evaluate sensor rules across historical logs, outputting alerts for invalid numeric values.

---

## 🔄 Compiler Workflow

```
[ Rule File (.txt) ] ──> [ FSM Lexer ] ──> [ Token Stream ] ──> [ Parser ] ──> [ AST Node Tree ]
                                                                                   │
                                                      ┌────────────────────────────┴───────────┐
                                                      ▼                                        ▼
                                            [ Single Simulation ]                    [ Dataset Streaming ]
                                            temp = 32.5 (CommandLine)                streams row-by-row
                                                      │                                        │
                                                      ▼                                        ▼
                                            [ Actuator Actions ]                     [ Executed Actions Log ]
```

---

## 🚀 How to Run the Project

### Prerequisites
* A C++ compiler supporting the **C++17** standard (like `g++` or `clang++`).
* Python 3 (optional, for running the Python dataset test script).

### 1. Direct Rule Compilation & Single Value Simulation
You can compile rules and simulate execution for single values directly:
```bash
# Compile the main C++ compiler
g++ -std=c++17 compiler.cpp -o env_compiler

# Run simulation for a valid Temperature Rule where temp = 35.0 (Triggers actions)
./env_compiler test1_temp_rule.txt temp 35.0

# Run simulation where temp = 25.0 (Condition not met, actions bypassed)
./env_compiler test1_temp_rule.txt temp 25.0
```

### 2. Native C++ Dataset Simulation Mode
To simulate the execution of a rule across a dataset (streaming CSV logs row-by-row), use the `-dataset` flag:
```bash
./env_compiler test2_co2_rule.txt -dataset "CO2_Sensor_Data_2026-03-09 - Sheet1.csv"
```
*If the compiler hits non-numeric values inside the CSV (like `abc`), it flags the row number, column header, and outputs a visual simulation value error alert on the terminal.*

### 3. Automated Compile and Test Suite
We have provided a compiler-orchestrator (`output_sim.cpp`) that automatically builds the compiler and executes all valid rules and syntax error scenarios:
```bash
# Compile the simulation orchestrator
g++ -std=c++17 output_sim.cpp -o sim_runner

# Execute the test suite
./sim_runner
```

---

## 📂 Project Structure

* `compiler.cpp`: Driver compiler containing terminal output templates, CSV reader, and simulation functions.
* `parser.cpp`: AST classes, recursive parsing functions, and panic-mode synchronization.
* `lexer.cpp`: Token categories, FSM logic, and string scanning states.
* `output_sim.cpp`: Orchestration suite to compile and verify all rules automatically.
* `dataset_sim.py`: Companion python wrapper to test CSV log streaming.
* `test1_temp_rule.txt`, `test2_co2_rule.txt`, `test3_humidity_rule.txt`: Valid SmartEnv rule scripts.
* `test5_syntax_error.txt`: A rule script containing multiple syntax errors to showcase recovery.
* `CO2_Sensor_Data_2026-03-09 - Sheet1.csv`: Real-world sensor log used for database testing.
* `project_report.md` / `project_report.docx`: Comprehensive project specification and EBNF grammar report.
