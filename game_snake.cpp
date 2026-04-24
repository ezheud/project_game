#include <iostream>
#include <vector>
#include <conio.h>
#include <windows.h>
#include <ctime>
#include <string> // Добавлено для работы со строками

using namespace std;

// Размеры стакана (игрового поля)
const int WIDTH = 10;
const int HEIGHT = 20;
const int SCREEN_WIDTH = 30; // Ширина всего окна вывода
const int SCREEN_HEIGHT = 22; // Высота всего окна вывода

// Определение фигур (тетрамино)
string shapes[7] = {
    "..X...X...X...X.", // I
    "..X..XX...X.....", // T
    ".....XX..XX.....", // O
    "..X..XX..X......", // S
    ".X...XX...X.....", // Z
    ".X...X...XX.....", // L
    "..X..X..XX......"  // J
};

int nCurrentPiece = 0;
int nCurrentRotation = 0;
int nCurrentX = WIDTH / 2 - 2;
int nCurrentY = 0;

unsigned char *pField = nullptr; // Игровое поле
bool bGameOver = false;
int nScore = 0;

// Хэндлы для двойной буферизации
HANDLE hConsole;
char screen[SCREEN_WIDTH * SCREEN_HEIGHT]; // Наш "видеопамять"

/**
 * Поворот фигуры на 90, 180 или 270 градусов
 */
int Rotate(int px, int py, int r) {
    switch (r % 4) {
    case 0: return py * 4 + px;          // 0 градусов
    case 1: return 12 + py - (px * 4);   // 90 градусов
    case 2: return 15 - (py * 4) - px;   // 180 градусов
    case 3: return 3 - py + (px * 4);    // 270 градусов
    }
    return 0;
}

/**
 * Проверка возможности размещения фигуры
 */
bool DoesPieceFit(int nTetromino, int nRotation, int nPosX, int nPosY) {
    for (int px = 0; px < 4; px++) {
        for (int py = 0; py < 4; py++) {
            int pi = Rotate(px, py, nRotation);
            int fi = (nPosY + py) * WIDTH + (nPosX + px);

            if (shapes[nTetromino][pi] == 'X') {
                // Проверка границ поля
                if (!(nPosX + px >= 0 && nPosX + px < WIDTH && nPosY + py >= 0 && nPosY + py < HEIGHT))
                    return false;
                // Проверка столкновения с уже лежащими блоками
                if (pField[fi] != 0)
                    return false;
            }
        }
    }
    return true;
}

void SetupConsole() {
    hConsole = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, 0, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
    SetConsoleActiveScreenBuffer(hConsole);

    COORD bufferSize = { (SHORT)SCREEN_WIDTH, (SHORT)SCREEN_HEIGHT };
    SetConsoleScreenBufferSize(hConsole, bufferSize);

    SMALL_RECT rect = { 0, 0, (SHORT)(SCREEN_WIDTH - 1), (SHORT)(SCREEN_HEIGHT - 1) };
    SetConsoleWindowInfo(hConsole, TRUE, &rect);

    CONSOLE_CURSOR_INFO cursorInfo;
    cursorInfo.dwSize = 1;
    cursorInfo.bVisible = FALSE;
    SetConsoleCursorInfo(hConsole, &cursorInfo);
}

void Setup() {
    srand(time(NULL));
    pField = new unsigned char[WIDTH * HEIGHT];
    for (int i = 0; i < WIDTH * HEIGHT; i++) pField[i] = 0;

    SetupConsole();
    nCurrentPiece = rand() % 7;
}

