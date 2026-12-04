// Repository.h
#pragma once
#include <vector>
#include <memory>
#include <fstream>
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
        static Repository<T>& getInstance(const std::string& filename = "") {
            static Repository<T> instance(filename);
            return instance;
        }

        void setFilename(const std::string& file) { filename = file; }

        void add(std::shared_ptr<T> item) {
            items.push_back(item); // Просто добавляем в конец вектора
        }

        bool remove(int id) {
            // Ручной перебор вектора (как в ЛР№3)
            for (auto it = items.begin(); it != items.end(); ++it) {
                if ((*it)->getId() == id) {
                    items.erase(it); // Удаляем элемент
                    return true;
                }
            }
            return false;
        }

        std::shared_ptr<T> findById(int id) {
            // Ручной перебор вектора вместо unordered_map
            for (size_t i = 0; i < items.size(); ++i) {
                if (items[i]->getId() == id) {
                    return items[i];
                }
            }
            return nullptr;
        }

        const std::vector<std::shared_ptr<T>>& getAll() const { return items; }

        void load() {
            if (filename.empty()) return;
            std::ifstream file(filename);
            if (!file.is_open()) return;

            items.clear();
            T temp;
            while (file >> temp) {
                auto item = std::make_shared<T>(temp);
                items.push_back(item);
            }
            file.close();
        }

        void save() const {
            if (filename.empty()) return;
            std::ofstream file(filename, std::ios::trunc);
            if (!file.is_open()) {
                throw FileException(filename, "не удалось открыть для записи");
            }
            // Используем итераторы для перебора
            for (auto it = items.begin(); it != items.end(); ++it) {
                file << *(*it) << "\n";
            }
            file.close();
        }

        size_t size() const { return items.size(); }
        void clear() { items.clear(); }
    };

} // namespace library