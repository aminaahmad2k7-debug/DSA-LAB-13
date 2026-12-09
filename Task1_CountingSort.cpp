/*
 * Student records are sorted by marks (range may include negatives).
 * The algorithm is stable: equal marks keep original relative order.
 */

#include <iostream>
#include <cstdlib>
#include <ctime>
#include <climits>
#include <cstring>
using namespace std;

// ------------------------------------------------------------
// Student record
// ------------------------------------------------------------
struct Student {
    int id;
    int marks;
};

// ------------------------------------------------------------
// Utility: print an array of students
// ------------------------------------------------------------
void printStudents(const Student arr[], int n, const char* title) {
    cout << title << "\n";
    cout << "  ID   Marks\n";
    cout << " ----  -----\n";
    for (int i = 0; i < n; i++) {
        cout << " " << arr[i].id << "    " << arr[i].marks << "\n";
    }
    cout << "\n";
}

// ------------------------------------------------------------
// Stable Counting Sort (handles negative keys)
// ------------------------------------------------------------
void countingSort(Student arr[], int n, bool verbose = true) {
    if (n <= 1) return;                 // edge cases: empty / single element

    // 1. Find the range [minVal, maxVal]
    int minVal = arr[0].marks;
    int maxVal = arr[0].marks;
    for (int i = 1; i < n; i++) {
        if (arr[i].marks < minVal) minVal = arr[i].marks;
        if (arr[i].marks > maxVal) maxVal = arr[i].marks;
    }
    int k = maxVal - minVal + 1;        // size of count array

    // Warning for huge ranges
    if (k > 2000000) {
        cout << "[WARNING] Range k = " << k
            << " is very large compared to n = " << n
            << ". Counting sort wastes memory.\n";
    }

    // 2. Allocate count[] (zero-initialised) and output[]
    int* count = new int[k]();         // () forces zero-init
    Student* output = new Student[n];

    // 3. Count occurrences (offset by minVal so negatives become valid indices)
    for (int i = 0; i < n; i++) {
        count[arr[i].marks - minVal]++;
    }

    // Print count[] BEFORE prefix sums (only for small demos)
    if (verbose && k <= 300) {
        cout << "count[] BEFORE prefix sums:\n  ";
        for (int i = 0; i < k; i++) cout << count[i] << " ";
        cout << "\n\n";
    }

    // 4. Prefix sums -> cumulative positions
    for (int i = 1; i < k; i++) {
        count[i] += count[i - 1];
    }

    // Print count[] AFTER prefix sums
    if (verbose && k <= 300) {
        cout << "count[] AFTER  prefix sums:\n  ";
        for (int i = 0; i < k; i++) cout << count[i] << " ";
        cout << "\n\n";
    }

    // 5. Place elements STABLY (right-to-left traversal)
    //    Going from the end guarantees that the later occurrence of an equal key
    //    is written first into a later slot, preserving original order.
    for (int i = n - 1; i >= 0; i--) {
        int idx = arr[i].marks - minVal;
        output[--count[idx]] = arr[i];
    }

    // 6. Copy back and free temporary arrays
    for (int i = 0; i < n; i++) {
        arr[i] = output[i];
    }
    delete[] count;
    delete[] output;
}

// ------------------------------------------------------------
// Simple Insertion Sort (for benchmark comparison)
// ------------------------------------------------------------
void insertionSort(Student arr[], int n) {
    for (int i = 1; i < n; i++) {
        Student key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j].marks > key.marks) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

// ------------------------------------------------------------
// Stability demonstration with fixed sample
// ------------------------------------------------------------
void stabilityDemo() {

    // 22 records; five students share marks = 70
    Student students[] = {
        {101,  45}, {102,  70}, {103, -10}, {104,  70}, {105, 150},
        {106,   0}, {107,  70}, {108, -50}, {109,  90}, {110,  70},
        {111,  30}, {112, 120}, {113,  70}, {114,  55}, {115, -20},
        {116,  80}, {117,  10}, {118, 100}, {119,  60}, {120,  40},
        {121, -30}, {122,  25}
    };
    int n = sizeof(students) / sizeof(students[0]);

    printStudents(students, n, "INPUT (unsorted):");
    countingSort(students, n);
    printStudents(students, n, "OUTPUT (sorted by marks, stable):");

    // Verify stability of the five equal-mark records
    cout << "Students with marks == 70 (should keep original ID order 102,104,107,110,113):\n  ";
    for (int i = 0; i < n; i++) {
        if (students[i].marks == 70)
            cout << students[i].id << " ";
    }
    cout << "\n\n";
}

// ------------------------------------------------------------
// Edge-case tests
// ------------------------------------------------------------
void edgeCases() {
    cout << "========== EDGE CASES ==========\n\n";

    // Empty
    Student empty[1];
    countingSort(empty, 0);
    cout << "Empty array: OK (no crash)\n";

    // Single element
    Student single[] = { {1, 42} };
    countingSort(single, 1);
    cout << "Single element: marks = " << single[0].marks << "\n";

    // All equal
    Student allEq[] = { {1,5},{2,5},{3,5},{4,5} };
    countingSort(allEq, 4, false);
    cout << "All equal: IDs stay 1 2 3 4 -> ";
    for (int i = 0; i < 4; i++) cout << allEq[i].id << " ";
    cout << "\n\n";
}

// ------------------------------------------------------------
// Benchmark: Counting Sort vs Insertion Sort
// ------------------------------------------------------------
void benchmark() {
    cout << "========== BENCHMARK ==========\n\n";
    cout << "n\t\tCounting (ms)\tInsertion (ms)\n";
    cout << "------------------------------------------------\n";

    int sizes[] = { 1000, 10000, 100000 };
    for (int s = 0; s < 3; s++) {
        int n = sizes[s];
        Student* data1 = new Student[n];
        Student* data2 = new Student[n];

        // Random marks in a modest range so counting sort is fair
        srand(42);
        for (int i = 0; i < n; i++) {
            int m = (rand() % 201) - 50;   // -50 .. 150
            data1[i] = { i, m };
            data2[i] = { i, m };
        }

        clock_t t0 = clock();
        countingSort(data1, n, false);   // quiet mode for benchmark
        clock_t t1 = clock();
        double msCount = 1000.0 * (t1 - t0) / CLOCKS_PER_SEC;

        t0 = clock();
        insertionSort(data2, n);
        t1 = clock();
        double msIns = 1000.0 * (t1 - t0) / CLOCKS_PER_SEC;

        cout << n << "\t\t" << msCount << "\t\t" << msIns << "\n";

        delete[] data1;
        delete[] data2;
    }
    cout << "\n";
}

// ------------------------------------------------------------
int main() {

    stabilityDemo();
    edgeCases();
    benchmark();

    return 0;
}
