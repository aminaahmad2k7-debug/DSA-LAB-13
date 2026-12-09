#include <iostream>
#include <cstdlib>
#include <ctime>
#include <climits>
#include <cstring>
using namespace std;

// ============================================================
// Helper: is the integer array non-decreasing?
// ============================================================
bool isSorted(const int arr[], int n) {
    for (int i = 1; i < n; i++)
        if (arr[i] < arr[i - 1]) return false;
    return true;
}

void printArray(const int arr[], int n, const char* title) {
    cout << title;
    for (int i = 0; i < n; i++) cout << " " << arr[i];
    cout << "\n";
}

// ============================================================
// Digit-level stable counting sort
// key = (arr[i] / exp) % base   (for non-negative values)
// ============================================================
void countingByDigit(int arr[], int n, long long exp, int base) {
    int* output = new int[n];
    int* count = new int[base]();

    for (int i = 0; i < n; i++) {
        int digit = (int)((arr[i] / exp) % base);
        count[digit]++;
    }
    for (int i = 1; i < base; i++)
        count[i] += count[i - 1];

    // right-to-left for stability
    for (int i = n - 1; i >= 0; i--) {
        int digit = (int)((arr[i] / exp) % base);
        output[--count[digit]] = arr[i];
    }
    for (int i = 0; i < n; i++)
        arr[i] = output[i];

    delete[] output;
    delete[] count;
}

// ============================================================
// Base-10 LSD Radix Sort (non-negative integers only)
// ============================================================
void radixSortBase10(int arr[], int n, bool verbose = false) {
    if (n <= 1) return;

    int maxVal = arr[0];
    for (int i = 1; i < n; i++)
        if (arr[i] > maxVal) maxVal = arr[i];

    int pass = 0;
    for (long long exp = 1; maxVal / exp > 0; exp *= 10) {
        countingByDigit(arr, n, exp, 10);
        pass++;
        if (verbose) {
            cout << "  After pass " << pass << " (exp=" << exp << "):";
            printArray(arr, n, "");
        }
    }
}

// ============================================================
// Radix sort that also handles negative numbers (base 10)
// Split -> sort absolutes of negatives -> reverse -> restore sign
// ============================================================
void radixSortWithNegatives(int arr[], int n) {
    if (n <= 1) return;

    // Count negatives / non-negatives
    int negCount = 0;
    for (int i = 0; i < n; i++)
        if (arr[i] < 0) negCount++;

    int* neg = new int[negCount];
    int* pos = new int[n - negCount];
    int ni = 0, pi = 0;
    for (int i = 0; i < n; i++) {
        if (arr[i] < 0) neg[ni++] = -arr[i];   // store absolute value
        else            pos[pi++] = arr[i];
    }

    // Sort both groups
    radixSortBase10(neg, negCount);
    radixSortBase10(pos, n - negCount);

    // Reverse the sorted absolute negatives and restore the minus sign
    int idx = 0;
    for (int i = negCount - 1; i >= 0; i--)
        arr[idx++] = -neg[i];
    for (int i = 0; i < n - negCount; i++)
        arr[idx++] = pos[i];

    delete[] neg;
    delete[] pos;
}

// ============================================================
// Base-256 (byte) LSD Radix Sort – works on signed ints by
// treating them as unsigned and flipping the sign bit.
// Exactly 4 passes.
// ============================================================
void countingByByte(unsigned int arr[], int n, int shift) {
    unsigned int* output = new unsigned int[n];
    int count[256] = { 0 };

    for (int i = 0; i < n; i++) {
        int digit = (arr[i] >> shift) & 0xFF;
        count[digit]++;
    }
    for (int i = 1; i < 256; i++)
        count[i] += count[i - 1];

    for (int i = n - 1; i >= 0; i--) {
        int digit = (arr[i] >> shift) & 0xFF;
        output[--count[digit]] = arr[i];
    }
    for (int i = 0; i < n; i++)
        arr[i] = output[i];

    delete[] output;
}

