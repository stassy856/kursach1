#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <limits>
#include <windows.h>
#include <conio.h>
#include <iomanip>
#include <ctime>
#include <sstream>
#include "LibraryService.h"

namespace library {

    class ConsoleUI {
    private:
        static int readInt(const std::string& prompt) {
            int value;
            std::cout << prompt;
            if (!(std::cin >> value)) {
                std::cin.clear();
                std::cin.ignore(32767, '\n');
                throw ValidationException("Ожидалось целое число!");
            }
            std::cin.ignore(32767, '\n');
            return value;
        }

        static int askLoanTermDays() {
            std::cout << "\nВыберите срок выдачи:\n"
                << "1. На неделю (7 дней)\n"
                << "2. На две недели (14 дней)\n"
                << "3. На месяц (30 дней)\n"
                << "4. Указать другое количество дней\n";
            int termChoice = readInt("Выбор: ");
            switch (termChoice) {
            case 1: return 7;
            case 2: return 14;
            case 3: return 30;
            case 4: return readInt("Введите количество дней: ");
            default:
                throw ValidationException("Неверный выбор срока выдачи!");
            }
        }

        static std::string getTodayDateStr() {
            std::time_t now = std::time(nullptr);
            std::tm localTm = {};
#if defined(_WIN32)
            localtime_s(&localTm, &now);
#else
            localtime_r(&now, &localTm);
#endif
            std::ostringstream oss;
            oss << std::setfill('0') << std::setw(2) << localTm.tm_mday << "."
                << std::setfill('0') << std::setw(2) << (localTm.tm_mon + 1) << "."
                << (localTm.tm_year + 1900);
            return oss.str();
        }

    public:
        static void setColor(int text, int bg) {
            SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (bg << 4) | text);
        }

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

        static int menu(const std::string& title, const std::vector<std::string>& items) {
            clearScreen();
            int pos = 0, key;
            HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
            CONSOLE_CURSOR_INFO cursorInfo;
            GetConsoleCursorInfo(hConsole, &cursorInfo);
            cursorInfo.bVisible = false;
            SetConsoleCursorInfo(hConsole, &cursorInfo);

            do {
                COORD cursorPosition = { 0, 0 };
                SetConsoleCursorPosition(hConsole, cursorPosition);
                setColor(13, 0);
                std::cout << "==== " << title << " ====\n\n";

                for (int i = 0; i < static_cast<int>(items.size()); i++) {
                    if (i == pos) {
                        setColor(0, 14);
                        std::cout << " >> " << items[i] << std::endl;
                        setColor(15, 0);
                    }
                    else {
                        setColor(15, 0);
                        std::cout << "    " << items[i] << std::endl;
                    }
                }

                key = _getch();
                if (key == 224) {
                    key = _getch();
                    if (key == 72) pos--;
                    if (key == 80) pos++;
                    if (pos < 0) pos = static_cast<int>(items.size()) - 1;
                    if (pos >= static_cast<int>(items.size())) pos = 0;
                }
            } while (key != 13);

            cursorInfo.bVisible = true;
            SetConsoleCursorInfo(hConsole, &cursorInfo);
            return pos;
        }

