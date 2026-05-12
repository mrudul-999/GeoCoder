#pragma once
#include <vector>
#include <string>
#include <osmium/handler.hpp>
#include <osmium/osm/way.hpp>
#include <osmium/osm/relation.hpp>
#include <osmium/osm/object.hpp>
#include "../model/house.hpp"
#include "../model/street.hpp"
#include "../model/admin_boundary.hpp"

class OSMHandler : public osmium::handler::Handler {
public:
    std::vector<House> houses;
    std::vector<Street> streets;
    std::vector<AdminBoundary> admin_boundaries;

    // Single language preference (e.g., "en" or "de")
    std::string preferred_language = "en";

    void way(const osmium::Way& way);
    void relation(const osmium::Relation& relation);
    void post_process_streets(); // Combine street segments


private:
    std::string get_name_in_language(const osmium::OSMObject& obj);
    std::string tag_or_empty(const osmium::OSMObject& obj, const char* key);
};
