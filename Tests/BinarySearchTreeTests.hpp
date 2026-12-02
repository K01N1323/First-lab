#ifndef BINARY_SEARCH_TREE_TESTS_HPP
#define BINARY_SEARCH_TREE_TESTS_HPP

#include <initializer_list>
#include <utility>

#include "TestHelpers.hpp"

inline int TestTreeCompareKey(const int& key, const int& value) {
    return key < value ? -1 : key > value ? 1 : 0;
}

inline void TestTreeBasic(int& tests_passed, int& tests_failed) {
    BinarySearchTree<int> tree(TestTreeCompareInt);
    check_tree(tree.IsEmpty() && tree.GetCount() == 0 && !tree.Find(1),
               "Новое дерево пусто", tests_passed, tests_failed);
    check_tree(!std::is_constructible_v<BinarySearchTree<int>, std::nullptr_t>,
               "Пустой компаратор отклонён", tests_passed, tests_failed);
    check_tree(!tree.FindByKey<int>(1, {}),
               "Пустой компаратор ключа отклонён на пустом дереве", tests_passed, tests_failed);
    check_tree(!tree.Remove(1) &&
                   !tree.Get(0),
               "Пустое дерево: удаление и индекс отклонены", tests_passed, tests_failed);
    tree.Insert(4).value();
    check_tree(tree.GetCount() == 1 && tree.Contains(4).value() && tree.Find(4).value() == 4,
               "Одно значение вставлено и найдено", tests_passed, tests_failed);
    check_tree(!tree.Insert(4) && tree.GetCount() == 1,
               "Повторная вставка сохраняет дерево", tests_passed, tests_failed);
    tree.Remove(4).value();
    check_tree(tree.IsEmpty(), "Удаление единственного корня", tests_passed, tests_failed);

    tree = MakeTestTree();
    const BinarySearchTree<int>& constant = tree;
    check_tree(!constant.FindByKey<int>(4, {}) &&
                   !tree.FindByKey<int>(4, {}) &&
                   tree.GetCount() == 7,
               "Пустой компаратор ключа не повреждает заполненное дерево", tests_passed, tests_failed);
    auto found = tree.Find(4);
    auto by_key = tree.FindByKey(7, TestTreeCompareKey);
    check_tree(found.value() == 4 && by_key.value() == 7 && !tree.FindByKey(99, TestTreeCompareKey),
               "Поиск по ключу: найденный и отсутствующий элементы", tests_passed, tests_failed);
    found.value() = 40;
    by_key.value() = 70;
    check_tree(constant.Find(4).value() == 4 && constant.FindByKey(7, TestTreeCompareKey).value() == 7,
               "Изменение результатов поиска сохраняет исходные ключи", tests_passed, tests_failed);
    tree.Remove(1).value();
    check_tree(!tree.Contains(1).value() && tree.Contains(2).value() && tree.GetCount() == 6,
               "Удаление листа", tests_passed, tests_failed);
    tree.Remove(2).value();
    check_tree(tree.Contains(3).value() && *tree.Get(0).value() == 3 && tree.GetCount() == 5,
               "Удаление узла с одним ребёнком", tests_passed, tests_failed);
    tree.Remove(6).value();
    check_tree(tree.Contains(5).value() && tree.Contains(7).value() && tree.GetCount() == 4,
               "Удаление узла с двумя детьми", tests_passed, tests_failed);
    tree.Remove(4).value();
    check_tree(!tree.Contains(4).value() && tree.GetCount() == 3 && *tree.Get(0).value() == 3 && *tree.Get(2).value() == 7,
               "Удаление корня с двумя детьми", tests_passed, tests_failed);
    check_tree(TestError(tree.Remove(99), "Элемент не найден") && !tree.Contains(99).value(),
               "Отсутствующее значение отклонено", tests_passed, tests_failed);
    tree.Clear();
    check_tree(found.value() == 40 && by_key.value() == 70, "Копии переживают очистку дерева", tests_passed, tests_failed);
    tree.Clear();
    check_tree(tree.IsEmpty(), "Повторная очистка", tests_passed, tests_failed);
    tree.Insert(1).value();
    tree.Insert(2).value();
    tree.Remove(1).value();
    check_tree(*tree.Get(0).value() == 2 && tree.GetCount() == 1, "Удаление корня с одним ребёнком", tests_passed, tests_failed);

    tree.Clear();
    int values[] = {8, 4, 12, 10, 11, 14};
    for (int value : values) {tree.Insert(value).value();}
    tree.Remove(8).value();
    bool correct = tree.GetCount() == 5;
    int remaining[] = {4, 10, 11, 12, 14};
    for (int index = 0; index < 5; index++) {correct = correct && *tree.Get(index).value() == remaining[index];}
    check_tree(correct, "Преемник корня с правым ребёнком: parent сохранены", tests_passed, tests_failed);
}

