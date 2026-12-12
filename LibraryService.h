#pragma once
#include <iostream>
#include <vector>
#include <memory>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <ctime>
#include <cctype>
#include "Book.h"
#include "Loan.h"
#include "Users.h"
#include "Repository.h"
#include "AuthService.h"
#include "Exceptions.h"

namespace library {

    struct BookRequest {
        int id = 0;
        int bookId = 0;
        int readerId = 0;
        std::string requestDate; // ДД.ММ.ГГГГ
        std::string dueDate;
        std::string status = "PENDING"; // PENDING, APPROVED, REJECTED
    };

    class LibraryService {
    private:
        Repository<Book>& bookRepo;
        Repository<Loan>& loanRepo;
        std::vector<std::shared_ptr<User>> users;
        std::vector<BookRequest> requests;

        static bool isLeapYear(int year) {//проверка на високосный год
            return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        }

        static int daysInMonth(int month, int year) {//определяет количество дней в месяцу
            switch (month) {
            case 1: case 3: case 5: case 7: case 8: case 10: case 12:
                return 31;
            case 4: case 6: case 9: case 11:
                return 30;
            case 2:
                return isLeapYear(year) ? 29 : 28;
            default:
                return 0;
            }
        }
        //получает текущую дату
        std::string getCurrentDateStr() const {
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
        //поиск юзера по логину
        std::shared_ptr<User> findUserByLogin(const std::string& login) {
            for (size_t i = 0; i < users.size(); ++i) {
                if (users[i]->getLogin() == login) {
                    return users[i];
                }
            }
            return nullptr;
        }

    public:
        LibraryService(Repository<Book>& br, Repository<Loan>& lr)
            : bookRepo(br), loanRepo(lr) {
        }
        //проверка корректности даты
        static bool isValidDate(const std::string& date) {
            if (date.size() != 10) return false;
            if (date[2] != '.' || date[5] != '.') return false;

            for (size_t i = 0; i < date.size(); ++i) {
                if (i == 2 || i == 5) continue;
                unsigned char ch = static_cast<unsigned char>(date[i]);
                if (!std::isdigit(ch)) return false;
            }

            int day = std::stoi(date.substr(0, 2));
            int month = std::stoi(date.substr(3, 2));
            int year = std::stoi(date.substr(6, 4));

            if (year < 1900 || year > 2100) return false;
            if (month < 1 || month > 12) return false;

            int maxDay = daysInMonth(month, year);
            if (day < 1 || day > maxDay) return false;

            return true;
        }

        // Это позволяет правильно сравнивать даты.
        static int dateToNumber(const std::string& date) {
            int day = std::stoi(date.substr(0, 2));
            int month = std::stoi(date.substr(3, 2));
            int year = std::stoi(date.substr(6, 4));

            return year * 10000 + month * 100 + day;
        }


        //прибавляет это кол-во дней к дате
        //для автоматического рассчета даты возврата 
        static std::string addDaysToDate(const std::string& startDate, int daysToAdd) {
            if (!isValidDate(startDate)) {
                throw ValidationException("Некорректный формат даты! Используйте ДД.ММ.ГГГГ.");
            }
            if (daysToAdd <= 0) {
                throw ValidationException("Срок выдачи должен быть больше 0 дней!");
            }

            int day = std::stoi(startDate.substr(0, 2));
            int month = std::stoi(startDate.substr(3, 2));
            int year = std::stoi(startDate.substr(6, 4));

            day += daysToAdd;
            while (day > daysInMonth(month, year)) {
                day -= daysInMonth(month, year);
                month++;
                if (month > 12) {
                    month = 1;
                    year++;
                }
            }

            std::ostringstream oss;
            oss << std::setfill('0') << std::setw(2) << day << "."
                << std::setfill('0') << std::setw(2) << month << "."
                << year;
            return oss.str();
        }

        // =========================================================================
        // БЛОК РАБОТЫ С ПОЛЬЗОВАТЕЛЯМИ
        // =========================================================================

        int getNextUserId() const {//следующий свободный айди
            int maxId = 0;
            for (size_t i = 0; i < users.size(); ++i) {
                if (users[i]->getId() > maxId) {
                    maxId = users[i]->getId();
                }
            }
            return maxId + 1;
        }

        std::shared_ptr<User> findUserById(int id) const {//поиск по айди
            for (size_t i = 0; i < users.size(); ++i) {
                if (users[i]->getId() == id) {
                    return users[i];
                }
            }
            return nullptr;
        }
        //строка с информацией о читателе
        std::string getReaderDisplayInfo(int readerId) const {
            auto user = findUserById(readerId);
            if (user == nullptr) {
                return "ID: " + std::to_string(readerId) + " (удалён)";
            }
            return user->getLastName() + " " + user->getFirstName() +
                " (" + user->getLogin() + ", ID: " + std::to_string(readerId) + ")";
        }
        //сохранение пользователей В файл
        void saveUsers() {
            std::ofstream file("users.txt");
            if (!file.is_open()) throw FileException("users.txt", "не удалось открыть для записи");

            for (size_t i = 0; i < users.size(); ++i) {
                users[i]->save(file);
                file << "\n";
            }
            file.close();
        }
        //загрузка пользователей ИЗ файла
        void loadUsers() {
            std::ifstream file("users.txt");
            if (!file.is_open()) return;

            users.clear();
            std::string line;
            while (std::getline(file, line)) {
                if (line.empty()) continue;

                std::stringstream ss(line);
                std::string idStr, role, first, last, login, hash;

                std::getline(ss, idStr, ';');
                std::getline(ss, role, ';');
                std::getline(ss, first, ';');
                std::getline(ss, last, ';');
                std::getline(ss, login, ';');
                std::getline(ss, hash, ';');

                if (idStr.empty()) continue;
                int id = std::stoi(idStr);

                if (role == "admin") users.push_back(std::make_shared<Admin>(id, first, last, login, hash));
                else if (role == "librarian") users.push_back(std::make_shared<Librarian>(id, first, last, login, hash));
                else users.push_back(std::make_shared<Reader>(id, first, last, login, hash));
            }
            file.close();
        }
        //регистрация нового пользователя
        void registerUser(int id, const std::string& first, const std::string& last,
            const std::string& login, const std::string& password,
            const std::string& role = "reader") {
            if (findUserByLogin(login) != nullptr) {
                throw ValidationException("Пользователь с таким логином уже существует!");
            }

            std::string hash = AuthService::hashPassword(password);

            if (role == "admin") {
                users.push_back(std::make_shared<Admin>(id, first, last, login, hash));
            }
            else if (role == "librarian") {
                users.push_back(std::make_shared<Librarian>(id, first, last, login, hash));
            }
            else {
                users.push_back(std::make_shared<Reader>(id, first, last, login, hash));
            }
            saveUsers();
        }
        //удаление по айди
        void deleteUser(int id) {
            if (id == 1) {
                throw OperationException("Нельзя удалить главного администратора!");
            }

            const auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                if (allLoans[i]->getReaderId() == id && !allLoans[i]->isReturned()) {
                    throw OperationException("Нельзя удалить пользователя, у которого есть активные выдачи!");
                }
            }

            for (auto it = users.begin(); it != users.end(); ++it) {
                if ((*it)->getId() == id) {
                    users.erase(it);
                    saveUsers();
                    return;
                }
            }
            throw NotFoundException("Пользователь с таким ID не найден!");
        }
        //проверка логина и пароля
        std::shared_ptr<User> authenticate(const std::string& login, const std::string& password) {
            auto user = findUserByLogin(login);
            if (user != nullptr && AuthService::verifyPassword(password, user->getPasswordHash())) {
                return user;
            }
            throw AuthException("Неверный логин или пароль!");
        }
        //возвращает список всех пользователей
        const std::vector<std::shared_ptr<User>>& getAllUsers() const { return users; }

