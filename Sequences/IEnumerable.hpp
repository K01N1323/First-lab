#ifndef IENUMERABLE_HPP
#define IENUMERABLE_HPP

#include "Sequences/IEnumerator.hpp"
#include "Include/UnqPtr.hpp"

template <typename T>
class IEnumerable {
public:
    virtual ~IEnumerable() {}

    virtual UnqPtr<IEnumerator<T>> GetEnumerator() const = 0;
};

#endif // IENUMERABLE_HPP
