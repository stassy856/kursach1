//Book.h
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
        bool available;

    public:
        // Конструктор по умолчанию
        Book() : id(0), available(true) {}

        Book(int id, const std::string& title, const std::string& author,
            const std::string& genre, double deposit, double cost, bool avail = true)
            : id(id), title(title), author(author), genre(genre),
            available(avail) {
        }

        // Геттеры (Инкапсуляция)
        int getId() const { return id; } //возвращает айди
        std::string getTitle() const { return title; }
        std::string getAuthor() const { return author; }
        std::string getGenre() const { return genre; }
        bool isAvailable() const { return available; } //проверка свободна ли книга

        // Сеттеры
        void setAvailable(bool status) { available = status; } //меняет статус книги
        void setTitle(const std::string& t) { title = t; } //изменяет наазвание
        void setAuthor(const std::string& a) { author = a; }
        void setGenre(const std::string& g) { genre = g; }

        // Дружественные функции для перегрузки операторов ввода/вывода
        friend std::ostream& operator<<(std::ostream& os, const Book& book); //записывает в потом и файл
        friend std::istream& operator>>(std::istream& is, Book& book);//считавает из файла

        // Перегрузка оператора сравнения (для поиска и сортировки)
        bool operator<(const Book& other) const {
            return this->title < other.title;
        }

        bool operator==(const Book& other) const { //сравниваетт по айди
            return this->id == other.id;
        }
    };

    // Реализация перегрузки операторов
    inline std::ostream& operator<<(std::ostream& os, const Book& book) { //записывает в поток
        os << book.id << ";" << book.title << ";" << book.author << ";"
            << book.genre << ";" << (book.available ? 1 : 0);
        return os;
    }

    // Перегрузка оператора ввода
    inline std::istream& operator>>(std::istream& is, Book& book) {  // считывает данные из файла
        char delim;
        int availableValue;

        if (!(is >> book.id >> delim) || delim != ';') {
            is.setstate(std::ios::failbit);
            return is;
        }
        if (!std::getline(is, book.title, ';')) {
            return is;
        }
        if (!std::getline(is, book.author, ';')) {
            return is;
        }
        if (!std::getline(is, book.genre, ';')) {
            return is;
        }
        if (!(is >> availableValue)) {
            return is;
        }
        if (availableValue != 0 && availableValue != 1) {
            is.setstate(std::ios::failbit);
            return is;
        }
        book.available = (availableValue == 1);

        return is;
    }

} // namespace library