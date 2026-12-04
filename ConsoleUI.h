// ConsoleUI.h
#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <windows.h> // Для консольных функций (цвета, очистка)
#include <conio.h>   // Для _getch()
#include <iomanip>   // Для setw (ЛР №1)
#include "LibraryService.h"

namespace library {

    class ConsoleUI {
    public:
        // Установка цвета текста/фона
        static void setColor(int text, int bg) {
            SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (bg << 4) | text);
        }

        // Очистка экрана
        static void clearScreen() {
            HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
            CONSOLE_SCREEN_BUFFER_INFO csbi;
            DWORD count, cellCount;
            COORD homeCoords = { 0, 0 };
            if (hConsole == INVALID_HANDLE_VALUE) return;
            if (!GetConsoleScreenBufferInfo(hConsole, &csbi)) return;
            cellCount = csbi.dwSize.X * csbi.dwSize.Y;
            if (!FillConsoleOutputCharacter(hConsole, (TCHAR)' ', cellCount, homeCoords, &count)) return;
            if (!FillConsoleOutputAttribute(hConsole, csbi.wAttributes, cellCount, homeCoords, &count)) return;
            SetConsoleCursorPosition(hConsole, homeCoords);
        }

        // Меню со стрелочками
        static int menu(const std::string& title, const std::vector<std::string>& items) {
            clearScreen();
            int pos = 0, key;
            HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
            CONSOLE_CURSOR_INFO cursorInfo;
            GetConsoleCursorInfo(hConsole, &cursorInfo);
            cursorInfo.bVisible = false; // Скрываем курсор
            SetConsoleCursorInfo(hConsole, &cursorInfo);

            do {
                COORD cursorPosition = { 0, 0 };
                SetConsoleCursorPosition(hConsole, cursorPosition);
                setColor(13, 0);
                std::cout << "==== " << title << " ====\n\n";

                // Вывод пунктов
                for (int i = 0; i < static_cast<int>(items.size()); i++) {
                    if (i == pos) {
                        setColor(0, 14); // Выделяем желтым
                        std::cout << " >> " << items[i] << std::endl;
                        setColor(15, 0);
                    }
                    else {
                        setColor(15, 0);
                        std::cout << "    " << items[i] << std::endl;
                    }
                }

                key = _getch(); // Ждем нажатия клавиши
                if (key == 224) { // Если это стрелочка
                    key = _getch();
                    if (key == 72) pos--; // Вверх
                    if (key == 80) pos++; // Вниз
                    if (pos < 0) pos = static_cast<int>(items.size()) - 1;
                    if (pos >= static_cast<int>(items.size())) pos = 0;
                }
            } while (key != 13); // 13 = Enter

            cursorInfo.bVisible = true; // Возвращаем курсор
            SetConsoleCursorInfo(hConsole, &cursorInfo);
            return pos; // Возвращаем индекс выбранного пункта
        }

        // Красивый вывод таблицы книг
        static void printBookTable(const std::vector<std::shared_ptr<Book>>& books) {
            std::cout << std::left << std::setw(5) << "ID" << std::setw(30) << "Название"
                << std::setw(20) << "Автор" << std::setw(15) << "Жанр" << std::setw(10) << "Статус" << "\n";
            std::cout << std::string(80, '-') << "\n";

            for (size_t i = 0; i < books.size(); ++i) {
                auto b = books[i];
                std::cout << std::left << std::setw(5) << b->getId()
                    << std::setw(30) << b->getTitle().substr(0, 28) // Обрезаем длинные названия
                    << std::setw(20) << b->getAuthor().substr(0, 18)
                    << std::setw(15) << b->getGenre().substr(0, 13)
                    << std::setw(10) << (b->isAvailable() ? "Свободна" : "Выдана") << "\n";
            }
        }

