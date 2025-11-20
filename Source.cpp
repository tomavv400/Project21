#include <iostream>  // ввод/вывод в консоль
#include <vector> // использование динамических массивов (векторов)
#include <cstdlib> // функции rand() и srand() для генерации случайных чисел
#include <ctime> // функция time() для инициализации генератора случайных чисел
#include <thread>  // для задержки времени
#include <chrono> // для работы с временем (миллисекунды)
#include <conio.h> // функции _kbhit() и _getch() для неблокирующего чтения ввода с клавиатуры (только для Windows)
#include <fstream> // для работы с файлами (чтение и запись рекордов)
#include <algorithm> // для сортировки рекордов
#include <string> // для работы со строками (имя игрока)

using namespace std;

const int WIDTH = 40;
const int HEIGHT = 20;
const char SNAKE_HEAD = 'O';
const char SNAKE_BODY = 'o';
const char FOOD = '*';
const char WALL = '#';
const char BLANK = ' ';
const int INITIAL_SNAKE_LENGTH = 3;
const int SCORE_PER_FOOD = 10;
const int GAME_SPEED_MS = 100; // Уменьшено для более отзывчивого управления
const string SCORES_FILE = "scores.txt";

struct Position {
    int x;
    int y;
};

enum Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT
};

struct ScoreEntry {
    string name;
    int score;
};

bool compareScores(const ScoreEntry& a, const ScoreEntry& b) {
    return a.score > b.score;
}

vector<ScoreEntry> loadScores() {
    vector<ScoreEntry> scores;
    ifstream file(SCORES_FILE);
    if (file.is_open()) {
        string name;
        int score;
        while (getline(file, name)) {
            if (file >> score) {
                file.ignore();
                scores.push_back({ name, score });
            }
            else {
                cout << "Ошибка при чтении файла результатов!" << endl;
                file.clear();
                string dummy;
                getline(file, dummy);
            }
        }
        file.close();
    }
    return scores;
}

void saveScores(const vector<ScoreEntry>& scores) {
    ofstream file(SCORES_FILE);
    if (file.is_open()) {
        for (const auto& entry : scores) {
            file << entry.name << endl;
            file << entry.score << endl;
        }
        file.close();
    }
}

Position generateFood(const vector<Position>& snake, const vector<vector<char>>& board) {
    Position food;
    do {
        food.x = rand() % (WIDTH - 2) + 1;
        food.y = rand() % (HEIGHT - 2) + 1;
    } while (board[food.y][food.x] == SNAKE_BODY || board[food.y][food.x] == SNAKE_HEAD || board[food.y][food.x] == WALL);
    return food;
}

void generateMaze(vector<vector<char>>& board) {
    // Заполняет игровое поле стенами и пробелами
    for (int i = 1; i < HEIGHT - 1; ++i) {
        for (int j = 1; j < WIDTH - 1; ++j) {
            if (rand() % 4 == 0) {  // Меньший шанс создания стены для облегчения игры
                board[i][j] = WALL;
            }
            else {
                board[i][j] = BLANK;
            }
        }
    }

    // Убедимся, что начальная позиция змейки свободна
    board[HEIGHT / 2][WIDTH / 2] = BLANK;
    board[HEIGHT / 2][WIDTH / 2 - 1] = BLANK;
    board[HEIGHT / 2][WIDTH / 2 - 2] = BLANK;
}

void initializeBoard(vector<vector<char>>& board, vector<Position>& snake, Position& food) {
    board.assign(HEIGHT, vector<char>(WIDTH, BLANK));

    // Границы
    for (int i = 0; i < WIDTH; ++i) {
        board[0][i] = WALL;
        board[HEIGHT - 1][i] = WALL;
    }
    for (int i = 0; i < HEIGHT; ++i) {
        board[i][0] = WALL;
        board[i][WIDTH - 1] = WALL;
    }

    generateMaze(board); // Генерируем лабиринт

    int startX = WIDTH / 2;
    int startY = HEIGHT / 2;
    snake.clear();
    for (int i = 0; i < INITIAL_SNAKE_LENGTH; ++i) {
        snake.push_back({ startX - i, startY });
        board[startY][startX - i] = (i == 0) ? SNAKE_HEAD : SNAKE_BODY;
    }

    food = generateFood(snake, board);
    board[food.y][food.x] = FOOD;

    // Ensure the exit is always clear
    board[HEIGHT - 2][WIDTH - 2] = BLANK;
}

void drawBoard(const vector<vector<char>>& board, int score) {
    system("cls");
    for (int i = 0; i < HEIGHT; ++i) {
        for (int j = 0; j < WIDTH; ++j) {
            cout << board[i][j];
        }
        cout << endl;
    }
    cout << "Score: " << score << endl;
    cout << "Управление: WASD. Q - Выход." << endl;
}

bool checkLevelComplete(const vector<vector<char>>& board, const vector<Position>& snake) {
    int exitX = WIDTH - 2;
    int exitY = HEIGHT - 2;
    Position head = snake.front();
    return (abs(head.x - exitX) <= 1 && abs(head.y - exitY) <= 1);
}

