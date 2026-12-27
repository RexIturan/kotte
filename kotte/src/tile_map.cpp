#include "kotte/tile_map.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "kotte/level.hpp"

namespace kotte
{
    TileMap::TileMap(int width, int height)
        : width_{width}
        , height_{height}
    {
        if(width <= 0 || height <= 0){
            throw std::invalid_argument{"Tile map dimensions must be positive."};
        }

        tiles_.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    }

    int TileMap::width() const noexcept{
        return width_;
    }

    int TileMap::height() const noexcept{
        return height_;
    }

    std::size_t TileMap::tile_count() const noexcept{
        return tiles_.size();
    }

    bool TileMap::contains(int x, int y) const noexcept{
        return x >= 0 && x < width_ && y >= 0 && y < height_;
    }

    Tile& TileMap::at(int x, int y){
        return tiles_.at(index(x, y));
    }

    const Tile& TileMap::at(int x, int y) const{
        return tiles_.at(index(x, y));
    }

    TileRange TileMap::tiles_overlapping(Rectangle world_view, int tile_size) const noexcept{
        if(tile_size <= 0){
            return {};
        }

        const float tile_extent = static_cast<float>(tile_size);
        const int first_column = static_cast<int>(std::floor(world_view.x / tile_extent));
        const int first_row = static_cast<int>(std::floor(world_view.y / tile_extent));
        const int past_last_column = static_cast<int>(std::ceil((world_view.x + world_view.width) / tile_extent));
        const int past_last_row = static_cast<int>(std::ceil((world_view.y + world_view.height) / tile_extent));

        return {
            std::clamp(first_column, 0, width_),
            std::clamp(first_row, 0, height_),
            std::clamp(past_last_column, 0, width_),
            std::clamp(past_last_row, 0, height_)
        };
    }

    std::size_t TileMap::index(int x, int y) const{
        if(!contains(x, y)){
            throw std::out_of_range{"Tile coordinates are outside the map."};
        }

        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width_)
            + static_cast<std::size_t>(x);
    }

    TileMap make_room(const Level& level){
        TileMap room{level.width, level.height};

        for (const TilePosition& wall : level.walls) {
            int x = wall.column;
            int y = wall.row;
            
            Tile& tile = room.at(x, y);
            tile.type = TileType::wall;
        }

        return room;
    }
}
