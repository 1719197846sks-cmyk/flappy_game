#include "game.h"

int main(int argc, char* argv[]) {
    GameContext game;
    
    // 1. 初始化
    if (!initSDL(&game)) {
        return 1;
    }
    
    initGameLogic(&game);

    // 2. 主循环
    while (game.running) {
        // 记录开始时间以控制帧率
        Uint32 frameStart = SDL_GetTicks();

        handleInput(&game);
        updateGame(&game);
        renderGame(&game);

        // 简单的帧率控制 (约60FPS)
        Uint32 frameTime = SDL_GetTicks() - frameStart;
        if (frameTime < 16) {
            SDL_Delay(16 - frameTime);
        }
    }

    // 3. 清理
    closeSDL(&game);

    return 0;
}