bool update(vector<vector<char>>& board, vector<Position>& snake, Position& food, Direction direction, int& score) {
    Position head = snake.front();
    Position newHead;

    switch (direction) {
    case UP:
        newHead = { head.x, head.y - 1 };
        break;
    case DOWN:
        newHead = { head.x, head.y + 1 };
        break;
    case LEFT:
        newHead = { head.x - 1, head.y };
        break;
    case RIGHT:
        newHead = { head.x + 1, head.y };
        break;
    }

    // Проверка на столкновения
    if (newHead.x < 0 || newHead.x >= WIDTH || newHead.y < 0 || newHead.y >= HEIGHT || board[newHead.y][newHead.x] == SNAKE_BODY || board[newHead.y][newHead.x] == WALL) {
        return false; // Game over
    }

    // Съела ли змейка еду
    if (newHead.x == food.x && newHead.y == food.y) {
        score += SCORE_PER_FOOD;
        food = generateFood(snake, board);
        board[food.y][food.x] = FOOD;
    }
    else {
        // Если не съела еду, убираем хвост
        Position tail = snake.back();
        board[tail.y][tail.x] = BLANK;
        snake.pop_back();
    }

    // Обновляем положение головы змейки
    board[head.y][head.x] = SNAKE_BODY;
    board[newHead.y][newHead.x] = SNAKE_HEAD;
    snake.insert(snake.begin(), newHead);

    return !checkLevelComplete(board, snake);
}

Direction getInput(Direction currentDirection) {
    if (_kbhit()) {
        char key = _getch();
        switch (key) {
        case 'w':
            if (currentDirection != DOWN) return UP;
            break;
        case 's':
            if (currentDirection != UP) return DOWN;
            break;
        case 'a':
            if (currentDirection != RIGHT) return LEFT;
            break;
        case 'd':
            if (currentDirection != LEFT) return RIGHT;
            break;
        case 'q':
            return currentDirection;
        default:
            return currentDirection; // Возвращаем старое направление, если нажата другая клавиша
        }
    }
    return currentDirection; // Возвращаем старое направление, если ничего не нажато
}

void showScores() {
    system("cls");
    vector<ScoreEntry> scores = loadScores();
    sort(scores.begin(), scores.end(), compareScores);

    cout << "--- Баллы ---" << endl;
    if (scores.empty()) {
        cout << "Пока нет никаких результатов!" << endl;
    }
    else {
        for (size_t i = 0; i < scores.size(); ++i) {
            cout << i + 1 << ". " << scores[i].name << ": " << scores[i].score << endl;
        }
    }
    cout << "\nНажмите любую клавишу, чтобы вернуться в главное меню..." << endl;
    _getch();
}

int main() {
    setlocale(LC_ALL, "ru");
    srand(time(0));

    while (true) {
        system("cls");
        cout << "--- Snake Game ---" << endl;
        cout << "1. Играть" << endl;
        cout << "2. Посмотреть результаты" << endl;
        cout << "3. Выход" << endl;
        cout << "Выбор: ";

        char choice = _getch();
        cout << choice << endl;

        switch (choice) {
        case '1': {
            string playerName;
            cout << "Введите ваше имя: ";
            cin >> ws;
            getline(cin, playerName);

            vector<vector<char>> board;
            vector<Position> snake;
            Position food;
            Direction direction = RIGHT;
            int score = 0;
            bool levelComplete = false;

            initializeBoard(board, snake, food);

            while (!levelComplete) {
                drawBoard(board, score);

                // Получаем ввод пользователя
                direction = getInput(direction);

                // Обновляем игру
                bool moveSuccessful = update(board, snake, food, direction, score);

                // Если змейка врезалась, заканчиваем игру
                if (!moveSuccessful) {
                    cout << "Игра окончена!" << endl;
                    levelComplete = true;
                    break;
                }

                // Проверяем, завершен ли уровень
                levelComplete = checkLevelComplete(board, snake);

                // Небольшая задержка, чтобы игра не была слишком быстрой
                this_thread::sleep_for(chrono::milliseconds(GAME_SPEED_MS));
            }

            if (checkLevelComplete(board, snake)) {
                cout << "Уровень пройден! Итоговый результат: " << score << endl;
            }

            vector<ScoreEntry> scores = loadScores();
            scores.push_back({ playerName, score });
            sort(scores.begin(), scores.end(), compareScores);

            if (scores.size() > 10) {
                scores.resize(10);
            }

            saveScores(scores);

            cout << "Нажмите любую клавишу, чтобы вернуться в главное меню..." << endl;
            _getch();
            break;
        }
        case '2':
            showScores();
            break;
        case '3':
            return 0;
        default:
            cout << "Неверный выбор. Пожалуйста, попробуйте снова." << endl;
            this_thread::sleep_for(chrono::milliseconds(500));
        }
    }

    return 0;
}
