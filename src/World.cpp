#include "World.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <queue>
#include <stdexcept>

namespace {
int distance(Vec2 first, Vec2 second) {
    return std::abs(first.x - second.x) + std::abs(first.y - second.y);
}
}

void World::load(const std::filesystem::path& file) {
    std::ifstream in(file);
    std::string title, line;
    if (!std::getline(in, title)) throw std::runtime_error("Cannot read level: " + file.string());
    std::vector<std::string> map;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!newMap.empty() && line.size() != newMap.front().size()) {
            throw std::runtime_error("Map rows have different widths: " + file.string());
        }
        newMap.push_back(line);
    }
    if (newMap.empty() || newMap.front().empty()) {
        throw std::runtime_error("Level map is empty: " + file.string());
    }

    file_ = file;
    levelId_ = file.stem().string();
    map_ = std::move(newMap);
    objects_.clear();
    originalWeights_.clear();
    recordWeights_.clear();
    recordSwitches_.clear();
    echo_.reset();
    recorder_.clear();
    tick_ = 0;
    won_ = false;
    message_.clear();
    messageTime_ = 0.f;
    bool foundStart = false;

    for (int y = 0; y < static_cast<int>(map_.size()); ++y) {
        for (int x = 0; x < static_cast<int>(map_[y].size()); ++x) {
            const char symbol = map_[y][x];
            if (symbol == 'P') {
                start_ = {x, y};
                foundStart = true;
                map_[y][x] = '.';
            } else {
                addObject(symbol, {x, y});
            }
        }
    }
    if (!foundStart) throw std::runtime_error("Level has no player start: " + file.string());
    checkpoint_ = start_;
    player_.warp(start_);
    refreshMechanisms();
}

void World::addObject(char symbol, Vec2 position) {
    if (symbol == 'o') {
        objects_.push_back(std::make_unique<PressurePlate>(position, '*'));
    } else if (symbol >= 'a' && symbol <= 'z') {
        if (symbol == 's') {
            objects_.push_back(std::make_unique<Switch>(position));
        } else if (symbol == 'c') {
            auto weight = std::make_unique<MovableWeight>(position, false);
            originalWeights_.push_back({weight.get(), position});
            objects_.push_back(std::move(weight));
        } else {
            objects_.push_back(std::make_unique<PressurePlate>(position, symbol));
        }
    } else if (symbol == 'D') {
        objects_.push_back(std::make_unique<Door>(position, '*'));
    } else if (symbol == 'A' || symbol == 'B') {
        objects_.push_back(std::make_unique<Door>(position, static_cast<char>(std::tolower(symbol))));
    } else if (symbol == 'X') {
        objects_.push_back(std::make_unique<ExitPortal>(position));
    } else if (symbol == 'L') {
        objects_.push_back(std::make_unique<LaserBarrier>(position));
    } else if (symbol == '^') {
        objects_.push_back(std::make_unique<SpikeTrap>(position));
    } else if (symbol == 'F') {
        objects_.push_back(std::make_unique<FireTrap>(position));
    } else if (symbol == 'V') {
        objects_.push_back(std::make_unique<FallingRock>(position));
    } else if (symbol == '!') {
        objects_.push_back(std::make_unique<Checkpoint>(position));
    } else if (symbol == 'R') {
        auto weight = std::make_unique<MovableWeight>(position, true);
        originalWeights_.push_back({weight.get(), position});
        objects_.push_back(std::move(weight));
    } else if (symbol == '$') {
        auto item = std::make_unique<Treasure>(position);
        item->setActive(collectedItems_.count(itemId(position)) != 0);
        objects_.push_back(std::move(item));
    } else if (symbol == 'Y') {
        auto item = std::make_unique<Diamond>(position);
        item->setActive(collectedItems_.count(itemId(position)) != 0);
        objects_.push_back(std::move(item));
    } else if (symbol == 'K') {
        auto item = std::make_unique<Key>(position);
        item->setActive(collectedItems_.count(itemId(position)) != 0);
        objects_.push_back(std::move(item));
    } else if (symbol == 'G') {
        auto door = std::make_unique<LockedDoor>(position);
        door->setActive(unlockedDoors_.count(itemId(position)) != 0);
        objects_.push_back(std::move(door));
    } else if (symbol == 'T' || symbol == 'U') {
        auto cabinet = std::make_unique<TreasureCabinet>(position, symbol == 'U');
        cabinet->setActive(collectedItems_.count(itemId(position)) != 0);
        objects_.push_back(std::move(cabinet));
    } else if (symbol == 'M') {
        std::size_t displayNumber = 0;
        for (const auto& object : objects_) {
            if (dynamic_cast<const ArtifactDisplay*>(object.get())) ++displayNumber;
        }
        auto display = std::make_unique<ArtifactDisplay>(position);
        display->setActive(displayNumber < static_cast<std::size_t>(artifactCount_));
        objects_.push_back(std::move(display));
    } else if (symbol == '?') {
        objects_.push_back(std::make_unique<SecretPassage>(position));
    }
}

