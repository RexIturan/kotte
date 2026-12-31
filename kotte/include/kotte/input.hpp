#pragma once

#include "kotte/config.hpp"

#include <raylib.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace kotte
{
    enum class Action;
    static const std::unordered_map<std::string, int> KEYS{
        {"A", KEY_A}, {"B", KEY_B}, {"C", KEY_C}, {"D", KEY_D}, {"E", KEY_E},
        {"F", KEY_F}, {"G", KEY_G}, {"H", KEY_H}, {"I", KEY_I}, {"J", KEY_J},
        {"K", KEY_K}, {"L", KEY_L}, {"M", KEY_M}, {"N", KEY_N}, {"O", KEY_O},
        {"P", KEY_P}, {"Q", KEY_Q}, {"R", KEY_R}, {"S", KEY_S}, {"T", KEY_T},
        {"U", KEY_U}, {"V", KEY_V}, {"W", KEY_W}, {"X", KEY_X}, {"Y", KEY_Y},
        {"Z", KEY_Z},
        {"ZERO", KEY_ZERO}, {"ONE", KEY_ONE}, {"TWO", KEY_TWO}, {"THREE", KEY_THREE},
        {"FOUR", KEY_FOUR}, {"FIVE", KEY_FIVE}, {"SIX", KEY_SIX}, {"SEVEN", KEY_SEVEN},
        {"EIGHT", KEY_EIGHT}, {"NINE", KEY_NINE},
        {"UP", KEY_UP}, {"DOWN", KEY_DOWN}, {"LEFT", KEY_LEFT}, {"RIGHT", KEY_RIGHT},
        {"SPACE", KEY_SPACE}, {"ESCAPE", KEY_ESCAPE}, {"ENTER", KEY_ENTER}, {"TAB", KEY_TAB},
        {"BACKSPACE", KEY_BACKSPACE},
        {"LEFT_SHIFT", KEY_LEFT_SHIFT}, {"RIGHT_SHIFT", KEY_RIGHT_SHIFT},
        {"LEFT_CONTROL", KEY_LEFT_CONTROL}, {"RIGHT_CONTROL", KEY_RIGHT_CONTROL},
        {"LEFT_ALT", KEY_LEFT_ALT}, {"RIGHT_ALT", KEY_RIGHT_ALT},
        {"F1", KEY_F1}, {"F2", KEY_F2}, {"F3", KEY_F3}, {"F4", KEY_F4},
        {"F5", KEY_F5}, {"F6", KEY_F6}, {"F7", KEY_F7}, {"F8", KEY_F8},
        {"F9", KEY_F9}, {"F10", KEY_F10}, {"F11", KEY_F11}, {"F12", KEY_F12},
    };
    
    static std::unordered_map<int, std::string> create_reverse_keys(
        const std::unordered_map<std::string, int>& map
    ) {
        std::unordered_map<int, std::string> reverse;
        for (const auto& [name, code] : map) {
            reverse[code] = name;
        }
        return reverse;
    }
    
    static std::vector<int> create_valid_key_vector(
        const std::unordered_map<std::string, int>& map
    ) {
        std::vector<int> valid;
        for (const auto& code : map | std::views::values) {
            valid.push_back(code);
        }
        return valid;
    }

    // Initialize the reverse map statically
    static const std::unordered_map<int, std::string> KEYS_NAME_MAP = 
        create_reverse_keys(KEYS);
    
    static const std::vector<int> valid_keys = create_valid_key_vector(KEYS);
    
    // Maps a key name such as "W" or "SPACE" (one of the values accepted by
    // config_schema.json's key_name definition) to the matching raylib
    // KEY_* constant. Throws std::runtime_error for an unrecognized name.
    [[nodiscard]] int get_name_from_key(const std::string& name);

    [[nodiscard]] std::string get_key_name(int key);
    [[nodiscard]] std::string get_action_name(Action action);
    
    enum class Action {
        none,
        quit,
        place_bomb,
        restart,
        debug,
        reload_textures,
        move_up,
        move_down,
        move_left,
        move_right,
    };

    enum class Direction {
        move
    };

    static const std::unordered_map<Action, std::string> actionNames = {
        {Action::quit, "quit"},
        {Action::place_bomb, "place bomb"},
        {Action::restart, "restart"},
        {Action::debug, "debug"},
        {Action::reload_textures, "reload textures"},
        {Action::move_up, "move up"},
        {Action::move_down, "move down"},
        {Action::move_left, "move left"},
        {Action::move_right, "move right"},
    };
    
    class Input final{
    public:
        explicit Input(const Config& config);

        void bind(Action action, std::vector<int> keys);
        void bind(
            Direction direction,
            Action up,
            Action down,
            Action left,
            Action right
        );
        void rebind(Action action, const std::vector<int>& keys);
        
        [[nodiscard]] bool down(Action action) const noexcept;
        [[nodiscard]] bool pressed(Action action) const noexcept;
        [[nodiscard]] Vector2 get(Direction direction) const noexcept;

        int get_action_key(Action action) const;
        void update_config_input_bindings(Config& config) const;

    private:
        struct DirectionBinding final {
            Action up;
            Action down;
            Action left;
            Action right;
        };

        [[nodiscard]] static bool any_down(const std::vector<int>& keys) noexcept;
        [[nodiscard]] static bool any_pressed(const std::vector<int>& keys) noexcept;

        std::unordered_map<Action, std::vector<int>> actions_;
        std::unordered_map<Direction, DirectionBinding> directions_;
    };
}
