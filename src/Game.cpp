#include "Game.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace {
constexpr float WALK_TICK = .20f;
constexpr float RUN_TICK = .12f;
constexpr int LEVELS = 4;

Action fromKey(sf::Keyboard::Key key) {
    using Key = sf::Keyboard::Key;
    if (key == Key::W || key == Key::Up) return Action::Up;
    if (key == Key::S || key == Key::Down) return Action::Down;
    if (key == Key::A || key == Key::Left) return Action::Left;
    if (key == Key::D || key == Key::Right) return Action::Right;
    return Action::Wait;
}

Action heldKey() {
    using Key = sf::Keyboard::Key;
    for (Key key : {Key::W, Key::Up, Key::S, Key::Down, Key::A, Key::Left, Key::D, Key::Right}) {
        if (sf::Keyboard::isKeyPressed(key)) return fromKey(key);
    }
    return Action::Wait;
}

bool running() {
    return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift)
        || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift);
}

Action runAction(Action action) {
    switch (action) {
        case Action::Up: return Action::RunUp;
        case Action::Down: return Action::RunDown;
        case Action::Left: return Action::RunLeft;
        case Action::Right: return Action::RunRight;
        default: return action;
    }
}
}

Game::Game(std::filesystem::path base)
    : base_(std::move(base)),
      window_(sf::VideoMode({768u, 624u}), "ECHO//SHIFT", sf::Style::Titlebar | sf::Style::Close) {
    window_.setFramerateLimit(60);
    if (!font_.openFromFile(base_ / "assets" / "DejaVuSans.ttf")) {
        throw std::runtime_error("Cannot load assets/DejaVuSans.ttf");
    }
    assets_.load(base_);

    std::ifstream save(base_ / "save.txt");
    if (!(save >> unlocked_) || unlocked_ < 1 || unlocked_ > LEVELS) unlocked_ = 1;
}

void Game::open(int level) {
    level_ = level;
    queued_ = Action::Wait;
    assets_.setRegion(level);
    world_.load(base_ / "levels" / ("level" + std::to_string(level) + ".txt"));
}

void Game::handleKey(sf::Keyboard::Key key) {
    using Key = sf::Keyboard::Key;
    if (screen_ == Screen::MainMenu) {
        if (key == Key::Enter || key == Key::Space) {
            open(unlocked_);
            screen_ = Screen::Playing;
        } else if (key == Key::N) {
            world_.resetCampaign();
            unlocked_ = 1;
            std::ofstream(base_ / "save.txt") << unlocked_;
            open(unlocked_);
            screen_ = Screen::Playing;
        } else if (key >= Key::Num1 && key <= Key::Num4) {
            const int selected = static_cast<int>(key) - static_cast<int>(Key::Num1) + 1;
            if (selected <= unlocked_) {
                open(selected);
                screen_ = Screen::Playing;
            }
        } else if (key == Key::Escape) {
            window_.close();
        }
        return;
    }

    if (screen_ == Screen::Paused) {
        if (key == Key::Escape || key == Key::P) screen_ = Screen::Playing;
        else if (key == Key::Backspace) { world_.restart(); screen_ = Screen::Playing; }
        else if (key == Key::Q) window_.close();
        return;
    }

    if (screen_ == Screen::Victory) {
        if (key == Key::Enter || key == Key::N) {
            if (level_ < LEVELS) {
                open(level_ + 1);
                screen_ = Screen::Playing;
            } else {
                screen_ = Screen::Complete;
            }
        } else if (key == Key::Escape) {
            screen_ = Screen::MainMenu;
        }
        return;
    }

    if (screen_ == Screen::Complete) {
        if (key == Key::Enter) screen_ = Screen::MainMenu;
        else if (key == Key::Escape) window_.close();
        return;
    }

    if (key == Key::Escape || key == Key::P) {
        screen_ = Screen::Paused;
    } else if (key == Key::Backspace) {
        world_.restart();
        queued_ = Action::Wait;
    } else if (key == Key::R) {
        if (world_.recording() && queued_ != Action::Wait) world_.step(queued_);
        queued_ = Action::Wait;
        world_.toggleRecord();
    } else if (key == Key::E) {
        queued_ = Action::Interact;
    } else if (key >= Key::Num1 && key <= Key::Num4) {
        const int selected = static_cast<int>(key) - static_cast<int>(Key::Num1) + 1;
        if (selected <= unlocked_) open(selected);
    } else if (fromKey(key) != Action::Wait) {
        queued_ = fromKey(key);
    }
}

