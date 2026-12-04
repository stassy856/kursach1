#pragma once
#include <string>
#include <iostream>
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>

namespace library {

    class Loan {
    private:
        int id;
        int bookId;
        int readerId;
        std::string issueDate;   // ДД.ММ.ГГГГ
        std::string dueDate;     // планируемая дата возврата
        std::string returnDate;  // "0" если ещё не возвращена
        bool returned;

    public:
        Loan() : id(0), bookId(0), readerId(0), returnDate("0"), returned(false) {}

        Loan(int id, int bookId, int readerId,
            const std::string& issueDate, const std::string& dueDate)
            : id(id), bookId(bookId), readerId(readerId),
            issueDate(issueDate), dueDate(dueDate),
            returnDate("0"), returned(false) {
        }

        // Геттеры
        int getId() const { return id; }
        int getBookId() const { return bookId; }
        int getReaderId() const { return readerId; }
        const std::string& getIssueDate() const { return issueDate; }
        const std::string& getDueDate() const { return dueDate; }
        const std::string& getReturnDate() const { return returnDate; }
        bool isReturned() const { return returned; }

        // Сеттеры
        void setReturnDate(const std::string& date) {
            returnDate = date;
            returned = true;
        }

        // Проверка: просрочена ли книга на текущую дату
        bool isOverdue() const {
            if (returned) return false;
            // Преобразуем строку "ДД.ММ.ГГГГ" в time_t
            std::tm tm = {};
            std::istringstream ss(dueDate);
            ss >> std::get_time(&tm, "%d.%m.%Y");
            if (ss.fail()) return false;
            std::time_t due = std::mktime(&tm);
            std::time_t now = std::time(nullptr);
            return now > due;
        }

        // Перегрузка операторов ввода/вывода
        friend std::ostream& operator<<(std::ostream& os, const Loan& loan) {
            os << loan.id << ";" << loan.bookId << ";" << loan.readerId << ";"
                << loan.issueDate << ";" << loan.dueDate << ";"
                << loan.returnDate << ";" << (loan.returned ? 1 : 0);
            return os;
        }

        friend std::istream& operator>>(std::istream& is, Loan& loan) {
            char delim;
            is >> loan.id >> delim >> loan.bookId >> delim >> loan.readerId >> delim;
            std::getline(is, loan.issueDate, ';');
            std::getline(is, loan.dueDate, ';');
            std::getline(is, loan.returnDate, ';');
            is >> loan.returned;
            return is;
        }

        // Перегрузка сравнения (для сортировки выдач по ID или дате)
        bool operator<(const Loan& other) const {
            return this->id < other.id;
        }
    };

} // namespace library