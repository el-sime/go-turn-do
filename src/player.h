#pragma once
#include "raylib.h"

typedef enum
{
    STATE_IDLE = 0,
    STATE_RUNNING,
    STATE_JUMPING,
    STATE_SLIDING,
    STATE_CHOOSING // <-- not sure about this
} PlayerState;

typedef enum
{
    ACTION_NONE = 0,
    ACTION_JUMP,
    ACTION_CROUCH,
    ACTION_SLIDE
} PlayerAction;

const char *actions[4] = {
    "",
    "JUMP",
    "CROUCH",
    "SLIDE"
};

const float playerGraceTime = 1.5f;

typedef struct Player{
    Texture2D texture;
    Vector2 direction;
    Vector2 velocity;
    float health;
    float graceCounter;
    bool isHurting;
} Player;

Player InitPlayer()
{
    Player player;
    player.graceCounter = 0.f;
    player.texture = LoadTexture("resources/scarfy.png");
    player.direction.x = 1.f;
    player.direction.y = 0.f;
    player.velocity.x = 0.f;
    player.velocity.y = 0.f;
    player.health = 3.f;
    player.isHurting = false;
    return player;
}

void HurtPlayer(Player *player)
{
    player->velocity.x = 0;
    player->health -= 0.5;
    player->isHurting = true;
}
