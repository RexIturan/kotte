#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <string>

namespace kotte
{
    struct KeyBindings {
        std::string move_up;
        std::string move_left;
        std::string move_down;
        std::string move_right;
        std::string place_bomb;
        std::string quit;
        std::string restart;
        std::string debug;
        std::string reload_textures;
    };

    // The map's size is not configured here: it is the level's size, read
    // from the LDtk project (see Level::from_ldtk).
    struct Config {
        std::int64_t tile_map_width = 0;
        std::int64_t tile_map_height = 0;
        std::int64_t seed = 0;
        KeyBindings input;
    };
    
    class ConfigManager {
    public:
        ConfigManager(std::string config_path, std::string schema_path);

        // Reads config_path, validates it against the schema at schema_path, and
        // returns the parsed Config. If config_path is missing, invalid JSON, or
        // fails schema validation, the (invalid) contents are preserved at
        // config_path + ".old", config_path is overwritten with default_config(),
        // and the defaults are returned so the caller can keep running.
        Config load_config() const;
        Config reset_config() const;
        void save_config(const Config& config) const;
        
    private:
        std::string config_path_;  
        std::string schema_path_;
        
        // Reads config_path, validates it against the schema at schema_path, and
        // returns the parsed Config. If config_path is missing, invalid JSON, or
        // fails schema validation, the (invalid) contents are preserved at
        // config_path + ".old", config_path is overwritten with default_config(),
        // and the defaults are returned so the caller can keep running.
        static Config load_config(const std::string& config_path, const std::string& schema_path);
    };

    Config default_config();
    
    void from_json(const nlohmann::json& json, KeyBindings& bindings);
    void to_json(nlohmann::json& json, const KeyBindings& bindings);

    void from_json(const nlohmann::json& json, Config& config);
    void to_json(nlohmann::json& json, const Config& config);

    // easy access
    uint64_t seed(const Config& config);
    int tile_map_width(const Config& config);
    int tile_map_height(const Config& config);
}
