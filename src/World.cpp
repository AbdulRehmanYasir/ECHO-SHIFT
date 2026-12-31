#include "World.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

void World::load(const std::filesystem::path& file) {
    std::ifstream in(file);
    std::string title, line;
    if (!std::getline(in, title)) throw std::runtime_error("Cannot read level: " + file.string());
    std::vector<std::string> map;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() != 16) throw std::runtime_error("Bad row in " + file.string());
        map.push_back(line);
    }
    if (map.size() != 10) throw std::runtime_error("Level needs 10 rows: " + file.string());
    file_ = file; title_ = title; map_ = map;
    objects_.clear(); echo_.reset(); recorder_.clear(); tick_ = 0; won_ = false;
    for (int y = 0; y < 10; ++y)
        for (int x = 0; x < 16; ++x) {
            switch (map_[y][x]) {
                case 'P': start_ = {x, y}; break;
                case 'o': add<PressurePlate>({x, y}); break;
                case 's': add<Switch>({x, y}); break;
                case 'D': add<Door>({x, y}); break;
                case 'X': add<ExitPortal>({x, y}); break;
                case 'L': add<LaserBarrier>({x, y}); break;
                default: break;
            }
        }
    player_.warp(start_);
    refresh();
}
void World::restart() { load(std::filesystem::path(file_)); }

bool World::blocked(Vec2 p) const {
    if (p.x < 0 || p.y < 0 || p.x >= 16 || p.y >= 10 || map_[p.y][p.x] == '#') return true;
    return std::any_of(objects_.begin(), objects_.end(), [p](const auto& o) {
        return o->position() == p && !o->active() && dynamic_cast<const Door*>(o.get());
    });
}

bool World::toggleRecord() {
    if (echo_ || won_) return false;
    if (!recorder_.recording()) { recorder_.start(player_.position()); return true; }
    if (!recorder_.stop()) return false;
    player_.warp(recorder_.origin());
    echo_ = std::make_unique<Echo>(recorder_.origin(), recorder_.actions());
    return true;
}

void World::step(Action a) {
    if (won_ || (recorder_.recording() && recorder_.full())) return;
    ++tick_;
    Blocked rule = [this](Vec2 p) { return blocked(p); };
    auto use = [this](Vec2 p) {
        for (auto& o : objects_)
            if (auto* s = dynamic_cast<Switch*>(o.get()); s && s->position() == p) s->toggle();
    };
    player_.perform(a, rule);
    recorder_.add(a);
    if (a == Action::Interact) use(player_.position());
    if (echo_ && !echo_->finished()) {
        if (echo_->next() == Action::Interact) { echo_->step(rule); use(echo_->position()); }
        else echo_->step(rule);
    }
    refresh();
    for (const auto& o : objects_) {
        if (!dynamic_cast<const LaserBarrier*>(o.get()) || !o->active()) continue;
        if (o->position() == player_.position()) { restart(); return; }
        if (echo_ && o->position() == echo_->position()) echo_.reset();
    }
}

void World::refresh() {
    auto occupied = [this](Vec2 p) { return player_.position() == p || (echo_ && echo_->position() == p); };
    bool powered = true;
    for (auto& o : objects_) {
        if (dynamic_cast<PressurePlate*>(o.get())) { o->setActive(occupied(o->position())); powered = powered && o->active(); }
        else if (dynamic_cast<Switch*>(o.get())) powered = powered && o->active();
        else if (dynamic_cast<LaserBarrier*>(o.get())) o->setActive((tick_ / 8) % 2 == 0);
    }
    for (auto& o : objects_) {
        if (dynamic_cast<Door*>(o.get())) o->setActive(powered || occupied(o->position()));
        if (dynamic_cast<ExitPortal*>(o.get())) {
            o->setActive(true);
            won_ = won_ || player_.position() == o->position();
        }
    }
}

void World::update(float dt) {
    player_.update(dt);
    if (echo_) echo_->update(dt);
    for (auto& o : objects_) o->update(dt);
}

void World::render(sf::RenderWindow& w) const {
    for (int y = 0; y < 10; ++y)
        for (int x = 0; x < 16; ++x) {
            sf::RectangleShape r({TILE - 2, TILE - 2});
            r.setPosition({x * TILE + 1, y * TILE + 1});
            r.setFillColor(map_[y][x] == '#' ? sf::Color(48, 58, 82) : sf::Color(20, 28, 48));
            w.draw(r);
        }
    for (const auto& o : objects_) o->render(w);    // runtime polymorphism
    if (echo_) echo_->render(w);
    player_.render(w);
}

std::string World::status() const {
    if (recording()) return "REC " + std::to_string(recorder_.actions().size()) + "/" + std::to_string(Recorder::LIMIT);
    return echo_ ? (echo_->finished() ? "ECHO holding" : "ECHO replaying") : "READY";
}
