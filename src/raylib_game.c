/*******************************************************************************************
 *
 *   raylib gamejam template
 *
 *   Template originally created with raylib 4.5-dev, last time updated with raylib 5.0
 *
 *   Template licensed under an unmodified zlib/libpng license, which is an OSI-certified,
 *   BSD-like license that allows static linking with closed source software
 *
 *   Copyright (c) 2022-2025 Ramon Santamaria (@raysan5)
 *
 ********************************************************************************************/

#include "raylib.h"

#if defined(PLATFORM_WEB)
#define CUSTOM_MODAL_DIALOGS       // Force custom modal dialogs usage
#include <emscripten/emscripten.h> // Emscripten library - LLVM to JavaScript compiler
#endif

#include <math.h>

#include "palette.h"

#include "player.h"
//----------------------------------------------------------------------------------
// Defines and Macros
//----------------------------------------------------------------------------------
// Simple log system to avoid printf() calls if required
// NOTE: Avoiding those calls, also avoids const strings memory usage
#define SUPPORT_LOG_INFO
#if defined(SUPPORT_LOG_INFO)
#define LOG(...) printf(__VA_ARGS__)
#else
#define LOG(...)
#endif

//----------------------------------------------------------------------------------
// Types and Structures Definition
//----------------------------------------------------------------------------------
#pragma region GLOBAL VARS & TYPES

typedef enum
{
    SCREEN_LOGO = 0,
    SCREEN_TITLE,
    SCREEN_GAMEPLAY,
    SCREEN_ENDING
} GameScreen;

static const int screenWidth = 800;
static const int screenHeight = 450;
static int maxFPS = 60;
static float lastFrameTime = 0.f;
static RenderTexture2D target = {0}; // Render texture to render our game

static Texture2D buttonTexture = {0};

#pragma endregion

#pragma region PLAYER_H

Player player;

static bool isGo = false;

// Vector2 player.direction = {0.f, 0.f};
// Vector2 player.velocity = {1.5f, 0.f};
Vector2 playerPosition = {0.f, 0.f};
// static float playerPosition.x = 0.0f;
static float playerGroundY = 0.0f;
static float playerJumpY = 0.0f;

static float playerJumpSpeed = 1.5f;
static int playerHeight = 32;
static int playerWidth = 32;
static float playerAnimationClock = 0.f;
static int playerAnimationCurrentFrame = 0;
static float playerAnimationDuration = 1.0f;
static int playerAnimationFrames = 6;

static int playerAttackAnimationFrames = 8;
static float playerAttackAnimationDuration = 0.3f;
static float playerAttackAnimationClock = 0.0f;
static int playerAttackAnimationCurrentFrame = 0;
static bool isAttack = false;

float playerScale = 0.5;
PlayerState playerState = STATE_IDLE;
PlayerAction playerAction = ACTION_NONE;
static const float maxHoldTime = 1.5f;
static float holding = 0.f;

static bool IsPlayerGrounded(void);
static void UpdatePlayer(float dt);
static void HandleRunningInput(float dtvoid);
static void DrawPlayer(void);
static void Do(void);
static void actionJump(void);
static void actionSlide(void);
static void actionAttack(void);
#pragma endregion

#pragma region BACKGROUND VARS

static Texture2D background = {0};
static Texture2D midground = {0};
static Texture2D foreground = {0};
static float scrollingBack = 0.f;
static float scrollingMid = 0.f;
static float scrollingFore = 0.f;
static float bgSpeed = 1.5f;

#pragma endregion

#pragma region ENEMIES

typedef struct
{
    Vector2 position;
    Vector2 velocity;
    float rotation;
} Blade;

static Texture2D bladeTexture = {0};
static Blade currentBlade = {0};
static bool isBlade = false;
static float bladeTimer = 0.f;

static void CreateBlade(Vector2 position, Vector2 velocity);
static void DeleteBlade();

#pragma endregion

