#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace std;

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
    long long swaps = 0;
    long long pivots = 0;
};

struct RankingResult {
    vector<RecommendationItem> items;
    SortMetrics metrics;
    double executionTimeMs = 0.0;
};

const vector<string> CATEGORIES = {
    "Product", "Video", "Article", "Course", "Advertisement"
};

double calcScore(const RecommendationItem& item) {
    return (item.clicks * 0.25)
         + (item.rating * 20 * 0.30)
         + (item.viewTime * 0.20)
         + (item.saveCount * 0.15)
         + (item.categoryMatch * 10 * 0.10);
}

void calculateAllScores(vector<RecommendationItem>& items) {
    for (auto& item : items) {
        item.score = calcScore(item);
    }
}

bool higherRank(const RecommendationItem& left,
                const RecommendationItem& right) {
    if (left.score != right.score) return left.score > right.score;
    if (left.rating != right.rating) return left.rating > right.rating;
    return left.clicks > right.clicks;
}

int randomizedPartition(vector<RecommendationItem>& items, int low, int high,
                        SortMetrics& metrics, mt19937& rng) {
    uniform_int_distribution<int> pivotDistribution(low, high);
    int pivotIndex = pivotDistribution(rng);
    metrics.pivots++;

    swap(items[pivotIndex], items[high]);
    metrics.swaps++;

    const RecommendationItem pivot = items[high];
    int boundary = low - 1;

    for (int scan = low; scan < high; scan++) {
        metrics.comparisons++;
        if (higherRank(items[scan], pivot)) {
            boundary++;
            swap(items[boundary], items[scan]);
            metrics.swaps++;
        }
    }

    swap(items[boundary + 1], items[high]);
    metrics.swaps++;
    return boundary + 1;
}

void randomizedQuickSort(vector<RecommendationItem>& items, int low, int high,
                         SortMetrics& metrics, mt19937& rng) {
    if (low >= high) return;

    int pivotPosition = randomizedPartition(items, low, high, metrics, rng);
    randomizedQuickSort(items, low, pivotPosition - 1, metrics, rng);
    randomizedQuickSort(items, pivotPosition + 1, high, metrics, rng);
}

RankingResult rankRecommendations(vector<RecommendationItem> items,
                                  mt19937& rng) {
    calculateAllScores(items);
    RankingResult result;
    result.items = std::move(items);

    auto start = chrono::high_resolution_clock::now();
    if (!result.items.empty()) {
        randomizedQuickSort(result.items, 0,
                            static_cast<int>(result.items.size()) - 1,
                            result.metrics, rng);
    }
    auto end = chrono::high_resolution_clock::now();
    result.executionTimeMs =
        chrono::duration<double, milli>(end - start).count();
    return result;
}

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

string chooseCategory(bool allowAll = false) {
    cout << "\nCategories\n";
    if (allowAll) cout << "0. All categories\n";
    for (size_t index = 0; index < CATEGORIES.size(); index++) {
        cout << index + 1 << ". " << CATEGORIES[index] << "\n";
    }

    int minimum = allowAll ? 0 : 1;
    int choice = readNumber<int>("Choose category: ", minimum,
                                 static_cast<int>(CATEGORIES.size()));
    return choice == 0 ? "All" : CATEGORIES[choice - 1];
}

string fitText(const string& text, size_t width) {
    if (text.size() <= width) return text;
    if (width <= 3) return text.substr(0, width);
    return text.substr(0, width - 3) + "...";
}

vector<RecommendationItem> sampleDataset() {
    vector<RecommendationItem> items = {
        {101, "Gaming Laptop", "Product", 180, 4.8, 90, 35, 1, 0},
        {102, "DSA Tutorial Video", "Video", 150, 4.7, 120, 42, 1, 0},
        {103, "AI Article", "Article", 90, 4.2, 70, 15, 1, 0},
        {104, "Web Development Course", "Course", 130, 4.6, 100, 28, 1, 0},
        {105, "Phone Advertisement", "Advertisement", 80, 3.9, 45, 10, 0, 0},
        {106, "C++ DSA Masterclass", "Course", 170, 4.9, 140, 38, 1, 0},
        {107, "Sorting Algorithms Guide", "Article", 118, 4.5, 95, 22, 1, 0},
        {108, "Quick Sort Animation", "Video", 135, 4.4, 130, 30, 1, 0}
    };
    calculateAllScores(items);
    return items;
}

