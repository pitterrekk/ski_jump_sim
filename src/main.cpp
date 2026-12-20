#include <iostream>
#include <memory>
#include "Core/Game.hpp"
#include "States/MainMenuState.hpp"

int main()
{
    try {
        Game game;
        game.states().push(std::make_unique<MainMenuState>(game));
        game.run();
    } catch (const std::exception& e) { // np. brak czcionki
        std::cerr << e.what() << '\n';
        return 1;
    }
}
