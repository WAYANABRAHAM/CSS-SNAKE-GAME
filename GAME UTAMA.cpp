#include <iostream>
#include <conio.h>
#include <windows.h>
#include <vector>
#include <time.h>

using namespace std;

const int WIDTH = 40;
const int HEIGHT = 20;
const char SNAKE_HEAD = 'O';
const char FOOD_NORMAL = '*';
const char FOOD_BUFF = 'B';
const char FOOD_DEBUFF = 'D';
const char EMPTY = ' ';
const char WALL = '#';

enum Direction { STOP = 0, LEFT, RIGHT, UP, DOWN };

class Position {
public:
    int x, y;
    
    Position(int x = 0, int y = 0) : x(x), y(y) {
    }
    
    ~Position() {
    }
    
    bool operator==(const Position& other) const {
        return (x == other.x && y == other.y);
    }
};

class Snake {
private:
    vector<Position> body;
    Direction direction;
    bool grew;
    bool buffActive;
    int buffTimeRemaining;

public:
    Snake(int startX, int startY) {
        body.push_back(Position(startX, startY));
        direction = STOP;
        grew = false;
        buffActive = false;
        buffTimeRemaining = 0;
        cout << "Snake dibuat pada posisi (" << startX << ", " << startY << ")" << endl;
    }
    
    ~Snake() {
        cout << "Snake dihancurkan dengan panjang " << body.size() << endl;
    }
    
    void setDirection(Direction dir) {
        if (direction == LEFT && dir == RIGHT) return;
        if (direction == RIGHT && dir == LEFT) return;
        if (direction == UP && dir == DOWN) return;
        if (direction == DOWN && dir == UP) return;
        
        direction = dir;
    }
    
    Direction getDirection() const {
        return direction;
    }
    
    void move() {
        if (direction == STOP) return;
        
        Position newHead = body[0];
        
        switch (direction) {
            case LEFT:  newHead.x--; break;
            case RIGHT: newHead.x++; break;
            case UP:    newHead.y--; break;
            case DOWN:  newHead.y++; break;
            default: break;
        }
        
        body.insert(body.begin(), newHead);
        
        if (!grew) {
            body.pop_back();
        } else {
            grew = false;
        }
        
        if (buffActive) {
            buffTimeRemaining--;
            if (buffTimeRemaining <= 0) {
                buffActive = false;
                cout << "Efek buff telah berakhir!" << endl;
            }
        }
    }
    
    void grow() {
        grew = true;
    }
    
    bool checkCollision() const {
        for (size_t i = 1; i < body.size(); i++) {
            if (body[0] == body[i]) {
                return true;
            }
        }
        
        if (body[0].x <= 0 || body[0].x >= WIDTH - 1 ||
            body[0].y <= 0 || body[0].y >= HEIGHT - 1) {
            return true;
        }
        
        return false;
    }
    
    Position getHead() const {
        return body[0];
    }
    
    const vector<Position>& getBody() const {
        return body;
    }
    
    void activateBuff(int duration) {
        buffActive = true;
        buffTimeRemaining = duration;
        cout << "Buff diaktifkan selama " << duration / 10 << " detik!" << endl;
    }
    
    bool isBuffActive() const {
        return buffActive;
    }
    
    int getBuffTimeRemaining() const {
        return buffTimeRemaining;
    }
};

class Food {
protected:
    Position position;
    char symbol;
    
public:
    Food(int x = 0, int y = 0, char sym = FOOD_NORMAL) : position(x, y), symbol(sym) {
        cout << "Makanan jenis '" << symbol << "' dibuat pada koordinat (" << x << ", " << y << ")" << endl;
    }
    
    virtual ~Food() {
        cout << "Makanan jenis '" << symbol << "' pada koordinat (" << position.x << ", " << position.y << ") dihapus" << endl;
    }
    
