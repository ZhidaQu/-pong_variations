/**
* Author: Zhida Qu
* Assignment: Pong Variations
* Date due: 2/28/2026
* I pledge that I have completed this assignment without
* collaborating with anyone else, in conformance with the
* NYU School of Engineering Policies and Procedures on
* Academic Misconduct.
**/
#include <iostream>     
#include <string>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include "CS3113/cs3113.h"
    
// Global Constants
constexpr int SCREEN_WIDTH  = 1600,
              SCREEN_HEIGHT = 900,
              FPS = 60;
constexpr char BG_COLOUR[] = "#1a1a2e";
constexpr float PADDLE_W = 72.0f,
                PADDLE_H = 200.0f,
                BALL_SIZE = 30.0f;
constexpr float PADDLE_SPEED = 420.0f,
                BALL_SPEED = 340.0f,
                AI_SPEED = 310.0f;
constexpr int   WIN_SCORE = 7;
constexpr int MAX_BALLS = 3;

//Structs 
struct Paddle
{
    Vector2 position;
    Vector2 movement;
    Vector2 scale;
    Texture2D texture;
};

struct Ball
{
    Vector2 position;
    Vector2 velocity; 
    Vector2 scale;
    Texture2D texture;
    bool isActive;
};

// ── Global Variables
AppStatus gAppStatus = RUNNING;
float gPreviousTicks = 0.0f;
Paddle gPaddle1, gPaddle2;
Ball   gBalls[MAX_BALLS];
int  gLives1= 3, gLives2 = 3;
bool gGameOver = false;
int  gWinner = 0;
bool gAIMode = false;
int  gBallCount = 1;

// ── Function Declarations
void initialise();
void processInput();
void update();
void render();
void shutdown();

static Texture2D makeSolidTexture(Color colour)
{
    Image img = GenImageColor(1, 1, colour);
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}

static void renderObject(const Texture2D *texture,
                         const Vector2   *position,
                         const Vector2   *scale,
                         float            angle)
{
    // Whole texture
    Rectangle textureArea = {
        0.0f, 0.0f,
        static_cast<float>(texture->width),
        static_cast<float>(texture->height)
    };

    // Destination rectangle
    Rectangle destinationArea = {
        position->x,
        position->y,
        scale->x,
        scale->y
    };
    Vector2 originOffset = {
        scale->x / 2.0f,
        scale->y / 2.0f
    };

    DrawTexturePro(*texture, textureArea, destinationArea,
                   originOffset, angle, WHITE);
}

static bool isColliding(const Vector2 *posA, const Vector2 *scaleA,
                        const Vector2 *posB, const Vector2 *scaleB)
{
    float xDistance = fabs(posA->x - posB->x) - ((scaleA->x + scaleB->x) / 2.0f);
    float yDistance = fabs(posA->y - posB->y) - ((scaleA->y + scaleB->y) / 2.0f);
    if (xDistance < 0.0f && yDistance < 0.0f) return true;
    return false;
}

static Vector2 randomBallVelocity()
{
    float angle = ((float)(rand() % 60) - 30.0f) * DEG2RAD;
    float dirX  = (rand() % 2 == 0) ? 1.0f : -1.0f;
    return { BALL_SPEED * cosf(angle) * dirX, BALL_SPEED * sinf(angle) };
}

static void resetBall(Ball *ball)
{
    ball->position = { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };
    ball->velocity = randomBallVelocity();
}

static void clampPaddle(Paddle *p)
{
    float halfH = p->scale.y / 2.0f;
    if (p->position.y - halfH < 0.0f)
        p->position.y = halfH;
    if (p->position.y + halfH > (float) SCREEN_HEIGHT)
        p->position.y = (float) SCREEN_HEIGHT - halfH;
}

static void applyBallCount()
{
    for (int i = 0; i < MAX_BALLS; i++)
    {
        bool shouldBeActive = (i < gBallCount);
        if (shouldBeActive && !gBalls[i].isActive)
            resetBall(&gBalls[i]);
        gBalls[i].isActive = shouldBeActive;
    }
}

