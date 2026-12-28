#include "kotte/sprite.hpp"

#include "kotte/util/vector_extension.hpp"

Sprite::Sprite(const Texture2D& texture) noexcept {
    texture_ = texture;
}

const Texture2D& Sprite::texture() const noexcept {
    return texture_;
}

Vector2Int Sprite::frame_size() const noexcept {
    return Vector2Int{
        texture().width,
        texture().height,
    };
}