void Draw() {
    // 1. Очищаем наш виртуальный экран пробелами
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) screen[i] = ' ';

    // 2. Рисуем границы стакана и лежащие блоки в виртуальный экран
    for (int x = 0; x < WIDTH + 2; x++) {
        for (int y = 0; y < HEIGHT + 1; y++) {
            int screenIdx = (y + 1) * SCREEN_WIDTH + (x + 2);
            if (x == 0 || x == WIDTH + 1 || y == HEIGHT) {
                screen[screenIdx] = '#';
            } else {
                if (pField[y * WIDTH + (x - 1)] != 0)
                    screen[screenIdx] = 'X';
            }
        }
    }

    // 3. Рисуем текущую падающую фигуру
    for (int px = 0; px < 4; px++) {
        for (int py = 0; py < 4; py++) {
            if (shapes[nCurrentPiece][Rotate(px, py, nCurrentRotation)] == 'X') {
                int screenIdx = (nCurrentY + py + 1) * SCREEN_WIDTH + (nCurrentX + px + 3);
                screen[screenIdx] = 'O';
            }
        }
    }

    // 4. Отрисовка текста (Счет и управление)
    // Используем sprintf для совместимости, если to_string не работает
    char scoreBuf[20];
    sprintf(scoreBuf, "SCORE: %d", nScore);
    for (int i = 0; scoreBuf[i] != '\0'; i++) screen[2 * SCREEN_WIDTH + 15 + i] = scoreBuf[i];
    
    string ctrl1 = "A/D - Move";
    string ctrl2 = "W - Rotate";
    string ctrl3 = "S - Down";
    for (size_t i = 0; i < ctrl1.length(); i++) screen[5 * SCREEN_WIDTH + 15 + i] = ctrl1[i];
    for (size_t i = 0; i < ctrl2.length(); i++) screen[6 * SCREEN_WIDTH + 15 + i] = ctrl2[i];
    for (size_t i = 0; i < ctrl3.length(); i++) screen[7 * SCREEN_WIDTH + 15 + i] = ctrl3[i];

    // 5. Выводим весь массив одним махом на экран
    DWORD dwBytesWritten = 0;
    WriteConsoleOutputCharacterA(hConsole, screen, SCREEN_WIDTH * SCREEN_HEIGHT, { 0,0 }, &dwBytesWritten);
}

int nTickCount = 0;
int nSpeed = 20;

void Input() {
    if (_kbhit()) {
        char key = _getch();
        switch (key) {
        case 'a': case 'A':
            if (DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX - 1, nCurrentY)) nCurrentX--;
            break;
        case 'd': case 'D':
            if (DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX + 1, nCurrentY)) nCurrentX++;
            break;
        case 's': case 'S':
            if (DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX, nCurrentY + 1)) nCurrentY++;
            break;
        case 'w': case 'W':
            if (DoesPieceFit(nCurrentPiece, nCurrentRotation + 1, nCurrentX, nCurrentY)) nCurrentRotation++;
            break;
        }
    }
}

void Logic() {
    nTickCount++;
    if (nTickCount >= nSpeed) {
        nTickCount = 0;
        if (DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX, nCurrentY + 1)) {
            nCurrentY++;
        } else {
            // Фиксация фигуры
            for (int px = 0; px < 4; px++) {
                for (int py = 0; py < 4; py++) {
                    if (shapes[nCurrentPiece][Rotate(px, py, nCurrentRotation)] == 'X')
                        pField[(nCurrentY + py) * WIDTH + (nCurrentX + px)] = 1;
                }
            }

            // Проверка линий
            for (int py = 0; py < 4; py++) {
                if (nCurrentY + py < HEIGHT) {
                    bool bLine = true;
                    for (int px = 0; px < WIDTH; px++)
                        if (pField[(nCurrentY + py) * WIDTH + px] == 0) bLine = false;

                    if (bLine) {
                        for (int v = nCurrentY + py; v > 0; v--) {
                            for (int px = 0; px < WIDTH; px++)
                                pField[v * WIDTH + px] = pField[(v - 1) * WIDTH + px];
                        }
                        for (int px = 0; px < WIDTH; px++) pField[0 * WIDTH + px] = 0;
                        nScore += 100;
                    }
                }
            }

            // Новая фигура
            nCurrentX = WIDTH / 2 - 2;
            nCurrentY = 0;
            nCurrentRotation = 0;
            nCurrentPiece = rand() % 7;

            if (!DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX, nCurrentY))
                bGameOver = true;
        }
    }
}

int main() {
    Setup();
    while (!bGameOver) {
        Draw();
        Input();
        Logic();
        Sleep(20);
    }

    SetConsoleActiveScreenBuffer(GetStdHandle(STD_OUTPUT_HANDLE));
    system("cls");
    cout << "GAME OVER!" << endl;
    cout << "Final Score: " << nScore << endl;
    system("pause");

    delete[] pField;
    return 0;
}