#ifndef BINARY_SEARCH_TREE_HPP
#define BINARY_SEARCH_TREE_HPP

#include <cmath>
#include <functional>
#include <iomanip>
#include <limits>
#include <memory>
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

    struct Node {
        T data;
        Owner left;
        Owner right;
        Node* parent;
        int height = 1;

        explicit Node(const T& value, Node* ParentNode): data(value), parent(ParentNode) {}
    };

    Owner root;
    int size = 0;
    Comparator* compare;

    template <typename TValue>
    static bool IsValidKey(const TValue& item) {
        if constexpr (std::is_floating_point_v<TValue>) {return !std::isnan(item);}
        return true;
    }

    static int GetHeight(const Owner& link) {return link ? link->height : 0;}

    static void UpdateHeight(Node& node) {
        int LeftHeight = GetHeight(node.left);
        int RightHeight = GetHeight(node.right);
        node.height = (LeftHeight > RightHeight ? LeftHeight : RightHeight) + 1;
    }

    Owner& GetOwner(Node& node) {
        if (!node.parent) {return root;}
        Node& parent = *node.parent;
        return parent.left.get() == &node ? parent.left : parent.right;
    }

    static void RotateLeft(Owner& link) {
        Owner node = std::move(link);
        Owner NewRoot = std::move(node->right);

        node->right = std::move(NewRoot->left);
        if (node->right) {node->right->parent = node.get();}

        NewRoot->parent = node->parent;
        node->parent = NewRoot.get();
        UpdateHeight(*node);
        NewRoot->left = std::move(node);
        UpdateHeight(*NewRoot);
        link = std::move(NewRoot);
    }

    static void RotateRight(Owner& link) {
        Owner node = std::move(link);
        Owner NewRoot = std::move(node->left);

        node->left = std::move(NewRoot->right);
        if (node->left) {node->left->parent = node.get();}

        NewRoot->parent = node->parent;
        node->parent = NewRoot.get();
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

    void BalanceToRoot(Node* node) {
        while (node) {
            Owner& link = GetOwner(*node);
            BalanceNode(link);
            node = link->parent;
        }
    }

    // Возвращаю место ключа: владельца найденного узла или пустую ветвь.
    Owner& FindLink(const T& item, Node*& parent) {
        Owner* link = &root;
        while (*link) {
            Node& node = **link;
            if (compare(item, node.data)) {link = &node.left;}
            else if (compare(node.data, item)) {link = &node.right;}
            else {break;}
            parent = &node;
        }
        return *link;
    }

    template <typename TKey, typename TCompare>
    const Node* FindNode(const TKey& key, const TCompare& comparator) const {
        const Node* node = root.get();
        while (node) {
            int order = comparator(key, node->data);
            if (order == 0) {break;}
            node = order < 0 ? node->left.get() : node->right.get();
        }
        return node;
    }

    const Node* FindNode(const T& item) const {
        return FindNode(item, [this](const T& key, const T& value) {return CompareKey(key, value);});
    }

    int CompareKey(const T& key, const T& value) const {
        if (compare(key, value)) {return -1;}
        if (compare(value, key)) {return 1;}
        return 0;
    }

    static Owner CopySubtree(const Node& node, Node* parent = nullptr) {
        Owner copy(new Node(node.data, parent));
        copy->height = node.height;
        if (node.left) {copy->left = CopySubtree(*node.left, copy.get());}
        if (node.right) {copy->right = CopySubtree(*node.right, copy.get());}
        return copy;
    }

    bool EqualSubtrees(const Node* first, const Node* second) const {
        if (!first || !second) {return !first && !second;}
        if (compare(first->data, second->data) || compare(second->data, first->data)) {return false;}
        return EqualSubtrees(first->left.get(), second->left.get()) && EqualSubtrees(first->right.get(), second->right.get());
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
        const Node* CurrentNode;

        void GoLeft() {
            while (CurrentNode && CurrentNode->left) {CurrentNode = CurrentNode->left.get();}
        }

    public:
        explicit TreeEnumerator(const BinarySearchTree<T>& tree): CurrentNode(tree.root.get()) {GoLeft();}

        Result<const T*> GetCurrent() const override {
            if (!CurrentNode) {return std::unexpected("Перечислитель находится за границами дерева");}
            return std::addressof(CurrentNode->data);
        }

        void MoveNext() override {
            if (!CurrentNode) {return;}
            const Node& node = *CurrentNode;
            if (node.right) {
                CurrentNode = node.right.get();
                GoLeft();
            } else {
                const Node* parent = node.parent;
                while (parent && parent->right.get() == CurrentNode) {
                    CurrentNode = parent;
                    parent = parent->parent;
                }
                CurrentNode = parent;
            }
        }

        bool HasNext() const override {return CurrentNode != nullptr;}
    };

public:
    explicit BinarySearchTree(Comparator& comparator) noexcept: compare(&comparator) {}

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
        return FindNode(item) != nullptr;
    }

    [[nodiscard]] Result<T> Find(const T& item) const {
        if (!IsValidKey(item)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        const Node* node = FindNode(item);
        if (!node) {return std::unexpected("Элемент не найден");}
        return node->data;
    }

    template <typename TKey>
    using KeyComparator = std::function<int(const TKey&, const T&)>;

    // Ищу по ключу без создания временного значения T.
    template <typename TKey>
    [[nodiscard]] Result<T> FindByKey(const TKey& key, const std::type_identity_t<KeyComparator<TKey>>& comparator) const {
        if (!comparator) {return std::unexpected("Компаратор ключа не может быть пустым");}
        if (!IsValidKey(key)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        const Node* node = FindNode(key, comparator);
        if (!node) {return std::unexpected("Элемент не найден");}
        return node->data;
    }

    [[nodiscard]] Result<void> Insert(const T& item) {
        if (!IsValidKey(item)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        Node* parent = nullptr;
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
        Node* parent = nullptr;
        Owner& link = FindLink(item, parent);
        if (!link) {return std::unexpected("Элемент не найден");}

        Owner removed = std::move(link);
        Node* BalanceStart = parent;

        if (!removed->left) {link = std::move(removed->right);}
        else if (!removed->right) {link = std::move(removed->left);}
        else {
            Owner* minimum = &removed->right;
            while ((*minimum)->left) {minimum = &(*minimum)->left;}

            bool Immediate = minimum == &removed->right;
            Owner successor = std::move(*minimum);
            BalanceStart = Immediate ? successor.get() : successor->parent;
            *minimum = std::move(successor->right);
            if (*minimum) {(*minimum)->parent = successor->parent;}

            successor->left = std::move(removed->left);
            successor->left->parent = successor.get();
            successor->right = std::move(removed->right);
            if (successor->right) {successor->right->parent = successor.get();}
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

    [[nodiscard]] Result<const T*> Get(std::size_t index) const override {
        if (index >= static_cast<std::size_t>(size)) {return std::unexpected("Индекс вне дерева");}
        TreeEnumerator it(*this);
        for (std::size_t number = 0; number < index; number++) {it.MoveNext();}
        return it.GetCurrent();
    }

    [[nodiscard]] Result<BinarySearchTree> Map(const std::function<Result<T>(const T&)>& mapper) const {
        if (!mapper) {return std::unexpected("Функция Map не может быть пустой");}
        BinarySearchTree result(*compare);
        for (TreeEnumerator it(*this); it.HasNext(); it.MoveNext()) {
            auto value = mapper(**it.GetCurrent());
            if (!value) {return std::unexpected(value.error());}
            if (auto inserted = result.Insert(*value); !inserted) {return std::unexpected(inserted.error());}
        }
        return result;
    }

    [[nodiscard]] Result<BinarySearchTree> Where(const std::function<Result<bool>(const T&)>& where) const {
        if (!where) {return std::unexpected("Функция Where не может быть пустой");}
        BinarySearchTree result(*compare);
        for (TreeEnumerator it(*this); it.HasNext(); it.MoveNext()) {
            const T& value = **it.GetCurrent();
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
            auto next = reduce_func(result, **it.GetCurrent());
            if (!next) {return std::unexpected(next.error());}
            result = std::move(*next);
        }
        return result;
    }

    [[nodiscard]] Result<BinarySearchTree> GetSubtree(const T& item) const {
        if (!IsValidKey(item)) {return std::unexpected("NaN нельзя использовать как ключ дерева");}
        const Node* node = FindNode(item);
        if (!node) {return std::unexpected("Элемент не найден");}

        BinarySearchTree result(*compare);
        result.root = CopySubtree(*node);
        for (TreeEnumerator it(result); it.HasNext(); it.MoveNext()) {result.size++;}
        return result;
    }

    bool ContainsSubtree(const BinarySearchTree& other) const {
        if (!other.root) {return true;}
        return EqualSubtrees(FindNode(other.root->data), other.root.get());
    }

    bool operator==(const BinarySearchTree& other) const {
        return size == other.size && EqualSubtrees(root.get(), other.root.get());
    }

    bool operator!=(const BinarySearchTree& other) const {return !(*this == other);}

    [[nodiscard]] Result<BinarySearchTree> operator+(const BinarySearchTree& other) const {
        BinarySearchTree result(*compare);
        for (TreeEnumerator it(*this); it.HasNext(); it.MoveNext()) {
            if (auto inserted = result.Insert(**it.GetCurrent()); !inserted) {return std::unexpected(inserted.error());}
        }
        for (TreeEnumerator it(other); it.HasNext(); it.MoveNext()) {
            const T& value = **it.GetCurrent();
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