inline void TestTreeCopying(int& tests_passed, int& tests_failed) {
    BinarySearchTree<int> tree = MakeTestTree();
    BinarySearchTree<int> copy(tree);
    check_tree(copy == tree, "Копирование сохраняет форму", tests_passed, tests_failed);
    copy.Remove(2).value();
    check_tree(tree.Contains(2).value() && copy != tree, "Копия независима", tests_passed, tests_failed);
    copy = tree;
    auto& same_tree = copy;
    copy = same_tree;
    check_tree(copy == tree, "Присваивание и самоприсваивание", tests_passed, tests_failed);
    BinarySearchTree<int> moved(std::move(copy));
    copy.Insert(20).value();
    check_tree(moved == tree && copy.GetCount() == 1, "Перемещение и использование источника", tests_passed, tests_failed);
    copy = std::move(moved);
    moved.Insert(30).value();
    copy = std::move(same_tree);
    check_tree(copy == tree && moved.GetCount() == 1, "Перемещающее присваивание и самоперемещение", tests_passed, tests_failed);

    UnqPtr<IEnumerator<int>> it(tree.GetEnumerator());
    bool correct = true;
    for (int value = 1; value <= 7; value++) {
        if (!it->HasNext() || *it->GetCurrent().value() != value) {correct = false; break;}
        it->MoveNext();
    }
    it->MoveNext();
    check_tree(correct && !it->HasNext(), "Перечислитель: ЛКП и конец обхода", tests_passed, tests_failed);
    check_tree(!it->GetCurrent(),
               "Завершённый перечислитель нельзя читать", tests_passed, tests_failed);
    int value = -1;
    check_tree(!it->Next() && !it->TryGetCurrentItem(value) && value == -1,
               "Адаптеры IEnumerator после завершения", tests_passed, tests_failed);
    tree.Clear();
    it = tree.GetEnumerator();
    check_tree(!it->HasNext(), "Перечислитель пустого дерева", tests_passed, tests_failed);
    tree.Insert(5).value();
    it = tree.GetEnumerator();
    check_tree(it->TryGetCurrentItem(value) && value == 5 && *it->GetCurrentItem().value() == 5 && !it->Next(),
               "Адаптеры IEnumerator на одном элементе", tests_passed, tests_failed);
}

