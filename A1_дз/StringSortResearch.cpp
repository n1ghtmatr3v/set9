#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace std;

struct Metrics {
    double timeUs = 0.0;
    long long charComparisons = 0;
};

class StringGenerator {
public:
    static constexpr int MAX_N = 3000;

    explicit StringGenerator(unsigned seed = 2026) : rng(seed) {}

    vector<string> randomArray(int n = MAX_N) {
        vector<string> a;
        a.reserve(n);
        uniform_int_distribution<int> lenDist(10, 200);
        uniform_int_distribution<int> charDist(0, (int)alphabet().size() - 1);

        for (int i = 0; i < n; ++i) {
            string s;
            int len = lenDist(rng);
            s.reserve(len);
            for (int j = 0; j < len; ++j) {
                s += alphabet()[charDist(rng)];
            }
            a.push_back(s);
        }
        return a;
    }

    vector<string> reversedArray(int n = MAX_N) {
        vector<string> a = randomArray(n);
        sort(a.begin(), a.end());
        reverse(a.begin(), a.end());
        return a;
    }

    vector<string> nearlySortedArray(int n = MAX_N) {
        vector<string> a = randomArray(n);
        sort(a.begin(), a.end());
        uniform_int_distribution<int> indexDist(0, n - 1);
        for (int i = 0; i < 90; ++i) {
            swap(a[indexDist(rng)], a[indexDist(rng)]);
        }
        return a;
    }

    vector<string> commonPrefixArray(int n = MAX_N) {
        vector<string> a;
        a.reserve(n);
        uniform_int_distribution<int> lenDist(1, 80);
        uniform_int_distribution<int> charDist(0, (int)alphabet().size() - 1);

        for (int i = 0; i < n; ++i) {
            string s = "COMMON_PREFIX_BLOCK_";
            int len = lenDist(rng);
            for (int j = 0; j < len; ++j) {
                s += alphabet()[charDist(rng)];
            }
            a.push_back(s);
        }
        return a;
    }

private:
    mt19937 rng;

    static const string& alphabet() {
        static const string value =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
            "abcdefghijklmnopqrstuvwxyz"
            "0123456789"
            "!@#%:;^&*()-.";
        return value;
    }
};

class StringSortTester {
public:
    explicit StringSortTester(int repeats = 7) : repeats(repeats) {}

    Metrics testQuickSort(const vector<string>& source) {
        return run(source, [this](vector<string>& a) {
            if (!a.empty()) quickSort(a, 0, (int)a.size() - 1);
        });
    }

    Metrics testMergeSort(const vector<string>& source) {
        return run(source, [this](vector<string>& a) {
            vector<string> tmp(a.size());
            if (!a.empty()) mergeSort(a, tmp, 0, (int)a.size() - 1);
        });
    }

    Metrics testStringQuickSort(const vector<string>& source) {
        return run(source, [this](vector<string>& a) {
            if (!a.empty()) stringQuickSort(a, 0, (int)a.size() - 1, 0);
        });
    }

    Metrics testStringMergeSort(const vector<string>& source) {
        return run(source, [this](vector<string>& a) {
            vector<string> tmp(a.size());
            vector<int> lcp(a.size()), lcpTmp(a.size());
            if (!a.empty()) stringMergeSort(a, tmp, lcp, lcpTmp, 0, (int)a.size() - 1);
        });
    }

    Metrics testMsdRadixSort(const vector<string>& source) {
        return run(source, [this](vector<string>& a) {
            vector<string> tmp(a.size());
            if (!a.empty()) msdRadixSort(a, tmp, 0, (int)a.size() - 1, 0, false);
        });
    }

    Metrics testMsdRadixQuickSort(const vector<string>& source) {
        return run(source, [this](vector<string>& a) {
            vector<string> tmp(a.size());
            if (!a.empty()) msdRadixSort(a, tmp, 0, (int)a.size() - 1, 0, true);
        });
    }

private:
    static constexpr int RADIX = 256;
    static constexpr int ALPHABET_POWER = 74;

    int repeats;
    long long comparisons = 0;

