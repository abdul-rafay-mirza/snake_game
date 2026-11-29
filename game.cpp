#include <iostream>
#include <raylib.h>
#include <string>
#include <vector>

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
        for (int i = 0; i < this->body.size(); i++) {
            FillCell(this->body[i], this->color, cellSize, gap);
        }
        FillCell(head, this->color, cellSize, gap);
    }

    void Move() {
        // Choose direction every single game tick
        if (IsKeyDown(KEY_W)) nextDirection = UP;
        if (IsKeyDown(KEY_A)) nextDirection = LEFT;
        if (IsKeyDown(KEY_S)) nextDirection = DOWN;
        if (IsKeyDown(KEY_D)) nextDirection = RIGHT;

        float dt = GetFrameTime();

        this->elapsedTime = this->elapsedTime + dt;

        if (elapsedTime > this->movementSpeed) {
            this->body.push_back(head);
            
            if (body.size() > 0) {
                this->body.erase(body.begin());
            }

            // Debugging
            // std::cout << "Previous: " << previousDirection << std::endl;
            // std::cout << "Next: " << nextDirection << std::endl;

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
    const int BUTTON_WIDTH = 250;   // The width of each button
    const int BUTTON_HEIGHT = 60;   // The height of each button
    const int FONT_SIZE = 20;
    const int BUTTON_GAP = 30;      // The gap between the start button and the exit button in pixels

    Button play_btn = Button({BUTTON_COORDS.x, BUTTON_COORDS.y, BUTTON_WIDTH, BUTTON_HEIGHT}, "Play", FONT_SIZE);
    play_btn.Draw();

    Button exit_btn = Button({BUTTON_COORDS.x, BUTTON_COORDS.y + BUTTON_HEIGHT + BUTTON_GAP, BUTTON_WIDTH, BUTTON_HEIGHT}, "Exit", FONT_SIZE);
    exit_btn.Draw();

    if (exit_btn.IsClicked()) {
        return EXIT;
    } else if (play_btn.IsClicked()) {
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

    for (size_t i = 0; i < cellCount; i++) {
        float x = static_cast<float>(i);

        for (size_t j = 0; j < cellCount; j++) {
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

    if (snakeHead.x == foodPosition.x && snakeHead.y == foodPosition.y) {
        food.Respawn();
        snake.IncrementScore();
    }

    if (snakeHead.x > cellCount - 2 || snakeHead.x < 1 ||
        snakeHead.y > cellCount - 2 || snakeHead.y < 1 ||
        snake.HeadCollidedWithBody() == true) {
        return GAME_OVER;
    }

    return PLAYING;
}

GAME_STATE GameOverScreen(Snake& snake, Food& food, int& snakeScore, bool& alreadyGotScore) {
    if (alreadyGotScore == false) {
        snakeScore = snake.GetScore();
        alreadyGotScore = true;
    }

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
        alreadyGotScore = false;
        return MENU;
    }

    snake.Reset();
    food.Reset();

    return GAME_OVER;
}

int main() {
    std::cout << "Hello, World!" << std::endl;

    GAME_STATE gameState = MENU;

    const int SCREEN_WIDTH = 500;
    const int SCREEN_HEIGHT = 500;
    const int CELL_COUNT = 15;

    int snakeScore = 0;
    bool alreadyGotScore = false;

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Snake Game");
    // SetTargetFPS(10);

    // Snake Parameters
    const Vector2 SNAKE_STARTING_POSITION = {13, 13};
    const SNAKE_DIRECTION INITIAL_SNAKE_DIRECTION = LEFT;
    const float SNAKE_MOVEMENT_SPEED = 0.09f;

    Snake snake = Snake(SNAKE_STARTING_POSITION, INITIAL_SNAKE_DIRECTION, SNAKE_MOVEMENT_SPEED);
    Food food = Food(CELL_COUNT, snake);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        
        if (gameState == MENU) {
            gameState = DrawMenu();
        } else if (gameState == EXIT) {
            break;
        } else if (gameState == PLAYING) {
            gameState = DrawPlayScreen(CELL_COUNT, snake, food);
        } else if (gameState == GAME_OVER) {
            gameState = GameOverScreen(snake, food, snakeScore, alreadyGotScore);
        }

        EndDrawing();
    }

    CloseWindow();

    return 0;
}