#include <iostream>
#include <cmath>
#include <random>
#include <fstream>
#include <iomanip>
#include <chrono>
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

double monteCarloIntersection(const Circle& c1, const Circle& c2, const Circle& c3,
                              int numPoints, double minX, double maxX, double minY, double maxY,
                              mt19937& gen) {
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

void getWideBounds(const Circle& c1, const Circle& c2, const Circle& c3,
                   double& minX, double& maxX, double& minY, double& maxY) {
    minX = min({c1.x - c1.r, c2.x - c2.r, c3.x - c3.r});
    maxX = max({c1.x + c1.r, c2.x + c2.r, c3.x + c3.r});
    minY = min({c1.y - c1.r, c2.y - c2.r, c3.y - c3.r});
    maxY = max({c1.y + c1.r, c2.y + c2.r, c3.y + c3.r});
}

void getNarrowBounds(const Circle& c1, const Circle& c2, const Circle& c3,
                     double& minX, double& maxX, double& minY, double& maxY) {
    double centerX = (c1.x + c2.x + c3.x) / 3.0;
    double centerY = (c1.y + c2.y + c3.y) / 3.0;

    double minR = min({c1.r, c2.r, c3.r});

    double margin = minR * 0.5;
    minX = centerX - margin;
    maxX = centerX + margin;
    minY = centerY - margin;
    maxY = centerY + margin;
}

double exactSolution() {
    return 0.25 * M_PI + 1.25 * asin(0.8) - 1.0;
}

int main() {
    Circle c1 = {1.0, 1.0, 1.0};
    Circle c2 = {1.5, 2.0, 1.0};
    Circle c3 = {2.0, 1.5, 1.0};

    mt19937 gen(42);

    double wideMinX, wideMaxX, wideMinY, wideMaxY;
    double narrowMinX, narrowMaxX, narrowMinY, narrowMaxY;

    getWideBounds(c1, c2, c3, wideMinX, wideMaxX, wideMinY, wideMaxY);
    getNarrowBounds(c1, c2, c3, narrowMinX, narrowMaxX, narrowMinY, narrowMaxY);

    double exactArea = exactSolution();

    cout << fixed << setprecision(6);
    cout << "Exact solution: " << exactArea << endl;
    cout << "Wide bounds: [" << wideMinX << ", " << wideMaxX << "] x ["
         << wideMinY << ", " << wideMaxY << "]" << endl;
    cout << "Narrow bounds: [" << narrowMinX << ", " << narrowMaxX << "] x ["
         << narrowMinY << ", " << narrowMaxY << "]" << endl;
    cout << endl;

    ofstream csvFile("../data/A1_results.csv");
    csvFile << "NumPoints,WideApproach,WideError,NarrowApproach,NarrowError\n";

    cout << "Running experiments..." << endl;
    cout << "N\tWide\t\tError\t\tNarrow\t\tError\n";
    cout << "================================================================\n";

    for (int N = 100; N <= 100000; N += 500) {
        double wideEstimate = monteCarloIntersection(c1, c2, c3, N,
                                                      wideMinX, wideMaxX,
                                                      wideMinY, wideMaxY, gen);
        double wideError = abs(wideEstimate - exactArea);

        double narrowEstimate = monteCarloIntersection(c1, c2, c3, N,
                                                        narrowMinX, narrowMaxX,
                                                        narrowMinY, narrowMaxY, gen);
        double narrowError = abs(narrowEstimate - exactArea);

        csvFile << N << "," << wideEstimate << "," << wideError << ","
                << narrowEstimate << "," << narrowError << "\n";

        if (N % 5000 == 100) {
            cout << N << "\t" << wideEstimate << "\t" << wideError << "\t"
                 << narrowEstimate << "\t" << narrowError << endl;
        }
    }

    csvFile.close();
    cout << "\nExperiments completed! Results saved to ../data/A1_results.csv" << endl;

    cout << "\nConvergence test with large N:" << endl;
    for (int N = 10000; N <= 100000; N += 10000) {
        double estimate = monteCarloIntersection(c1, c2, c3, N,
                                                 wideMinX, wideMaxX,
                                                 wideMinY, wideMaxY, gen);
        double error = abs(estimate - exactArea);
        cout << "N = " << N << ": estimate = " << estimate
             << ", error = " << error << endl;
    }

    return 0;
}
