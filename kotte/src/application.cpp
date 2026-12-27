#include "kotte/application.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <format>
#include <raymath.h>
#include <string>
#include <utility>

namespace kotte
{    
    // Computes a tile texture's destination at its native size, anchored
    // to the bottom of the cell and centred horizontally. Floor art
    // matches the cell exactly; wall art stands taller and is meant to
    // spill upward into the row above, the same "anchored at the base"
    // idea used for entity sprites taller than their footprint.
    [[nodiscard]] Rectangle tile_texture_destination(
        const Texture2D& texture, Vector2 cell_screen_position, int cell_width, int cell_height){
        return {
            cell_screen_position.x + (static_cast<float>(cell_width) - static_cast<float>(texture.width)) / 2.0f,
            cell_screen_position.y + static_cast<float>(cell_height) - static_cast<float>(texture.height),
            static_cast<float>(texture.width),
            static_cast<float>(texture.height)
        };
    }

    // Resolves player input intent into a facing direction and a
    // walk-cycle timer; movement blocked by collision still turns the
    // player to face the attempted direction.
    void advance_player_animation(Entity& player_entity, Vector2 input_direction, float delta_time){
        if(input_direction.x == 0.0f && input_direction.y == 0.0f){
            player_entity.animation_time = 0.0f;
            return;
        }

        player_entity.movement_heading = std::abs(input_direction.x) >= std::abs(input_direction.y)
            ? (input_direction.x > 0.0f ? CardinalDirection::right : CardinalDirection::left)
            : (input_direction.y > 0.0f ? CardinalDirection::down : CardinalDirection::up);
        player_entity.animation_time += delta_time;
    }
    
    // apparently the order of initilization is important
    Application::Application(
        int width,
        int height,
        std::string_view title,
        const Config& config,
        const Level& level,
        const AssetRegistry& asset_registry,
        int target_fps)
        : window_{width, height, title, target_fps} 
        , assets_(asset_registry)
        , floor_texture_{assets_.texture(AssetId::floor)}    , wall_texture_{assets_.texture(AssetId::wall)}
        , crate_texture_{assets_.texture(AssetId::crate)}
        , player_sprite_{assets_.texture(AssetId::player)}
        , enemy_sprite_{assets_.texture(AssetId::enemy)}
        , input_{config}
        , camera_{window_.size()}
        , random_{seed(config)}
        , room_width_{tile_map_width(config)}
        , room_height_{tile_map_height(config)}
        , level_{level}
        , map_{make_room(level)}
        , spatial_grid_{{
            static_cast<float>(map_.width() * tile_size_),
            static_cast<float>(map_.height() * tile_size_)}, spatial_cell_size_}
        , config_{config}{
        
        ui_init();
        
        init_game();
    }

    void Application::init_game() {
        random_ = Random{seed(config_)};
        map_ = TileMap{make_room(level_)};
        spatial_grid_ = SpatialGrid{
            {static_cast<float>(map_.width() * tile_size_), static_cast<float>(map_.height() * tile_size_)},
            spatial_cell_size_
        };
        
        // recreate game
        populate_entities(level_);
        initialize_enemies();
    }
    
    void Application::reset_game() {
        // destroy spacial grid
        spatial_grid_.clear();
        
        // delete entities store
        entities_.clear();
        
        // delete entities handles
        // clear handles
        enemy_handles_.clear();
        active_bomb_handles_.clear();
        pickup_handles_.clear();
        
        // clear requests
        destroy_entity_requests_.clear();
        place_bomb_requests_.clear();
        bomb_detonated_facts_.clear();
        destroy_entity_requests_.clear();
        damage_entity_requests_.clear();
        spawn_pickup_request_.clear();
        trigger_bomb_request_.clear();
        blast_effects_.clear();
        
        init_game();
        
        state_ = Game_Sate::Playing;
    }
        
    void Application::run(){
        while(!window_.should_close() && !exit_requested_){
            run_frame(GetFrameTime());
        }
    }

    void Application::run_frame(float delta_time){
        // Full frame order:
        // 1. Reset frame-local state.
        // 2. Translate input into gameplay intent.
        // 3. Update ordinary gameplay and queue structural requests.
        // 4. Update timed gameplay independently of camera visibility.
        // 5. Resolve gameplay facts into response decisions.
        // 6. Apply structural mutations at one synchronization point.
        // 7. Update presentation state from the synchronized world.
        // 8. Extract, sort, and draw this frame's presentation values.
        //
        // Keeping one call site per phase makes event lifetime and mutation
        // boundaries visible as the simulation grows.
        begin_frame();
        
        // only run logic loop if playing
        if (state_ == Game_Sate::Playing) {
            collect_frame_actions();
            update_gameplay(delta_time);
            update_timed_gameplay(delta_time);
            resolve_gameplay_facts();
            apply_structural_mutations();
            
            // check game over
            //todo move somewhere
            // losing has priority
            auto p_entity = player(); 
            if (p_entity.health_state && p_entity.health_state.value().is_dead) {
                state_ = Game_Sate::Lost;
            }
            else if (starting_enemies_ - enemy_handles_.size() >= kills_to_win) {
                state_ = Game_Sate::Won;
            }
            else if (enemy_handles_.empty()) {
                state_ = Game_Sate::Won;
            }
        } else {
            collect_frame_menu_actions();    
        }
        
        update_presentation(delta_time);
        render();
    }

    void Application::begin_frame() noexcept{
        // Every request must be consumed by the previous frame's mutation phase.
        assert(place_bomb_requests_.empty());
        assert(bomb_detonated_facts_.empty());
        assert(destroy_entity_requests_.empty());
        frame_actions_ = {};
        collision_diagnostics_ = {};
    }

    void Application::collect_frame_menu_actions() noexcept {
        if(IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_Q)){
            request_exit();
        }
        
