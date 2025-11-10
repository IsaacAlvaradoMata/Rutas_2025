#pragma once

#include <string>

struct Station {
    int id{};
    std::string name;
    std::string route;

    bool operator==(const Station& other) const {
        return id == other.id && name == other.name && route == other.route;
    }
};
