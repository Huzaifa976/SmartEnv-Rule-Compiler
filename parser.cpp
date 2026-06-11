#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include "lexer.cpp"

struct ParserError {
    std::string message;
    Token token;
    std::string hint;
};

// AST Nodes
struct ASTNode {
    virtual ~ASTNode() = default;
    virtual void print(int indent = 0) const = 0;
};

struct ConditionNode : public ASTNode {
    std::string variable;
    std::string op;
    std::string value;

    void print(int indent = 0) const override {
        std::string spaces(indent, ' ');
        std::cout << spaces << "Condition: " << variable << " " << op << " " << value << "\n";
    }
};

struct ActionNode : public ASTNode {
    std::string variable;
    std::string value; // "ON", "OFF", or numeric

    void print(int indent = 0) const override {
        std::string spaces(indent, ' ');
        std::cout << spaces << "Action: Set " << variable << " = " << value << "\n";
    }
};

struct RuleNode : public ASTNode {
    std::string ruleName;
    std::shared_ptr<ConditionNode> condition;
    std::vector<std::shared_ptr<ActionNode>> actions;

    void print(int indent = 0) const override {
        std::string spaces(indent, ' ');
        std::cout << spaces << "Rule: \"" << ruleName << "\"\n";
        if (condition) {
            condition->print(indent + 2);
        } else {
            std::cout << spaces << "  Condition: [NULL / Syntax Error]\n";
        }
        std::cout << spaces << "  Actions:\n";
        for (const auto& action : actions) {
            action->print(indent + 4);
        }
    }
};

class Parser {
private:
    Lexer& lexer;
    Token currentToken;
    std::vector<ParserError> errors;

    void advance() {
        currentToken = lexer.nextToken();
    }

    bool check(TokenType type) const {
        return currentToken.type == type;
    }

    bool match(TokenType type) {
        if (check(type)) {
            advance();
            return true;
        }
        return false;
    }

    Token consume(TokenType type, const std::string& errMsg, const std::string& hintMsg) {
        if (check(type)) {
            Token t = currentToken;
            advance();
            return t;
        }
        error(errMsg, currentToken, hintMsg);
        return Token{TokenType::TOK_ERROR, "", currentToken.line, currentToken.column};
    }

    void error(const std::string& message, const Token& token, const std::string& hint) {
        errors.push_back(ParserError{message, token, hint});
    }

    // Panic-mode recovery: synchronizes the parser to the next statement or block boundary
    void synchronize() {
        advance();
        while (currentToken.type != TokenType::TOK_EOF) {
            // Synchronize at the end of statement (semicolon) or block boundaries
            if (currentToken.type == TokenType::SEMICOLON) {
                advance(); // consume semicolon and restart parsing next statement
                return;
            }
            if (currentToken.type == TokenType::END || 
                currentToken.type == TokenType::RULE || 
                currentToken.type == TokenType::WHEN || 
                currentToken.type == TokenType::THEN) {
                return;
            }
            advance();
        }
    }

public:
    Parser(Lexer& lex) : lexer(lex) {
        advance(); // load the first token
    }

    const std::vector<ParserError>& getErrors() const {
        return errors;
    }

    bool hasErrors() const {
        return !errors.empty();
    }

