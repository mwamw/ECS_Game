#include "SDL_main.h"
#include "game.hpp"

int main(int argc, char* argv[]){
    Game game(1200,800);
    if(!game.initialize()){
        return -1;

    }
    game.runloop();
    game.cleanup();
    return 0;
}