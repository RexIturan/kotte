#pragma once
#include <raylib.h>

#include "util/vector_extension.hpp"

class Sprite {
public:
    explicit Sprite(const Texture2D& texture) noexcept;
    
    [[nodiscard]] virtual const Texture2D& texture() const noexcept;
    [[nodiscard]] virtual Vector2Int frame_size() const noexcept;

protected:
    Texture2D texture_;    
};