        static void printBookTable(const std::vector<std::shared_ptr<Book>>& books) {
            std::cout << std::left << std::setw(5) << "ID" << std::setw(30) << "Название"
                << std::setw(20) << "Автор" << std::setw(15) << "Жанр" << std::setw(10) << "Статус" << "\n";
            std::cout << std::string(80, '-') << "\n";

            for (size_t i = 0; i < books.size(); ++i) {
                auto b = books[i];
                std::cout << std::left << std::setw(5) << b->getId()
                    << std::setw(30) << b->getTitle().substr(0, 28)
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
                "Запросить книгу",
                "Мои запросы на книги",
                "Мои выдачи (на руках)",
                "История моих выдач",
                "Выход"
            };
            int choice;
            do {
                choice = menu("МЕНЮ ЧИТАТЕЛЯ", items);
                try {
                    switch (choice) {
                    case 0: {
                        clearScreen();
                        std::cout << "=== ВСЕ КНИГИ ===\n\n";
                        printBookTable(Repository<Book>::getInstance().getAll());
                        system("pause");
                        break;
                    }
                    case 1: {
                        clearScreen();
                        std::cout << "Введите название: ";
                        std::string title;
                        std::getline(std::cin, title);
                        printBookTable(service.findBooksByTitle(title));
                        system("pause");
                        break;
                    }
                    case 2: {
                        clearScreen();
                        std::cout << "=== ЗАПРОС НА КНИГУ ===\n\n";
                        printBookTable(Repository<Book>::getInstance().getAll());
                        std::cout << "\n";
                        int bookId = readInt("Введите ID книги: ");
                        int loanDays = askLoanTermDays();
                        std::string dueDate = LibraryService::addDaysToDate(getTodayDateStr(), loanDays);
                        service.createBookRequest(bookId, userId, dueDate);
                        std::cout << "\nЗапрос отправлен библиотекарю! Срок: " << loanDays
                            << " дн. (плановый возврат до " << dueDate << ")\n";
                        system("pause");
                        break;
                    }
                    case 3: {
                        clearScreen();
                        std::cout << "=== МОИ ЗАПРОСЫ ===\n\n";
                        auto reqs = service.getUserRequests(userId);
                        if (reqs.empty()) std::cout << "У вас пока нет запросов.\n";
                        else {
                            for (size_t i = 0; i < reqs.size(); ++i) {
                                auto book = Repository<Book>::getInstance().findById(reqs[i].bookId);
                                std::cout << "Запрос #" << reqs[i].id
                                    << " | Книга: " << (book != nullptr ? book->getTitle() : "Неизвестно")
                                    << " | Дата запроса: " << reqs[i].requestDate
                                    << " | Вернуть до: " << reqs[i].dueDate
                                    << " | Статус: " << reqs[i].status << "\n";
                            }
                        }
                        system("pause");
                        break;
                    }
                    case 4: {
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
                    case 5: {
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
                                if (l->isReturned()) std::cout << " | Возвращена: " << l->getReturnDate() << "\n";
                                else std::cout << " | [ЕЩЕ НА РУКАХ]\n";
                            }
                        }
                        system("pause");
                        break;
                    }
                    }
                }
                catch (const std::exception& e) {
                    setColor(12, 0);
                    std::cout << "\nОШИБКА: " << e.what() << "\n";
                    setColor(15, 0);
                    system("pause");
                }
            } while (choice != 6);
        }

        // =========================================================================
        // МЕНЮ БИБЛИОТЕКАРЯ
        // =========================================================================
        static void librarianMenu(LibraryService& service) {
            std::vector<std::string> items = {
                "Показать все книги",
                "Добавить книгу",
                "Редактировать книгу",
                "Удалить книгу",
                "Сортировка книг",
                "Выдать книгу",
                "Оформить возврат книги",
                "Активные выдачи (все)",
                "Список должников",
                "Запросы на книги",
                "Экспорт книг в CSV",
                "Экспорт должников в CSV",
                "Фильтрация книг по автору и жанру",
                "Выход"
            };
            int choice;
            do {
                choice = menu("МЕНЮ БИБЛИОТЕКАРЯ", items);
                try {
                    switch (choice) {
                    case 0: {
                        clearScreen();
                        std::cout << "=== ВСЕ КНИГИ ===\n\n";
                        printBookTable(Repository<Book>::getInstance().getAll());
                        system("pause");
                        break;
                    }
                    case 1: {
                        clearScreen();
                        std::string title, author, genre;
                        int id = readInt("ID: ");
                        std::cout << "Название: "; std::getline(std::cin, title);
                        std::cout << "Автор: "; std::getline(std::cin, author);
                        std::cout << "Жанр: "; std::getline(std::cin, genre);
                        service.addBook(Book(id, title, author, genre, 0.0, 0.0));
                        std::cout << "Книга добавлена!\n";
                        system("pause");
                        break;
                    }

                    case 2: {
                        clearScreen();
                        std::cout << "=== РЕДАКТИРОВАНИЕ КНИГИ ===\n\n";

                        printBookTable(Repository<Book>::getInstance().getAll());
                        std::cout << "\n";

                        int id = readInt("Введите ID книги: ");

                        auto book = Repository<Book>::getInstance().findById(id);

                        if (book == nullptr) {
                            throw NotFoundException("Книга не найдена!");
                        }

                        std::cout << "\nТекущие данные книги:\n"
                            << "1. Название: " << book->getTitle() << "\n"
                            << "2. Автор: " << book->getAuthor() << "\n"
                            << "3. Жанр: " << book->getGenre() << "\n\n";

                        std::cout << "Статус книги изменяется автоматически при выдаче и возврате.\n\n";

                        int field = readInt("Выберите номер поля для изменения: ");

                        std::string strVal;

                        switch (field) {
                        case 1:
                            std::cout << "Новое название: ";
                            std::getline(std::cin, strVal);
                            break;

                        case 2:
                            std::cout << "Новый автор: ";
                            std::getline(std::cin, strVal);
                            break;

                        case 3:
                            std::cout << "Новый жанр: ";
                            std::getline(std::cin, strVal);
                            break;

                        default:
                            throw ValidationException("Неверный номер поля!");
                        }

                        service.editBookField(id, field, strVal);

                        std::cout << "\nПоле книги успешно обновлено!\n";

                        system("pause");
                        break;
                    }


                    case 3: {
                        clearScreen();
                        std::cout << "=== УДАЛЕНИЕ КНИГИ ===\n\n";

                        const auto& allBooks = Repository<Book>::getInstance().getAll();

                        if (allBooks.empty()) {
                            std::cout << "В библиотеке пока нет книг.\n";
                            system("pause");
                            break;
                        }

                        std::cout << "СПИСОК КНИГ:\n\n";
                        printBookTable(allBooks);

                        std::cout << "\n";
                        int id = readInt("Введите ID книги для удаления: ");

                        service.removeBook(id);

                        std::cout << "\nКнига успешно удалена!\n";
                        system("pause");
                        break;
                    }

                    case 4: {
                        clearScreen();
                        std::cout << "1. По названию\n2. По ID\n3. По автору\n";
                        int crit = readInt("Выбор: ");
                        printBookTable(service.getSortedBooks(crit));
                        system("pause");
                        break;
                    }
                    case 5: {
                        clearScreen();
                        std::cout << "=== ВЫДАЧА КНИГИ ===\n\n";

                        const auto& allBooks = Repository<Book>::getInstance().getAll();

                        std::vector<std::shared_ptr<Book>> availableBooks;

                        for (size_t i = 0; i < allBooks.size(); ++i) {
                            if (allBooks[i]->isAvailable()) {
                                availableBooks.push_back(allBooks[i]);
                            }
                        }

                        if (availableBooks.empty()) {
                            std::cout << "Сейчас нет свободных книг для выдачи.\n";
                            system("pause");
                            break;
                        }

                        std::cout << "СПИСОК СВОБОДНЫХ КНИГ:\n\n";
                        printBookTable(availableBooks);

                        std::cout << "\n";
                        int bookId = readInt("ID книги: ");
                        const auto& allUsers = service.getAllUsers();

                        std::string searchQuery;
                        std::cout << "Введите фамилию, имя или логин читателя: ";
                        std::getline(std::cin, searchQuery);

                        if (searchQuery.empty()) {
                            throw ValidationException("Строка поиска не может быть пустой!");
                        }

                        std::vector<std::shared_ptr<User>> matchingReaders;

                        for (size_t i = 0; i < allUsers.size(); ++i) {
                            if (allUsers[i]->getRole() != "reader") {
                                continue;
                            }
                            if (allUsers[i]->getLastName().find(searchQuery) != std::string::npos ||
                                allUsers[i]->getFirstName().find(searchQuery) != std::string::npos ||
                                allUsers[i]->getLogin().find(searchQuery) != std::string::npos) {

                                matchingReaders.push_back(allUsers[i]);
                            }
                        }

                        if (matchingReaders.empty()) {
                            throw NotFoundException("Читатели по заданному запросу не найдены!");
                        }

                        std::cout << "\nНАЙДЕННЫЕ ЧИТАТЕЛИ:\n\n";

                        for (size_t i = 0; i < matchingReaders.size(); ++i) {
                            std::cout << i + 1 << ". "
                                << matchingReaders[i]->getLastName() << " "
                                << matchingReaders[i]->getFirstName()
                                << " (" << matchingReaders[i]->getLogin()
                                << ", ID: " << matchingReaders[i]->getId()
                                << ")\n";
                        }

                        int readerChoice = readInt("\nВыберите номер читателя: ");

                        if (readerChoice < 1 ||
                            readerChoice > static_cast<int>(matchingReaders.size())) {
                            throw ValidationException("Неверный номер читателя!");
                        }

                        int readerId = matchingReaders[readerChoice - 1]->getId();

                        std::string issueDate;
                        std::cout << "Дата выдачи (ДД.ММ.ГГГГ): ";
                        std::cin >> issueDate;
                        std::cin.ignore(32767, '\n');

                        int loanDays = askLoanTermDays();

                        service.issueBookByTerm(bookId, readerId, issueDate, loanDays);

                        std::cout << "\nКнига выдана! Дата возврата: "
                            << LibraryService::addDaysToDate(issueDate, loanDays) << "\n";
                        system("pause");
                        break;
                    }

                    case 6: {
                        clearScreen();
                        std::cout << "=== ОФОРМИТЬ ВОЗВРАТ КНИГИ ===\n\n";

                        auto active = service.getActiveLoans();

                        if (active.empty()) {
                            std::cout << "Сейчас нет книг, ожидающих возврата.\n";
                            system("pause");
                            break;
                        }

                        std::cout << "СПИСОК АКТИВНЫХ ВЫДАЧ:\n\n";

                        for (size_t i = 0; i < active.size(); ++i) {
                            auto l = active[i];

                            auto book = Repository<Book>::getInstance().findById(l->getBookId());

                            std::cout << "ID выдачи: " << l->getId()
                                << " | Книга: "
                                << (book != nullptr ? book->getTitle() : "Неизвестно")
                                << " | Читатель: " << service.getReaderDisplayInfo(l->getReaderId())
                                << " | Вернуть до: " << l->getDueDate()
                                << "\n";
                        }

                        std::cout << "\n";
                        int loanId = readInt("Введите ID выдачи: ");

                        std::string returnDate;
                        std::cout << "Дата возврата: ";
                        std::cin >> returnDate;

                        std::cin.ignore(32767, '\n');

                        service.returnBook(loanId, returnDate);

                        std::cout << "\nКнига успешно возвращена!\n";
                        system("pause");
                        break;
                    }

                    case 7: { // Активные выдачи (все)
                        clearScreen();
                        auto active = service.getActiveLoans();
                        std::cout << "=== АКТИВНЫЕ ВЫДАЧИ ===\n\n";
                        if (active.empty()) std::cout << "Сейчас нет книг на руках.\n";
                        else {
                            for (size_t i = 0; i < active.size(); ++i) {
                                auto l = active[i];
                                auto book = Repository<Book>::getInstance().findById(l->getBookId());
                                std::cout << "Выдача ID: " << l->getId()
                                    << " | Книга: " << (book != nullptr ? book->getTitle() : ("ID " + std::to_string(l->getBookId())))
                                    << " | Читатель: " << service.getReaderDisplayInfo(l->getReaderId())
                                    << " | Выдана: " << l->getIssueDate()
                                    << " | Вернуть до: " << l->getDueDate();
                                if (l->isOverdue()) std::cout << " [ПРОСРОЧЕНА!]";
                                std::cout << "\n";
                            }
                        }
                        system("pause");
                        break;
                    }
                    case 8: { // Должники
                        clearScreen();
                        auto overdue = service.getOverdueLoans();
                        std::cout << "=== ДОЛЖНИКИ ===\n\n";
                        if (overdue.empty()) std::cout << "Должников нет.\n";
                        else {
                            for (size_t i = 0; i < overdue.size(); ++i) {
                                auto l = overdue[i];
                                auto book = Repository<Book>::getInstance().findById(l->getBookId());
                                std::cout << "Выдача ID: " << l->getId()
                                    << " | Книга: " << (book != nullptr ? book->getTitle() : ("ID " + std::to_string(l->getBookId())))
                                    << " | Читатель: " << service.getReaderDisplayInfo(l->getReaderId())
                                    << " | Срок: " << l->getDueDate() << "\n";
                            }
                        }
                        system("pause");
                        break;
                    }
                    case 9: { // Запросы на книги
                        clearScreen();
                        std::cout << "=== ОЖИДАЮЩИЕ ЗАПРОСЫ ===\n\n";
                        auto pending = service.getPendingRequests();
                        if (pending.empty()) {
                            std::cout << "Новых запросов нет.\n";
                            system("pause");
                            break;
                        }
                        for (size_t i = 0; i < pending.size(); ++i) {
                            auto book = Repository<Book>::getInstance().findById(pending[i].bookId);
                            std::cout << "ID запроса: " << pending[i].id
                                << " | Книга: " << (book != nullptr ? book->getTitle() : ("ID " + std::to_string(pending[i].bookId)))
                                << " | Читатель: " << service.getReaderDisplayInfo(pending[i].readerId)
                                << " | Вернуть до: " << pending[i].dueDate << "\n";
                        }
                        std::cout << "\n";
                        int reqId = readInt("Введите ID запроса для обработки: ");
                        std::cout << "1. Одобрить и выдать книгу\n2. Отклонить запрос\n";
                        int act = readInt("Действие: ");
                        if (act == 1) {
                            service.approveRequest(reqId);
                            std::cout << "Запрос одобрен, книга выдана!\n";
                        }
                        else if (act == 2) {
                            service.rejectRequest(reqId);
                            std::cout << "Запрос отклонён.\n";
                        }
                        else {
                            throw ValidationException("Неизвестное действие!");
                        }
                        system("pause");
                        break;
                    }
                    case 10: {
                        clearScreen();
                        service.exportBooksToCSV("books_export.csv");
                        std::cout << "Каталог книг успешно экспортирован в файл 'books_export.csv'!\n";
                        system("pause");
                        break;
                    }
                    case 11: {
                        clearScreen();
                        service.exportOverdueToCSV("overdue_export.csv");
                        std::cout << "Список должников успешно экспортирован в файл 'overdue_export.csv'!\n";
                        system("pause");
                        break;
                    }

                    case 12: {
                        clearScreen();

                        std::cout << "=== ФИЛЬТРАЦИЯ КНИГ ===\n\n";
                        std::cout << "1. По автору\n";
                        std::cout << "2. По жанру\n\n";

                        int filterChoice = readInt("Выберите способ фильтрации: ");

                        std::string searchValue;
                        std::vector<std::shared_ptr<Book>> filteredBooks;

                        switch (filterChoice) {

                        case 1:
                            std::cout << "\nВведите имя или фамилию автора: ";
                            std::getline(std::cin, searchValue);

                            if (searchValue.empty()) {
                                throw ValidationException("Строка поиска не может быть пустой!");
                            }

                            filteredBooks = service.findBooksByAuthor(searchValue);
                            break;

                        case 2:
                            std::cout << "\nВведите жанр книги: ";
                            std::getline(std::cin, searchValue);

                            if (searchValue.empty()) {
                                throw ValidationException("Строка поиска не может быть пустой!");
                            }

                            filteredBooks = service.findBooksByGenre(searchValue);
                            break;

                        default:
                            throw ValidationException("Неверный способ фильтрации!");
                        }

                        std::cout << "\nРЕЗУЛЬТАТЫ ПОИСКА:\n\n";

                        if (filteredBooks.empty()) {
                            std::cout << "Книги по заданному запросу не найдены.\n";
                        }
                        else {
                            printBookTable(filteredBooks);
                            std::cout << "\nНайдено книг: " << filteredBooks.size() << "\n";
                        }

                        system("pause");
                        break;
                    }

                    }
                }
                catch (const std::exception& e) {
                    setColor(12, 0);
                    std::cout << "\nОШИБКА: " << e.what() << "\n";
                    setColor(15, 0);
                    system("pause");
                }
            } while (choice != 13);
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
                    case 0:
                        librarianMenu(service);
                        break;
                    case 1: {
                        clearScreen();
                        std::string login, password, firstName, lastName;
                        int id = service.getNextUserId();

                        std::cout << "Имя: "; std::getline(std::cin, firstName);
                        std::cout << "Фамилия: "; std::getline(std::cin, lastName);

                        std::cout << "Логин: "; std::cin >> login;
                        std::cin.ignore(32767, '\n');

                        std::cout << "Пароль: "; password = AuthService::readPassword();

                        service.registerUser(id, firstName, lastName, login, password, "librarian");
                        std::cout << "Библиотекарь добавлен!\n";
                        system("pause");
                        break;
                    }
                    case 2: {
                        clearScreen();
                        std::cout << "=== ВСЕ ПОЛЬЗОВАТЕЛИ ===\n\n";
                        const auto& allUsers = service.getAllUsers();
                        for (size_t i = 0; i < allUsers.size(); ++i) {
                            allUsers[i]->displayInfo();
                        }
                        system("pause");
                        break;
                    }
                    case 3: {
                        clearScreen();
                        std::cout << "=== УДАЛЕНИЕ ===\n\n";
                        int id = readInt("ID пользователя: ");
                        service.deleteUser(id);
                        std::cout << "Пользователь удален!\n";
                        system("pause");
                        break;
                    }
                    case 4: {
                        clearScreen();
                        std::cout << "=== СТАТИСТИКА БИБЛИОТЕКИ ===\n\n";
                        std::cout << "Всего книг в каталоге: " << service.getTotalBooksCount() << "\n";
                        std::cout << "Выдано сейчас экземпляров: " << service.getIssuedBooksCount() << "\n";
                        std::cout << "Активных просрочек: " << service.getActiveOverdueCount() << "\n";
                        std::cout << "Популярный жанр: " << service.getMostPopularGenre() << "\n";
                        system("pause");
                        break;
                    }
                    }
                }
                catch (const std::exception& e) {
                    setColor(12, 0);
                    std::cout << "\nОШИБКА: " << e.what() << "\n";
                    setColor(15, 0);
                    system("pause");
                }
            } while (choice != 5);
        }
    };

} // namespace library