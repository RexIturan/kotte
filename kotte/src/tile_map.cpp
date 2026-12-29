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
    
    TileMap::TileMap(): TileMap(1, 1) {}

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

    TileRange TileMap::tiles_overlapping(
        Rectangle world_view, int tile_width, int tile_height) const noexcept{
        if(tile_width <= 0 || tile_height <= 0){
            return {};
        }

        const float tile_extent_x = static_cast<float>(tile_width);
        const float tile_extent_y = static_cast<float>(tile_height);
        const int first_column = static_cast<int>(std::floor(world_view.x / tile_extent_x));
        const int first_row = static_cast<int>(std::floor(world_view.y / tile_extent_y));
        const int past_last_column = static_cast<int>(std::ceil((world_view.x + world_view.width) / tile_extent_x));
        const int past_last_row = static_cast<int>(std::ceil((world_view.y + world_view.height) / tile_extent_y));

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
        if(level.width < MIN_WIDTH || level.height < MIN_HEIGHT){
            throw std::invalid_argument{
                std::format("Tile map dimensions must be at least {}x{}.", MIN_WIDTH, MIN_HEIGHT)
            };
        }
        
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
