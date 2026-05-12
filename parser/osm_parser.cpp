#include "osm_parser.hpp"
#include <unordered_map>
#include <iostream>

std::string OSMHandler::get_name_in_language(const osmium::OSMObject& obj) {
    std::string lang_key = "name:" + preferred_language;
    const char* localized_name = obj.tags().get_value_by_key(lang_key.c_str());
    if (localized_name) {
        return std::string(localized_name);
    }
    const char* default_name = obj.tags().get_value_by_key("name");
    return default_name ? std::string(default_name) : "";
}

std::string OSMHandler::tag_or_empty(const osmium::OSMObject& obj, const char* key) {
    const char* val = obj.tags().get_value_by_key(key);
    return val ? std::string(val) : "";
}

void OSMHandler::way(const osmium::Way& way) {
    const char* building = way.tags().get_value_by_key("building");
    const char* highway  = way.tags().get_value_by_key("highway");
    const char* boundary = way.tags().get_value_by_key("boundary");

    if (building) {
        House h;
        h.id = way.id();
        h.street      = tag_or_empty(way, "addr:street");
        h.housenumber = tag_or_empty(way, "addr:housenumber");
        h.city        = tag_or_empty(way, "addr:city");
        h.postcode    = tag_or_empty(way, "addr:postcode");
        h.lat = 0; h.lon = 0;

        int count = 0;
        for (const auto& node : way.nodes()) {
            if (node.location().valid()) {
                h.lat += node.location().lat();
                h.lon += node.location().lon();
                count++;
            }
        }
        if (count > 0) {
            h.lat /= count;
            h.lon /= count;
            houses.push_back(h);
        }
    }

    if (highway) {
        std::string name = get_name_in_language(way);
        if (!name.empty()) {
            Street s;
            s.id = way.id();
            s.name = name;
            s.highway_type = highway;
            for (const auto& node : way.nodes()) {
                if (node.location().valid()) {
                    s.geometry.push_back({node.location().lat(), node.location().lon()});
                    s.node_ids.push_back(node.ref()); // Store for connecting
                }
            }
            streets.push_back(s);
        }
    }

    if (boundary && std::string(boundary) == "administrative") {
        std::string name = get_name_in_language(way);
        if (!name.empty()) {
            const char* admin_level_str = way.tags().get_value_by_key("admin_level");
            int level = -1;
            if (admin_level_str) {
                try { level = std::stoi(admin_level_str); } catch (...) {}
            }
            
            AdminBoundary ab;
            ab.id = way.id();
            ab.name = name;
            ab.admin_level = level;
            
            for (const auto& node : way.nodes()) {
                if (node.location().valid()) {
                    ab.geometry.push_back({node.location().lat(), node.location().lon()});
                }
            }
            admin_boundaries.push_back(ab);
        }
    }
}

void OSMHandler::relation(const osmium::Relation& relation) {
    const char* boundary = relation.tags().get_value_by_key("boundary");
    
    if (boundary && std::string(boundary) == "administrative") {
        std::string name = get_name_in_language(relation);
        if (!name.empty()) {
            const char* admin_level_str = relation.tags().get_value_by_key("admin_level");
            int level = -1;
            if (admin_level_str) {
                try { level = std::stoi(admin_level_str); } catch (...) {}
            }
            
            AdminBoundary ab;
            ab.id = relation.id();
            ab.name = name;
            ab.admin_level = level;
            admin_boundaries.push_back(ab);
        }
    }
}

void OSMHandler::post_process_streets() {
    std::unordered_map<std::string, std::vector<Street>> streets_by_name;
    for (const auto& s : streets) {
        streets_by_name[s.name].push_back(s);
    }
    
    std::vector<Street> merged_streets;
    
    for (auto& pair : streets_by_name) {
        auto& group = pair.second;
        if (group.size() == 1) {
            group[0].node_ids.clear();
            group[0].node_ids.shrink_to_fit();
            merged_streets.push_back(std::move(group[0]));
            continue;
        }
        
        std::vector<int> parent(group.size());
        for (int i = 0; i < group.size(); ++i) parent[i] = i;
        
        auto find = [&](int i, auto& find_ref) -> int {
            if (parent[i] == i) return i;
            return parent[i] = find_ref(parent[i], find_ref);
        };
        
        auto unite = [&](int i, int j, auto& find_ref) {
            int root_i = find_ref(i, find_ref);
            int root_j = find_ref(j, find_ref);
            if (root_i != root_j) parent[root_i] = root_j;
        };

        std::unordered_map<int64_t, std::vector<int>> node_to_street_indices;
        for (int i = 0; i < group.size(); ++i) {
            for (int64_t nid : group[i].node_ids) {
                node_to_street_indices[nid].push_back(i);
            }
        }
        
        for (const auto& node_pair : node_to_street_indices) {
            const auto& indices = node_pair.second;
            for (size_t k = 1; k < indices.size(); ++k) {
                unite(indices[0], indices[k], find);
            }
        }
        
        std::unordered_map<int, Street> component_roots;
        for (int i = 0; i < group.size(); ++i) {
            int root = find(i, find);
            if (component_roots.find(root) == component_roots.end()) {
                component_roots[root] = std::move(group[i]);
            } else {
                auto& root_street = component_roots[root];
                root_street.geometry.insert(root_street.geometry.end(), 
                                            group[i].geometry.begin(), 
                                            group[i].geometry.end());
            }
        }
        
        for (auto& comp : component_roots) {
            comp.second.node_ids.clear();
            comp.second.node_ids.shrink_to_fit();
            merged_streets.push_back(std::move(comp.second));
        }
    }
    
    streets = std::move(merged_streets);
}
