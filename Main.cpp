// main.cpp
#include <iostream>
#include <windows.h>
#include <locale.h>
#include <vector>
#include <string>

// Явно подключаем ВСЕ наши классы
#include "Exceptions.h"
#include "Book.h"
#include "Loan.h"
#include "Users.h"
#include "Repository.h"
#include "AuthService.h"
#include "LibraryService.h"
#include "ConsoleUI.h"

using namespace library;

int main() {
    // Настройка кодировки для русского языка
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_ALL, "rus");

    // 1. Инициализация файлов
    auto& bookRepo = Repository<Book>::getInstance("books.txt");
    auto& loanRepo = Repository<Loan>::getInstance("loans.txt");

    // Загружаем данные из файлов при старте
    bookRepo.load();
    loanRepo.load();

    // 2. Создаем сервис (Facade)
    LibraryService service(bookRepo, loanRepo);
    service.loadUsers(); // Загружаем пользователей из users.txt

    // 3. Создаем администратора по умолчанию, если его нет
    bool adminExists = false;
    for (const auto& u : service.getAllUsers()) {
        if (u->getRole() == "admin") { adminExists = true; break; }
    }
    if (!adminExists) {
        // ID=1, Имя=Admin, Фамилия=Admin, Логин=admin, Пароль=1234
        service.registerUser(1, "Admin", "Admin", "admin", "1234", "admin");
    }

    // 4. Главное меню
    std::vector<std::string> mainItems = {
        "Вход как Администратор",
        "Вход как Библиотекарь",
        "Вход как Читатель",
        "Регистрация (Читатель)",
        "Выход"
    };

    int choice;
    do {
        choice = ConsoleUI::menu("БИБЛИОТЕКА", mainItems);

        if (choice >= 0 && choice <= 2) {
            ConsoleUI::clearScreen();
            std::cout << "=== ВХОД В СИСТЕМУ ===\n\n";
            std::string login, password;

            std::cout << "Логин: ";
            std::cin >> login;
            std::cin.ignore(32767, '\n'); // Очищаем буфер после ввода логина

            std::cout << "Пароль: ";
            password = AuthService::readPassword(); // Ввод со звездочками!

            try {
                auto user = service.authenticate(login, password);
                std::string role = user->getRole();

                if (choice == 0 && role == "admin") {
                    ConsoleUI::adminMenu(service);
                }
                else if (choice == 1 && (role == "librarian" || role == "admin")) {
                    ConsoleUI::librarianMenu(service);
                }
                else if (choice == 2 && (role == "reader" || role == "admin" || role == "librarian")) {
                    // Передаем ID текущего пользователя в меню!
                    ConsoleUI::userMenu(service, user->getId());
                }
                else {
                    throw AuthException("У вас нет прав для этого входа!");
                }
            }
            catch (const std::exception& e) {
                ConsoleUI::setColor(12, 0);
                std::cout << "\nОШИБКА: " << e.what() << "\n";
                ConsoleUI::setColor(15, 0);
                system("pause");
            }
        }
        else if (choice == 3) {
            // Регистрация только для читателей
            ConsoleUI::clearScreen();
            std::cout << "=== РЕГИСТРАЦИЯ ЧИТАТЕЛЯ ===\n\n";
            std::string login, password, firstName, lastName;

            int id = static_cast<int>(service.getAllUsers().size()) + 2;

            // ИСПРАВЛЕНИЕ: очищаем буфер, чтобы getline не пропустил ввод имени
            std::cin.ignore(32767, '\n');

            // Используем getline, чтобы можно было вводить имена с пробелами
            std::cout << "Имя: ";
            std::getline(std::cin, firstName);

            std::cout << "Фамилия: ";
            std::getline(std::cin, lastName);

            std::cout << "Логин: ";
            std::cin >> login;
            std::cin.ignore(32767, '\n'); // Очищаем буфер после логина

            std::cout << "Пароль: ";
            password = AuthService::readPassword();

            try {
                service.registerUser(id, firstName, lastName, login, password, "reader");
                std::cout << "\nРегистрация успешна! Теперь вы можете войти.\n";
            }
            catch (const std::exception& e) {
                ConsoleUI::setColor(12, 0);
                std::cout << "\nОШИБКА: " << e.what() << "\n";
                ConsoleUI::setColor(15, 0);
            } 
            system("pause");
        }
    } while (choice != 4);

    // Сохраняем все изменения перед выходом
    bookRepo.save();
    loanRepo.save();
    service.saveUsers();

    std::cout << "До свидания!\n";
    return 0;
}