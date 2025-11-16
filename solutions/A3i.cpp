#include <iostream>
#include <vector>
#include <cmath>
#include <random>
using namespace std;

mt19937 rng(12345);

void insertionSort(vector<int>& arr, int left, int right) {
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

void heapify(vector<int>& arr, int i, int heapSize, int offset) {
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

void heapSort(vector<int>& arr, int left, int right) {
    int n = right - left + 1;

    for (int i = n / 2 - 1; i >= 0; i--) {
        heapify(arr, i, n, left);
    }

    for (int i = n - 1; i > 0; i--) {
        swap(arr[left], arr[left + i]);
        heapify(arr, 0, i, left);
    }
}

int partition(vector<int>& arr, int left, int right) {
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

void introSortUtil(vector<int>& arr, int left, int right, int depthLimit) {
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

void introSort(vector<int>& arr) {
    if (arr.size() <= 1) return;
    int depthLimit = 2 * static_cast<int>(log2(arr.size()));
    introSortUtil(arr, 0, arr.size() - 1, depthLimit);
}

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    vector<int> arr(n);
    for (int i = 0; i < n; i++) {
        cin >> arr[i];
    }

    introSort(arr);

    for (int i = 0; i < n; i++) {
        if (i > 0) cout << " ";
        cout << arr[i];
    }
    if (n > 0) cout << "\n";

    return 0;
}
