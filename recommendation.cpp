#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

using namespace std;

const int MAX_ITEMS = 5000;
const int CATEGORY_COUNT = 5;

struct RecommendationItem {
    int itemId;
    string title;
    string category;
    int clicks;
    double rating;
    int viewTime;
    int saveCount;
    int categoryMatch;
    double score;
};

struct SortMetrics {
    long long comparisons = 0;
    long long swapsOrMoves = 0;
    long long pivots = 0;
    long long recursiveCalls = 0;
    double executionTimeMs = 0.0;
};

struct BenchmarkResult {
    string algorithm;
    SortMetrics metrics;
};

const string CATEGORIES[CATEGORY_COUNT] = {
    "Product", "Video", "Article", "Course", "Advertisement"
};

// Global working arrays avoid large stack allocations during comparisons.
RecommendationItem rankedItems[MAX_ITEMS];
RecommendationItem benchmarkItems[MAX_ITEMS];
RecommendationItem mergeBuffer[MAX_ITEMS];

double calculateScore(const RecommendationItem& item) {
    return (item.clicks * 0.25)
         + (item.rating * 20 * 0.30)
         + (item.viewTime * 0.20)
         + (item.saveCount * 0.15)
         + (item.categoryMatch * 10 * 0.10);
}

void calculateAllScores(RecommendationItem items[], int size) {
    for (int index = 0; index < size; index++) {
        items[index].score = calculateScore(items[index]);
    }
}

bool comesBefore(const RecommendationItem& left,
                 const RecommendationItem& right) {
    if (left.score != right.score) return left.score > right.score;
    if (left.rating != right.rating) return left.rating > right.rating;
    return left.clicks > right.clicks;
}

void copyArray(const RecommendationItem source[],
               RecommendationItem destination[], int size) {
    for (int index = 0; index < size; index++) {
        destination[index] = source[index];
    }
}

// ------------------------- Searching Algorithms -------------------------

int linearSearchById(const RecommendationItem items[], int size, int itemId,
                     long long& comparisons) {
    comparisons = 0;
    for (int index = 0; index < size; index++) {
        comparisons++;
        if (items[index].itemId == itemId) return index;
    }
    return -1;
}

int binarySearchByScore(const RecommendationItem items[], int size,
                        double targetScore, long long& comparisons) {
    int low = 0;
    int high = size - 1;
    comparisons = 0;

    while (low <= high) {
        int middle = low + (high - low) / 2;
        comparisons++;

        if (fabs(items[middle].score - targetScore) < 0.005) {
            return middle;
        }

        // Scores are stored in descending order.
        if (items[middle].score > targetScore) {
            low = middle + 1;
        } else {
            high = middle - 1;
        }
    }
    return -1;
}

// -------------------------- Sorting Algorithms --------------------------

void bubbleSort(RecommendationItem items[], int size, SortMetrics& metrics) {
    for (int pass = 0; pass < size - 1; pass++) {
        bool swapped = false;
        for (int index = 0; index < size - pass - 1; index++) {
            metrics.comparisons++;
            if (comesBefore(items[index + 1], items[index])) {
                swap(items[index], items[index + 1]);
                metrics.swapsOrMoves++;
                swapped = true;
            }
        }
        if (!swapped) break;
    }
}

void selectionSort(RecommendationItem items[], int size,
                   SortMetrics& metrics) {
    for (int start = 0; start < size - 1; start++) {
        int best = start;
        for (int scan = start + 1; scan < size; scan++) {
            metrics.comparisons++;
            if (comesBefore(items[scan], items[best])) best = scan;
        }
        if (best != start) {
            swap(items[start], items[best]);
            metrics.swapsOrMoves++;
        }
    }
}

void insertionSort(RecommendationItem items[], int size,
                   SortMetrics& metrics) {
    for (int index = 1; index < size; index++) {
        RecommendationItem key = items[index];
        int scan = index - 1;

        while (scan >= 0) {
            metrics.comparisons++;
            if (!comesBefore(key, items[scan])) break;
            items[scan + 1] = items[scan];
            metrics.swapsOrMoves++;
            scan--;
        }
        items[scan + 1] = key;
        metrics.swapsOrMoves++;
    }
}

