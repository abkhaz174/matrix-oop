#include <iostream>     // Подключаем ввод и вывод (wcout, wcin)
#include <vector>       // Подключаем контейнер vector
#include <windows.h>    // Подключаем Windows API (консоль, время)
#include <ctime>        // Подключаем работу со временем
#include <cstdlib>      // Подключаем rand и srand
#include <io.h>         // Подключаем _setmode
#include <fcntl.h>      // Подключаем флаги _O_U16TEXT
#include <locale>       // Подключаем локали
#include <algorithm>    // Подключаем sort и remove_if

using namespace std;    // Используем стандартное пространство имён

// ================= СЛУЖЕБНЫЙ КЛАСС =================
class ConsoleUtils {
public:
    static void init() {                                // Метод инициализации консоли
        SetConsoleCP(65001);                            // Устанавливаем UTF-8 для ввода
        SetConsoleOutputCP(65001);                      // Устанавливаем UTF-8 для вывода
        _setmode(_fileno(stdout), _O_U16TEXT);          // Переключаем stdout в wide-режим
        _setmode(_fileno(stdin), _O_U16TEXT);           // Переключаем stdin в wide-режим
        setlocale(LC_ALL, "");                          // Устанавливаем локаль Windows
        system("cls");                                  // Очищаем консоль
    }

    static void setCursor(int x, int y) {               // Метод установки позиции курсора
        COORD pos{ (SHORT)x, (SHORT)y };                // Создаём координаты курсора
        SetConsoleCursorPosition(                       // Перемещаем курсор
            GetStdHandle(STD_OUTPUT_HANDLE),             // Получаем дескриптор консоли
            pos);                                       // Передаём координаты
    }

    static void setColor(int color) {                   // Метод установки цвета текста
        SetConsoleTextAttribute(                        // Устанавливаем атрибуты текста
            GetStdHandle(STD_OUTPUT_HANDLE),             // Получаем дескриптор консоли
            color);                                     // Передаём цвет
    }

    static int randomColor() {                          // Метод генерации случайного цвета
        return 1 + rand() % 15;                         // Возвращаем цвет от 1 до 15
    }
};

// ================= КЛАСС СИМВОЛА =================
class MatrixSymbol {
    wchar_t ch;                                         // Символ линии
    int color;                                          // Цвет символа

public:
    MatrixSymbol(bool epilepsy) {                       // Конструктор символа
        ch = 33 + rand() % 94;                          // Генерируем печатный ASCII-символ
        color = epilepsy                                // Если включён режим эпилепсии
            ? ConsoleUtils::randomColor()               // Назначаем случайный цвет
            : 2;                                        // Иначе используем зелёный цвет
    }

    void draw(int x, int y) const {                     // Метод отрисовки символа
        ConsoleUtils::setCursor(x, y);                  // Устанавливаем позицию курсора
        ConsoleUtils::setColor(color);                  // Устанавливаем цвет текста
        wcout << ch;                                    // Выводим символ
    }

    static void erase(int x, int y) {                   // Метод стирания символа
        ConsoleUtils::setCursor(x, y);                  // Перемещаем курсор
        wcout << L' ';                                  // Затираем символ пробелом
    }
};

// ================= КЛАСС ЛИНИИ =================
class MatrixLine {
    vector<MatrixSymbol> symbols;                       // Вектор символов линии
    int length;                                         // Длина линии
    int y;                                              // Вертикальная позиция
    int x;                                              // Текущая горизонтальная позиция
    int speed;                                          // Скорость движения линии
    bool epilepsy;                                      // Флаг эпилепсии
    DWORD lastMove;                                     // Время последнего шага
    bool active;                                        // Флаг активности линии

public:
    MatrixLine(int len, int row, int spd, bool epi)     // Конструктор линии
        : length(len),                                  // Инициализируем длину
        y(row),                                       // Инициализируем строку
        speed(spd),                                   // Инициализируем скорость
        epilepsy(epi),                                // Инициализируем режим эпилепсии
        x(-len),                                      // Начинаем за левой границей экрана
        active(true),                                 // Линия активна
        lastMove(GetTickCount()) {
    }                   // Запоминаем текущее время