        // =========================================================================
        // БЛОК РАБОТЫ С КНИГАМИ
        // =========================================================================

        void addBook(const Book& book) {//добвадение книги
            if (bookRepo.findById(book.getId()) != nullptr) {
                throw ValidationException("Книга с таким ID уже существует!");
            }
            bookRepo.add(std::make_shared<Book>(book));
            bookRepo.save();
        }

        void removeBook(int id) {//удаление книги
            auto book = bookRepo.findById(id);
            if (book == nullptr) {
                throw NotFoundException("Книга с ID " + std::to_string(id) + " не найдена!");
            }

            const auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                if (allLoans[i]->getBookId() == id && !allLoans[i]->isReturned()) {
                    throw OperationException("Нельзя удалить книгу, которая сейчас выдана!");
                }
            }

            if (!bookRepo.remove(id)) {
                throw NotFoundException("Книга с ID " + std::to_string(id) + " не найдена!");
            }
            bookRepo.save();
        }
        //изменение выбранного поля книги
        void editBookField(int id, int fieldChoice, const std::string& strValue) {

            // Ищем книгу по указанному ID
            auto book = bookRepo.findById(id);

            if (book == nullptr) {
                throw NotFoundException(
                    "Книга с ID " + std::to_string(id) + " не найдена!"
                );
            }
            switch (fieldChoice) {

            case 1:
                if (strValue.empty()) {
                    throw ValidationException("Название не может быть пустым!");
                }
                book->setTitle(strValue);
                break;

            case 2:
                if (strValue.empty()) {
                    throw ValidationException("Автор не может быть пустым!");
                }
                book->setAuthor(strValue);
                break;

            case 3:
                if (strValue.empty()) {
                    throw ValidationException("Жанр не может быть пустым!");
                }
                book->setGenre(strValue);
                break;

            default:
                throw ValidationException(
                    "Неверный выбор поля для редактирования!"
                );
            }

            bookRepo.save();
        }