//----------------------------------------------------------------------------------
// Module Functions Declaration
//----------------------------------------------------------------------------------
static void UpdateDrawFrame(void); // Update and Draw one frame
static void DrawUI(void);

//----------------------------------------------------------------------------------
// DoMenu
//----------------------------------------------------------------------------------
#pragma region DOMENU_H
static const int maxActions = 10;
static int cursorX = 0;
static int cursorStep = 0;
static int cursorDirection = 1;
static const float doMaxHoldTime = 1.5f;
static float doHolding = 0.f;

static void DrawDoMenu(void);
static void HandleDoMenuInput(float dt);
static void LoadDoMenu(void);

#pragma endregion

//------------------------------------------------------------------------------------
// Program main entry point
//------------------------------------------------------------------------------------
int main(void)
{
#if !defined(_DEBUG)
    SetTraceLogLevel(LOG_NONE); // Disable raylib trace log messages
#endif
#pragma region INIT
    // Initialization
    //--------------------------------------------------------------------------------------
    InitWindow(screenWidth, screenHeight, "GO, TURN, DO!");
    player = InitPlayer();
    // TODO: Load resources / Initialize variables at this point
    buttonTexture = LoadTexture("resources/button.png");
    background = LoadTexture("resources/cyberpunk_street_background.png");
    midground = LoadTexture("resources/cyberpunk_street_midground.png");
    foreground = LoadTexture("resources/cyberpunk_street_foreground.png");
    bladeTexture = LoadTexture("resources/blade.png");

    playerPosition.x = GetScreenWidth() / 2 - (player.texture.width / 6) / 2;
    player.direction.x = 1.f;
    playerGroundY = GetScreenHeight() - player.texture.height * playerScale - 6;
    playerPosition.y = playerGroundY;
    playerJumpY = playerGroundY - player.texture.height * playerScale;
    playerAction = ACTION_JUMP;
    // Render texture to draw full screen, enables screen scaling
    // NOTE: If screen is scaled, mouse input should be scaled proportionally
    target = LoadRenderTexture(screenWidth, screenHeight);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

#if defined(PLATFORM_WEB)
    emscripten_set_main_loop(UpdateDrawFrame, 60, 1);
#else
    SetTargetFPS(maxFPS); // Set our game frames-per-second
#pragma endregion
    //--------------------------------------------------------------------------------------
    // playerPosition.y = GetScreenHeight() - floorHeight - playerHeight;
    // Main game loop
    while (!WindowShouldClose()) // Detect window close button
    {
        UpdateDrawFrame();
    }
#endif
#pragma region CLEANUP
    // De-Initialization
    //--------------------------------------------------------------------------------------
    UnloadTexture(buttonTexture);
    UnloadTexture(player.texture);
    UnloadTexture(bladeTexture);
    UnloadTexture(background);
    UnloadTexture(midground);
    UnloadTexture(foreground);

    UnloadRenderTexture(target);

    // TODO: Unload all loaded resources at this point

    CloseWindow(); // Close window and OpenGL context
    //--------------------------------------------------------------------------------------
#pragma endregion
    return 0;
}

