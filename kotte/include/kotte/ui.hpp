#pragma once
#include <raylib.h>

#include "input.hpp"

// #define RAYGUI_IMPLEMENTATION
// #include "raygui.h"

namespace kotte {
    enum class MenuScene {
        MainMenu,
        ControlSettings
    };
    
    struct UiState {
        MenuScene mode = MenuScene::MainMenu;
        Action selected_action = Action::none;
    };
    
    struct UiActions final {
        bool start_game = false;
        bool quit_game = false;
        bool ui_go_to_control_screen = false;
        bool ui_go_to_main_menu = false;
        bool reset_ui_controls = false;
    };
    
    void ui_init();
    
    // render specific screen
    void ui_controls_screen(UiActions& ui_actions, UiState& ui_state, Rectangle screenRect, Input& input);
    
    void ui_render_main_menu(UiActions& ui_actions, UiState& ui_state, Rectangle screenRect, Input& input);
    
    void ui_render();
}
