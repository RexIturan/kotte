#include "kotte/entity.hpp"
#include "kotte/constants.hpp"
#include <raymath.h>

namespace kotte {
    Rectangle Entity::entity_world_bounds(const Entity& entity, const Sprite& sprite) noexcept {
        // Vector2 size{};
        // switch(entity.kind){
        //     case EntityKind::player: size = {24.0f, 32.0f}; break;
        //     case EntityKind::bomb: size = {22.0f, 22.0f}; break;
        //     case EntityKind::crate: size = {36.0f, 48.0f}; break;
        //     case EntityKind::enemy: size = {28.0f, 30.0f}; break;
        //     case EntityKind::pickup: size = {20.0f, 20.0f}; break;
        // }
        //
        // const Vector2 top_left = entity.world_position
        //     - entity_offset(entity.kind)
        //     - Vector2{size.x / 2.0f, size.y};
        // return {top_left.x, top_left.y, size.x, size.y};
        
        Vector2 size{};
        switch(entity.kind){
            // Characters are one spritesheet frame and crates their whole image,
            // both drawn at native size. The bomb remains a placeholder until its
            // art is wired in.
            case EntityKind::player: size = sprite.frame_size(); break;
            case EntityKind::bomb: size = {22.0f, 22.0f}; break;
            case EntityKind::crate: size = sprite.frame_size(); break;
            case EntityKind::enemy: size = sprite.frame_size(); break;
        }

        const Vector2 top_left = entity.world_position - Vector2{size.x / 2.0f, size.y};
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
            case EntityKind::bomb: size = {18.0f, 12.0f}; break;
            case EntityKind::crate: size = {32.0f, 32.0f}; break;
        }

        const Vector2 top_left = entity.world_position - Vector2{size.x / 2.0f, size.y};
        return {top_left.x, top_left.y, size.x, size.y};
    }
    
    Vector2 Entity::entity_offset(const EntityKind kind) noexcept {
        Vector2 offset{0,0};
        switch(kind){
            case EntityKind::player: offset = {0, 0}; break;
            case EntityKind::bomb:   offset = {0, -10}; break;
            case EntityKind::crate:  offset = {0, -18}; break;
            case EntityKind::enemy:  offset = {0, 0}; break;
            case EntityKind::pickup:  offset = {0, -10}; break;
        }
        
        return offset;
    }
}
