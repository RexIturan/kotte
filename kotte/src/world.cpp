#include "kotte/world.hpp"

#include "kotte/ldtk.hpp"

namespace kotte {
    void World::load_all_level() {
        levels.clear();
        for (const auto& level_path : level_paths) {
            levels.push_back(Level::from_ldtk(ldtk::load_project(level_path)));
        } 
    }

    Level World::get_current_level() {
        return levels[current_level];
    }

    Level World::get_next_level() {
        current_level++;
        if (current_level >= levels.size()) {
            current_level = last_level_idx();
        }
        
        return get_current_level();
    }

    void World::reset() {
        current_level = 0;
    }

    int World::last_level_idx() const {
        return static_cast<int>(levels.size()) - 1;
    }
}
