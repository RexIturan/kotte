#pragma once

#include "kotte/entity_handle.hpp"

#include <cstdint>
#include <optional>
#include <raylib.h>

#include "sprite.hpp"

namespace kotte
{
    enum class EntityKind : std::uint8_t {
        player,
        bomb,
        crate,
        enemy,
        pickup
    };

    enum class CardinalDirection : std::uint8_t {
        up,
        right,
        down,
        left
    };

    struct BombState final {
        EntityHandle owner;
        float fuse_remaining = 0.0f;
        std::uint8_t blast_range = 0;
        bool detonation_requested = false;
        bool owner_cleared = false;
    };
    
    struct HealthState final {
        int health = 0;
        int max_health = 0;
        bool is_dead = false;
    };
    
    struct StatsState final {
        std::uint8_t bomb_reach = 0;
        std::uint8_t max_bomb_reach = 0;
        int bomb_count = 1;
    };
    
    struct InvulnerabilityState final {
        float timer = 0.0f;
        float timer_total = 0.0f;
        bool active = false;
    };
    
    // todo
    struct SpriteState final {
        int id = 0;
    };

    struct Entity final {
        EntityKind kind = EntityKind::crate;
        Vector2 world_position{};
        CardinalDirection movement_heading = CardinalDirection::right;
        std::optional<BombState> bomb_state;
        std::optional<HealthState> health_state;
        std::optional<StatsState> stats_state;
        std::optional<InvulnerabilityState> invulnerability_state;
        // todo
        std::optional<SpriteState> sprite_state;
        
        //todo move into animation state?
        
        // Seconds since this entity's mover last stood still; drives the
        // walk-cycle frame of characters (player and enemies). Unused by
        // other kinds.
        float animation_time = 0.0f;
        
        [[nodiscard]] static bool is_solid(EntityKind kind) noexcept;
        [[nodiscard]] static Rectangle entity_world_bounds(const Entity& entity, const Sprite& sprite) noexcept;
        [[nodiscard]] static Rectangle entity_collision_bounds(const Entity& entity) noexcept;
        [[nodiscard]] static Vector2 entity_offset(EntityKind kind) noexcept;
    };
}
