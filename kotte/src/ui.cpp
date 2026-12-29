#include "kotte/ui.hpp"

#include <ostream>
#include <print>

#define RAYGUI_IMPLEMENTATION
#include <raymath.h>

#include "raygui.h"
#include "external/styles/dark/style_dark.h"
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

    void ui_render_main_menu(UiActions& ui_actions, UiState& ui_state, Rectangle screenRect) {
        GuiSetStyle(DEFAULT, TEXT_SIZE, 42);
        
        auto size = Vector2{200, 80};
        
        float padding = 20;
        float y_pos = 24;

        float win_width = screenRect.width;
        float win_height = screenRect.height;

        switch (ui_state.mode) {
            case MenuScene::MainMenu: {

                GuiSetStyle(DEFAULT, TEXT_ALIGNMENT_VERTICAL, TEXT_ALIGN_MIDDLE);
                // magic number
                Vector2 text_size = {285, 100};
                Vector2 textPos = {
                    screenRect.x + (win_width - text_size.x) / 2,
                    screenRect.y
                };
                DrawRectangleRec(rect(textPos, text_size), WHITE);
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
                
                if (GuiButton({ 24, y_pos, size.x, size.y }, "TODO")) {
                }
                
                if (GuiButton({ 24, win_height - size.y - padding, size.x, size.y }, "back")) {
                    ui_actions.ui_go_to_main_menu = true;
                }
                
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
