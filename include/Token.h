#pragma once
#include <string>
#include <sstream>
#include <ostream>

enum class TokenType {
    NUMBER,
    PLUS,
    MINUS,
    UNARY_PLUS,
    UNARY_MINUS,
    MUL,
    DIV,
    POW,
    LPAREN,
    RPAREN
};

struct Token {
    TokenType type;
    double value;
    size_t pos;

    Token() : type(TokenType::NUMBER), value(0.0), pos(0) {}
    Token(TokenType t, double val, size_t p) : type(t), value(val), pos(p) {}

    bool operator==(const Token& other) const {
        return type == other.type && value == other.value && pos == other.pos;
    }

    bool operator!=(const Token& other) const {
        return !(*this == other);
    }

    std::string toString() const {
        switch (type) {
        case TokenType::NUMBER: {
            std::ostringstream oss;
            oss << value;
            return oss.str();
        }
        case TokenType::PLUS:        return "+";
        case TokenType::MINUS:       return "-";
        case TokenType::UNARY_PLUS:  return "u+";
        case TokenType::UNARY_MINUS: return "u-";
        case TokenType::MUL:         return "*";
        case TokenType::DIV:         return "/";
        case TokenType::POW:         return "^";
        case TokenType::LPAREN:      return "(";
        case TokenType::RPAREN:      return ")";
        }
        return "?";
    }
};

inline std::ostream& operator<<(std::ostream& os, const Token& t) {
    os << t.toString();
    return os;
}
