#include <cstddef>
#include <raylib.h>
#include <string>
#include <vector>
#if defined(PLATFORM_WEB)
    #include <emscripten/emscripten.h>
#endif

// Takes in a logical coordinate (Vector2) of a cell and fills its corresponding actual cell on the screen
void FillCell(Vector2 coord, Color color, float cellSize, float gap) {
    Rectangle actualCell = {coord.x * cellSize, coord.y * cellSize, cellSize - gap, cellSize - gap};
    DrawRectangleRec(actualCell, color);
}

class Button {
private:
    Rectangle bounds;
    const char* text;
    int fontSize;

public:
    Button(Rectangle bounds, const char* text, int fontSize = 24)
        : bounds(bounds), text(text), fontSize(fontSize) {}

    bool IsClicked() const {
        return CheckCollisionPointRec(GetMousePosition(), bounds) &&
               IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    }

    void Draw() const {
        bool hovered = CheckCollisionPointRec(GetMousePosition(), bounds);
        DrawRectangleRec(bounds, hovered ? LIGHTGRAY : RAYWHITE);
        DrawRectangleLinesEx(bounds, 2.0f, BLACK);

        int textWidth = MeasureText(text, fontSize);
        int textX = static_cast<int>(bounds.x + (bounds.width - textWidth) / 2.0f);
        int textY = static_cast<int>(bounds.y + (bounds.height - fontSize) / 2.0f);
        DrawText(text, textX, textY, fontSize, BLACK);
    }
};

enum SNAKE_DIRECTION {
    RIGHT,
    LEFT,
    UP,
    DOWN
};

class Snake {
private:
    Vector2 startingPosition;
    SNAKE_DIRECTION startingDirection;
    Vector2 head;
    SNAKE_DIRECTION nextDirection;
    SNAKE_DIRECTION previousDirection;
    std::vector<Vector2> body;
    float elapsedTime = 0.0f;
    Color color = BLACK;
    float movementSpeed;
    int score = 0;
    bool grow = false;

public:
    Snake(Vector2 startPos, SNAKE_DIRECTION direction, float movementSpeed)
        : startingPosition(startPos), startingDirection(direction), movementSpeed(movementSpeed) {
            this->head = this->startingPosition;
            this->nextDirection = this->startingDirection;
            this->previousDirection = this->startingDirection;
        }

    Vector2 GetHead() const {
        return this->head;
    }

    const std::vector<Vector2>& GetBody() const {
        return this->body;
    }

    void DrawCells(float cellSize, float gap) {
        for (size_t i = 0; i < this->body.size(); i++) {
            FillCell(this->body[i], this->color, cellSize, gap);
        }
        FillCell(head, this->color, cellSize, gap);
    }

    void Move() {
        // Choose direction every single game tick
        if (IsKeyDown(KEY_W) || IsGestureDetected(GESTURE_SWIPE_UP)) nextDirection = UP;
        if (IsKeyDown(KEY_A) || IsGestureDetected(GESTURE_SWIPE_LEFT)) nextDirection = LEFT;
        if (IsKeyDown(KEY_S) || IsGestureDetected(GESTURE_SWIPE_DOWN)) nextDirection = DOWN;
        if (IsKeyDown(KEY_D) || IsGestureDetected(GESTURE_SWIPE_RIGHT)) nextDirection = RIGHT;

        float dt = GetFrameTime();

        this->elapsedTime = this->elapsedTime + dt;

        if (elapsedTime > this->movementSpeed) {
            this->body.push_back(this->head);

            if (this->grow == false && body.size() > 0) {
                this->body.erase(body.begin());
            }

            this->grow = false;

            // So that the sanke cannot travel backwards
            if (previousDirection == RIGHT && nextDirection == LEFT) nextDirection = RIGHT;
            if (previousDirection == LEFT && nextDirection == RIGHT) nextDirection = LEFT;
            if (previousDirection == UP && nextDirection == DOWN) nextDirection = UP;
            if (previousDirection == DOWN && nextDirection == UP) nextDirection = DOWN;

            switch (nextDirection) {
                case UP : this->head.y--; break;
                case LEFT : this->head.x--; break;
                case DOWN : this->head.y++; break;
                case RIGHT : this->head.x++; break;
            }
            previousDirection = nextDirection;

            this->elapsedTime = 0.0f;
        }
    }