void World::restart() {
    for (auto& object : objects_) {
        const std::string id = itemId(object->position());
        if (dynamic_cast<Treasure*>(object.get())) {
            if (object->active() && collectedItems_.erase(id) != 0) --treasureCount_;
        } else if (dynamic_cast<Diamond*>(object.get())) {
            if (object->active() && collectedItems_.erase(id) != 0) --diamondCount_;
        } else if (dynamic_cast<Key*>(object.get())) {
            collectedItems_.erase(id);
        } else if (auto* cabinet = dynamic_cast<TreasureCabinet*>(object.get())) {
            if (cabinet->active() && collectedItems_.erase(id) != 0) {
                if (cabinet->requiresKey()) --artifactCount_;
                else treasureCount_ -= 5;
            }
        } else if (auto* door = dynamic_cast<LockedDoor*>(object.get())) {
            if (unlockedDoors_.erase(id) != 0) door->setActive(false);
        }
    }
    keyCount_ = 0;
    load(file_);
}

void World::resetCampaign() {
    collectedItems_.clear();
    unlockedDoors_.clear();
    treasureCount_ = 0;
    diamondCount_ = 0;
    artifactCount_ = 0;
    keyCount_ = 0;
    checkpoint_ = start_;
    echo_.reset();
    recorder_.clear();
}

bool World::inside(Vec2 position) const {
    return position.y >= 0 && position.y < static_cast<int>(map_.size())
        && position.x >= 0 && position.x < static_cast<int>(map_[position.y].size());
}

bool World::solidTerrain(Vec2 position) const {
    if (!inside(position)) return true;
    const char tile = map_[position.y][position.x];
    return tile == '#' || tile == '~' || tile == 'O';
}

bool World::objectBlocks(Vec2 position) const {
    for (const auto& object : objects_) {
        if (object->position() != position) continue;
        if (dynamic_cast<const MovableWeight*>(object.get())) return true;
        if (const auto* door = dynamic_cast<const Door*>(object.get()); door && !door->active()) return true;
        if (const auto* door = dynamic_cast<const LockedDoor*>(object.get()); door && !door->active()) return true;
        if (const auto* passage = dynamic_cast<const SecretPassage*>(object.get()); passage && !passage->active()) return true;
        if (dynamic_cast<const TreasureCabinet*>(object.get())) return true;
    }
    return false;
}

bool World::blockedForPlayer(Vec2 position) const {
    if (solidTerrain(position)) return true;
    for (const auto& object : objects_) {
        if (object->position() != position) continue;
        if (const auto* door = dynamic_cast<const LockedDoor*>(object.get()); door && !door->active()) {
            if (keyCount_ == 0) return true;
            continue;
        }
        if (objectBlocks(position)) return true;
    }
    return false;
}

bool World::blockedForEcho(Vec2 position) const {
    return solidTerrain(position) || objectBlocks(position);
}

bool World::occupiedByCharacter(Vec2 position) const {
    if (player_.position() == position) return true;
    return echo_ && echo_->position() == position;
}

bool World::occupiedByWeight(Vec2 position) const {
    for (const auto& object : objects_) {
        if (object->position() == position && dynamic_cast<const MovableWeight*>(object.get())) return true;
    }
    return false;
}

bool World::plateActive(Vec2 position) const {
    for (const auto& object : objects_) {
        const auto* plate = dynamic_cast<const PressurePlate*>(object.get());
        if (plate && plate->position() == position) return plate->active();
    }
    return false;
}

bool World::gateActive(Vec2 position) const {
    for (const auto& object : objects_) {
        const auto* gate = dynamic_cast<const Door*>(object.get());
        if (gate && gate->position() == position) return gate->active();
    }
    return false;
}

bool World::switchActive(Vec2 position) const {
    for (const auto& object : objects_) {
        const auto* switchObject = dynamic_cast<const Switch*>(object.get());
        if (switchObject && switchObject->position() == position) return switchObject->active();
    }
    return false;
}

