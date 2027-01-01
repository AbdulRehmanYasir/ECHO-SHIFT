#include "Entities.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
sf::Vector2f tileTopLeft(Vec2 position) {
    return {static_cast<float>(position.x) * TILE, static_cast<float>(position.y) * TILE};
}

sf::Vector2f tileCentre(Vec2 position) {
    return {(position.x + .5f) * TILE, (position.y + .5f) * TILE};
}
}

void TextureAssets::load(const std::filesystem::path& base) {
    if (!world_.loadFromFile(base / "assets" / "tiles" / "world.png")) {
        throw std::runtime_error("Cannot load assets/tiles/world.png");
    }
    if (!characters_.loadFromFile(base / "assets" / "characters" / "adventurer.png")) {
        throw std::runtime_error("Cannot load assets/characters/adventurer.png");
    }
}

void TextureAssets::draw(sf::RenderWindow& window, SpriteId spriteId,
                         sf::Vector2f position, float scale, sf::Color tint) const {
    const int spriteNumber = static_cast<int>(spriteId);
    sf::Sprite sprite(world_);
    sprite.setTextureRect(sf::IntRect({(spriteNumber % 8) * 48, (spriteNumber / 8) * 48}, {48, 48}));
    sprite.setPosition(position);
    sprite.setScale({scale, scale});
    sf::Color regionTint = sf::Color::White;
    if (region_ == 2) regionTint = {219, 239, 218};
    else if (region_ == 3) regionTint = {207, 220, 246};
    else if (region_ == 4) regionTint = {239, 211, 250};
    sprite.setColor({
        static_cast<std::uint8_t>(static_cast<unsigned>(tint.r) * regionTint.r / 255),
        static_cast<std::uint8_t>(static_cast<unsigned>(tint.g) * regionTint.g / 255),
        static_cast<std::uint8_t>(static_cast<unsigned>(tint.b) * regionTint.b / 255),
        tint.a
    });
    window.draw(sprite);
}

void TextureAssets::drawCharacter(sf::RenderWindow& window, sf::Vector2f position,
                                  int direction, int frame, bool echo) const {
    const int row = std::clamp(direction, 0, 3) + (echo ? 4 : 0);
    const int column = std::clamp(frame, 0, 3);
    sf::Sprite sprite(characters_);
    sprite.setTextureRect(sf::IntRect({column * 48, row * 48}, {48, 48}));
    sprite.setPosition({position.x - TILE / 2.f, position.y - TILE / 2.f});
    window.draw(sprite);
}

Character::Character(Vec2 position)
    : GameObject(position), drawn_(tileCentre(position)) {}

void Character::perform(Action action, const MoveRule& canMove) {
    static const Vec2 directions[] = {
        {0, 0}, {0, -1}, {0, 1}, {-1, 0}, {1, 0}, {0, 0},
        {0, -1}, {0, 1}, {-1, 0}, {1, 0}
    };
    static const int facing[] = {0, 1, 0, 2, 3, 0, 1, 0, 2, 3};
    const int actionIndex = static_cast<int>(action);
    if (actionIndex < 0 || actionIndex >= 10) return;
    if (actionIndex >= 6 && actionIndex < 10) movementSpeed_ = TILE * 8.3f;
    else movementSpeed_ = TILE * 5.f;
    if (action != Action::Wait && action != Action::Interact) {
        direction_ = facing[actionIndex];
        Vec2 destination = pos_ + directions[actionIndex];
        moving_ = false;
        if (canMove(pos_, destination)) {
            pos_ = destination;
            moving_ = true;
        }
    }
}

void Character::warp(Vec2 position) {
    pos_ = position;
    drawn_ = tileCentre(position);
    moving_ = false;
}

void Character::update(float dt) {
    time_ += dt;
    const sf::Vector2f target = tileCentre(pos_);
    const sf::Vector2f delta = target - drawn_;
    const float distance = std::hypot(delta.x, delta.y);
    const float amount = movementSpeed_ * dt;
    if (distance <= amount || distance < .5f) {
        drawn_ = target;
        moving_ = false;
    } else {
        drawn_ += delta * (amount / distance);
    }
}

void Character::render(sf::RenderWindow& window, const TextureAssets& assets, bool echo) const {
    const int frame = moving_ ? static_cast<int>(time_ * 10.f) % 4
                              : static_cast<int>(time_ * 2.f) % 4;
    assets.drawCharacter(window, drawn_, direction_, frame, echo);
}

bool Recorder::stop() {
    on_ = false;
    return std::any_of(actions_.begin(), actions_.end(), [](Action action) {
        return action != Action::Wait;
    });
}

void Echo::step(const MoveRule& canMove) {
    if (next_ < actions_.size()) perform(actions_[next_++], canMove);
}

void PressurePlate::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, active_ ? SpriteId::PlateOn : SpriteId::PlateOff, tileTopLeft(pos_));
}

void Door::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, active_ ? SpriteId::GateOpen : SpriteId::GateClosed, tileTopLeft(pos_));
}

void ExitPortal::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, SpriteId::Portal, tileTopLeft(pos_));
}

void Switch::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, active_ ? SpriteId::SwitchOn : SpriteId::SwitchOff, tileTopLeft(pos_));
}

void LaserBarrier::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, active_ ? SpriteId::LaserOn : SpriteId::LaserOff, tileTopLeft(pos_));
}

void SpikeTrap::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, active_ ? SpriteId::SpikesOn : SpriteId::SpikesOff, tileTopLeft(pos_));
}

void FireTrap::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, SpriteId::Fire, tileTopLeft(pos_));
}

void FallingRock::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, SpriteId::FallingRock, tileTopLeft(pos_));
}

void Checkpoint::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, active_ ? SpriteId::CheckpointOn : SpriteId::CheckpointOff, tileTopLeft(pos_));
}

void MovableWeight::moveTo(Vec2 position) {
    pos_ = position;
}

void MovableWeight::update(float dt) {
    time_ += dt;
    const sf::Vector2f target = tileCentre(pos_);
    const sf::Vector2f delta = target - drawn_;
    const float distance = std::hypot(delta.x, delta.y);
    const float amount = TILE * 6.f * dt;
    if (distance <= amount || distance < .5f) drawn_ = target;
    else drawn_ += delta * (amount / distance);
}

void MovableWeight::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, isStone_ ? SpriteId::Stone : SpriteId::Crate,
                {drawn_.x - TILE / 2.f, drawn_.y - TILE / 2.f});
}

void Treasure::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    if (!active_) assets.draw(window, SpriteId::Gold, tileTopLeft(pos_));
}

void Diamond::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    if (!active_) assets.draw(window, SpriteId::Diamond, tileTopLeft(pos_));
}

void Key::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    if (!active_) assets.draw(window, SpriteId::Key, tileTopLeft(pos_));
}

void LockedDoor::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, active_ ? SpriteId::GateOpen : SpriteId::GateClosed, tileTopLeft(pos_));
}

void TreasureCabinet::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, active_ ? SpriteId::ChestOpen : SpriteId::ChestClosed, tileTopLeft(pos_));
}

void ArtifactDisplay::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    assets.draw(window, SpriteId::ArtifactStand, tileTopLeft(pos_));
    if (active_) assets.draw(window, SpriteId::Artifact, tileTopLeft(pos_));
}

void SecretPassage::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    if (!active_) assets.draw(window, SpriteId::SecretWall, tileTopLeft(pos_));
}
