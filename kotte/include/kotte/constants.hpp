#pragma once

namespace kotte {
    // Matches the native size of the bombman asset pack's floor tiles
    // (tile_env*_floor.png); wall, crate and character art stands taller
    // than a single tile and is anchored at its base, not squeezed to fit.
    static constexpr int tile_width_ = 50;
    static constexpr int tile_height_ = 45;
    
    static constexpr int spatial_cell_tiles_ = 8;
    static constexpr float spatial_cell_size_ = static_cast<float>(std::max(tile_width_, tile_height_)) * spatial_cell_tiles_;
    static constexpr float player_speed_ = 240.0f;
    static constexpr float enemy_speed_ = 80.0f;
    static constexpr float bomb_fuse_seconds_ = 2.0f;
    // static constexpr std::uint8_t bomb_blast_range_ = 3;
    static constexpr float blast_effect_seconds_ = 0.35f;
    
    static constexpr Color background_color_{0x11, 0x22, 0x33, 0xff};
    static constexpr Color floor_colors_[3]{
        Color{0x38, 0x49, 0x52, 0xff},
        Color{0x3d, 0x4f, 0x59, 0xff},
        Color{0x42, 0x55, 0x60, 0xff}
    };
    static constexpr Color player_color_{0xf2, 0xc1, 0x4e, 0xff};
    static constexpr Color shield_color_{0x00, 0x00, 0xff, 0x60};
    static constexpr Color bomb_color_{0x20, 0x24, 0x2a, 0xff};
    static constexpr Color blast_color_{0xf2, 0x8f, 0x3b, 0xe8};
    static constexpr Color crate_color_{0xb0, 0x72, 0x3c, 0xff};
    static constexpr Color enemy_color_{0xd9, 0x4f, 0x70, 0xff};
    static constexpr Color pickup_color_{0x67, 0x4D, 0xF0, 0xff};
    static constexpr Color wall_color_{0x78, 0x5f, 0x47, 0xff};
    
    // debug colors
    static constexpr Color debug_collider_solid_color{0x5d, 0xdd, 0xff, 0xff}; // light blue
    static constexpr Color debug_collider_danger_color{0xff, 0x00, 0x00, 0xff}; // red
    static constexpr Color debug_collider_player_color{0x00, 0xff, 0x00, 0xff}; // green
    static constexpr Color debug_collider_destructable_color{0xff, 0x7d, 0xff, 0xff}; // light orange

    // start new data
    static constexpr int player_max_health_ = 5;
    static constexpr std::uint8_t player_init_bomb_reach_ = 1;
    static constexpr std::uint8_t player_init_max_bomb_reach_ = 10;
    static constexpr int player_bomb_count_ = 3;
    static constexpr float pickup_spawn_change_ = 1.0f;
    static constexpr float player_invulnerability_timer_ = 1.f;
    static constexpr int kills_to_win = 10;
    // end new data
}
