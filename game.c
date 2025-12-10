#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

// 辅助函数：生成单个障碍物
static void resetPipe(GameContext* game, int index, float startX) {
    game->pipes[index].x = startX;
    game->pipes[index].passed = false;
    
    // 根据难度设定缝隙大小
    // 简单模式缝隙大(180)，困难模式缝隙小(140)
    game->pipes[index].gapHeight = (game->difficulty == MODE_EASY) ? 180 : 140;

    // 随机缝隙位置 (上下留出至少 80 像素的余地)
    int minGapY = 80;
    int maxGapY = SCREEN_HEIGHT - 80 - (int)game->pipes[index].gapHeight;
    game->pipes[index].gapY = minGapY + rand() % (maxGapY - minGapY);

    // 随机障碍物类型逻辑
    // 大多数是上下都有 (70%), 少数只有上或下 (各15%)
    int r = rand() % 100;
    if (r < 70) game->pipes[index].type = PIPE_BOTH;
    else if (r < 85) game->pipes[index].type = PIPE_TOP_ONLY;
    else game->pipes[index].type = PIPE_BOTTOM_ONLY;
}

// 辅助函数：绘制文本
static void renderText(GameContext* game, const char* text, int x, int y, TTF_Font* font, SDL_Color color, bool centerX) {
    SDL_Surface* surface = TTF_RenderUTF8_Solid(font, text, color);
    if (!surface) return;
    SDL_Texture* texture = SDL_CreateTextureFromSurface(game->renderer, surface);
    
    SDL_Rect dst = {x, y, surface->w, surface->h};
    if (centerX) {
        dst.x = x - surface->w / 2;
    }
    
    SDL_RenderCopy(game->renderer, texture, NULL, &dst);
    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
}

// --- 核心功能实现 ---

bool initSDL(GameContext* game) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL Init Error: %s\n", SDL_GetError());
        return false;
    }
    if (TTF_Init() == -1) {
        printf("TTF Init Error: %s\n", TTF_GetError());
        return false;
    }

    game->window = SDL_CreateWindow("Red Bird Challenge", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (!game->window) return false;

    game->renderer = SDL_CreateRenderer(game->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!game->renderer) return false;

    // 加载字体，必须确保同目录下有 font.ttf
    game->fontSmall = TTF_OpenFont("font.ttf", 20);
    game->fontLarge = TTF_OpenFont("font.ttf", 48);
    
    if (!game->fontSmall || !game->fontLarge) {
        printf("Failed to load font! Please ensure 'font.ttf' is present.\n");
        return false;
    }

    return true;
}

void closeSDL(GameContext* game) {
    if (game->fontSmall) TTF_CloseFont(game->fontSmall);
    if (game->fontLarge) TTF_CloseFont(game->fontLarge);
    if (game->renderer) SDL_DestroyRenderer(game->renderer);
    if (game->window) SDL_DestroyWindow(game->window);
    TTF_Quit();
    SDL_Quit();
}

void loadRankings(GameContext* game) {
    FILE* file = fopen(SCORE_FILE, "r");
    // 初始化为0
    for(int i=0; i<5; i++) game->highScores[i] = 0;

    if (file) {
        for (int i = 0; i < 5; i++) {
            if (fscanf(file, "%d", &game->highScores[i]) != 1) break;
        }
        fclose(file);
    }
}

void saveRankings(GameContext* game) {
    // 简单的插入排序将当前分数加入排行榜
    int currentScore = game->score;
    for (int i = 0; i < 5; i++) {
        if (currentScore > game->highScores[i]) {
            int temp = game->highScores[i];
            game->highScores[i] = currentScore;
            currentScore = temp; // 继续向下比较被挤下去的分数
        }
    }

    FILE* file = fopen(SCORE_FILE, "w");
    if (file) {
        for (int i = 0; i < 5; i++) {
            fprintf(file, "%d\n", game->highScores[i]);
        }
        fclose(file);
    }
}

void initGameLogic(GameContext* game) {
    srand((unsigned int)time(NULL));
    game->running = true;
    game->state = STATE_MENU;
    game->difficulty = MODE_EASY;
    loadRankings(game);
}

void resetRound(GameContext* game) {
    game->bird.x = 100;
    game->bird.y = SCREEN_HEIGHT / 2.0f;
    game->bird.velocityY = 0;
    game->score = 0;

    for (int i = 0; i < PIPE_COUNT; i++) {
        // 初始化障碍物，第一根在屏幕外，依次排列
        resetPipe(game, i, SCREEN_WIDTH + i * PIPE_SPACING);
    }
}

