#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <fstream>
#include <algorithm>
#include <cmath>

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
private:
    static mt19937 rng;

public:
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

    static void heapify(vector<int>& arr, int i, int heapSize, int offset) {
        int largest = i;
        int left = 2 * i + 1;
        int right = 2 * i + 2;

        if (left < heapSize && arr[offset + left] > arr[offset + largest]) {
            largest = left;
        }

        if (right < heapSize && arr[offset + right] > arr[offset + largest]) {
            largest = right;
        }

        if (largest != i) {
            swap(arr[offset + i], arr[offset + largest]);
            heapify(arr, largest, heapSize, offset);
        }
    }

    static void heapSort(vector<int>& arr, int left, int right) {
        int n = right - left + 1;

        for (int i = n / 2 - 1; i >= 0; i--) {
            heapify(arr, i, n, left);
        }

        for (int i = n - 1; i > 0; i--) {
            swap(arr[left], arr[left + i]);
            heapify(arr, 0, i, left);
        }
    }

    static int partition(vector<int>& arr, int left, int right) {
        uniform_int_distribution<> dis(left, right);
        int pivotIndex = dis(rng);
        swap(arr[pivotIndex], arr[right]);

        int pivot = arr[right];
        int i = left - 1;

        for (int j = left; j < right; j++) {
            if (arr[j] <= pivot) {
                i++;
                swap(arr[i], arr[j]);
            }
        }

        swap(arr[i + 1], arr[right]);
        return i + 1;
    }

    static void quickSortStandard(vector<int>& arr, int left, int right) {
        if (left < right) {
            int pi = partition(arr, left, right);
            quickSortStandard(arr, left, pi - 1);
            quickSortStandard(arr, pi + 1, right);
        }
    }

    static void introSortUtil(vector<int>& arr, int left, int right, int depthLimit) {
        int size = right - left + 1;

        if (size < 16) {
            insertionSort(arr, left, right);
            return;
        }

        if (depthLimit == 0) {
            heapSort(arr, left, right);
            return;
        }

        int pi = partition(arr, left, right);
        introSortUtil(arr, left, pi - 1, depthLimit - 1);
        introSortUtil(arr, pi + 1, right, depthLimit - 1);
    }

    static void introSort(vector<int>& arr, int left, int right) {
        int depthLimit = 2 * static_cast<int>(log2(right - left + 1));
        introSortUtil(arr, left, right, depthLimit);
    }

    template<typename SortFunc>
    static double measureTime(vector<int> arr, SortFunc sortFunc) {
        auto start = high_resolution_clock::now();
        sortFunc(arr);
        auto end = high_resolution_clock::now();
        return duration_cast<microseconds>(end - start).count() / 1000.0;
    }
};

mt19937 SortTester::rng(12345);

int main() {
    cout << "Starting A3 Experiments: QUICKSORT vs INTROSORT\n";
    cout << "===============================================\n\n";

    const int MAX_LENGTH = 100000;
    const int MIN_VAL = 0;
    const int MAX_VAL = 6000;

    ArrayGenerator generator(MAX_LENGTH, MIN_VAL, MAX_VAL);

    ofstream csvFile("../data/A3_results.csv");
    csvFile << "Size,Category,StandardQuickSort,IntroSort\n";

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
            double timeQuick = SortTester::measureTime(arr,
                [](vector<int> a) {
                    SortTester::quickSortStandard(a, 0, a.size() - 1);
                });

            double timeIntro = SortTester::measureTime(arr,
                [](vector<int> a) {
                    SortTester::introSort(a, 0, a.size() - 1);
                });

            csvFile << size << "," << category << "," << timeQuick << "," << timeIntro << "\n";
        }
    }

    csvFile.close();
    cout << "\nExperiments completed! Results saved to ../data/A3_results.csv\n";

    cout << "\nPerformance comparison for N=10000:\n";
    cout << "===================================\n";

    int testSize = 10000;
    auto testArr = generator.generateRandom(testSize);

    cout << "Standard QUICKSORT: "
         << SortTester::measureTime(testArr,
                [](vector<int> a) {
                    SortTester::quickSortStandard(a, 0, a.size() - 1);
                }) << " ms\n";

    cout << "INTROSORT: "
         << SortTester::measureTime(testArr,
                [](vector<int> a) {
                    SortTester::introSort(a, 0, a.size() - 1);
                }) << " ms\n";

    return 0;
}
