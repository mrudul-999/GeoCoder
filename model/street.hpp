#pragma once
#include <string>
#include <cstdint>
#include <vector>
#include <utility>

struct Street {
    int64_t id;
    std::string name;
    std::string highway_type;
    std::vector<std::pair<double,double>> geometry; // (lat, lon) points
    std::vector<int64_t> node_ids; // Temporary storage for connecting segments
};
