#include <iostream>     // Ввод/вывод
#include <vector>       // Контейнер vector
#include <windows.h>    // Windows API (консоль, время)
#include <ctime>        // Работа со временем
#include <cstdlib>      // rand / srand
#include <algorithm>    // sort, remove_if
#include <io.h>         // _setmode
#include <fcntl.h>      // _O_U16TEXT
#include <locale>       // setlocale

using namespace std;    // Стандартное пространство имён

// ================= УТИЛИТЫ КОНСОЛИ =================
class ConsoleUtils {
public:
    static void init() {                                 // Инициализация консоли
        SetConsoleCP(65001);                             // UTF-8 ввод
        SetConsoleOutputCP(65001);                       // UTF-8 вывод
        _setmode(_fileno(stdout), _O_U16TEXT);           // wide-вывод
        _setmode(_fileno(stdin), _O_U16TEXT);            // wide-ввод
        setlocale(LC_ALL, "");                           // Локаль системы
        system("cls");                                   // Очистка экрана
    }

    static void setCursor(int x, int y) {                // Установка курсора
        COORD pos{ (SHORT)x, (SHORT)y };                 // Создаём структуру координат
        SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos); // Перемещаем курсор
    }

    static void setColor(int color) {                    // Установка цвета текста
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
    }

    static int randomColor() {                           // Генерация случайного цвета
        return 1 + rand() % 15;                          // Цвет от 1 до 15
    }
};

// ================= АБСТРАКТНЫЙ КЛАСС =================
class Figure {
public:
    virtual void update() = 0;                           // Абстрактный метод обновления
    virtual bool isActive() const = 0;                  // Абстрактный метод проверки активности
    virtual ~Figure() {}                                 // Виртуальный деструктор
};

// ================= СИМВОЛ =================
class MatrixSymbol {
    wchar_t ch;                                         // Символ линии
public:
    MatrixSymbol() { ch = 33 + rand() % 94; }          // Генерируем случайный печатный ASCII символ

    void draw(int x, int y, int color) const {         // Метод отрисовки символа
        ConsoleUtils::setCursor(x, y);                 // Перемещаем курсор
        ConsoleUtils::setColor(color);                 // Устанавливаем цвет
        wcout << ch;                                   // Выводим символ
    }

    static void erase(int x, int y) {                  // Метод стирания символа
        ConsoleUtils::setCursor(x, y);                 // Перемещаем курсор
        wcout << L' ';                                 // Затираем пробелом
    }
};

// ================= ВЗРЫВ =================
class Explosion : public Figure {
    int cx, cy;                                        // Центр взрыва
    int minR, maxR;                                    // Минимальный и максимальный радиус
    int currentR;                                      // Текущий радиус
    DWORD lastUpdate;                                  // Время последнего обновления
    bool active;                                       // Флаг активности

public:
    Explosion(int x, int y, int minR, int maxR)       // Конструктор
        : cx(x), cy(y), minR(minR), maxR(maxR),
        currentR(minR), active(true),
        lastUpdate(GetTickCount()) {
    }

    void update() override {                           // Метод обновления взрыва
        DWORD now = GetTickCount();                    // Получаем текущее время
        if (now - lastUpdate < 500) return;           // 2 шага в секунду
        lastUpdate = now;                              // Обновляем время

        int color = ConsoleUtils::randomColor();       // Случайный цвет

        for (int dx = -currentR; dx <= currentR; dx++) {   // Проходим по квадрату радиуса
            for (int dy = -currentR; dy <= currentR; dy++) {
                if (dx * dx + dy * dy <= currentR * currentR) {  // Если внутри круга
                    ConsoleUtils::setCursor(cx + dx, cy + dy);
                    ConsoleUtils::setColor(color);
                    wcout << L'*';                       // Рисуем символ
                }
            }
        }

        currentR++;                                    // Увеличиваем радиус
        if (currentR > maxR) active = false;           // Завершаем взрыв
    }

    bool isActive() const override { return active; }  // Проверка активности
};