void mergeRanges(RecommendationItem items[], int low, int middle, int high,
                 SortMetrics& metrics) {
    int left = low;
    int right = middle + 1;
    int output = low;

    while (left <= middle && right <= high) {
        metrics.comparisons++;
        if (comesBefore(items[left], items[right])) {
            mergeBuffer[output++] = items[left++];
        } else {
            mergeBuffer[output++] = items[right++];
        }
        metrics.swapsOrMoves++;
    }

    while (left <= middle) {
        mergeBuffer[output++] = items[left++];
        metrics.swapsOrMoves++;
    }
    while (right <= high) {
        mergeBuffer[output++] = items[right++];
        metrics.swapsOrMoves++;
    }

    for (int index = low; index <= high; index++) {
        items[index] = mergeBuffer[index];
        metrics.swapsOrMoves++;
    }
}

void mergeSortRecursive(RecommendationItem items[], int low, int high,
                        SortMetrics& metrics) {
    if (low >= high) return;
    metrics.recursiveCalls++;

    int middle = low + (high - low) / 2;
    mergeSortRecursive(items, low, middle, metrics);
    mergeSortRecursive(items, middle + 1, high, metrics);
    mergeRanges(items, low, middle, high, metrics);
}

void mergeSort(RecommendationItem items[], int size, SortMetrics& metrics) {
    if (size > 0) mergeSortRecursive(items, 0, size - 1, metrics);
}

int randomizedPartition(RecommendationItem items[], int low, int high,
                        SortMetrics& metrics) {
    int pivotIndex = low + rand() % (high - low + 1);
    metrics.pivots++;

    swap(items[pivotIndex], items[high]);
    metrics.swapsOrMoves++;

    RecommendationItem pivot = items[high];
    int boundary = low - 1;

    for (int scan = low; scan < high; scan++) {
        metrics.comparisons++;
        if (comesBefore(items[scan], pivot)) {
            boundary++;
            swap(items[boundary], items[scan]);
            metrics.swapsOrMoves++;
        }
    }

    swap(items[boundary + 1], items[high]);
    metrics.swapsOrMoves++;
    return boundary + 1;
}

void randomizedQuickSortRecursive(RecommendationItem items[], int low,
                                  int high, SortMetrics& metrics) {
    if (low >= high) return;
    metrics.recursiveCalls++;

    int pivotPosition = randomizedPartition(items, low, high, metrics);
    randomizedQuickSortRecursive(items, low, pivotPosition - 1, metrics);
    randomizedQuickSortRecursive(items, pivotPosition + 1, high, metrics);
}

void randomizedQuickSort(RecommendationItem items[], int size,
                         SortMetrics& metrics) {
    if (size > 0) randomizedQuickSortRecursive(items, 0, size - 1, metrics);
}

typedef void (*SortFunction)(RecommendationItem[], int, SortMetrics&);

BenchmarkResult runSortBenchmark(const string& name, SortFunction algorithm,
                                 const RecommendationItem source[], int size) {
    copyArray(source, benchmarkItems, size);
    SortMetrics metrics;

    auto start = chrono::high_resolution_clock::now();
    algorithm(benchmarkItems, size, metrics);
    auto end = chrono::high_resolution_clock::now();

    metrics.executionTimeMs =
        chrono::duration<double, milli>(end - start).count();
    return {name, metrics};
}

// ---------------------------- Input Helpers -----------------------------

template <typename T>
T readNumber(const string& prompt, T minimum, T maximum) {
    while (true) {
        cout << prompt;
        string line;
        getline(cin, line);

        stringstream input(line);
        T value;
        char extra;
        if ((input >> value) && !(input >> extra)
            && value >= minimum && value <= maximum) {
            return value;
        }
        cout << "Invalid input. Enter a value from " << minimum
             << " to " << maximum << ".\n";
    }
}

string readText(const string& prompt) {
    while (true) {
        cout << prompt;
        string value;
        getline(cin, value);
        if (!value.empty()) return value;
        cout << "Input cannot be empty.\n";
    }
}

int chooseCategory(bool allowAll) {
    cout << "\nCategories\n";
    if (allowAll) cout << "0. All categories\n";
    for (int index = 0; index < CATEGORY_COUNT; index++) {
        cout << index + 1 << ". " << CATEGORIES[index] << "\n";
    }
    int minimum = allowAll ? 0 : 1;
    int choice = readNumber<int>("Choose category: ", minimum,
                                 CATEGORY_COUNT);
    return choice == 0 ? -1 : choice - 1;
}

