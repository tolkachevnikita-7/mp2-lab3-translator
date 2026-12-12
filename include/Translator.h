#pragma once
#include <string>
#include <cctype>
#include <cmath>
#include <stdexcept>
#include "Token.h"
#include "Queue.h"
#include "Stack.h"

class ArithmeticTranslator {
private:
    enum class LexerState {
        START,
        INT,
        DOT,
        FRAC
    };

    static int getPriority(TokenType type) {
        switch (type) {
        case TokenType::PLUS:
        case TokenType::MINUS:
            return 1;
        case TokenType::MUL:
        case TokenType::DIV:
            return 2;
        case TokenType::POW:
            return 4;
        case TokenType::UNARY_PLUS:
        case TokenType::UNARY_MINUS:
            return 3;
        default:
            return 0;
        }
    }

    static bool isRightAssociative(TokenType type) {
        return type == TokenType::POW ||
            type == TokenType::UNARY_PLUS ||
            type == TokenType::UNARY_MINUS;
    }

public:
    //Лексический анализ 
    static TQueue<Token> tokenize(const std::string& expr) 
    {
        TQueue<Token> tokens(expr.size() > 0 ? expr.size() : 10);
        LexerState state = LexerState::START;
        std::string numBuffer;
        size_t numStartPos = 0;

        for (size_t i = 0; i <= expr.size(); ++i) {
            char ch = (i < expr.size()) ? expr[i] : ' ';

            if (state == LexerState::START) {
                if (std::isspace(static_cast<unsigned char>(ch))) continue;
                if (std::isdigit(static_cast<unsigned char>(ch))) 
                {
                    state = LexerState::INT;
                    numBuffer += ch;
                    numStartPos = i;
                }
                else if (ch == '+') tokens.push(Token(TokenType::PLUS, 0.0, i));
                else if (ch == '-') tokens.push(Token(TokenType::MINUS, 0.0, i));
                else if (ch == '*') tokens.push(Token(TokenType::MUL, 0.0, i));
                else if (ch == '/') tokens.push(Token(TokenType::DIV, 0.0, i));
                else if (ch == '^') tokens.push(Token(TokenType::POW, 0.0, i));
                else if (ch == '(') tokens.push(Token(TokenType::LPAREN, 0.0, i));
                else if (ch == ')') tokens.push(Token(TokenType::RPAREN, 0.0, i));

                else if (ch == '.') 
                    throw std::runtime_error("Лексическая ошибка на позиции " + std::to_string(i) + ": число не может начинаться с точки");
                else
                    throw std::runtime_error("Лексическая ошибка на позиции " + std::to_string(i) + ": недопустимый символ '" + std::string(1, ch) + "'");
            }
            else if (state == LexerState::INT) {
                if (std::isdigit(static_cast<unsigned char>(ch))) {
                    numBuffer += ch;
                }
                else if (ch == '.') {
                    state = LexerState::DOT;
                    numBuffer += ch;
                }
                else {
                    tokens.push(Token(TokenType::NUMBER, std::stod(numBuffer), numStartPos));
                    numBuffer.clear();
                    state = LexerState::START;
                    --i;
                }
            }
            else if (state == LexerState::DOT) {
                if (std::isdigit(static_cast<unsigned char>(ch))) {
                    state = LexerState::FRAC;
                    numBuffer += ch;
                }
                else {
                    throw std::runtime_error("Лексическая ошибка на позиции " + std::to_string(i) + ": ожидалась цифра после точки");
                }
            }
            else if (state == LexerState::FRAC) {
                if (std::isdigit(static_cast<unsigned char>(ch))) {
                    numBuffer += ch;
                }
                else if (ch == '.') {
                    throw std::runtime_error("Лексическая ошибка на позиции " + std::to_string(i) + ": лишняя точка в числе");
                }
                else {
                    tokens.push(Token(TokenType::NUMBER, std::stod(numBuffer), numStartPos));
                    numBuffer.clear();
                    state = LexerState::START;
                    --i;
                }
            }
        }

        if (tokens.IsEmpty()) {
            throw std::runtime_error("Синтаксическая ошибка: выражение пустое");
        }

        return tokens;
    }