        //сортировка книг 
        std::vector<std::shared_ptr<Book>> getSortedBooks(int criteria) {
            std::vector<std::shared_ptr<Book>> sorted = bookRepo.getAll();
            if (sorted.size() <= 1) {
                return sorted;
            }

            for (size_t i = 0; i < sorted.size() - 1; ++i) {
                for (size_t j = 0; j + 1 < sorted.size() - i; ++j) {
                    bool needSwap = false;

                    if (criteria == 1) {
                        if (sorted[j]->getTitle() > sorted[j + 1]->getTitle()) needSwap = true;
                    }
                    else if (criteria == 2) {
                        if (sorted[j]->getId() > sorted[j + 1]->getId()) needSwap = true;
                    }
                    else if (criteria == 3) {
                        if (sorted[j]->getAuthor() > sorted[j + 1]->getAuthor()) needSwap = true;
                    }

                    if (needSwap) std::swap(sorted[j], sorted[j + 1]);
                }
            }
            return sorted;
        }
        //поиск по названию
        std::vector<std::shared_ptr<Book>> findBooksByTitle(const std::string& title) {
            std::vector<std::shared_ptr<Book>> result;
            const auto& allBooks = bookRepo.getAll();
            for (size_t i = 0; i < allBooks.size(); ++i) {
                if (allBooks[i]->getTitle().find(title) != std::string::npos) {
                    result.push_back(allBooks[i]);
                }
            }
            return result;
        }
        // Поиск по автору.
        std::vector<std::shared_ptr<Book>> findBooksByAuthor(const std::string& author) {
            std::vector<std::shared_ptr<Book>> result;

            const auto& allBooks = bookRepo.getAll();

            for (size_t i = 0; i < allBooks.size(); ++i) {
                if (allBooks[i]->getAuthor().find(author) != std::string::npos) {
                    result.push_back(allBooks[i]);
                }
            }

            return result;
        }
        // Поиск по жанру.
        std::vector<std::shared_ptr<Book>> findBooksByGenre(const std::string& genre) {
            std::vector<std::shared_ptr<Book>> result;

            const auto& allBooks = bookRepo.getAll();

            for (size_t i = 0; i < allBooks.size(); ++i) {
                if (allBooks[i]->getGenre().find(genre) != std::string::npos) {
                    result.push_back(allBooks[i]);
                }
            }

            return result;
        }

