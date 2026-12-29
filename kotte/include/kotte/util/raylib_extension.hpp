#pragma once
#include <raylib.h>

namespace kotte {
    inline Rectangle rect(Vector2 position, Vector2 size) {
        return {
            position.x, position.y,
            size.x, size.y
        };
    }    
}



