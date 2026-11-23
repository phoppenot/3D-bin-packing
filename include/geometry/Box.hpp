#pragma once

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
    OrientedBox oriented_box;
    Position position;
};

bool intersects(
    const Placement& a,
    const Placement& b
);
