// All the numbers you may need to change are in this file.
#pragma once
#include <vector>

// Fixed N8RO install path on the lab computers. Write it nowhere else.
inline constexpr const char* kN8roRoot = "C:\\N8RO";

// A point on the site in metres: east and north of the site origin.
struct Point { double east = 0, north = 0; };

// Something to hide behind, seen from above as a circle.
// For a long wall, use several circles in a row.
struct Obstacle { Point centre; double radiusM = 1; };

struct Config {
    // The coordinate your 3D site is placed at. EXAMPLE: use your team's real one.
    double originLat = 41.0000, originLon = 29.0000;

    // Edges of the play area, in metres from the origin. EXAMPLE.
    double minEast = -20, maxEast = 20, minNorth = -20, maxNorth = 20;

    // Walls, trees, benches. EXAMPLE: measure your own site.
    std::vector<Obstacle> obstacles = {
        {{-10, 8}, 1.5}, {{8, 10}, 2.0}, {{10, -8}, 1.5}, {{-8, -10}, 2.0}, {{0, 2}, 1.5}};

    // Points to walk between while nobody is seen. Empty = stand still.
    std::vector<Point> patrol = {};

    double runSeconds = 300;     // one run is 5 minutes
    double behindM = 1.2;        // how far behind the obstacle to stand
    double arriveM = 0.8;        // this close counts as "arrived"
    int framesToBelieve = 2;     // sightings in a row before we believe the eyes
    double eyeTimeoutS = 1.0;    // eye messages older than this are ignored
    double stuckS = 5;           // no progress for this long: try another place
    double lookEveryS = 2;       // while hiding or waiting, look another way this often
};
