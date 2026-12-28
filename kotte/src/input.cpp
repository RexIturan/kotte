#include "kotte/input.hpp"

#include <raymath.h>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

namespace kotte
{
    int key_from_name(const std::string& name){
        const auto it = KEYS.find(name);
        if(it == KEYS.end()){
            throw std::runtime_error{"Unknown key binding: \"" + name + "\""};
        }
        return it->second;
    }

    std::string name_from_key(int key) {
        const auto it = KEYS_NAME_MAP.find(key);
        if(it == KEYS_NAME_MAP.end()){
            throw std::runtime_error{std::format("Unknown name binding: %u", key)};
        }
        return it->second;
    }

    Input::Input(const Config& config){
        
        bind(Action::place_bomb, {key_from_name(config.input.place_bomb)});
        bind(Action::quit, { KEY_ESCAPE, key_from_name(config.input.quit) });
        bind(Action::restart, { key_from_name(config.input.restart) });
        bind(Action::debug, { key_from_name(config.input.debug) });
        bind(Action::reload_textures, { key_from_name(config.input.reload_textures) });
        bind(
            Direction::move,
            { key_from_name(config.input.move_up) },
            { key_from_name(config.input.move_down) },
            { key_from_name(config.input.move_left) },
            { key_from_name(config.input.move_right) }
        );
    }

    void Input::bind(Action action, std::vector<int> keys){
        actions_[action] = std::move(keys);
    }

    void Input::bind(
        Direction direction,
        std::vector<int> up,
        std::vector<int> down,
        std::vector<int> left,
        std::vector<int> right){
        directions_[direction] = {
            std::move(up),
            std::move(down),
            std::move(left),
            std::move(right)
        };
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
        Vector2 value{
            float(any_down(binding.right)) - float(any_down(binding.left)),
            float(any_down(binding.down)) - float(any_down(binding.up))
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