string fitText(const string& text, size_t width) {
    if (text.size() <= width) return text;
    return text.substr(0, width - 3) + "...";
}

// ---------------------------- Array Operations --------------------------

void loadSampleDataset(RecommendationItem items[], int& size) {
    RecommendationItem samples[] = {
        {101, "Gaming Laptop", "Product", 180, 4.8, 90, 35, 1, 0},
        {102, "DSA Tutorial Video", "Video", 150, 4.7, 120, 42, 1, 0},
        {103, "AI Article", "Article", 90, 4.2, 70, 15, 1, 0},
        {104, "Web Development Course", "Course", 130, 4.6, 100, 28, 1, 0},
        {105, "Phone Advertisement", "Advertisement", 80, 3.9, 45, 10, 0, 0},
        {106, "C++ DSA Masterclass", "Course", 170, 4.9, 140, 38, 1, 0},
        {107, "Sorting Algorithms Guide", "Article", 118, 4.5, 95, 22, 1, 0},
        {108, "Quick Sort Animation", "Video", 135, 4.4, 130, 30, 1, 0}
    };
    size = static_cast<int>(sizeof(samples) / sizeof(samples[0]));
    copyArray(samples, items, size);
    calculateAllScores(items, size);
}

void generateRandomDataset(RecommendationItem items[], int& size, int count) {
    const string titles[CATEGORY_COUNT][4] = {
        {"Gaming Laptop", "Mechanical Keyboard", "Smart Watch", "4K Monitor"},
        {"DSA Tutorial", "Quick Sort Animation", "Graph Traversal", "System Design"},
        {"AI Article", "Algorithms Guide", "Cloud Notes", "Security Checklist"},
        {"Web Development Course", "C++ Masterclass", "Database Course", "ML Basics"},
        {"Phone Advertisement", "Laptop Offer", "Bootcamp Ad", "Book Sale"}
    };

    size = count;
    for (int index = 0; index < size; index++) {
        int categoryIndex = rand() % CATEGORY_COUNT;
        items[index] = {
            1001 + index,
            titles[categoryIndex][index % 4] + " " + to_string(index + 1),
            CATEGORIES[categoryIndex],
            10 + rand() % 991,
            2.5 + (rand() % 26) / 10.0,
            10 + rand() % 591,
            rand() % 201,
            rand() % 100 < 72 ? 1 : 0,
            0.0
        };
        items[index].score = calculateScore(items[index]);
    }
}

int nextItemId(const RecommendationItem items[], int size) {
    int largestId = 100;
    for (int index = 0; index < size; index++) {
        largestId = max(largestId, items[index].itemId);
    }
    return largestId + 1;
}

bool insertItemAtEnd(RecommendationItem items[], int& size) {
    if (size >= MAX_ITEMS) {
        cout << "Dataset is full. Maximum capacity is " << MAX_ITEMS << ".\n";
        return false;
    }

    RecommendationItem item;
    item.itemId = nextItemId(items, size);
    item.title = readText("Title: ");
    int categoryIndex = chooseCategory(false);
    item.category = CATEGORIES[categoryIndex];
    item.clicks = readNumber<int>("Clicks (0-100000): ", 0, 100000);
    item.rating = readNumber<double>("Rating (0-5): ", 0.0, 5.0);
    item.viewTime = readNumber<int>("View time in seconds: ", 0, 100000);
    item.saveCount = readNumber<int>("Save count: ", 0, 100000);
    item.categoryMatch = readNumber<int>("Category match (0 or 1): ", 0, 1);
    item.score = calculateScore(item);

    items[size] = item;
    size++;
    cout << "Inserted item at array index " << size - 1
         << " with ID " << item.itemId << ".\n";
    return true;
}

bool deleteItemById(RecommendationItem items[], int& size, int itemId) {
    long long comparisons;
    int index = linearSearchById(items, size, itemId, comparisons);
    if (index == -1) {
        cout << "Item ID not found after " << comparisons << " comparisons.\n";
        return false;
    }

    for (int shift = index; shift < size - 1; shift++) {
        items[shift] = items[shift + 1];
    }
    size--;
    cout << "Deleted item. Array elements shifted left: "
         << size - index << ".\n";
    return true;
}

// ----------------------------- Output Views -----------------------------

