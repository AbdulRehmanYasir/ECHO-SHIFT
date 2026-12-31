#include "World.hpp"
#include <iostream>
int failures = 0;
void check(bool ok, const char* name) { std::cout << (ok ? "PASS " : "FAIL ") << name << '\n'; failures += !ok; }
void go(World& w, Action a, int n) { while (n--) w.step(a); }
int main() {
    using A = Action;
    World w;
    for (int n = 1; n <= 3; ++n) {
        w.load("levels/level" + std::to_string(n) + ".txt");
        check(!w.toggleRecord() || !w.toggleRecord(), "empty recording refused");
        w.restart();
        w.toggleRecord(); go(w, A::Down, 4); check(w.toggleRecord(), "echo created");
        check(w.playerPosition() == Vec2{3, 3}, "player returned to start");
        if (n > 1) { go(w, A::Up, 2); w.step(A::Interact); go(w, A::Down, 4); }
        else go(w, A::Down, 2);
        if (n == 3) { go(w, A::Right, 6); while (w.ticks() % 16 != 7) w.step(A::Wait); go(w, A::Right, 4); }
        else go(w, A::Right, 10);
        check(w.won(), w.title().c_str());
    }
    w.load("levels/level1.txt");
    go(w, A::Down, 4); go(w, A::Up, 2); go(w, A::Right, 10);
    check(!w.won(), "level 1 needs the echo");
    return failures;
}
