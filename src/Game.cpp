#include "Game.hpp"
#include <fstream>
#include <stdexcept>

namespace {
constexpr float TICK = .15f;
constexpr int LEVELS = 3;
Action fromKey(sf::Keyboard::Key k) {
    using K = sf::Keyboard::Key;
    if (k == K::W || k == K::Up) return Action::Up;
    if (k == K::S || k == K::Down) return Action::Down;
    if (k == K::A || k == K::Left) return Action::Left;
    if (k == K::D || k == K::Right) return Action::Right;
    return Action::Wait;
}
Action heldKey() {
    using K = sf::Keyboard::Key;
    for (K k : {K::W, K::Up, K::S, K::Down, K::A, K::Left, K::D, K::Right})
        if (sf::Keyboard::isKeyPressed(k)) return fromKey(k);
    return Action::Wait;
}
}

Game::Game(std::filesystem::path base)
    : base_(std::move(base)),
      window_(sf::VideoMode({768u, 560u}), "ECHO//SHIFT", sf::Style::Titlebar | sf::Style::Close) {
    window_.setFramerateLimit(60);
    if (!font_.openFromFile(base_ / "assets/DejaVuSans.ttf")) throw std::runtime_error("Missing font in assets");
    std::ifstream save(base_ / "save.txt");          // missing or corrupt file: level 1
    if (!(save >> unlocked_) || unlocked_ < 1 || unlocked_ > LEVELS) unlocked_ = 1;
    open(unlocked_);
}

void Game::open(int level) {
    level_ = level;
    queued_ = Action::Wait;
    world_.load(base_ / "levels" / ("level" + std::to_string(level) + ".txt"));
}

void Game::handleKey(sf::Keyboard::Key key) {
    using K = sf::Keyboard::Key;
    if (key == K::Escape) window_.close();
    else if (key == K::Backspace) { world_.restart(); queued_ = Action::Wait; }
    else if (key == K::R) {
        if (world_.recording() && queued_ != Action::Wait) world_.step(queued_);   // keep last tap
        queued_ = Action::Wait;
        world_.toggleRecord();
    } else if (key == K::E) queued_ = Action::Interact;
    else if (key == K::N && world_.won() && level_ < LEVELS) open(level_ + 1);
    else if (key >= K::Num1 && key <= K::Num3) {
        int n = static_cast<int>(key) - static_cast<int>(K::Num1) + 1;
        if (n <= unlocked_) open(n);
    } else if (fromKey(key) != Action::Wait) queued_ = fromKey(key);
}

void Game::render() {
    window_.clear({10, 14, 30});
    world_.render(window_);
    std::string text = world_.title() + "   |   " + world_.status() + "\n"
        + (world_.won() ? (level_ < LEVELS ? "Level complete. Press N." : "All three levels complete.")
                        : "Plates need weight, switches need E. All must be on to open the door.")
        + "\nMove WASD/arrows  R record  E use  Backspace reset  1-3 level  Esc quit";
    sf::Text t(font_, text, 15);
    t.setPosition({16.f, 488.f});
    t.setFillColor(world_.recording() ? sf::Color(255, 110, 130) : sf::Color(170, 225, 255));
    window_.draw(t);
    window_.display();
}

void Game::run() {
    sf::Clock clock;
    float acc = 0;
    while (window_.isOpen()) {
        while (const auto event = window_.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window_.close();
            else if (const auto* k = event->getIf<sf::Event::KeyPressed>()) handleKey(k->code);
        }
        float dt = std::min(clock.restart().asSeconds(), .25f);
        for (acc += dt; acc >= TICK; acc -= TICK) {
            world_.step(queued_ != Action::Wait ? queued_ : (window_.hasFocus() ? heldKey() : Action::Wait));
            queued_ = Action::Wait;
            if (world_.won() && level_ < LEVELS && unlocked_ == level_) {
                unlocked_ = level_ + 1;
                std::ofstream(base_ / "save.txt") << unlocked_;
            }
        }
        world_.update(dt);
        if (window_.isOpen()) render();
    }
}
