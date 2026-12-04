// LibraryService.h
#pragma once
#include <iostream>
#include <vector>
#include <memory>
#include <iomanip> 
#include <fstream>   // Для работы с файлами (ЛР №2)
#include <sstream>   // Для парсинга строк при загрузке (ЛР №1)
#include <algorithm> // Для std::swap
#include "Book.h"
#include "Loan.h"
#include "Users.h"
#include "Repository.h"
#include "AuthService.h"
#include "Exceptions.h"

namespace library {

    class LibraryService {
    private:
        Repository<Book>& bookRepo; // Ссылка на репозиторий книг
        Repository<Loan>& loanRepo; // Ссылка на репозиторий выдач
        std::vector<std::shared_ptr<User>> users; // Вектор пользователей

        // Ручной поиск пользователя по логину (без лямбд, обычный цикл из ЛР №3)
        std::shared_ptr<User> findUserByLogin(const std::string& login) {
            for (size_t i = 0; i < users.size(); ++i) {
                if (users[i]->getLogin() == login) {
                    return users[i];
                }
            }
            return nullptr; // Если не нашли - возвращаем пустоту
        }

    public:
        // Конструктор класса (принимает ссылки на репозитории)
        LibraryService(Repository<Book>& br, Repository<Loan>& lr)
            : bookRepo(br), loanRepo(lr) {
        }

        // =========================================================================
        // БЛОК РАБОТЫ С ПОЛЬЗОВАТЕЛЯМИ
        // =========================================================================

        // Сохранение всех пользователей в файл users.txt
        void saveUsers() {
            std::ofstream file("users.txt"); // Открываем файл для записи (ЛР №2)
            if (!file.is_open()) throw FileException("users.txt", "не удалось открыть для записи");

            for (size_t i = 0; i < users.size(); ++i) {
                users[i]->save(file); // Вызываем метод save() у каждого пользователя (полиморфизм)
                file << "\n";         // Разделяем записи новой строкой
            }
            file.close(); // Закрываем файл
        }

        // Загрузка пользователей из файла users.txt
        void loadUsers() {
            std::ifstream file("users.txt"); // Открываем файл для чтения
            if (!file.is_open()) return;     // Если файла нет - просто выходим

            users.clear(); // Очищаем текущий список
            std::string line;
            // Читаем файл построчно (ЛР №2)
            while (std::getline(file, line)) {
                if (line.empty()) continue; // Пропускаем пустые строки

                std::stringstream ss(line); // Создаем поток для разбиения строки
                std::string idStr, role, first, last, login, hash;

                // Разбиваем строку по разделителю ';'
                std::getline(ss, idStr, ';');
                std::getline(ss, role, ';');
                std::getline(ss, first, ';');
                std::getline(ss, last, ';');
                std::getline(ss, login, ';');
                std::getline(ss, hash, ';');

                int id = std::stoi(idStr); // Преобразуем строку в число

                // Создаем объект нужного класса в зависимости от роли
                if (role == "admin") users.push_back(std::make_shared<Admin>(id, first, last, login, hash));
                else if (role == "librarian") users.push_back(std::make_shared<Librarian>(id, first, last, login, hash));
                else users.push_back(std::make_shared<Reader>(id, first, last, login, hash));
            }
            file.close();
        }

        // Регистрация нового пользователя
        void registerUser(int id, const std::string& first, const std::string& last,
            const std::string& login, const std::string& password,
            const std::string& role = "reader") {
            // Проверка на уникальность логина
            if (findUserByLogin(login) != nullptr) {
                throw ValidationException("Пользователь с таким логином уже существует!");
            }

            // Хеширование пароля перед сохранением (безопасность)
            std::string hash = AuthService::hashPassword(password);

            // Создаем объект в зависимости от роли
            if (role == "admin") {
                users.push_back(std::make_shared<Admin>(id, first, last, login, hash));
            }
            else if (role == "librarian") {
                users.push_back(std::make_shared<Librarian>(id, first, last, login, hash));
            }
            else {
                users.push_back(std::make_shared<Reader>(id, first, last, login, hash));
            }
            saveUsers(); // Сразу сохраняем изменения в файл
        }

        // Удаление пользователя по ID
        void deleteUser(int id) {
            if (id == 1) { // Защита главного администратора
                throw OperationException("Нельзя удалить главного администратора!");
            }

            // Ищем пользователя через итератор (ЛР №3)
            for (auto it = users.begin(); it != users.end(); ++it) {
                if ((*it)->getId() == id) {
                    users.erase(it); // Удаляем из вектора
                    saveUsers();     // Сохраняем файл
                    return;
                }
            }
            throw NotFoundException("Пользователь с таким ID не найден!");
        }

