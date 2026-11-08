#ifndef IENUMERATOR_HPP
#define IENUMERATOR_HPP

// Через перечислитель обхожу элементы коллекции.
template <typename T>
class IEnumerator {
public:
    virtual ~IEnumerator() {}

    // Возвращаю текущий элемент.
    virtual const T& GetCurrent() const = 0;

    // Перехожу к следующему элементу.
    virtual void MoveNext() = 0;

    // Проверяю, доступен ли текущий элемент.
    virtual bool HasNext() const = 0;

    const T& GetCurrentItem() const {return GetCurrent();}

    bool Next() {
        if (!HasNext()) {return false;}
        MoveNext();
        return HasNext();
    }

    bool TryGetCurrentItem(T& item) const {
        if (!HasNext()) {return false;}
        item = GetCurrent();
        return true;
    }
};

#endif // IENUMERATOR_HPP
