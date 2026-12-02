#ifndef RESULT_HPP
#define RESULT_HPP

#include <expected>
#include <string_view>

template <typename T>
using Result = std::expected<T, std::string_view>;

#endif // RESULT_HPP