    virtual void spawn(int width, int height, const vector<Position>& snakeBody) {
        int x, y;
        bool validPosition;
        
        do {
            validPosition = true;
            x = rand() % (width - 2) + 1;
            y = rand() % (height - 2) + 1;
            
            for (const Position& segment : snakeBody) {
                if (segment.x == x && segment.y == y) {
                    validPosition = false;
                    break;
                }
            }
        } while (!validPosition);
        
        position.x = x;
        position.y = y;
        cout << "Makanan jenis '" << symbol << "' muncul pada koordinat (" << x << ", " << y << ")" << endl;
    }
    
    virtual int consume(Snake& snake, int currentScore) {
        cout << "Makanan normal dimakan!" << endl;
        snake.grow();
        return currentScore + 10;
    }
    
    Position getPosition() const {
        return position;
    }
    
    char getSymbol() const {
        return symbol;
    }
};

class BuffFood : public Food {
public:
    BuffFood(int x = 0, int y = 0) : Food(x, y, FOOD_BUFF) {}
    
    virtual int consume(Snake& snake, int currentScore) override {
        cout << "Makanan buff dimakan! Skor 2x lipat selama 15 detik!" << endl;
        snake.grow();
        snake.activateBuff(150); // 15 detik (150 * 0.1 detik per frame)
        return currentScore + 10;
    }
};

class DebuffFood : public Food {
public:
    DebuffFood(int x = 0, int y = 0) : Food(x, y, FOOD_DEBUFF) {}
    
    virtual int consume(Snake& snake, int currentScore) override {
        cout << "Makanan beracun dimakan! Ular mati seketika!" << endl;
        return -1; 
    }
};

class Game {
private:
    bool gameOver;
    int score;
    char map[HEIGHT][WIDTH];
    Snake snake;
    vector<Food*> foods;
    
    void clearMap() {
        for (int y = 1; y < HEIGHT - 1; y++) {
            for (int x = 1; x < WIDTH - 1; x++) {
                map[y][x] = EMPTY;
            }
        }
    }
    
    void drawBorder() {
        for (int x = 0; x < WIDTH; x++) {
            map[0][x] = WALL;
            map[HEIGHT - 1][x] = WALL;
        }
        
        for (int y = 0; y < HEIGHT; y++) {
            map[y][0] = WALL;
            map[y][WIDTH - 1] = WALL;
        }
    }
    
    void spawnFoods() {
        for (auto food : foods) {
            delete food;
        }
        foods.clear();
        
        Food* normalFood = new Food();
        Food* buffFood = new BuffFood();
        Food* debuffFood = new DebuffFood();
        
        normalFood->spawn(WIDTH, HEIGHT, snake.getBody());
        buffFood->spawn(WIDTH, HEIGHT, snake.getBody());
        debuffFood->spawn(WIDTH, HEIGHT, snake.getBody());
        
        foods.push_back(normalFood);
        foods.push_back(buffFood);
        foods.push_back(debuffFood);
    }

public:
    Game() : snake(WIDTH / 2, HEIGHT / 2), gameOver(false), score(0) {
        srand(time(NULL));
        cout << "Game Snake dengan berbagai jenis makanan dimulai!" << endl;
        spawnFoods();
        Sleep(2000);
    }
    
    ~Game() {
        cout << "Game Snake berakhir dengan skor: " << score << endl;
        
        for (auto food : foods) {
            delete food;
        }
        foods.clear();
    }
    
    void handleInput() {
        if (_kbhit()) {
            char key = _getch();
            Direction currentDir = snake.getDirection();
            
            switch (key) {
                case 'a': case 'A':
                    snake.setDirection(LEFT);
                    break;
                case 'd': case 'D':
                    snake.setDirection(RIGHT);
                    break;
                case 'w': case 'W':
                    snake.setDirection(UP);
                    break;
                case 's': case 'S':
                    snake.setDirection(DOWN);
                    break;
                case 'x': case 'X':
                    gameOver = true;
                    break;
            }
        }
    }
    
