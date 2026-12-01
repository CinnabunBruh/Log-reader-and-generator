// reader.cpp
// Програма читає log.txt, розбирає кожен рядок на частини
// і дозволяє відсортувати записи за time, level або message.
//
// Формат рядка у файлі:  2026-11-15 12:30:45 | INFO | Server started

#include <iostream>
#include <fstream>    // ifstream - читання з файлу
#include <string>
#include <vector>
#include <algorithm>  // sort
#define NOMINMAX      // щоб windows.h не ламав std::min / std::max
#include <windows.h>  // SetConsoleOutputCP - налаштування кодування консолі Windows

using namespace std;

// Один запис логу. struct - це "коробка", що зберігає кілька значень разом.
struct LogEntry {
    string time;     // "2026-11-15 12:30:45"
    string level;    // "INFO", "ERROR", ...
    string message;  // "Server started"
};

// Прибирає пробіли, табуляції та символ повернення каретки на початку і в кінці рядка.
string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r");  // перший "не пробіл"
    if (start == string::npos) {
        return "";  // у рядку тільки пробіли або він порожній
    }
    size_t end = s.find_last_not_of(" \t\r");     // останній "не пробіл"
    return s.substr(start, end - start + 1);      // (звідки, скільки символів)
}

// Розбирає один рядок файлу на LogEntry.
// Якщо рядок не схожий на лог, поля залишаються порожніми.
LogEntry parseLine(const string& line) {
    LogEntry entry;

    size_t first = line.find('|');  // позиція першої риски
    if (first == string::npos) {
        return entry;
    }
    size_t second = line.find('|', first + 1);  // шукаємо вже після першої
    if (second == string::npos) {
        return entry;
    }

    entry.time = trim(line.substr(0, first));
    entry.level = trim(line.substr(first + 1, second - first - 1));
    entry.message = trim(line.substr(second + 1));  // до кінця рядка
    return entry;
}

// Читає весь файл і повертає вектор записів.
vector<LogEntry> readFile(const string& filename) {
    vector<LogEntry> entries;
    ifstream file(filename);
    if (!file.is_open()) {
        cout << "Не вдалося відкрити " << filename << "\n";
        return entries;  // порожній вектор
    }

    string line;
    while (getline(file, line)) {  // false, коли рядки закінчились
        LogEntry entry = parseLine(line);
        if (entry.time.empty()) {
            continue;  // порожній або зіпсований рядок пропускаємо
        }
        entries.push_back(entry);
    }

    return entries;
}

// Виводить записи на екран.
void printEntries(const vector<LogEntry>& entries) {
    // const & - не копіюємо запис і не змінюємо його
    for (const LogEntry& e : entries) {
        cout << e.time << " | " << e.level << " | " << e.message << '\n';
    }
}

// Сортування. Приклад як сортувати за часом - решту зроби за аналогією.
void sortByTime(vector<LogEntry>& entries) {
    // sort приймає початок, кінець і "порівнювач" - функцію, що відповідає
    // на питання "чи a має стояти перед b?". Тут це лямбда: [](...) { ... }
    sort(entries.begin(), entries.end(),
         [](const LogEntry& a, const LogEntry& b) {
             return a.time < b.time;  // формат YYYY-MM-DD... сортується як звичайний текст
         });
}

// Перетворює рівень на число: чим менше число, тим важливіший запис.
int levelRank(const string& level) {
    if (level == "ERROR") return 0;
    if (level == "WARNING") return 1;
    if (level == "INFO") return 2;
    if (level == "DEBUG") return 3;
    return 4;  // невідомий рівень - в самий кінець
}

// stable_sort - як sort, але однакові елементи зберігають свій порядок.
void sortByLevel(vector<LogEntry>& entries) {
    stable_sort(entries.begin(), entries.end(),
                [](const LogEntry& a, const LogEntry& b) {
                    return levelRank(a.level) < levelRank(b.level);
                });
}

void sortByMessage(vector<LogEntry>& entries) {
    stable_sort(entries.begin(), entries.end(),
                [](const LogEntry& a, const LogEntry& b) {
                    return a.message < b.message;  // за алфавітом
                });
}

int main() {
    // Кирилиця в консолі: вмикаємо UTF-8 для виводу і вводу.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    vector<LogEntry> entries = readFile("log.txt");
    cout << "Прочитано записів: " << entries.size() << "\n";

    // Просте меню. Повторюється, поки користувач не обере 0.
    int choice = -1;
    while (choice != 0) {
        cout << "\n1 - сортувати за time\n"
             << "2 - сортувати за level\n"
             << "3 - сортувати за message\n"
             << "4 - показати як є\n"
             << "0 - вихід\n"
             << "Ваш вибір: ";
        // Якщо ввели не число (наприклад, букву), cin "ламається",
        // і без цієї перевірки меню крутилося б без зупинки.
        if (!(cin >> choice)) {
            break;
        }

        // break всередині switch виходить лише зі switch, а не з while
        switch (choice) {
            case 1:
                sortByTime(entries);
                printEntries(entries);
                break;
            case 2:
                sortByLevel(entries);
                printEntries(entries);
                break;
            case 3:
                sortByMessage(entries);
                printEntries(entries);
                break;
            case 4:
                entries = readFile("log.txt");  // перечитуємо - початковий порядок
                printEntries(entries);
                break;
            case 0:
                break;
            default:
                cout << "Немає такого пункту\n";
        }
    }

    return 0;
}

// Ідеї для розвитку:
//  - фільтр: показати лише рядки з певним level (ERROR)
//  - пошук за підрядком у message (message.find("text"))
//  - сортування за спаданням (a.time > b.time)
//  - читати ім'я файлу з аргументів main(int argc, char* argv[])
