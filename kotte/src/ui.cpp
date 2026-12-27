#include "kotte/ui.hpp"

#include <ostream>
#include <print>

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"
#include "external/styles/cherry/style_cherry.h"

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
        GuiLoadStyleCherry();
        
        // const char* filePath = "kotte/include/external/styles/sunny/style_sunny.rgs"; 
        // load_style(filePath);
        // GuiLoadStyle(filePath);
    }

    void ui_render_main_menu() {
        GuiSetStyle(DEFAULT, TEXT_SIZE, 38);
        
        if (GuiButton({ 24, 24, 200, 80 }, "Play")) {
            ///
            std::println("play?");
            // write input into ui action buffer?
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
