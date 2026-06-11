#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <map>

enum class TokenType {
    RULE, WHEN, THEN, END, STATE_ON, STATE_OFF,
    IDENTIFIER,
    LIT_INT, LIT_FLOAT, LIT_STRING,
    OP_GT, OP_LT, OP_GE, OP_LE, OP_EQ, OP_NE, OP_ASSIGN,
    SEMICOLON,
    TOK_EOF, TOK_ERROR
};

inline std::string tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::RULE: return "rule";
        case TokenType::WHEN: return "when";
        case TokenType::THEN: return "then";
        case TokenType::END: return "end";
        case TokenType::STATE_ON: return "ON";
        case TokenType::STATE_OFF: return "OFF";
        case TokenType::IDENTIFIER: return "Identifier";
        case TokenType::LIT_INT: return "Integer Literal";
        case TokenType::LIT_FLOAT: return "Float Literal";
        case TokenType::LIT_STRING: return "String Literal";
        case TokenType::OP_GT: return ">";
        case TokenType::OP_LT: return "<";
        case TokenType::OP_GE: return ">=";
        case TokenType::OP_LE: return "<=";
        case TokenType::OP_EQ: return "==";
        case TokenType::OP_NE: return "!=";
        case TokenType::OP_ASSIGN: return "=";
        case TokenType::SEMICOLON: return ";";
        case TokenType::TOK_EOF: return "EOF";
        case TokenType::TOK_ERROR: return "ERROR";
    }
    return "UNKNOWN";
}

struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;
};

class Lexer {
private:
    std::string source;
    size_t index;
    int line;
    int column;
    std::vector<std::string> sourceLines;

    void splitSourceIntoLines() {
        std::string currentLine = "";
        for (char ch : source) {
            if (ch == '\n') {
                sourceLines.push_back(currentLine);
                currentLine = "";
            } else {
                currentLine += ch;
            }
        }
        sourceLines.push_back(currentLine);
    }

    char peek() const {
        if (index >= source.length()) return '\0';
        return source[index];
    }

    char nextChar() {
        if (index >= source.length()) return '\0';
        char ch = source[index++];
        if (ch == '\n') {
            line++;
            column = 1;
        } else {
            column++;
        }
        return ch;
    }

    void retract() {
        if (index == 0) return;
        index--;
        if (source[index] == '\n') {
            line--;
            // Finding the column of the previous line is complex, but we only retract operators, not newlines.
            column = 1; 
        } else {
            column--;
        }
    }

public:
    Lexer(const std::string& src) : source(src), index(0), line(1), column(1) {
        splitSourceIntoLines();
    }

    std::string getLineContent(int lineNum) const {
        if (lineNum < 1 || lineNum > static_cast<int>(sourceLines.size())) return "";
        return sourceLines[lineNum - 1];
    }

    Token nextToken() {
        while (peek() != '\0') {
            char ch = peek();

            // Skip whitespaces
            if (isspace(ch)) {
                nextChar();
                continue;
            }

            int startLine = line;
            int startCol = column;

            // Identifiers and Keywords
            if (isalpha(ch) || ch == '_') {
                std::string lexeme = "";
                lexeme += nextChar();
                while (isalnum(peek()) || peek() == '_') {
                    lexeme += nextChar();
                }

                TokenType type = TokenType::IDENTIFIER;
                if (lexeme == "rule") type = TokenType::RULE;
                else if (lexeme == "when") type = TokenType::WHEN;
                else if (lexeme == "then") type = TokenType::THEN;
                else if (lexeme == "end") type = TokenType::END;
                else if (lexeme == "ON") type = TokenType::STATE_ON;
                else if (lexeme == "OFF") type = TokenType::STATE_OFF;

                return Token{type, lexeme, startLine, startCol};
            }

            // Numeric Literals (Integers and Floats)
            if (isdigit(ch)) {
                std::string lexeme = "";
                lexeme += nextChar();
                bool isFloat = false;

                while (isdigit(peek())) {
                    lexeme += nextChar();
                }

                if (peek() == '.') {
                    isFloat = true;
                    lexeme += nextChar();
                    if (!isdigit(peek())) {
                        // Malformed float like "12."
                        return Token{TokenType::TOK_ERROR, "Malformed float literal: expected decimal digits after the decimal point.", line, column};
                    }
                    while (isdigit(peek())) {
                        lexeme += nextChar();
                    }
                }

                if (peek() == '.') {
                    // Double dot error like "12.3.4"
                    nextChar();
                    return Token{TokenType::TOK_ERROR, "Malformed number: a numeric literal cannot contain multiple decimal points.", line, column};
                }

                TokenType type = isFloat ? TokenType::LIT_FLOAT : TokenType::LIT_INT;
                return Token{type, lexeme, startLine, startCol};
            }

            // String Literals
            if (ch == '"') {
                nextChar(); // consume open quote
                std::string lexeme = "";
                while (peek() != '\0' && peek() != '"' && peek() != '\n') {
                    lexeme += nextChar();
                }

                if (peek() == '"') {
                    nextChar(); // consume close quote
                    return Token{TokenType::LIT_STRING, lexeme, startLine, startCol};
                }

                // Unclosed string literal error
                return Token{TokenType::TOK_ERROR, "Unclosed string literal: you opened a text string with '\"' but did not close it before the end of the line.", startLine, startCol};
            }

            // Delimiters
            if (ch == ';') {
                nextChar();
                return Token{TokenType::SEMICOLON, ";", startLine, startCol};
            }

            // Operators
            if (ch == '=') {
                nextChar();
                if (peek() == '=') {
                    nextChar();
                    return Token{TokenType::OP_EQ, "==", startLine, startCol};
                }
                return Token{TokenType::OP_ASSIGN, "=", startLine, startCol};
            }

            if (ch == '>') {
                nextChar();
                if (peek() == '=') {
                    nextChar();
                    return Token{TokenType::OP_GE, ">=", startLine, startCol};
                }
                return Token{TokenType::OP_GT, ">", startLine, startCol};
            }

            if (ch == '<') {
                nextChar();
                if (peek() == '=') {
                    nextChar();
                    return Token{TokenType::OP_LE, "<=", startLine, startCol};
                }
                return Token{TokenType::OP_LT, "<", startLine, startCol};
            }

            if (ch == '!') {
                nextChar();
                if (peek() == '=') {
                    nextChar();
                    return Token{TokenType::OP_NE, "!=", startLine, startCol};
                }
                return Token{TokenType::TOK_ERROR, "Invalid operator: found '!' but it must be followed by '=' to represent the inequality operator '!='.", startLine, startCol};
            }

            // Unexpected / Invalid Character
            std::string invalidChar(1, ch);
            nextChar();
            return Token{TokenType::TOK_ERROR, "Unexpected character '" + invalidChar + "': this symbol is not recognized in the SmartEnv grammar.", startLine, startCol};
        }

        return Token{TokenType::TOK_EOF, "EOF", line, column};
    }
};