    template <class Sorter>
    Metrics run(const vector<string>& source, Sorter sorter) {
        double totalTime = 0.0;
        long long totalComparisons = 0;

        for (int r = 0; r < repeats; ++r) {
            vector<string> data = source;
            comparisons = 0;

            auto start = chrono::steady_clock::now();
            sorter(data);
            auto finish = chrono::steady_clock::now();

            if (!is_sorted(data.begin(), data.end())) {
                cerr << "Sorting error\n";
                exit(1);
            }

            totalTime += chrono::duration<double, micro>(finish - start).count();
            totalComparisons += comparisons;
        }

        return {totalTime / repeats, totalComparisons / repeats};
    }

    bool lessCmp(const string& a, const string& b) {
        int len = min(a.size(), b.size());
        for (int i = 0; i < len; ++i) {
            ++comparisons;
            if (a[i] != b[i]) return a[i] < b[i];
        }
        return a.size() < b.size();
    }

    bool leqCmp(const string& a, const string& b) {
        return !lessCmp(b, a);
    }

    void quickSort(vector<string>& a, int left, int right) {
        int i = left, j = right;
        string pivot = a[left + (right - left) / 2];

        while (i <= j) {
            while (lessCmp(a[i], pivot)) ++i;
            while (lessCmp(pivot, a[j])) --j;
            if (i <= j) swap(a[i++], a[j--]);
        }

        if (left < j) quickSort(a, left, j);
        if (i < right) quickSort(a, i, right);
    }

    void mergeSort(vector<string>& a, vector<string>& tmp, int left, int right) {
        if (left >= right) return;
        int mid = left + (right - left) / 2;
        mergeSort(a, tmp, left, mid);
        mergeSort(a, tmp, mid + 1, right);

        int i = left, j = mid + 1, pos = left;
        while (i <= mid && j <= right) {
            if (leqCmp(a[i], a[j])) tmp[pos++] = a[i++];
            else tmp[pos++] = a[j++];
        }
        while (i <= mid) tmp[pos++] = a[i++];
        while (j <= right) tmp[pos++] = a[j++];
        for (int k = left; k <= right; ++k) a[k] = tmp[k];
    }

    int quickCharAt(const string& s, int depth) {
        if (depth >= (int)s.size()) return -1;
        ++comparisons;
        return (unsigned char)s[depth];
    }

    void stringQuickSort(vector<string>& a, int left, int right, int depth) {
        if (left >= right) return;

        int lt = left, gt = right;
        int pivot = quickCharAt(a[left + (right - left) / 2], depth);
        int i = left;

        while (i <= gt) {
            int cur = quickCharAt(a[i], depth);
            if (cur < pivot) swap(a[lt++], a[i++]);
            else if (cur > pivot) swap(a[i], a[gt--]);
            else ++i;
        }

        stringQuickSort(a, left, lt - 1, depth);
        if (pivot >= 0) stringQuickSort(a, lt, gt, depth + 1);
        stringQuickSort(a, gt + 1, right, depth);
    }

    struct LcpResult {
        int order;
        int lcp;
    };

    LcpResult lcpCompare(const string& a, const string& b, int knownLcp) {
        int i = knownLcp;
        int len = min(a.size(), b.size());
        while (i < len) {
            ++comparisons;
            if (a[i] != b[i]) return {a[i] < b[i] ? -1 : 1, i};
            ++i;
        }
        if (a.size() == b.size()) return {0, i};
        return {a.size() < b.size() ? -1 : 1, i};
    }