    bool isActive() const {                             // Метод проверки активности
        return active;                                  // Возвращаем флаг активности
    }

    void update() {                                     // Метод обновления линии
        DWORD now = GetTickCount();                     // Получаем текущее время

        if (now - lastMove < 1000 / speed)              // Проверяем, пора ли двигаться
            return;                                     // Если нет — выходим

        lastMove = now;                                 // Обновляем время последнего шага

        if ((int)symbols.size() < length)               // Если линия ещё не полной длины
            symbols.emplace_back(epilepsy);             // Добавляем новый символ

        for (size_t i = 0; i < symbols.size(); i++) {   // Проходим по символам линии
            int drawX = x + i;                          // Вычисляем позицию символа
            if (drawX >= 0 && drawX < 80)               // Проверяем границы экрана
                symbols[i].draw(drawX, y);              // Рисуем символ
        }

        if (x >= 0)                                     // Если хвост вышел на экран
            MatrixSymbol::erase(x - 1, y);              // Стираем хвост линии

        x++;                                            // Сдвигаем линию вправо

        if (x > 80)                                     // Если линия ушла за экран
            active = false;                             // Деактивируем линию
    }
};

// ================= МЕНЕДЖЕР ПРИЛОЖЕНИЯ =================
class ApplicationManager {
    int frequency;                                      // Частота генерации линий
    int speed;                                          // Скорость линий
    int length;                                         // Длина линий
    bool epilepsy;                                      // Режим эпилепсии

    vector<DWORD> startTimes;                           // Времена запуска линий
    vector<MatrixLine> lines;                           // Активные линии

public:
    void input() {                                      // Метод ввода параметров
        do {
            wcout << L"Введите частоту генерации линий (1-30): ";
            wcin >> frequency;
        } while (frequency < 1 || frequency > 30);

        do {
            wcout << L"Введите скорость линий (1-30): ";
            wcin >> speed;
        } while (speed < 1 || speed > 30);

        do {
            wcout << L"Введите длину линий (1-30): ";
            wcin >> length;
        } while (length < 1 || length > 30);

        wchar_t c;
        do {
            wcout << L"Включить эпилепсию? (Y/N): ";
            wcin >> c;
        } while (c != L'Y' && c != L'y' && c != L'N' && c != L'n');

        epilepsy = (c == L'Y' || c == L'y');
    }

    void generateStartTimes() {                          // Генерация времён запуска
        startTimes.clear();                              // Очищаем список
        for (int i = 0; i < frequency; i++)              // Генерируем N моментов
            startTimes.push_back(rand() % 1000);         // Случайное время в мс
        sort(startTimes.begin(), startTimes.end());      // Сортируем по возрастанию
    }

    void run() {                                         // Основной метод программы
        ConsoleUtils::init();                            // Инициализируем консоль
        srand((unsigned)time(nullptr));                  // Инициализируем генератор
        input();                                         // Ввод параметров

        while (true) {                                   // Бесконечный цикл программы
            generateStartTimes();                        // Генерируем старты линий
            DWORD cycleStart = GetTickCount();           // Начало секунды
            size_t index = 0;                            // Индекс стартов

            while (GetTickCount() - cycleStart < 1000 || !lines.empty()) {
                DWORD elapsed = GetTickCount() - cycleStart;

                while (index < startTimes.size() && elapsed >= startTimes[index]) {
                    int row = rand() % 20;               // Случайная строка
                    lines.emplace_back(length, row, speed, epilepsy);
                    index++;
                }

                for (auto& line : lines)                 // Обновляем все линии
                    line.update();

                lines.erase(                              // Удаляем завершённые линии
                    remove_if(lines.begin(), lines.end(),
                        [](const MatrixLine& l) { return !l.isActive(); }),
                    lines.end()
                );
            }
        }
    }
};

// ================= MAIN =================
int main() {
    ApplicationManager app;                              // Создаём менеджер приложения
    app.run();                                           // Запускаем программу
    return 0;                                            // Завершаем программу
}
