#ifndef GAME_H
#define GAME_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdbool.h>

// --- 游戏常量配置 ---
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600
#define BIRD_WIDTH 34
#define BIRD_HEIGHT 24
#define PIPE_WIDTH 60
#define PIPE_COUNT 3        // 屏幕中同时存在的障碍物数量
#define PIPE_SPACING 300    // 障碍物之间的水平间距
#define GRAVITY 0.6f
#define JUMP_STRENGTH -9.0f
#define SCORE_FILE "ranking.txt"

// --- 颜色定义 (RGBA) ---
static const SDL_Color COLOR_RED = {255, 0, 0, 255};
static const SDL_Color COLOR_WHITE = {255, 255, 255, 255};
static const SDL_Color COLOR_BLACK = {0, 0, 0, 255};
static const SDL_Color COLOR_GRAY = {50, 50, 50, 255};

// --- 枚举定义 ---
typedef enum {
    STATE_MENU,
    STATE_PLAYING,
    STATE_GAME_OVER
} GameState;

typedef enum {
    MODE_EASY,
    MODE_HARD
} Difficulty;

// 障碍物类型
typedef enum {
    PIPE_BOTH,      // 上下都有
    PIPE_TOP_ONLY,  // 只有上面
    PIPE_BOTTOM_ONLY// 只有下面
} PipeType;

// --- 结构体定义 ---
typedef struct {
    float x, y;
    float velocityY;
} Bird;

typedef struct {
    float x;
    float gapY;       // 缝隙起始Y坐标
    float gapHeight;  // 缝隙高度
    PipeType type;
    bool passed;      // 是否已被小鸟通过并计分
} Pipe;

typedef struct {
    Bird bird;
    Pipe pipes[PIPE_COUNT];
    int score;
    int highScores[5]; // 前5名
    GameState state;
    Difficulty difficulty;
    bool running;
    
    // 渲染资源
    SDL_Window* window;
    SDL_Renderer* renderer;
    TTF_Font* fontSmall;
    TTF_Font* fontLarge;
} GameContext;

// --- 函数声明 ---
bool initSDL(GameContext* game);
void closeSDL(GameContext* game);
void initGameLogic(GameContext* game);
void resetRound(GameContext* game); // 重置单局游戏
void handleInput(GameContext* game);
void updateGame(GameContext* game);
void renderGame(GameContext* game);
void loadRankings(GameContext* game);
void saveRankings(GameContext* game);

#endif