void radixSortBase256(int arr[], int n) {
    if (n <= 1) return;

    // Flip sign bit so that signed order becomes unsigned order
    unsigned int* u = reinterpret_cast<unsigned int*>(arr);
    for (int i = 0; i < n; i++)
        u[i] ^= 0x80000000u;

    // Four passes: least-significant byte first
    for (int shift = 0; shift < 32; shift += 8)
        countingByByte(u, n, shift);

    // Flip the sign bit back
    for (int i = 0; i < n; i++)
        u[i] ^= 0x80000000u;
}

// ============================================================
// Quick Sort (for comparison) – classic Lomuto partition
// ============================================================
int partition(int arr[], int low, int high) {
    int pivot = arr[high];
    int i = low - 1;
    for (int j = low; j < high; j++) {
        if (arr[j] <= pivot) {
            i++;
            swap(arr[i], arr[j]);
        }
    }
    swap(arr[i + 1], arr[high]);
    return i + 1;
}

void quickSort(int arr[], int low, int high) {
    if (low < high) {
        int p = partition(arr, low, high);
        quickSort(arr, low, p - 1);
        quickSort(arr, p + 1, high);
    }
}

// ============================================================
// Date structure and multi-key LSD sort
// ============================================================
struct Date {
    int d, m, y;          // day, month, year
};

void printDates(const Date arr[], int n, const char* title) {
    cout << title << "\n";
    for (int i = 0; i < n; i++)
        cout << "  " << (arr[i].d < 10 ? "0" : "") << arr[i].d << "/"
        << (arr[i].m < 10 ? "0" : "") << arr[i].m << "/"
        << arr[i].y << "\n";
    cout << "\n";
}

// Stable counting sort on one field of Date (0=day, 1=month, 2=year)
void countingSortDateField(Date arr[], int n, int field) {
    // Determine range for the chosen field
    int minV = INT_MAX, maxV = INT_MIN;
    for (int i = 0; i < n; i++) {
        int v = (field == 0 ? arr[i].d : (field == 1 ? arr[i].m : arr[i].y));
        if (v < minV) minV = v;
        if (v > maxV) maxV = v;
    }
    int k = maxV - minV + 1;
    int* count = new int[k]();
    Date* output = new Date[n];

    for (int i = 0; i < n; i++) {
        int v = (field == 0 ? arr[i].d : (field == 1 ? arr[i].m : arr[i].y));
        count[v - minV]++;
    }
    for (int i = 1; i < k; i++)
        count[i] += count[i - 1];

    // right-to-left for stability
    for (int i = n - 1; i >= 0; i--) {
        int v = (field == 0 ? arr[i].d : (field == 1 ? arr[i].m : arr[i].y));
        output[--count[v - minV]] = arr[i];
    }
    for (int i = 0; i < n; i++)
        arr[i] = output[i];

    delete[] count;
    delete[] output;
}

// LSD order: day -> month -> year
void radixSortDates(Date arr[], int n) {
    countingSortDateField(arr, n, 0);   // day
    countingSortDateField(arr, n, 1);   // month
    countingSortDateField(arr, n, 2);   // year
}

bool datesSorted(const Date arr[], int n) {
    for (int i = 1; i < n; i++) {
        if (arr[i].y < arr[i - 1].y) return false;
        if (arr[i].y == arr[i - 1].y && arr[i].m < arr[i - 1].m) return false;
        if (arr[i].y == arr[i - 1].y && arr[i].m == arr[i - 1].m &&
            arr[i].d < arr[i - 1].d) return false;
    }
    return true;
}