    void stringMergeSort(vector<string>& a,
                         vector<string>& tmp,
                         vector<int>& lcp,
                         vector<int>& lcpTmp,
                         int left,
                         int right) {
        if (left == right) {
            lcp[left] = 0;
            return;
        }

        int mid = left + (right - left) / 2;
        stringMergeSort(a, tmp, lcp, lcpTmp, left, mid);
        stringMergeSort(a, tmp, lcp, lcpTmp, mid + 1, right);

        int i = left, j = mid + 1, pos = left;
        int leftLcp = lcp[i], rightLcp = lcp[j];

        while (i <= mid && j <= right) {
            if (leftLcp > rightLcp) {
                tmp[pos] = a[i];
                lcpTmp[pos++] = leftLcp;
                if (++i <= mid) leftLcp = lcp[i];
            } else if (leftLcp < rightLcp) {
                tmp[pos] = a[j];
                lcpTmp[pos++] = rightLcp;
                if (++j <= right) rightLcp = lcp[j];
            } else {
                LcpResult res = lcpCompare(a[i], a[j], leftLcp);
                if (res.order <= 0) {
                    tmp[pos] = a[i];
                    lcpTmp[pos++] = leftLcp;
                    ++i;
                    rightLcp = res.lcp;
                    if (i <= mid) leftLcp = lcp[i];
                } else {
                    tmp[pos] = a[j];
                    lcpTmp[pos++] = rightLcp;
                    ++j;
                    leftLcp = res.lcp;
                    if (j <= right) rightLcp = lcp[j];
                }
            }
        }

        while (i <= mid) {
            tmp[pos] = a[i];
            lcpTmp[pos++] = leftLcp;
            if (++i <= mid) leftLcp = lcp[i];
        }
        while (j <= right) {
            tmp[pos] = a[j];
            lcpTmp[pos++] = rightLcp;
            if (++j <= right) rightLcp = lcp[j];
        }

        for (int k = left; k <= right; ++k) {
            a[k] = tmp[k];
            lcp[k] = lcpTmp[k];
        }
        lcp[left] = 0;
    }

    int radixCharAt(const string& s, int depth) {
        if (depth >= (int)s.size()) return 0;
        ++comparisons;
        return (unsigned char)s[depth] + 1;
    }

    void msdRadixSort(vector<string>& a,
                      vector<string>& tmp,
                      int left,
                      int right,
                      int depth,
                      bool useQuickSwitch) {
        if (left >= right) return;
        if (useQuickSwitch && right - left + 1 < ALPHABET_POWER) {
            stringQuickSort(a, left, right, depth);
            return;
        }

        vector<int> count(RADIX + 2, 0);
        for (int i = left; i <= right; ++i) {
            ++count[radixCharAt(a[i], depth) + 1];
        }
        for (int r = 0; r < RADIX + 1; ++r) {
            count[r + 1] += count[r];
        }

        vector<int> start = count;
        for (int i = left; i <= right; ++i) {
            int c = radixCharAt(a[i], depth);
            tmp[left + count[c]++] = a[i];
        }
        for (int i = left; i <= right; ++i) {
            a[i] = tmp[i];
        }
        for (int c = 1; c <= RADIX; ++c) {
            int l = left + start[c];
            int r = left + start[c + 1] - 1;
            if (l < r) msdRadixSort(a, tmp, l, r, depth + 1, useQuickSwitch);
        }
    }
};

vector<string> takePrefix(const vector<string>& data, int n) {
    return vector<string>(data.begin(), data.begin() + n);
}

int main() {
    StringGenerator generator;
    StringSortTester tester(7);

    vector<pair<string, vector<string>>> datasets = {
        {"random", generator.randomArray()},
        {"reversed", generator.reversedArray()},
        {"nearly_sorted", generator.nearlySortedArray()},
        {"common_prefix", generator.commonPrefixArray()},
    };

    cout << "dataset,size,algorithm,time_us,char_comparisons\n";
    for (const auto& [datasetName, fullData] : datasets) {
        for (int n = 100; n <= 3000; n += 100) {
            vector<string> data = takePrefix(fullData, n);
            vector<pair<string, Metrics>> results = {
                {"quick_sort", tester.testQuickSort(data)},
                {"merge_sort", tester.testMergeSort(data)},
                {"string_quick_sort", tester.testStringQuickSort(data)},
                {"string_merge_sort", tester.testStringMergeSort(data)},
                {"msd_radix_sort", tester.testMsdRadixSort(data)},
                {"msd_radix_quick_sort", tester.testMsdRadixQuickSort(data)},
            };

            for (const auto& [name, metric] : results) {
                cout << datasetName << ','
                     << n << ','
                     << name << ','
                     << metric.timeUs << ','
                     << metric.charComparisons << '\n';
            }
        }
    }

    return 0;
}