    void Grow() {
        this->grow = true;
    }

    int GetScore() const {
        return this->score;
    }

    void IncrementScore() {
        ++this->score;
    }

    bool HeadCollidedWithBody() const {
        bool hasCollided = false;
        for (const auto& bodyPart : this->body) {
            if (bodyPart.x == this->head.x && bodyPart.y == this->head.y) {
                hasCollided = true;
                break;
            }
        }
        return hasCollided;
    }

    void Reset() {
        head = this->startingPosition;
        nextDirection = this->startingDirection;
        previousDirection = this->startingDirection;
        body.clear();
        elapsedTime = 0.0f;
        score = 0;
    }
};

class Food {
private:
    Vector2 position;
    Color color = RED;
    int cellCount;
    const Snake& snake;

public:
    Food(int cellCount, const Snake& snake) : cellCount(cellCount), snake(snake) {
        Respawn();
    }

    Vector2 GetPosition() const {
        return position;
    }

    void Respawn() {
        Vector2 head = this->snake.GetHead();
        Vector2 freeSpace;
        bool isFree;

        do {
            isFree = true;
            freeSpace.x = static_cast<float>(GetRandomValue(1, this->cellCount - 2));
            freeSpace.y = static_cast<float>(GetRandomValue(1, this->cellCount - 2));
            
            if (head.x == freeSpace.x && head.y == freeSpace.y) {
                isFree = false;
            }

            for (const auto& pos : this->snake.GetBody()) {
                if (pos.x == freeSpace.x && pos.y == freeSpace.y) {
                    isFree = false;
                    break;
                }
            }
        } while (isFree == false);

        position = freeSpace;
    }

    void Draw(float cellSize, float gap) const {
        FillCell(position, color, cellSize, gap);
    }

    void Reset() {
        Respawn();
    }
};

// Game States
enum GAME_STATE {
    MENU,
    PLAYING,
    GAME_OVER,
    EXIT
};

GAME_STATE DrawMenu() {
    int fontSize = 50;
    const char* menuHeadingText = "Snake Game";
    int textWidth = MeasureText(menuHeadingText, fontSize);
    float titlePosX = (GetScreenWidth() - textWidth) / 2.0f;
    float titlePosY = (GetScreenHeight() - fontSize) / 4.0f;
    DrawText(menuHeadingText, titlePosX, titlePosY, fontSize, BLACK);

    // Buttons
    const Vector2 BUTTON_COORDS = {titlePosX + 20, titlePosY + 100};       
    const int BUTTON_WIDTH = 250;
    const int BUTTON_HEIGHT = 60;
    const int FONT_SIZE = 20;
    #if !defined(PLATFORM_WEB)
        const int BUTTON_GAP = 30;
    #endif

    Button play_btn = Button({BUTTON_COORDS.x, BUTTON_COORDS.y, BUTTON_WIDTH, BUTTON_HEIGHT}, "Play", FONT_SIZE);
    play_btn.Draw();

    #if !defined(PLATFORM_WEB)
        Button exit_btn = Button({BUTTON_COORDS.x, BUTTON_COORDS.y + BUTTON_HEIGHT + BUTTON_GAP, BUTTON_WIDTH, BUTTON_HEIGHT}, "Exit", FONT_SIZE);
        exit_btn.Draw();
        if (exit_btn.IsClicked()) return EXIT;
    #endif

     if (play_btn.IsClicked()) {
        return PLAYING;
    } else {
        return MENU;
    }
}

