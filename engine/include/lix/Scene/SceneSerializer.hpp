#pragma once

#include "lix/Scene/World.hpp"

#include <string>

namespace lix {

class SceneSerializer {
public:
    static bool saveToFile(const World& world, const std::string& path);
    static bool loadFromFile(World& world, const std::string& path);
    static std::string toJson(const World& world);
    static bool fromJson(World& world, const std::string& json);
};

} // namespace lix
