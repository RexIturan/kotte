#include "kotte/asset_registry.hpp"

#include "kotte/ldtk.hpp"

#include <stdexcept>
#include <string>

namespace kotte
{
    // constexpr std::string_view walls_layer_identifier = "wall";
    // constexpr std::string_view crates_layer_identifier = "crates";
    // constexpr std::string_view bomb_layer_identifier = "bomb";
    // constexpr std::string_view pickup_layer_identifier = "pickup";
    
    constexpr std::string_view walls_tile_identifier = "wall";
    constexpr std::string_view crates_tile_identifier = "crate";
    constexpr std::string_view bomb_tile_identifier = "bomb";
    constexpr std::string_view pickup_tile_identifier = "pickup";
    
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

    // [[nodiscard]] std::filesystem::path tileset_path(const nlohmann::json& definitions, int tileset_uid){
    //     const nlohmann::json& tileset = ldtk::find_by_uid(definitions.at("tilesets"), tileset_uid);
    //     const std::string what = "an image for tileset '" + tileset.at("identifier").get<std::string>() + "'";
    //     return required_field(tileset, "relPath", what).get<std::string>();
    // }
    //
    // [[nodiscard]] int tile_uid(const nlohmann::json& project, const std::string_view& identifier){
    //     const nlohmann::json& definitions = project.at("defs");
    //     const nlohmann::json& tileset = ldtk::find_by_identifier(
    //         definitions.at("tilesets"), "identifier", identifier);
    //     return  required_field(
    //         tileset, "uid", "a tileset for layer 'crates'").get<int>();
    // }
    
    [[nodiscard]] std::filesystem::path tile_path(const nlohmann::json& project, const std::string_view& identifier){
        const nlohmann::json& definitions = project.at("defs");
        const nlohmann::json& tileset = ldtk::find_by_identifier(
            definitions.at("tilesets"), "identifier", identifier);
        const std::string what = "an image for tileset '" + tileset.at("identifier").get<std::string>() + "'";
        return required_field(tileset, "relPath", what).get<std::string>();
    }

    // [[nodiscard]] std::filesystem::path entity_tileset_path(
    //     const nlohmann::json& definitions,
    //     std::string_view entity_identifier){
    //     
    //     const nlohmann::json& entity = ldtk::find_by_identifier(
    //         definitions.at("entities"), "identifier", entity_identifier);
    //     const std::string what = "a tileset for entity '" + std::string{entity_identifier} + "'";
    //     return tileset_path(definitions, required_field(entity, "tilesetId", what).get<int>());
    // }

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
        // const nlohmann::json& definitions = project.at("defs");

        // const int crate_tileset_uid = tile_uid(project, crates_layer_identifier);
        // const int walls_tileset_uid = tile_uid(project, walls_layer_identifier);
        // const int bomb_tileset_uid = tile_uid(project, bomb_layer_identifier);
        // const int pickup_tileset_uid = tile_uid(project, pickup_layer_identifier);
        
        const std::filesystem::path rel_floor_path = required_field(
            ldtk::first_level(project), "bgRelPath", "a background image for the level").get<std::string>();

        
        const auto floor_path = (project_directory / rel_floor_path).lexically_normal();
        const auto player_path = (project_directory / tile_path(project, player_identifier)).lexically_normal();
        const auto enemy_path = (project_directory / tile_path(project, enemy_identifier)).lexically_normal();
        const auto wall_path = (project_directory / tile_path(project, walls_tile_identifier)).lexically_normal();
        const auto crate_path = (project_directory / tile_path(project, crates_tile_identifier)).lexically_normal();
        const auto bomb_path = (project_directory / tile_path(project, bomb_tile_identifier)).lexically_normal();
        const auto pickup_path = (project_directory / tile_path(project, pickup_tile_identifier)).lexically_normal();
        
        AssetRegistry registry;
        registry.add(AssetId::floor, floor_path);
        registry.add(AssetId::wall, wall_path);
        registry.add(AssetId::crate, crate_path);
        registry.add(AssetId::player, player_path);
        registry.add(AssetId::enemy, enemy_path);
        registry.add(AssetId::bomb, bomb_path);
        registry.add(AssetId::pickup, pickup_path);
        return registry;
    }

    void AssetRegistry::add(AssetId id, const std::filesystem::path& path){
        paths_.insert_or_assign(id, path.lexically_normal());
    }

    const std::filesystem::path& AssetRegistry::path(AssetId id) const{
        return paths_.at(id);
    }
}