void printSingleItem(const RecommendationItem& item) {
    cout << "ID             : " << item.itemId << "\n";
    cout << "Title          : " << item.title << "\n";
    cout << "Category       : " << item.category << "\n";
    cout << "Clicks         : " << item.clicks << "\n";
    cout << "Rating         : " << fixed << setprecision(1) << item.rating << "\n";
    cout << "View time      : " << item.viewTime << " seconds\n";
    cout << "Save count     : " << item.saveCount << "\n";
    cout << "Category match : " << item.categoryMatch << "\n";
    cout << "Score          : " << fixed << setprecision(2) << item.score << "\n";
}

void traverseAndPrint(const RecommendationItem items[], int size) {
    if (size == 0) {
        cout << "\nDataset is empty.\n";
        return;
    }

    cout << "\nARRAY TRAVERSAL (" << size << " items)\n";
    cout << left << setw(7) << "Index" << setw(8) << "ID"
         << setw(28) << "Title" << setw(16) << "Category"
         << right << setw(9) << "Clicks" << setw(9) << "Rating"
         << setw(11) << "Score" << "\n";
    cout << string(88, '-') << "\n";

    for (int index = 0; index < size; index++) {
        cout << left << setw(7) << index << setw(8) << items[index].itemId
             << setw(28) << fitText(items[index].title, 26)
             << setw(16) << fitText(items[index].category, 14)
             << right << setw(9) << items[index].clicks
             << setw(9) << fixed << setprecision(1) << items[index].rating
             << setw(11) << fixed << setprecision(2) << items[index].score
             << "\n";
    }
}

void printScoreBreakdown(const RecommendationItem items[], int size) {
    if (size == 0) {
        cout << "\nDataset is empty.\n";
        return;
    }

    cout << "\nSCORE FORMULA\n";
    cout << "clicks*0.25 + rating*20*0.30 + viewTime*0.20"
            " + saves*0.15 + match*10*0.10\n\n";
    cout << left << setw(8) << "ID" << setw(28) << "Title"
         << right << setw(12) << "Score" << "\n";
    cout << string(48, '-') << "\n";
    for (int index = 0; index < size; index++) {
        cout << left << setw(8) << items[index].itemId
             << setw(28) << fitText(items[index].title, 26)
             << right << setw(12) << fixed << setprecision(2)
             << items[index].score << "\n";
    }
}

int filterByCategory(const RecommendationItem source[], int size,
                     RecommendationItem destination[], int categoryIndex) {
    int outputSize = 0;
    for (int index = 0; index < size; index++) {
        if (categoryIndex == -1
            || source[index].category == CATEGORIES[categoryIndex]) {
            destination[outputSize++] = source[index];
        }
    }
    return outputSize;
}

void printRanking(const RecommendationItem items[], int size, int topN) {
    topN = min(topN, size);
    cout << "\nRANKED RECOMMENDATIONS\n";
    cout << left << setw(7) << "Rank" << setw(8) << "ID"
         << setw(30) << "Title" << setw(17) << "Category"
         << right << setw(11) << "Score" << "\n";
    cout << string(73, '-') << "\n";

    for (int index = 0; index < topN; index++) {
        cout << left << setw(7) << index + 1
             << setw(8) << items[index].itemId
             << setw(30) << fitText(items[index].title, 28)
             << setw(17) << fitText(items[index].category, 15)
             << right << setw(11) << fixed << setprecision(2)
             << items[index].score << "\n";
    }
}

void printSortMetrics(const SortMetrics& metrics, int size) {
    cout << "\nRANDOMIZED QUICK SORT ANALYSIS\n";
    cout << "Input size         : " << size << "\n";
    cout << "Comparisons        : " << metrics.comparisons << "\n";
    cout << "Swaps/moves        : " << metrics.swapsOrMoves << "\n";
    cout << "Random pivots      : " << metrics.pivots << "\n";
    cout << "Recursive calls    : " << metrics.recursiveCalls << "\n";
    cout << "Execution time     : " << fixed << setprecision(6)
         << metrics.executionTimeMs << " ms\n";
    cout << "Best/average time  : O(n log n)\n";
    cout << "Worst-case time    : O(n^2)\n";
    cout << "Average stack space: O(log n)\n";
}