        // Авторизация (проверка логина и пароля)
        std::shared_ptr<User> authenticate(const std::string& login, const std::string& password) {
            auto user = findUserByLogin(login);
            // Если пользователь найден И хеш введенного пароля совпадает с сохраненным
            if (user != nullptr && AuthService::verifyPassword(password, user->getPasswordHash())) {
                return user; // Возвращаем пользователя
            }
            throw AuthException("Неверный логин или пароль!"); // Иначе ошибка
        }

        // Получить список всех пользователей (для вывода)
        const std::vector<std::shared_ptr<User>>& getAllUsers() const { return users; }

        // =========================================================================
        // БЛОК РАБОТЫ С КНИГАМИ
        // =========================================================================

        // Добавление книги
        void addBook(const Book& book) {
            if (bookRepo.findById(book.getId()) != nullptr) {
                throw ValidationException("Книга с таким ID уже существует!");
            }
            bookRepo.add(std::make_shared<Book>(book)); // Создаем умный указатель и добавляем
            bookRepo.save(); // Сохраняем в файл
        }

        // Удаление книги
        void removeBook(int id) {
            if (!bookRepo.remove(id)) {
                throw NotFoundException("Книга с ID " + std::to_string(id));
            }
            bookRepo.save();
        }

        // Редактирование книги
        void editBook(int id, const Book& newData) {
            auto book = bookRepo.findById(id);
            if (book == nullptr) {
                throw NotFoundException("Книга с ID " + std::to_string(id) + " не найдена!");
            }

            // Обновляем поля, только если новые данные не пустые
            if (!newData.getTitle().empty()) book->setTitle(newData.getTitle());
            if (!newData.getAuthor().empty()) book->setAuthor(newData.getAuthor());

            bookRepo.save();
        }

        // Сортировка книг (пузырьковая, без лямбд, как в старом коде)
        std::vector<std::shared_ptr<Book>> getSortedBooks(int criteria) {
            std::vector<std::shared_ptr<Book>> sorted = bookRepo.getAll(); // Копируем вектор

            // Пузырьковая сортировка (ЛР №3 / старый код)
            for (size_t i = 0; i < sorted.size() - 1; ++i) {
                for (size_t j = 0; j < sorted.size() - i - 1; ++j) {
                    bool needSwap = false;

                    if (criteria == 1) { // По названию
                        if (sorted[j]->getTitle() > sorted[j + 1]->getTitle()) needSwap = true;
                    }
                    else if (criteria == 2) { // По ID
                        if (sorted[j]->getId() > sorted[j + 1]->getId()) needSwap = true;
                    }
                    else if (criteria == 3) { // По автору
                        if (sorted[j]->getAuthor() > sorted[j + 1]->getAuthor()) needSwap = true;
                    }

                    if (needSwap) std::swap(sorted[j], sorted[j + 1]); // Меняем местами
                }
            }
            return sorted;
        }

        // Поиск книг по названию
        std::vector<std::shared_ptr<Book>> findBooksByTitle(const std::string& title) {
            std::vector<std::shared_ptr<Book>> result;
            auto& allBooks = bookRepo.getAll();
            // Простой перебор вектора
            for (size_t i = 0; i < allBooks.size(); ++i) {
                // Если подстрока найдена (npos - значит не найдено)
                if (allBooks[i]->getTitle().find(title) != std::string::npos) {
                    result.push_back(allBooks[i]);
                }
            }
            return result;
        }

        // =========================================================================
        // БЛОК ВЫДАЧИ И ВОЗВРАТА
        // =========================================================================

        // Выдать книгу
        void issueBook(int bookId, int readerId, const std::string& issueDate, const std::string& dueDate) {
            auto book = bookRepo.findById(bookId);
            if (book == nullptr) throw NotFoundException("Книга не найдена!");
            if (!book->isAvailable()) throw OperationException("Книга уже выдана!");

            // Проверяем, существует ли такой читатель
            bool readerExists = false;
            for (size_t i = 0; i < users.size(); ++i) {
                if (users[i]->getId() == readerId && users[i]->getRole() == "reader") {
                    readerExists = true;
                    break;
                }
            }
            if (!readerExists) throw NotFoundException("Читатель не найден!");

            book->setAvailable(false); // Меняем статус книги на "Выдана"
            bookRepo.save();

            // Создаем запись о выдаче
            int newLoanId = static_cast<int>(loanRepo.size()) + 1; // Новый ID = размер + 1
            Loan loan(newLoanId, bookId, readerId, issueDate, dueDate);
            loanRepo.add(std::make_shared<Loan>(loan));
            loanRepo.save();
        }

