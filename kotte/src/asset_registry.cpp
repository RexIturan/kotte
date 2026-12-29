#include "kotte/asset_registry.hpp"

#include "kotte/ldtk.hpp"

#include <stdexcept>
#include <string>

namespace kotte
{
    constexpr std::string_view walls_tile_identifier = "wall";
    constexpr std::string_view crates_tile_identifier = "crate";
    constexpr std::string_view bomb_tile_identifier = "bomb";
    constexpr std::string_view pickup_tile_identifier = "pickup";
    constexpr std::string_view fire_tile_identifier = "fire";
    
    constexpr std::string_view player_identifier = "player";
    constexpr std::string_view enemy_identifier = "enemy";

    // Reads a field that LDtk leaves null until it is set in the editor,
    // naming what is missing instead of failing with a bare type error.
    [[nodiscard]] const nlohmann::json& required_field(
        const nlohmann::json& object,
        std::string_view key,
        std::string_view what){
        const nlohmann::json& field = object.at(key);
        if(field.is_null()){
            throw std::runtime_error{"LDtk project does not set " + std::string{what}};
        }
        return field;
    }
    
    [[nodiscard]] std::filesystem::path tile_path(const nlohmann::json& project, const std::string_view& identifier){
        const nlohmann::json& definitions = project.at("defs");
        const nlohmann::json& tileset = ldtk::find_by_identifier(
            definitions.at("tilesets"), "identifier", identifier);
        const std::string what = "an image for tileset '" + tileset.at("identifier").get<std::string>() + "'";
        return required_field(tileset, "relPath", what).get<std::string>();
    }

    std::string_view to_string(AssetId id) noexcept{
        switch(id){
            case AssetId::floor: return "floor";
            case AssetId::wall: return "wall";
            case AssetId::crate: return "crate";
            case AssetId::player: return "player";
            case AssetId::enemy: return "enemy";
            case AssetId::bomb: return "bomb";
            case AssetId::pickup: return "pickup";
        }
        return "unknown";
    }

    AssetRegistry AssetRegistry::from_ldtk(
        const nlohmann::json& project,
        const std::filesystem::path& project_directory){

        const std::filesystem::path rel_floor_path = required_field(
            ldtk::first_level(project), "bgRelPath", "a background image for the level").get<std::string>();

        
        const auto floor_path = (project_directory / rel_floor_path).lexically_normal();
        const auto player_path = (project_directory / tile_path(project, player_identifier)).lexically_normal();
        const auto enemy_path = (project_directory / tile_path(project, enemy_identifier)).lexically_normal();
        const auto wall_path = (project_directory / tile_path(project, walls_tile_identifier)).lexically_normal();
        const auto crate_path = (project_directory / tile_path(project, crates_tile_identifier)).lexically_normal();
        const auto bomb_path = (project_directory / tile_path(project, bomb_tile_identifier)).lexically_normal();
        const auto pickup_path = (project_directory / tile_path(project, pickup_tile_identifier)).lexically_normal();
        const auto fire_path = (project_directory / tile_path(project, fire_tile_identifier)).lexically_normal();
        
        AssetRegistry registry;
        registry.add(AssetId::floor, floor_path);
        registry.add(AssetId::wall, wall_path);
        registry.add(AssetId::crate, crate_path);
        registry.add(AssetId::player, player_path);
        registry.add(AssetId::enemy, enemy_path);
        registry.add(AssetId::bomb, bomb_path);
        registry.add(AssetId::pickup, pickup_path);
        registry.add(AssetId::fire, fire_path);
        return registry;
    }

    void AssetRegistry::add(AssetId id, const std::filesystem::path& path){
        paths_.insert_or_assign(id, path.lexically_normal());
    }

    AssetRegistry AssetRegistry::from_world(const World& world) {
        auto ldtk_path = world.level_paths[world.current_level];
        const nlohmann::json ldtk_project = ldtk::load_project(ldtk_path);
        
        return from_ldtk(ldtk_project, ldtk_path.parent_path());
    }

    const std::filesystem::path& AssetRegistry::path(AssetId id) const{
        return paths_.at(id);
    }
}
