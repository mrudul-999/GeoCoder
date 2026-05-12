#include <chrono>
#include <iostream>
#include <osmium/io/pbf_input.hpp>
#include <osmium/index/map/flex_mem.hpp>
#include <osmium/handler/node_locations_for_ways.hpp>
#include <osmium/visitor.hpp>
#include <sys/resource.h>

#include "parser/osm_parser.hpp"
#include "export/geojson_writer.hpp"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <input.osm.pbf>\n";
        return 1;
    }

    auto start = std::chrono::high_resolution_clock::now();

    // Node location index (needed to resolve way geometry)
    using Index = osmium::index::map::FlexMem<osmium::unsigned_object_id_type,
                                               osmium::Location>;
    using LocationHandler = osmium::handler::NodeLocationsForWays<Index>;

    Index index;
    LocationHandler location_handler{index};
    OSMHandler handler;

    try {
        osmium::io::Reader reader{argv[1], osmium::osm_entity_bits::node |
                                           osmium::osm_entity_bits::way |
                                           osmium::osm_entity_bits::relation};
        osmium::apply(reader, location_handler, handler);
        reader.close();
        handler.post_process_streets();
    } catch (const std::exception& e) {
        std::cerr << "Error reading PBF file: " << e.what() << '\n';
        return 1;
    }

    auto end = std::chrono::high_resolution_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();

    // Stats
    std::cout << "Parsed in: " << seconds << "s\n";
    std::cout << "Houses:  " << handler.houses.size() << "\n";
    std::cout << "Streets: " << handler.streets.size() << "\n";
    std::cout << "Admin Boundaries: " << handler.admin_boundaries.size() << "\n";

    struct rusage usage;
    getrusage(RUSAGE_SELF, &usage);
#ifdef __APPLE__
    double max_rss_mb = usage.ru_maxrss / (1024.0 * 1024.0);
#else
    double max_rss_mb = usage.ru_maxrss / 1024.0;
#endif
    std::cout << "Max Memory Used (RSS): " << max_rss_mb << " MB\n";

    write_geojson_sample(handler.houses);
    std::cout << "Wrote houses_sample.geojson\n";

    return 0;
}
