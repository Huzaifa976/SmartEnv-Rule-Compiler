# Project Report & Specification: SmartEnv Rule Compiler

This report details the design, grammar, implementation details, and run instructions for the **SmartEnv Compiler**, built from scratch in C++. The compiler implements a Domain-Specific Language (DSL) tailored for IoT climate control systems. It is engineered specifically to address the research challenges identified in the dissertation (Algaraibeh, 2023) regarding enhancing compiler error messages for novice programmers.

---

## 1. Language Design & Philosophy

### 1.1 Overview
Novice programmers struggle with complex syntax rules and cryptic error feedback. **SmartEnv** is designed as a minimalist, English-like, rule-based scripting language for environmental control. Programmers can write rules to inspect sensor readings (temperature, humidity, CO2 levels) and execute corresponding control decisions (turning fans, heaters, or sprinklers ON or OFF).

### 1.2 Syntax Rationale
* **Self-documenting Structure**: The syntax uses structure blocks (`rule`, `when`, `then`, `end`) that map directly to logical concepts (name, condition, actions).
* **Minimal Delimiters**: Semicolons are only required at the end of action statements (to separate commands). Conditions do not require complex parenthetical syntax, which reduces common syntax errors like mismatched parentheses.
* **Capitalized State Values**: Control states like `ON` and `OFF` are capitalized keywords, distinguishing them from sensor variables.

---

## 2. Formal Grammar Specification (EBNF)

The formal grammar of the SmartEnv language is specified in Extended Backus-Naur Form (EBNF) below:

```ebnf
RuleList        ::= Rule
Rule            ::= "rule" StringLiteral "when" Condition "then" ActionList "end"
Condition       ::= Identifier RelOperator Value
ActionList      ::= Action { Action }
Action          ::= Identifier "=" State ";"
Value           ::= IntegerLiteral | FloatLiteral | State
State           ::= "ON" | "OFF"
RelOperator     ::= ">" | "<" | ">=" | "<=" | "==" | "!="
Identifier      ::= [a-zA-Z_][a-zA-Z0-9_]*
StringLiteral   ::= '"' { Character } '"'
IntegerLiteral  ::= [0-9]+
FloatLiteral    ::= [0-9]+ "." [0-9]+
```

---

## 3. Compiler Architecture

The compiler is written in modular, library-free C++ to satisfy the project constraints. It consists of the following phases:

```
+-------------+      +----------------+      +--------------+      +------------------+
| Source File | ---> | Lexical Stream | ---> | Parser / AST | ---> |  Enhanced Error  |
|   (Code)    |      |    (Tokens)    |      | Construction |      |   Renderer (or)  |
+-------------+      +----------------+      +--------------+      | Rule Simulator   |
                             |                       |             +------------------+
                             v                       v
                      Lexical Errors           Syntax Errors
```

### 3.1 Lexical Analyzer & State Machine (`lexer.cpp`)
The lexer reads the source file character by character. It implements a Finite State Machine (FSM) that transitions between states:
* `START`: Skips whitespace and routes based on the initial character.
* `IN_IDENTIFIER`: Accumulates alphanumeric characters to match keywords (`rule`, `when`, `then`, `end`, `ON`, `OFF`) or variables.
* `IN_NUMBER` & `IN_FLOAT`: Scans numeric digits, validating that no more than one decimal point exists (captures malformed float numbers).
* `IN_STRING`: Accumulates characters inside double-quotes, logging an error if a newline or EOF is hit before the closing quote.
* `IN_OPERATOR`: Scans comparison and assignment operators (`>`, `<`, `>=`, `<=`, `=`, `==`, `!=`).

### 3.2 Parser & AST Generation (`parser.cpp`)
The parser is a recursive descent parser. It validates the token stream against the EBNF grammar rules. If validation succeeds, it generates an Abstract Syntax Tree (AST) comprising:
* `RuleNode`: Represents the root node containing the rule name.
* `ConditionNode`: Holds the condition variable, operator, and comparison limit.
* `ActionNode`: Holds the action assignments (e.g. setting an actuator state).

---

## 4. Addressing Dissertation Problem Statements

The compiler is specifically engineered to solve the four main problems highlighted in compiler design literature:

| Problem Statement | Traditional Compiler Behavior | SmartEnv Compiler Solution |
| :--- | :--- | :--- |
| **Communication Gap** | Cryptic parser codes like `syntax error, unexpected $end, expecting '}'`. | Human-understandable diagnostics stating exactly what was expected in plain English. |
| **Frustration for Novices** | Confusing compiler jargon and pointing to obscure parser states. | Incorporates a **Friendly Hint** for every error, showing examples of valid code syntax. |
| **Inefficiency in Debugging** | Printing generic error logs with misleading line coordinates. | Outputs the exact source code line with a visual caret (`^`) pointing to the offending character. |
| **Misleading Behavior** | Cascading: one missing semicolon triggers 50+ subsequent false errors. | **Panic-Mode Recovery**: The parser registers the error, recovers at statement or block boundaries, and continues checking for real errors. |

### Error Visualization Example:
```text
=== COMPILER ERROR ================================================
[!] Problem: Expected a comparison operator (like >, <, >=, <=, ==, !=) in the condition.
[i] Location: Line 3, Column 10

  3 |     temp @ 35.0
    |          ^ (Error detected here)

💡 Friendly Hint: Compare the variable using one of the comparison operators. Example: temp > 30.0
===================================================================
```

---

## 5. Execution & Simulation Environment

When compilation is successful, the compiler driver (`compiler.cpp`) supports a simulation engine. It allows testing the compiled rules using two modes:
1. **Single Value Mode**: Pass a sensor name and its current value (e.g. `temp 32.5`). The engine evaluates the condition and shows the actions.
2. **Dataset Streaming Mode**: Pass the `-dataset` flag and a CSV dataset file (e.g., `-dataset CO2_Sensor_Data_2026-03-09 - Sheet1.csv`). The engine streams the sensor columns row-by-row, prints rule triggers, and flags any non-numeric values in the dataset using enhanced diagnostics.

---

## 6. How to Run the Project

Follow these step-by-step instructions to compile and execute the compiler.

### 6.1 Requirements
* A C++ compiler supporting the **C++17** standard (like `g++` or `clang++`).
* A command terminal (Terminal in macOS/Linux or CMD/PowerShell in Windows).

### 6.2 Manual Compilation & Testing
To compile the compiler driver manually, open your terminal in the project directory and run:

```bash
# 1. Compile the compiler driver
g++ -std=c++17 compiler.cpp -o env_compiler

# 2. Compile a valid temperature rule and run a simulation where temp = 35.0
./env_compiler test1_temp_rule.txt temp 35.0

# 3. Run a simulation using the native dataset parser (using the local copy of the CSV dataset)
./env_compiler test2_co2_rule.txt -dataset "CO2_Sensor_Data_2026-03-09 - Sheet1.csv"

# 4. Compile the syntax error file to view the enhanced error feedback
./env_compiler test5_syntax_error.txt
```

### 6.3 Automated Simulation Suite
We have provided an orchestrator file (`output_sim.cpp`) that automates building, running, and testing all scenarios. To run the complete suite with a single command:

```bash
# Compile the simulation orchestrator
g++ -std=c++17 output_sim.cpp -o sim_runner

# Run the simulation suite
./sim_runner
```
This script will build the compiler, test all correct rules (showing successful AST compilation and executed sensor actions), and run the error demo file to verify the friendly diagnostics output.