        // =========================================================================
        // БЛОК ЗАПРОСОВ НА КНИГИ (ЧИТАТЕЛЬ -> БИБЛИОТЕКАРЬ)
        // =========================================================================

        void saveRequests() const {
            std::ofstream file("requests.txt", std::ios::trunc);
            if (!file.is_open()) throw FileException("requests.txt", "не удалось открыть для записи");

            for (size_t i = 0; i < requests.size(); ++i) {
                const auto& r = requests[i];
                file << r.id << ";" << r.bookId << ";" << r.readerId << ";"
                    << r.requestDate << ";" << r.dueDate << ";" << r.status << "\n";
            }
            file.close();
        }

        void loadRequests() {
            std::ifstream file("requests.txt");
            if (!file.is_open()) return;

            requests.clear();
            std::string line;
            while (std::getline(file, line)) {
                if (line.empty()) continue;

                std::stringstream ss(line);
                std::string idStr, bookIdStr, readerIdStr, reqDate, dueDate, status;
                std::getline(ss, idStr, ';');
                std::getline(ss, bookIdStr, ';');
                std::getline(ss, readerIdStr, ';');
                std::getline(ss, reqDate, ';');
                std::getline(ss, dueDate, ';');
                std::getline(ss, status, ';');

                if (idStr.empty()) continue;
                BookRequest r;
                r.id = std::stoi(idStr);
                r.bookId = std::stoi(bookIdStr);
                r.readerId = std::stoi(readerIdStr);
                r.requestDate = reqDate;
                r.dueDate = dueDate;
                r.status = status.empty() ? "PENDING" : status;
                requests.push_back(r);
            }
            file.close();
        }

        void createBookRequest(int bookId, int readerId, const std::string& dueDate) {
            if (!isValidDate(dueDate)) {
                throw ValidationException("Некорректная дата возврата! Используйте формат ДД.ММ.ГГГГ.");
            }

            auto book = bookRepo.findById(bookId);
            if (book == nullptr) throw NotFoundException("Книга не найдена!");
            if (!book->isAvailable()) throw OperationException("Книга сейчас недоступна (уже выдана)!");

            for (size_t i = 0; i < requests.size(); ++i) {
                if (requests[i].bookId == bookId && requests[i].readerId == readerId && requests[i].status == "PENDING") {
                    throw OperationException("Вы уже отправили запрос на эту книгу!");
                }
            }

            int maxId = 0;
            for (size_t i = 0; i < requests.size(); ++i) {
                if (requests[i].id > maxId) maxId = requests[i].id;
            }

            BookRequest req;
            req.id = maxId + 1;
            req.bookId = bookId;
            req.readerId = readerId;
            req.requestDate = getCurrentDateStr();
            req.dueDate = dueDate;
            req.status = "PENDING";
            requests.push_back(req);
            saveRequests();
        }

        std::vector<BookRequest> getUserRequests(int readerId) const {
            std::vector<BookRequest> res;
            for (size_t i = 0; i < requests.size(); ++i) {
                if (requests[i].readerId == readerId) {
                    res.push_back(requests[i]);
                }
            }
            return res;
        }

        std::vector<BookRequest> getPendingRequests() const {
            std::vector<BookRequest> res;
            for (size_t i = 0; i < requests.size(); ++i) {
                if (requests[i].status == "PENDING") {
                    res.push_back(requests[i]);
                }
            }
            return res;
        }

