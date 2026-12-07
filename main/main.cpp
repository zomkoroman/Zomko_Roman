#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX        
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>     
#include <io.h>          
#include <fcntl.h>       
#endif

#include "SemesterBook.h"
#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <limits>
#include <climits>
#include <iomanip>
#include <locale>
#include <codecvt>

using namespace std;

#ifdef _WIN32


class WinUnicodeStreambuf : public streambuf {
public:
    explicit WinUnicodeStreambuf(HANDLE h) : hConsole(h) {}

protected:
    
    int overflow(int c) override {
        if (c != EOF) {
            char ch = static_cast<char>(c);
            flushBuffer(&ch, 1);
        }
        return c;
    }

    streamsize xsputn(const char* s, streamsize n) override {
        flushBuffer(s, static_cast<int>(n));
        return n;
    }

private:
    HANDLE hConsole;

    void flushBuffer(const char* s, int n) {
        
        int wlen = MultiByteToWideChar(CP_UTF8, 0, s, n, nullptr, 0);
        if (wlen <= 0) return;
        wstring ws(wlen, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s, n, &ws[0], wlen);
        DWORD written = 0;
        WriteConsoleW(hConsole, ws.c_str(), static_cast<DWORD>(wlen), &written, nullptr);
    }
};


static WinUnicodeStreambuf* g_wbuf = nullptr;

#endif 

static void setupLocale() {
#ifdef _WIN32
    
    SetConsoleCP(CP_UTF8);

    
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE && hOut != nullptr) {
        
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode))
            SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

        
        g_wbuf = new WinUnicodeStreambuf(hOut);
        cout.rdbuf(g_wbuf);
    }

    
    setlocale(LC_ALL, ".UTF-8");
#else
    setlocale(LC_ALL, "");
#endif
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseMenu() {
    cout << "\n  Натисніть Enter для продовження...";
    if (cin.peek() == '\n') cin.ignore();
    cin.get();
}

void printHeader(const string& title) {
    cout << "\n╔══════════════════════════════════════════════════╗\n";
    cout << "║  " << left << setw(48) << title << "║\n";
    cout << "╚══════════════════════════════════════════════════╝\n";
}

void printSeparator() {
    cout << "──────────────────────────────────────────────────\n";
}

int readInt(const string& prompt, int minVal = INT_MIN, int maxVal = INT_MAX) {
    int val;
    while (true) {
        cout << prompt;
        if (cin >> val && val >= minVal && val <= maxVal) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return val;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "  !! Невірне значення. Спробуйте ще раз.\n";
    }
}

double readDouble(const string& prompt, double minVal = 0.0, double maxVal = 100.0) {
    double val;
    while (true) {
        cout << prompt;
        if (cin >> val && val >= minVal && val <= maxVal) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return val;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "  !! Невірне значення (" << minVal << "–" << maxVal << "). Спробуйте ще раз.\n";
    }
}

string readString(const string& prompt) {
    string s;
    cout << prompt;
    getline(cin, s);
    return s;
}

GradeBook inputGradeBook() {
    printHeader("Введення нового запису");
    GradeBook gb;

    gb.setUDC(readString("  УДК              : "));
    gb.setAuthor(readString("  ПІБ студента     : "));
    gb.setTitle(readString("  Назва книжки     : "));
    gb.setPublisher(readString("  Навчальний заклад: "));
    gb.setYear(readInt("  Рік              : ", 1900, 2100));
    gb.setBookNumber(readString("  Номер книжки     : "));
    gb.setCourse(readInt("  Курс (1–6)       : ", 1, 6));

    int n = readInt("  Кількість предметів (0–20): ", 0, 20);
    for (int i = 0; i < n; ++i) {
        printSeparator();
        string subj = readString("    Предмет " + to_string(i + 1) + "  : ");
        double gr = readDouble("    Оцінка (0–100) : ");
        try { gb.addGrade(subj, gr); }
        catch (const exception& e) { cout << "  !! " << e.what() << "\n"; --i; }
    }
    return gb;
}