bool World::artifactDisplayActive(Vec2 position) const {
    for (const auto& object : objects_) {
        const auto* display = dynamic_cast<const ArtifactDisplay*>(object.get());
        if (display && display->position() == position) return display->active();
    }
    return false;
}

std::size_t World::movableCount() const {
    std::size_t count = 0;
    for (const auto& object : objects_) {
        if (dynamic_cast<const MovableWeight*>(object.get())) ++count;
    }
    return count;
}

Vec2 World::movablePosition(std::size_t index) const {
    for (const auto& object : objects_) {
        if (dynamic_cast<const MovableWeight*>(object.get())) {
            if (index == 0) return object->position();
            --index;
        }
    }
    throw std::out_of_range("Movable object index is out of range");
}

bool World::dangerous(Vec2 position) const {
    for (const auto& object : objects_) {
        if (object->position() != position || !object->active()) continue;
        if (dynamic_cast<const LaserBarrier*>(object.get())
            || dynamic_cast<const SpikeTrap*>(object.get())
            || dynamic_cast<const FireTrap*>(object.get())
            || dynamic_cast<const FallingRock*>(object.get())) {
            return true;
        }
    }
    return false;
}

bool World::tryMoveCharacter(Vec2 from, Vec2 to, bool echo) {
    if (!inside(to) || solidTerrain(to)) return false;

    MovableWeight* weightAtTarget = nullptr;
    for (auto& object : objects_) {
        if (object->position() != to) continue;
        if (auto* weight = dynamic_cast<MovableWeight*>(object.get())) {
            weightAtTarget = weight;
            break;
        }
    }

    if (weightAtTarget) {
        const Vec2 beyond = to + (to - from);
        if (!inside(beyond) || solidTerrain(beyond) || occupiedByCharacter(beyond)
            || dangerous(beyond) || objectBlocks(beyond)) {
            return false;
        }
        weightAtTarget->moveTo(beyond);
    } else {
        for (auto& object : objects_) {
            if (object->position() != to) continue;
            if (auto* lockedDoor = dynamic_cast<LockedDoor*>(object.get()); lockedDoor && !lockedDoor->active()) {
                if (echo || keyCount_ == 0) return false;
                --keyCount_;
                lockedDoor->setActive(true);
                unlockedDoors_.insert(itemId(to));
                message_ = "A key turns in the ancient lock.";
                messageTime_ = 2.f;
            }
            if (objectBlocks(to)) return false;
        }
    }
    return true;
}

std::string World::itemId(Vec2 position) const {
    return levelId_ + ":" + std::to_string(position.x) + ":" + std::to_string(position.y);
}

void World::collectItems() {
    for (auto& object : objects_) {
        if (object->position() != player_.position() || object->active()) continue;
        const std::string id = itemId(object->position());
        if (dynamic_cast<Treasure*>(object.get())) {
            object->setActive(true);
            collectedItems_.insert(id);
            ++treasureCount_;
            message_ = "Gold collected.";
        } else if (dynamic_cast<Diamond*>(object.get())) {
            object->setActive(true);
            collectedItems_.insert(id);
            ++diamondCount_;
            message_ = "Diamond collected.";
        } else if (dynamic_cast<Key*>(object.get())) {
            object->setActive(true);
            collectedItems_.insert(id);
            ++keyCount_;
            message_ = "Ancient key collected.";
        }
        messageTime_ = 1.8f;
    }
}

void World::interactAt(Vec2 position, bool echo) {
    for (auto& object : objects_) {
        if (distance(object->position(), position) > 1) continue;
        if (auto* switchObject = dynamic_cast<Switch*>(object.get())) {
            switchObject->toggle();
            message_ = switchObject->active() ? "Mechanism engaged." : "Mechanism released.";
            messageTime_ = 1.5f;
            continue;
        }
        if (!echo) {
            if (auto* cabinet = dynamic_cast<TreasureCabinet*>(object.get());
                cabinet && !cabinet->active()) {
                if (cabinet->requiresKey() && keyCount_ == 0) {
                    message_ = "This cabinet needs a key.";
                } else {
                    if (cabinet->requiresKey()) --keyCount_;
                    cabinet->setActive(true);
                    collectedItems_.insert(itemId(cabinet->position()));
                    if (cabinet->requiresKey()) {
                        ++artifactCount_;
                        std::size_t displayed = 0;
                        for (auto& displayObject : objects_) {
                            if (auto* display = dynamic_cast<ArtifactDisplay*>(displayObject.get())) {
                                display->setActive(displayed < static_cast<std::size_t>(artifactCount_));
                                ++displayed;
                            }
                        }
                        message_ = "Rare relic discovered!";
                    } else {
                        treasureCount_ += 5;
                        message_ = "Treasure cabinet opened. 5 gold.";
                    }
                }
                messageTime_ = 2.f;
            }
            if (auto* passage = dynamic_cast<SecretPassage*>(object.get());
                passage && !passage->active()) {
                passage->setActive(true);
                message_ = "A hidden passage opens.";
                messageTime_ = 2.f;
            }
        }
    }
}

