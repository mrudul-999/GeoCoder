#include <chrono>
#include <httplib.h>
#include <iostream>
#include <nlohmann/json.hpp>
#include <osmium/handler/node_locations_for_ways.hpp>
#include <osmium/index/map/flex_mem.hpp>
#include <osmium/io/pbf_input.hpp>
#include <osmium/visitor.hpp>

#include "parser/osm_parser.hpp"
#include <sys/resource.h>

using json = nlohmann::json;

int main(int argc, char *argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <input.osm.pbf>\n";
    return 1;
  }

  std::cout
      << "Loading PBF data into memory... This might take a few seconds.\n";

  // --- Existing Parsing Logic ---
  auto start = std::chrono::high_resolution_clock::now();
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
  } catch (const std::exception &e) {
    std::cerr << "Error reading PBF file: " << e.what() << '\n';
    return 1;
  }

  auto end = std::chrono::high_resolution_clock::now();
  std::cout << "Data loaded!\n"
            << "Houses: " << handler.houses.size() << "\n"
            << "Streets: " << handler.streets.size() << "\n"
            << "Admin Boundaries: " << handler.admin_boundaries.size() << "\n";
  std::cout << "Parsing took: "
            << std::chrono::duration<double>(end - start).count() << "s\n";

  struct rusage usage;
  getrusage(RUSAGE_SELF, &usage);
#ifdef __APPLE__
  double max_rss_mb = usage.ru_maxrss / (1024.0 * 1024.0);
#else
  double max_rss_mb = usage.ru_maxrss / 1024.0;
#endif
  std::cout << "Max Memory Used (RSS): " << max_rss_mb << " MB\n";

  // --- Web Server Setup ---
  httplib::Server svr;

  // Serve the static frontend files
  svr.set_mount_point("/", "./web");

  // API endpoint to get a sample of houses, dynamically scoped to the map's
  // bounding box
  svr.Get("/api/houses", [&](const httplib::Request &req,
                             httplib::Response &res) {
    double min_lat = -90.0, max_lat = 90.0, min_lon = -180.0, max_lon = 180.0;
    bool use_bbox = false;

    if (req.has_param("min_lat") && req.has_param("max_lat") &&
        req.has_param("min_lon") && req.has_param("max_lon")) {
      try {
        min_lat = std::stod(req.get_param_value("min_lat"));
        max_lat = std::stod(req.get_param_value("max_lat"));
        min_lon = std::stod(req.get_param_value("min_lon"));
        max_lon = std::stod(req.get_param_value("max_lon"));
        use_bbox = true;
      } catch (...) {
      }
    }

    json j = json::array();
    int count = 0;
    // Threshold required by Task 4 to prevent browser crash
    int max_results = 5000;

    for (const auto &h : handler.houses) {
      if (use_bbox) {
        if (h.lat < min_lat || h.lat > max_lat || h.lon < min_lon ||
            h.lon > max_lon) {
          continue; // Skip houses outside the bounding box
        }
      }

      j.push_back({{"id", h.id},
                   {"lat", h.lat},
                   {"lon", h.lon},
                   {"street", h.street},
                   {"number", h.housenumber}});

      count++;
      if (count >= max_results)
        break;
    }

    res.set_content(j.dump(), "application/json");
    res.set_header("Access-Control-Allow-Origin", "*");
  });

  std::cout << "Server starting at http://localhost:8080\n";
  svr.listen("0.0.0.0", 8080);

  return 0;
}