//--------------------------------------------------------------------------------------------
// Module Functions Definition
//--------------------------------------------------------------------------------------------
#pragma region UPDATEDRAW
void UpdateDrawFrame(void)
{
    // Update
    float deltaTime = lastFrameTime;
    float maxFrameTime = 1.f / (float)maxFPS;
    if (deltaTime > maxFrameTime)
        deltaTime = maxFrameTime;

    if (playerState != STATE_CHOOSING)
    {
        if(player.isHurting)
        {
            player.graceCounter += deltaTime;
            if(player.graceCounter >= playerGraceTime)
            {
                player.graceCounter = 0.f;
                player.isHurting = false;
            }
        }
        if (!isBlade) // no blade on screen, roll for one
        {

            bladeTimer += deltaTime;
            int bladeRoll = bladeTimer < 2.f ? 0 : GetRandomValue(1, 12);
            if (bladeRoll == 9)
            { // blade coming from the left
                currentBlade.position.y = GetScreenHeight() - bladeTexture.height * 0.75;
                currentBlade.position.x = -1 - bladeTexture.width;
                currentBlade.velocity.y = 0.f;
                currentBlade.velocity.x = 8.f;
                currentBlade.rotation = 0.f;
                isBlade = true;
            }
            if (bladeRoll == 5)
            { // blade coming from the left
                currentBlade.position.y = GetScreenHeight() - bladeTexture.height * 0.75;
                currentBlade.position.x = GetScreenWidth() + bladeTexture.width + 1;
                currentBlade.velocity.y = 0.f;
                currentBlade.velocity.x = -8.f;
                currentBlade.rotation = 0.f;
                isBlade = true;
            }
        }
        else
        {
            
            bool itHurts = player.isHurting ? false : CheckCollisionRecs(
                (Rectangle){currentBlade.position.x, currentBlade.position.y, bladeTexture.width, bladeTexture.height},
                (Rectangle){playerPosition.x, playerPosition.y, player.texture.width / 6 * playerScale, player.texture.height * playerScale}
            );

            if (itHurts)
            {
                
                HurtPlayer(&player);
            }

            bladeTimer = 0.f;
            currentBlade.position.x += currentBlade.velocity.x;
            currentBlade.rotation += deltaTime * 100;
            if (currentBlade.position.x <= -2 * bladeTexture.width ||
                currentBlade.position.x >= GetScreenWidth() + 2 * bladeTexture.width)
            {
                isBlade = false;
            }
        }
    }

    // check if the player is grounded
    if (IsPlayerGrounded())
    {
        // no gravity
        player.velocity.y = 0.f;
    }
    else
    {
        // gravity
        player.velocity.y += 0.5;
    }
    // input
    if (playerState == STATE_CHOOSING)
    {
        HandleDoMenuInput(deltaTime);
    }
    else
    {
        HandleRunningInput(deltaTime);
    }
    if (playerState != STATE_CHOOSING)
    {
        // update vertical position
        playerPosition.y += player.velocity.y;
        if (isGo)
        {
            playerState = playerState == STATE_IDLE ? STATE_RUNNING : playerState;
            scrollingBack -= 0.1f * bgSpeed * player.direction.x;
            scrollingMid -= 0.5f * bgSpeed * player.direction.x;
            scrollingFore -= 1.0f * bgSpeed * player.direction.x;
            if (playerState == STATE_RUNNING && IsPlayerGrounded())
            {

                playerAnimationClock += GetFrameTime();
                float frameDuration = playerAnimationDuration / 6;
                if (playerAnimationClock >= frameDuration)
                {
                    playerAnimationClock = 0.f;
                    if (++playerAnimationCurrentFrame == 6)
                    {
                        playerAnimationCurrentFrame = 0;
                    }
                }
            }
        }

        // if(playerState == STATE_JUMPING)
        // {
        //     //float jumpSpeedDampener = playerPosition.y
        //     playerPosition.y += playerJumpSpeed  * player.direction.y;
        //     if(player.direction.y == -1) // going up
        //     {
        //         if(playerPosition.y <= playerJumpY)
        //         {
        //             playerPosition.y = playerJumpY;
        //             player.direction.y = 1;
        //         }
        //     }
        //     else //going down
        //     {
        //         if(playerPosition.y >= playerGroundY)
        //         {
        //             playerPosition.y = playerGroundY;
        //             player.direction.y = 0;
        //             playerState = player.direction.x == 0 ? STATE_IDLE : STATE_RUNNING;
        //         }
        //     }
        // }
        // Background
        if (scrollingBack <= -background.width * 2 || scrollingBack >= background.width * 2)
            scrollingBack = 0.f;
        if (scrollingMid <= -midground.width * 2 || scrollingMid >= midground.width * 2)
            scrollingMid = 0.f;
        if (scrollingFore <= -foreground.width * 2 || scrollingFore >= foreground.width * 2)
            scrollingFore = 0.f;
    }

    // Draw
    //----------------------------------------------------------------------------------
    // Render game screen to a texture,
    // it could be useful for scaling or further shader postprocessing
    BeginTextureMode(target);
    ClearBackground(GetColor(0x052c46ff));

    // TODO: Draw your game screen here

    // DrawRectangle(0, GetScreenHeight() - floorHeight, GetScreenWidth(), floorHeight, BROWN);
    DrawTextureEx(background, (Vector2){scrollingBack, 20}, 0.f, 2.f, WHITE);
    DrawTextureEx(background, (Vector2){background.width * 2 + scrollingBack, 20}, 0.f, 2.f, WHITE);
    DrawTextureEx(background, (Vector2){-background.width * 2 + scrollingBack, 20}, 0.f, 2.f, WHITE);

    // Draw midground image twice
    DrawTextureEx(midground, (Vector2){scrollingMid, 20}, 0.0f, 2.0f, WHITE);
    DrawTextureEx(midground, (Vector2){midground.width * 2 + scrollingMid, 20}, 0.0f, 2.0f, WHITE);
    DrawTextureEx(midground, (Vector2){-midground.width * 2 + scrollingMid, 20}, 0.0f, 2.0f, WHITE);

    // Draw foreground image twice
    DrawTextureEx(foreground, (Vector2){scrollingFore, 70}, 0.0f, 2.0f, WHITE);
    DrawTextureEx(foreground, (Vector2){foreground.width * 2 + scrollingFore, 70}, 0.0f, 2.0f, WHITE);
    DrawTextureEx(foreground, (Vector2){-foreground.width * 2 + scrollingFore, 70}, 0.0f, 2.0f, WHITE);

    if (isBlade)
    {
        DrawTextureEx(bladeTexture, currentBlade.position, 0.f, 1.f, RED);
        // DrawTexturePro(bladeTexture, (Rectangle){0.f, 0.f, bladeTexture.width, bladeTexture.height}, (Rectangle){currentBlade.position.x, 0.f, currentBlade.position.y, bladeTexture.height}, currentBlade.position, 0.f, RED);
    }
    DrawPlayer();
    DrawUI();
    if (playerState == STATE_CHOOSING)
    {
        DrawDoMenu();
    }
    // DrawRectangle(0, 0, GetScreenWidth(), 40, GRAY);
    // DrawText(TextFormat("Current frame:%d, animclock:%.2f, dt:%.2f", playerAnimationCurrentFrame, playerAnimationClock, GetFrameTime()), 2, 2, 36, RED);
    EndTextureMode();

    // Render to screen (main framebuffer)
    BeginDrawing();
    ClearBackground(RAYWHITE);

    // Draw render texture to screen, scaled if required
    DrawTexturePro(target.texture, (Rectangle){0, 0, (float)target.texture.width, -(float)target.texture.height}, (Rectangle){0, 0, (float)target.texture.width, (float)target.texture.height}, (Vector2){0, 0}, 0.0f, WHITE);

    // TODO: Draw everything that requires to be drawn at this point, maybe UI?

    EndDrawing();
    lastFrameTime = GetFrameTime();
    //----------------------------------------------------------------------------------
}

