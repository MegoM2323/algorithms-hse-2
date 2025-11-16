#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <fstream>
#include <algorithm>
#include <iomanip>

using namespace std;
using namespace chrono;

class ArrayGenerator {
private:
    mt19937 gen;
    int maxLength;
    int minVal, maxVal;
    vector<int> masterArray;

public:
    ArrayGenerator(int maxLen, int minV, int maxV, unsigned seed = 42)
        : maxLength(maxLen), minVal(minV), maxVal(maxV), gen(seed) {
        generateMasterArray();
    }

    void generateMasterArray() {
        uniform_int_distribution<> dis(minVal, maxVal);
        masterArray.resize(maxLength);
        for (int& val : masterArray) {
            val = dis(gen);
        }
    }

    vector<int> generateRandom(int length) {
        if (length > maxLength) length = maxLength;
        return vector<int>(masterArray.begin(), masterArray.begin() + length);
    }

    vector<int> generateReverse(int length) {
        vector<int> arr = generateRandom(length);
        sort(arr.rbegin(), arr.rend());
        return arr;
    }

    vector<int> generateAlmostSorted(int length) {
        vector<int> arr = generateRandom(length);
        sort(arr.begin(), arr.end());

        int swaps = max(1, length / 20);
        uniform_int_distribution<> dis(0, length - 1);

        for (int i = 0; i < swaps; i++) {
            int idx1 = dis(gen);
            int idx2 = dis(gen);
            swap(arr[idx1], arr[idx2]);
        }

        return arr;
    }
};

class SortTester {
public:
    static void merge(vector<int>& arr, int left, int mid, int right) {
        int n1 = mid - left + 1;
        int n2 = right - mid;

        vector<int> L(n1), R(n2);

        for (int i = 0; i < n1; i++)
            L[i] = arr[left + i];
        for (int i = 0; i < n2; i++)
            R[i] = arr[mid + 1 + i];

        int i = 0, j = 0, k = left;

        while (i < n1 && j < n2) {
            if (L[i] <= R[j]) {
                arr[k++] = L[i++];
            } else {
                arr[k++] = R[j++];
            }
        }

        while (i < n1) arr[k++] = L[i++];
        while (j < n2) arr[k++] = R[j++];
    }

    static void mergeSortStandard(vector<int>& arr, int left, int right) {
        if (left < right) {
            int mid = left + (right - left) / 2;
            mergeSortStandard(arr, left, mid);
            mergeSortStandard(arr, mid + 1, right);
            merge(arr, left, mid, right);
        }
    }

    static void insertionSort(vector<int>& arr, int left, int right) {
        for (int i = left + 1; i <= right; i++) {
            int key = arr[i];
            int j = i - 1;

            while (j >= left && arr[j] > key) {
                arr[j + 1] = arr[j];
                j--;
            }
            arr[j + 1] = key;
        }
    }

    static void mergeSortHybrid(vector<int>& arr, int left, int right, int threshold) {
        if (right - left + 1 <= threshold) {
            insertionSort(arr, left, right);
        } else if (left < right) {
            int mid = left + (right - left) / 2;
            mergeSortHybrid(arr, left, mid, threshold);
            mergeSortHybrid(arr, mid + 1, right, threshold);
            merge(arr, left, mid, right);
        }
    }

    template<typename SortFunc>
    static double measureTime(vector<int> arr, SortFunc sortFunc) {
        auto start = high_resolution_clock::now();
        sortFunc(arr);
        auto end = high_resolution_clock::now();
        return duration_cast<microseconds>(end - start).count() / 1000.0;
    }
};

int main() {
    cout << "Starting A2 Experiments: MERGE SORT vs MERGE+INSERTION SORT\n";
    cout << "=============================================================\n\n";

    const int MAX_LENGTH = 100000;
    const int MIN_VAL = 0;
    const int MAX_VAL = 6000;

    ArrayGenerator generator(MAX_LENGTH, MIN_VAL, MAX_VAL);

    ofstream csvFile("../data/A2_results.csv");
    csvFile << "Size,Category,StandardMerge,Hybrid_T5,Hybrid_T10,Hybrid_T15,Hybrid_T20,Hybrid_T30,Hybrid_T50\n";

    cout << "Running experiments from 500 to 100000 elements (step 100)...\n\n";

    for (int size = 500; size <= 100000; size += 100) {
        if (size % 5000 == 0) {
            cout << "Progress: " << size << " / 100000\n";
        }

        vector<pair<string, vector<int>>> testCases = {
            {"Random", generator.generateRandom(size)},
            {"Reverse", generator.generateReverse(size)},
            {"AlmostSorted", generator.generateAlmostSorted(size)}
        };

        for (auto& [category, arr] : testCases) {
            double timeStandard = SortTester::measureTime(arr,
                [](vector<int> a) {
                    SortTester::mergeSortStandard(a, 0, a.size() - 1);
                });

            vector<int> thresholds = {5, 10, 15, 20, 30, 50};
            vector<double> hybridTimes;

            for (int threshold : thresholds) {
                double time = SortTester::measureTime(arr,
                    [threshold](vector<int> a) {
                        SortTester::mergeSortHybrid(a, 0, a.size() - 1, threshold);
                    });
                hybridTimes.push_back(time);
            }

            csvFile << size << "," << category << "," << timeStandard;
            for (double time : hybridTimes) {
                csvFile << "," << time;
            }
            csvFile << "\n";
        }
    }

    csvFile.close();
    cout << "\nExperiments completed! Results saved to ../data/A2_results.csv\n";

    cout << "\nPerformance comparison for N=10000:\n";
    cout << "=====================================\n";

    int testSize = 10000;
    auto testArr = generator.generateRandom(testSize);

    cout << "Standard MERGE SORT: "
         << SortTester::measureTime(testArr,
                [](vector<int> a) {
                    SortTester::mergeSortStandard(a, 0, a.size() - 1);
                }) << " ms\n";

    for (int threshold : {5, 10, 15, 20, 30, 50}) {
        cout << "Hybrid (threshold=" << threshold << "): "
             << SortTester::measureTime(testArr,
                    [threshold](vector<int> a) {
                        SortTester::mergeSortHybrid(a, 0, a.size() - 1, threshold);
                    }) << " ms\n";
    }

    return 0;
}
