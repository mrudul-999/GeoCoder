#pragma once
#include <string>
#include <cstdint>

struct House {
    int64_t id;
    double lat, lon;       // centroid
    std::string street;
    std::string housenumber;
    std::string city;
    std::string postcode;
};