        void approveRequest(int requestId) {
            for (size_t i = 0; i < requests.size(); ++i) {
                if (requests[i].id == requestId) {
                    if (requests[i].status != "PENDING") {
                        throw OperationException("Запрос уже обработан!");
                    }
                    issueBook(requests[i].bookId, requests[i].readerId, getCurrentDateStr(), requests[i].dueDate);
                    requests[i].status = "APPROVED";
                    saveRequests();
                    return;
                }
            }
            throw NotFoundException("Запрос с таким ID не найден!");
        }

        void rejectRequest(int requestId) {
            for (size_t i = 0; i < requests.size(); ++i) {
                if (requests[i].id == requestId) {
                    if (requests[i].status != "PENDING") {
                        throw OperationException("Запрос уже обработан!");
                    }
                    requests[i].status = "REJECTED";
                    saveRequests();
                    return;
                }
            }
            throw NotFoundException("Запрос с таким ID не найден!");
        }

        // =========================================================================
        // БЛОК ВЫДАЧИ И ВОЗВРАТА
        // =========================================================================

        void issueBook(int bookId, int readerId, const std::string& issueDate, const std::string& dueDate) {
            if (!isValidDate(issueDate) || !isValidDate(dueDate)) {
                throw ValidationException("Некорректный формат даты! Используйте ДД.ММ.ГГГГ.");
            }

            // Проверяем, что плановая дата возврата позже даты выдачи.
            if (dateToNumber(dueDate) <= dateToNumber(issueDate)) {
                throw ValidationException(
                    "Дата возврата должна быть позже даты выдачи!"
                );
            }

            auto book = bookRepo.findById(bookId);
            if (book == nullptr) throw NotFoundException("Книга не найдена!");
            if (!book->isAvailable()) throw OperationException("Книга уже выдана!");

            bool readerExists = false;
            for (size_t i = 0; i < users.size(); ++i) {
                if (users[i]->getId() == readerId && users[i]->getRole() == "reader") {
                    readerExists = true;
                    break;
                }
            }
            if (!readerExists) throw NotFoundException("Читатель не найден!");

            book->setAvailable(false);
            bookRepo.save();

            int maxLoanId = 0;
            const auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                if (allLoans[i]->getId() > maxLoanId) maxLoanId = allLoans[i]->getId();
            }

