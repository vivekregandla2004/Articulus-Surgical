#pragma once
#include "geometry.h"
#include <cmath>
#include <string>

namespace art {
struct Model {
    const bool fitting;
    Grid marks = {};
    Circle circle = {};
    Ellipse ellipse = {};
    bool elliptical = false;
    Band band = {};
    bool dragging = false, visible = false;
    std::string message;

    explicit Model(bool fit) : fitting(fit) {}
    void clear() {
        dragging = visible = elliptical = false;
        marks.fill(false);
        band = {};
        circle = {};
        message.clear();
    }
    void press(Point p) {
        if (p.x < -.5 || p.x > side-.5 || p.y < -.5 || p.y > side-.5) return;
        if (!fitting) {
            clear();
            circle.center = p;
            dragging = true;
            return;
        }
        const int x = int(std::round(p.x)), y = int(std::round(p.y));
        if (x < 0 || y < 0 || x >= side || y >= side) return;
        const int i = y*side+x;
        if (squared(p-node(i)) > .4*.4) return;
        marks[i] = !marks[i];
        visible = false;
        message.clear();
    }
    void move(Point p) {
        if (dragging) circle.radius = std::sqrt(squared(p-circle.center));
    }
    void release(Point p) {
        if (!dragging) return;
        move(p);
        dragging = false;
        visible = circle.radius > 1e-8;
        if (visible) {
            band = rasterize(circle, marks);
            if (!band.count) message = "Outside the grid";
        }
    }
    void key(unsigned char k) {
        if (k == 'c' || k == 'C') { clear(); return; }
        if (!fitting) return;
        if (k == 'e' || k == 'E') elliptical = true;
        else if (k == 'g' || k == 'G') elliptical = false;
        else return;
        std::vector<Point> points;
        for (int i = 0; i < side*side; ++i)
            if (marks[i]) points.push_back(node(i));
        if (elliptical) {
            visible = fitEllipse(points, ellipse);
            message = visible ? "" : points.size() < 5 ? "Select 5+ points" : "Need more varied points";
        } else {
            visible = fitCircle(points, circle);
            message = visible ? "" : points.size() < 3 ? "Select 3+ points" : "Points lie on a line";
        }
    }
};
}

