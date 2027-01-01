#include "World.hpp"
#include <iostream>

namespace {
int failures = 0;

void check(bool passed, const char* name) {
    std::cout << (passed ? "PASS " : "FAIL ") << name << '\n';
    if (!passed) ++failures;
}

void repeat(World& world, Action action, int count) {
    for (int step = 0; step < count; ++step) world.step(action);
}

void testPushableWeightsAndEcho() {
    World world;
    world.load("levels/test_plate.txt");
    check(!world.plateActive({5, 1}), "plate begins unweighted");
    check(!world.gateActive({8, 1}), "linked gate begins closed");

    repeat(world, Action::Right, 3);
    check(world.movablePosition(0) == Vec2{5, 1}, "player pushes crate onto plate");
    check(world.plateActive({5, 1}), "crate activates weighted plate");
    check(world.gateActive({8, 1}), "weighted plate opens linked gate");

    world.step(Action::Left);
    repeat(world, Action::Right, 2);
    world.step(Action::Right);
    check(world.movablePosition(0) == Vec2{7, 1}, "crate moves off plate");
    check(!world.plateActive({5, 1}), "plate releases when weight leaves");
    check(!world.gateActive({8, 1}), "linked gate closes after plate releases");

    world.load("levels/test_plate.txt");
    check(world.toggleRecord(), "recording starts for Echo push");
    repeat(world, Action::Right, 3);
    check(world.toggleRecord(), "Echo route is recorded");
    check(world.movablePosition(0) == Vec2{3, 1}, "recording restores original crate position");
    repeat(world, Action::Wait, 3);
    check(world.movablePosition(0) == Vec2{5, 1}, "Echo pushes a crate during replay");
    check(world.plateActive({5, 1}) && world.gateActive({8, 1}),
          "Echo-pushed weight activates its linked gate");
}

void testKeysAndLockedDoors() {
    World world;
    world.load("levels/test_locked_door.txt");
    check(world.blockedForPlayer({3, 1}), "locked door blocks player without key");
    check(world.blockedForEcho({3, 1}), "locked door blocks Echo without key");
    check(world.blockedForPlayer({0, 1}) && world.blockedForEcho({0, 1}),
          "player and Echo collide consistently with solid wall tiles");

    world.load("levels/test_inventory.txt");
    repeat(world, Action::Right, 4);
    check(world.keyCount() == 1, "key is collected before locked door");
    check(world.blockedForPlayer({6, 1}) == false, "key allows player to enter locked door");
    check(world.blockedForEcho({6, 1}), "Echo cannot use player's key to unlock a door");
    world.step(Action::Right);
    check(world.keyCount() == 0, "one key is consumed when door opens");
    check(!world.blockedForPlayer({6, 1}), "unlocked door remains passable");
    world.step(Action::Left);
    world.step(Action::Right);
    check(world.keyCount() == 0, "open door does not consume another key");

    world.restart();
    check(world.keyCount() == 0, "restart clears carried key inventory");
    check(world.blockedForPlayer({6, 1}), "restart restores the locked door");
    repeat(world, Action::Right, 4);
    check(world.keyCount() == 1, "restart restores the collected key");
    check(world.treasureCount() == 1 && world.diamondCount() == 1,
          "restart restores collected items and resets their counts");

    World oneKey;
    oneKey.load("levels/test_multi_lock.txt");
    repeat(oneKey, Action::Right, 2);
    check(oneKey.keyCount() == 1, "single key is collected before two locks");
    oneKey.step(Action::Right);
    check(oneKey.keyCount() == 0, "first locked door consumes exactly one key");
    check(oneKey.blockedForPlayer({5, 1}), "one key cannot open a second locked door");
}

void testSwitchAndPlateGate() {
    World world;
    world.load("levels/test_switch.txt");
    check(!world.switchActive({2, 1}), "switch starts inactive");
    world.step(Action::Interact);
    check(world.switchActive({2, 1}), "player interaction activates adjacent switch");
    world.step(Action::Right);
    world.step(Action::Right);
    check(world.plateActive({3, 1}), "player activates legacy pressure plate");
    check(world.gateActive({4, 1}), "switch and plate open legacy gate");
    world.step(Action::Right);
    check(world.playerPosition() == Vec2{4, 1}, "player passes through open gate");
    check(world.gateActive({4, 1}), "occupied gate stays passable while player crosses");
    world.step(Action::Right);
    check(!world.gateActive({4, 1}), "gate closes after player clears its tile");

    World echoWorld;
    echoWorld.load("levels/test_switch.txt");
    check(echoWorld.toggleRecord(), "switch action recording starts");
    echoWorld.step(Action::Right);
    echoWorld.step(Action::Interact);
    check(echoWorld.toggleRecord(), "switch interaction is recorded");
    repeat(echoWorld, Action::Wait, 2);
    check(echoWorld.switchActive({2, 1}), "Echo replay activates a switch");
}

void testRewardsAndEchoCollectionRules() {
    World world;
    world.load("levels/test_inventory.txt");
    repeat(world, Action::Right, 4);
    check(world.treasureCount() == 1, "gold is collected once");
    check(world.diamondCount() == 1, "diamond is collected once");
    check(world.keyCount() == 1, "key enters inventory");

    repeat(world, Action::Left, 4);
    repeat(world, Action::Right, 4);
    check(world.treasureCount() == 1 && world.diamondCount() == 1,
          "walking over collected rewards does not duplicate them");

    World echoWorld;
    echoWorld.load("levels/test_inventory.txt");
    check(echoWorld.toggleRecord(), "item route recording starts");
    repeat(echoWorld, Action::Right, 4);
    check(echoWorld.toggleRecord(), "item route creates an Echo");
    repeat(echoWorld, Action::Wait, 4);
    check(echoWorld.treasureCount() == 1 && echoWorld.diamondCount() == 1,
          "Echo replay does not collect or duplicate player rewards");
    check(echoWorld.keyCount() == 1, "key collected during recording remains in inventory");

    const int goldBeforeRegionChange = world.treasureCount();
    world.load("levels/level1.txt");
    check(world.treasureCount() == goldBeforeRegionChange,
          "collected reward total persists across region loading");
    world.resetCampaign();
    check(world.treasureCount() == 0 && world.diamondCount() == 0
          && world.artifactCount() == 0 && world.keyCount() == 0,
          "new expedition resets campaign rewards and inventory");
    world.load("levels/test_inventory.txt");
    repeat(world, Action::Right, 4);
    check(world.treasureCount() == 1 && world.diamondCount() == 1 && world.keyCount() == 1,
          "new expedition makes previously collected items available again");
}

void testCheckpointAndHazardRespawn() {
    World world;
    world.load("levels/test_checkpoint.txt");
    repeat(world, Action::Right, 5);
    check(world.checkpointPosition() == Vec2{6, 1}, "checkpoint activates on contact");
    check(world.treasureCount() == 1, "reward collected before death");
    check(world.movablePosition(0) != Vec2{3, 1}, "crate has moved before death");

    repeat(world, Action::Wait, 11);
    world.step(Action::Down);
    world.step(Action::Right);
    check(world.playerPosition() == world.checkpointPosition(),
          "active spike respawns player at last checkpoint");
    check(world.movablePosition(0) == Vec2{3, 1}, "death restores crate to original position");
    check(world.treasureCount() == 1, "death preserves previously collected rewards");
}

void testTreasureCabinetsAndCollectionGallery() {
    World world;
    world.load("levels/test_cabinet.txt");
    world.step(Action::Right);
    world.step(Action::Interact);
    check(world.treasureCount() == 5, "unlocked treasure cabinet awards five gold");

    repeat(world, Action::Down, 2);
    repeat(world, Action::Right, 3);
    check(world.keyCount() == 1, "cabinet test route collects the relic key");
    world.step(Action::Right);
    world.step(Action::Interact);
    check(world.keyCount() == 0 && world.artifactCount() == 1,
          "keyed cabinet consumes one key and awards a relic");
    check(world.artifactDisplayActive({7, 1}),
          "collection gallery displays the discovered relic");

    world.restart();
    check(world.treasureCount() == 0 && world.artifactCount() == 0
          && world.keyCount() == 0,
          "restart restores opened cabinets and resets their rewards");
    check(!world.artifactDisplayActive({7, 1}),
          "restart clears the relic from the collection gallery");
}

bool solveRegionOne(World& world) {
    world.load("levels/level1.txt");
    world.step(Action::Up);
    if (world.keyCount() != 1) return false;
    world.step(Action::Down);
    if (!world.toggleRecord()) return false;
    repeat(world, Action::Down, 4);
    repeat(world, Action::Right, 2);
    if (!world.toggleRecord()) return false;
    repeat(world, Action::Wait, 6);
    repeat(world, Action::Down, 2);
    repeat(world, Action::Right, 10);
    return world.won();
}

bool solveRegionTwo(World& world) {
    world.load("levels/level2.txt");
    repeat(world, Action::Up, 2);
    repeat(world, Action::Down, 2);
    if (!world.toggleRecord()) return false;
    repeat(world, Action::Right, 2);
    if (!world.toggleRecord()) return false;
    repeat(world, Action::Wait, 2);
    repeat(world, Action::Right, 10);
    return world.won();
}

bool solveRegionThree(World& world) {
    world.load("levels/level3.txt");
    if (!world.toggleRecord()) return false;
    repeat(world, Action::Down, 2);
    repeat(world, Action::Right, 2);
    if (!world.toggleRecord()) return false;
    repeat(world, Action::Wait, 4);
    repeat(world, Action::Down, 2);
    repeat(world, Action::Right, 6);
    while (world.ticks() % 24 != 0) world.step(Action::Wait);
    repeat(world, Action::Right, 3);
    return world.won();
}

bool solveRegionFour(World& world) {
    world.load("levels/level4.txt");
    if (!world.toggleRecord()) return false;
    repeat(world, Action::Down, 5);
    world.step(Action::Right);
    if (!world.toggleRecord()) return false;
    repeat(world, Action::Wait, 6);
    repeat(world, Action::Down, 3);
    repeat(world, Action::Right, 3);
    repeat(world, Action::Right, 2);
    world.step(Action::Up);
    world.step(Action::Right);
    world.step(Action::Down);
    repeat(world, Action::Right, 5);
    return world.won();
}

void testFourRegions() {
    World world;
    check(solveRegionOne(world), "REGION 1: AWAKENING is solvable");
    check(solveRegionTwo(world), "REGION 2: THE WEIGHTWORKS is solvable");
    check(solveRegionThree(world), "REGION 3: THE FAULTLINE is solvable");
    check(solveRegionFour(world), "REGION 4: THE RESONANCE VAULT is solvable");
    world.load("levels/level4.txt");
    check(world.blockedForPlayer({1, 1}), "static stone blocks movement in the final region");
}
}

int main() {
    testPushableWeightsAndEcho();
    testKeysAndLockedDoors();
    testSwitchAndPlateGate();
    testRewardsAndEchoCollectionRules();
    testCheckpointAndHazardRespawn();
    testTreasureCabinetsAndCollectionGallery();
    testFourRegions();
    return failures;
}