// ================= ЛИНИЯ =================
class MatrixLine : public Figure {
    vector<MatrixSymbol> symbols;                      // Символы линии
    int x, y;                                          // Позиция линии
    int speed;                                         // Скорость линии
    int length;                                        // Длина линии
    int explodeChance;                                 // Вероятность взрыва
    int minR, maxR;                                    // Радиусы взрыва
    bool active;                                       // Флаг активности
    DWORD lastMove;                                    // Время последнего шага
    vector<Explosion*>& explosions;                    // Ссылка на контейнер взрывов

public:
    MatrixLine(int row, int spd, int len,
        int chance, int minR, int maxR,
        vector<Explosion*>& ex)
        : y(row), speed(spd), length(len),
        explodeChance(chance), minR(minR), maxR(maxR),
        x(-len), active(true), lastMove(GetTickCount()),
        explosions(ex) {
    }

    void update() override {                           // Метод обновления линии
        DWORD now = GetTickCount();                    // Текущее время
        if (now - lastMove < 1000 / speed) return;    // Двигаемся с заданной скоростью
        lastMove = now;                                // Обновляем время

        if ((int)symbols.size() < length)              // Если линия ещё не полностью нарисована
            symbols.emplace_back();                    // Добавляем символ

        if (rand() % 1000 < explodeChance && length > 0) { // Проверка на взрыв
            explosions.push_back(new Explosion(x, y, minR, maxR)); // Создаём взрыв
            length--;                                  // Уменьшаем длину линии
            if (!symbols.empty()) symbols.pop_back();  // Убираем символ с конца
        }

        for (size_t i = 0; i < symbols.size(); i++) {  // Отрисовка символов линии
            int drawX = x + i;                         // Горизонтальная позиция
            if (drawX >= 0 && drawX < 80)
                symbols[i].draw(drawX, y, 2);         // Зеленый цвет
        }

        if (x >= 0) MatrixSymbol::erase(x - 1, y);     // Стираем хвост

        x++;                                            // Сдвигаем линию вправо
        if (length <= 0 || x > 80) active = false;     // Деактивируем линию, если закончилась
    }

    bool isActive() const override { return active; }  // Проверка активности
};

// ================= МЕНЕДЖЕР =================
class ApplicationManager {
    int speed, length;                                 // Скорость и длина линии
    int explodeChance, minR, maxR;                     // Параметры взрыва
    vector<MatrixLine*> lines;                         // Указатели на линии
    vector<Explosion*> explosions;                     // Указатели на взрывы

public:
    void input() {                                     // Ввод параметров
        do { wcout << L"Скорость линий (1-30): "; wcin >> speed; } while (speed < 1 || speed > 30);
        do { wcout << L"Длина линий (1-30): "; wcin >> length; } while (length < 1 || length > 30);
        do { wcout << L"Вероятность взрыва (1-1000): "; wcin >> explodeChance; } while (explodeChance < 1 || explodeChance > 1000);
        do { wcout << L"Минимальный радиус (1-10): "; wcin >> minR; } while (minR < 1 || minR > 10);
        do { wcout << L"Максимальный радиус (>= min, <=10): "; wcin >> maxR; } while (maxR < minR || maxR > 10);
    }

    void run() {                                       // Основной цикл программы
        ConsoleUtils::init();                           // Инициализация консоли
        srand((unsigned)time(nullptr));                 // Инициализация генератора случайных чисел
        input();                                        // Ввод параметров

        while (true) {                                  // Бесконечный цикл
            if (lines.size() < 5) {                     // Ограничение количества линий
                lines.push_back(new MatrixLine(rand() % 20, speed, length,
                    explodeChance, minR, maxR, explosions));
            }

            for (auto* l : lines) l->update();         // Обновляем линии
            for (auto* e : explosions) e->update();    // Обновляем взрывы

            // Удаляем завершённые линии и освобождаем память
            lines.erase(remove_if(lines.begin(), lines.end(),
                [](MatrixLine* l) {
                    if (!l->isActive()) { delete l; return true; }
                    return false;
                }), lines.end());

            // Удаляем завершённые взрывы и освобождаем память
            explosions.erase(remove_if(explosions.begin(), explosions.end(),
                [](Explosion* e) {
                    if (!e->isActive()) { delete e; return true; }
                    return false;
                }), explosions.end());
        }
    }
};

// ================= MAIN =================
int main() {
    ApplicationManager app;                            // Создаём менеджер приложения
    app.run();                                         // Запускаем программу
    return 0;                                         // Завершение программы
}
