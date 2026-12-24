#include <algorithm>
#include <cassert>
#include <deque>
#include <iostream>
#include <iterator>
#include <map>
#include <string>

struct Batch {
    std::string sku;
    int quantity = 0;
    int arrivalDay = 1;
    bool operator==(const Batch&) const = default;
};

using Warehouse = std::map<std::string, std::deque<Batch>>;

bool isValidBatch(const Batch& b) {
    return !b.sku.empty() && b.quantity >= 1 && b.quantity <= 10000 &&
           b.arrivalDay >= 1 && b.arrivalDay <= 366;
}

bool receive(Warehouse& warehouse, const Batch& batch) {
    if (!isValidBatch(batch)) return false;
    warehouse[batch.sku].push_back(batch);
    return true;
}

long long total(const std::deque<Batch>& batches) {
    long long sum = 0;
    for (const auto& b : batches) sum += b.quantity;
    return sum;
}

long long ship(Warehouse& warehouse, const std::string& sku, int amount) {
    const auto it = warehouse.find(sku);
    if (amount <= 0 || it == warehouse.end()) return 0;

    auto& queue = it->second;
    long long shipped = 0;
    while (amount > 0 && !queue.empty()) {
        const int taken = std::min(amount, queue.front().quantity);
        queue.front().quantity -= taken;
        amount -= taken;
        shipped += taken;
        if (queue.front().quantity == 0) queue.pop_front();
    }
    if (queue.empty()) warehouse.erase(it);
    return shipped;
}

long long stock(const Warehouse& warehouse, const std::string& sku) {
    const auto it = warehouse.find(sku);
    return it == warehouse.end() ? 0 : total(it->second);
}

long long writeOff(Warehouse& warehouse, int beforeDay) {
    long long writtenOff = 0;
    for (auto& [sku, batches] : warehouse) {
        std::erase_if(batches, [&](const Batch& b) {
            if (b.arrivalDay >= beforeDay) return false;
            writtenOff += b.quantity;
            return true;
        });
    }
    std::erase_if(warehouse, [](const auto& entry) { return entry.second.empty(); });
    return writtenOff;
}

void printReport(const Warehouse& warehouse) {
    if (warehouse.empty()) {
        std::cout << "Склад порожній.\n";
        return;
    }
    for (const auto& [sku, batches] : warehouse)
        std::cout << sku << ": залишок " << total(batches)
                  << " шт., найстаріша партія — день " << batches.front().arrivalDay << '\n';
}

void runTests() {
    Warehouse w;
    for (const Batch& bad : {Batch{"", 10, 1}, Batch{"A", 0, 1}, Batch{"A", 10001, 1}, Batch{"A", -5, 1},
                             Batch{"A", 10, 0}, Batch{"A", 10, 367}, Batch{"A", 10, -1}})
        assert(!receive(w, bad));
    assert(w.empty());
    assert(receive(w, {"A", 1, 1}) && receive(w, {"A", 10000, 366}) && w.size() == 1);

    assert(stock(w, "A") == 10001 && stock(w, "MISSING") == 0 && w.size() == 1);

    assert(ship(w, "MISSING", 10) == 0 && w.size() == 1);
    assert(ship(w, "A", 0) == 0 && ship(w, "A", -3) == 0 && stock(w, "A") == 10001);
    assert(ship(w, "A", 1) == 1 && stock(w, "A") == 10000);
    assert(w.at("A").front().arrivalDay == 366);
    assert(ship(w, "A", 20000) == 10000 && stock(w, "A") == 0 && w.empty());

    assert(receive(w, {"B", 30, 10}) && receive(w, {"B", 50, 15}) && receive(w, {"B", 40, 20}));
    assert(ship(w, "B", 45) == 45 && stock(w, "B") == 75);
    assert(w.at("B").front().arrivalDay == 15 && w.at("B").front().quantity == 35);

    Warehouse none;
    assert(writeOff(none, 100) == 0);
    Warehouse e;
    assert(receive(e, {"C", 20, 5}) && receive(e, {"C", 30, 10}) && receive(e, {"C", 40, 12}));
    assert(receive(e, {"A", 15, 9}) && receive(e, {"D", 50, 20}));
    assert(writeOff(e, 10) == 35 && !e.contains("A"));
    assert(stock(e, "C") == 70 && e.at("C").front().arrivalDay == 10 && stock(e, "D") == 50);
    assert(e.begin()->first == "C" && std::next(e.begin())->first == "D");

    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();

    Warehouse warehouse;
    for (const Batch& b : {Batch{"BOLT-M8", 100, 5}, Batch{"BOLT-M8", 250, 12}, Batch{"NUT-M8", 400, 3},
                           Batch{"WASHER", 150, 20}, Batch{"BOLT-M8", 50, 18}})
        receive(warehouse, b);

    std::cout << "--- Початковий склад ---\n";
    printReport(warehouse);
    const auto shipped = ship(warehouse, "BOLT-M8", 180);
    std::cout << "\nВідвантажено BOLT-M8: " << shipped << " шт.\n";
    const auto expired = writeOff(warehouse, 10);
    std::cout << "Списано партій (день < 10): " << expired << " шт.\n";
    std::cout << "\n--- Склад після операцій ---\n";
    printReport(warehouse);
    const auto unknown = stock(warehouse, "UNKNOWN");
    std::cout << "\nЗалишок відсутнього артикулу UNKNOWN: " << unknown
              << " (артикулів на складі: " << warehouse.size() << ")\n";
}