inline void TestTreeFunctions(int& tests_passed, int& tests_failed) {
    BinarySearchTree<int> tree = MakeTestTree();
    BinarySearchTree<int> original(tree);
    BinarySearchTree<int> mapped = tree.Map(TestTreeNegate).value();
    bool correct = mapped.GetCount() == 7;
    for (int index = 0; index < 7; index++) {correct = correct && *mapped.Get(index).value() == index - 7;}
    check_tree(correct && TestTreeHeight(mapped) == 3,
               "Map восстанавливает порядок и не строит цепочку", tests_passed, tests_failed);
    mapped.Remove(-1).value();
    check_tree(tree == original, "Map возвращает независимый результат", tests_passed, tests_failed);
    check_tree(!tree.Map(TestTreeConstant) && tree == original,
               "Map отклоняет эквивалентные результаты", tests_passed, tests_failed);
    BinarySearchTree<int> filtered = tree.Where(TestTreeEven).value();
    check_tree(filtered.GetCount() == 3 && *filtered.Get(0).value() == 2 && *filtered.Get(2).value() == 6,
               "Where отбирает подходящие значения", tests_passed, tests_failed);
    filtered.Clear();
    check_tree(tree == original && tree.Where(TestTreeAll).value().GetCount() == 7 && tree.Where(TestTreeNone).value().IsEmpty(),
               "Where: независимость, все и ни одного", tests_passed, tests_failed);
    check_tree(tree.Reduce(TestTreeSum, 10LL) == 38 && tree.Reduce(TestTreeJoin, std::string("ЛКП: ")).value() == "ЛКП: 1 2 3 4 5 6 7 ",
               "Reduce: другой тип результата и порядок ЛКП", tests_passed, tests_failed);
    check_tree(!tree.Map({}) &&
                   !tree.Where({}) &&
                   !tree.Reduce<long long>({}, 0LL),
               "Пустые функции отклонены", tests_passed, tests_failed);
    check_tree(TestError(tree.Map(TestTreeFailMap), "Ошибка функции") &&
                   TestError(tree.Where(TestTreeFailWhere), "Ошибка функции") &&
                   TestError(tree.Reduce(TestTreeFailReduce, 0LL), "Ошибка функции") && tree == original,
               "Ошибки функций сохраняют исходное дерево", tests_passed, tests_failed);
    tree.Clear();
    check_tree(tree.Map(TestTreeNegate).value().IsEmpty() && tree.Where(TestTreeAll).value().IsEmpty() && tree.Reduce(TestTreeSum, 17LL) == 17,
               "Map, Where и Reduce пустого дерева", tests_passed, tests_failed);
    check_tree(!tree.Map({}) &&
                   !tree.Where({}) &&
                   !tree.Reduce<long long>({}, 0LL),
               "Пустые функции отклонены даже на пустом дереве", tests_passed, tests_failed);
}

inline void TestTreeSubtrees(int& tests_passed, int& tests_failed) {
    BinarySearchTree<int> tree = MakeTestTree();
    BinarySearchTree<int> subtree = tree.GetSubtree(2).value();
    BinarySearchTree<int> expected(TestTreeCompareInt);
    for (int value : {2, 1, 3}) {expected.Insert(value).value();}
    check_tree(subtree.GetCount() == 3 && subtree == expected && tree.ContainsSubtree(subtree),
               "Извлечение сохраняет форму и размер", tests_passed, tests_failed);
    check_tree(tree.GetSubtree(4).value() == tree && tree.GetSubtree(1).value().GetCount() == 1,
               "Извлечение корня и листа", tests_passed, tests_failed);
    subtree.Remove(1).value();
    check_tree(tree.Contains(1).value() && !tree.ContainsSubtree(subtree),
               "Извлечённая копия независима; отсутствующий ребёнок значим", tests_passed, tests_failed);
    BinarySearchTree<int> other(TestTreeCompareInt);
    for (int value : {3, 1, 4, 2, 5}) {other.Insert(value).value();}
    subtree.Clear();
    for (int value : {3, 2, 5, 1, 4}) {subtree.Insert(value).value();}
    check_tree(other != subtree && !other.ContainsSubtree(subtree),
               "Те же значения и корень при иной форме не являются поддеревом", tests_passed, tests_failed);
    subtree.Clear();
    check_tree(tree.ContainsSubtree(subtree) && subtree.ContainsSubtree(subtree) && !subtree.ContainsSubtree(tree),
               "Вхождение пустого дерева", tests_passed, tests_failed);
    check_tree(!tree.GetSubtree(99) &&
                   !subtree.GetSubtree(1),
               "Извлечение отсутствующего узла отклонено", tests_passed, tests_failed);
    subtree.Insert(99).value();
    check_tree(!tree.ContainsSubtree(subtree), "Отсутствующий корень поддерева", tests_passed, tests_failed);
}

inline const int* TestTreeValueAddress(const BinarySearchTree<int>& tree, int key) {
    auto it = tree.GetEnumerator();
    while (it->HasNext()) {
        const int* value = it->GetCurrent().value();
        if (*value == key) {return value;}
        it->MoveNext();
    }
    return nullptr;
}

