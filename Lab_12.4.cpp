#include <iostream>
#include <fstream>
#include <string>
#include <limits>

using namespace std;

struct Train {
    string destination;
    string type;
    int hours;
    int minutes;
};

// ---------------- Ввід без помилок ----------------

int inputIntInRange(int low, int high, const string& msg) {
    int x;
    while (true) {
        cout << msg;
        if (cin >> x && x >= low && x <= high) return x;

        cout << "Помилка! Введіть число від " << low << " до " << high << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<std::streamsize>::max(), '\n');
    }
}

string inputString(const string& msg) {
    cout << msg;
    string s;
    cin.ignore(numeric_limits<std::streamsize>::max(), '\n');
    getline(cin, s);
    return s;
}

// ---------------- Дії з файлом ----------------

void addRecord(fstream& file) {
    Train t;

    t.destination = inputString("Введіть пункт призначення: ");
    t.type = inputString("Тип (звичайний / підвищеного комфорту / експрес): ");
    t.hours = inputIntInRange(0, 23, "Година (0-23): ");
    t.minutes = inputIntInRange(0, 59, "Хвилина (0-59): ");

    file.clear();
    file.seekp(0, ios::end);
    file.write((char*)&t, sizeof(Train));

    cout << "Запис додано!\n";
}

int countRecords(fstream& file) {
    file.clear();
    file.seekg(0, ios::end);
    return file.tellg() / sizeof(Train);
}

void deleteRecord(fstream& file) {
    int n = countRecords(file);
    if (n == 0) {
        cout << "Файл порожній.\n";
        return;
    }

    int index = inputIntInRange(1, n, "Номер запису для видалення: ") - 1;

    fstream temp("temp.bin", ios::binary | ios::out | ios::trunc);
    file.clear();
    file.seekg(0);

    Train t;
    for (int i = 0; i < n; i++) {
        file.read((char*)&t, sizeof(Train));
        if (i != index)
            temp.write((char*)&t, sizeof(Train));
    }

    file.close();
    temp.close();

    remove("trains.bin");
    rename("temp.bin", "trains.bin");

    file.open("trains.bin", ios::binary | ios::in | ios::out);

    cout << "Запис видалено.\n";
}

void editRecord(fstream& file) {
    int n = countRecords(file);
    if (n == 0) {
        cout << "Файл порожній.\n";
        return;
    }

    int index = inputIntInRange(1, n, "Номер запису для редагування: ") - 1;

    file.clear();
    file.seekg(index * sizeof(Train));

    Train t;
    file.read((char*)&t, sizeof(Train));

    cout << "Старі дані:\n";
    cout << "Пункт: " << t.destination << "\nТип: " << t.type
         << "\nЧас: " << t.hours << ":" << t.minutes << endl;

    cout << "\nВведіть нові дані:\n";
    t.destination = inputString("Пункт призначення: ");
    t.type = inputString("Тип: ");
    t.hours = inputIntInRange(0, 23, "Година (0-23): ");
    t.minutes = inputIntInRange(0, 59, "Хвилина (0-59): ");

    file.clear();
    file.seekp(index * sizeof(Train));
    file.write((char*)&t, sizeof(Train));

    cout << "Запис оновлено!\n";
}

// ---------------- Сортування ----------------

bool comesEarlier(const Train& a, const Train& b) {
    if (a.hours != b.hours) return a.hours < b.hours;
    return a.minutes < b.minutes;
}

void sortFile(fstream& file, bool byDestination) {
    int n = countRecords(file);
    if (n < 2) {
        cout << "Недостатньо записів для сортування.\n";
        return;
    }

    for (int i = 0; i < n - 1; i++) {
        for (int j = i + 1; j < n; j++) {
            file.clear();
            file.seekg(i * sizeof(Train));
            Train a; file.read((char*)&a, sizeof(Train));

            file.seekg(j * sizeof(Train));
            Train b; file.read((char*)&b, sizeof(Train));

            bool needSwap = byDestination ? (a.destination > b.destination)
                                          : !comesEarlier(a, b);

            if (needSwap) {
                file.clear();
                file.seekp(i * sizeof(Train));
                file.write((char*)&b, sizeof(Train));

                file.seekp(j * sizeof(Train));
                file.write((char*)&a, sizeof(Train));
            }
        }
    }

    cout << "Сортування завершено!\n";
}

// ---------------- Виведення ----------------

void showTrainsAfter(fstream& file) {
    int h = inputIntInRange(0, 23, "Введіть годину: ");
    int m = inputIntInRange(0, 59, "Введіть хвилину: ");

    file.clear();
    file.seekg(0);

    Train t;
    cout << "\nПоїзди після " << h << ":" << m << ":\n";

    while (file.read((char*)&t, sizeof(Train))) {
        if (t.hours > h || (t.hours == h && t.minutes > m)) {
            cout << t.destination << " | " << t.type << " | ";
            cout << t.hours << ":" << (t.minutes < 10 ? "0" : "") 
                 << t.minutes << endl;
        }
    }
}

// ---------------- Меню ----------------

void menu(const string& filename) {
    fstream file(filename, ios::binary | ios::in | ios::out);

    if (!file) {
        file.open(filename, ios::binary | ios::out);
        file.close();
        file.open(filename, ios::binary | ios::in | ios::out);
    }

    int choice;
    do {
        cout << "\n=== М Е Н Ю ===\n";
        cout << "1. Додати запис\n";
        cout << "2. Видалити запис\n";
        cout << "3. Редагувати запис\n";
        cout << "4. Сортування за пунктом призначення\n";
        cout << "5. Сортування за часом\n";
        cout << "6. Поїзди після введеного часу\n";
        cout << "0. Вихід\n";

        choice = inputIntInRange(0, 6, "Ваш вибір: ");

        switch (choice) {
            case 1: addRecord(file); break;
            case 2: deleteRecord(file); break;
            case 3: editRecord(file); break;
            case 4: sortFile(file, true); break;
            case 5: sortFile(file, false); break;
            case 6: showTrainsAfter(file); break;
        }

    } while (choice != 0);

    file.close();
}

// ---------------- main ----------------

int main() {
    string fname;
    cout << "Введіть ім'я файлу: ";
    cin >> fname;

    menu(fname);
    return 0;
}
