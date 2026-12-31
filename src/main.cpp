#include "Game.hpp"
#include <exception>
#include <iostream>
int main(int, char* argv[]) {
    try { Game(std::filesystem::absolute(argv[0]).parent_path()).run(); }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
