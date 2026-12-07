#pragma once


#pragma once
#include "Book.h"
#include <vector>
#include <iomanip>
#include <stdexcept>


using namespace std;

class GradeBook : public Book {
private:
    int            course;      // Курс студента (1–6)
    string         bookNumber;  // Номер залікової книжки
    vector<string> subjects;    // Назви предметів (паралельний масив)
    vector<double> grades;      // Оцінки (відповідно до subjects)

public:
    
    GradeBook(const string& udc_ = "",
        const string& author_ = "",
        const string& title_ = "",
        const string& pub_ = "",
        int   year_ = 0,
        int   course_ = 1,
        const string& number_ = "")
        : Book(udc_, author_, title_, pub_, year_),
        course(course_), bookNumber(number_) {}

    
    GradeBook(const GradeBook& o)
        : Book(o), course(o.course), bookNumber(o.bookNumber),
        subjects(o.subjects), grades(o.grades) {}

    
    GradeBook(GradeBook&& o) noexcept
        : Book(move(o)), course(o.course),
        bookNumber(move(o.bookNumber)),
        subjects(move(o.subjects)), grades(move(o.grades)) {
        o.course = 0;
    }

    ~GradeBook() override = default;

    
    GradeBook& operator=(const GradeBook& o) {
        if (this != &o) {
            Book::operator=(o);           
            course = o.course;
            bookNumber = o.bookNumber;
            subjects = o.subjects;
            grades = o.grades;
        }
        return *this;
    }

    
    GradeBook& operator=(GradeBook&& o) noexcept {
        if (this != &o) {
            Book::operator=(move(o));
            course = o.course; o.course = 0;
            bookNumber = move(o.bookNumber);
            subjects = move(o.subjects);
            grades = move(o.grades);
        }
        return *this;
    }

    
    void operator()(const string& udc_, const string& author_,
        const string& title_, const string& pub_,
        int year_, int course_, const string& num_) {
        Book::operator()(udc_, author_, title_, pub_, year_);
        course = course_; bookNumber = num_;
    }

   
    void setCourse(int v) { course = v; }
    void setBookNumber(const string& v) { bookNumber = v; }
    int           getCourse()         const { return course; }
    const string& getBookNumber()     const { return bookNumber; }
    const vector<string>& getSubjects() const { return subjects; }
    const vector<double>& getGrades()   const { return grades; }

    
    void addGrade(const string& subject, double grade) {
        if (grade < 0 || grade > 100)
            throw invalid_argument("Оцінка поза межами 0–100");
        subjects.push_back(subject);
        grades.push_back(grade);
    }

    
    void setGrade(const string& subject, double grade) {
        for (size_t i = 0; i < subjects.size(); ++i)
            if (subjects[i] == subject) { grades[i] = grade; return; }
        throw runtime_error("Предмет не знайдено: " + subject);
    }

    
    void removeSubject(const string& subject) {
        for (size_t i = 0; i < subjects.size(); ++i) {
            if (subjects[i] == subject) {
                subjects.erase(subjects.begin() + i);
                grades.erase(grades.begin() + i);
                return;
            }
        }
        throw runtime_error("Предмет не знайдено: " + subject);
    }

    
    void clearGrades() { subjects.clear(); grades.clear(); }

    
    double getGrade(const string& subject) const {
        for (size_t i = 0; i < subjects.size(); ++i)
            if (subjects[i] == subject) return grades[i];
        throw runtime_error("Предмет не знайдено: " + subject);
    }

    
    double getRating() const {
        if (grades.empty()) return 0.0;
        double sum = 0;
        for (double g : grades) sum += g;
        return sum / static_cast<double>(grades.size());
    }

    
    bool hasFailedSubjects() const {
        for (double g : grades)
            if (g < 60.0) return true;
        return false;
    }

   
    string getUDCDisplay() const override {
        return "[ЗАЛІКОВА КНИЖКА] УДК: " + udc + " | № " + bookNumber;
    }

   
    friend istream& operator>>(istream& in, GradeBook& gb) {
        in >> static_cast<Book&>(gb);   // читаємо базову частину
        cout << "  Курс           : "; in >> gb.course; in.ignore();
        cout << "  Номер книжки   : "; getline(in, gb.bookNumber);
        int n = 0;
        cout << "  Кількість предметів: "; in >> n; in.ignore();
        gb.subjects.clear(); gb.grades.clear();
        for (int i = 0; i < n; ++i) {
            string subj; double gr;
            cout << "    Предмет " << i + 1 << "  : "; getline(in, subj);
            cout << "    Оцінка        : "; in >> gr; in.ignore();
            gb.addGrade(subj, gr);
        }
        return in;
    }

    friend ostream& operator<<(ostream& out, const GradeBook& gb) {
        out << static_cast<const Book&>(gb);   // виводимо базову частину
        out << "  Курс           : " << gb.course << "\n"
            << "  Номер книжки   : " << gb.bookNumber << "\n"
            << "  Рейтинг        : " << fixed << setprecision(2)
            << gb.getRating() << "\n";
        if (!gb.subjects.empty()) {
            out << "  Предмети й оцінки:\n";
            for (size_t i = 0; i < gb.subjects.size(); ++i) {
                out << "    " << left << setw(25) << gb.subjects[i]
                    << ": " << gb.grades[i];
                if (gb.grades[i] < 60) out << "  (!) повторне вивчення";
                out << "\n";
            }
        }
        return out;
    }

    
    void writeBinary(ofstream& ofs) const {
        Book::writeBinary(ofs);
        ofs.write(reinterpret_cast<const char*>(&course), sizeof(course));
        auto writeStr = [&](const string& s) {
            size_t len = s.size();
            ofs.write(reinterpret_cast<const char*>(&len), sizeof(len));
            ofs.write(s.data(), static_cast<streamsize>(len));
            };
        writeStr(bookNumber);
        size_t cnt = subjects.size();
        ofs.write(reinterpret_cast<const char*>(&cnt), sizeof(cnt));
        for (size_t i = 0; i < cnt; ++i) {
            writeStr(subjects[i]);
            ofs.write(reinterpret_cast<const char*>(&grades[i]), sizeof(double));
        }
    }

    void readBinary(ifstream& ifs) {
        Book::readBinary(ifs);
        ifs.read(reinterpret_cast<char*>(&course), sizeof(course));
        auto readStr = [&](string& s) {
            size_t len = 0;
            ifs.read(reinterpret_cast<char*>(&len), sizeof(len));
            s.resize(len);
            ifs.read(&s[0], static_cast<streamsize>(len));
            };
        readStr(bookNumber);
        size_t cnt = 0;
        ifs.read(reinterpret_cast<char*>(&cnt), sizeof(cnt));
        subjects.resize(cnt); grades.resize(cnt);
        for (size_t i = 0; i < cnt; ++i) {
            readStr(subjects[i]);
            ifs.read(reinterpret_cast<char*>(&grades[i]), sizeof(double));
        }
    }
};