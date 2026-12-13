#include "model.h"
#include <cassert>
#include <iostream>
using namespace art;

bool close(double a, double b) { return std::abs(a-b)<1e-6; }
int main() {
    Model raster(false);
    raster.press({8.25, 7.75});
    raster.move({11.25,7.75});
    assert(raster.dragging && !raster.visible && close(raster.circle.radius,3));
    raster.release({12.25,7.75});
    assert(raster.visible && close(raster.circle.center.x,8.25));
    assert(raster.band.inner < 4 && raster.band.outer > 4);
    raster.press({0,0});
    assert(!raster.visible && raster.band.count==0 && !raster.marks[8*side+12]);
    raster.release({0,0});
    assert(!raster.visible);
    Grid marks;
    Band b = rasterize({{10,10},1},marks);
    assert(b.count==8 && close(b.inner,1) && close(b.outer,std::sqrt(2.)));
    assert(rasterize({{0,0},1},marks).count==3);
    assert(rasterize({{.5,.5},.01},marks).count==4);
    assert(rasterize({{10,10},50},marks).count==0);
    assert(rasterize({{10,10},.5},marks).count==5);

    Model fit(true);
    fit.press({.49,.49});
    assert(!fit.marks[0]);
    fit.press({0,0}); fit.key('G'); assert(!fit.visible);
    fit.press({4,0}); fit.press({8,0}); fit.key('g'); assert(!fit.visible);
    fit.press({4,0}); fit.press({4,4}); fit.key('G');
    assert(fit.visible && close(fit.circle.radius,4) && close(fit.circle.center.x,4));
    fit.press({0,0}); assert(!fit.visible && !fit.marks[0]);
    fit.key('C'); assert(!fit.marks[4*side+4] && fit.message.empty());
    Circle c;
    assert(fitCircle({{1,5},{5,1},{9,5},{5,10}},c));
    assert(close(c.center.x,5) && c.center.y>5 && c.center.y<6);
    std::vector<Point> all;
    for (int i=0;i<side*side;++i) all.push_back(node(i));
    assert(fitCircle(all,c) && close(c.center.x,9.5) && close(c.center.y,9.5));
    Ellipse e;
    assert(!fitEllipse({{1,1},{2,2},{3,3},{4,4},{5,5}},e));
    assert(fitEllipse(all,e) && close(e.major,e.minor));
    std::vector<Point> rotated;
    for (int i=0;i<12;++i) {
        const double t = 2*pi*i/12;
        rotated.push_back({8+4*std::cos(t)-1.2*std::sin(t),
                           9+3*std::cos(t)+1.6*std::sin(t)});
    }
    assert(fitEllipse(rotated,e) && close(e.center.x,8) && close(e.center.y,9));
    assert(close(e.major,5) && close(e.minor,2) && close(std::tan(e.angle),.75));
    assert(fitEllipse({{0,0},{1,1},{2,4},{3,9},{4,16}},e));
    assert(e.major/e.minor <= side+1e-6);
    fit.key('e'); assert(!fit.visible);
    for (Point p : std::vector<Point>{{4,5},{16,5},{10,2},{10,8},{10,5}})
        fit.press(p);
    fit.key('E'); assert(!fit.visible);
    fit.press({10,5});
    fit.press({13,7});
    fit.key('E'); assert(fit.visible && fit.elliptical);
    fit.key('G'); assert(fit.visible && !fit.elliptical);
    fit.key('c'); assert(!fit.visible);
    std::cout << "Geometry and input checks passed.\n";
}
