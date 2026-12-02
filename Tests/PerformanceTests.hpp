#ifndef PERFORMANCE_TESTS_HPP
#define PERFORMANCE_TESTS_HPP

#include <chrono>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <random>
#include <string>
#include <string_view>

#include "Include/BinarySearchTree.hpp"
#include "BaseStructures/DynamicArray.hpp"

struct PerformanceOptions {
    int MaxCount;
    int OrderedLimit;
    int Repeats;
    unsigned int Seed;
    std::string CsvPath;

    PerformanceOptions(): MaxCount(100000), OrderedLimit(100000), Repeats(3), Seed(1323), CsvPath("docs/performance-avl.csv") {}
};

inline bool PerformanceCompareInt(const int& first, const int& second) {return first < second;}

inline Result<void> ShufflePerformanceItems(DynamicArray<int>& items, unsigned int Seed) {
    std::mt19937 Generator(Seed);
    for (int index = items.GetSize() - 1; index > 0; index--) {
        std::uniform_int_distribution<int> Distribution(0, index);
        int other = Distribution(Generator);
        auto first = items.Get(index);
        auto second = items.Get(other);
        if (!first) {return std::unexpected(first.error());}
        if (!second) {return std::unexpected(second.error());}
        int value = first->get();
        if (auto set = items.Set(index, second->get()); !set) {return set;}
        if (auto set = items.Set(other, value); !set) {return set;}
    }
    return {};
}

inline Result<void> WritePerformanceResult(std::ofstream& csv, int count, std::string_view order, int repeat,
                                   unsigned int Seed, std::string_view operation, int operations,
                                   const std::chrono::steady_clock::time_point& begin,
                                   const std::chrono::steady_clock::time_point& end, long long checksum) {
    double milliseconds = std::chrono::duration<double, std::milli>(end - begin).count();
    csv << count << ',' << order << ',' << repeat << ',' << Seed << ',' << operation << ',' << operations
        << ',' << std::setprecision(12) << milliseconds << ',' << checksum << '\n';
    if (!csv) {return std::unexpected("Не удалось записать CSV");}
    std::cout << "  " << operation << ": " << milliseconds << " мс\n";
    return {};
}

inline Result<void> MeasureTree(int count, bool Ordered, int repeat, const PerformanceOptions& options, std::ofstream& csv) {
    auto items = DynamicArray<int>::Create(count);
    if (!items) {return std::unexpected(items.error());}
    for (int index = 0; index < count; index++) {
        if (auto set = items->Set(index, index); !set) {return set;}
    }
    DynamicArray<int> queries(*items);
    if (!Ordered) {
        if (auto shuffled = ShufflePerformanceItems(*items, options.Seed + static_cast<unsigned int>(repeat)); !shuffled) {
            return shuffled;
        }
    }
    if (auto shuffled = ShufflePerformanceItems(queries, options.Seed + static_cast<unsigned int>(repeat) + 1); !shuffled) {
        return shuffled;
    }

    std::string_view order = Ordered ? "ordered" : "random";
    BinarySearchTree<int> tree(PerformanceCompareInt);
    long long expected_sum = static_cast<long long>(count) * (count - 1) / 2;
    std::cout << "\nКоличество: " << count << ", порядок: " << order << ", повтор: " << repeat + 1 << "\n";

    auto begin = std::chrono::steady_clock::now();
    for (int index = 0; index < count; index++) {
        auto value = items->Get(index);
        if (!value) {return std::unexpected(value.error());}
        if (auto inserted = tree.Insert(value->get()); !inserted) {return inserted;}
    }
    auto end = std::chrono::steady_clock::now();
    if (tree.GetCount() != count) {return std::unexpected("Неверный результат вставки");}
    if (auto written = WritePerformanceResult(csv, count, order, repeat, options.Seed, "insert", count, begin, end, tree.GetCount()); !written) {return written;}

    long long checksum = 0;
    int found = 0;
    begin = std::chrono::steady_clock::now();
    for (int index = 0; index < count; index++) {
        auto query = queries.Get(index);
        if (!query) {return std::unexpected(query.error());}
        auto value = tree.Find(query->get());
        if (value) {checksum += value->get(); found++;}
        if (tree.Find(count + index)) {found++;}
    }
    end = std::chrono::steady_clock::now();
    if (found != count || checksum != expected_sum) {return std::unexpected("Неверный результат поиска");}
    if (auto written = WritePerformanceResult(csv, count, order, repeat, options.Seed, "search", count * 2, begin, end, checksum); !written) {return written;}

    BinarySearchTree<int> removal(tree);
    begin = std::chrono::steady_clock::now();
    for (int index = 0; index < count; index++) {
        auto query = queries.Get(index);
        if (!query) {return std::unexpected(query.error());}
        if (auto removed = removal.Remove(query->get()); !removed) {return removed;}
    }
    end = std::chrono::steady_clock::now();
    if (!removal.IsEmpty()) {return std::unexpected("Неверный результат удаления");}
    if (auto written = WritePerformanceResult(csv, count, order, repeat, options.Seed, "remove", count, begin, end, removal.GetCount()); !written) {return written;}

    csv.flush();
    if (!csv) {return std::unexpected("Не удалось сохранить результаты");}
    return {};
}