    static TQueue<Token> toRPN(TQueue<Token> tokens) 
    {
        size_t maxLen = tokens.GetSize() + 10;
        TQueue<Token> output(maxLen);
        TStack<Token> opStack(static_cast<int>(maxLen));

        bool expectOperand = true;

        while (!tokens.IsEmpty()) {
            Token tok = tokens.pop();

            if (expectOperand) {
                if (tok.type == TokenType::NUMBER) {
                    output.push(tok);
                    expectOperand = false;
                }
                else if (tok.type == TokenType::LPAREN) {
                    opStack.push(tok);
                }
                else if (tok.type == TokenType::MINUS) {
                    tok.type = TokenType::UNARY_MINUS;
                    opStack.push(tok);
                }
                else if (tok.type == TokenType::PLUS) {
                    tok.type = TokenType::UNARY_PLUS;
                    opStack.push(tok);
                }
                else {
                    throw std::runtime_error("Синтаксическая ошибка на позиции " + std::to_string(tok.pos) + ": ожидалось число, '(' или унарный знак, получено '" + tok.toString() + "'");
                }
            }
            else {
                if (tok.type == TokenType::RPAREN) {
                    bool foundLParen = false;

                    while (!opStack.IsEmpty()) 
                    {
                        Token topOp = opStack.pop();
                        if (topOp.type == TokenType::LPAREN) {
                            foundLParen = true;
                            break;
                        }
                        output.push(topOp);
                    }
                    if (!foundLParen) {
                        throw std::runtime_error("Синтаксическая ошибка на позиции " + std::to_string(tok.pos) + ": лишняя закрывающая скобка ')'");
                    }
                }
                else if (tok.type == TokenType::PLUS || tok.type == TokenType::MINUS ||
                    tok.type == TokenType::MUL || tok.type == TokenType::DIV ||
                    tok.type == TokenType::POW) {
                    while (!opStack.IsEmpty() && opStack.top().type != TokenType::LPAREN) 
                    {
                        TokenType topType = opStack.top().type;
                        int pTop = getPriority(topType);
                        int pCur = getPriority(tok.type);

                        if ((!isRightAssociative(tok.type) && pCur <= pTop) ||
                            (isRightAssociative(tok.type) && pCur < pTop)) {
                            output.push(opStack.pop());
                        }
                        else {
                            break;
                        }
                    }
                    opStack.push(tok);
                    expectOperand = true;
                }
                else {
                    throw std::runtime_error("Синтаксическая ошибка на позиции " + std::to_string(tok.pos) + ": ожидался оператор или ')', получено '" + tok.toString() + "'");
                }
            }
        }

        if (expectOperand) {
            throw std::runtime_error("Синтаксическая ошибка: выражение обрывается на операторе");
        }

        while (!opStack.IsEmpty()) {
            Token topOp = opStack.pop();
            if (topOp.type == TokenType::LPAREN) {
                throw std::runtime_error("Синтаксическая ошибка на позиции " + std::to_string(topOp.pos) + ": незакрытая скобка '('");
            }
            output.push(topOp);
        }

        return output;
    }

    //Вычисление:)
    static double evaluate(TQueue<Token> rpn) {
        size_t maxLen = rpn.GetSize() + 10;
        TStack<double> valStack(static_cast<int>(maxLen));

        while (!rpn.IsEmpty()) {
            Token tok = rpn.pop();

            if (tok.type == TokenType::NUMBER) {
                valStack.push(tok.value);
            }
            else if (tok.type == TokenType::UNARY_MINUS) {
                if (valStack.IsEmpty()) {
                    throw std::runtime_error("Ошибка вычисления: недостаточно операндов для унарного минуса");
                }
                valStack.push(-valStack.pop());
            }
            else if (tok.type == TokenType::UNARY_PLUS) {
                if (valStack.IsEmpty()) {
                    throw std::runtime_error("Ошибка вычисления: недостаточно операндов для унарного плюса");
                }
            }
            else {
                if (valStack.GetSize() < 2) {
                    throw std::runtime_error("Ошибка вычисления: недостаточно операндов для операции '" + tok.toString() + "'");
                }
                double right = valStack.pop();
                double left = valStack.pop();

                switch (tok.type) {
                case TokenType::PLUS:
                    valStack.push(left + right);
                    break;
                case TokenType::MINUS:
                    valStack.push(left - right);
                    break;
                case TokenType::MUL:
                    valStack.push(left * right);
                    break;
                case TokenType::DIV:
                    if (right == 0.0) {
                        throw std::runtime_error("Математическая ошибка на позиции " + std::to_string(tok.pos) + ": деление на ноль");
                    }
                    valStack.push(left / right);
                    break;
                case TokenType::POW: {
                    double res = std::pow(left, right);
                    if (std::isnan(res)) {
                        throw std::runtime_error("Математическая ошибка на позиции " + std::to_string(tok.pos) + ": недопустимое возведение в степень");
                    }
                    valStack.push(res);
                    break;
                }
                default:
                    break;
                }
            }
        }
        if (valStack.GetSize() != 1) {
            throw std::runtime_error("Ошибка вычисления: некорректное состояние стека в конце");
        }
        return valStack.pop();
    }
};