    std::shared_ptr<RuleNode> parse() {
        auto ruleNode = std::make_shared<RuleNode>();

        // 1. Match 'rule' keyword
        if (currentToken.type != TokenType::RULE) {
            error("Expected the keyword 'rule' to start the rule definition.", 
                  currentToken, 
                  "Every rule must start with the 'rule' keyword. Example: rule \"TempRule\"");
            synchronize();
        } else {
            advance();
        }

        // 2. Match Rule Name (String literal)
        if (currentToken.type == TokenType::LIT_STRING) {
            ruleNode->ruleName = currentToken.value;
            advance();
        } else {
            error("Expected a rule name in double quotes after the 'rule' keyword.", 
                  currentToken, 
                  "Provide a description of the rule in double quotes. Example: rule \"High Temperature Warning\"");
            if (currentToken.type != TokenType::WHEN) {
                synchronize();
            }
        }

        // 3. Match 'when' keyword
        if (currentToken.type == TokenType::WHEN) {
            advance();
        } else {
            error("Expected the keyword 'when' to introduce the condition block.", 
                  currentToken, 
                  "Add the 'when' keyword after the rule name to define when this rule should trigger.");
            if (currentToken.type != TokenType::IDENTIFIER && currentToken.type != TokenType::THEN) {
                synchronize();
            }
        }

        // 4. Parse Condition
        if (currentToken.type == TokenType::IDENTIFIER) {
            ruleNode->condition = parseCondition();
        } else if (currentToken.type != TokenType::THEN) {
            error("Expected a condition statement (e.g., variable > limit).", 
                  currentToken, 
                  "A rule condition compares a sensor variable (like 'temp') to a threshold value. Example: temp > 30.0");
            synchronize();
        }

        // 5. Match 'then' keyword
        if (currentToken.type == TokenType::THEN) {
            advance();
        } else {
            error("Expected the keyword 'then' after the condition block.", 
                  currentToken, 
                  "Add the 'then' keyword after the condition to introduce the actions to execute.");
            if (currentToken.type != TokenType::IDENTIFIER && currentToken.type != TokenType::END) {
                synchronize();
            }
        }

        // 6. Parse Actions (one or more action statements)
        while (currentToken.type == TokenType::IDENTIFIER) {
            auto action = parseAction();
            if (action) {
                ruleNode->actions.push_back(action);
            }
        }

        if (ruleNode->actions.empty() && !hasErrors()) {
            error("Expected at least one action statement (e.g., fan = ON;).", 
                  currentToken, 
                  "Rules require actions to run when conditions are met. Example: alarm = ON;");
        }

        // 7. Match 'end' keyword
        consume(TokenType::END, 
                "Expected the keyword 'end' to close the rule block.", 
                "Mark the end of the rule block using the 'end' keyword on a new line.");

        return ruleNode;
    }

private:
    std::shared_ptr<ConditionNode> parseCondition() {
        auto cond = std::make_shared<ConditionNode>();
        
        // Match Variable
        cond->variable = currentToken.value;
        advance();

        // Match Comparison Operator
        if (currentToken.type == TokenType::OP_GT || currentToken.type == TokenType::OP_LT ||
            currentToken.type == TokenType::OP_GE || currentToken.type == TokenType::OP_LE ||
            currentToken.type == TokenType::OP_EQ || currentToken.type == TokenType::OP_NE) {
            cond->op = tokenTypeToString(currentToken.type);
            advance();
        } else {
            error("Expected a comparison operator (like >, <, >=, <=, ==, !=) in the condition.", 
                  currentToken, 
                  "Compare the variable using one of the comparison operators. Example: temp > 30.0");
            synchronize();
            return nullptr;
        }

        // Match Value
        if (currentToken.type == TokenType::LIT_INT || currentToken.type == TokenType::LIT_FLOAT ||
            currentToken.type == TokenType::STATE_ON || currentToken.type == TokenType::STATE_OFF) {
            cond->value = currentToken.value;
            advance();
        } else {
            error("Expected a comparison value (like a number or ON/OFF state) in the condition.", 
                  currentToken, 
                  "Compare the variable to an integer, float, or state. Example: temp > 30.0 or fan == ON");
            synchronize();
            return nullptr;
        }

        return cond;
    }

    std::shared_ptr<ActionNode> parseAction() {
        auto act = std::make_shared<ActionNode>();
        
        // Match Variable
        act->variable = currentToken.value;
        advance();

        // Match '='
        if (currentToken.type == TokenType::OP_ASSIGN) {
            advance();
        } else {
            error("Expected '=' (assignment operator) after the action variable name.", 
                  currentToken, 
                  "Assign a state or value to the variable. Example: fan = ON;");
            synchronize();
            return nullptr;
        }

        // Match State or Number
        if (currentToken.type == TokenType::STATE_ON || currentToken.type == TokenType::STATE_OFF ||
            currentToken.type == TokenType::LIT_INT || currentToken.type == TokenType::LIT_FLOAT) {
            act->value = currentToken.value;
            advance();
        } else {
            error("Expected a state (ON or OFF) or a value after '='.", 
                  currentToken, 
                  "Assign a valid state (ON / OFF) or numeric value. Example: fan = ON;");
            synchronize();
            return nullptr;
        }

        // Match ';'
        if (currentToken.type == TokenType::SEMICOLON) {
            advance();
        } else {
            // Missing Semicolon - Very common error!
            // We report it and do NOT call synchronize, we can just continue since we already consumed the value.
            error("Expected a semicolon ';' at the end of this action statement.", 
                  currentToken, 
                  "Every action statement must end with a semicolon. Add ';' at the end of '" + act->variable + " = " + act->value + "'");
        }

        return act;
    }
};
