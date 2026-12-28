#pragma once
#include <raylib.h>

#include "entity.hpp"

namespace kotte {
    // todo move to color constants
    // constexpr Color player_color_{0xf2, 0xc1, 0x4e, 0xff};
    // constexpr Color shield_color_{0x00, 0x00, 0xff, 0x60};
    // constexpr Color bomb_color_{0x20, 0x24, 0x2a, 0xff};
    // constexpr Color blast_color_{0xf2, 0x8f, 0x3b, 0xe8};
    // constexpr Color crate_color_{0xb0, 0x72, 0x3c, 0xff};
    // constexpr Color enemy_color_{0xd9, 0x4f, 0x70, 0xff};
    // constexpr Color pickup_color_{0x67, 0x4D, 0xF0, 0xff};
    // constexpr Color wall_color_{0x78, 0x5f, 0x47, 0xff};
    
    
    [[nodiscard]] Color entity_color(EntityKind kind) noexcept;
    [[nodiscard]] float entity_roundness(EntityKind kind) noexcept;
} 