// ============================================================
// Benchmark: base-10 vs base-256 vs quicksort on n = 100 000
// ============================================================
void benchmark() {
    const int N = 100000;
    cout << "========== BENCHMARK (n = " << N << ") ==========\n\n";

    int* original = new int[N];
    srand(12345);
    for (int i = 0; i < N; i++)
        original[i] = (rand() % 2000001) - 1000000;   // -1e6 .. 1e6

    int* a = new int[N];
    int* b = new int[N];
    int* c = new int[N];
    memcpy(a, original, N * sizeof(int));
    memcpy(b, original, N * sizeof(int));
    memcpy(c, original, N * sizeof(int));

    // Base-10 (with negatives)
    clock_t t0 = clock();
    radixSortWithNegatives(a, N);
    clock_t t1 = clock();
    double ms10 = 1000.0 * (t1 - t0) / CLOCKS_PER_SEC;
    bool ok10 = isSorted(a, N);

    // Base-256
    t0 = clock();
    radixSortBase256(b, N);
    t1 = clock();
    double ms256 = 1000.0 * (t1 - t0) / CLOCKS_PER_SEC;
    bool ok256 = isSorted(b, N);

    // Quick sort
    t0 = clock();
    quickSort(c, 0, N - 1);
    t1 = clock();
    double msQ = 1000.0 * (t1 - t0) / CLOCKS_PER_SEC;
    bool okQ = isSorted(c, N);

    cout << "Algorithm          Passes   Time (ms)   Sorted?\n";
    cout << "------------------------------------------------\n";
    cout << "Radix base-10      ~6-7     " << ms10 << "       " << (ok10 ? "PASS" : "FAIL") << "\n";
    cout << "Radix base-256     4        " << ms256 << "       " << (ok256 ? "PASS" : "FAIL") << "\n";
    cout << "Quick sort         -        " << msQ << "       " << (okQ ? "PASS" : "FAIL") << "\n\n";

    delete[] original; delete[] a; delete[] b; delete[] c;
}

// ============================================================
int main() {

    // ---------- 1. Base-10 on non-negatives (pass-by-pass) ----------
    cout << "----- Base-10 Radix Sort (non-negative, pass-by-pass) -----\n";
    int sample[] = { 170, 45, 75, 90, 802, 24, 2, 66 };
    int n = sizeof(sample) / sizeof(sample[0]);
    printArray(sample, n, "Input: ");
    radixSortBase10(sample, n, true);
    printArray(sample, n, "Final: ");
    cout << "isSorted? " << (isSorted(sample, n) ? "PASS" : "FAIL") << "\n\n";

    // ---------- 2. Negative-number test ----------
    cout << "----- Negative-number test -----\n";
    int mixed[] = { 170, -45, 75, -90, 802, 24, -2, 66, 0 };
    int nm = sizeof(mixed) / sizeof(mixed[0]);
    printArray(mixed, nm, "Input:  ");
    radixSortWithNegatives(mixed, nm);
    printArray(mixed, nm, "Sorted: ");
    cout << "isSorted? " << (isSorted(mixed, nm) ? "PASS" : "FAIL") << "\n\n";

    // ---------- 3. Base-256 (including negatives) ----------
    cout << "----- Base-256 Radix Sort -----\n";
    int mixed2[] = { 170, -45, 75, -90, 802, 24, -2, 66, 0, -1000, 999 };
    int n2 = sizeof(mixed2) / sizeof(mixed2[0]);
    printArray(mixed2, n2, "Input:  ");
    radixSortBase256(mixed2, n2);
    printArray(mixed2, n2, "Sorted: ");
    cout << "isSorted? " << (isSorted(mixed2, n2) ? "PASS" : "FAIL") << "\n\n";

    // ---------- 4. Date sorting ----------
    cout << "----- Multi-key Date Sort (LSD: day -> month -> year) -----\n";
    Date dates[] = {
        {15, 3, 2022}, {1, 1, 2020}, {31,12,2021}, {15, 3, 2021},
        {7,  7, 2020}, {22, 6, 2023}, {1, 1, 2021}, {9,  9, 2022},
        {15, 3, 2020}, {28, 2, 2021}, {10,10,2020}, {5,  5, 2023},
        {20, 8, 2021}, {3,  3, 2022}, {12,12,2020}
    };
    int nd = sizeof(dates) / sizeof(dates[0]);
    printDates(dates, nd, "INPUT dates:");
    radixSortDates(dates, nd);
    printDates(dates, nd, "SORTED dates:");
    cout << "datesSorted? " << (datesSorted(dates, nd) ? "PASS" : "FAIL") << "\n\n";

    // ---------- 5. Benchmark ----------
    benchmark();
    return 0;
}