GAME_STATE DrawPlayScreen(int cellCount, Snake& snake, Food& food) {
    const float CELL_SIZE = static_cast<float>(GetScreenWidth()) / cellCount;
    const float GAP = 1.0f;
    Vector2 logicalCoordinate;
    Vector2 actualCoord;

    for (int i = 0; i < cellCount; i++) {
        float x = static_cast<float>(i);

        for (int j = 0; j < cellCount; j++) {
            float y = static_cast<float>(j);

            actualCoord = {CELL_SIZE * i,CELL_SIZE * j};
            logicalCoordinate = {x, y};

            // Draw the actual grid
            if (y != cellCount - 1 && y != 0 && x != 0 && x != cellCount - 1){
                DrawRectangleLinesEx({actualCoord.x, actualCoord.y, CELL_SIZE - GAP, CELL_SIZE - GAP}, 1.0f, BLACK);
            }
        }
    }

    std::string score = "Score: " + std::to_string(snake.GetScore());
    const int fontSize = 20;
    Vector2 scoreCoords = {CELL_SIZE, static_cast<float>(GetScreenHeight()) - fontSize};
    DrawText(score.c_str(), scoreCoords.x, scoreCoords.y, fontSize, BLACK);

    food.Draw(CELL_SIZE, GAP);
    snake.DrawCells(CELL_SIZE, GAP);
    snake.Move();

    Vector2 snakeHead = snake.GetHead();
    Vector2 foodPosition = food.GetPosition();

    if (snakeHead.x > cellCount - 2 || snakeHead.x < 1 ||
        snakeHead.y > cellCount - 2 || snakeHead.y < 1 ||
        snake.HeadCollidedWithBody() == true) {
        return GAME_OVER;
    }

    if (snakeHead.x == foodPosition.x && snakeHead.y == foodPosition.y) {
        food.Respawn();
        snake.IncrementScore();
        snake.Grow();
    }

    return PLAYING;
}

GAME_STATE GameOverScreen(Snake& snake, Food& food, int& snakeScore) {
    snakeScore = snake.GetScore();

    int gameOverFontSize = 50;
    const char* gameOverText = "Game Over!";
    float gameOverTextWidth = MeasureText(gameOverText, gameOverFontSize);
    float gameOverPosX = (GetScreenWidth() - gameOverTextWidth) / 2.0f;
    float gameOverPosY = (GetScreenHeight() - gameOverFontSize) / 4.0f;
    DrawText(gameOverText, gameOverPosX, gameOverPosY, gameOverFontSize, BLACK);

    int scoreTextFontSize = 20;
    std::string scoreText = "Your score: " + std::to_string(snakeScore);
    float scoreTextTextWidth = MeasureText(scoreText.c_str(), scoreTextFontSize);
    float scoreTextPosX = (GetScreenWidth() - scoreTextTextWidth) / 2.0f;
    float scoreTextPosY = (GetScreenHeight() - scoreTextFontSize) / 2.4f;
    DrawText(scoreText.c_str(), scoreTextPosX, scoreTextPosY, scoreTextFontSize, GRAY);

    const int BUTTON_WIDTH = 250;
    const int BUTTON_HEIGHT = 60;
    const Vector2 BUTTON_COORDS = {(GetScreenWidth() - BUTTON_WIDTH) / 2.0f, (GetScreenHeight() - BUTTON_HEIGHT) / 1.5f};       
    const int FONT_SIZE = 20;
    Button menuBtn = Button({BUTTON_COORDS.x, BUTTON_COORDS.y, BUTTON_WIDTH, BUTTON_HEIGHT}, "Go to Menu", FONT_SIZE);
    menuBtn.Draw();
    
    if (menuBtn.IsClicked()) {
        snake.Reset();
        food.Reset();
        return MENU;
    }

    return GAME_OVER;
}

GAME_STATE gameState = MENU;

const int SCREEN_WIDTH = 500;
const int SCREEN_HEIGHT = 500;
const int CELL_COUNT = 15;

struct Game {
    GAME_STATE state = MENU;
    int snakeScore = 0;
    Snake snake;
    Food food;

    Game() : snake({13, 13}, LEFT, 0.2f), food(CELL_COUNT, snake) {}
};

void UpdateDrawFrame(void* arg) {
    Game& g = *static_cast<Game*>(arg);

    BeginDrawing();
    ClearBackground(RAYWHITE);

    if (g.state == MENU) {
        g.state = DrawMenu();
    } else if (g.state == PLAYING) {
        g.state = DrawPlayScreen(CELL_COUNT, g.snake, g.food);
    } else if (g.state == GAME_OVER) {
        g.state = GameOverScreen(g.snake, g.food, g.snakeScore);
    }

    EndDrawing();
}

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Snake Game");

    static Game game;   // created after InitWindow, lives for the whole program

    #if defined(PLATFORM_WEB)
        emscripten_set_main_loop_arg(UpdateDrawFrame, &game, 0, 1);  // 0 = use the browser's refresh rate
    #else
        while (!WindowShouldClose() && game.state != EXIT) {
            UpdateDrawFrame(&game);
        }
    #endif

    CloseWindow();
    return 0;
}