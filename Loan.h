#pragma once
#include <string>
#include <iostream>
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
        std::string dueDate;     // планируемая дата возврата (ДД.ММ.ГГГГ)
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

        // Проверка: просрочена ли книга на текущую дату (по календарному дню)
        bool isOverdue() const {
            if (returned) return false;

            std::tm tm = {};
            std::istringstream ss(dueDate);
            ss >> std::get_time(&tm, "%d.%m.%Y");
            if (ss.fail()) return false;

            // Считаем срок действующим до конца дня dueDate (23:59:59)
            tm.tm_hour = 23;
            tm.tm_min = 59;
            tm.tm_sec = 59;
            tm.tm_isdst = -1;

            std::time_t dueEndOfDay = std::mktime(&tm);
            if (dueEndOfDay == static_cast<std::time_t>(-1)) return false;

            std::time_t now = std::time(nullptr);
            return now > dueEndOfDay;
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
            int retFlag = 0;
            if (!(is >> loan.id >> delim)) return is;
            if (!(is >> loan.bookId >> delim)) return is;
            if (!(is >> loan.readerId >> delim)) return is;
            if (!std::getline(is, loan.issueDate, ';')) return is;
            if (!std::getline(is, loan.dueDate, ';')) return is;
            if (!std::getline(is, loan.returnDate, ';')) return is;
            if (!(is >> retFlag)) return is;
            loan.returned = (retFlag != 0);
            return is;
        }

        // Перегрузка сравнения
        bool operator<(const Loan& other) const {
            return this->id < other.id;
        }
    };

} // namespace library