#pragma endregion
//--------------------------------------------------------------------------------------------
// PLAYER_C
//--------------------------------------------------------------------------------------------
#pragma region PLAYER

void DrawPlayer(void)
{
    int textFrameWidth = player.texture.width / 6;
    Color playerTint = player.isHurting ? RED : WHITE;
    DrawTexturePro(player.texture, (Rectangle){playerAnimationCurrentFrame * textFrameWidth, 0, textFrameWidth * player.direction.x, player.texture.height}, (Rectangle){playerPosition.x, playerPosition.y, textFrameWidth * playerScale, player.texture.height * playerScale}, (Vector2){0.f, 0.f}, 0.f, WHITE);
    // DrawRectangleLinesEx((Rectangle){currentBlade.position.x, currentBlade.position.y, bladeTexture.width, bladeTexture.height}, 4, RED);
    // DrawRectangleLinesEx((Rectangle){playerPosition.x, playerPosition.y, player.texture.width * playerScale, player.texture.height * playerScale}, 4, RED);
}

void HandleRunningInput(float dt)
{
    if (playerState == STATE_IDLE || playerState == STATE_RUNNING)
    {
        isGo = IsKeyDown(KEY_Q); // go
        if (IsKeyPressed(KEY_W))
            player.direction.x *= -1;
    }

    if (IsKeyDown(KEY_E))
    {
        holding += dt;
        if (holding >= maxHoldTime)
        {
            // go to menu state
            playerState = STATE_CHOOSING;
            holding = 0.f;
        };
    }

    if (IsKeyReleased(KEY_E))
    {

        if (playerState != STATE_CHOOSING)
        {
            if (playerAction != ACTION_NONE)
                Do();
        }
        holding = 0.f;
    }
}

