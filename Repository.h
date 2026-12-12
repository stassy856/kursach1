//универсальное хранилище объектов.
//позвол€ет работать с книгами и выдачами, не дублиру€ код хранени€.
#pragma once
#include <vector>
#include <memory>
#include <fstream>
#include <sstream>
#include <string>
#include "Exceptions.h"

namespace library {

    template <typename T>
    class Repository {
    private:
        std::vector<std::shared_ptr<T>> items;
        std::string filename;

        explicit Repository(const std::string& file) : filename(file) {}
        Repository(const Repository&) = delete;
        Repository& operator=(const Repository&) = delete;

    public:
        //возвращает единственный экземпл€р репозитори€
        static Repository<T>& getInstance(const std::string& filename = "") {
            static Repository<T> instance(filename);
            if (!filename.empty()) {
                instance.filename = filename;
            }
            return instance;
        }
        //устанавливает им€ файла дл€ хранени€
        void setFilename(const std::string& file) { filename = file; }

        void add(std::shared_ptr<T> item) {//добавл€ет обьект
            items.push_back(item);
        }

        bool remove(int id) {//удал€ет обьект по айди
            for (auto it = items.begin(); it != items.end(); ++it) {
                if ((*it)->getId() == id) {
                    items.erase(it);
                    return true;
                }
            }
            return false;
        }

        std::shared_ptr<T> findById(int id) {//ищет по айди
            for (size_t i = 0; i < items.size(); ++i) {
                if (items[i]->getId() == id) {
                    return items[i];
                }
            }
            return nullptr;
        }
        //возвращение всех обьектов
        const std::vector<std::shared_ptr<T>>& getAll() const { return items; }
        //загрузка из файла
        void load() {
            if (filename.empty()) return;
            std::ifstream file(filename);
            if (!file.is_open()) return;

            items.clear();
            std::string line;
            while (std::getline(file, line)) {
                if (line.empty()) continue;

                std::istringstream iss(line);
                T temp;
                if (iss >> temp) {
                    items.push_back(std::make_shared<T>(temp));
                }
            }
            file.close();
        }
        //сохранение в файл
        void save() const {
            if (filename.empty()) return;
            std::ofstream file(filename, std::ios::trunc);
            if (!file.is_open()) {
                throw FileException(filename, "не удалось открыть дл€ записи");
            }
            for (auto it = items.begin(); it != items.end(); ++it) {
                file << *(*it) << "\n";
            }
            file.close();
        }

        size_t size() const { return items.size(); }//возвращает количество обьектов
        void clear() { items.clear(); }//очищение хранилища
    };

} // namespace library