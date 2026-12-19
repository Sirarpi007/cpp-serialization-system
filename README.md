# Object Serialization & Deserialization System (TXT & BIN)

C++ object serialization and deserialization system with OOP design, STL containers, smart pointers, exception handling, a custom Winsock HTTP server (`application/x-www-form-urlencoded`), and a web interface.

## Project Structure

- `main.cpp` — Entry point and dependency wiring
- `include/` — Class declarations (`Models.h`, `Managers.h`, `Serialization.h`, `Server.h`)
- `src/` — Implementations (`Models.cpp`, `Managers.cpp`, `Serialization.cpp`, `Server.cpp`)
- `frontend/` — Web UI (`index.html`, `style.css`, `script.js`)

## OOP & Requirements

- Interconnected classes: `Product`, `PhysicalProduct`, `DigitalProduct`, `Customer`, `OrderItem`, `Order`, `SerializationManager`
- Encapsulation with private fields and validated getters/setters
- Inheritance & polymorphism via `Product` base class and virtual destructor/methods
- Exception handling (`std::invalid_argument`, `std::runtime_error`)
- STL & smart pointers (`std::vector`, `std::unordered_set`, `std::unique_ptr`, `Repository<T>`)
- Text (`inventory_data.txt`) and binary (`inventory_data.bin`) serialization with `validateData()` integrity checks

## Build & Run (Windows / MinGW)

```bash
g++ -std=c++17 main.cpp src/Models.cpp src/Managers.cpp src/Serialization.cpp src/Server.cpp -Iinclude -lws2_32 -o inventory_server.exe
./inventory_server.exe
```
