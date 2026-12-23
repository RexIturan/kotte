#include "kotte/application.hpp"

#include <cstdint>
#include <exception>
#include <fstream>
#include <stdexcept>
#include <string>

int main([[maybe_unused]] int argc, [[maybe_unused]] char** argv) {
    try {
        const kotte::Config config = kotte::load_config("config/config.json", "config/config_schema.json");

        kotte::Application app{1280, 720, "Kotte | Vincent Jung", config};
        app.run();
    }
    catch (const std::exception& error) {
        TraceLog(LOG_ERROR, "%s", error.what());
        return 1;
    }
    return 0;
}
