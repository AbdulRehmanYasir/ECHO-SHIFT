| Concept | Where |
|---|---|
| Abstraction, virtual destructor | GameObject (Entities.hpp) |
| Inheritance | Character -> Player, Echo; InteractiveObject -> plate, door, switch, laser, exit |
| Polymorphism, overriding | World::render loop; Echo::render |
| Encapsulation | Recorder |
| Operator overloading | Vec2 |
| Template | World::add<T> |
| Composition, smart pointers | World owns Player, Recorder, unique_ptr objects |
| STL algorithms | Recorder::stop, World::blocked |
| File handling, exceptions | World::load, save.txt in Game, main |