void Do(void)
{
    switch (playerAction)
    {
    case ACTION_JUMP:
        actionJump();
        break;
    default:
        return;
    }
}

void actionJump(void)
{
    // if ()
    if (IsPlayerGrounded())
    {
        player.velocity.y -= 10 + holding * 2;
    }
}

bool IsPlayerGrounded(void)
{
    if (playerPosition.y > playerGroundY)
        playerPosition.y = playerGroundY;
    return playerPosition.y >= playerGroundY;
}
#pragma endregion

//--------------------------------------------------------------------------------------------
// UI_C
//--------------------------------------------------------------------------------------------
#pragma region UI
static void DrawUI(void)
{
    static const int UIMargin = 20;
    float buttonScale = 1.f;
    int buttonSize = buttonTexture.width * buttonScale;
    int btnLabelFontSize = 8 * buttonScale;
    int btnLableHeight = btnLabelFontSize + 2;
    int buttonY = UIMargin + btnLabelFontSize;

    int btnLabelY = buttonY - btnLableHeight;
    DrawRectangle(UIMargin, btnLabelY, buttonSize, btnLableHeight, GetColor(0x621400FF));
    DrawText("GO", UIMargin + buttonSize / 2 - MeasureText("GO", btnLabelFontSize) / 2, btnLabelY + 1, btnLabelFontSize, GetColor(0xffd25fFF));
    DrawTextureEx(buttonTexture, (Vector2){UIMargin, buttonY}, 0.f, buttonScale, WHITE);
    DrawText("Q", UIMargin + buttonSize / 2 - MeasureText("Q", btnLabelFontSize * 2) / 2, buttonY + btnLabelFontSize, btnLabelFontSize * 2, GetColor(0xffd25fFF));

    int btnTurnX = UIMargin * 2 + buttonSize;
    DrawRectangle(btnTurnX, btnLabelY, buttonSize, btnLableHeight, GetColor(0x621400FF));
    DrawText("TURN", btnTurnX + buttonSize / 2 - MeasureText("TURN", btnLabelFontSize) / 2, btnLabelY + 1, btnLabelFontSize, GetColor(0xffd25fFF));
    DrawTextureEx(buttonTexture, (Vector2){btnTurnX, buttonY}, 0.f, buttonScale, WHITE);
    DrawText("W", btnTurnX + buttonSize / 2 - MeasureText("W", btnLabelFontSize * 2) / 2, buttonY + btnLabelFontSize, btnLabelFontSize * 2, GetColor(0xffd25fFF));

    int btnDoX = GetScreenWidth() - UIMargin - buttonSize;
    DrawRectangle(btnDoX, btnLabelY, buttonSize, btnLableHeight, GetColor(0x621400FF));
    DrawText("DO", btnDoX + buttonSize / 2 - MeasureText("DO", btnLabelFontSize) / 2, btnLabelY + 1, btnLabelFontSize, GetColor(0xffd25fFF));
    DrawTextureEx(buttonTexture, (Vector2){btnDoX, buttonY}, 0.f, buttonScale, WHITE);
    DrawText("E", btnDoX + buttonSize / 2 - MeasureText("E", btnLabelFontSize * 2) / 2, buttonY + btnLabelFontSize, btnLabelFontSize * 2, GetColor(0xffd25fFF));
    // ACTION LABEL
    int actionTextSize = MeasureText(actions[playerAction], btnLabelFontSize);
    int lblActionSize = buttonSize;
    int lblActionX = btnDoX;
    if (actionTextSize >= buttonSize)
    {
        lblActionSize = actionTextSize + 2;
        lblActionX = btnDoX - (lblActionSize - buttonSize) / 2;
    }
    DrawRectangle(lblActionX, btnLabelY + btnLableHeight + buttonSize, lblActionSize, btnLableHeight, GetColor(0x621400FF));
    DrawText(actions[playerAction], btnDoX + buttonSize / 2 - actionTextSize / 2, btnLabelY + btnLableHeight + buttonSize + 1, btnLabelFontSize, GetColor(0xffd25fFF));

    DrawRectangle(btnDoX, btnLabelY + btnLableHeight * 2 + buttonSize, buttonSize, btnLableHeight, GetColor(0x621400FF));
    DrawText("HOLD:", btnDoX + buttonSize / 2 - MeasureText("HOLD:", btnLabelFontSize) / 2, btnLabelY + btnLableHeight * 2 + buttonSize + 1, btnLabelFontSize, GetColor(0xffd25fFF));
    DrawRectangle(btnDoX, btnLabelY + btnLableHeight * 3 + buttonSize, buttonSize, btnLableHeight, GetColor(0x621400FF));
    DrawText("MENU", btnDoX + buttonSize / 2 - MeasureText("MENU", btnLabelFontSize) / 2, btnLabelY + btnLableHeight * 3 + buttonSize + 1, btnLabelFontSize, GetColor(0xffd25fFF));

    DrawRectangle(btnDoX, buttonY, buttonSize * (holding / maxHoldTime), buttonSize, GetColor(0xffd25f7F));

    Vector2 healthbarSize = {buttonSize * 3, buttonSize};
    Vector2 healthbarPosition = {GetScreenWidth() / 2 - healthbarSize.x / 2,UIMargin};
    Rectangle healthBackgroundRec = {
        healthbarPosition.x,
        healthbarPosition.y,
        healthbarSize.x,
        healthbarSize.y
    };
    DrawRectangle(healthbarPosition.x,healthbarPosition.y, healthbarSize.x * (player.health / 3), healthbarSize.y, RED);
    DrawRectangleLinesEx(healthBackgroundRec, 4, COL_BG);
}
#pragma endregion

#pragma region Do Menu

void HandleDoMenuInput(float dt)
{
    // cursor position
    // cursor direction
    // cursor step
    // holding time for DO button
    // move the cursor
    // change cursor direction
    // select an action

    if (IsKeyPressed(KEY_E))
    {
        playerState = player.direction.x == 0 ? STATE_IDLE : STATE_RUNNING;
        if (player.direction.y != 0)
            playerState = STATE_JUMPING;
    }
}

void DrawDoMenu(void)
{
    const int menuMargin = 40;
    Rectangle recMenuBackground = {menuMargin, menuMargin, GetScreenWidth() - menuMargin * 2, GetScreenHeight() - menuMargin * 2};
    DrawRectangleRounded(recMenuBackground, 0.04f, 8, COL_BG);
}
#pragma endregion