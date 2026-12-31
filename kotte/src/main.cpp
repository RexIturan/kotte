#include "kotte/application.hpp"

#include <cstdint>
#include <exception>
#include <fstream>
#include <stdexcept>
#include <string>

#include "kotte/ldtk.hpp"
#include "kotte/level.hpp"
#include "kotte/world.hpp"

int main([[maybe_unused]] int argc, [[maybe_unused]] char** argv) {
    try {
        kotte::ConfigManager config_manager = {"config/config.json", "config/config_schema.json"};
        const kotte::Config config = config_manager.load_config();

        kotte::World world{
            .level_paths = {
                "assets/level/level_01.ldtk",
                "assets/level/level_02.ldtk",
                "assets/level/level_03.ldtk"
            },
            .levels = {}
        };
        world.load_all_level();
        
        kotte::Application app{1280, 720, "Kotte | Vincent Jung", config_manager, config, world};
        app.run();
    }
    catch (const std::exception& error) {
        TraceLog(LOG_ERROR, "%s", error.what());
        return 1;
    }
    return 0;
}