        if (IsKeyPressed(KEY_R)){
            reset_game();
        }
    }

    void Application::collect_frame_actions() noexcept{
        if(input_.pressed(Action::quit)){
            request_exit();
        }
        
        if(input_.pressed(Action::debug)){
            show_debug_ = !show_debug_;
        }
        
        if (input_.pressed(Action::restart)){
            reset_game();
        }
        
        frame_actions_.place_bomb = input_.pressed(Action::place_bomb);
        frame_actions_.player_movement_direction = input_.get(Direction::move);
    }

    void Application::update_gameplay(float delta_time){
        // The player and every enemy are movers; each asks its own collision question.
        update_player(delta_time);
        update_enemies(delta_time);
        
        check_bomb_clearance();
        update_pickups();
        
        // check enemy player collision?
        
        queue_bomb_placement();
    }

    void Application::update_timed_gameplay(float delta_time){
        // This list is independent of camera queries, so off-screen fuses advance.
        for(const EntityHandle bomb_handle : active_bomb_handles_){
            Entity* bomb = entities_.try_get(bomb_handle);
            if(bomb == nullptr || !bomb->bomb_state.has_value()
                || bomb->bomb_state->detonation_requested){
                continue;
            }

            BombState& state = *bomb->bomb_state;
            state.fuse_remaining -= delta_time;
            if(state.fuse_remaining > 0.0f){
                continue;
            }

            state.fuse_remaining = 0.0f;
            state.detonation_requested = true;

            // The fact owns every value needed by later phases; it does not
            // borrow the bomb that will eventually request its own destruction.
            bomb_detonated_facts_.push_back({
                bomb_handle,
                state.owner,
                bomb->world_position,
                state.blast_range
            });
        }
        
        // invulnerability timer update
        auto& player_entity = player();
        if (player_entity.invulnerability_state && player_entity.invulnerability_state->active) {
            player_entity.invulnerability_state->timer -= delta_time;
            if (player_entity.invulnerability_state->timer <= 0) {
                player_entity.invulnerability_state->timer = 0.0f;
                player_entity.invulnerability_state->active = false;    
            }
        }
    }

    void Application::resolve_gameplay_facts(){
        for(const BombDetonated& fact : bomb_detonated_facts_){
            BlastEffect effect;
            effect.remaining_seconds = blast_effect_seconds_;
            effect.tile_centres.reserve(static_cast<std::size_t>(fact.blast_range) * 4 + 1);

            const float tile_extent = static_cast<float>(tile_size_);
            const int origin_column = static_cast<int>(std::floor(fact.world_position.x / tile_extent));
            const int origin_row = static_cast<int>(std::floor(fact.world_position.y / tile_extent));
            (void) resolve_blast_tile(effect, origin_column, origin_row);

            // The detonating bomb must disappear even if its presentation or
            // collision bounds change independently of blast-tile detection.
            destroy_entity_requests_.push_back({fact.bomb});

            append_blast_ray(effect, origin_column, origin_row, 0, -1, fact.blast_range);
            append_blast_ray(effect, origin_column, origin_row, 1, 0, fact.blast_range);
            append_blast_ray(effect, origin_column, origin_row, 0, 1, fact.blast_range);
            append_blast_ray(effect, origin_column, origin_row, -1, 0, fact.blast_range);

            blast_effects_.push_back(std::move(effect));
        }

        bomb_detonated_facts_.clear();
        
        //todo is this the right place?
        // allows for multiple instances of damage in one frame
        for (DamageEntityRequest& damage_entity_request : damage_entity_requests_) {
            Entity* entity = entities_.try_get(damage_entity_request.entity);
            
            // ignore dead and invalid entities
            if (entity == nullptr || !entity->health_state.has_value() || entity->health_state.value().is_dead) {
                continue;
            }

            // ignore invulnerable entities
            if (entity->invulnerability_state && entity->invulnerability_state->active) {
                continue;
            }
            
            // deal damage
            auto& health_state = entity->health_state.value();
            health_state.health -= damage_entity_request.damage;
            if (health_state.health <= 0) {
                health_state.is_dead = true;
            }
            
            // start invulnerability timer
            if (entity->invulnerability_state) {
                entity->invulnerability_state->active = true;
                entity->invulnerability_state->timer = entity->invulnerability_state->timer_total;
            }
        }
        
        damage_entity_requests_.clear();

        for (auto request : trigger_bomb_request_) {
            auto entity = entities_.try_get(request.entity);
            if (entity && entity->bomb_state) {
                entity->bomb_state.value().fuse_remaining = 0.0;    
            }
        }
        
        trigger_bomb_request_.clear();
    }

    void Application::apply_structural_mutations(){
        // Entity storage and every derived index change only at this boundary.
        apply_pickup_spawn();
        apply_entity_destructions();
        apply_bomb_placements();
    }

    void Application::update_presentation(float delta_time){
        for(BlastEffect& effect : blast_effects_){
            effect.remaining_seconds -= delta_time;
        }
        std::erase_if(blast_effects_, [](const BlastEffect& effect){
            return effect.remaining_seconds <= 0.0f;
        });

        update_camera(delta_time);
    }
    
    void Application::check_bomb_clearance() noexcept {
        for (auto bomb_handle : active_bomb_handles_) {
            Entity& bomb = entity(bomb_handle);
            assert(bomb.bomb_state.has_value());
            if (!bomb.bomb_state) {
                continue;
            }
            
            auto bomb_state = bomb.bomb_state.value();
            auto bomb_bounds = entity_collision_bounds(bomb);
            
            if (bomb_state.owner_cleared) {
                continue;
            }
            
            const SpatialQuery spatial_query = spatial_grid_.query(bomb_bounds);
            //todo maybe add?
            // ++collision_diagnostics_.spatial_queries;
            // collision_diagnostics_.cells_visited += spatial_query.cells_visited;
            // collision_diagnostics_.candidate_references += spatial_query.candidate_references;
            // // These counters aggregate work across movers, not globally unique entities.
            // collision_diagnostics_.unique_candidates += spatial_query.entity_handles.size();
            
            for(const EntityHandle candidate_handle : spatial_query.entity_handles) {
                if (candidate_handle != bomb_state.owner) {
                    continue;
                }
                
                const Entity* candidate = entities_.try_get(candidate_handle);
                if (!CheckCollisionRecs(bomb_bounds, entity_collision_bounds(*candidate))) {
                    bomb.bomb_state.value().owner_cleared = true;
                }
            }
          
        }
    }

    void Application::update_pickups() {
        Entity& player_entity = player();
        auto player_bounds = entity_collision_bounds(player_entity);
        
        for(const EntityHandle& pickup_handle : pickup_handles_) {
            Entity& pickup = entity(pickup_handle);
            
            if (CheckCollisionRecs(entity_collision_bounds(pickup), player_bounds)) {
                // todo change player stats here or later?
                if (player_entity.stats_state) {
                    auto& stats = player_entity.stats_state.value(); 
                    if (stats.bomb_reach < stats.max_bomb_reach) {
                        stats.bomb_reach++;    
                    }    
                }
                
                destroy_entity_requests_.push_back({pickup_handle});
            }            
        }
    }
    
    void Application::update_player(float delta_time){
        const Vector2 direction = frame_actions_.player_movement_direction;

        Entity& player_entity = player();
        
        if (player_entity.health_state.has_value() && player_entity.health_state.value().is_dead) {
            return;
        }
        
        const Rectangle old_world_bounds = entity_world_bounds(player_entity);
        const Vector2 displacement = direction * (player_speed_ * delta_time);

        // Separate proposals let a clear axis slide along a blocked one.
        if(displacement.x != 0.0f){
            try_move_player({displacement.x, 0.0f});
        }
        if(displacement.y != 0.0f){
            try_move_player({0.0f, displacement.y});
        }

        const Rectangle player_bounds = entity_world_bounds(player_entity);
        const Vector2 bounds_offset = player_entity.world_position - Vector2{player_bounds.x, player_bounds.y};
        const float floor_left = static_cast<float>(tile_size_);
        const float floor_top = static_cast<float>(tile_size_);
        const float floor_right = static_cast<float>((map_.width() - 1) * tile_size_);
        const float floor_bottom = static_cast<float>((map_.height() - 1) * tile_size_);
        const Vector2 minimum_position{floor_left + bounds_offset.x, floor_top + bounds_offset.y};
        const Vector2 maximum_position{floor_right - bounds_offset.x, floor_bottom};
        player_entity.world_position = Vector2Clamp(player_entity.world_position, minimum_position, maximum_position);

        const Rectangle new_world_bounds = entity_world_bounds(player_entity);
        spatial_grid_.update(player_handle_, old_world_bounds, new_world_bounds);
    }

    void Application::try_move_player(Vector2 axis_displacement){
        // Propose one horizontal or vertical player movement.
        ++collision_diagnostics_.movement_attempts;

        Entity& player_entity = player();
        const Vector2 proposed_position = player_entity.world_position + axis_displacement;

        // Detect possible contacts using the mover's proposed collision bounds.
        if(entity_movement_is_blocked(player_handle_, proposed_position)){
            // Respond by rejecting only this blocked player axis.
            ++collision_diagnostics_.blocked_moves;
            return;
        }

        // Accept the clear proposal; grid synchronization happens after both axes.
        player_entity.world_position = proposed_position;
    }

    void Application::update_enemies(float delta_time){
        // The update list contains every enemy, not only those returned by the
        // camera query. Off-screen enemies therefore keep simulating normally.
        for(const EntityHandle enemy_handle : enemy_handles_){
            // Each enemy is one mover with one cardinal movement attempt.
            ++collision_diagnostics_.enemy_updates;
            ++collision_diagnostics_.movement_attempts;

            Entity& enemy = entity(enemy_handle);
            const Rectangle old_world_bounds = entity_world_bounds(enemy);
            // Propose one cardinal movement for this enemy.
            const Vector2 direction = cardinal_vector(enemy.movement_heading);
            const Vector2 displacement = direction * (enemy_speed_ * delta_time);
            const Vector2 proposed_position = enemy.world_position + displacement;

            // Detect a possible contact using this enemy's proposed bounds.
            if(entity_movement_is_blocked(enemy_handle, proposed_position)){
                // Respond by turning without moving; retry the new heading next update.
                ++collision_diagnostics_.blocked_moves;
                ++collision_diagnostics_.enemy_turns;
                enemy.movement_heading = different_enemy_direction(enemy.movement_heading);
                continue;
            }

            enemy.world_position = proposed_position;
            const Rectangle new_world_bounds = entity_world_bounds(enemy);

            // Synchronize this accepted move before the next enemy query.
            spatial_grid_.update(enemy_handle, old_world_bounds, new_world_bounds);
        }
    }

    void Application::queue_bomb_placement(){
        if(!frame_actions_.place_bomb){
            return;
        }

        // Capture values rather than an Entity reference because the request
        // deliberately outlives this simulation phase.
        
        // potential change to make the bomb appear higher than directly on the "feet" of the player
        // const Vector2 player_bomb_place_offset = Vector2{0, entity_collision_bounds(player()).height/2}; 
        place_bomb_requests_.push_back({
            player_handle_,
            tile_centre(player().world_position)
        });
    }

    void Application::apply_bomb_placements(){
        for(const PlaceBombRequest& request : place_bomb_requests_){
            const Entity* owner = entities_.try_get(request.owner);
            if(owner == nullptr || owner->kind != EntityKind::player
                || !owner_has_bomb_slots_open(request.owner) || !owner->stats_state){
                continue;
            }
            
            auto stats = owner->stats_state.value();

            const Entity bomb{
                .kind = EntityKind::bomb,
                .world_position = request.world_position,
                .bomb_state = BombState{
                    .owner = request.owner,
                    .fuse_remaining = bomb_fuse_seconds_,
                    .blast_range = stats.bomb_reach
                }
            };
            
            auto query_result = spatial_grid_.query(entity_collision_bounds(bomb));
            bool placement_blocked = false;
            for (auto potential_blocker : query_result.entity_handles) {
                auto entity = entities_.try_get(potential_blocker);
                
                if (!entity) {
                    continue;
                }
                
                if (CheckCollisionRecs(entity_collision_bounds(bomb), entity_collision_bounds(*entity))) {
                    switch (entity->kind) {
                        case EntityKind::crate:
                        case EntityKind::bomb:
                            placement_blocked = true;
                            break;
                        case EntityKind::player:
                        case EntityKind::enemy:
                        case EntityKind::pickup:
                            break;
                    }
                }
            }
            
            if (placement_blocked) {
                continue;
            }
            
            const EntityHandle bomb_handle = entities_.create(bomb);

            // The store owns the bomb; these handles are synchronized, non-owning
            // views used by spatial queries and timed gameplay.
            spatial_grid_.insert(bomb_handle, entity_world_bounds(bomb));
            active_bomb_handles_.push_back(bomb_handle);
        }

        place_bomb_requests_.clear();
    }

    void Application::apply_pickup_spawn() {
        for (auto & request : spawn_pickup_request_) {
            if (random_.coin_flip(pickup_spawn_change_)) {
                auto new_entity = Entity{EntityKind::pickup, request.world_position};
                const EntityHandle handle = entities_.create(new_entity);
                spatial_grid_.insert(handle, entity_world_bounds(new_entity));
                pickup_handles_.push_back(handle);
            }
        }
        
        spawn_pickup_request_.clear();
    }
    
    void Application::apply_entity_destructions(){
        // A moving entity may overlap several blast tiles, and several bombs may
        // reach it in one frame. Canonicalizing requests makes that multiplicity
        // explicit instead of depending on a forgiving destruction order.
        std::ranges::sort(destroy_entity_requests_, {}, &DestroyEntityRequest::entity);
        const auto duplicate_tail = std::ranges::unique(
            destroy_entity_requests_, {}, &DestroyEntityRequest::entity);
        destroy_entity_requests_.erase(duplicate_tail.begin(), duplicate_tail.end());

        for(const DestroyEntityRequest& request : destroy_entity_requests_){
            const Entity* doomed = entities_.try_get(request.entity);
            if(doomed == nullptr){
                continue;
            }

            // Spatial membership is derived from the live entity, so remove it
            // while the handle can still resolve to the bounds used at insertion.
            spatial_grid_.remove(request.entity, entity_world_bounds(*doomed));
            const bool destroyed = entities_.destroy(request.entity);
            assert(destroyed);
            (void) destroyed;
        }

        // These update lists are non-owning views. A single cleanup pass keeps
        // their iteration dense without teaching each destruction source about
        // every list that happens to reference an entity.
        std::erase_if(enemy_handles_, [this](EntityHandle handle){
            return !entities_.contains(handle);
        });
        std::erase_if(active_bomb_handles_, [this](EntityHandle handle){
            return !entities_.contains(handle);
        });
        std::erase_if(pickup_handles_, [this](EntityHandle handle){
            return !entities_.contains(handle);
        });
        
        destroy_entity_requests_.clear();
    }

    bool Application::resolve_blast_tile(
        BlastEffect& effect,
        int column,
        int row){
        const Vector2 centre = tile_centre(column, row);
        effect.tile_centres.push_back(centre);

        const float tile_extent = static_cast<float>(tile_size_);
        const Rectangle tile_bounds{
            static_cast<float>(column) * tile_extent,
            static_cast<float>(row) * tile_extent,
            tile_extent,
            tile_extent
        };
        const SpatialQuery contacts = spatial_grid_.query(tile_bounds);
        bool blocked_by_crate = false;

        // todo bomb damage in bomb entity?
        constexpr int bomb_damage = 1;
        for(const EntityHandle handle : contacts.entity_handles){
            const Entity* candidate = entities_.try_get(handle);
            if(candidate == nullptr
                || !CheckCollisionRecs(tile_bounds, entity_collision_bounds(*candidate))){
                continue;
            }

            switch(candidate->kind){
            case EntityKind::bomb:
                    //todo timer == 0
                    
                    trigger_bomb_request_.push_back({handle});
                break;
            case EntityKind::enemy:
                destroy_entity_requests_.push_back({handle});
                break;
            case EntityKind::crate:
                spawn_pickup_request_.push_back({candidate->world_position});
                destroy_entity_requests_.push_back({handle});
                blocked_by_crate = true;
                break;
            case EntityKind::pickup:
                destroy_entity_requests_.push_back({handle});
                break;
            case EntityKind::player:
                damage_entity_requests_.push_back({handle, bomb_damage});    
                break;
            }
        }

        return blocked_by_crate;
    }

    void Application::append_blast_ray(
        BlastEffect& effect,
        int origin_column,
        int origin_row,
        int column_step,
        int row_step,
        std::uint8_t range){
        for(int distance = 1; distance <= static_cast<int>(range); ++distance){
            const int column = origin_column + column_step * distance;
            const int row = origin_row + row_step * distance;
            if(!map_.contains(column, row) || map_.at(column, row).type == TileType::wall){
                break;
            }

            if(resolve_blast_tile(effect, column, row)){
                break;
            }
        }
    }

    void Application::update_camera(float delta_time) noexcept{
        (void) delta_time; // name the argument to avoid the static analyzer yelling at us. :) We'll animate the camera later.
        camera_.set_viewport_size(window_.size());
        camera_.set_centre(player().world_position);
    }

    void Application::render_debug_hud(
        std::size_t visible_entities, std::size_t tiles_rendered, std::size_t exact_visibility_tests
    ) {
        std::string diagnostics;
        const double percent_of_entities = entities_.live_count() == 0
            ? 0.0
            : 100.0 * static_cast<double>(visible_entities) / static_cast<double>(entities_.live_count());

        // A naive collision loop would test every entity for every movement
        // attempt. Compare that full-scan count with the local broad-phase
        // candidates; this is candidate reduction, not a measured FPS gain.
        const double naive_collision_work = static_cast<double>(collision_diagnostics_.movement_attempts)
            * static_cast<double>(entities_.live_count());
        const double broad_phase_reduction = naive_collision_work == 0.0
            ? 0.0
            : 100.0 * (1.0 - static_cast<double>(collision_diagnostics_.unique_candidates) / naive_collision_work);

        DrawFPS(GetScreenWidth() - 100, 2);

        const double percent_of_world = map_.tile_count() == 0
            ? 0.0
            : 100.0 * static_cast<double>(tiles_rendered) / static_cast<double>(map_.tile_count());
        diagnostics = std::format(
            "tiles rendered: {} ({:.1f}% of world)", tiles_rendered, percent_of_world);
        DrawText(diagnostics.c_str(), 10, 10, 20, RAYWHITE);

        diagnostics = std::format(
            "entities: {} visible ({:.1f}% of {}) | {} visibility tests | {} commands",
            visible_entities,
            percent_of_entities,
            entities_.live_count(),
            exact_visibility_tests,
            renderer_.command_count());
        DrawText(diagnostics.c_str(), 10, 34, 20, RAYWHITE);

        diagnostics = std::format(
            "enemies updated: {} | active bombs: {} | blast effects: {}",
            collision_diagnostics_.enemy_updates,
            active_bomb_handles_.size(),
            blast_effects_.size());
        DrawText(diagnostics.c_str(), 10, 58, 20, RAYWHITE);

        diagnostics = std::format(
            "broad phase: {} candidates | {:.1f}% fewer than full scan",
            collision_diagnostics_.unique_candidates, broad_phase_reduction);
        DrawText(diagnostics.c_str(), 10, 82, 20, RAYWHITE);

        diagnostics = std::format(
            "narrow phase: {} exact tests | {} contacts",
            collision_diagnostics_.exact_tests,
            collision_diagnostics_.contacts);
        DrawText(diagnostics.c_str(), 10, 106, 20, RAYWHITE);

        // bottom left
        diagnostics = std::format("seed: {}", config_.seed);
        DrawText(diagnostics.c_str(), 10, window_.height() - 78, 20, RAYWHITE);

        diagnostics = std::format(
            "world: {} x {} tiles | {} total", map_.width(), map_.height(), map_.tile_count());
        DrawText(diagnostics.c_str(), 10, window_.height() - 54, 20, RAYWHITE);

        DrawText("move: WASD/arrows | bomb: Space | quit: Q/Escape", 10, window_.height() - 30, 20, LIGHTGRAY);
    }

    void Application::render_hud() {
        const Font font = GetFontDefault();
        constexpr auto fontSize = 20;
        
        std::string text;
        
        text = std::format(
            "Enemies: {} / {}", enemy_handles_.size(), starting_enemies_);
        DrawText(text.c_str(), window_.width() - 200, window_.height() - 102, 20, LIGHTGRAY);    
        
        // game state debug
        text = std::format("Game State: {}", get_game_state_name(state_));
        
        
        
        Rectangle textContainerRect = {
            static_cast<float>(window_.width()) - 220,
            static_cast<float>(window_.height()) - 78,
            200,
            24
        };
        
        // calculate text positioning with right align
        Vector2 textSize = MeasureTextEx(font, text.c_str(), (float)fontSize, fontSize*.1f);
        Vector2 textPos = {
            textContainerRect.x + Lerp(0.0f, textContainerRect.width  - textSize.x, ((float)2)*0.5f),
            textContainerRect.y + Lerp(0.0f, textContainerRect.height - textSize.y, ((float)0)*0.5f)
        };
        
        DrawTextEx(font, text.c_str(), textPos, (float)fontSize, fontSize * .1f, LIGHTGRAY);
        
        
        
        auto player_entity = player();
        
        if (player_entity.stats_state.has_value()) {
            auto stats = player_entity.stats_state.value();
            text = std::format("Bomb reach: {}/{}", stats.bomb_reach, stats.max_bomb_reach);
            DrawText(text.c_str(), window_.width() - 200, window_.height() - 54, 20, LIGHTGRAY);    
        }
        
        if (player_entity.health_state.has_value()) {
            auto health_state = player_entity.health_state.value();
            text = std::format(
                "Health: {}/{}", health_state.health, health_state.max_health);
        
            // bottom right
            DrawText(text.c_str(), window_.width() - 150, window_.height() - 30, 20, LIGHTGRAY);    
        }
        
        int killed = static_cast<int>(starting_enemies_ - enemy_handles_.size());
        int to_kill_total = std::clamp(10, 0, starting_enemies_);
        int to_kill = to_kill_total - killed;
        text = std::format("kill {} more enemies", to_kill);
        textSize = MeasureTextEx(font, text.c_str(), (float)fontSize, fontSize*.1f);
        // bottom right
        DrawText(text.c_str(), static_cast<int>(window_.width() / 2.f) - static_cast<int>(textSize.x / 2.f), 5, fontSize, LIGHTGRAY);  
    }

    void Application::render_start_hud() const {
        
        const Font font = GetFontDefault();
        constexpr auto fontSize = 40;
        
        Rectangle screenRect = window_.rect();
        
        // draw dark background
        DrawRectangleRec(screenRect, ColorFromNormalized({0, 0, 0, 100}));
        
        // draw text
        std::string text;
        
        auto name = name_from_key(input_.get_action_key(Action::restart));
        text = std::format("Kill all Enemies! Press {} to start!", name);
        
        Vector2 textSize = MeasureTextEx(font, text.c_str(), (float)fontSize, fontSize*.1f);
        
        Vector2 textPos = {
            screenRect.x + Lerp(0.0f, screenRect.width  - textSize.x, ((float)1)*0.5f),
            screenRect.y + Lerp(0.0f, screenRect.height - textSize.y, ((float)1)*0.5f)
        };
        
        DrawTextEx(font, text.c_str(), textPos, (float)fontSize, fontSize * .1f, LIGHTGRAY);
    }

    void Application::render_game_over() const {
        const Font font = GetFontDefault();
        constexpr auto fontSize = 40;
        
        Rectangle screenRect = window_.rect();
        
        // draw dark background
        DrawRectangleRec(screenRect, ColorFromNormalized({0, 0, 0, 100}));
        
        // draw text
        std::string text;
        
        auto name = name_from_key(input_.get_action_key(Action::restart));
        if (state_ == Game_Sate::Won) {
            text = std::format("Game Won! Press {} to restart!", name);
        } else {
            text = std::format("Game Lost! Press {} to restart!", name);
        }
        
        Vector2 textSize = MeasureTextEx(font, text.c_str(), (float)fontSize, fontSize*.1f);
        
        Vector2 textPos = {
            screenRect.x + Lerp(0.0f, screenRect.width  - textSize.x, ((float)1)*0.5f),
            screenRect.y + Lerp(0.0f, screenRect.height - textSize.y, ((float)1)*0.5f)
        };
        
        DrawTextEx(font, text.c_str(), textPos, (float)fontSize, fontSize * .1f, LIGHTGRAY);
    }
    
    void Application::render(){
        Frame frame{background_color_};

        if (state_ == Game_Sate::Playing || state_ == Game_Sate::Won || state_ == Game_Sate::Lost) {
            const Rectangle world_view = camera_.world_view();
            const TileRange visible_tiles = map_.tiles_overlapping(world_view, tile_size_);
            std::size_t tiles_rendered = 0;

            for(int y = visible_tiles.first_row; y < visible_tiles.past_last_row; ++y){
                for(int x = visible_tiles.first_column; x < visible_tiles.past_last_column; ++x){
                    const Tile& tile = map_.at(x, y);
                    
                    const Color color = tile.type == TileType::wall
                        ? wall_color_
                        : floor_colors_[tile.variation % 3];

                    const Texture2D& texture = tile.type == TileType::wall
                        ? wall_texture_
                        : floor_texture_;
                    
                    const Vector2 tile_world_position{
                        static_cast<float>(x * tile_size_),
                        static_cast<float>(y * tile_size_)
                    };
                    const Vector2 tile_screen_position = camera_.world_to_screen(tile_world_position);

                    const Rectangle destination = tile_texture_destination(
                        texture, tile_screen_position, tile_width_, tile_height_);
                    
                    const auto layer = tile.type == TileType::floor
                        ? RenderLayer::ground
                        : RenderLayer::world;
                    
                    const float depth = static_cast<float>((y + 1) * tile_height_);
                    renderer_.submit({destination, color, layer, depth, 0.0f, texture});
                    ++tiles_rendered;
                }
            }

            const SpatialQuery spatial_query = spatial_grid_.query(world_view);
            std::size_t exact_visibility_tests = 0;
            std::size_t visible_entities = 0;
            renderer_.clear();

            // Blast effects are short-lived presentation values, not authoritative
            // entities. Rebuilding commands here keeps their lifetime out of gameplay.
            constexpr float blast_inset = 3.0f;
            for(const BlastEffect& effect : blast_effects_){
                for(const Vector2 tile_world_centre : effect.tile_centres){
                    Rectangle bounds{
                        tile_world_centre.x - static_cast<float>(tile_size_) / 2.0f + blast_inset,
                        tile_world_centre.y - static_cast<float>(tile_size_) / 2.0f + blast_inset,
                        static_cast<float>(tile_size_) - blast_inset * 2.0f,
                        static_cast<float>(tile_size_) - blast_inset * 2.0f
                    };
                    if(!CheckCollisionRecs(bounds, world_view)){
                        continue;
                    }

                    const Vector2 screen_position = camera_.world_to_screen({bounds.x, bounds.y});
                    bounds.x = screen_position.x;
                    bounds.y = screen_position.y;
                    renderer_.submit({
                        bounds,
                        blast_color_,
                        RenderLayer::effect,
                        tile_world_centre.y,
                        0.3f
                    });
                }
            }

            // The spatial query replaces Week 3's complete entity scan. Its result is
            // only a candidate list, so every candidate still needs an exact test.
            for(const EntityHandle entity_handle : spatial_query.entity_handles){
                const Entity* visible_candidate = entities_.try_get(entity_handle);
                if(visible_candidate == nullptr){
                    continue;
                }

                Rectangle bounds = entity_world_bounds(*visible_candidate);
                ++exact_visibility_tests;
                if(!CheckCollisionRecs(bounds, world_view)){
                    continue;
                }

                ++visible_entities;
                const Vector2 screen_position = camera_.world_to_screen({bounds.x, bounds.y});
                bounds.x = screen_position.x;
                bounds.y = screen_position.y;
                const RenderLayer layer = visible_candidate->kind == EntityKind::bomb
                    ? RenderLayer::ground
                    : RenderLayer::world;
                Texture2D texture{};
                Rectangle source{};
                switch(visible_candidate->kind){
                    case EntityKind::crate:
                        texture = crate_texture_;
                        break;
                    case EntityKind::player:
                        texture = player_sprite_.texture();
                        source = player_sprite_.frame(
                            visible_candidate->movement_heading, visible_candidate->animation_time);
                        break;
                    case EntityKind::enemy:
                        texture = enemy_sprite_.texture();
                        source = enemy_sprite_.frame(
                            visible_candidate->movement_heading, visible_candidate->animation_time);
                        break;
                    case EntityKind::bomb:
                        break;
                }
                
                if (visible_candidate->kind == EntityKind::player) {
                    if (visible_candidate->health_state
                        && visible_candidate->health_state.value().is_dead
                    ) {
                        renderer_.submit({
                            bounds,
                            ColorBrightness(entity_color(visible_candidate->kind), -0.5),
                            layer,
                            visible_candidate->world_position.y,
                            entity_roundness(visible_candidate->kind),
                            texture,
                            source
                        });    
                    }
                    else if (
                        visible_candidate->invulnerability_state
                        && visible_candidate->invulnerability_state->active
                    ) {
                        renderer_.submit({
                            bounds,
                            shield_color_,
                            layer,
                            visible_candidate->world_position.y,
                            entity_roundness(visible_candidate->kind),
                            texture,
                            source
                        });
                    }
                    else {
                        renderer_.submit({
                            bounds,
                            entity_color(visible_candidate->kind),
                            layer,
                            visible_candidate->world_position.y,
                            entity_roundness(visible_candidate->kind),
                            texture,
                            source
                        });    
                    }
                } else {
                    renderer_.submit({
                        bounds,
                        entity_color(visible_candidate->kind),
                        layer,
                        visible_candidate->world_position.y,
                        entity_roundness(visible_candidate->kind),
                        texture,
                        source
                    });    
                }
            }
            renderer_.sort();
            renderer_.execute();

            if (show_debug_) {
                render_debug_hud(visible_entities, tiles_rendered, exact_visibility_tests);    
            }
            
            render_hud();
            ui_render();
        }
        
        if (state_ == Game_Sate::Start) {
            render_start_hud();
            ui_render_main_menu();
        }
        
        if (state_ == Game_Sate::Won || state_ == Game_Sate::Lost) {
            render_game_over();
        }
    }

    std::string Application::get_game_state_name(Game_Sate state) noexcept {
        switch (state) {
            case Game_Sate::Playing:
                return "Playing";
            case Game_Sate::Won:
                return "Won";
            case Game_Sate::Lost:
                return "Lost";
            case Game_Sate::Start:
                return "Start";
        }
        
        return "";
    } 
    
    void Application::populate_entities(const Level& level){
        // Reserve for everything the level spawns so initial creation does not
        // repeatedly relocate slot storage. Handles remain valid regardless.
        entities_.reserve(1 + level.enemy_spawns.size() + level.crates.size());

        // LDtk has no walls, so whatever it places on a wall tile (the level
        // designer may well frame the level with crates) is dropped: walls
        // win. Only a player there is an error, since nothing could be played.
        const auto on_wall = [this](TilePosition position){
            return map_.at(position.column, position.row).type == TileType::wall;
        };
        if(on_wall(level.player_spawn)){
            throw std::runtime_error{"The player starts on the level's outer wall"};
        }

        const Entity player_entity{
            .kind = EntityKind::player,
            .world_position = tile_centre(level.player_spawn.column, level.player_spawn.row),
            .movement_heading = CardinalDirection::down};
        player_handle_ = entities_.create(player_entity);
        spatial_grid_.insert(player_handle_, entity_world_bounds(player_entity));

        for(const TilePosition crate : level.crates){
            if(on_wall(crate)){
                continue;
            }
            const Entity new_entity{
                .kind = EntityKind::crate,
                .world_position = tile_floor_anchor(crate.column, crate.row, tile_width_, tile_height_)};
            const EntityHandle handle = entities_.create(new_entity);
            spatial_grid_.insert(handle, entity_world_bounds(new_entity));
        }

        enemy_handles_.reserve(level.enemy_spawns.size());
        for(const TilePosition enemy_spawn : level.enemy_spawns){
            if(on_wall(enemy_spawn)){
                continue;
            }
            const Entity new_entity{
                .kind = EntityKind::enemy,
                .world_position = tile_floor_anchor(enemy_spawn.column, enemy_spawn.row, tile_width_, tile_height_)};
            const EntityHandle handle = entities_.create(new_entity);
            spatial_grid_.insert(handle, entity_world_bounds(new_entity));
            enemy_handles_.push_back(handle);
        }
        
        starting_enemies_ = static_cast<int>(enemy_handles_.size());
    }

    void Application::initialize_enemies(){
        // Finish every world-generation roll before drawing runtime headings.
        // This preserves the complete Week 4 layout for the reference seed.
        for(const EntityHandle enemy_handle : enemy_handles_){
            Entity& enemy = entity(enemy_handle);
            enemy.movement_heading = static_cast<CardinalDirection>(
                random_.next<4, std::uint8_t>());
        }
    }

    Entity& Application::entity(EntityHandle handle) noexcept{
        Entity* resolved = entities_.try_get(handle);
        assert(resolved != nullptr);
        return *resolved;
    }

    const Entity& Application::entity(EntityHandle handle) const noexcept{
        const Entity* resolved = entities_.try_get(handle);
        assert(resolved != nullptr);
        return *resolved;
    }

    Entity& Application::player() noexcept{
        return entity(player_handle_);
    }

    const Entity& Application::player() const noexcept{
        return entity(player_handle_);
    }

    Rectangle Application::entity_world_bounds(const Entity& entity) const noexcept{
        Vector2 size{};
        switch(entity.kind){
        case EntityKind::player: size = {24.0f, 32.0f}; break;
        case EntityKind::bomb: size = {22.0f, 22.0f}; break;
        case EntityKind::crate: size = {36.0f, 48.0f}; break;
        case EntityKind::enemy: size = {28.0f, 30.0f}; break;
        case EntityKind::pickup: size = {20.0f, 20.0f}; break;
        }

        const Vector2 top_left = entity.world_position
            - entity_offset(entity.kind)
            - Vector2{size.x / 2.0f, size.y};
        return {top_left.x, top_left.y, size.x, size.y};
    }

    Rectangle Application::entity_collision_bounds(const Entity& entity) const noexcept{
        // Collision uses a smaller footprint around the part touching the
        // floor. The complete visual rectangle remains in the spatial grid so
        // broad-phase queries conservatively find every possible contact.
        Vector2 size{};
        switch(entity.kind){
        case EntityKind::player: size = {20.0f, 16.0f}; break;
        case EntityKind::bomb: size = {18.0f, 12.0f}; break;
        case EntityKind::crate: size = {32.0f, 32.0f}; break;
        case EntityKind::enemy: size = {24.0f, 14.0f}; break;
        case EntityKind::pickup: size = {20.0f, 20.0f}; break;
        }

        const Vector2 top_left = entity.world_position
            - entity_offset(entity.kind)
            - Vector2{size.x / 2.0f, size.y};
        return {top_left.x, top_left.y, size.x, size.y};
    }
    
    Entity Application::spawn_entity(int x, int y, EntityKind kind) const noexcept {
        const Vector2 world_position = tile_centre(x, y);
        return Entity{kind, world_position};
    }
    
    Vector2 Application::entity_offset(const EntityKind kind) const noexcept {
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

    bool Application::entity_movement_is_blocked(
        EntityHandle moving_entity_handle,
        Vector2 proposed_position){
        Entity proposed_entity = entity(moving_entity_handle);
        proposed_entity.world_position = proposed_position;

        // Room walls are a simple boundary rule in the current map. Test the
        // complete visual bounds directly before asking the grid about entities.
        const Rectangle proposed_world_bounds = entity_world_bounds(proposed_entity);
        const float floor_left = static_cast<float>(tile_size_);
        const float floor_top = static_cast<float>(tile_size_);
        const float floor_right = static_cast<float>((map_.width() - 1) * tile_size_);
        const float floor_bottom = static_cast<float>((map_.height() - 1) * tile_size_);
        const bool leaves_room = proposed_world_bounds.x < floor_left
            || proposed_world_bounds.y < floor_top
            || proposed_world_bounds.x + proposed_world_bounds.width > floor_right
            || proposed_world_bounds.y + proposed_world_bounds.height > floor_bottom;
        if(leaves_room){
            ++collision_diagnostics_.boundary_blocks;
            return true;
        }

        const Rectangle proposed_collision_bounds = entity_collision_bounds(proposed_entity);

        // Broad phase: query nearby candidates using the proposed bounds.
        const SpatialQuery spatial_query = spatial_grid_.query(proposed_collision_bounds);
        ++collision_diagnostics_.spatial_queries;
        collision_diagnostics_.cells_visited += spatial_query.cells_visited;
        collision_diagnostics_.candidate_references += spatial_query.candidate_references;
        // These counters aggregate work across movers, not globally unique entities.
        collision_diagnostics_.unique_candidates += spatial_query.entity_handles.size();

        bool blocked = false;

        // Filter: remove the mover and non-solid kinds before exact testing.
        for(const EntityHandle candidate_handle : spatial_query.entity_handles){
            if(candidate_handle == moving_entity_handle){
                continue;
            }

            const Entity* candidate = entities_.try_get(candidate_handle);
            if(candidate == nullptr || !is_solid(candidate->kind)){
                continue;
            }
            
            // skip collision check if bomb is owned by moving entity and did not clear jet 
            if (
                candidate->bomb_state
                && candidate->bomb_state.value().owner == moving_entity_handle
                && !candidate->bomb_state.value().owner_cleared
            ) {
                continue;
            }

            // Narrow phase: exact-test the remaining solid candidate.
            ++collision_diagnostics_.exact_tests;
            if(CheckCollisionRecs(proposed_collision_bounds, entity_collision_bounds(*candidate))){
                ++collision_diagnostics_.contacts;
                blocked = true;
                
                // we test collision between entities already
                // and if there is a collision between player and enemy we want a reaction
                // todo add a more detailed collision data struct so we can move the response outside this function
                if (proposed_entity.kind != candidate->kind) {
                    // todo store damage in enemy entity? 
                    constexpr int enemy_damage = 1;
                    
                    // damage player
                    if (proposed_entity.kind == EntityKind::player && candidate->kind == EntityKind::enemy) {
                        damage_entity_requests_.push_back({moving_entity_handle, enemy_damage});
                    }
                    else if (candidate->kind == EntityKind::player) {
                        damage_entity_requests_.push_back({candidate_handle, enemy_damage});
                    }    
                }
            }
        }

        return blocked;
    }

    bool Application::is_solid(EntityKind kind) noexcept{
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

    Vector2 Application::cardinal_vector(CardinalDirection direction) noexcept{
        switch(direction){
        case CardinalDirection::up: return {0.0f, -1.0f};
        case CardinalDirection::right: return {1.0f, 0.0f};
        case CardinalDirection::down: return {0.0f, 1.0f};
        case CardinalDirection::left: return {-1.0f, 0.0f};
        }

        return {};
    }

    CardinalDirection Application::different_enemy_direction(CardinalDirection current_direction){
        constexpr std::uint8_t direction_count = 4;
        const std::uint8_t current_value = static_cast<std::uint8_t>(current_direction);

        // Adding 1, 2, or 3 modulo four reaches every heading except the one
        // that was just blocked.
        const std::uint8_t offset = static_cast<std::uint8_t>(
            random_.next<3, std::uint8_t>() + 1);
        const std::uint8_t new_value = static_cast<std::uint8_t>(
            (current_value + offset) % direction_count);
        return static_cast<CardinalDirection>(new_value);
    }

    bool Application::owner_has_bomb_slots_open(EntityHandle owner) const noexcept{
        auto owner_entity = entity(owner);
        if (owner_entity.stats_state) {
            const int bombCount = owner_entity.stats_state.value().bomb_count;
            auto current_bomb_count = std::ranges::count_if(
                active_bomb_handles_,
                [this, owner](EntityHandle bomb_handle){
                    const Entity* bomb = entities_.try_get(bomb_handle);
                    return bomb != nullptr
                        && bomb->bomb_state.has_value()
                        && bomb->bomb_state->owner == owner;
                });
            
            return current_bomb_count < bombCount;
        }
        
        return false;
        
        // return std::ranges::any_of(active_bomb_handles_, [this, owner](EntityHandle bomb_handle){
        //     const Entity* bomb = entities_.try_get(bomb_handle);
        //     return bomb != nullptr
        //         && bomb->bomb_state.has_value()
        //         && bomb->bomb_state->owner == owner;
        // });
    }

    Vector2 Application::tile_centre(Vector2 world_position) noexcept{
        const float tile_extent = static_cast<float>(tile_size_);
        const int column = static_cast<int>(std::floor(world_position.x / tile_extent));
        const int row = static_cast<int>(std::floor(world_position.y / tile_extent));
        return tile_centre(column, row);
    }

    Vector2 Application::tile_centre(int column, int row) noexcept{
        const float tile_extent = static_cast<float>(tile_size_);
        return {
            static_cast<float>(column) * tile_extent + tile_extent / 2.0f,
            static_cast<float>(row) * tile_extent + tile_extent / 2.0f
        };
    }

    Color Application::entity_color(EntityKind kind) noexcept{
        switch(kind){
        case EntityKind::player: return player_color_;
        case EntityKind::bomb: return bomb_color_;
        case EntityKind::crate: return crate_color_;
        case EntityKind::enemy: return enemy_color_;
        case EntityKind::pickup: return pickup_color_;
        }
        return MAGENTA;
    }

    float Application::entity_roundness(EntityKind kind) noexcept{
        switch(kind) {
            case EntityKind::player:
            case EntityKind::bomb:
            case EntityKind::enemy:
                return 0.8f;
            case EntityKind::crate:
                return 0.15f;
            case EntityKind::pickup:
                return 0.10f;
        }
        return 0.f;
    }

    void Application::request_exit() noexcept{
        exit_requested_ = true;
    }

    // A placed entity's world_position is its bottom-centre anchor (see
    // entity_world_bounds/entity_collision_bounds), not the tile's geometric
    // centre. Spawning crates/enemies at tile_centre left their collision
    // box covering only the top half of their own tile, leaving the bottom
    // half walkable and making their render depth read as half a tile too
    // far north relative to wall tiles (whose depth is their own bottom
    // edge) - both the walk-through and the wrong occlusion against walls.
    Vector2 Application::tile_floor_anchor(int column, int row, float tile_width, float tile_height) noexcept{
        return {
            static_cast<float>(column) * tile_width + tile_width / 2.0f,
            static_cast<float>(row + 1) * tile_height
        };
    }
    
    
} //kotte