void menuView(const SemesterBook& sb) {
    while (true) {
        printHeader("ПЕРЕГЛЯД ЗАПИСІВ");
        cout << "  1. Переглянути ВСІ записи\n"
            << "  2. Переглянути запис за індексом\n"
            << "  3. Переглянути за номером залікової книжки\n"
            << "  4. Переглянути тільки боржників\n"
            << "  5. Переглянути за курсом\n"
            << "  0. Назад\n";
        int ch = readInt("  Вибір: ", 0, 5);
        if (ch == 0) return;

        if (ch == 1) {
            printHeader("Всі записи");
            if (sb.empty()) { cout << "  (немає записів)\n"; }
            else {
                int idx = 1;
                for (const auto& gb : sb)
                    cout << "──── Запис #" << idx++ << " ────\n" << gb << "\n";
            }
        }
        else if (ch == 2) {
            if (sb.empty()) { cout << "  (немає записів)\n"; pauseMenu(); continue; }
            int i = readInt("  Індекс (1–" + to_string(sb.size()) + "): ", 1, (int)sb.size());
            cout << "\n" << sb[i - 1];
        }
        else if (ch == 3) {
            string num = readString("  Номер залікової книжки: ");
            int idx = sb.findByNumber(num);
            if (idx < 0) cout << "  !! Запис не знайдено.\n";
            else         cout << "\n" << sb[idx];
        }
        else if (ch == 4) {
            auto failed = sb.getFailedStudents();
            if (failed.empty()) cout << "  Боржників немає!\n";
            else {
                printHeader("Студенти на повторне вивчення");
                for (const auto& gb : failed)
                    cout << "  " << gb.getBookNumber() << " | "
                    << gb.getAuthor() << " | Рейтинг: "
                    << fixed << setprecision(2) << gb.getRating() << "\n";
            }
        }
        else if (ch == 5) {
            int course = readInt("  Курс (1–6): ", 1, 6);
            auto indices = sb.findByCourse(course);
            if (indices.empty()) cout << "  Записів для " << course << " курсу не знайдено.\n";
            else for (int i : indices) cout << "\n" << sb[i];
        }
        pauseMenu();
    }
}

void menuEdit(SemesterBook& sb) {
    if (sb.empty()) { cout << "  (немає записів)\n"; return; }
    int idx = readInt("  Індекс (1–" + to_string(sb.size()) + "): ", 1, (int)sb.size());
    GradeBook& gb = sb[idx - 1];

    while (true) {
        printHeader("РЕДАГУВАННЯ ЗАПИСУ #" + to_string(idx));
        cout << gb << "\n"
            << "  1.  Змінити УДК\n"
            << "  2.  Змінити ПІБ студента\n"
            << "  3.  Змінити назву книжки\n"
            << "  4.  Змінити навч. заклад\n"
            << "  5.  Змінити рік\n"
            << "  6.  Змінити номер книжки\n"
            << "  7.  Змінити курс\n"
            << "  8.  Додати предмет / оцінку\n"
            << "  9.  Змінити оцінку з предмету\n"
            << "  10. Видалити предмет\n"
            << "  0.  Назад\n";
        int ch = readInt("  Вибір: ", 0, 10);
        if (ch == 0) return;

        if (ch == 1)  gb.setUDC(readString("  Новий УДК: "));
        else if (ch == 2)  gb.setAuthor(readString("  Нове ПІБ: "));
        else if (ch == 3)  gb.setTitle(readString("  Нова назва: "));
        else if (ch == 4)  gb.setPublisher(readString("  Новий заклад: "));
        else if (ch == 5)  gb.setYear(readInt("  Новий рік: ", 1900, 2100));
        else if (ch == 6)  gb.setBookNumber(readString("  Новий номер: "));
        else if (ch == 7)  gb.setCourse(readInt("  Новий курс (1–6): ", 1, 6));
        else if (ch == 8) {
            string subj = readString("  Предмет: ");
            double gr = readDouble("  Оцінка (0–100): ");
            try { gb.addGrade(subj, gr); cout << "  Додано.\n"; }
            catch (const exception& e) { cout << "  !! " << e.what() << "\n"; }
        }
        else if (ch == 9) {
            string subj = readString("  Предмет: ");
            double gr = readDouble("  Нова оцінка (0–100): ");
            try { gb.setGrade(subj, gr); cout << "  Оновлено.\n"; }
            catch (const exception& e) { cout << "  !! " << e.what() << "\n"; }
        }
        else if (ch == 10) {
            string subj = readString("  Предмет для видалення: ");
            try { gb.removeSubject(subj); cout << "  Видалено.\n"; }
            catch (const exception& e) { cout << "  !! " << e.what() << "\n"; }
        }
    }
}


