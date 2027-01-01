#pragma once

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <functional>
#include <memory>
#include <vector>

constexpr float TILE = 48.f;

struct Vec2 {
    int x{}, y{};
    Vec2 operator+(Vec2 other) const { return {x + other.x, y + other.y}; }
    Vec2 operator-(Vec2 other) const { return {x - other.x, y - other.y}; }
    bool operator==(Vec2 other) const { return x == other.x && y == other.y; }
    bool operator!=(Vec2 other) const { return !(*this == other); }
};

enum class Action {
    Wait, Up, Down, Left, Right, Interact,
    RunUp, RunDown, RunLeft, RunRight
};
using MoveRule = std::function<bool(Vec2, Vec2)>;

enum class SpriteId {
    Floor, Wall, Crate, Stone, PlateOff, PlateOn, GateClosed, GateOpen,
    SpikesOff, SpikesOn, CheckpointOff, CheckpointOn, ChestClosed, ChestOpen,
    Gold, Diamond, Key, Portal, LaserOff, LaserOn, SwitchOff, SwitchOn,
    Artifact, SecretWall, Fire, FallingRock, Pit, Glow, ArtifactStand, Count
};

class TextureAssets {
public:
    void load(const std::filesystem::path& base);
    void draw(sf::RenderWindow& window, SpriteId sprite, sf::Vector2f position,
              float scale = 1.f, sf::Color tint = sf::Color::White) const;
    void drawCharacter(sf::RenderWindow& window, sf::Vector2f position,
                       int direction, int frame, bool echo) const;
    void setRegion(int region) { region_ = region; }
private:
    sf::Texture world_;
    sf::Texture characters_;
    int region_{1};
};

class GameObject {
public:
    explicit GameObject(Vec2 position) : pos_(position) {}
    virtual ~GameObject() = default;
    virtual void update(float dt) = 0;
    virtual void render(sf::RenderWindow& window, const TextureAssets& assets) const = 0;
    Vec2 position() const { return pos_; }
    void moveTo(Vec2 position) { pos_ = position; }
protected:
    Vec2 pos_;
};

class Character : public GameObject {
public:
    explicit Character(Vec2 position);
    void perform(Action action, const MoveRule& canMove);
    void warp(Vec2 position);
    void update(float dt) override;
    void render(sf::RenderWindow& window, const TextureAssets& assets) const override {
        render(window, assets, false);
    }
    void render(sf::RenderWindow& window, const TextureAssets& assets, bool echo) const;
private:
    sf::Vector2f drawn_;
    float time_{};
    int direction_{};
    bool moving_{};
    float movementSpeed_{TILE * 5.f};
};

class Player : public Character {
public:
    using Character::Character;
};

class Recorder {
public:
    static constexpr std::size_t LIMIT = 100;
    void start(Vec2 origin) { origin_ = origin; actions_.clear(); on_ = true; }
    void add(Action action) { if (on_ && !full()) actions_.push_back(action); }
    bool stop();
    void clear() { on_ = false; actions_.clear(); }
    bool recording() const { return on_; }
    bool full() const { return actions_.size() >= LIMIT; }
    Vec2 origin() const { return origin_; }
    const std::vector<Action>& actions() const { return actions_; }
private:
    std::vector<Action> actions_;
    Vec2 origin_{};
    bool on_{};
};

class Echo : public Character {
public:
    Echo(Vec2 start, std::vector<Action> actions)
        : Character(start), actions_(std::move(actions)) {}
    void step(const MoveRule& canMove);
    Action next() const { return finished() ? Action::Wait : actions_[next_]; }
    bool finished() const { return next_ >= actions_.size(); }
private:
    std::vector<Action> actions_;
    std::size_t next_{};
};

class InteractiveObject : public GameObject {
public:
    using GameObject::GameObject;
    void setActive(bool active) { active_ = active; }
    bool active() const { return active_; }
    void update(float dt) override { time_ += dt; }
protected:
    bool active_{};
    float time_{};
};

class PressurePlate : public InteractiveObject {
public:
    PressurePlate(Vec2 position, char group) : InteractiveObject(position), group_(group) {}
    char group() const { return group_; }
    void render(sf::RenderWindow&, const TextureAssets&) const override;
private:
    char group_{};
};

class Door : public InteractiveObject {
public:
    Door(Vec2 position, char group) : InteractiveObject(position), group_(group) {}
    char group() const { return group_; }
    void render(sf::RenderWindow&, const TextureAssets&) const override;
private:
    char group_{};
};

class ExitPortal : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class Switch : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void toggle() { active_ = !active_; }
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class LaserBarrier : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class SpikeTrap : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class FireTrap : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class FallingRock : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class Checkpoint : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class MovableWeight : public InteractiveObject {
public:
    MovableWeight(Vec2 position, bool isStone)
        : InteractiveObject(position), isStone_(isStone),
          drawn_((position.x + .5f) * TILE, (position.y + .5f) * TILE) {}
    bool heavy() const { return isStone_; }
    void moveTo(Vec2 position);
    void update(float dt) override;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
private:
    bool isStone_{};
    sf::Vector2f drawn_;
};

class Treasure : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class Diamond : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class Key : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class LockedDoor : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class TreasureCabinet : public InteractiveObject {
public:
    TreasureCabinet(Vec2 position, bool requiresKey)
        : InteractiveObject(position), requiresKey_(requiresKey) {}
    bool requiresKey() const { return requiresKey_; }
    void render(sf::RenderWindow&, const TextureAssets&) const override;
private:
    bool requiresKey_{};
};

class ArtifactDisplay : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};

class SecretPassage : public InteractiveObject {
public:
    using InteractiveObject::InteractiveObject;
    void render(sf::RenderWindow&, const TextureAssets&) const override;
};
