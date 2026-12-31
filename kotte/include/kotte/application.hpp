#pragma once

#include "kotte/camera.hpp"
#include "kotte/entity.hpp"
#include "kotte/entity_store.hpp"
#include "kotte/random.hpp"
#include "kotte/renderer.hpp"
#include "kotte/spatial_grid.hpp"
#include "kotte/tile_map.hpp"
#include "kotte/window.hpp"
#include "kotte/input.hpp"

#include <cstddef>
#include <cstdint>
#include <raylib.h>
#include <string_view>
#include <vector>

#include "asset_manager.hpp"
#include "character_sprite.hpp"
#include "level.hpp"
#include "ui.hpp"
#include "world.hpp"
#include "util/vector_extension.hpp"

namespace kotte
{
    enum class Game_Sate {
        Start,
        Playing,
        Won,
        Lost
    };
    
    struct CollisionDiagnostics final {
        std::size_t enemy_updates = 0;
        std::size_t movement_attempts = 0;
        std::size_t spatial_queries = 0;
        std::size_t cells_visited = 0;
        std::size_t candidate_references = 0;
        std::size_t unique_candidates = 0;
        std::size_t exact_tests = 0;
        std::size_t contacts = 0;
        std::size_t wall_blocks = 0;
        std::size_t blocked_moves = 0;
        std::size_t enemy_turns = 0;
    };

    class Application final{
    public:
        Application(
            int window_width,
            int window_height,
            std::string_view title,
            const ConfigManager& config_manager,
            const Config& config,
            const World& world,
            int target_fps = 0);

        Application(const Application&) = delete;
        Application& operator=(const Application&) = delete;

        void run();
        void request_exit() noexcept;

    private:
        struct FrameActions final {
            Vector2 player_movement_direction{};
            bool place_bomb = false;
        };

        struct PlaceBombRequest final {
            EntityHandle owner;
            Vector2 world_position{};
        };

        struct BombDetonated final {
            EntityHandle bomb;
            EntityHandle owner;
            Vector2 world_position{};
            std::uint8_t blast_range = 0;
        };

        struct DestroyEntityRequest final {
            EntityHandle entity;
        };

        struct DamageEntityRequest final {
            EntityHandle entity;
            int damage;
        };
        
        struct SpawnPickupRequest final {
            Vector2 world_position;
        };
        
        struct TriggerBombRequest final {
            EntityHandle entity;
        };
        
        struct BlastEffect final {
            std::vector<Vector2> tile_centers;
            float remaining_seconds = 0.0f;
        };

        void check_game_over();
        void handle_ui_actions();
        void run_frame(float delta_time);
        void begin_frame() noexcept;
        void init_game();
        void reset_runtime_data();
        void start_game();
        void reset_game();
        void load_next_level();
        void init_level();
        void collect_frame_menu_actions() noexcept;
        void collect_frame_actions() noexcept;
        void check_bomb_clearance() noexcept;
        void update_pickups();
        void update_gameplay(float delta_time);
        void update_timed_gameplay(float delta_time);
        void resolve_gameplay_facts();
        void apply_pickup_spawn();
        void apply_structural_mutations();
        void update_presentation(float delta_time);
        void update_player(float delta_time);
        void try_move_player(Vector2 axis_displacement);
        void update_enemies(float delta_time);
        void queue_bomb_placement();
        void apply_entity_destructions();
        void apply_bomb_placements();
        [[nodiscard]] bool resolve_blast_tile(
            BlastEffect& effect,
            int column,
            int row);
        void append_blast_ray(
            BlastEffect& effect,
            int origin_column,
            int origin_row,
            int column_step,
            int row_step,
            std::uint8_t range);
        void update_camera(float delta_time) noexcept;
        void render_debug_hud(
            std::size_t visible_entities, std::size_t tiles_rendered, std::size_t exact_visibility_tests
        );
        void render_hud();
        void render_start_hud() const;
        void render();
        void render_game_over() const;
        void populate_entities(const Level& level);
        void initialize_enemies();
        [[nodiscard]] Entity& entity(EntityHandle handle) noexcept;
        [[nodiscard]] const Entity& entity(EntityHandle handle) const noexcept;
        [[nodiscard]] Entity& player() noexcept;
        [[nodiscard]] const Entity& player() const noexcept;
        
        [[nodiscard]] Entity spawn_entity(int x, int y, EntityKind kind) const noexcept;
        
        [[nodiscard]] static Vector2 tile_floor_anchor(int column, int row, float tile_width, float tile_height) noexcept;
        
        [[nodiscard]] bool collision_bounds_overlap_wall(Rectangle collision_bounds) const noexcept;
        [[nodiscard]] bool entity_movement_is_blocked(
            EntityHandle moving_entity_handle,
            Vector2 proposed_position);
        [[nodiscard]] static Vector2 cardinal_vector(CardinalDirection direction) noexcept;
        [[nodiscard]] CardinalDirection different_enemy_direction(CardinalDirection current_direction);
        [[nodiscard]] bool owner_has_bomb_slots_open(EntityHandle owner) const noexcept;
        [[nodiscard]] Vector2Int tile_coord(Vector2 world_position) const noexcept;
        [[nodiscard]] static Vector2 tile_center(Vector2 world_position) noexcept;
        [[nodiscard]] static Vector2 tile_center(int column, int row) noexcept;
        
        [[nodiscard]] static std::string get_game_state_name(Game_Sate state) noexcept;
        
        [[nodiscard]] void load_textures() noexcept;
        [[nodiscard]] void clear_textures() noexcept;
        [[nodiscard]] void reload_textures() noexcept;
        
        
        Game_Sate state_ = Game_Sate::Start;
        bool show_debug_ = false;
        int starting_enemies_ = 0;
        bool exit_requested_ = false;
        int room_width_;
        int room_height_;
        
        Window window_; // Constructed first, destroyed last.
        // Textures belong to the window's GL context, so the manager that
        // owns them comes right after it. The handles below are non-owning
        // views into the manager, looked up once at construction.
        
        AssetManager assets_;
        
        // move to application state
        Sprite floor_sprite_;
        Sprite wall_sprite_;
        Sprite crate_sprite_;
        Sprite bomb_sprite_;
        Sprite pickup_sprite_;
        Sprite fire_sprite_;
        CharacterSprite player_sprite_;
        CharacterSprite enemy_sprite_;
        
        Input input_;
        Camera camera_;
        Random random_;
        TileMap map_;
        EntityStore entities_;
        World world_;
        Level level_;
        SpatialGrid spatial_grid_;
        Renderer renderer_;
        FrameActions frame_actions_;
        UiActions ui_actions_;
        UiState ui_state_;
        CollisionDiagnostics collision_diagnostics_;
        ConfigManager config_manager_;
        Config config_;
        EntityHandle player_handle_;
        
        std::vector<EntityHandle> enemy_handles_;
        std::vector<EntityHandle> active_bomb_handles_;
        std::vector<EntityHandle> pickup_handles_;
        std::vector<PlaceBombRequest> place_bomb_requests_;
        std::vector<BombDetonated> bomb_detonated_facts_;
        std::vector<DestroyEntityRequest> destroy_entity_requests_;
        std::vector<SpawnPickupRequest> spawn_pickup_request_;
        std::vector<TriggerBombRequest> trigger_bomb_request_;
        std::vector<DamageEntityRequest> damage_entity_requests_;
        std::vector<BlastEffect> blast_effects_;
    };
}
