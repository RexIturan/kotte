#include "kotte/config.hpp"

#include <nlohmann/json-schema.hpp>
#include <raylib.h>

#include <fstream>
#include <iterator>
#include <stdexcept>

namespace kotte
{
    void from_json(const nlohmann::json& json, KeyBindings& bindings){
        json.at("place_bomb").get_to(bindings.place_bomb);
        json.at("move_up").get_to(bindings.move_up);
        json.at("move_left").get_to(bindings.move_left);
        json.at("move_down").get_to(bindings.move_down);
        json.at("move_right").get_to(bindings.move_right);
        json.at("quit").get_to(bindings.quit);
        json.at("restart").get_to(bindings.restart);
        json.at("debug").get_to(bindings.debug);
        json.at("reload_textures").get_to(bindings.reload_textures);
    }

    void to_json(nlohmann::json& json, const KeyBindings& bindings){
        json = nlohmann::json{
            {"place_bomb", bindings.place_bomb},
            { "move_up", bindings.move_up },
            { "move_left", bindings.move_left },
            { "move_down", bindings.move_down },
            { "move_right", bindings.move_right },
            { "quit", bindings.quit },
            { "restart", bindings.restart },
            { "debug", bindings.debug },
            { "reload_textures", bindings.reload_textures },
        };
    }

    void from_json(const nlohmann::json& json, Config& config){
        json.at("tile_map_width").get_to(config.tile_map_width);
        json.at("tile_map_height").get_to(config.tile_map_height);
        json.at("seed").get_to(config.seed);
        json.at("input").get_to(config.input);
    }

    void to_json(nlohmann::json& json, const Config& config){
        json = nlohmann::json{
            {"tile_map_width", config.tile_map_width},
            {"tile_map_height", config.tile_map_height},
            {"seed", config.seed},
            {"input", config.input},
        };
    }

    Config default_config(){
        return Config{
            .tile_map_width = 17,
            .tile_map_height = 13,
            .seed = 323453473861,
            .input = KeyBindings{
                .move_up = "W",
                .move_left = "A",
                .move_down = "S",
                .move_right = "D",
                .place_bomb = "SPACE",
                .quit = "Q",
                .restart = "R",
                .debug = "F1",
                .reload_textures = "F3"
            }
        };
    }

    namespace {
        void write_config(const std::string& config_path, const Config& config){
            std::ofstream config_file{config_path, std::ios::trunc};
            config_file << nlohmann::json(config).dump(4);
        }
    }

    ///// Config functions
    // Config Config::reset_config() const {
    //     //todo maybe make this config change itself
    //     
    //     Config config = default_config();
    //     config.file_path = file_path;
    //     write_config(file_path, config);
    //     return config;
    // }

    ConfigManager::ConfigManager(std::string config_path, std::string schema_path):
        config_path_(config_path), schema_path_(schema_path) {}

    Config ConfigManager::load_config() const {
        return load_config(config_path_, schema_path_);
    }

    Config ConfigManager::reset_config() const {
        Config config = default_config();
        write_config(config_path_, config);
        return config;
    }

    void ConfigManager::save_config(const Config& config) const {
        write_config(config_path_, config);
    }

    Config ConfigManager::load_config(const std::string& config_path, const std::string& schema_path) {
        std::ifstream schema_file{schema_path};
        if(!schema_file.is_open()){
            throw std::runtime_error{"Could not open " + schema_path};
        }

        nlohmann::json_schema::json_validator validator;
        validator.set_root_schema(nlohmann::json::parse(schema_file));

        std::ifstream config_file{config_path};
        if(!config_file.is_open()){
            TraceLog(LOG_WARNING, "%s not found; writing defaults", config_path.c_str());
            const Config config = default_config();
            write_config(config_path, config);
            return config;
        }

        const std::string raw_content{
            std::istreambuf_iterator<char>{config_file},
            std::istreambuf_iterator<char>{}};
        config_file.close();

        try{
            nlohmann::json config_json = nlohmann::json::parse(raw_content);
            validator.validate(config_json);
            auto config = config_json.get<Config>();
            return config;
        } catch(const std::exception& error){
            TraceLog(
                LOG_WARNING,
                "%s is invalid (%s); restoring defaults",
                config_path.c_str(), error.what());

            Config config = default_config();
            write_config(config_path, config);
            return config;
        }
    }

    //helper functions
    uint64_t seed(const Config& config) {
        return static_cast<uint64_t>(config.seed);
    }

    int tile_map_width(const Config& config) {
        return static_cast<int>(config.tile_map_width);
    }
    
    int tile_map_height(const Config& config) {
        return static_cast<int>(config.tile_map_height);
    }
}