inline void TestTreeRotations(int& tests_passed, int& tests_failed) {
    int values[][3] = {{3, 2, 1}, {1, 2, 3}, {3, 1, 2}, {1, 3, 2}};
    std::string_view names[] = {"LL: правый поворот", "RR: левый поворот", "LR: двойной поворот", "RL: двойной поворот"};
    BinarySearchTree<int> expected(TestTreeCompareInt);
    for (int value : {2, 1, 3}) {expected.Insert(value).value();}

    for (int number = 0; number < 4; number++) {
        BinarySearchTree<int> tree(TestTreeCompareInt);
        tree.Insert(values[number][0]).value();
        tree.Insert(values[number][1]).value();
        const int* first = TestTreeValueAddress(tree, values[number][0]);
        const int* second = TestTreeValueAddress(tree, values[number][1]);
        tree.Insert(values[number][2]).value();
        check_tree(tree == expected && CheckTreeAVL(tree), names[number], tests_passed, tests_failed);
        check_tree(TestTreeValueAddress(tree, values[number][0]) == first && TestTreeValueAddress(tree, values[number][1]) == second,
                   "Поворот сохраняет сами узлы", tests_passed, tests_failed);
    }
}

inline void TestTreeDeletion(int& tests_passed, int& tests_failed) {
    int values[][7] = {{4, 2, 5, 1, 3, 0, 0}, {2, 1, 4, 3, 5, 0, 0},
                      {5, 2, 8, 1, 4, 7, 3}, {5, 2, 8, 3, 6, 9, 7}};
    int counts[] = {5, 5, 7, 7};
    int removed[] = {5, 1, 7, 3};
    int roots[] = {2, 4, 4, 6};
    std::string_view names[] = {"Удаление: правый поворот при нулевом балансе ребёнка",
                          "Удаление: левый поворот при нулевом балансе ребёнка",
                          "Удаление: поворот LR", "Удаление: поворот RL"};
    for (int number = 0; number < 4; number++) {
        BinarySearchTree<int> tree(TestTreeCompareInt);
        for (int index = 0; index < counts[number]; index++) {tree.Insert(values[number][index]).value();}
        tree.Remove(removed[number]).value();
        check_tree(tree.GetSubtree(roots[number]).value() == tree && CheckTreeAVL(tree) && !tree.Contains(removed[number]).value(),
                   names[number], tests_passed, tests_failed);
    }

    BinarySearchTree<int> tree(TestTreeCompareInt);
    for (int value : {8, 4, 12, 2, 6, 10, 14, 11, 13, 15}) {tree.Insert(value).value();}
    const int* successor = TestTreeValueAddress(tree, 10);
    const int* child = TestTreeValueAddress(tree, 11);
    tree.Remove(8).value();
    check_tree(CheckTreeAVL(tree) && tree.GetCount() == 9 && TestTreeValueAddress(tree, 10) == successor && TestTreeValueAddress(tree, 11) == child,
               "Удаление корня: глубокий преемник с правым ребёнком", tests_passed, tests_failed);
    tree.Remove(2).value();
    tree.Remove(6).value();
    tree.Remove(4).value();
    check_tree(CheckTreeAVL(tree), "Подъём от прежнего родителя преемника до нового корня", tests_passed, tests_failed);

    tree.Clear();
    for (int value : {2, 1, 3, 4}) {tree.Insert(value).value();}
    tree.Remove(2).value();
    BinarySearchTree<int> expected(TestTreeCompareInt);
    for (int value : {3, 1, 4}) {expected.Insert(value).value();}
    check_tree(tree == expected && CheckTreeAVL(tree),
               "Удаление корня: преемник является правым ребёнком", tests_passed, tests_failed);
    tree.Remove(3).value();
    tree.Remove(4).value();
    tree.Remove(1).value();
    check_tree(tree.IsEmpty() && CheckTreeAVL(tree), "Удаление до пустого дерева", tests_passed, tests_failed);
}

