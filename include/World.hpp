#pragma once

#include "Entities.hpp"
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

class World {
public:
    void load(const std::filesystem::path& file);
    void restart();
    void resetCampaign();
    void step(Action action);
    bool toggleRecord();
    void update(float dt);
    void render(sf::RenderWindow& window, const TextureAssets& assets) const;
    bool won() const { return won_; }
    bool recording() const { return recorder_.recording(); }
    unsigned ticks() const { return tick_; }
    Vec2 playerPosition() const { return player_.position(); }
    Vec2 checkpointPosition() const { return checkpoint_; }
    int treasureCount() const { return treasureCount_; }
    int diamondCount() const { return diamondCount_; }
    int artifactCount() const { return artifactCount_; }
    int keyCount() const { return keyCount_; }
    std::size_t movableCount() const;
    Vec2 movablePosition(std::size_t index) const;
    const std::string& title() const { return title_; }
    std::string status() const;
    bool blockedForPlayer(Vec2 position) const;
    bool blockedForEcho(Vec2 position) const;
    bool plateActive(Vec2 position) const;
    bool gateActive(Vec2 position) const;
    bool switchActive(Vec2 position) const;
    bool artifactDisplayActive(Vec2 position) const;
private:
    void addObject(char symbol, Vec2 position);
    bool inside(Vec2 position) const;
    bool solidTerrain(Vec2 position) const;
    bool objectBlocks(Vec2 position) const;
    bool tryMoveCharacter(Vec2 from, Vec2 to, bool echo);
    bool occupiedByCharacter(Vec2 position) const;
    bool occupiedByWeight(Vec2 position) const;
    bool dangerous(Vec2 position) const;
    void interactAt(Vec2 position, bool echo);
    void collectItems();
    void refreshMechanisms();
    void respawnAtCheckpoint();
    std::string itemId(Vec2 position) const;

    std::filesystem::path file_;
    std::string levelId_;
    std::string title_;
    std::vector<std::string> map_;
    std::vector<std::unique_ptr<InteractiveObject>> objects_;
    std::vector<std::pair<MovableWeight*, Vec2>> originalWeights_;
    std::vector<std::pair<MovableWeight*, Vec2>> recordWeights_;
    std::vector<std::pair<Switch*, bool>> recordSwitches_;
    Player player_{{1, 1}};
    Vec2 start_{};
    Vec2 checkpoint_{};
    Recorder recorder_;
    std::unique_ptr<Echo> echo_;
    std::unordered_set<std::string> collectedItems_;
    std::unordered_set<std::string> unlockedDoors_;
    unsigned tick_{};
    bool won_{};
    unsigned recordStartTick_{};
    int treasureCount_{};
    int diamondCount_{};
    int artifactCount_{};
    int keyCount_{};
    float messageTime_{};
    std::string message_;
};