inline Result<void> RunPerformance(const PerformanceOptions& options = PerformanceOptions()) {
    if (options.MaxCount < 1 || options.MaxCount > 100000000 || options.OrderedLimit < 0 || options.OrderedLimit > options.MaxCount ||
        options.Repeats < 1 || options.Repeats > 20) {
        return std::unexpected("Неверные пределы измерений");
    }
    std::ofstream csv(options.CsvPath);
    if (!csv) {return std::unexpected("Не удалось открыть CSV; проверьте путь и папку");}
    csv << "count,order,repeat,seed,operation,operations,milliseconds,checksum\n";
    int sizes[] = {1000, 3000, 10000, 30000, 100000, 300000, 1000000, 3000000, 10000000, 30000000, 100000000};
    std::cout << "\nИзмерение AVL-дерева; seed = " << options.Seed << "\n";
    for (int count : sizes) {
        if (count > options.MaxCount) {break;}
        for (int repeat = 0; repeat < options.Repeats; repeat++) {
            if (auto result = MeasureTree(count, false, repeat, options, csv); !result) {return result;}
            if (count <= options.OrderedLimit) {if (auto result = MeasureTree(count, true, repeat, options, csv); !result) {return result;}}
        }
    }
    bool listed_max = false;
    bool listed_ordered = options.OrderedLimit == 0;
    for (int count : sizes) {
        if (count == options.MaxCount) {listed_max = true;}
        if (count == options.OrderedLimit) {listed_ordered = true;}
    }
    if (!listed_max) {
        for (int repeat = 0; repeat < options.Repeats; repeat++) {
            if (auto result = MeasureTree(options.MaxCount, false, repeat, options, csv); !result) {return result;}
            if (options.MaxCount <= options.OrderedLimit) {if (auto result = MeasureTree(options.MaxCount, true, repeat, options, csv); !result) {return result;}}
        }
    }
    if (!listed_ordered && options.OrderedLimit != options.MaxCount) {
        for (int repeat = 0; repeat < options.Repeats; repeat++) {if (auto result = MeasureTree(options.OrderedLimit, true, repeat, options, csv); !result) {return result;}}
    }
    std::cout << "\nРезультаты сохранены: " << options.CsvPath << "\n";
    return {};
}

inline int run_performance_tests(const PerformanceOptions& options = PerformanceOptions()) {
    try {
        auto result = RunPerformance(options);
        if (result) {return 0;}
        std::cerr << "\nИзмерения прерваны: " << result.error() << '\n';
    } catch (const std::exception& Error) {
        std::cerr << "\nИзмерения прерваны: " << Error.what() << '\n';
    }
    return 1;
}

#endif // PERFORMANCE_TESTS_HPP