inline void TestTreeAVL(int& tests_passed, int& tests_failed) {
    BinarySearchTree<int> tree(TestTreeCompareInt);
    check_tree(CheckTreeAVL(tree) && TestTreeHeight(tree) == 0,
               "AVL: пустое дерево имеет высоту 0", tests_passed, tests_failed);
    tree.Insert(0).value();
    check_tree(CheckTreeAVL(tree) && TestTreeHeight(tree) == 1,
               "AVL: лист имеет высоту 1", tests_passed, tests_failed);

    const int count = 30000;
    bool correct = true;
    const int* address = TestTreeValueAddress(tree, 0);
    for (int value = 1; value < count; value++) {
        tree.Insert(value).value();
        if (value % 1000 == 0 && !CheckTreeAVL(tree)) {correct = false; break;}
    }
    check_tree(correct && tree.GetCount() == count && CheckTreeAVL(tree) && TestTreeHeight(tree) <= 22 && TestTreeValueAddress(tree, 0) == address,
               "Возрастающая вставка: небольшая высота, AVL и сохранение узлов", tests_passed, tests_failed);
    if (!correct) {return;}

    std::ostringstream output;
    tree.Print(output, 10);
    check_tree(output.str().size() < 1000 && output.str().find("ограничение") != std::string::npos,
               "Вывод большого AVL-дерева ограничен по числу узлов", tests_passed, tests_failed);

    UnqPtr<IEnumerator<int>> it(tree.GetEnumerator());
    for (int value = 0; value < count; value++) {
        if (!it->HasNext() || *it->GetCurrent().value() != value) {correct = false; break;}
        it->MoveNext();
    }
    check_tree(correct && !it->HasNext(), "Возрастающая вставка: порядок перечислителя и parent", tests_passed, tests_failed);
    it.reset();

    BinarySearchTree<int> copy(tree);
    BinarySearchTree<int> assigned(TestTreeCompareInt);
    assigned = tree;
    check_tree(copy == tree && assigned == tree && CheckTreeAVL(assigned),
               "Копирование и присваивание сохраняют форму большого AVL-дерева", tests_passed, tests_failed);
    for (int value = count; value < count + 100; value++) {copy.Insert(value).value(); assigned.Insert(value).value();}
    for (int value = 0; value < 100; value++) {copy.Remove(value).value(); assigned.Remove(value).value();}
    check_tree(copy == assigned && CheckTreeAVL(copy) && tree.Contains(0).value() && !tree.Contains(count).value(),
               "Высоты копии: последующие вставки и удаления", tests_passed, tests_failed);

    BinarySearchTree<int> subtree = tree.GetSubtree(count / 2).value();
    for (int value = count; value < count + 100; value++) {subtree.Insert(value).value();}
    check_tree(CheckTreeAVL(subtree) && !tree.Contains(count).value(),
               "Высоты извлечённого поддерева и независимость его узлов", tests_passed, tests_failed);
    BinarySearchTree<int> moved(std::move(subtree));
    moved.Insert(count + 100).value();
    check_tree(subtree.IsEmpty() && CheckTreeAVL(moved), "Перемещение передаёт готовые AVL-высоты", tests_passed, tests_failed);

    for (int value = 0; value < count; value++) {
        tree.Remove(value).value();
        if (value % 1000 == 0 && !CheckTreeAVL(tree)) {correct = false; break;}
    }
    check_tree(correct && tree.IsEmpty(), "Удаление возрастающей последовательности с автоматической балансировкой", tests_passed, tests_failed);
}

inline void TestTreeMixedOperations(int& tests_passed, int& tests_failed) {
    BinarySearchTree<int> tree(TestTreeCompareInt);
    bool present[128] = {};
    unsigned int state = 1323;
    int count = 0;
    bool correct = true;

    for (int step = 0; step < 3000; step++) {
        state = state * 1664525u + 1013904223u;
        int value = static_cast<int>((state >> 8) % 128);
        if (state % 2 == 0) {
            if (!present[value]) {tree.Insert(value).value(); present[value] = true; count++;}
            else {correct = correct && !tree.Insert(value);}
        } else {
            if (present[value]) {tree.Remove(value).value(); present[value] = false; count--;}
            else {correct = correct && !tree.Remove(value);}
        }
        if (tree.GetCount() != count || !CheckTreeAVL(tree)) {correct = false; break;}

        UnqPtr<IEnumerator<int>> it(tree.GetEnumerator());
        for (int item = 0; item < 128; item++) {
            if (present[item]) {
                if (!it->HasNext() || *it->GetCurrent().value() != item) {correct = false; break;}
                it->MoveNext();
            }
        }
        if (it->HasNext() || !correct) {correct = false; break;}
    }
    check_tree(correct, "Смешанные операции: AVL, размер и полный порядок после каждого изменения", tests_passed, tests_failed);
}

class TreeTestValue {
public:
    static int alive;
    static int copies_left;
    int key;