void Game::render() {
    window_.clear({17, 18, 22});

    if (screen_ == Screen::MainMenu) {
        for (int y = 0; y < 13; ++y) {
            for (int x = 0; x < 16; ++x) {
                const SpriteId tile = (x == 0 || y == 0 || x == 15 || y == 12)
                    ? SpriteId::Wall : SpriteId::Floor;
                assets_.draw(window_, tile, {x * TILE, y * TILE});
            }
        }
        sf::RectangleShape panel({600.f, 410.f});
        panel.setPosition({84.f, 100.f});
        panel.setFillColor({17, 21, 28, 228});
        panel.setOutlineThickness(2.f);
        panel.setOutlineColor({163, 128, 79});
        window_.draw(panel);

        sf::Text title(font_, "ECHO // SHIFT", 48);
        title.setPosition({173.f, 151.f});
        title.setFillColor({226, 190, 123});
        window_.draw(title);
        sf::Text subtitle(font_, "THE UNDERGROUND RESONANCE", 18);
        subtitle.setPosition({220.f, 221.f});
        subtitle.setFillColor({107, 207, 199});
        window_.draw(subtitle);
        sf::Text menu(font_,
            "ENTER   CONTINUE       N   NEW EXPEDITION\n\n1 - 4   SELECT AN UNLOCKED REGION\n\n"
            "WASD / ARROWS   MOVE       SHIFT   RUN\nR   RECORD / RELEASE ECHO       E   INTERACT\nP   PAUSE       BACKSPACE   RESTART",
            18);
        menu.setPosition({153.f, 292.f});
        menu.setFillColor({226, 219, 201});
        window_.draw(menu);
    } else if (screen_ == Screen::Complete) {
        sf::Text complete(font_, "THE VAULT IS SILENT", 38);
        complete.setPosition({150.f, 220.f});
        complete.setFillColor({226, 190, 123});
        window_.draw(complete);
        sf::Text returnText(font_, "Your expedition is complete.\nPress ENTER for the title screen.", 20);
        returnText.setPosition({214.f, 300.f});
        returnText.setFillColor({226, 219, 201});
        window_.draw(returnText);
    } else {
        world_.render(window_, assets_);
        sf::RectangleShape hud({768.f, 144.f});
        hud.setPosition({0.f, 480.f});
        hud.setFillColor({20, 23, 31});
        window_.draw(hud);
        sf::Text region(font_, world_.title(), 21);
        region.setPosition({20.f, 488.f});
        region.setFillColor({226, 190, 123});
        window_.draw(region);
        sf::Text status(font_, world_.status(), 16);
        status.setPosition({20.f, 520.f});
        status.setFillColor({150, 224, 214});
        window_.draw(status);
        sf::Text checkpoint(font_, "CHECKPOINT  " + std::to_string(world_.checkpointPosition().x)
            + ", " + std::to_string(world_.checkpointPosition().y), 14);
        checkpoint.setPosition({20.f, 549.f});
        checkpoint.setFillColor({199, 183, 147});
        window_.draw(checkpoint);
        sf::Text controls(font_,
            "WASD / ARROWS MOVE   SHIFT RUN   R RECORD   E INTERACT   P PAUSE   BACKSPACE RESTART", 13);
        controls.setPosition({20.f, 582.f});
        controls.setFillColor({194, 190, 177});
        window_.draw(controls);

        if (screen_ == Screen::Paused || screen_ == Screen::Victory) {
            sf::RectangleShape shade({768.f, 480.f});
            shade.setFillColor({8, 10, 16, 200});
            window_.draw(shade);
            const std::string text = screen_ == Screen::Paused
                ? "PAUSED\nP / ESC RESUME     BACKSPACE RESTART     Q QUIT"
                : (level_ < LEVELS ? "REGION COMPLETE\nENTER / N CONTINUE"
                                   : "FINAL REGION COMPLETE\nENTER TO FINISH");
            sf::Text overlay(font_, text, 25);
            overlay.setPosition({107.f, 200.f});
            overlay.setFillColor({239, 216, 167});
            window_.draw(overlay);
        }
    }
    window_.display();
}

void Game::run() {
    sf::Clock clock;
    float accumulator = 0.f;
    while (window_.isOpen()) {
        while (const auto event = window_.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window_.close();
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) handleKey(key->code);
        }

        const float dt = std::min(clock.restart().asSeconds(), .25f);
        if (screen_ == Screen::Playing) {
            accumulator += dt;
            const float interval = running() ? RUN_TICK : WALK_TICK;
            while (accumulator >= interval && screen_ == Screen::Playing) {
                Action action = queued_ != Action::Wait
                    ? queued_ : (window_.hasFocus() ? heldKey() : Action::Wait);
                if (running()) action = runAction(action);
                world_.step(action);
                queued_ = Action::Wait;
                accumulator -= interval;
                if (world_.won()) {
                    if (level_ < LEVELS && unlocked_ == level_) {
                        unlocked_ = level_ + 1;
                        std::ofstream(base_ / "save.txt") << unlocked_;
                    }
                    screen_ = Screen::Victory;
                }
            }
        } else {
            accumulator = 0.f;
        }

        world_.update(dt);
        if (window_.isOpen()) render();
    }
}
