#include "geometry/Container.hpp"

struct Box {
    int id;
    double width;
    double height;
    double depth;
    double weight;
};

struct OrientedBox {
    int id;
    double width;
    double height;
    double depth;
    double weight;
};

struct Position {
    double x;
    double y;
    double z;
};

struct Placement {
    Position position;
    OrientedBox oriented_box;
};