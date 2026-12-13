#include "geometry.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace art {
Band rasterize(Circle circle, Grid& marks) {
    Band band = {std::numeric_limits<double>::infinity(), 0, 0};
    const double rr = circle.radius * circle.radius;
    for (int i = 0; i < side*side; ++i) {
        const Point d = node(i) - circle.center;
        // Extremal distances to the closed nearest-node square.
        const double x = std::abs(d.x), y = std::abs(d.y);
        const double near2 = squared({std::max(x-.5, 0.), std::max(y-.5, 0.)});
        const double far2 = squared({x+.5, y+.5});
        marks[i] = near2 <= rr + 1e-10 && rr <= far2 + 1e-10;
        if (marks[i]) {
            const double distance = std::sqrt(squared(d));
            band.inner = std::min(band.inner, distance);
            band.outer = std::max(band.outer, distance);
            ++band.count;
        }
    }
    if (!band.count) band.inner = 0;
    return band;
}

namespace {
// Small augmented systems, partial pivoting. The last column becomes the solution.
template<int N>
bool solve(double (&a)[N][N+1]) {
    for (int j = 0; j < N; ++j) {
        int pivot = j;
        for (int i = j+1; i < N; ++i)
            if (std::abs(a[i][j]) > std::abs(a[pivot][j])) pivot = i;
        if (std::abs(a[pivot][j]) < 1e-12) return false;
        if (pivot != j) std::swap(a[j], a[pivot]);
        const double divisor = a[j][j];
        for (int k = j; k <= N; ++k) a[j][k] /= divisor;
        for (int i = 0; i < N; ++i) {
            if (i == j) continue;
            const double factor = a[i][j];
            for (int k = j; k <= N; ++k) a[i][k] -= factor*a[j][k];
        }
    }
    return true;
}

Point mean(const std::vector<Point>& points) {
    Point m = {};
    for (Point p : points) { m.x += p.x; m.y += p.y; }
    return {m.x/points.size(), m.y/points.size()};
}

// Radius is optimal in closed form for each candidate center.
double evaluate(const std::vector<Point>& points, Circle& c) {
    c.radius = 0;
    for (Point p : points) c.radius += std::sqrt(squared(c.center-p));
    c.radius /= points.size();
    double cost = 0;
    for (Point p : points) {
        const double error = std::sqrt(squared(c.center-p)) - c.radius;
        cost += error*error;
    }
    return cost;
}
}

bool fitCircle(const std::vector<Point>& points, Circle& result) {
    if (points.size() < 3) return false;
    const Point m = mean(points);
    double seed[2][3] = {};
    for (Point p : points) {
        const Point d = p-m;
        seed[0][0] += d.x*d.x;
        seed[0][1] += d.x*d.y;
        seed[1][1] += d.y*d.y;
        seed[0][2] += .5*d.x*squared(d);
        seed[1][2] += .5*d.y*squared(d);
    }
    seed[1][0] = seed[0][1];
    if (!solve(seed)) return false;
    Circle c = {{m.x + seed[0][2], m.y + seed[1][2]}, 0};
    double cost = evaluate(points, c), damping = 1e-3;
    for (int step = 0; step < 64 && cost > 1e-20; ++step) {
        double normal[2][3] = {};
        Point sum = {};
        for (Point p : points) {
            const Point d = c.center-p;
            const double r = std::sqrt(squared(d));
            if (r < 1e-12) continue;
            const Point u = {d.x/r, d.y/r};
            sum.x += u.x; sum.y += u.y;
            normal[0][0] += u.x*u.x;
            normal[0][1] += u.x*u.y;
            normal[1][1] += u.y*u.y;
            normal[0][2] -= u.x*(r-c.radius);
            normal[1][2] -= u.y*(r-c.radius);
        }
        // Subtract the derivative of the mean distance.
        normal[0][0] += damping - sum.x*sum.x/points.size();
        normal[1][1] += damping - sum.y*sum.y/points.size();
        normal[0][1] -= sum.x*sum.y/points.size();
        normal[1][0] = normal[0][1];
        if (!solve(normal)) break;
        Circle trial = {{c.center.x+normal[0][2], c.center.y+normal[1][2]}, 0};
        const double next = evaluate(points, trial);
        if (next < cost) {
            c = trial;
            if (cost-next < 1e-12*(1+cost)) break;
            cost = next;
            damping *= .3;
        } else damping *= 10;
    }
    result = c;
    return std::isfinite(c.radius);
}

bool fitEllipse(const std::vector<Point>& points, Ellipse& result) {
    if (points.size() < 5) return false;
    const Point m = mean(points);
    double scale = 0;
    for (Point p : points) scale += squared(p-m);
    scale = std::sqrt(scale/points.size());
    if (scale < 1e-10) return false;

    // Fix trace(Q)=2 to remove the arbitrary scale of a conic.
    // Q = [1+u, v; v, 1-u], with eigenvalues 1 +/- hypot(u,v).
    double normal[5][6] = {};
    for (Point p : points) {
        const double x = (p.x-m.x)/scale, y = (p.y-m.y)/scale;
        const double row[] = {x*x-y*y, 2*x*y, x, y, 1, -x*x-y*y};
        for (int i=0; i<5; ++i)
            for (int j=0; j<6; ++j) normal[i][j] += row[i]*row[j];
    }
    double a[5][6];
    const auto solveAt = [&](double penalty) {
        for (int i=0; i<5; ++i)
            std::copy(normal[i],normal[i]+6,a[i]);
        a[0][0] += penalty;
        a[1][1] += penalty;
        return solve(a);
    };
    const auto anisotropy = [&]() { return std::hypot(a[0][5],a[1][5]); };
    if (!solveAt(0)) return false; // Underdetermined selection.
    // Bound the axis ratio by the grid width. For non-elliptic data
    // the minimum lies on this disk's boundary, found by bisection.
    const double limit = (side*side-1.)/(side*side+1.);
    if (anisotropy() > limit) {
        double lo = 0, hi = 1;
        while (anisotropy() > limit) {
            if (!solveAt(hi) || hi > 1e14) return false;
            if (anisotropy() > limit) hi *= 2;
        }
        for (int step=0; step<48; ++step) {
            const double mid = (lo+hi)/2;
            if (!solveAt(mid)) return false;
            if (anisotropy() > limit) lo = mid;
            else hi = mid;
        }
        if (!solveAt(hi)) return false;
    }
    const double u=a[0][5], v=a[1][5], d=a[2][5], e=a[3][5], f=a[4][5];
    const double h=anisotropy(), det=1-h*h;
    const Point c = {((u-1)*d+v*e)/(2*det), (v*d-(1+u)*e)/(2*det)};
    const double level = -f - (d*c.x+e*c.y)/2;
    if (!(level>0) || det<=0) return false;
    result = {{m.x+scale*c.x,m.y+scale*c.y}, scale*std::sqrt(level/(1-h)),
              scale*std::sqrt(level/(1+h)), h<1e-12 ? 0 : .5*std::atan2(-v,-u)};
    return std::isfinite(result.major);
}
}

