#include <exception>
#include <iostream>

#include "app/app.hpp"

// The subject forbids any crash, even out of memory: whatever goes wrong (a failed allocation,
// a missing asset, an error raised by the search thread), the program says why and exits cleanly.
int main() {
    try {
        GomokuApp app;
        app.run();
    } catch (const std::exception& error) {
        std::cerr << "Gomoku : " << error.what() << "\n";
        return 1;
    } catch (...) {
        std::cerr << "Gomoku : erreur inconnue\n";
        return 1;
    }
    return 0;
}
