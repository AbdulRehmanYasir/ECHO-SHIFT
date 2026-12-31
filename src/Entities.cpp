#include "Entities.hpp"
#include <algorithm>
#include <cmath>

static sf::Vector2f centre(Vec2 p) { return {(p.x + .5f) * TILE, (p.y + .5f) * TILE}; }

Character::Character(Vec2 p, sf::Color suit, sf::Color glow)
    : GameObject(p), suit_(suit), glow_(glow) { drawn_ = centre(p); }

void Character::perform(Action a, const Blocked& blocked) {
    static const Vec2 dirs[] = {{0, 0}, {0, -1}, {0, 1}, {-1, 0}, {1, 0}, {0, 0}};
    Vec2 d = dirs[static_cast<int>(a)];
    if (d.x) facing_ = static_cast<float>(d.x);
    if (d.y) facing_ = 0;
    if (a != Action::Wait && !blocked(pos_ + d)) pos_ = pos_ + d;
}
void Character::warp(Vec2 p) { pos_ = p; drawn_ = centre(p); }

void Character::update(float dt) {
    time_ += dt;
    sf::Vector2f delta = centre(pos_) - drawn_;
    float dist = std::hypot(delta.x, delta.y), step = TILE / .15f * dt;
    moving_ = dist > .5f;
    drawn_ = dist <= step ? centre(pos_) : drawn_ + delta * (step / dist);
}

void Character::render(sf::RenderWindow& w) const {
    float bob = std::sin(time_ * (moving_ ? 18.f : 3.f)) * (moving_ ? 2.5f : 1.f);
    float swing = moving_ ? std::sin(time_ * 18.f) * 3.f : 0.f;
    auto box = [&](float x, float y, float sx, float sy, sf::Color c) {
        sf::RectangleShape r({sx, sy});
        r.setPosition({drawn_.x + x, drawn_.y + y});
        r.setFillColor(c);
        w.draw(r);
    };
    box(-15, -4 + bob, 30, 16, {70, 80, 105, suit_.a});          // backpack
    box(-10, 11 + swing, 8, 11, suit_);                          // boots and legs
    box(2, 11 - swing, 8, 11, suit_);
    box(-11, -5 + bob, 22, 19, suit_);                           // torso
    box(-3, 1 + bob, 6, 6, glow_);                               // chest reactor
    sf::CircleShape helmet(11.f);
    helmet.setOrigin({11.f, 11.f});
    helmet.setPosition({drawn_.x, drawn_.y - 12 + bob});
    helmet.setFillColor(suit_);
    helmet.setOutlineThickness(1.5f);
    helmet.setOutlineColor(glow_);
    w.draw(helmet);
    box(-7 + facing_ * 3, -15 + bob, 14, 6, glow_);              // visor
}

bool Recorder::stop() {
    on_ = false;
    return std::any_of(actions_.begin(), actions_.end(), [](Action a) { return a != Action::Wait; });
}

void InteractiveObject::tile(sf::RenderWindow& w, float inset, sf::Color fill, sf::Color edge) const {
    sf::RectangleShape r({TILE - 2 * inset, TILE - 2 * inset});
    r.setPosition({pos_.x * TILE + inset, pos_.y * TILE + inset});
    r.setFillColor(fill);
    r.setOutlineThickness(2.f);
    r.setOutlineColor(edge);
    w.draw(r);
}
void PressurePlate::render(sf::RenderWindow& w) const {
    sf::Color c = active_ ? sf::Color(70, 255, 150) : sf::Color(40, 200, 230);
    tile(w, active_ ? 9.f : 6.f, {c.r, c.g, c.b, 60}, c);
}
void Door::render(sf::RenderWindow& w) const {
    if (active_) tile(w, 4, {20, 70, 50}, {70, 255, 150});
    else tile(w, 2, {90, 25, 40}, {255, 70, 90});
}
void ExitPortal::render(sf::RenderWindow& w) const {
    float pulse = 3.f * std::sin(time_ * 4.f);
    tile(w, 8 + pulse, {60, 230, 255, 70}, {60, 230, 255});
}
void Echo::render(sf::RenderWindow& w) const {
    Character::render(w);
    for (int i = 0; i < 6; ++i) {
        float t = time_ * 1.7f + i * 1.05f;
        sf::RectangleShape dot({3.f, 3.f});
        dot.setPosition({drawn_.x + 18.f * std::cos(t), drawn_.y + 20.f * std::sin(t * 1.3f)});
        dot.setFillColor({210, 150, 255, 190});
        w.draw(dot);
    }
}
void Switch::render(sf::RenderWindow& w) const {
    sf::Color c = active_ ? sf::Color(70, 255, 150) : sf::Color(40, 200, 230);
    tile(w, 14, {c.r, c.g, c.b, 140}, c);
}
void LaserBarrier::render(sf::RenderWindow& w) const {
    sf::RectangleShape beam({active_ ? 8.f : 2.f, TILE});
    beam.setPosition({pos_.x * TILE + (active_ ? 20.f : 23.f), pos_.y * TILE});
    beam.setFillColor({255, 50, 80, static_cast<std::uint8_t>(active_ ? 230 : 60)});
    w.draw(beam);
}
