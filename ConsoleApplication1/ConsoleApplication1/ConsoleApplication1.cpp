#include <locale>     // для локали
#include <io.h>       // для _setmode
#include <fcntl.h>    // для _O_U16TEXT
#include <iostream>                 // Подключаем библиотеку для ввода и вывода
#include <vector>                   // Подключаем контейнер vector
#include <thread>                   // Подключаем работу с потоками
#include <chrono>                   // Подключаем работу со временем
#include <cstdlib>                  // Подключаем rand и srand
#include <ctime>                    // Подключаем time
#include <windows.h>                // Подключаем Windows API

using namespace std;                // Используем стандартное пространство имён

// ================= СЛУЖЕБНЫЙ КЛАСС =================
class ConsoleUtils {                // Класс для работы с консолью
public:
    static void initConsole() {
        SetConsoleCP(65001);                    // UTF-8 ввод
        SetConsoleOutputCP(65001);              // UTF-8 вывод
        _setmode(_fileno(stdout), _O_U16TEXT);  // wide-вывод
        _setmode(_fileno(stdin), _O_U16TEXT);   // wide-ввод
        setlocale(LC_ALL, "");                  // локаль Windows
    }


    static void setCursor(int x, int y) {        // Метод установки курсора
        COORD pos;                               // Создаём структуру координат
        pos.X = x;                               // Устанавливаем X
        pos.Y = y;                               // Устанавливаем Y
        SetConsoleCursorPosition(               // Перемещаем курсор
            GetStdHandle(STD_OUTPUT_HANDLE),    // Получаем дескриптор консоли
            pos);                               // Передаём координаты
    }

    static void setColor(int color) {            // Метод установки цвета текста
        SetConsoleTextAttribute(                // Устанавливаем атрибуты текста
            GetStdHandle(STD_OUTPUT_HANDLE),    // Дескриптор консоли
            color);                             // Цвет
    }

    static void clear() {                        // Метод очистки экрана
        system("cls");                          // Очищаем консоль
    }

    static int randomColor() {                  // Метод генерации случайного цвета
        return 1 + rand() % 15;                 // Возвращаем цвет от 1 до 15
    }
};

// ================= КЛАСС СИМВОЛА =================
class MatrixSymbol {                             // Класс одного символа
    char ch;                                     // Символ
    int color;                                   // Цвет символа

public:
    MatrixSymbol(bool epilepsy) {               // Конструктор
        ch = 33 + rand() % 94;                  // Генерируем печатный ASCII-символ
        color = epilepsy                        // Если эпилепсия включена
            ? ConsoleUtils::randomColor()       // Случайный цвет
            : 2;                                // Иначе зелёный цвет
    }

    void draw(int x, int y) const {             // Метод отрисовки символа
        ConsoleUtils::setCursor(x, y);          // Перемещаем курсор
        ConsoleUtils::setColor(color);          // Устанавливаем цвет
        wcout << ch;                             // Выводим символ
    }

    static void erase(int x, int y) {           // Метод стирания символа
        ConsoleUtils::setCursor(x, y);          // Перемещаем курсор
        wcout << ' ';                            // Затираем пробелом
    }
};

// ================= КЛАСС ЛИНИИ =================
class MatrixLine {                               // Класс линии
    vector<MatrixSymbol> symbols;               // Вектор символов линии
    int length;                                 // Длина линии
    int y;                                      // Вертикальная позиция
    bool epilepsy;                              // Флаг эпилепсии

public:
    MatrixLine(int len, bool epi, int row)      // Конструктор
        : length(len), epilepsy(epi), y(row) {
    } // Инициализация полей

    void crawl(int speed) {                     // Метод движения линии
        const int width = 80;                   // Ширина консоли

        for (int x = 0; x < width + length; x++) { // Движение по горизонтали
            if ((int)symbols.size() < length) {  // Если линия не полной длины
                symbols.emplace_back(epilepsy); // Добавляем новый символ
            }

            for (size_t i = 0; i < symbols.size(); i++) { // Проходим по символам
                int drawX = x - symbols.size() + i;       // Вычисляем позицию
                if (drawX >= 0 && drawX < width) {       // Проверяем границы
                    symbols[i].draw(drawX, y);           // Рисуем символ
                }
            }

            if (x - length >= 0) {                     // Если хвост вышел за экран
                MatrixSymbol::erase(x - length, y);   // Стираем хвост
            }

            this_thread::sleep_for(                   // Пауза между шагами
                chrono::milliseconds(1000 / speed)); // Задержка по скорости
        }
    }
};

// ================= МЕНЕДЖЕР ПРИЛОЖЕНИЯ =================
class ApplicationManager {                       // Класс управления программой
    int speed;                                   // Скорость линий
    int length;                                  // Длина линий
    bool epilepsy;                               // Режим эпилепсии

public:
    ApplicationManager()                         // Конструктор
        : speed(0), length(0), epilepsy(false) {
    }// Инициализация

    void dialogInput() {
        do {
            wcout << L"Введите скорость линий (1-30): ";
            wcin >> speed;
        } while (speed < 1 || speed > 30);

        do {
            wcout << L"Введите длину линии (1-30): ";
            wcin >> length;
        } while (length < 1 || length > 30);

        wchar_t c;
        do {
            wcout << L"Включить эпилепсию? (Y/N): ";
            wcin >> c;
        } while (c != L'Y' && c != L'y' && c != L'N' && c != L'n');

        epilepsy = (c == L'Y' || c == L'y');
    }


    void run() {                                    // Метод запуска программы
        ConsoleUtils::initConsole();                // Инициализация консоли
        ConsoleUtils::clear();                      // Очистка экрана
        srand((unsigned)time(nullptr));             // Инициализация генератора

        dialogInput();                              // Ввод параметров

        while (true) {                              // Бесконечный цикл
            int row = rand() % 20;                  // Случайная строка
            MatrixLine line(length, epilepsy, row); // Создаём линию
            line.crawl(speed);                       // Запускаем движение
        }
    }
};

// ================= MAIN =================
int main() {                                     // Главная функция
    ApplicationManager app;                       // Создаём менеджер
    app.run();                                    // Запускаем программу
    return 0;                                    // Завершаем программу
}