vector<RecommendationItem> generateDataset(int count, mt19937& rng) {
    const vector<vector<string>> titles = {
        {"Gaming Laptop", "Mechanical Keyboard", "Smart Watch", "4K Monitor"},
        {"DSA Tutorial", "Quick Sort Animation", "Graph Traversal", "System Design"},
        {"AI Article", "Algorithms Guide", "Cloud Notes", "Security Checklist"},
        {"Web Development Course", "C++ Masterclass", "Database Course", "ML Basics"},
        {"Phone Advertisement", "Laptop Offer", "Bootcamp Ad", "Book Sale"}
    };

    uniform_int_distribution<int> categoryDistribution(
        0, static_cast<int>(CATEGORIES.size()) - 1);
    uniform_int_distribution<int> clicksDistribution(10, 1000);
    uniform_real_distribution<double> ratingDistribution(2.5, 5.0);
    uniform_int_distribution<int> viewDistribution(10, 600);
    uniform_int_distribution<int> saveDistribution(0, 200);
    bernoulli_distribution matchDistribution(0.72);

    vector<RecommendationItem> items;
    items.reserve(count);

    for (int index = 0; index < count; index++) {
        int categoryIndex = categoryDistribution(rng);
        const auto& categoryTitles = titles[categoryIndex];
        string title = categoryTitles[index % categoryTitles.size()]
                     + " " + to_string(index + 1);

        RecommendationItem item = {
            1001 + index,
            title,
            CATEGORIES[categoryIndex],
            clicksDistribution(rng),
            round(ratingDistribution(rng) * 10.0) / 10.0,
            viewDistribution(rng),
            saveDistribution(rng),
            matchDistribution(rng) ? 1 : 0,
            0.0
        };
        item.score = calcScore(item);
        items.push_back(item);
    }
    return items;
}

int nextItemId(const vector<RecommendationItem>& items) {
    int largestId = 100;
    for (const auto& item : items) {
        largestId = max(largestId, item.itemId);
    }
    return largestId + 1;
}

RecommendationItem readManualItem(const vector<RecommendationItem>& items) {
    RecommendationItem item;
    item.itemId = nextItemId(items);
    item.title = readText("Title: ");
    item.category = chooseCategory();
    item.clicks = readNumber<int>("Clicks (0-100000): ", 0, 100000);
    item.rating = readNumber<double>("Rating (0-5): ", 0.0, 5.0);
    item.viewTime = readNumber<int>("View time in seconds (0-100000): ",
                                    0, 100000);
    item.saveCount = readNumber<int>("Save count (0-100000): ", 0, 100000);
    item.categoryMatch = readNumber<int>("Category match (0 or 1): ", 0, 1);
    item.score = calcScore(item);
    return item;
}

void printDataset(const vector<RecommendationItem>& items) {
    if (items.empty()) {
        cout << "\nDataset is empty. Load, generate, or add items first.\n";
        return;
    }

    cout << "\nCURRENT DATASET (" << items.size() << " items)\n";
    cout << left << setw(7) << "ID"
         << setw(27) << "Title"
         << setw(16) << "Category"
         << right << setw(9) << "Clicks"
         << setw(9) << "Rating"
         << setw(9) << "View"
         << setw(9) << "Saves"
         << setw(8) << "Match"
         << setw(11) << "Score" << "\n";
    cout << string(105, '-') << "\n";

    for (const auto& item : items) {
        cout << left << setw(7) << item.itemId
             << setw(27) << fitText(item.title, 25)
             << setw(16) << fitText(item.category, 14)
             << right << setw(9) << item.clicks
             << setw(9) << fixed << setprecision(1) << item.rating
             << setw(9) << item.viewTime
             << setw(9) << item.saveCount
             << setw(8) << item.categoryMatch
             << setw(11) << fixed << setprecision(2) << item.score << "\n";
    }
}

void printScoreBreakdown(const vector<RecommendationItem>& items) {
    if (items.empty()) {
        cout << "\nDataset is empty.\n";
        return;
    }

    cout << "\nSCORE BREAKDOWN\n";
    cout << "Formula: clicks*0.25 + rating*20*0.30 + viewTime*0.20"
            " + saves*0.15 + match*10*0.10\n\n";
    cout << left << setw(7) << "ID"
         << setw(27) << "Title"
         << right << setw(11) << "Clicks"
         << setw(11) << "Rating"
         << setw(11) << "View"
         << setw(11) << "Saves"
         << setw(11) << "Match"
         << setw(11) << "Total" << "\n";
    cout << string(100, '-') << "\n";

    for (const auto& item : items) {
        cout << left << setw(7) << item.itemId
             << setw(27) << fitText(item.title, 25)
             << right << fixed << setprecision(2)
             << setw(11) << item.clicks * 0.25
             << setw(11) << item.rating * 20 * 0.30
             << setw(11) << item.viewTime * 0.20
             << setw(11) << item.saveCount * 0.15
             << setw(11) << item.categoryMatch * 10 * 0.10
             << setw(11) << item.score << "\n";
    }
}

vector<RecommendationItem> filterByCategory(
    const vector<RecommendationItem>& items, const string& category) {
    if (category == "All") return items;

    vector<RecommendationItem> filtered;
    for (const auto& item : items) {
        if (item.category == category) filtered.push_back(item);
    }
    return filtered;
}

