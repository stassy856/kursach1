// main.cpp
#include <iostream>
#include <windows.h>
#include <locale.h>
#include <vector>
#include <string>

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
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_ALL, "rus");

    auto& bookRepo = Repository<Book>::getInstance("books.txt");
    auto& loanRepo = Repository<Loan>::getInstance("loans.txt");

    bookRepo.load();
    loanRepo.load();

    LibraryService service(bookRepo, loanRepo);
    service.loadUsers(); //загрузка пользователей
    service.loadRequests(); //загрузка запросов

    bool adminExists = false;
    for (const auto& u : service.getAllUsers()) {
        if (u->getRole() == "admin") {
            adminExists = true;
            break;
        }
    }
    if (!adminExists) {
        service.registerUser(1, "Admin", "Admin", "admin", "1234", "admin");
    }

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
            std::cin.ignore(32767, '\n');

            std::cout << "Пароль: ";
            password = AuthService::readPassword();

            try {
                auto user = service.authenticate(login, password); //проверка логина и пароля
                std::string role = user->getRole();

                if (choice == 0 && role == "admin") {
                    ConsoleUI::adminMenu(service);
                }
                else if (choice == 1 && (role == "librarian" || role == "admin")) {
                    ConsoleUI::librarianMenu(service);
                }
                else if (choice == 2 && (role == "reader" || role == "admin" || role == "librarian")) {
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
            ConsoleUI::clearScreen();
            std::cout << "=== РЕГИСТРАЦИЯ ЧИТАТЕЛЯ ===\n\n";
            std::string login, password, firstName, lastName;

            int id = service.getNextUserId();//регистрация читателя


            std::cout << "Имя: ";
            std::getline(std::cin, firstName);

            std::cout << "Фамилия: ";
            std::getline(std::cin, lastName);

            std::cout << "Логин: ";
            std::cin >> login;
            std::cin.ignore(32767, '\n');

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

    bookRepo.save();//сохраняет в репозиторий
    loanRepo.save();
    service.saveUsers();//сохранение в файл
    service.saveRequests();

    std::cout << "До свидания!\n";
    return 0;
}