void menuSearch(const SemesterBook& sb) {
    printHeader("ПОШУК");
    cout << "  1. За ПІБ студента\n"
        << "  2. За курсом\n"
        << "  3. За номером книжки\n"
        << "  0. Назад\n";
    int ch = readInt("  Вибір: ", 0, 3);

    if (ch == 1) {
        auto idxs = sb.findByAuthor(readString("  ПІБ: "));
        if (idxs.empty()) cout << "  Не знайдено.\n";
        else for (int i : idxs) cout << "\n" << sb[i];
    }
    else if (ch == 2) {
        auto idxs = sb.findByCourse(readInt("  Курс (1–6): ", 1, 6));
        if (idxs.empty()) cout << "  Не знайдено.\n";
        else for (int i : idxs) cout << "\n" << sb[i];
    }
    else if (ch == 3) {
        int i = sb.findByNumber(readString("  Номер: "));
        if (i < 0) cout << "  Не знайдено.\n";
        else       cout << "\n" << sb[i];
    }
    pauseMenu();
}


void menuFiles(SemesterBook& sb) {
    printHeader("ФАЙЛИ");
    cout << "  1. Зберегти в бінарний файл (books.dat)\n"
        << "  2. Завантажити з бінарного файлу (books.dat)\n"
        << "  3. Зберегти в текстовий файл (books.txt)\n"
        << "  4. Зберегти з довільним ім'ям\n"
        << "  5. Завантажити з довільного файлу\n"
        << "  0. Назад\n";
    int ch = readInt("  Вибір: ", 0, 5);
    try {
        if (ch == 1) { sb.saveToFile("books.dat");   cout << "  Збережено в books.dat\n"; }
        else if (ch == 2) { sb.loadFromFile("books.dat"); cout << "  Завантажено (" << sb.size() << " записів)\n"; }
        else if (ch == 3) { sb.saveToTextFile("books.txt"); cout << "  Збережено в books.txt\n"; }
        else if (ch == 4) { string f = readString("  Ім'я: "); sb.saveToFile(f); cout << "  Збережено.\n"; }
        else if (ch == 5) { string f = readString("  Ім'я: "); sb.loadFromFile(f); cout << "  Завантажено.\n"; }
    }
    catch (const exception& e) { cout << "  !! " << e.what() << "\n"; }
    pauseMenu();
}
void menuPolymorphism(const SemesterBook& sb) {
    printHeader("ПОЛІМОРФНИЙ КЛАСТЕР (пізнє зв'язування)");
    Book baseBook("02", "Кнут Д.", "Мистецтво програмування", "Вільямс", 2011);
    vector<const Book*> cluster;
    cluster.push_back(&baseBook);
    for (size_t i = 0; i < sb.size(); ++i)
        cluster.push_back(&sb[i]);
    for (const auto* ptr : cluster)
        cout << "  " << ptr->getUDCDisplay() << "\n";
    cout << "\n  ВИСНОВОК: вказівник Book* — викликається правильна\n"
        << "  версія методу завдяки vtable (пізнє зв'язування).\n";
    pauseMenu();
}

