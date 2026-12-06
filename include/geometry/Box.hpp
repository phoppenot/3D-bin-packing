#pragma once

#include <vector>

struct Box {
    int id;
    double width;
    double depth;
    double height;
    double weight;
};

struct OrientedBox {
    int id;
    double width;
    double depth;
    double height;
    double weight;

    bool operator==(const OrientedBox&) const = default;
};

struct Position {
    double x;
    double y;
    double z;

    bool operator==(const Position& other) const
    {
        return x == other.x && y == other.y && z == other.z;
    }
};

struct Placement {
    OrientedBox orientedBox;
    Position position;

    bool operator==(const Placement&) const = default;
};


// Returns true if the two placements overlap.
// Face, edge and corner contact are not considered intersections.
bool intersects(const Placement& a, const Placement& b);


// Returns the list of all possible orientations of a Box.
// Generates exactly once each orientation.
std::vector<OrientedBox> orientations(const Box& box);

// Returns true if the orientation is ideed an orientation of the box
bool isOrientation(const Box& box, const OrientedBox& orientation);


// Returns true if the position is inside the placement
bool isInside(const Position& position, const Placement& placement);

double volume(const Box& box);

double volume(const OrientedBox& box);