void compareSortingAlgorithms(const RecommendationItem items[], int size) {
    if (size == 0) {
        cout << "\nDataset is empty.\n";
        return;
    }

    int testSize = min(size, 1000);
    if (size > testSize) {
        cout << "\nComparison limited to first " << testSize
             << " items because O(n^2) algorithms are included.\n";
    }

    BenchmarkResult results[5] = {
        runSortBenchmark("Bubble Sort", bubbleSort, items, testSize),
        runSortBenchmark("Selection Sort", selectionSort, items, testSize),
        runSortBenchmark("Insertion Sort", insertionSort, items, testSize),
        runSortBenchmark("Merge Sort", mergeSort, items, testSize),
        runSortBenchmark("Randomized Quick Sort", randomizedQuickSort,
                         items, testSize)
    };

    cout << "\nSORTING ALGORITHM COMPARISON\n";
    cout << left << setw(24) << "Algorithm"
         << right << setw(15) << "Comparisons"
         << setw(15) << "Swaps/Moves"
         << setw(14) << "Time (ms)" << "\n";
    cout << string(68, '-') << "\n";
    for (const auto& result : results) {
        cout << left << setw(24) << result.algorithm
             << right << setw(15) << result.metrics.comparisons
             << setw(15) << result.metrics.swapsOrMoves
             << setw(14) << fixed << setprecision(6)
             << result.metrics.executionTimeMs << "\n";
    }

    cout << "\nComplexity summary:\n";
    cout << "Bubble/Selection/Insertion: O(n^2) average and worst\n";
    cout << "Merge Sort                : O(n log n) all cases, O(n) space\n";
    cout << "Quick Sort                : O(n log n) average, O(n^2) worst\n";
}

void printComplexityReference() {
    cout << "\nSYLLABUS COMPLEXITY REFERENCE\n";
    cout << left << setw(30) << "Operation/Algorithm"
         << setw(22) << "Time Complexity" << "Space\n";
    cout << string(67, '-') << "\n";
    cout << setw(30) << "Array traversal" << setw(22) << "O(n)" << "O(1)\n";
    cout << setw(30) << "Array insert at end" << setw(22) << "O(1)" << "O(1)\n";
    cout << setw(30) << "Array deletion + shift" << setw(22) << "O(n)" << "O(1)\n";
    cout << setw(30) << "Linear search" << setw(22) << "O(n)" << "O(1)\n";
    cout << setw(30) << "Binary search" << setw(22) << "O(log n)" << "O(1)\n";
    cout << setw(30) << "Bubble Sort" << setw(22) << "O(n^2)" << "O(1)\n";
    cout << setw(30) << "Selection Sort" << setw(22) << "O(n^2)" << "O(1)\n";
    cout << setw(30) << "Insertion Sort" << setw(22) << "O(n^2)" << "O(1)\n";
    cout << setw(30) << "Merge Sort" << setw(22) << "O(n log n)" << "O(n)\n";
    cout << setw(30) << "Randomized Quick Sort" << setw(22)
         << "O(n log n) average" << "O(log n)\n";
}

void printHeader() {
    cout << "\n============================================================\n";
    cout << " REAL-TIME RECOMMENDATION ENGINE - DSA TERMINAL PROJECT\n";
    cout << " Arrays | Searching | Sorting | Recursion | Complexity\n";
    cout << " Primary ranking algorithm: Randomized Quick Sort\n";
    cout << "============================================================\n";
}

void printMenu(int size) {
    cout << "\nDataset size: " << size << "/" << MAX_ITEMS << "\n";
    cout << "1.  Load sample dataset\n";
    cout << "2.  Generate random dataset\n";
    cout << "3.  Insert item into array\n";
    cout << "4.  Delete item from array\n";
    cout << "5.  Traverse and display array\n";
    cout << "6.  Linear search by item ID\n";
    cout << "7.  Calculate recommendation scores\n";
    cout << "8.  Rank using Randomized Quick Sort\n";
    cout << "9.  Binary search ranked score\n";
    cout << "10. Compare syllabus sorting algorithms\n";
    cout << "11. Show complexity reference\n";
    cout << "12. Show last Quick Sort metrics\n";
    cout << "0.  Exit\n";
}

