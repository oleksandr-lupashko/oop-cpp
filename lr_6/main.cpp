#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <utility>

constexpr std::size_t kMaxSize = 500;

struct Item {
    std::string name;
    int quantity = 1;
    long long priceKop = 0;
    bool operator==(const Item&) const = default;
};

struct ShoppingList {
    std::unique_ptr<Item[]> data;
    std::size_t size = 0;
    std::size_t capacity = 0;
    std::size_t reallocations = 0;
};

long long cost(const Item& item) {
    return item.quantity * item.priceKop;
}

bool isValidItem(const Item& item) {
    return !item.name.empty() && item.quantity >= 1 && item.quantity <= 100 && item.priceKop >= 0;
}

bool init(ShoppingList& list, std::size_t capacity) {
    if (capacity < 1 || capacity > 50) return false;
    list = {std::make_unique<Item[]>(capacity), 0, capacity, 0};
    return true;
}

bool push(ShoppingList& list, const Item& item) {
    if (!list.data || list.size >= kMaxSize || !isValidItem(item)) return false;
    if (list.size == list.capacity) {
        const std::size_t capacity = std::min(list.capacity + 4, kMaxSize);
        auto bigger = std::make_unique<Item[]>(capacity);
        std::move(list.data.get(), list.data.get() + list.size, bigger.get());
        list.data = std::move(bigger);
        list.capacity = capacity;
        ++list.reallocations;
    }
    list.data[list.size++] = item;
    return true;
}

const Item* findByName(const ShoppingList& list, const std::string& name) {
    for (std::size_t i = 0; i < list.size; ++i)
        if (list.data[i].name == name) return &list.data[i];
    return nullptr;
}

Item* findByName(ShoppingList& list, const std::string& name) {
    return const_cast<Item*>(findByName(std::as_const(list), name));
}

std::size_t mergeSame(ShoppingList& list) {
    std::size_t write = 0;
    for (std::size_t read = 0; read < list.size; ++read) {
        std::size_t k = 0;
        while (k < write && list.data[k].name != list.data[read].name) ++k;
        if (k < write) {
            list.data[k].quantity += list.data[read].quantity;
        } else {
            if (write != read) list.data[write] = std::move(list.data[read]);
            ++write;
        }
    }
    const std::size_t removed = list.size - write;
    list.size = write;
    return removed;
}

long long total(const ShoppingList& list) {
    long long sum = 0;
    for (std::size_t i = 0; i < list.size; ++i) sum += cost(list.data[i]);
    return sum;
}

std::optional<Item> mostExpensive(const ShoppingList& list) {
    if (list.size == 0) return std::nullopt;
    return *std::max_element(list.data.get(), list.data.get() + list.size,
                             [](const Item& a, const Item& b) { return cost(a) < cost(b); });
}

void printReport(const ShoppingList& list) {
    std::cout << "size " << list.size << ", capacity " << list.capacity
              << ", перевиділень " << list.reallocations << '\n';
    for (std::size_t i = 0; i < list.size; ++i) {
        const Item& it = list.data[i];
        std::cout << "  " << (i + 1) << ". " << it.name << " | " << it.quantity << " шт. x "
                  << it.priceKop << " коп. = " << cost(it) << " коп.\n";
    }
    std::cout << "Загальна сума: " << total(list) << " коп.\n";
    if (const auto best = mostExpensive(list)) {
        std::cout << "Найдорожча позиція: " << best->name << " (" << best->quantity << " x "
                  << best->priceKop << " = " << cost(*best) << " коп.)\n";
    } else {
        std::cout << "Найдорожча позиція: список порожній\n";
    }
}

void runTests() {
    ShoppingList list;
    assert(!push(list, {"Тест", 1, 100}));
    assert(!init(list, 0) && !init(list, 51) && init(list, 50));
    assert(list.size == 0 && list.capacity == 50 && list.reallocations == 0);
    assert(push(list, {"Сіль", 1, 1500}) && init(list, 2));
    assert(list.size == 0 && list.capacity == 2 && list.reallocations == 0);

    for (const Item& bad : {Item{"", 1, 100}, Item{"Вода", 0, 100}, Item{"Вода", 101, 100}, Item{"Вода", 1, -1}})
        assert(!push(list, bad));

    assert(push(list, {"A", 1, 100}) && push(list, {"B", 2, 200}));
    assert(list.capacity == 2 && list.reallocations == 0);
    assert(push(list, {"C", 1, 300}) && list.capacity == 6 && list.reallocations == 1);
    assert(push(list, {"D", 1, 400}) && push(list, {"E", 1, 500}) && push(list, {"F", 1, 600}));
    assert(list.capacity == 6 && list.reallocations == 1);
    assert(push(list, {"G", 1, 700}));
    assert(list.size == 7 && list.capacity == 10 && list.reallocations == 2);

    Item* found = findByName(list, "B");
    assert(found && found->quantity == 2);
    found->quantity = 5;
    const ShoppingList& view = list;
    assert(findByName(view, "B") && findByName(view, "B")->quantity == 5);
    assert(!findByName(list, "Немає") && !findByName(view, "Немає"));

    ShoppingList m;
    assert(init(m, 4) && mergeSame(m) == 0);
    assert(push(m, {"Яблуко", 2, 300}) && push(m, {"Груша", 1, 500}) && mergeSame(m) == 0);
    assert(push(m, {"Яблуко", 4, 300}) && push(m, {"Слива", 1, 700}) && push(m, {"Груша", 3, 500}));
    const auto capacity = m.capacity;
    assert(mergeSame(m) == 2 && m.size == 3 && m.capacity == capacity);
    assert((m.data[0] == Item{"Яблуко", 6, 300}));
    assert((m.data[1] == Item{"Груша", 4, 500}));
    assert((m.data[2] == Item{"Слива", 1, 700}));

    ShoppingList empty;
    assert(init(empty, 1) && total(empty) == 0 && !mostExpensive(empty));
    assert(total(m) == 4500);
    assert((mostExpensive(m) == Item{"Груша", 4, 500}));

    ShoppingList full;
    assert(init(full, 50));
    for (std::size_t i = 0; i < kMaxSize; ++i) assert(push(full, {"Item" + std::to_string(i), 1, 10}));
    assert(full.size == kMaxSize && full.capacity == kMaxSize);
    assert(!push(full, {"Extra", 1, 10}));

    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();

    ShoppingList list;
    if (!init(list, 2)) {
        std::cout << "Помилка ініціалізації списку\n";
        return 1;
    }
    for (const Item& item : {Item{"Хліб", 1, 2500}, Item{"Молоко", 2, 4200}, Item{"Хліб", 3, 2500},
                             Item{"Сир", 1, 14500}, Item{"Молоко", 1, 4200}})
        push(list, item);

    std::cout << "--- До об'єднання ---\n";
    printReport(list);
    const auto merged = mergeSame(list);
    std::cout << "\nОб'єднано (видалено дублікатів): " << merged << "\n\n";
    std::cout << "--- Після об'єднання ---\n";
    printReport(list);

    if (const Item* found = findByName(list, "Хліб")) {
        std::cout << "\nЗнайдено: " << found->name << ", кількість: " << found->quantity << '\n';
    }
}