void initialise()
{
    srand((unsigned int) time(nullptr));
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "PUBG PONG");

    // Paddle 1
    gPaddle1.position = { PADDLE_W * 2.0f, SCREEN_HEIGHT / 2.0f };
    gPaddle1.movement = { 0.0f, 0.0f };
    gPaddle1.scale = { PADDLE_W, PADDLE_H };
    gPaddle1.texture = LoadTexture("assets/pan.png");

    // Paddle 2 
    gPaddle2.position = { SCREEN_WIDTH - PADDLE_W * 3.0f,    SCREEN_HEIGHT / 2.0f };
    gPaddle2.movement = { 0.0f, 0.0f };
    gPaddle2.scale = { PADDLE_W, PADDLE_H };
    gPaddle2.texture  = LoadTexture("assets/pan.png");

    // Balls
    for (int i = 0; i < MAX_BALLS; i++)
    {
        gBalls[i].position = { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };
        gBalls[i].velocity = randomBallVelocity();
        gBalls[i].scale = { BALL_SIZE, BALL_SIZE };
        gBalls[i].texture  = LoadTexture("assets/bullet.png");
        gBalls[i].isActive = (i == 0); 
    }

    SetTargetFPS(FPS);
}

void processInput()
{
    if (IsKeyPressed(KEY_Q) || WindowShouldClose()) gAppStatus = TERMINATED;
    if (gGameOver && IsKeyPressed(KEY_R))
    {
        gLives1 = 3;
        gLives2 = 3;
        gGameOver = false;
        gWinner = 0;
        gBallCount = 1;
        gPaddle1.position = { PADDLE_W * 2.0f, SCREEN_HEIGHT / 2.0f };
        gPaddle2.position = { SCREEN_WIDTH - PADDLE_W * 3.0f, SCREEN_HEIGHT / 2.0f };
        for (int i = 0; i < MAX_BALLS; i++) resetBall(&gBalls[i]);
        applyBallCount();
    }

    if (gGameOver) return;
    if (IsKeyPressed(KEY_T)) gAIMode = !gAIMode;
    if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1))
        { gBallCount = 1; applyBallCount(); }
    if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2))
        { gBallCount = 2; applyBallCount(); }
    if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3))
        { gBallCount = 3; applyBallCount(); }

    // Paddle 1 – always player-controlled
    gPaddle1.movement = { 0.0f, 0.0f };
    if (IsKeyDown(KEY_W)) gPaddle1.movement.y = -1.0f;
    if (IsKeyDown(KEY_S)) gPaddle1.movement.y =  1.0f;

    // Paddle 2 – player only when NOT in AI mode 
    gPaddle2.movement = { 0.0f, 0.0f };
    if (!gAIMode)
    {
        if (IsKeyDown(KEY_UP))   gPaddle2.movement.y = -1.0f;
        if (IsKeyDown(KEY_DOWN)) gPaddle2.movement.y =  1.0f;
    }
}

void update()
{
    if (gGameOver) return;
    float ticks = (float) GetTime();
    float deltaTime = ticks - gPreviousTicks;
    gPreviousTicks  = ticks;
    if (gAIMode)
    {
        Ball *target = nullptr;
        float bestX  = -1.0f;
        for (int i = 0; i < MAX_BALLS; i++)
        {
            if (!gBalls[i].isActive) continue;
            if (gBalls[i].position.x > bestX)
            {
                bestX  = gBalls[i].position.x;
                target = &gBalls[i];
            }
        }

        if (target != nullptr)
        {
            float diff = target->position.y - gPaddle2.position.y;
            if (fabs(diff) > 4.0f)
            {
                float step = AI_SPEED * deltaTime;
                gPaddle2.position.y += (diff > 0.0f ? step : -step);
            }
        }
    }
    gPaddle1.position.x += PADDLE_SPEED * gPaddle1.movement.x * deltaTime;
    gPaddle1.position.y += PADDLE_SPEED * gPaddle1.movement.y * deltaTime;
    if (!gAIMode)
    {
        gPaddle2.position.x += PADDLE_SPEED * gPaddle2.movement.x * deltaTime;
        gPaddle2.position.y += PADDLE_SPEED * gPaddle2.movement.y * deltaTime;
    }
    clampPaddle(&gPaddle1);
    clampPaddle(&gPaddle2);

    // ── Update each active ball
    for (int i = 0; i < MAX_BALLS; i++)
    {
        if (!gBalls[i].isActive) continue;
        float halfB = BALL_SIZE / 2.0f;
        gBalls[i].position.x += gBalls[i].velocity.x * deltaTime;
        gBalls[i].position.y += gBalls[i].velocity.y * deltaTime;

        //Top / bottom wall bounces
        if (gBalls[i].position.y - halfB <= 0.0f)
        {
            gBalls[i].position.y  = halfB;
            gBalls[i].velocity.y  = fabs(gBalls[i].velocity.y);
        }
        if (gBalls[i].position.y + halfB >= (float) SCREEN_HEIGHT)
        {
            gBalls[i].position.y  = (float) SCREEN_HEIGHT - halfB;
            gBalls[i].velocity.y  = -fabs(gBalls[i].velocity.y);
        }

        // Paddle collisions 
        if (isColliding(&gBalls[i].position, &gBalls[i].scale,
                        &gPaddle1.position,  &gPaddle1.scale))
        {
            // Push ball clear of paddle then deflect
            gBalls[i].position.x = gPaddle1.position.x + PADDLE_W / 2.0f + halfB;
            float rel = (gBalls[i].position.y - gPaddle1.position.y) / (PADDLE_H / 2.0f);
            gBalls[i].velocity.x = fabs(gBalls[i].velocity.x);
            gBalls[i].velocity.y = rel * BALL_SPEED * 0.6f;
        }
        if (isColliding(&gBalls[i].position, &gBalls[i].scale,
                        &gPaddle2.position, &gPaddle2.scale))
        {
            gBalls[i].position.x = gPaddle2.position.x - PADDLE_W / 2.0f - halfB;
            float rel = (gBalls[i].position.y - gPaddle2.position.y) / (PADDLE_H / 2.0f);
            gBalls[i].velocity.x = -fabs(gBalls[i].velocity.x);
            gBalls[i].velocity.y =  rel * BALL_SPEED * 0.6f;
        }
        // Scoring 
        if (gBalls[i].position.x + halfB < 0.0f)             
        {
            gLives1--;
            resetBall(&gBalls[i]);
            if (gLives1 <= 0) { gGameOver = true; gWinner = 2; }
        }
        else if (gBalls[i].position.x - halfB > (float) SCREEN_WIDTH) 
        {
            gLives2--;
            resetBall(&gBalls[i]);
            if (gLives2 <= 0) { gGameOver = true; gWinner = 1; }
        }
    }
}

