#include <iostream>
#include <cmath>
#include <random>
#include <iomanip>
#include <algorithm>

using namespace std;

struct Circle {
    double x, y, r;

    bool contains(double px, double py) const {
        double dx = px - x;
        double dy = py - y;
        return (dx*dx + dy*dy) <= r*r;
    }
};

double monteCarloIntersection(const Circle& c1, const Circle& c2, const Circle& c3, int numPoints) {
    double minX = min({c1.x - c1.r, c2.x - c2.r, c3.x - c3.r});
    double maxX = max({c1.x + c1.r, c2.x + c2.r, c3.x + c3.r});
    double minY = min({c1.y - c1.r, c2.y - c2.r, c3.y - c3.r});
    double maxY = max({c1.y + c1.r, c2.y + c2.r, c3.y + c3.r});

    mt19937 gen(123456789);
    uniform_real_distribution<> distX(minX, maxX);
    uniform_real_distribution<> distY(minY, maxY);

    int countInside = 0;

    for (int i = 0; i < numPoints; i++) {
        double px = distX(gen);
        double py = distY(gen);

        if (c1.contains(px, py) && c2.contains(px, py) && c3.contains(px, py)) {
            countInside++;
        }
    }

    double rectangleArea = (maxX - minX) * (maxY - minY);
    return rectangleArea * countInside / numPoints;
}

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);

    Circle c1, c2, c3;

    cin >> c1.x >> c1.y >> c1.r;
    cin >> c2.x >> c2.y >> c2.r;
    cin >> c3.x >> c3.y >> c3.r;

    int numPoints = 100000;

    double area = monteCarloIntersection(c1, c2, c3, numPoints);

    cout << fixed << setprecision(10) << area << endl;

    return 0;
}
