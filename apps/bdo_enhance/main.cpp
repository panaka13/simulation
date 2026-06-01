#include <iostream>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

int main() {
    json obj;
    obj["a"] = 1;

    std::cout << "Hello world!\n";
}