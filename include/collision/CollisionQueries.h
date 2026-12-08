#pragma once

#include "collision/CollisionTypes.h"

namespace Collision {
    bool intersects(const WorldVolume& first, const WorldVolume& second);

    Contact contact(const WorldVolume& first, const WorldVolume& second);
}
