// Users.h
#pragma once
#include <string>
#include <iostream>

namespace library {

    class Person {//создание айди, имя, фамилия
    protected:
        int id;
        std::string firstName;
        std::string lastName;
    public:
        Person(int id, const std::string& first, const std::string& last)
            : id(id), firstName(first), lastName(last) {
        }
        virtual ~Person() = default;

        int getId() const { return id; }
        std::string getFirstName() const { return firstName; }
        std::string getLastName() const { return lastName; }
        virtual void displayInfo() const = 0;//вывод информации
    };

    class User : public Person {
    protected:
        std::string login;
        std::string passwordHash;
        std::string role;
    public:
        User(int id, const std::string& first, const std::string& last,
            const std::string& log, const std::string& hash, const std::string& r)
            : Person(id, first, last), login(log), passwordHash(hash), role(r) {
        }

        std::string getLogin() const { return login; }
        std::string getPasswordHash() const { return passwordHash; }
        std::string getRole() const { return role; }

        virtual void save(std::ostream& os) const {//сохранение данные пользователя в поток
            os << id << ";" << role << ";" << firstName << ";" << lastName << ";"
                << login << ";" << passwordHash;
        }

        virtual void showMenu() const = 0;//абстрактный метод меню
    };

    class Reader : public User {
    public:
        Reader(int id, const std::string& first, const std::string& last,
            const std::string& log, const std::string& hash)
            : User(id, first, last, log, hash, "reader") {
        }

        void displayInfo() const override {
            std::cout << "Читатель [" << id << "]: " << lastName << " " << firstName
                << " (Логин: " << login << ")\n";
        }
        void showMenu() const override { std::cout << "--- МЕНЮ ЧИТАТЕЛЯ ---\n"; }
    };

    class Employee : public User {
    public:
        Employee(int id, const std::string& first, const std::string& last,
            const std::string& log, const std::string& hash, const std::string& role)
            : User(id, first, last, log, hash, role) {
        }
    };

    class Librarian : public Employee {
    public:
        Librarian(int id, const std::string& first, const std::string& last,
            const std::string& log, const std::string& hash)
            : Employee(id, first, last, log, hash, "librarian") {
        }

        void displayInfo() const override {
            std::cout << "Библиотекарь [" << id << "]: " << lastName << " " << firstName << "\n";
        }
        void showMenu() const override { std::cout << "--- МЕНЮ БИБЛИОТЕКАРЯ ---\n"; }
    };

    class Admin : public Employee {
    public:
        Admin(int id, const std::string& first, const std::string& last,
            const std::string& log, const std::string& hash)
            : Employee(id, first, last, log, hash, "admin") {
        }

        void displayInfo() const override {
            std::cout << "Администратор [" << id << "]: " << lastName << " " << firstName << "\n";
        }
        void showMenu() const override { std::cout << "--- МЕНЮ АДМИНИСТРАТОРА ---\n"; }
    };

} // namespace library