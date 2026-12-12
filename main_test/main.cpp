#include <iostream>
#include <string>
#include "Translator.h"

void printQueue(const std::string& label, TQueue<Token> q) {
    std::cout << label << ": ";
    while (!q.IsEmpty()) {
        std::cout << q.pop() << " ";
    }
    std::cout << "\n";
}

int main() {
    setlocale(LC_ALL, "Russian");
    setlocale(LC_NUMERIC, "C");

    std::string expression;
    std::cout << "=== Арифметический транслятор ===\n";
    std::cout << "Поддерживаемые операции: +, -, *, /, ^, скобки (), унарные + и -\n";
    std::cout << "Для выхода введите 'q' или 'exit'\n";

    while (true) {
        std::cout << "\nВведите выражение: ";
        if (!std::getline(std::cin, expression)) {
            break;
        }

        if (expression == "q" || expression == "Q" || expression == "exit") {
            std::cout << "Завершение работы.\n";
            break;
        }

        if (expression.empty()) {
            continue;
        }

        try {
            TQueue<Token> tokens = ArithmeticTranslator::tokenize(expression);
            printQueue("Токены", tokens);

            TQueue<Token> rpn = ArithmeticTranslator::toRPN(tokens);
            printQueue("ОПЗ   ", rpn);

            double result = ArithmeticTranslator::evaluate(rpn);
            std::cout << "Результат: " << result << "\n";

        }
        catch (const std::exception& e) {
            std::cerr << "[ОШИБКА] " << e.what() << "\n";
        }
    }

    return 0;
}