#include "ui/App.h"

#include <cstdio>
#include <exception>

int main() {
    try {
        rt::App app;
        return app.run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Fatal: %s\n", e.what());
        return 1;
    }
}