void handleInput(GameContext* game) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            game->running = false;
        } else if (e.type == SDL_KEYDOWN) {
            switch (game->state) {
                case STATE_MENU:
                    if (e.key.keysym.sym == SDLK_SPACE) {
                        game->state = STATE_PLAYING;
                        resetRound(game);
                    } else if (e.key.keysym.sym == SDLK_1) {
                        game->difficulty = MODE_EASY;
                    } else if (e.key.keysym.sym == SDLK_2) {
                        game->difficulty = MODE_HARD;
                    }
                    break;
                case STATE_PLAYING:
                    if (e.key.keysym.sym == SDLK_SPACE) {
                        game->bird.velocityY = JUMP_STRENGTH;
                    }
                    break;
                case STATE_GAME_OVER:
                    if (e.key.keysym.sym == SDLK_SPACE) {
                        game->state = STATE_MENU;
                    }
                    break;
            }
        }
    }
}

void updateGame(GameContext* game) {
    if (game->state != STATE_PLAYING) return;

    // 1. 小鸟物理
    game->bird.velocityY += GRAVITY;
    game->bird.y += game->bird.velocityY;

    // 小鸟碰撞箱
    SDL_Rect birdRect = { (int)game->bird.x, (int)game->bird.y, BIRD_WIDTH, BIRD_HEIGHT };

    // 2. 边界碰撞检测
    if (game->bird.y < 0 || game->bird.y + BIRD_HEIGHT > SCREEN_HEIGHT) {
        saveRankings(game);
        game->state = STATE_GAME_OVER;
        return;
    }

    // 3. 障碍物逻辑
    // 困难模式移动速度快(5.0), 简单模式慢(3.0)
    float speed = (game->difficulty == MODE_HARD) ? 5.0f : 3.0f;

    for (int i = 0; i < PIPE_COUNT; i++) {
        game->pipes[i].x -= speed;

        // 障碍物回收与循环生成
        if (game->pipes[i].x < -PIPE_WIDTH) {
            // 找到当前最远的障碍物位置
            float maxX = 0;
            for(int j=0; j<PIPE_COUNT; j++){
                if(game->pipes[j].x > maxX) maxX = game->pipes[j].x;
            }
            // 放在最远障碍物的后面
            resetPipe(game, i, maxX + PIPE_SPACING);
        }

        // --- 碰撞检测核心逻辑 ---
        bool collision = false;
        SDL_Rect pipeRect;

        // 检测上管
        if (game->pipes[i].type != PIPE_BOTTOM_ONLY) {
            pipeRect.x = (int)game->pipes[i].x;
            pipeRect.y = 0;
            pipeRect.w = PIPE_WIDTH;
            pipeRect.h = (int)game->pipes[i].gapY;
            if (SDL_HasIntersection(&birdRect, &pipeRect)) collision = true;
        }

        // 检测下管
        if (game->pipes[i].type != PIPE_TOP_ONLY) {
            pipeRect.x = (int)game->pipes[i].x;
            pipeRect.y = (int)(game->pipes[i].gapY + game->pipes[i].gapHeight);
            pipeRect.w = PIPE_WIDTH;
            pipeRect.h = SCREEN_HEIGHT - pipeRect.y;
            if (SDL_HasIntersection(&birdRect, &pipeRect)) collision = true;
        }

        if (collision) {
            saveRankings(game);
            game->state = STATE_GAME_OVER;
        }

        // --- 积分逻辑 ---
        // 如果小鸟通过了障碍物的右边缘，且该障碍物未被标记
        if (!game->pipes[i].passed && game->pipes[i].x + PIPE_WIDTH < game->bird.x) {
            game->score++;
            game->pipes[i].passed = true;
        }
    }
}

