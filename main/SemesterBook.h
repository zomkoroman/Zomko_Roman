

#pragma once
#include "GradeBook.h"
#include <vector>
#include <string>
#include <fstream>
#include <stdexcept>
#include <algorithm>

using namespace std;

class SemesterBook {
private:
    vector<GradeBook> records;  

public:
   
    class Iterator {
    private:
        vector<GradeBook>::iterator it;  
    public:
        explicit Iterator(vector<GradeBook>::iterator i) : it(i) {}

        GradeBook& operator*() { return *it; }   
        GradeBook* operator->() { return &(*it); }

        Iterator& operator++() { ++it; return *this; }  
        Iterator  operator++(int) { Iterator t = *this; ++it; return t; } 
        Iterator& operator--() { --it; return *this; }  
        Iterator  operator--(int) { Iterator t = *this; --it; return t; } 

        bool operator==(const Iterator& o) const { return it == o.it; }
        bool operator!=(const Iterator& o) const { return it != o.it; }
    };

    
    class ConstIterator {
    private:
        vector<GradeBook>::const_iterator it;
    public:
        explicit ConstIterator(vector<GradeBook>::const_iterator i) : it(i) {}

        const GradeBook& operator*()  const { return *it; }
        const GradeBook* operator->() const { return &(*it); }

        ConstIterator& operator++() { ++it; return *this; }
        ConstIterator  operator++(int) { ConstIterator t = *this; ++it; return t; }
        ConstIterator& operator--() { --it; return *this; }
        ConstIterator  operator--(int) { ConstIterator t = *this; --it; return t; }

        bool operator==(const ConstIterator& o) const { return it == o.it; }
        bool operator!=(const ConstIterator& o) const { return it != o.it; }
    };

    
    Iterator      begin() { return Iterator(records.begin()); }
    Iterator      end() { return Iterator(records.end()); }
    ConstIterator begin()  const { return ConstIterator(records.cbegin()); }
    ConstIterator end()    const { return ConstIterator(records.cend()); }
    ConstIterator cbegin() const { return ConstIterator(records.cbegin()); }
    ConstIterator cend()   const { return ConstIterator(records.cend()); }

    

    
    void add(const GradeBook& gb) { records.push_back(gb); }
    void add(GradeBook&& gb) { records.push_back(move(gb)); }

    
    GradeBook& operator[](size_t i) { return records.at(i); }
    const GradeBook& operator[](size_t i) const { return records.at(i); }
    size_t size() const { return records.size(); }
    bool empty()  const { return records.empty(); }

    
    void update(size_t i, const GradeBook& gb) {
        if (i >= records.size()) throw out_of_range("Невірний індекс");
        records[i] = gb;
    }

    
    void remove(size_t i) {
        if (i >= records.size()) throw out_of_range("Невірний індекс");
        records.erase(records.begin() + i);
    }

    
    bool removeByNumber(const string& num) {
        for (auto it = records.begin(); it != records.end(); ++it) {
            if (it->getBookNumber() == num) {
                records.erase(it);
                return true;
            }
        }
        return false;
    }


    
    int findByNumber(const string& num) const {
        for (size_t i = 0; i < records.size(); ++i)
            if (records[i].getBookNumber() == num) return static_cast<int>(i);
        return -1;
    }

    
    vector<int> findByAuthor(const string& author) const {
        vector<int> result;
        for (size_t i = 0; i < records.size(); ++i)
            if (records[i].getAuthor() == author)
                result.push_back(static_cast<int>(i));
        return result;
    }

   
    vector<int> findByCourse(int course) const {
        vector<int> result;
        for (size_t i = 0; i < records.size(); ++i)
            if (records[i].getCourse() == course)
                result.push_back(static_cast<int>(i));
        return result;
    }

    
    vector<GradeBook> getFailedStudents() const {
        vector<GradeBook> result;
        for (const auto& gb : records)
            if (gb.hasFailedSubjects()) result.push_back(gb);
        return result;
    }

   
    
    void saveToFile(const string& filename) const {
        ofstream ofs(filename, ios::binary | ios::trunc);
        if (!ofs) throw runtime_error("Не вдалося відкрити файл: " + filename);
        size_t cnt = records.size();
        ofs.write(reinterpret_cast<const char*>(&cnt), sizeof(cnt));
        for (const auto& gb : records) gb.writeBinary(ofs);
    }

    
    void loadFromFile(const string& filename) {
        ifstream ifs(filename, ios::binary);
        if (!ifs) throw runtime_error("Файл не знайдено: " + filename);
        size_t cnt = 0;
        ifs.read(reinterpret_cast<char*>(&cnt), sizeof(cnt));
        records.resize(cnt);
        for (auto& gb : records) gb.readBinary(ifs);
    }

    
    void saveToTextFile(const string& filename) const {
        ofstream ofs(filename);
        if (!ofs) throw runtime_error("Не вдалося відкрити файл: " + filename);
        int idx = 1;
        for (const auto& gb : records)
            ofs << "=== Запис " << idx++ << " ===\n" << gb << "\n";
    }

    
    void printAll(ostream& out = cout) const {
        if (records.empty()) { out << "  (записів немає)\n"; return; }
        int idx = 1;
        for (const auto& gb : records)
            out << "──── Запис " << idx++ << " ────\n" << gb << "\n";
    }
}; 
