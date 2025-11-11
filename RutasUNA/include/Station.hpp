#pragma once

#include <string>

struct Station {
    int id{};
    std::string name;
    std::string route;
    double posX{-1.0};
    double posY{-1.0};

    bool operator==(const Station& other) const {
        return id == other.id && name == other.name && route == other.route && posX == other.posX && posY == other.posY;
    }

    bool hasPosition() const {
        return posX >= 0.0 && posY >= 0.0;
    }
};
