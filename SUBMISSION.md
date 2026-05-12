# GeoCoder - Sheet 1 Submission

## Overview
Hey! This is my submission for the first GeoCoder exercise sheet. It's a C++ parser built with `libosmium` that rips through OSM PBF files to extract houses, streets, and admin boundaries. It also spins up a local server to show the extracted data on an interactive web map.

## Setup & Dependencies
I've made sure this compiles smoothly on Ubuntu 22.04. You can grab all the required libraries by running:

```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential cmake \
    libosmium2-dev libprotozero-dev \
    libbz2-dev zlib1g-dev libexpat1-dev \
    nlohmann-json3-dev libhttplib-dev
```

## How to Build
Standard CMake build process:
```bash
mkdir build && cd build
cmake ..
make
```

## How to Run
The build creates two executables:

1. **The CLI Tool (`geocoder`)**: Good for quickly parsing a file and seeing the console stats.
   ```bash
   ./geocoder /path/to/data.osm.pbf
   ```

2. **The Web Server (`server`)**: This loads the data into RAM and hosts the Leaflet map.
   ```bash
   ./server /path/to/data.osm.pbf
   ```
   *Once it finishes loading, just open `http://localhost:8080` in your browser.*

## What I Implemented (Core & Stats)
- **Centroid Preprocessing:** Instead of storing heavy polygons for houses, the parser calculates a single center point (centroid) for each building on the fly to save memory.
- **Performance Stats:** The code tracks exactly how long parsing takes (via `std::chrono`) and also pulls the peak RAM usage from the OS using `sys/resource.h` so you can see the memory footprint in the terminal.
- **Language Filtering:** To keep metadata clean, the parser grabs `name:en` first, and if that's missing, it falls back to the default `name` tag.

## Visualizer & Optional Tasks
- **Dynamic Viewport (Task 4):** The frontend isn't just static. When you pan or zoom around the map, Leaflet grabs the current bounding box and dynamically fetches only the houses inside that view from the C++ backend (capped at 5k to prevent browser crashes).
- **Optional Task 1 (Connecting Streets):** I wrote a post-processing step using a Union-Find (Disjoint-Set) algorithm. After parsing, it groups street segments by name, checks if they share physical nodes, and stitches them together into unified street objects. This heavily reduces fragmentation!
