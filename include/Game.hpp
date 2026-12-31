#pragma once
#include "World.hpp"

class Game {
public:
    explicit Game(std::filesystem::path base);
    void run();
private:
    void open(int level);
    void handleKey(sf::Keyboard::Key key);
    void render();
    std::filesystem::path base_;
    sf::RenderWindow window_;
    sf::Font font_;
    World world_;
    int level_{1}, unlocked_{1};
    Action queued_{Action::Wait};
};
