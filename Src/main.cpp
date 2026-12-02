#include "Ui/Menu.hpp"
#include "Tests/Tests.hpp"
#include "Tests/PerformanceTests.hpp"

#include <charconv>
#include <iostream>
#include <string_view>

static Result<void> ReadOption(PerformanceOptions& options, std::string_view name, std::string_view text) {
    if (name == "--csv") {options.CsvPath = text; return {};}
    if (name != "--max" && name != "--ordered-limit" && name != "--repeats" && name != "--seed") {
        return std::unexpected("Неизвестный параметр измерений");
    }

    int number = 0;
    if (!text.empty() && text.front() == '+') {
        text.remove_prefix(1);
        if (!text.empty() && text.front() == '-') {return std::unexpected("Неверный числовой параметр");}
    }
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
    if (error != std::errc{} || end != text.data() + text.size()) {
        return std::unexpected("Неверный числовой параметр");
    }

    if (name == "--max") {options.MaxCount = number;}
    else if (name == "--ordered-limit") {options.OrderedLimit = number;}
    else if (name == "--repeats") {options.Repeats = number;}
    else {
        if (number < 0) {return std::unexpected("Seed не может быть отрицательным");}
        options.Seed = static_cast<unsigned int>(number);
    }
    return {};
}

int main(int argc, char* argv[]) {
    if (argc == 1) {return RunMenu();}
    if (argc == 2 && std::string_view(argv[1]) == "--test") {return RunTests() == 0 ? 0 : 1;}
    if (argc >= 2 && std::string_view(argv[1]) == "--performance") {
        PerformanceOptions options;
        for (int index = 2; index < argc; index += 2) {
            if (index + 1 == argc) {
                std::cerr << "Ошибка: не задано значение параметра\n";
                return 1;
            }
            if (auto read = ReadOption(options, argv[index], argv[index + 1]); !read) {
                std::cerr << "Ошибка: " << read.error() << '\n';
                return 1;
            }
        }
        if (options.OrderedLimit > options.MaxCount) {options.OrderedLimit = options.MaxCount;}
        return run_performance_tests(options);
    }

    std::cerr << "Использование: " << argv[0] << " [--test | --performance [--max N] [--ordered-limit N] [--repeats N] [--seed N] [--csv путь]]\n";
    return 1;
}
