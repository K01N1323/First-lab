#ifndef IENUMERATOR_HPP
#define IENUMERATOR_HPP

#include <functional>

#include "Include/Result.hpp"

// Через перечислитель обхожу элементы коллекции.
template <typename T>
class IEnumerator {
public:
    virtual ~IEnumerator() {}

    // Возвращаю текущий элемент.
    virtual Result<std::reference_wrapper<const T>> GetCurrent() const = 0;

    // Перехожу к следующему элементу.
    virtual void MoveNext() = 0;

    // Проверяю, доступен ли текущий элемент.
    virtual bool HasNext() const = 0;

    Result<std::reference_wrapper<const T>> GetCurrentItem() const {return GetCurrent();}

    bool Next() {
        if (!HasNext()) {return false;}
        MoveNext();
        return HasNext();
    }

    bool TryGetCurrentItem(T& item) const {
        auto current = GetCurrent();
        if (!current) {return false;}
        item = current->get();
        return true;
    }
};

#endif // IENUMERATOR_HPP
