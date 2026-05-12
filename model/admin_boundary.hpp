#pragma once
#include <string>
#include <cstdint>
#include <vector>
#include <utility>

struct AdminBoundary {
    int64_t id;
    std::string name;
    int admin_level;
    std::vector<std::pair<double,double>> geometry;
};
