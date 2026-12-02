#ifndef BINARY_SEARCH_TREE_HPP
#define BINARY_SEARCH_TREE_HPP

#include <cmath>
#include <functional>
#include <iomanip>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>

#include "Sequences/ICollection.hpp"

template <typename T>
class BinarySearchTree : public ICollection<T> {
private:
    using Comparator = bool(const T&, const T&);
    struct Node;
    using Owner = UnqPtr<Node>;
    using Parent = std::optional<std::reference_wrapper<Node>>;
    using Position = std::optional<std::reference_wrapper<const Node>>;

    struct Node {
        T data;
        Owner left;
        Owner right;
        Parent parent;
        int height = 1;

        explicit Node(const T& value, Parent ParentNode): data(value), parent(ParentNode) {}
    };

    Owner root;
    int size = 0;
    std::reference_wrapper<Comparator> compare;

    template <typename TValue>
    static bool IsValidKey(const TValue& item) {
        if constexpr (std::is_floating_point_v<TValue>) {return !std::isnan(item);}
        return true;
    }

    // Пустая позиция используется только для чтения и не владеет узлом.
    static Position Observe(const Owner& link) {
        if (link) {return std::cref(*link);}
        return std::nullopt;
    }

    static int GetHeight(const Owner& link) {return link ? link->height : 0;}

    static void UpdateHeight(Node& node) {
        int LeftHeight = GetHeight(node.left);
        int RightHeight = GetHeight(node.right);
        node.height = (LeftHeight > RightHeight ? LeftHeight : RightHeight) + 1;
    }

    Owner& GetOwner(Node& node) {
        if (!node.parent) {return root;}
        Node& parent = node.parent->get();
        return parent.left && &*parent.left == &node ? parent.left : parent.right;
    }

    static void RotateLeft(Owner& link) {
        Owner node = std::move(link);
        Owner NewRoot = std::move(node->right);

        node->right = std::move(NewRoot->left);
        if (node->right) {node->right->parent = std::ref(*node);}

        NewRoot->parent = node->parent;
        node->parent = std::ref(*NewRoot);
        UpdateHeight(*node);
        NewRoot->left = std::move(node);
        UpdateHeight(*NewRoot);
        link = std::move(NewRoot);
    }

    static void RotateRight(Owner& link) {
        Owner node = std::move(link);
        Owner NewRoot = std::move(node->left);

        node->left = std::move(NewRoot->right);
        if (node->left) {node->left->parent = std::ref(*node);}

        NewRoot->parent = node->parent;
        node->parent = std::ref(*NewRoot);
        UpdateHeight(*node);
        NewRoot->right = std::move(node);
        UpdateHeight(*NewRoot);
        link = std::move(NewRoot);
    }

    static void BalanceNode(Owner& link) {
        UpdateHeight(*link);
        int BalanceValue = GetHeight(link->left) - GetHeight(link->right);

        if (BalanceValue > 1) {
            if (GetHeight(link->left->left) < GetHeight(link->left->right)) {RotateLeft(link->left);}
            RotateRight(link);
        }
        else if (BalanceValue < -1) {
            if (GetHeight(link->right->right) < GetHeight(link->right->left)) {RotateRight(link->right);}
            RotateLeft(link);
        }
    }

    void BalanceToRoot(Parent node) {
        while (node) {
            Owner& link = GetOwner(node->get());
            BalanceNode(link);
            node = link->parent;
        }
    }

    // Возвращаю место ключа: владельца найденного узла или пустую ветвь.
    Owner& FindLink(const T& item, Parent& parent) {
        std::reference_wrapper<Owner> link = root;
        while (link.get()) {
            Node& node = *link.get();
            if (compare(item, node.data)) {link = node.left;}
            else if (compare(node.data, item)) {link = node.right;}
            else {break;}
            parent = std::ref(node);
        }
        return link.get();
    }

    template <typename TLink, typename TKey, typename TCompare>
    static TLink& FindWith(TLink& Start, const TKey& key, const TCompare& comparator) {
        std::reference_wrapper<TLink> link = Start;
        while (link.get()) {
            const Node& node = *link.get();
            int Order = comparator(key, node.data);
            if (Order == 0) {break;}
            link = Order < 0 ? link.get()->left : link.get()->right;
        }
        return link.get();
    }