void fillTestData(SemesterBook& sb) {
    sb = SemesterBook();
    GradeBook gb1("015.3", "Іванов Іван", "Залікова книжка", "КПІ", 2024, 3, "КН-2024-001");
    gb1.addGrade("Математика", 92.0); gb1.addGrade("Програмування", 85.0);
    gb1.addGrade("Фізика", 78.0);     gb1.addGrade("Бази даних", 55.0);
    sb.add(gb1);

    GradeBook gb2("015.3", "Петренко Петро", "Залікова книжка", "КПІ", 2024, 3, "КН-2024-002");
    gb2.addGrade("Математика", 88.0); gb2.addGrade("Програмування", 91.0);
    gb2.addGrade("Фізика", 80.0);     gb2.addGrade("Бази даних", 76.0);
    sb.add(gb2);

    GradeBook gb3("015.3", "Сидоренко Олена", "Залікова книжка", "КПІ", 2024, 2, "КН-2024-003");
    gb3.addGrade("Вища математика", 45.0); gb3.addGrade("Хімія", 52.0);
    gb3.addGrade("Фізика", 90.0);
    sb.add(gb3);

    GradeBook gb4("015.3", "Коваль Марія", "Залікова книжка", "КПІ", 2024, 1, "КН-2024-004");
    gb4.addGrade("Лінійна алгебра", 95.0); gb4.addGrade("Інформатика", 98.0);
    gb4.addGrade("Українська мова", 87.0);
    sb.add(gb4);

    cout << "  Завантажено 4 тестових записи.\n";
}

void mainMenu(SemesterBook& sb) {
    while (true) {
        printHeader("СЕМЕСТРОВА КНИГА -- Варіант 14");
        cout << "  Записів у базі: " << sb.size() << "\n\n"
            << "  1. Додати запис\n"
            << "  2. Переглянути записи\n"
            << "  3. Редагувати запис\n"
            << "  4. Видалити запис\n"
            << "  5. Пошук\n"
            << "  6. Файли (зберегти / завантажити)\n"
            << "  7. Поліморфний кластер (демо)\n"
            << "  8. Завантажити тестові дані\n"
            << "  0. Вийти\n";
        int ch = readInt("  Вибір: ", 0, 8);

        if (ch == 0) { cout << "\n  До побачення!\n\n"; break; }
        else if (ch == 1) {
            sb.add(inputGradeBook());
            cout << "  [OK] Запис додано! Всього: " << sb.size() << "\n";
            pauseMenu();
        }
        else if (ch == 2) menuView(sb);
        else if (ch == 3) {
            if (sb.empty()) { cout << "  (немає записів)\n"; pauseMenu(); continue; }
            menuEdit(sb);
        }
        else if (ch == 4) {
            if (sb.empty()) { cout << "  (немає записів)\n"; pauseMenu(); continue; }
            printHeader("ВИДАЛЕННЯ ЗАПИСУ");
            cout << "  1. За індексом\n  2. За номером книжки\n  0. Скасувати\n";
            int sub = readInt("  Вибір: ", 0, 2);
            if (sub == 1) {
                int i = readInt("  Індекс (1–" + to_string(sb.size()) + "): ", 1, (int)sb.size());
                sb.remove(i - 1); cout << "  [OK] Видалено!\n";
            }
            else if (sub == 2) {
                string num = readString("  Номер книжки: ");
                cout << (sb.removeByNumber(num) ? "  [OK] Видалено!\n" : "  !! Не знайдено.\n");
            }
            pauseMenu();
        }
        else if (ch == 5) menuSearch(sb);
        else if (ch == 6) menuFiles(sb);
        else if (ch == 7) menuPolymorphism(sb);
        else if (ch == 8) { fillTestData(sb); pauseMenu(); }
    }
}

int main() {
    setupLocale();  

    SemesterBook sb;
    try {
        sb.loadFromFile("books.dat");
        cout << "  Завантажено " << sb.size() << " записів з books.dat\n";
    }
    catch (...) {
        cout << "  Нова база даних (books.dat не знайдено)\n";
    }

    mainMenu(sb);

    try {
        sb.saveToFile("books.dat");
        cout << "  Дані збережено в books.dat\n";
    }
    catch (const exception& e) {
        cerr << "  !! Помилка збереження: " << e.what() << "\n";
    }

#ifdef _WIN32
    delete g_wbuf;   
#endif
    return 0;
}