#pragma once


#pragma once
#include <iostream>
#include <fstream>
#include <string>

using namespace std;

class Book {
protected:
 
    string udc;        // Універсальний десятковий класифікатор (УДК)
    string author;     // Автор книги
    string title;      // Назва книги
    string publisher;  // Видавництво
    int    year;       // Рік видання

public:
    
    Book(const string& udc_ = "",
        const string& author_ = "",
        const string& title_ = "",
        const string& pub_ = "",
        int   year_ = 0)
        : udc(udc_), author(author_), title(title_),
        publisher(pub_), year(year_) {}

 
    Book(const Book& other)
        : udc(other.udc), author(other.author), title(other.title),
        publisher(other.publisher), year(other.year) {}

  
    Book(Book&& other) noexcept
        : udc(move(other.udc)), author(move(other.author)),
        title(move(other.title)), publisher(move(other.publisher)),
        year(other.year) {
        other.year = 0;  
    }

    /
    virtual ~Book() = default;

    Book& operator=(const Book& other) {
        if (this != &other) {          
            udc = other.udc;
            author = other.author;
            title = other.title;
            publisher = other.publisher;
            year = other.year;
        }
        return *this;                   
    }

    // Оператор присвоєння (переміщення)
    Book& operator=(Book&& other) noexcept {
        if (this != &other) {
            udc = move(other.udc);
            author = move(other.author);
            title = move(other.title);
            publisher = move(other.publisher);
            year = other.year;
            other.year = 0;
        }
        return *this;
    }

   
    void operator()(const string& udc_, const string& author_,
        const string& title_, const string& pub_, int year_) {
        udc = udc_; author = author_; title = title_;
        publisher = pub_; year = year_;
    }

    
    void setUDC(const string& v) { udc = v; }
    void setAuthor(const string& v) { author = v; }
    void setTitle(const string& v) { title = v; }
    void setPublisher(const string& v) { publisher = v; }
    void setYear(int v) { year = v; }

    const string& getUDC()       const { return udc; }
    const string& getAuthor()    const { return author; }
    const string& getTitle()     const { return title; }
    const string& getPublisher() const { return publisher; }
    int           getYear()      const { return year; }

   
    bool matchesUDC(const string& q)    const { return udc == q; }
    bool matchesAuthor(const string& q) const { return author == q; }
    bool matchesTitle(const string& q)  const { return title == q; }
    bool matchesYear(int y)             const { return year == y; }

   
    virtual string getUDCDisplay() const {
        return "[КНИГА] УДК: " + udc;
    }

   
    friend istream& operator>>(istream& in, Book& b) {
        cout << "  УДК         : "; getline(in, b.udc);
        cout << "  Автор       : "; getline(in, b.author);
        cout << "  Назва       : "; getline(in, b.title);
        cout << "  Видавництво : "; getline(in, b.publisher);
        cout << "  Рік         : "; in >> b.year; in.ignore();
        return in;
    }

   
    friend ostream& operator<<(ostream& out, const Book& b) {
        out << "  УДК         : " << b.udc << "\n"
            << "  Автор       : " << b.author << "\n"
            << "  Назва       : " << b.title << "\n"
            << "  Видавництво : " << b.publisher << "\n"
            << "  Рік         : " << b.year << "\n";
        return out;
    }

   
    void writeBinary(ofstream& ofs) const {
        auto writeStr = [&](const string& s) {
            size_t len = s.size();
            ofs.write(reinterpret_cast<const char*>(&len), sizeof(len));
            ofs.write(s.data(), static_cast<streamsize>(len));
            };
        writeStr(udc); writeStr(author); writeStr(title); writeStr(publisher);
        ofs.write(reinterpret_cast<const char*>(&year), sizeof(year));
    }

    void readBinary(ifstream& ifs) {
        auto readStr = [&](string& s) {
            size_t len = 0;
            ifs.read(reinterpret_cast<char*>(&len), sizeof(len));
            s.resize(len);
            ifs.read(&s[0], static_cast<streamsize>(len));
            };
        readStr(udc); readStr(author); readStr(title); readStr(publisher);
        ifs.read(reinterpret_cast<char*>(&year), sizeof(year));
    }
};