    int CompareKey(const T& key, const T& value) const {
        if (compare(key, value)) {return -1;}
        if (compare(value, key)) {return 1;}
        return 0;
    }

    static Owner CopySubtree(const Node& node, Parent parent = {}) {
        Owner copy(new Node(node.data, parent));
        copy->height = node.height;
        if (node.left) {copy->left = CopySubtree(*node.left, std::ref(*copy));}
        if (node.right) {copy->right = CopySubtree(*node.right, std::ref(*copy));}
        return copy;
    }

    bool EqualSubtrees(const Owner& first, const Owner& second) const {
        if (!first || !second) {return !first && !second;}
        if (compare(first->data, second->data) || compare(second->data, first->data)) {return false;}
        return EqualSubtrees(first->left, second->left) && EqualSubtrees(first->right, second->right);
    }

    static std::string WriteValue(const T& item) {
        if constexpr (std::is_same_v<T, std::string>) {
            return item;
        }
        else {
            std::ostringstream stream;
            stream << std::setprecision(std::numeric_limits<T>::max_digits10) << item;
            return stream.str();
        }
    }

    static void PrintSubtree(const Owner& link, std::ostream& stream, int depth, char name, int& remaining) {
        if (remaining <= 0) {return;}
        remaining--;

        for (int level = 0; level < depth; level++) {stream << "  ";}
        stream << (name == 'K' ? "К" : name == 'L' ? "Л" : "П") << ": ";
        if (!link) {stream << "#\n"; return;}

        stream << std::quoted(WriteValue(link->data)) << "\n";
        PrintSubtree(link->left, stream, depth + 1, 'L', remaining);
        PrintSubtree(link->right, stream, depth + 1, 'R', remaining);
    }

    class TreeEnumerator : public IEnumerator<T> {
    private:
        Position CurrentNode;

        void GoLeft() {
            while (CurrentNode && CurrentNode->get().left) {CurrentNode = Observe(CurrentNode->get().left);}
        }

    public:
        explicit TreeEnumerator(const BinarySearchTree<T>& tree): CurrentNode(Observe(tree.root)) {GoLeft();}

        Result<std::reference_wrapper<const T>> GetCurrent() const override {
            if (!CurrentNode) {return std::unexpected("Перечислитель находится за границами дерева");}
            return std::cref(CurrentNode->get().data);
        }

        void MoveNext() override {
            if (!CurrentNode) {return;}
            const Node& node = CurrentNode->get();
            if (node.right) {
                CurrentNode = Observe(node.right);
                GoLeft();
            } else {
                Parent parent = node.parent;
                while (parent && parent->get().right && &*parent->get().right == &CurrentNode->get()) {
                    CurrentNode = std::cref(parent->get());
                    parent = parent->get().parent;
                }
                if (parent) {CurrentNode = std::cref(parent->get());}
                else {CurrentNode.reset();}
            }
        }

        bool HasNext() const override {return CurrentNode.has_value();}
    };

public:
    explicit BinarySearchTree(Comparator& comparator) noexcept: compare(comparator) {}

    BinarySearchTree(const BinarySearchTree& other): size(other.size), compare(other.compare) {
        if (other.root) {root = CopySubtree(*other.root);}
    }

    BinarySearchTree(BinarySearchTree&& other) noexcept:
        root(std::move(other.root)), size(std::exchange(other.size, 0)), compare(other.compare) {}

    BinarySearchTree& operator=(const BinarySearchTree& other) {
        if (this != &other) {
            BinarySearchTree copy(other);
            *this = std::move(copy);
        }
        return *this;
    }

    BinarySearchTree& operator=(BinarySearchTree&& other) noexcept {
        if (this != &other) {
            root = std::move(other.root);
            size = std::exchange(other.size, 0);
            compare = other.compare;
        }
        return *this;
    }

    int GetCount() const override {return size;}
    bool IsEmpty() const {return size == 0;}