void render()
{
    BeginDrawing();
    ClearBackground(ColorFromHex(BG_COLOUR));

    // Centre dashed divider
    for (int y = 0; y < SCREEN_HEIGHT; y += 20)
        DrawRectangle(SCREEN_WIDTH / 2 - 2, y, 4, 10, Fade(WHITE, 0.2f));

    // Paddles
    renderObject(&gPaddle1.texture, &gPaddle1.position, &gPaddle1.scale, 0.0f);
    renderObject(&gPaddle2.texture, &gPaddle2.position, &gPaddle2.scale, 0.0f);

    // Balls
    for (int i = 0; i < MAX_BALLS; i++)
    {
        if (!gBalls[i].isActive) continue;
        renderObject(&gBalls[i].texture, &gBalls[i].position, &gBalls[i].scale, 0.0f);
    }

    // Scores
    DrawText(std::to_string(gLives1).c_str(), SCREEN_WIDTH / 4, 16, 56, WHITE);
    DrawText(std::to_string(gLives2).c_str(), SCREEN_WIDTH * 3 / 4, 16, 56, WHITE);

    // HUD
    DrawText(gAIMode ? "[T] 1-Player (AI)" : "[T] 2-Player", 10, SCREEN_HEIGHT - 28, 16, LIGHTGRAY);
    DrawText(("Balls [1/2/3]: " + std::to_string(gBallCount)).c_str(), 10, SCREEN_HEIGHT - 48, 16, LIGHTGRAY);
    if (gGameOver)
    {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.6f));
        std::string msg = (gAIMode && gWinner == 2)
            ? "AI WINS!"
            : ("PLAYER " + std::to_string(gWinner) + " WINNER WINNER CHICKEN DINNER!");
        int tw = MeasureText(msg.c_str(), 60);
        DrawText(msg.c_str(),
                 SCREEN_WIDTH / 2 - tw / 2,
                 SCREEN_HEIGHT / 2 - 44,
                 60, YELLOW);
        const char *sub = "Press R to restart   |   Q to quit";
        DrawText(sub,
                 SCREEN_WIDTH / 2 - MeasureText(sub, 20) / 2,
                 SCREEN_HEIGHT / 2 + 26,
                 20, WHITE);
    }
    EndDrawing();
}

void shutdown()
{
    UnloadTexture(gPaddle1.texture);
    UnloadTexture(gPaddle2.texture);
    for (int i = 0; i < MAX_BALLS; i++) UnloadTexture(gBalls[i].texture);
    CloseWindow();
}

int main(void)
{
    initialise();
    while (gAppStatus == RUNNING)
    {
        processInput();
        update();
        render();
    }
    shutdown();
    return 0;
}