    explicit TreeTestValue(int key): key(key) {alive++;}
    TreeTestValue(const TreeTestValue& other): key(other.key) {
        if (copies_left == 0) {throw std::runtime_error("Ошибка копирования");}
        if (copies_left > 0) {copies_left--;}
        alive++;
    }
    ~TreeTestValue() {alive--;}
};

inline int TreeTestValue::alive = 0;
inline int TreeTestValue::copies_left = -1;

inline bool TestTreeCompareValue(const TreeTestValue& first, const TreeTestValue& second) {return first.key < second.key;}
inline TreeTestValue TestTreeMapValue(const TreeTestValue& value) {return TreeTestValue(-value.key);}
inline bool TestTreeWhereValue(const TreeTestValue&) {return true;}
inline int TestTreeReduceValue(const int& sum, const TreeTestValue& value) {return sum + value.key;}
inline int TestTreeComparisonsLeft = -1;
inline bool TestTreeThrowCompare(const int& first, const int& second) {
    if (TestTreeComparisonsLeft == 0) {throw std::runtime_error("Ошибка компаратора");}
    if (TestTreeComparisonsLeft > 0) {TestTreeComparisonsLeft--;}
    return first < second;
}

inline void TestTreeInterfaces(int& tests_passed, int& tests_failed) {
    UnqPtr<ICollection<int>> collection(new BinarySearchTree<int>(MakeTestTree()));
    check_tree(collection->GetCount() == 7 && *collection->Get(0).value() == 1 && *collection->Get(6).value() == 7,
               "ICollection: индекс и размер", tests_passed, tests_failed);
    check_tree(!collection->Get(7) &&
                   !collection->Get(static_cast<std::size_t>(-1)),
               "ICollection: неверные индексы", tests_passed, tests_failed);
    const IEnumerable<int>& enumerable = *collection;
    UnqPtr<IEnumerator<int>> it(enumerable.GetEnumerator());
    check_tree(it->HasNext() && *it->GetCurrent().value() == 1, "IEnumerable: контракт ЛКП", tests_passed, tests_failed);
    BinarySearchTree<int> first = MakeTestTree();
    BinarySearchTree<int> second(TestTreeCompareInt);
    for (int value : {3, 2, 5, 1, 4, 6, 7}) {second.Insert(value).value();}
    check_tree(first != second && !(first == second), "Равные значения иной формы не равны", tests_passed, tests_failed);
    second.Insert(8).value();
    BinarySearchTree<int> united = (first + second).value();
    check_tree(united.GetCount() == 8 && united.Contains(8).value() && first.GetCount() == 7 && second.GetCount() == 8 && TestTreeHeight(united) == 4,
               "Объединение: уникальные элементы, независимость и баланс", tests_passed, tests_failed);
    united.Clear();
    check_tree(first.GetCount() == 7 && (first + first).value().GetCount() == 7,
               "Объединение с собой и независимость результата", tests_passed, tests_failed);
    second.Clear();
    check_tree((first + second).value().GetCount() == 7 && (second + first).value().GetCount() == 7 && (second + second).value().IsEmpty(),
               "Операторы с пустыми деревьями", tests_passed, tests_failed);
    BinarySearchTree<int> reverse(TestTreeCompareReverse);
    reverse.Insert(2).value();
    reverse.Insert(1).value();
    reverse.Insert(3).value();
    BinarySearchTree<int> reverse_copy(reverse);
    check_tree(*reverse.Get(0).value() == 3 && reverse_copy == reverse && *reverse.Map(TestTreeNegate).value().Get(0).value() == -1 &&
                   *reverse.Where(TestTreeAll).value().Get(0).value() == 3 && (reverse + reverse_copy).value().GetCount() == 3,
               "Обратный компаратор: балансировка, копирование, функции и объединение", tests_passed, tests_failed);

    {
        BinarySearchTree<TreeTestValue> custom(TestTreeCompareValue);
        custom.Insert(TreeTestValue(2)).value();
        custom.Insert(TreeTestValue(1)).value();
        custom.Insert(TreeTestValue(3)).value();
        BinarySearchTree<TreeTestValue> mapped = custom.Map(TestTreeMapValue).value();
        check_tree(mapped.Get(0).value()->key == -3 && custom.Reduce(TestTreeReduceValue, 0) == 6 && custom.GetSubtree(TreeTestValue(2)).value().GetCount() == 3,
                   "Тип без конструктора по умолчанию и текстовых операторов", tests_passed, tests_failed);
        BinarySearchTree<TreeTestValue> copy(custom);
        int before = TreeTestValue::alive;
        TreeTestValue::copies_left = 1;
        bool caught = TreeTestThrows<std::runtime_error>([&]() {copy = custom;});
        TreeTestValue::copies_left = -1;
        check_tree(caught && copy == custom && TreeTestValue::alive == before,
                   "Ошибка копирования: прежнее значение и освобождение частичной копии", tests_passed, tests_failed);
        TreeTestValue::copies_left = 1;
        caught = TreeTestThrows<std::runtime_error>([&]() {static_cast<void>(custom.Map(TestTreeMapValue));});
        TreeTestValue::copies_left = -1;
        check_tree(caught && TreeTestValue::alive == before, "Ошибка Map освобождает созданные узлы", tests_passed, tests_failed);
        TreeTestValue::copies_left = 1;
        caught = TreeTestThrows<std::runtime_error>([&]() {static_cast<void>(custom.Where(TestTreeWhereValue));});
        TreeTestValue::copies_left = -1;
        check_tree(caught && TreeTestValue::alive == before, "Ошибка Where освобождает созданные узлы", tests_passed, tests_failed);
        TreeTestValue::copies_left = 1;
        caught = TreeTestThrows<std::runtime_error>([&]() {static_cast<void>(custom + copy);});
        TreeTestValue::copies_left = -1;
        check_tree(caught && TreeTestValue::alive == before, "Ошибка объединения освобождает созданные узлы", tests_passed, tests_failed);
    }
    check_tree(TreeTestValue::alive == 0, "Уничтожение всех пользовательских значений", tests_passed, tests_failed);
    {
        UnqPtr<IEnumerable<TreeTestValue>> interface(new BinarySearchTree<TreeTestValue>(TestTreeCompareValue));
        static_cast<BinarySearchTree<TreeTestValue>&>(*interface).Insert(TreeTestValue(1)).value();
    }
    check_tree(TreeTestValue::alive == 0, "Виртуальное уничтожение через IEnumerable", tests_passed, tests_failed);
    BinarySearchTree<int> throwing(TestTreeThrowCompare);
    throwing.Insert(2).value();
    throwing.Insert(1).value();
    throwing.Insert(3).value();
    BinarySearchTree<int> saved(throwing);
    TestTreeComparisonsLeft = 1;
    bool caught = TreeTestThrows<std::runtime_error>([&]() {static_cast<void>(throwing.Map(TestTreeNegate));});
    TestTreeComparisonsLeft = -1;
    check_tree(caught && throwing == saved, "Ошибка компаратора при вставке результата Map", tests_passed, tests_failed);
}

