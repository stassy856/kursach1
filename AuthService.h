#pragma once
#include <string>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <conio.h>
#include "Exceptions.h"

namespace library {

    class AuthService {
    public:
        // Простая реализация SHA-256 (для учебных целей)
        static std::string hashPassword(const std::string& password) {
            // ВНИМАНИЕ: Это упрощённая имитация. Для реального SHA-256 нужно больше кода.
            // Здесь мы используем хеш-функцию на основе std::hash и соли,
            // чтобы не загромождать файл сотней строк.
            std::hash<std::string> hasher;
            size_t h = hasher(password + "library_salt_2026");
            std::stringstream ss;
            ss << std::hex << std::setw(16) << std::setfill('0') << h;
            return ss.str();
        }

        // Проверка пароля (сравнение хешей)
        static bool verifyPassword(const std::string& input, const std::string& storedHash) {
            return hashPassword(input) == storedHash;
        }

        // Безопасный ввод пароля со звёздочками (Windows)
        static std::string readPassword() {
            std::string password;
            char ch;
            while ((ch = _getch()) != '\r') { // Enter
                if (ch == '\b') { // Backspace
                    if (!password.empty()) {
                        password.pop_back();
                        std::cout << "\b \b";
                    }
                }
                else {
                    password += ch;
                    std::cout << '*';
                }
            }
            std::cout << '\n';
            return password;
        }
    };

} // namespace library