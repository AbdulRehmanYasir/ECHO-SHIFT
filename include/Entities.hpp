#pragma once
#include <SFML/Graphics.hpp>
#include <functional>
#include <vector>

constexpr float TILE = 48.f;

// Operator overloading: grid position
struct Vec2 {
    int x{}, y{};
    Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    bool operator==(Vec2 o) const { return x == o.x && y == o.y; }
    bool operator!=(Vec2 o) const { return !(*this == o); }
};
enum class Action { Wait, Up, Down, Left, Right, Interact };
using Blocked = std::function<bool(Vec2)>;

class GameObject {                       // abstraction
public:
    explicit GameObject(Vec2 p) : pos_(p) {}
    virtual ~GameObject() = default;
    virtual void update(float dt) = 0;
    virtual void render(sf::RenderWindow& w) const = 0;
    Vec2 position() const { return pos_; }
protected:
    Vec2 pos_;
};

class Character : public GameObject {    // shared movement and drawing
public:
    Character(Vec2 p, sf::Color suit, sf::Color glow);
    void perform(Action a, const Blocked& blocked);
    void warp(Vec2 p);
    void update(float dt) override;
    void render(sf::RenderWindow& w) const override;
protected:
    sf::Vector2f drawn_;                 // smoothed pixel position
    float time_{};
private:
    sf::Color suit_, glow_;
    float facing_{};
    bool moving_{};
};

class Player : public Character {
public:
    explicit Player(Vec2 p) : Character(p, {32, 48, 92}, {60, 230, 255}) {}
};

class Recorder {                         // encapsulation
public:
    static constexpr std::size_t LIMIT = 100;   // 15 s at 150 ms per tick
    void start(Vec2 origin) { origin_ = origin; actions_.clear(); on_ = true; }
    void add(Action a) { if (on_ && !full()) actions_.push_back(a); }
    bool stop();                         // false if nothing but waiting
    void clear() { on_ = false; actions_.clear(); }
    bool recording() const { return on_; }
    bool full() const { return actions_.size() >= LIMIT; }
    Vec2 origin() const { return origin_; }
    const std::vector<Action>& actions() const { return actions_; }
private:
    std::vector<Action> actions_;
    Vec2 origin_;
    bool on_{};
};

class Echo : public Character {
public:
    Echo(Vec2 start, std::vector<Action> actions)
        : Character(start, {150, 80, 220, 170}, {215, 160, 255, 210}), actions_(std::move(actions)) {}
    void step(const Blocked& blocked) { if (next_ < actions_.size()) perform(actions_[next_++], blocked); }
    void render(sf::RenderWindow& w) const override;   // adds hologram particles
    Action next() const { return finished() ? Action::Wait : actions_[next_]; }
    bool finished() const { return next_ >= actions_.size(); }
private:
    std::vector<Action> actions_;
    std::size_t next_{};
};

class InteractiveObject : public GameObject {
public:
    using GameObject::GameObject;
    void setActive(bool a) { active_ = a; }
    bool active() const { return active_; }
    void update(float dt) override { time_ += dt; }
protected:
    void tile(sf::RenderWindow& w, float inset, sf::Color fill, sf::Color edge) const;
    bool active_{};
    float time_{};
};
class PressurePlate : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow& w) const override;
};
class Door : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow& w) const override;
};
class ExitPortal : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow& w) const override;
};
class Switch : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void toggle() { active_ = !active_; }
    void render(sf::RenderWindow& w) const override;
};
class LaserBarrier : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow& w) const override;
};
