#ifndef TEST_HELPERS_HPP
#define TEST_HELPERS_HPP

#include <iostream>
#include <sstream>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <string>

#include "Include/BinarySearchTree.hpp"

inline void check_tree(bool condition, std::string_view test_name, int& tests_passed, int& tests_failed) {
    if (condition) {
        std::cout << "  Успешно: " << test_name << "\n";
        tests_passed++;
    } else {
        std::cout << "  Провалено: " << test_name << "\n";
        tests_failed++;
    }
}

template <typename TException, typename TAction>
bool TreeTestThrows(TAction action) {
    try {
        action();
    } catch (const TException&) {
        return true;
    }
    return false;
}

template <typename T>
bool TestError(const Result<T>& result, std::string_view message) {
    return !result && result.error() == message;
}

inline bool TestTreeCompareInt(const int& first, const int& second) {return first < second;}
inline bool TestTreeCompareDouble(const double& first, const double& second) {return first < second;}
inline bool TestTreeCompareString(const std::string& first, const std::string& second) {return first < second;}
inline bool TestTreeCompareReverse(const int& first, const int& second) {return first > second;}
inline int TestTreeNegate(const int& value) {return -value;}
inline int TestTreeConstant(const int&) {return 0;}
inline bool TestTreeEven(const int& value) {return value % 2 == 0;}
inline bool TestTreeAll(const int&) {return true;}
inline bool TestTreeNone(const int&) {return false;}
inline long long TestTreeSum(const long long& sum, const int& value) {return sum + value;}
inline std::string TestTreeJoin(const std::string& text, const int& value) {return text + std::to_string(value) + ' ';}
inline Result<int> TestTreeFailMap(const int& value) {
    if (value == 2) {return std::unexpected("Ошибка функции");}
    return value;
}
inline Result<bool> TestTreeFailWhere(const int& value) {
    if (value == 2) {return std::unexpected("Ошибка функции");}
    return true;
}
inline Result<long long> TestTreeFailReduce(const long long& sum, const int& value) {
    if (value == 2) {return std::unexpected("Ошибка функции");}
    return sum + value;
}

inline BinarySearchTree<int> MakeTestTree() {
    BinarySearchTree<int> tree(TestTreeCompareInt);
    int values[] = {4, 2, 6, 1, 3, 5, 7};
    for (int value : values) {tree.Insert(value).value();}
    return tree;
}

// Проверяю форму по диагностическому Print, независимо от поля height.
inline int ReadTestTreeHeight(std::istream& stream, bool& balanced, int& count) {
    std::string label;
    if (!(stream >> label >> std::ws)) {throw std::runtime_error("Неполный вывод дерева");}
    if (stream.peek() == '#') {stream.get(); return 0;}

    std::string value;
    if (!(stream >> std::quoted(value))) {throw std::runtime_error("Неверный вывод узла");}
    int LeftHeight = ReadTestTreeHeight(stream, balanced, count);
    int RightHeight = ReadTestTreeHeight(stream, balanced, count);
    if (LeftHeight - RightHeight > 1 || RightHeight - LeftHeight > 1) {balanced = false;}
    count++;
    return (LeftHeight > RightHeight ? LeftHeight : RightHeight) + 1;
}

template <typename T>
int TestTreeHeight(const BinarySearchTree<T>& tree) {
    std::ostringstream output;
    tree.Print(output, std::numeric_limits<int>::max());
    std::istringstream stream(output.str());
    bool balanced = true;
    int count = 0;
    return ReadTestTreeHeight(stream, balanced, count);
}

template <typename T>
bool CheckTreeAVL(const BinarySearchTree<T>& tree) {
    std::ostringstream output;
    tree.Print(output, std::numeric_limits<int>::max());
    std::istringstream stream(output.str());
    bool balanced = true;
    int count = 0;
    ReadTestTreeHeight(stream, balanced, count);
    stream >> std::ws;
    return balanced && count == tree.GetCount() && stream.peek() == std::char_traits<char>::eof();
}

#endif // TEST_HELPERS_HPP
