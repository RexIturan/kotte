#include "kotte/model.hpp"
#include <kotte/constants.hpp>

namespace kotte {
    Color entity_color(EntityKind kind) noexcept{
        switch(kind){
            case EntityKind::player: return player_color_;
            case EntityKind::bomb: return bomb_color_;
            case EntityKind::crate: return crate_color_;
            case EntityKind::enemy: return enemy_color_;
            case EntityKind::pickup: return pickup_color_;
        }
        return MAGENTA;
    }

    float entity_roundness(EntityKind kind) noexcept{
        switch(kind) {
            case EntityKind::player:
            case EntityKind::bomb:
            case EntityKind::enemy:
                return 0.8f;
            case EntityKind::crate:
                return 0.15f;
            case EntityKind::pickup:
                return 0.10f;
        }
        return 0.f;
    }    
}