        // =========================================================================
        // МЕНЮ ЧИТАТЕЛЯ
        // =========================================================================
        static void userMenu(LibraryService& service, int userId) {
            std::vector<std::string> items = {
                "Показать все книги",
                "Поиск книг",
                "Мои выдачи (на руках)",
                "История моих выдач", // НОВЫЙ ПУНКТ
                "Выход"
            };
            int choice;
            do {
                choice = menu("МЕНЮ ЧИТАТЕЛЯ", items);
                switch (choice) {
                case 0: { // Показать все книги
                    clearScreen();
                    std::cout << "=== ВСЕ КНИГИ ===\n\n";
                    printBookTable(Repository<Book>::getInstance().getAll());
                    system("pause");
                    break;
                }
                case 1: { // Поиск
                    clearScreen();
                    std::cout << "Введите название: ";
                    std::string title;
                    std::getline(std::cin, title);
                    printBookTable(service.findBooksByTitle(title));
                    system("pause");
                    break;
                }
                case 2: { // Активные выдачи
                    clearScreen();
                    std::cout << "=== МОИ ВЫДАЧИ ===\n\n";
                    auto myLoans = service.getUserLoans(userId);
                    if (myLoans.empty()) std::cout << "У вас нет активных выдач.\n";
                    else {
                        for (size_t i = 0; i < myLoans.size(); ++i) {
                            auto l = myLoans[i];
                            auto book = Repository<Book>::getInstance().findById(l->getBookId());
                            std::cout << "Книга: " << (book != nullptr ? book->getTitle() : "Неизвестно")
                                << " | Выдана: " << l->getIssueDate() << " | Вернуть до: " << l->getDueDate();
                            if (l->isOverdue()) std::cout << " [ПРОСРОЧЕНА!]";
                            std::cout << "\n";
                        }
                    }
                    system("pause");
                    break;
                }
                case 3: { // НОВЫЙ ПУНКТ: История
                    clearScreen();
                    std::cout << "=== ИСТОРИЯ ВАШИХ ВЫДАЧ ===\n\n";
                    auto history = service.getUserHistory(userId);
                    if (history.empty()) std::cout << "Вы еще не брали книги.\n";
                    else {
                        for (size_t i = 0; i < history.size(); ++i) {
                            auto l = history[i];
                            auto book = Repository<Book>::getInstance().findById(l->getBookId());
                            std::cout << "Книга: " << (book != nullptr ? book->getTitle() : "Неизвестно")
                                << " | Выдана: " << l->getIssueDate();
                            // Проверяем, вернул ли он ее
                            if (l->isReturned()) std::cout << " | Возвращена: " << l->getReturnDate() << "\n";
                            else std::cout << " | [ЕЩЕ НА РУКАХ]\n";
                        }
                    }
                    system("pause");
                    break;
                }
                }
            } while (choice != 4); // Цикл до выбора "Выход" (индекс 4)
        }

        // =========================================================================
        // МЕНЮ БИБЛИОТЕКАРЯ
        // =========================================================================
        static void librarianMenu(LibraryService& service) {
            std::vector<std::string> items = {
                "Показать все книги", "Добавить книгу", "Редактировать книгу", "Удалить книгу",
                "Сортировка книг", "Выдать книгу", "Принять книгу (возврат)", "Список должников",
                "Экспорт книг в CSV",      // НОВЫЙ ПУНКТ
                "Экспорт должников в CSV", // НОВЫЙ ПУНКТ
                "Выход"
            };
            int choice;
            do {
                choice = menu("МЕНЮ БИБЛИОТЕКАРЯ", items);
                try { // Блок try-catch для перехвата наших исключений
                    switch (choice) {
                    case 0: {
                        clearScreen(); std::cout << "=== ВСЕ КНИГИ ===\n\n";
                        printBookTable(Repository<Book>::getInstance().getAll());
                        system("pause"); break;
                    }
                    case 1: { // Добавить
                        clearScreen();
                        int id; std::string title, author, genre; double dep, cost;
                        std::cout << "ID: "; std::cin >> id;
                        std::cin.ignore(32767, '\n'); // Очистка буфера!
                        std::cout << "Название: "; std::getline(std::cin, title);
                        std::cout << "Автор: "; std::getline(std::cin, author);
                        std::cout << "Жанр: "; std::getline(std::cin, genre);
                        std::cout << "Залог: "; std::cin >> dep;
                        std::cout << "Прокат: "; std::cin >> cost;
                        service.addBook(Book(id, title, author, genre, dep, cost));
                        std::cout << "Книга добавлена!\n"; system("pause"); break;
                    }
                    case 2: { // Редактировать
                        clearScreen(); int id;
                        std::cout << "ID книги: "; std::cin >> id; std::cin.ignore(32767, '\n');
                        auto book = Repository<Book>::getInstance().findById(id);
                        if (book == nullptr) throw NotFoundException("Книга не найдена!");
                        std::string title, author;
                        std::cout << "Текущее название (" << book->getTitle() << "). Новое: "; std::getline(std::cin, title);
                        std::cout << "Текущий автор (" << book->getAuthor() << "). Новый: "; std::getline(std::cin, author);
                        service.editBook(id, Book(id, title, author, "", 0, 0));
                        std::cout << "Книга обновлена!\n"; system("pause"); break;
                    }
                    case 3: { // Удалить
                        clearScreen(); int id;
                        std::cout << "ID книги: "; std::cin >> id;
                        service.removeBook(id); std::cout << "Книга удалена!\n"; system("pause"); break;
                    }
                    case 4: { // Сортировка
                        clearScreen(); std::cout << "1. По названию\n2. По ID\n3. По автору\nВыбор: ";
                        int crit; std::cin >> crit;
                        printBookTable(service.getSortedBooks(crit));
                        system("pause"); break;
                    }
                    case 5: { // Выдать
                        clearScreen(); int bookId, readerId; std::string issueDate, dueDate;
                        std::cout << "ID книги: "; std::cin >> bookId;
                        std::cout << "ID читателя: "; std::cin >> readerId;
                        std::cout << "Дата выдачи: "; std::cin >> issueDate;
                        std::cout << "Дата возврата: "; std::cin >> dueDate;
                        service.issueBook(bookId, readerId, issueDate, dueDate);
                        std::cout << "Книга выдана!\n"; system("pause"); break;
                    }
                    case 6: { // Возврат
                        clearScreen(); int loanId; std::string returnDate;
                        std::cout << "ID выдачи: "; std::cin >> loanId;
                        std::cout << "Дата возврата: "; std::cin >> returnDate;
                        service.returnBook(loanId, returnDate);
                        std::cout << "Книга возвращена!\n"; system("pause"); break;
                    }
                    case 7: { // Должники
                        clearScreen(); auto overdue = service.getOverdueLoans();
                        std::cout << "=== ДОЛЖНИКИ ===\n\n";
                        if (overdue.empty()) std::cout << "Должников нет.\n";
                        else for (size_t i = 0; i < overdue.size(); ++i) {
                            auto l = overdue[i];
                            std::cout << "Выдача ID: " << l->getId() << " | Книга ID: " << l->getBookId()
                                << " | Читатель ID: " << l->getReaderId() << " | Срок: " << l->getDueDate() << "\n";
                        }
                        system("pause"); break;
                    }
                    case 8: { // НОВЫЙ ПУНКТ: Экспорт книг
                        clearScreen();
                        service.exportBooksToCSV("books_export.csv"); // Вызываем метод сервиса
                        std::cout << "Каталог книг успешно экспортирован в файл 'books_export.csv'!\n";
                        system("pause"); break;
                    }
                    case 9: { // НОВЫЙ ПУНКТ: Экспорт должников
                        clearScreen();
                        service.exportOverdueToCSV("overdue_export.csv");
                        std::cout << "Список должников успешно экспортирован в файл 'overdue_export.csv'!\n";
                        system("pause"); break;
                    }
                    }
                }
                catch (const std::exception& e) {
                    // Если произошла ошибка - красим текст в красный и выводим её
                    setColor(12, 0);
                    std::cout << "\nОШИБКА: " << e.what() << "\n";
                    setColor(15, 0);
                    system("pause");
                }
            } while (choice != 10); // Цикл до выбора "Выход" (индекс 10)
        }

