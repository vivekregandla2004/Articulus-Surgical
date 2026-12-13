#pragma once
#include <array>
#include <vector>

namespace art {
constexpr int side = 20;
constexpr double pi = 3.14159265358979323846;
struct Point { double x, y; };
inline Point operator-(Point a, Point b) { return {a.x-b.x, a.y-b.y}; }
inline double squared(Point p) { return p.x*p.x + p.y*p.y; }
inline Point node(int i) { return {double(i % side), double(i / side)}; }
using Grid = std::array<bool, side*side>;
struct Circle { Point center; double radius; };
struct Ellipse { Point center; double major, minor, angle; };
struct Band { double inner, outer; int count; };

Band rasterize(Circle circle, Grid& marks);
bool fitCircle(const std::vector<Point>& points, Circle& result);
bool fitEllipse(const std::vector<Point>& points, Ellipse& result);
}

