#include "kotte/ui.hpp"

#include <ostream>
#include <print>
#include <raymath.h>

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include "external/styles/dark/style_dark.h"
#include "kotte/input.hpp"
#include "kotte/util/raylib_extension.hpp"
#include "kotte/util/vector_extension.hpp"

namespace kotte {
    void load_style(const char* filePath) {
        // Check if file exists before loading
        const char* styleFile = filePath;
    
        if (FileExists(styleFile)) {
            TraceLog(LOG_INFO, "File exists: %s", styleFile);
        
            // Try to load it
            GuiLoadStyle(styleFile);
        
            // Check if it worked by examining a color
            Color bgColor = GetColor(GuiGetStyle(DEFAULT, LINE_COLOR));
            TraceLog(LOG_INFO, "line color: R=%d G=%d B=%d A=%d", 
                     bgColor.r, bgColor.g, bgColor.b, bgColor.a);
        } else {
            TraceLog(LOG_ERROR, "FILE NOT FOUND: %s", styleFile);
            TraceLog(LOG_ERROR, "Working directory: %s", GetWorkingDirectory());
        }
    }
    
    void ui_init() {
        GuiLoadStyleDefault();
        GuiLoadStyleDark();
        
        // const char* filePath = "kotte/include/external/styles/sunny/style_sunny.rgs"; 
        // load_style(filePath);
        // GuiLoadStyle(filePath);
    }

    void ui_controls_screen(UiActions& ui_actions, UiState& ui_state, Rectangle screenRect, Input& input) {
        auto size = Vector2{200, 80};
        
        float win_width = screenRect.width;
        float win_height = screenRect.height;
        
        const std::vector<Action> action_order = {
            Action::move_up,
            Action::move_left,
            Action::move_down,
            Action::move_right,
            Action::place_bomb,
            Action::restart,
            Action::reload_textures,
            Action::debug,
            Action::quit,
        }; 
        
        GuiSetStyle(DEFAULT, TEXT_SIZE, 32);
        float padding = 5;
        float y_pos = 24;
        size = Vector2{300, 40};
        for (auto action : action_order) {
            auto actionName = get_action_name(action);
            auto inputName = get_key_name(input.get_action_key(action));
            
            bool is_selected = action == ui_state.selected_action; 
            if (is_selected) {
                inputName = "Press any key";
            }
            
            GuiLabel(rect({ padding, y_pos}, size), actionName.c_str());
            if (GuiToggle(rect({ 24 + size.x, y_pos}, size), std::format("{}", inputName).c_str(), &is_selected)) {
                ui_state.selected_action = action;
            }
            
            y_pos += size.y + padding;
        }
                
        GuiSetStyle(DEFAULT, TEXT_SIZE, 42);
        size = Vector2{200, 80}; 
        if (GuiButton({ padding, win_height - size.y - padding, size.x, size.y }, "back")) {
            ui_actions.ui_go_to_main_menu = true;
        }
        
        GuiSetStyle(DEFAULT, TEXT_SIZE, 32);
        size = Vector2{300, 40};
        if (GuiButton({ win_width - size.x - padding, win_height - size.y - padding, size.x, size.y }, "reset defaults")) {
            ui_actions.reset_ui_controls = true;
        }
    }
    
    void ui_render_main_menu(
        UiActions& ui_actions,
        UiState& ui_state,
        Rectangle screenRect,
        Input& input
    ) {
        GuiSetStyle(DEFAULT, TEXT_SIZE, 42);
        
        auto size = Vector2{200, 80};
        
        float padding = 20;
        float y_pos = 24;

        float win_width = screenRect.width;
        // float win_height = screenRect.height;

        switch (ui_state.mode) {
            case MenuScene::MainMenu: {

                GuiSetStyle(DEFAULT, TEXT_ALIGNMENT_VERTICAL, TEXT_ALIGN_MIDDLE);
                // magic number
                Vector2 text_size = {285, 100};
                Vector2 textPos = {
                    screenRect.x + (win_width - text_size.x) / 2,
                    screenRect.y
                };
                // DrawRectangleRec(rect(textPos, text_size), WHITE);
                GuiLabel(rect(textPos, text_size), "Kotte Bomberman \nby Vincent Jung");
                
                GuiSetStyle(DEFAULT, TEXT_SIZE, 42);
                if (GuiButton({ 24, y_pos, size.x, size.y }, "Play")) {
                    ui_actions.start_game = true;
                }
                y_pos += size.y + padding;
                if (GuiButton({ 24, y_pos, size.x, size.y }, "Controls")) {
                    ui_actions.ui_go_to_control_screen = true;
                }
                y_pos += size.y + padding;
                if (GuiButton({ 24, y_pos, size.x, size.y }, "Quit")) {
                    ui_actions.quit_game = true;
                }
            }
                break;
            case MenuScene::ControlSettings:
                ui_controls_screen(ui_actions, ui_state, screenRect, input);        
                break;
        }
    }

    void ui_render() {
        // if (GuiButton(Rectangle{ 24, 24, 120, 30 }, "#Play")) {
        //     ///
        //
        //     std::println("play?");
        // }
    }
}
