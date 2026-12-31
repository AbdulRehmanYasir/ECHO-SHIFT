#pragma once
#include "Entities.hpp"
#include <filesystem>
#include <memory>
#include <string>

// Game rules only: no window, so it can be tested.
class World {
public:
    void load(const std::filesystem::path& file);   // throws std::runtime_error
    void restart();
    void step(Action a);                            // one fixed tick
    bool toggleRecord();                            // false if refused
    void update(float dt);
    void render(sf::RenderWindow& w) const;
    bool won() const { return won_; }
    bool recording() const { return recorder_.recording(); }
    unsigned ticks() const { return tick_; }
    Vec2 playerPosition() const { return player_.position(); }
    const std::string& title() const { return title_; }
    std::string status() const;
private:
    template <class T> void add(Vec2 p) { objects_.push_back(std::make_unique<T>(p)); }
    bool blocked(Vec2 p) const;
    void refresh();
    std::filesystem::path file_;
    std::string title_;
    std::vector<std::string> map_;
    std::vector<std::unique_ptr<InteractiveObject>> objects_;   // polymorphic collection
    Player player_{{1, 1}};
    Vec2 start_;
    Recorder recorder_;
    std::unique_ptr<Echo> echo_;
    unsigned tick_{};
    bool won_{};
};