void World::refreshMechanisms() {
    bool everyLegacyPlateIsPressed = true;
    bool hasLegacyPlate = false;
    bool everySwitchIsOn = true;

    for (auto& object : objects_) {
        if (auto* plate = dynamic_cast<PressurePlate*>(object.get())) {
            const bool pressed = occupiedByCharacter(plate->position())
                              || occupiedByWeight(plate->position());
            plate->setActive(pressed);
            if (plate->group() == '*') {
                hasLegacyPlate = true;
                everyLegacyPlateIsPressed = everyLegacyPlateIsPressed && pressed;
            }
        } else if (auto* switchObject = dynamic_cast<Switch*>(object.get())) {
            everySwitchIsOn = everySwitchIsOn && switchObject->active();
        } else if (auto* laser = dynamic_cast<LaserBarrier*>(object.get())) {
            laser->setActive((tick_ / 12) % 2 == 1);
        } else if (auto* spikes = dynamic_cast<SpikeTrap*>(object.get())) {
            spikes->setActive((tick_ / 16) % 2 == 1);
        } else if (auto* fire = dynamic_cast<FireTrap*>(object.get())) {
            fire->setActive((tick_ / 20) % 2 == 1);
        } else if (auto* fallingRock = dynamic_cast<FallingRock*>(object.get())) {
            fallingRock->setActive((tick_ / 24) % 2 == 1);
        }
    }

    const bool legacyPower = (!hasLegacyPlate || everyLegacyPlateIsPressed) && everySwitchIsOn;
    for (auto& object : objects_) {
        auto* gate = dynamic_cast<Door*>(object.get());
        if (!gate) continue;
        bool shouldOpen = false;
        if (gate->group() == '*') {
            shouldOpen = legacyPower;
        } else {
            for (const auto& possiblePlate : objects_) {
                const auto* plate = dynamic_cast<const PressurePlate*>(possiblePlate.get());
                if (plate && plate->group() == gate->group() && plate->active()) {
                    shouldOpen = true;
                    break;
                }
            }
        }
        // Keep a gate passable until anyone standing in its tile can leave.
        if (!shouldOpen && (occupiedByCharacter(gate->position())
            || occupiedByWeight(gate->position()))) {
            shouldOpen = true;
        }
        gate->setActive(shouldOpen);
    }
}