int main() {
    srand(static_cast<unsigned int>(time(nullptr)));

    RecommendationItem items[MAX_ITEMS];
    int itemCount = 0;
    int rankedCount = 0;
    SortMetrics lastQuickSortMetrics;
    bool hasQuickSortMetrics = false;

    loadSampleDataset(items, itemCount);
    printHeader();
    cout << "Sample array loaded. Choose a syllabus operation.\n";

    while (true) {
        printMenu(itemCount);
        int choice = readNumber<int>("Choose an option: ", 0, 12);

        if (choice == 0) {
            cout << "\nThank you for using the DSA Recommendation Engine.\n";
            break;
        }

        switch (choice) {
            case 1:
                loadSampleDataset(items, itemCount);
                rankedCount = 0;
                hasQuickSortMetrics = false;
                cout << "\nSample dataset loaded.\n";
                break;

            case 2: {
                int count = readNumber<int>("Number of items (1-5000): ",
                                            1, MAX_ITEMS);
                generateRandomDataset(items, itemCount, count);
                rankedCount = 0;
                hasQuickSortMetrics = false;
                cout << "\nGenerated " << count << " array elements.\n";
                break;
            }

            case 3:
                cout << "\nARRAY INSERTION\n";
                if (insertItemAtEnd(items, itemCount)) {
                    rankedCount = 0;
                    hasQuickSortMetrics = false;
                }
                break;

            case 4: {
                if (itemCount == 0) {
                    cout << "\nDataset is empty.\n";
                    break;
                }
                int itemId = readNumber<int>("Item ID to delete: ", 0,
                                             numeric_limits<int>::max());
                if (deleteItemById(items, itemCount, itemId)) {
                    rankedCount = 0;
                    hasQuickSortMetrics = false;
                }
                break;
            }

            case 5:
                traverseAndPrint(items, itemCount);
                break;

            case 6: {
                if (itemCount == 0) {
                    cout << "\nDataset is empty.\n";
                    break;
                }
                int itemId = readNumber<int>("Item ID to find: ", 0,
                                             numeric_limits<int>::max());
                long long comparisons;
                int index = linearSearchById(items, itemCount, itemId,
                                             comparisons);
                if (index == -1) {
                    cout << "Not found after " << comparisons
                         << " comparisons. Complexity: O(n).\n";
                } else {
                    cout << "\nFound at array index " << index << " after "
                         << comparisons << " comparisons.\n";
                    printSingleItem(items[index]);
                }
                break;
            }

            case 7:
                calculateAllScores(items, itemCount);
                printScoreBreakdown(items, itemCount);
                rankedCount = 0;
                hasQuickSortMetrics = false;
                break;

            case 8: {
                if (itemCount == 0) {
                    cout << "\nDataset is empty.\n";
                    break;
                }
                calculateAllScores(items, itemCount);
                int categoryIndex = chooseCategory(true);
                rankedCount = filterByCategory(items, itemCount, rankedItems,
                                               categoryIndex);
                if (rankedCount == 0) {
                    cout << "No items found in that category.\n";
                    break;
                }

                lastQuickSortMetrics = SortMetrics{};
                auto start = chrono::high_resolution_clock::now();
                randomizedQuickSort(rankedItems, rankedCount,
                                    lastQuickSortMetrics);
                auto end = chrono::high_resolution_clock::now();
                lastQuickSortMetrics.executionTimeMs =
                    chrono::duration<double, milli>(end - start).count();
                hasQuickSortMetrics = true;

                int requested = readNumber<int>("Top-N (0 for all): ", 0,
                                                rankedCount);
                int topN = requested == 0 ? rankedCount : requested;
                printRanking(rankedItems, rankedCount, topN);
                printSortMetrics(lastQuickSortMetrics, rankedCount);
                break;
            }

            case 9: {
                if (rankedCount == 0) {
                    cout << "\nRun option 8 first to create a sorted array.\n";
                    break;
                }
                double target = readNumber<double>("Exact score to search: ",
                                                   0.0, 1000000.0);
                long long comparisons;
                int index = binarySearchByScore(rankedItems, rankedCount,
                                                target, comparisons);
                if (index == -1) {
                    cout << "Score not found after " << comparisons
                         << " comparisons. Complexity: O(log n).\n";
                } else {
                    cout << "\nFound at ranked index " << index
                         << " after " << comparisons << " comparisons.\n";
                    printSingleItem(rankedItems[index]);
                }
                break;
            }

            case 10:
                calculateAllScores(items, itemCount);
                compareSortingAlgorithms(items, itemCount);
                break;

            case 11:
                printComplexityReference();
                break;

            case 12:
                if (!hasQuickSortMetrics) {
                    cout << "\nNo metrics available. Run option 8 first.\n";
                } else {
                    printSortMetrics(lastQuickSortMetrics, rankedCount);
                }
                break;
        }
    }

    return 0;
}