void printRanking(const RankingResult& result, size_t topN) {
    if (result.items.empty()) {
        cout << "\nNo items match the selected category.\n";
        return;
    }

    topN = min(topN, result.items.size());
    cout << "\nRANKED RECOMMENDATIONS\n";
    cout << left << setw(7) << "Rank"
         << setw(8) << "ID"
         << setw(30) << "Title"
         << setw(17) << "Category"
         << right << setw(11) << "Score" << "\n";
    cout << string(73, '-') << "\n";

    for (size_t index = 0; index < topN; index++) {
        const auto& item = result.items[index];
        cout << left << setw(7) << index + 1
             << setw(8) << item.itemId
             << setw(30) << fitText(item.title, 28)
             << setw(17) << fitText(item.category, 15)
             << right << fixed << setprecision(2) << setw(11) << item.score
             << "\n";
    }
}

void printMetrics(const RankingResult& result) {
    if (result.items.empty()) {
        cout << "\nNo ranking metrics are available. Run ranking first.\n";
        return;
    }

    cout << "\nPERFORMANCE METRICS\n";
    cout << "Dataset size      : " << result.items.size() << "\n";
    cout << "Algorithm         : Randomized Quick Sort\n";
    cout << "Execution time    : " << fixed << setprecision(6)
         << result.executionTimeMs << " ms\n";
    cout << "Comparisons       : " << result.metrics.comparisons << "\n";
    cout << "Swaps             : " << result.metrics.swaps << "\n";
    cout << "Pivot selections  : " << result.metrics.pivots << "\n";
    cout << "Average complexity: O(n log n)\n";
    cout << "Worst complexity  : O(n^2)\n";
    cout << "Average stack     : O(log n)\n";
}

void printHeader() {
    cout << "\n============================================================\n";
    cout << " REAL-TIME RECOMMENDATION ENGINE RANKING SYSTEM\n";
    cout << " Algorithm: Randomized Quick Sort | DSA Case Study 157\n";
    cout << "============================================================\n";
}

void printMenu(size_t datasetSize) {
    cout << "\nDataset size: " << datasetSize << "\n";
    cout << "1. Load sample dataset\n";
    cout << "2. Generate random dataset\n";
    cout << "3. Add item manually\n";
    cout << "4. View current dataset\n";
    cout << "5. Recalculate scores and show breakdown\n";
    cout << "6. Rank recommendations\n";
    cout << "7. Show last performance metrics\n";
    cout << "8. Reset dataset\n";
    cout << "0. Exit\n";
}

int main() {
    random_device seed;
    mt19937 rng(seed());
    vector<RecommendationItem> items = sampleDataset();
    RankingResult lastRanking;

    printHeader();
    cout << "Sample dataset loaded. Use the menu to begin.\n";

    while (true) {
        printMenu(items.size());
        int choice = readNumber<int>("Choose an option: ", 0, 8);

        if (choice == 0) {
            cout << "\nThank you for using RecRank. Goodbye!\n";
            break;
        }

        switch (choice) {
            case 1: {
                items = sampleDataset();
                lastRanking = RankingResult{};
                cout << "\nSample dataset loaded successfully.\n";
                break;
            }
            case 2: {
                int count = readNumber<int>("Number of items (1-5000): ",
                                            1, 5000);
                items = generateDataset(count, rng);
                lastRanking = RankingResult{};
                cout << "\nGenerated " << count << " random items.\n";
                break;
            }
            case 3: {
                cout << "\nADD RECOMMENDATION ITEM\n";
                items.push_back(readManualItem(items));
                lastRanking = RankingResult{};
                cout << "\nItem added with ID " << items.back().itemId
                     << " and score " << fixed << setprecision(2)
                     << items.back().score << ".\n";
                break;
            }
            case 4: {
                printDataset(items);
                break;
            }
            case 5: {
                calculateAllScores(items);
                printScoreBreakdown(items);
                lastRanking = RankingResult{};
                break;
            }
            case 6: {
                if (items.empty()) {
                    cout << "\nDataset is empty. Load, generate, or add items first.\n";
                    break;
                }

                string category = chooseCategory(true);
                vector<RecommendationItem> selected =
                    filterByCategory(items, category);
                if (selected.empty()) {
                    cout << "\nNo items found in category: " << category << "\n";
                    break;
                }

                int maximum = static_cast<int>(selected.size());
                int requested = readNumber<int>(
                    "Top-N results (0 for all): ", 0, maximum);
                size_t topN = requested == 0 ? selected.size()
                                             : static_cast<size_t>(requested);

                lastRanking = rankRecommendations(selected, rng);
                printRanking(lastRanking, topN);
                printMetrics(lastRanking);
                break;
            }
            case 7: {
                printMetrics(lastRanking);
                break;
            }
            case 8: {
                items.clear();
                lastRanking = RankingResult{};
                cout << "\nDataset and metrics reset.\n";
                break;
            }
        }
    }

    return 0;
}