            Loan loan(maxLoanId + 1, bookId, readerId, issueDate, dueDate);
            loanRepo.add(std::make_shared<Loan>(loan));
            loanRepo.save();
        }

        void issueBookByTerm(int bookId, int readerId, const std::string& issueDate, int loanDays) {
            std::string dueDate = addDaysToDate(issueDate, loanDays);
            issueBook(bookId, readerId, issueDate, dueDate);
        }

        void returnBook(int loanId, const std::string& returnDate) {
            if (!isValidDate(returnDate)) {
                throw ValidationException("Некорректный формат даты возврата! Используйте ДД.ММ.ГГГГ.");
            }

            auto loan = loanRepo.findById(loanId);
            if (loan == nullptr) throw NotFoundException("Выдача не найдена!");
            if (loan->isReturned()) throw OperationException("Книга уже возвращена!");

            // Фактическая дата возврата не может быть раньше даты выдачи.
            if (dateToNumber(returnDate) < dateToNumber(loan->getIssueDate())) {
                throw ValidationException(
                    "Дата возврата не может быть раньше даты выдачи книги!"
                );
            }

            loan->setReturnDate(returnDate);
            loanRepo.save();

            auto book = bookRepo.findById(loan->getBookId());
            if (book != nullptr) {
                book->setAvailable(true);
                bookRepo.save();
            }
        }

        std::vector<std::shared_ptr<Loan>> getActiveLoans() const {
            std::vector<std::shared_ptr<Loan>> result;
            const auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                if (!allLoans[i]->isReturned()) {
                    result.push_back(allLoans[i]);
                }
            }
            return result;
        }

        std::vector<std::shared_ptr<Loan>> getUserHistory(int userId) {
            std::vector<std::shared_ptr<Loan>> result;
            const auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                if (allLoans[i]->getReaderId() == userId) {
                    result.push_back(allLoans[i]);
                }
            }
            return result;
        }

        std::vector<std::shared_ptr<Loan>> getUserLoans(int userId) {
            std::vector<std::shared_ptr<Loan>> result;
            const auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                if (allLoans[i]->getReaderId() == userId && !allLoans[i]->isReturned()) {
                    result.push_back(allLoans[i]);
                }
            }
            return result;
        }

        std::vector<std::shared_ptr<Loan>> getOverdueLoans() {
            std::vector<std::shared_ptr<Loan>> result;
            const auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                if (allLoans[i]->isOverdue()) {
                    result.push_back(allLoans[i]);
                }
            }
            return result;
        }

        // =========================================================================
        // БЛОК ЭКСПОРТА В CSV
        // =========================================================================

        void exportBooksToCSV(const std::string& filename) {
            std::ofstream file(filename);
            if (!file.is_open()) throw FileException(filename, "не удалось создать файл");

            file << "ID;Название;Автор;Жанр;Статус\n";

            const auto& allBooks = bookRepo.getAll();
            for (size_t i = 0; i < allBooks.size(); ++i) {
                auto b = allBooks[i];
                file << b->getId() << ";"
                    << b->getTitle() << ";"
                    << b->getAuthor() << ";"
                    << b->getGenre() << ";"
                    << (b->isAvailable() ? "Свободна" : "Выдана") << "\n";
            }
            file.close();
        }

        void exportOverdueToCSV(const std::string& filename) {
            std::ofstream file(filename);
            if (!file.is_open()) throw FileException(filename, "не удалось создать файл");

            file << "ID_Выдачи;ID_Книги;ID_Читателя;Дата_выдачи;Срок_возврата\n";

            const auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                auto l = allLoans[i];
                if (l->isOverdue()) {
                    file << l->getId() << ";"
                        << l->getBookId() << ";"
                        << l->getReaderId() << ";"
                        << l->getIssueDate() << ";"
                        << l->getDueDate() << "\n";
                }
            }
            file.close();
        }

        // =========================================================================
        // СТАТИСТИКА
        // =========================================================================

        size_t getTotalBooksCount() const {
            return bookRepo.getAll().size();
        }

        size_t getIssuedBooksCount() const {
            size_t count = 0;
            const auto& allBooks = bookRepo.getAll();
            for (size_t i = 0; i < allBooks.size(); ++i) {
                if (!allBooks[i]->isAvailable()) {
                    ++count;
                }
            }
            return count;
        }

        size_t getActiveOverdueCount() const {
            size_t count = 0;
            const auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                if (allLoans[i]->isOverdue()) {
                    ++count;
                }
            }
            return count;
        }

        std::string getMostPopularGenre() {
            std::vector<std::string> genreNames;
            std::vector<int> genreCounts;

            const auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                auto book = bookRepo.findById(allLoans[i]->getBookId());
                if (book != nullptr) {
                    std::string genre = book->getGenre();
                    bool found = false;

                    for (size_t j = 0; j < genreNames.size(); ++j) {
                        if (genreNames[j] == genre) {
                            genreCounts[j]++;
                            found = true;
                            break;
                        }
                    }
                    if (!found) {
                        genreNames.push_back(genre);
                        genreCounts.push_back(1);
                    }
                }
            }

            std::string popular = "Нет данных";
            int maxCount = 0;
            for (size_t i = 0; i < genreNames.size(); ++i) {
                if (genreCounts[i] > maxCount) {
                    maxCount = genreCounts[i];
                    popular = genreNames[i];
                }
            }
            return popular + " (" + std::to_string(maxCount) + " выдач)";
        }
    };

} // namespace library