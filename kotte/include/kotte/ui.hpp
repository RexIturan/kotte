#pragma once
#include <raylib.h>

// #define RAYGUI_IMPLEMENTATION
// #include "raygui.h"

namespace kotte {
    enum class MenuScene {
        MainMenu,
        ControlSettings
    };
    
    struct UiState {
        MenuScene mode = MenuScene::MainMenu;
    };
    
    struct UiActions final {
        bool start_game = false;
        bool quit_game = false;
        bool ui_go_to_control_screen = false;
        bool ui_go_to_main_menu = false;
    };
    
    void ui_init();
    
    void ui_render_main_menu(UiActions& ui_actions, UiState& ui_state, Rectangle screenRect);
    
    void ui_render();
}