    void update() {
        if (gameOver) return;
        
        snake.move();
        
        if (snake.checkCollision()) {
            gameOver = true;
            return;
        }
        
        Position head = snake.getHead();
        
        for (size_t i = 0; i < foods.size(); i++) {
            Position foodPos = foods[i]->getPosition();
            
            if (head.x == foodPos.x && head.y == foodPos.y) {
                int newScore = foods[i]->consume(snake, score);
                
                if (newScore == -1) {
                    gameOver = true;
                    return;
                }
                
                if (snake.isBuffActive() && foods[i]->getSymbol() == FOOD_NORMAL) {
                    cout << "Buff aktif! Skor dikalikan 2!" << endl;
                    score += 20; 
                } else {
                    score = newScore;
                }
                
                Food* newFood = nullptr;
                char symbol = foods[i]->getSymbol();
                
                if (symbol == FOOD_NORMAL) {
                    newFood = new Food();
                } else if (symbol == FOOD_BUFF) {
                    newFood = new BuffFood();
                } else if (symbol == FOOD_DEBUFF) {
                    newFood = new DebuffFood();
                }
                
                if (newFood) {
                    newFood->spawn(WIDTH, HEIGHT, snake.getBody());
                    delete foods[i];
                    foods[i] = newFood;
                }
                
                Sleep(500); 
                break;
            }
        }
    }
    
    void render() {
        system("cls");
        
        clearMap();
        drawBorder();
        
        for (const auto& food : foods) {
            Position pos = food->getPosition();
            map[pos.y][pos.x] = food->getSymbol();
        }
        
        const vector<Position>& snakeBody = snake.getBody();
        for (size_t i = 0; i < snakeBody.size(); i++) {
            map[snakeBody[i].y][snakeBody[i].x] = SNAKE_HEAD;
        }
        
        for (int y = 0; y < HEIGHT; y++) {
            for (int x = 0; x < WIDTH; x++) {
                cout << map[y][x];
            }
            cout << endl;
        }
        
        cout << "Skor: " << score << endl;
        cout << "Panjang ular: " << snakeBody.size() << endl;
        
        if (snake.isBuffActive()) {
            cout << "BUFF AKTIF: Skor 2x lipat! Waktu tersisa: " << snake.getBuffTimeRemaining() / 10 << " detik" << endl;
        }
        
        cout << "Koordinat makanan:" << endl;
        for (const auto& food : foods) {
            Position pos = food->getPosition();
            cout << "- " << food->getSymbol() << ": (" << pos.x << ", " << pos.y << ")";
            if (food->getSymbol() == FOOD_NORMAL) cout << " Normal";
            else if (food->getSymbol() == FOOD_BUFF) cout << " Buff (2x skor selama 15 detik)";
            else if (food->getSymbol() == FOOD_DEBUFF) cout << " Debuff (beracun, mematikan)";
            cout << endl;
        }
        
        cout << "Kontrol: WASD (W=Atas, A=Kiri, S=Bawah, D=Kanan, X=Keluar)" << endl;
    }
    
    bool isGameOver() const {
        return gameOver;
    }
    
    void sleep(int ms) {
        Sleep(ms);
    }
};

int main() {
    cout << "=== GAME SNAKE C++ DENGAN INHERITANCE ===" << endl;
    cout << "* = Makanan normal: +10 skor" << endl;
    cout << "B = Makanan buff: Memberikan 2x lipat skor selama 15 detik" << endl;
    cout << "D = Makanan debuff: Beracun! Membunuh ular seketika" << endl;
    cout << "Tekan tombol apa saja untuk memulai..." << endl;
    _getch();
    
    {
        Game game;
        
        while (!game.isGameOver()) {
            game.render();
            game.handleInput();
            game.update();
            game.sleep(100); 
        }
    } 
    
    cout << "\nPermainan telah berakhir!" << endl;
    cout << "Tekan tombol apa saja untuk keluar..." << endl;
    _getch();
    
    return 0;
}