        // =========================================================================
        // МЕНЮ АДМИНИСТРАТОРА
        // =========================================================================
        static void adminMenu(LibraryService& service) {
            std::vector<std::string> items = {
                "Управление книгами (как библиотекарь)", "Добавить библиотекаря",
                "Показать всех пользователей", "Удалить пользователя", "Статистика", "Выход"
            };
            int choice;
            do {
                choice = menu("МЕНЮ АДМИНИСТРАТОРА", items);
                try {
                    switch (choice) {
                    case 0: // Передаем управление в меню библиотекаря
                        librarianMenu(service);
                        break;
                    case 1: { // Добавить библиотекаря
                        clearScreen();
                        std::string login, password, firstName, lastName;
                        int id = static_cast<int>(service.getAllUsers().size()) + 2;

                        // Ввод имени и фамилии (с пробелами)
                        std::cout << "Имя: "; std::getline(std::cin, firstName);
                        std::cout << "Фамилия: "; std::getline(std::cin, lastName);

                        std::cout << "Логин: "; std::cin >> login;
                        std::cin.ignore(32767, '\n'); // Очистка буфера после логина

                        // Ввод пароля (звездочками)
                        std::cout << "Пароль: "; password = AuthService::readPassword();

                        service.registerUser(id, firstName, lastName, login, password, "librarian");
                        std::cout << "Библиотекарь добавлен!\n"; system("pause"); break;
                    }
                    case 2: { // Показать всех пользователей
                        clearScreen(); std::cout << "=== ВСЕ ПОЛЬЗОВАТЕЛИ ===\n\n";
                        auto& allUsers = service.getAllUsers();
                        for (size_t i = 0; i < allUsers.size(); ++i) {
                            allUsers[i]->displayInfo(); // Вызов полиморфного метода
                        }
                        system("pause"); break;
                    }
                    case 3: { // Удалить пользователя
                        clearScreen(); std::cout << "=== УДАЛЕНИЕ ===\n\n";
                        std::cout << "ID пользователя: "; int id; std::cin >> id;
                        service.deleteUser(id);
                        std::cout << "Пользователь удален!\n"; system("pause"); break;
                    }
                    case 4: { // Статистика
                        clearScreen();
                        std::cout << "Популярный жанр: " << service.getMostPopularGenre() << "\n";
                        system("pause"); break;
                    }
                    }
                }
                catch (const std::exception& e) {
                    setColor(12, 0); std::cout << "\nОШИБКА: " << e.what() << "\n";
                    setColor(15, 0); system("pause");
                }
            } while (choice != 5); // Цикл до выбора "Выход" (индекс 5)
        }
    };

} // namespace library