        // Вернуть книгу
        void returnBook(int loanId, const std::string& returnDate) {
            auto loan = loanRepo.findById(loanId);
            if (loan == nullptr) throw NotFoundException("Выдача не найдена!");
            if (loan->isReturned()) throw OperationException("Книга уже возвращена!");

            loan->setReturnDate(returnDate); // Устанавливаем дату возврата
            loanRepo.save();

            auto book = bookRepo.findById(loan->getBookId());
            if (book != nullptr) {
                book->setAvailable(true); // Книга снова доступна
                bookRepo.save();
            }
        }

        // НОВОЕ: Получить историю всех выдач читателя (и возвращенных, и активных)
        std::vector<std::shared_ptr<Loan>> getUserHistory(int userId) {
            std::vector<std::shared_ptr<Loan>> result;
            auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                // Просто проверяем, что выдача принадлежит этому читателю
                if (allLoans[i]->getReaderId() == userId) {
                    result.push_back(allLoans[i]);
                }
            }
            return result;
        }

        // Получить только активные выдачи (книги на руках)
        std::vector<std::shared_ptr<Loan>> getUserLoans(int userId) {
            std::vector<std::shared_ptr<Loan>> result;
            auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                // Читатель совпадает И книга еще не возвращена
                if (allLoans[i]->getReaderId() == userId && !allLoans[i]->isReturned()) {
                    result.push_back(allLoans[i]);
                }
            }
            return result;
        }

        // Получить список должников (просроченные выдачи)
        std::vector<std::shared_ptr<Loan>> getOverdueLoans() {
            std::vector<std::shared_ptr<Loan>> result;
            auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                if (allLoans[i]->isOverdue()) { // Вызываем метод проверки даты
                    result.push_back(allLoans[i]);
                }
            }
            return result;
        }

        // =========================================================================
        // БЛОК ЭКСПОРТА В CSV
        // =========================================================================

        // НОВОЕ: Экспорт каталога книг в файл формата CSV
        void exportBooksToCSV(const std::string& filename) {
            std::ofstream file(filename);
            if (!file.is_open()) throw FileException(filename, "не удалось создать файл");

            // Записываем заголовок таблицы. Разделитель - ';' (удобно для Excel)
            file << "ID;Название;Автор;Жанр;Статус\n";

            auto& allBooks = bookRepo.getAll();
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

        // НОВОЕ: Экспорт списка должников в CSV
        void exportOverdueToCSV(const std::string& filename) {
            std::ofstream file(filename);
            if (!file.is_open()) throw FileException(filename, "не удалось создать файл");

            file << "ID_Выдачи;ID_Книги;ID_Читателя;Дата_выдачи;Срок_возврата\n";

            auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                auto l = allLoans[i];
                if (l->isOverdue()) { // Выгружаем только просроченные
                    file << l->getId() << ";"
                        << l->getBookId() << ";"
                        << l->getReaderId() << ";"
                        << l->getIssueDate() << ";"
                        << l->getDueDate() << "\n";
                }
            }
            file.close();
        }

        // Статистика: самый популярный жанр
        std::string getMostPopularGenre() {
            std::vector<std::string> genreNames; // Вектор уникальных жанров
            std::vector<int> genreCounts;        // Вектор их количеств

            auto& allLoans = loanRepo.getAll();
            for (size_t i = 0; i < allLoans.size(); ++i) {
                auto book = bookRepo.findById(allLoans[i]->getBookId());
                if (book != nullptr) {
                    std::string genre = book->getGenre();
                    bool found = false;

                    // Ищем жанр в нашем векторе
                    for (size_t j = 0; j < genreNames.size(); ++j) {
                        if (genreNames[j] == genre) {
                            genreCounts[j]++;
                            found = true;
                            break;
                        }
                    }
                    // Если встретили впервые - добавляем
                    if (!found) {
                        genreNames.push_back(genre);
                        genreCounts.push_back(1);
                    }
                }
            }

            // Ищем максимальное значение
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