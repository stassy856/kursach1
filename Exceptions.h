//Exceptions.h
#pragma once
#include <stdexcept>
#include <string>

namespace library {

    // Базовое исключение библиотечной системы
    class LibraryException : public std::runtime_error {
    public:
        explicit LibraryException(const std::string& msg)
            : std::runtime_error("[Библиотека] " + msg) {}
    };

    // Ошибка работы с файлами (открытие, чтение, запись)
    class FileException : public LibraryException {
        std::string filename_;
    public:
        FileException(const std::string& filename, const std::string& msg)
            : LibraryException("Файл '" + filename + "': " + msg), filename_(filename) {
        }

        const std::string& getFilename() const { return filename_; }
    };

    // Ошибка валидации введённых данных
    class ValidationException : public LibraryException {
    public:
        explicit ValidationException(const std::string& msg)
            : LibraryException("Ошибка валидации: " + msg) {
        }
    };

    // Объект не найден
    class NotFoundException : public LibraryException {
    public:
        explicit NotFoundException(const std::string& what)
            : LibraryException("Не найдено: " + what) {
        }
    };

    // Ошибка аутентификации / авторизации
    class AuthException : public LibraryException {
    public:
        explicit AuthException(const std::string& msg)
            : LibraryException("Ошибка доступа: " + msg) {
        }
    };

    // Логическая ошибка бизнес-операции
    class OperationException : public LibraryException {
    public:
        explicit OperationException(const std::string& msg)
            : LibraryException("Ошибка операции: " + msg) {
        }
    };

} // namespace library