    [[nodiscard]] Result<bool> Contains(const T& item) const {
        if (!IsValidKey(item)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        return static_cast<bool>(FindWith(root, item,
            [this](const T& key, const T& value) {return CompareKey(key, value);}));
    }

    [[nodiscard]] Result<std::reference_wrapper<const T>> Find(const T& item) const {
        if (!IsValidKey(item)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        const Owner& node = FindWith(root, item, [this](const T& key, const T& value) {return CompareKey(key, value);});
        if (!node) {return std::unexpected("Элемент не найден");}
        return std::cref(node->data);
    }

    [[nodiscard]] Result<std::reference_wrapper<T>> Find(const T& item) {
        if (!IsValidKey(item)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        Parent parent;
        Owner& node = FindLink(item, parent);
        if (!node) {return std::unexpected("Элемент не найден");}
        return std::ref(node->data);
    }

    template <typename TKey>
    using KeyComparator = std::function<int(const TKey&, const T&)>;

    // Ищу по ключу без создания временного значения T.
    template <typename TKey>
    [[nodiscard]] Result<std::reference_wrapper<const T>> FindByKey(const TKey& key, const std::type_identity_t<KeyComparator<TKey>>& comparator) const {
        if (!comparator) {return std::unexpected("Компаратор ключа не может быть пустым");}
        if (!IsValidKey(key)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        const Owner& node = FindWith(root, key, comparator);
        if (!node) {return std::unexpected("Элемент не найден");}
        return std::cref(node->data);
    }

    template <typename TKey>
    [[nodiscard]] Result<std::reference_wrapper<T>> FindByKey(const TKey& key, const std::type_identity_t<KeyComparator<TKey>>& comparator) {
        if (!comparator) {return std::unexpected("Компаратор ключа не может быть пустым");}
        if (!IsValidKey(key)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        Owner& node = FindWith(root, key, comparator);
        if (!node) {return std::unexpected("Элемент не найден");}
        return std::ref(node->data);
    }

    [[nodiscard]] Result<void> Insert(const T& item) {
        if (!IsValidKey(item)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        Parent parent;
        Owner& link = FindLink(item, parent);
        if (link) {return std::unexpected("Данные с таким ключом уже содержатся в дереве");}
        if (size == std::numeric_limits<int>::max()) {return std::unexpected("Превышен максимальный размер дерева");}

        link.reset(new Node(item, parent));
        size++;
        BalanceToRoot(parent);
        return {};
    }

    [[nodiscard]] Result<void> Remove(const T& item) {
        if (!IsValidKey(item)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        Parent parent;
        Owner& link = FindLink(item, parent);
        if (!link) {return std::unexpected("Элемент не найден");}

        Owner removed = std::move(link);
        Parent BalanceStart = removed->parent;

        if (!removed->left) {link = std::move(removed->right);}
        else if (!removed->right) {link = std::move(removed->left);}
        else {
            std::reference_wrapper<Owner> Minimum = removed->right;
            while (Minimum.get()->left) {Minimum = Minimum.get()->left;}

            bool Immediate = &Minimum.get() == &removed->right;
            Owner successor = std::move(Minimum.get());
            BalanceStart = Immediate ? Parent(std::ref(*successor)) : successor->parent;
            Minimum.get() = std::move(successor->right);
            if (Minimum.get()) {Minimum.get()->parent = successor->parent;}

            successor->left = std::move(removed->left);
            successor->left->parent = std::ref(*successor);
            successor->right = std::move(removed->right);
            if (successor->right) {successor->right->parent = std::ref(*successor);}
            link = std::move(successor);
        }

        if (link) {link->parent = removed->parent;}
        size--;
        BalanceToRoot(BalanceStart);
        return {};
    }

    void Clear() noexcept {
        root.reset();
        size = 0;
    }

    [[nodiscard]] Result<std::reference_wrapper<const T>> Get(std::size_t index) const override {
        if (index >= static_cast<std::size_t>(size)) {return std::unexpected("Индекс вне дерева");}
        TreeEnumerator it(*this);
        for (std::size_t number = 0; number < index; number++) {it.MoveNext();}
        return it.GetCurrent();
    }

    [[nodiscard]] Result<BinarySearchTree> Map(const std::function<Result<T>(const T&)>& mapper) const {
        if (!mapper) {return std::unexpected("Функция Map не может быть пустой");}
        BinarySearchTree result(compare.get());
        for (TreeEnumerator it(*this); it.HasNext(); it.MoveNext()) {
            auto value = mapper(it.GetCurrent()->get());
            if (!value) {return std::unexpected(value.error());}
            if (auto inserted = result.Insert(*value); !inserted) {return std::unexpected(inserted.error());}
        }
        return result;
    }

    [[nodiscard]] Result<BinarySearchTree> Where(const std::function<Result<bool>(const T&)>& where) const {
        if (!where) {return std::unexpected("Функция Where не может быть пустой");}
        BinarySearchTree result(compare.get());
        for (TreeEnumerator it(*this); it.HasNext(); it.MoveNext()) {
            const T& value = it.GetCurrent()->get();
            auto selected = where(value);
            if (!selected) {return std::unexpected(selected.error());}
            if (*selected) {
                if (auto inserted = result.Insert(value); !inserted) {return std::unexpected(inserted.error());}
            }
        }
        return result;
    }

    template <typename T2>
    [[nodiscard]] Result<T2> Reduce(const std::type_identity_t<std::function<Result<T2>(const T2&, const T&)>>& reduce_func, const T2& start_value) const {
        if (!reduce_func) {return std::unexpected("Функция Reduce не может быть пустой");}
        T2 result = start_value;
        for (TreeEnumerator it(*this); it.HasNext(); it.MoveNext()) {
            auto next = reduce_func(result, it.GetCurrent()->get());
            if (!next) {return std::unexpected(next.error());}
            result = std::move(*next);
        }
        return result;
    }

    [[nodiscard]] Result<BinarySearchTree> GetSubtree(const T& item) const {
        if (!IsValidKey(item)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        const Owner& node = FindWith(root, item, [this](const T& key, const T& value) {return CompareKey(key, value);});
        if (!node) {return std::unexpected("Элемент не найден");}

        BinarySearchTree result(compare.get());
        result.root = CopySubtree(*node);
        for (TreeEnumerator it(result); it.HasNext(); it.MoveNext()) {result.size++;}
        return result;
    }

    bool ContainsSubtree(const BinarySearchTree& other) const {
        if (!other.root) {return true;}
        std::reference_wrapper<const Owner> current = root;
        while (current.get()) {
            const Node& node = *current.get();
            int Order = CompareKey(other.root->data, node.data);
            if (Order == 0) {return EqualSubtrees(current.get(), other.root);}
            current = Order < 0 ? node.left : node.right;
        }
        return false;
    }

    bool operator==(const BinarySearchTree& other) const {
        return size == other.size && EqualSubtrees(root, other.root);
    }

    bool operator!=(const BinarySearchTree& other) const {return !(*this == other);}

    [[nodiscard]] Result<BinarySearchTree> operator+(const BinarySearchTree& other) const {
        BinarySearchTree result(compare.get());
        for (TreeEnumerator it(*this); it.HasNext(); it.MoveNext()) {
            if (auto inserted = result.Insert(it.GetCurrent()->get()); !inserted) {return std::unexpected(inserted.error());}
        }
        for (TreeEnumerator it(other); it.HasNext(); it.MoveNext()) {
            const T& value = it.GetCurrent()->get();
            auto present = result.Contains(value);
            if (!present) {return std::unexpected(present.error());}
            if (!*present) {
                if (auto inserted = result.Insert(value); !inserted) {return std::unexpected(inserted.error());}
            }
        }
        return result;
    }

    void Print(std::ostream& stream, int MaxNodes = 60) const {
        int remaining = MaxNodes;
        PrintSubtree(root, stream, 0, 'K', remaining);
        if (remaining == 0) {stream << "... ограничение объёма вывода\n";}
    }

    UnqPtr<IEnumerator<T>> GetEnumerator() const override {
        return UnqPtr<IEnumerator<T>>(new TreeEnumerator(*this));
    }
};

#endif // BINARY_SEARCH_TREE_HPP