void renderGame(GameContext* game) {
    // 1. 绘制纯黑背景
    SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 255);
    SDL_RenderClear(game->renderer);

    // 2. 绘制障碍物 (红色)
    SDL_SetRenderDrawColor(game->renderer, 255, 0, 0, 255);
    
    // 如果是Play或GameOver状态，都需要画出当前的场景
    if (game->state == STATE_PLAYING || game->state == STATE_GAME_OVER) {
        for (int i = 0; i < PIPE_COUNT; i++) {
            // 画上管
            if (game->pipes[i].type != PIPE_BOTTOM_ONLY) {
                SDL_Rect topRect = {(int)game->pipes[i].x, 0, PIPE_WIDTH, (int)game->pipes[i].gapY};
                SDL_RenderFillRect(game->renderer, &topRect);
            }
            // 画下管
            if (game->pipes[i].type != PIPE_TOP_ONLY) {
                int bottomY = (int)(game->pipes[i].gapY + game->pipes[i].gapHeight);
                SDL_Rect bottomRect = {(int)game->pipes[i].x, bottomY, PIPE_WIDTH, SCREEN_HEIGHT - bottomY};
                SDL_RenderFillRect(game->renderer, &bottomRect);
            }
        }

        // 3. 绘制小鸟 (清晰模型)
        // 身体(红色)
        SDL_SetRenderDrawColor(game->renderer, 255, 0, 0, 255);
        SDL_Rect birdBody = {(int)game->bird.x, (int)game->bird.y, BIRD_WIDTH, BIRD_HEIGHT};
        SDL_RenderFillRect(game->renderer, &birdBody);
        
        // 眼睛(白色)，为了看清方向
        SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255);
        SDL_Rect eye = {(int)game->bird.x + BIRD_WIDTH - 10, (int)game->bird.y + 4, 6, 6};
        SDL_RenderFillRect(game->renderer, &eye);

        // 嘴巴(黄色)，增加辨识度
        SDL_SetRenderDrawColor(game->renderer, 255, 200, 0, 255);
        SDL_Rect beak = {(int)game->bird.x + BIRD_WIDTH, (int)game->bird.y + 8, 6, 8};
        SDL_RenderFillRect(game->renderer, &beak);

        // 左上角分数
        char scoreText[32];
        sprintf(scoreText, "Score: %d", game->score);
        renderText(game, scoreText, 10, 10, game->fontSmall, COLOR_WHITE, false);
    }

    // 4. UI 界面绘制
    if (game->state == STATE_MENU) {
        renderText(game, "FLAPPY RED BIRD", SCREEN_WIDTH/2, 100, game->fontLarge, COLOR_RED, true);
        
        renderText(game, "Select Difficulty:", SCREEN_WIDTH/2, 200, game->fontSmall, COLOR_WHITE, true);
        
        // 高亮显示选中的难度
        if(game->difficulty == MODE_EASY)
            renderText(game, "> [1] EASY MODE <", SCREEN_WIDTH/2, 240, game->fontSmall, COLOR_RED, true);
        else
            renderText(game, "[1] EASY MODE", SCREEN_WIDTH/2, 240, game->fontSmall, COLOR_GRAY, true);
            
        if(game->difficulty == MODE_HARD)
            renderText(game, "> [2] HARD MODE <", SCREEN_WIDTH/2, 270, game->fontSmall, COLOR_RED, true);
        else
            renderText(game, "[2] HARD MODE", SCREEN_WIDTH/2, 270, game->fontSmall, COLOR_GRAY, true);

        renderText(game, "Press SPACE to Start", SCREEN_WIDTH/2, 350, game->fontSmall, COLOR_WHITE, true);

        // 绘制排行榜
        renderText(game, "--- TOP 5 SCORES ---", SCREEN_WIDTH/2, 420, game->fontSmall, COLOR_WHITE, true);
        for(int i=0; i<5; i++) {
            char rankStr[32];
            sprintf(rankStr, "No.%d ....... %d", i+1, game->highScores[i]);
            renderText(game, rankStr, SCREEN_WIDTH/2, 450 + i*25, game->fontSmall, COLOR_WHITE, true);
        }
    }
    else if (game->state == STATE_GAME_OVER) {
        // 半透明背景框
        SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 200);
        SDL_Rect overlay = {SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 - 180, 400, 360};
        SDL_RenderFillRect(game->renderer, &overlay);
        
        // 红色边框
        SDL_SetRenderDrawColor(game->renderer, 255, 0, 0, 255);
        SDL_RenderDrawRect(game->renderer, &overlay);
        SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_NONE); // 还原

        renderText(game, "GAME OVER", SCREEN_WIDTH/2, SCREEN_HEIGHT/2 - 140, game->fontLarge, COLOR_RED, true);
        
        char finalScore[32];
        sprintf(finalScore, "Final Score: %d", game->score);
        renderText(game, finalScore, SCREEN_WIDTH/2, SCREEN_HEIGHT/2 - 60, game->fontSmall, COLOR_WHITE, true);

        renderText(game, "Ranking Board:", SCREEN_WIDTH/2, SCREEN_HEIGHT/2 - 10, game->fontSmall, COLOR_WHITE, true);
        for(int i=0; i<3; i++) { // 显示前3名
            char rankStr[32];
            sprintf(rankStr, "%d. %d", i+1, game->highScores[i]);
            renderText(game, rankStr, SCREEN_WIDTH/2, SCREEN_HEIGHT/2 + 20 + i*25, game->fontSmall, COLOR_WHITE, true);
        }

        renderText(game, "Press SPACE to Return", SCREEN_WIDTH/2, SCREEN_HEIGHT/2 + 130, game->fontSmall, COLOR_WHITE, true);
    }

    SDL_RenderPresent(game->renderer);
}