inline int run_binary_search_tree_tests() {
    int tests_passed = 0;
    int tests_failed = 0;
    std::cout << "\nТестирование BinarySearchTree\n";
    void (*const tests[])(int&, int&) = {TestTreeBasic, TestTreeCopying, TestTreeFunctions, TestTreeSubtrees,
                                 TestTreeRotations, TestTreeDeletion, TestTreeAVL, TestTreeMixedOperations, TestTreeInterfaces};
    std::string_view names[] = {"Базовые операции", "Копирование и перечислитель", "Map, Where, Reduce", "Поддеревья",
                           "Повороты", "AVL-удаление", "AVL на возрастающих данных",
                           "Смешанные операции", "Интерфейсы, операторы и пользовательский тип"};
    for (int number = 0; number < 9; number++) {
        int before = tests_failed;
        std::cout << "\n" << names[number] << "\n";
        try {
            tests[number](tests_passed, tests_failed);
        } catch (const std::exception& Error) {
            check_tree(false, Error.what(), tests_passed, tests_failed);
        } catch (...) {
            check_tree(false, "Неожиданное исключение", tests_passed, tests_failed);
        }
        TreeTestValue::copies_left = -1;
        TestTreeComparisonsLeft = -1;
        std::cout << names[number] << ": провалено " << tests_failed - before << "\n";
    }
    std::cout << "\nBinarySearchTree: успешно " << tests_passed << ", провалено " << tests_failed << "\n";
    return tests_failed;
}

#endif // BINARY_SEARCH_TREE_TESTS_HPP