void World::respawnAtCheckpoint() {
    echo_.reset();
    recorder_.clear();
    for (const auto& original : originalWeights_) original.first->moveTo(original.second);
    for (auto& object : objects_) {
        if (auto* switchObject = dynamic_cast<Switch*>(object.get())) switchObject->setActive(false);
    }
    refreshMechanisms();

    const Vec2 directions[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    std::queue<Vec2> search;
    std::vector<Vec2> visited;
    search.push(checkpoint_);
    visited.push_back(checkpoint_);
    Vec2 spawn = start_;
    while (!search.empty()) {
        const Vec2 candidate = search.front();
        search.pop();
        if (inside(candidate) && !solidTerrain(candidate) && !dangerous(candidate)
            && !objectBlocks(candidate)) {
            spawn = candidate;
            break;
        }
        for (Vec2 direction : directions) {
            const Vec2 next = candidate + direction;
            if (!inside(next) || std::find(visited.begin(), visited.end(), next) != visited.end()) continue;
            visited.push_back(next);
            search.push(next);
        }
    }
    player_.warp(spawn);
    message_ = "You awaken at the last checkpoint.";
    messageTime_ = 2.5f;
    refreshMechanisms();
}

bool World::toggleRecord() {
    if (won_) return false;
    if (!recorder_.recording()) {
        if (echo_) return false;
        recorder_.start(player_.position());
        recordStartTick_ = tick_;
        recordWeights_.clear();
        recordSwitches_.clear();
        for (auto& object : objects_) {
            if (auto* weight = dynamic_cast<MovableWeight*>(object.get())) {
                recordWeights_.push_back({weight, weight->position()});
            } else if (auto* switchObject = dynamic_cast<Switch*>(object.get())) {
                recordSwitches_.push_back({switchObject, switchObject->active()});
            }
        }
        return true;
    }

    if (!recorder_.stop()) return false;
    const Vec2 origin = recorder_.origin();
    std::vector<Action> actions = recorder_.actions();
    for (const auto& weight : recordWeights_) weight.first->moveTo(weight.second);
    for (const auto& switchState : recordSwitches_) switchState.first->setActive(switchState.second);
    tick_ = recordStartTick_;
    player_.warp(origin);
    echo_ = std::make_unique<Echo>(origin, std::move(actions));
    refreshMechanisms();
    return true;
}

void World::step(Action action) {
    if (won_ || (recorder_.recording() && recorder_.full())) return;
    ++tick_;

    MoveRule playerMove = [this](Vec2 from, Vec2 to) {
        return tryMoveCharacter(from, to, false);
    };
    player_.perform(action, playerMove);
    recorder_.add(action);
    collectItems();

    if (action == Action::Interact) interactAt(player_.position(), false);

    if (echo_ && !echo_->finished()) {
        const bool echoInteracts = echo_->next() == Action::Interact;
        MoveRule echoMove = [this](Vec2 from, Vec2 to) {
            return tryMoveCharacter(from, to, true);
        };
        echo_->step(echoMove);
        if (echoInteracts) interactAt(echo_->position(), true);
    }

    for (auto& object : objects_) {
        if (auto* checkpoint = dynamic_cast<Checkpoint*>(object.get());
            checkpoint && checkpoint->position() == player_.position()) {
            if (checkpoint_ != checkpoint->position()) {
                checkpoint_ = checkpoint->position();
                message_ = "Checkpoint activated.";
                messageTime_ = 2.f;
            }
            checkpoint->setActive(true);
        } else if (auto* checkpoint = dynamic_cast<Checkpoint*>(object.get())) {
            checkpoint->setActive(checkpoint->position() == checkpoint_);
        }
    }

    refreshMechanisms();
    if (dangerous(player_.position())) {
        respawnAtCheckpoint();
        return;
    }
    if (echo_ && dangerous(echo_->position())) echo_.reset();
    for (const auto& object : objects_) {
        const auto* portal = dynamic_cast<const ExitPortal*>(object.get());
        if (portal && portal->position() == player_.position()) won_ = true;
    }
}

void World::update(float dt) {
    player_.update(dt);
    if (echo_) echo_->update(dt);
    for (auto& object : objects_) object->update(dt);
    messageTime_ = std::max(0.f, messageTime_ - dt);
}

void World::render(sf::RenderWindow& window, const TextureAssets& assets) const {
    for (int y = 0; y < static_cast<int>(map_.size()); ++y) {
        for (int x = 0; x < static_cast<int>(map_[y].size()); ++x) {
            const Vec2 position{x, y};
            SpriteId sprite = SpriteId::Floor;
            if (map_[y][x] == '#') sprite = SpriteId::Wall;
            else if (map_[y][x] == '~') sprite = SpriteId::Pit;
            assets.draw(window, sprite, {x * TILE, y * TILE});
            if (map_[y][x] == 'O') {
                assets.draw(window, SpriteId::Stone, {x * TILE, y * TILE});
            }
        }
    }
    for (const auto& object : objects_) object->render(window, assets);
    const sf::Color playerLight(114, 198, 245, 70);
    assets.draw(window, SpriteId::Glow,
        {player_.position().x * TILE - 12.f, player_.position().y * TILE - 12.f},
        1.5f, playerLight);
    if (echo_) {
        assets.draw(window, SpriteId::Glow,
            {echo_->position().x * TILE - 12.f, echo_->position().y * TILE - 12.f},
            1.5f, sf::Color(110, 178, 255, 90));
    }
    if (echo_) echo_->render(window, assets, true);
    player_.render(window, assets, false);
}

std::string World::status() const {
    if (messageTime_ > 0.f) return message_;
    std::string state = "READY";
    if (recording()) {
        state = "RECORDING " + std::to_string(recorder_.actions().size())
              + "/" + std::to_string(Recorder::LIMIT);
    } else if (echo_) {
        state = echo_->finished() ? "ECHO HOLDING" : "ECHO REPLAYING";
    }
    return state + "   GOLD " + std::to_string(treasureCount_)
         + "   DIAMONDS " + std::to_string(diamondCount_)
         + "   RELICS " + std::to_string(artifactCount_)
         + "   KEYS " + std::to_string(keyCount_);
}
