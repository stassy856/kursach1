#pragma once
#include <string>
#include <iostream>
#include <iomanip>

namespace library {

    class Book {
    private:
        int id;
        std::string title;
        std::string author;
        std::string genre;
        double deposit;
        double rentalCost;
        bool available;

    public:
        // Конструктор по умолчанию (нужен для чтения из файла)
        Book() : id(0), deposit(0.0), rentalCost(0.0), available(true) {}

        Book(int id, const std::string& title, const std::string& author,
            const std::string& genre, double deposit, double cost, bool avail = true)
            : id(id), title(title), author(author), genre(genre),
            deposit(deposit), rentalCost(cost), available(avail) {
        }

        // Геттеры (Инкапсуляция)
        int getId() const { return id; }
        std::string getTitle() const { return title; }
        std::string getAuthor() const { return author; }
        std::string getGenre() const { return genre; }
        double getDeposit() const { return deposit; }
        double getRentalCost() const { return rentalCost; }
        bool isAvailable() const { return available; }

        // Сеттеры
        void setAvailable(bool status) { available = status; }
        void setTitle(const std::string& t) { title = t; }
        void setAuthor(const std::string& a) { author = a; }

        // Дружественные функции для перегрузки операторов ввода/вывода
        friend std::ostream& operator<<(std::ostream& os, const Book& book);
        friend std::istream& operator>>(std::istream& is, Book& book);

        // Перегрузка оператора сравнения (для поиска и сортировки)
        bool operator<(const Book& other) const {
            return this->title < other.title;
        }

        bool operator==(const Book& other) const {
            return this->id == other.id;
        }
    };

    // Реализация перегрузки операторов
    inline std::ostream& operator<<(std::ostream& os, const Book& book) {
        os << book.id << ";" << book.title << ";" << book.author << ";"
            << book.genre << ";" << book.deposit << ";" << book.rentalCost << ";"
            << (book.available ? 1 : 0);
        return os;
    }

    inline std::istream& operator>>(std::istream& is, Book& book) {
        std::string availStr;
        // Читаем через разделитель ';' (текстовый файл)
        char delim;
        is >> book.id >> delim;
        std::getline(is, book.title, ';');
        std::getline(is, book.author, ';');
        std::getline(is, book.genre, ';');
        is >> book.deposit >> delim >> book.rentalCost >> delim >> book.available;
        return is;
    }

} // namespace library