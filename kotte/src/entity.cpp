#include "kotte/entity.hpp"
#include "kotte/constants.hpp"
#include <raymath.h>

namespace kotte {
    
    // todo move to model?
    Rectangle Entity::entity_world_bounds(const Entity& entity, const Sprite& sprite) noexcept {
        Vector2 size = sprite.frame_size();

        const Vector2 top_left = entity.world_position + entity_offset(entity.kind) - Vector2{size.x / 2.0f, size.y};
        return {top_left.x, top_left.y, size.x, size.y};
    }

    bool Entity::is_solid(EntityKind kind) noexcept {
        switch(kind){
            case EntityKind::player:
            case EntityKind::crate:
            case EntityKind::enemy:
                return true;
            case EntityKind::bomb:
                // true for now, has special logic
                return true;
            case EntityKind::pickup:
                return false;
        }

        return false;
    }

    Rectangle Entity::entity_collision_bounds(const Entity& entity) noexcept {
        // Collision uses a smaller footprint around the part touching the
        // floor. The complete visual rectangle remains in the spatial grid so
        // broad-phase queries conservatively find every possible contact.
        Vector2 size{};
        switch(entity.kind){
            // Characters share one footprint around the feet, independent of
            // facing direction: enemies are the player's art recoloured. Its
            // width fills a whole tile so a mover fits a one-tile corridor.
            case EntityKind::player:
            case EntityKind::enemy:
                size = {static_cast<float>(tile_width_) - 1.f, 16.0f};
                break;
            case EntityKind::bomb: size = {tile_width_, tile_height_}; break;
            case EntityKind::crate: size = {tile_width_, tile_height_}; break;
            case EntityKind::pickup: size = {20.0f, 32.0f}; break;
        }

        const Vector2 top_left = entity.world_position + entity_offset(entity.kind) - Vector2{size.x / 2.0f, size.y};
        return {top_left.x, top_left.y, size.x, size.y};
    }
    
    Vector2 Entity::entity_offset(const EntityKind kind) noexcept {
        Vector2 offset{0,0};
        switch(kind){
            case EntityKind::player: offset = {0, 0}; break;
            case EntityKind::bomb:   offset = {0, tile_height_/2.f}; break;
            // case EntityKind::crate:  offset = {0, 0}; break;
            // case EntityKind::enemy:  offset = {0, 0}; break;
            // case EntityKind::pickup:  offset = {0, 0}; break;
            default: offset = {0, 0}; break;
        }
        
        return offset;
    }
}
