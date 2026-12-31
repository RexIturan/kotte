#include "kotte/input.hpp"

#include <raymath.h>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

#include "kotte/util/vector_extension.hpp"

namespace kotte
{
    int get_name_from_key(const std::string& name){
        const auto it = KEYS.find(name);
        if(it == KEYS.end()){
            throw std::runtime_error{"Unknown key binding: \"" + name + "\""};
        }
        return it->second;
    }

    std::string get_key_name(int key) {
        const auto it = KEYS_NAME_MAP.find(key);
        if(it == KEYS_NAME_MAP.end()){
            throw std::runtime_error{std::format("Unknown name binding: %u", key)};
        }
        return it->second;
    }

    std::string get_action_name(Action action) {
        const auto it = actionNames.find(action);
        if(it == actionNames.end()){
            throw std::runtime_error{std::format("Unknown action binding: %u", static_cast<int>(action))};
        }
        return it->second;
    }
    
    Input::Input(const Config& config){
        
        bind(Action::place_bomb, {get_name_from_key(config.input.place_bomb)});
        bind(Action::quit, { get_name_from_key(config.input.quit) });
        bind(Action::restart, { get_name_from_key(config.input.restart) });
        bind(Action::debug, { get_name_from_key(config.input.debug) });
        bind(Action::reload_textures, { get_name_from_key(config.input.reload_textures) });
        bind(Action::move_up, { get_name_from_key(config.input.move_up) });
        bind(Action::move_down, { get_name_from_key(config.input.move_down) });
        bind(Action::move_left, { get_name_from_key(config.input.move_left) });
        bind(Action::move_right, { get_name_from_key(config.input.move_right) });
        bind(
            Direction::move,
            Action::move_up,
            Action::move_down,
            Action::move_left,
            Action::move_right
        );
    }

    void Input::update_config_input_bindings(Config& config) const {
        config.input = KeyBindings{
            .move_up = get_key_name(get_action_key(Action::move_up)),
            .move_left = get_key_name(get_action_key(Action::move_left)),
            .move_down = get_key_name(get_action_key(Action::move_down)),
            .move_right = get_key_name(get_action_key(Action::move_right)),
            .place_bomb = get_key_name(get_action_key(Action::place_bomb)),
            .quit = get_key_name(get_action_key(Action::quit)),
            .restart = get_key_name(get_action_key(Action::restart)),
            .debug = get_key_name(get_action_key(Action::debug)),
            .reload_textures = get_key_name(get_action_key(Action::reload_textures))
        };
    }
    
    void Input::bind(Action action, std::vector<int> keys){
        actions_[action] = std::move(keys);
    }

    void Input::bind(
        Direction direction,
        Action up,
        Action down,
        Action left,
        Action right){
        directions_[direction] = {
            up,
            down,
            left,
            right
        };
    }

    void Input::rebind(Action action, const std::vector<int>& keys) {
        actions_.erase(action);
        bind(action, keys);
    }

    bool Input::down(Action action) const noexcept{
        const auto it = actions_.find(action);
        return it != actions_.end() && any_down(it->second);
    }

    bool Input::pressed(Action action) const noexcept{
        const auto it = actions_.find(action);
        return it != actions_.end() && any_pressed(it->second);
    }

    Vector2 Input::get(Direction direction) const noexcept{
        const auto it = directions_.find(direction);
        if(it == directions_.end()){
            return {};
        }

        const DirectionBinding& binding = it->second;
        Vector2Int value{
            down(binding.right) - down(binding.left),
            down(binding.down) - down(binding.up)
        };
        if(Vector2LengthSqr(value) > 0.0f){
            value = Vector2Normalize(value);
        }
        return value;
    }

    int Input::get_action_key(Action action) const {
        const auto it = actions_.find(action);
        return it != actions_.end() ? it->second.front() : -1;
    }

    bool Input::any_down(const std::vector<int>& keys) noexcept{
        for(const int key : keys){
            if(IsKeyDown(key)){
                return true;
            }
        }
        return false;
    }

    bool Input::any_pressed(const std::vector<int>& keys) noexcept{
        for(const int key : keys){
            if(IsKeyPressed(key)){
                return true;
            }
        }
        return false;
    }
}
