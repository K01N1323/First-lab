#ifndef TESTS_HPP
#define TESTS_HPP

#include "BinarySearchTreeTests.hpp"
#include "TypeTests.hpp"
#include "BaseStructures/DynamicArray.hpp"

inline int RunArrayTests() {
    int passed = 0;
    int failed = 0;
    int source[] = {4, 2};
    auto array = DynamicArray<int>::Create(source).value();
    source[0] = 99;
    check_tree(array.Get(0).value().get() == 4, "Массив владеет своей копией", passed, failed);
    check_tree(!DynamicArray<int>::Create(-1) && !array.Get(-1) && !array.Set(2, 9) &&
               !array.Resize(-1) && !array.Reserve(-1) && array.GetSize() == 2,
               "Ошибки массива возвращаются без изменения размера", passed, failed);
    auto copy = array;
    copy.Resize(4).value();
    copy.Set(0, 7).value();
    auto moved = std::move(copy);
    check_tree(array.Get(0).value().get() == 4 && moved.Get(0).value().get() == 7 &&
               moved.Get(3).value().get() == 0 && copy.GetSize() == 0,
               "Копирование, расширение и перемещение массива", passed, failed);
    return failed;
}

inline int RunTests() {
    int Failed = 0;
    Failed += run_binary_search_tree_tests();
    Failed += run_type_tests();
    Failed += RunArrayTests();
    std::cout << "\nВсего проваленных проверок: " << Failed << "\n";
    return Failed;
}

#endif // TESTS_HPP
