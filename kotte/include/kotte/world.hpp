#pragma once
#include <vector>

#include "level.hpp"

namespace kotte {
    class World {
    public:
        int current_level = 0;
        std::vector<std::filesystem::path> level_paths;
        std::vector<Level> levels;
        void load_all_level();
        Level get_current_level();
        Level get_next_level();
        void reset();
        int last_level_idx() const;
    };
}
