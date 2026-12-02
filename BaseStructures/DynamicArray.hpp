#ifndef DYNAMICARRAY_HPP
#define DYNAMICARRAY_HPP

#include <functional>
#include <limits>
#include <span>
#include <utility>

#include "Include/Result.hpp"
#include "Include/UnqPtr.hpp"

// Храню элементы в массиве с запасом вместимости.
template <class T> class DynamicArray {
private:
    UnqPtr<T[]> items;
    int size = 0;
    int capacity = 0;

public:
    DynamicArray() = default;

    [[nodiscard]] static Result<DynamicArray> Create(int count) {
        DynamicArray result;
        if (auto resized = result.Resize(count); !resized) {return std::unexpected(resized.error());}
        return result;
    }

    [[nodiscard]] static Result<DynamicArray> Create(std::span<const T> source) {
        if (source.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            return std::unexpected("Превышен максимальный размер массива");
        }
        auto result = Create(static_cast<int>(source.size()));
        if (!result) {return std::unexpected(result.error());}
        for (std::size_t index = 0; index < source.size(); index++) {result->items[index] = source[index];}
        return result;
    }

    DynamicArray(const DynamicArray& other):
        items(other.capacity == 0 ? nullptr : new T[other.capacity]), size(other.size), capacity(other.capacity) {
        for (int index = 0; index < size; index++) {items[index] = other.items[index];}
    }

    DynamicArray(DynamicArray&& other) noexcept:
        items(std::move(other.items)), size(std::exchange(other.size, 0)), capacity(std::exchange(other.capacity, 0)) {}

    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            DynamicArray copy(other);
            *this = std::move(copy);
        }
        return *this;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this != &other) {
            items = std::move(other.items);
            size = std::exchange(other.size, 0);
            capacity = std::exchange(other.capacity, 0);
        }
        return *this;
    }

    int GetSize() const {return size;}

    [[nodiscard]] Result<std::reference_wrapper<const T>> Get(int index) const {
        if (index < 0 || index >= size) {return std::unexpected("Индекс невалиден");}
        return std::cref(items[index]);
    }

    [[nodiscard]] Result<void> Set(int index, const T& value) {
        if (index < 0 || index >= size) {return std::unexpected("Индекс невалиден");}
        items[index] = value;
        return {};
    }

    [[nodiscard]] Result<void> Reserve(int new_capacity) {
        if (new_capacity < 0) {return std::unexpected("Вместимость не может быть отрицательной");}
        if (new_capacity <= capacity) {return {};}

        UnqPtr<T[]> new_items(new T[new_capacity]);
        for (int index = 0; index < size; index++) {new_items[index] = items[index];}
        items = std::move(new_items);
        capacity = new_capacity;
        return {};
    }

    [[nodiscard]] Result<void> Resize(int new_size) {
        if (new_size < 0) {return std::unexpected("Размер не может быть отрицательным");}
        if (new_size > capacity) {
            int new_capacity = capacity == 0 ? 1 : capacity;
            while (new_capacity < new_size) {
                if (new_capacity > std::numeric_limits<int>::max() / 2) {
                    new_capacity = new_size;
                    break;
                }
                new_capacity *= 2;
            }
            if (auto reserved = Reserve(new_capacity); !reserved) {return std::unexpected(reserved.error());}
        }
        int first = new_size < size ? new_size : size;
        int last = new_size < size ? size : new_size;
        for (int index = first; index < last; index++) {items[index] = T();}
        size = new_size;
        return {};
    }
};

#endif // DYNAMICARRAY_HPP
