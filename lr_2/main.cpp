#include <cassert>
#include <iostream>
#include <string>

bool isValidInput(int quantity, int capacity) {
    return quantity >= 1 && quantity <= 100000 && capacity >= 1 && capacity <= 500;
}

void packItems(int quantity, int capacity, int& fullBoxes, int& remainder) {
    fullBoxes = capacity > 0 ? quantity / capacity : 0;
    remainder = capacity > 0 ? quantity % capacity : 0;
}

int countDigits(int number) {
    if (number > -10 && number < 10) return 1;
    return 1 + countDigits(number / 10);
}

int nextBatchNumber() {
    static int last = 0;
    return ++last;
}

std::string formatBatchNumber(int number) {
    const int zeros = 5 - countDigits(number);
    return std::string(zeros > 0 ? zeros : 0, '0') + std::to_string(number);
}

void printInvoice(int quantity, int capacity, const std::string& sku = "без артикула") {
    if (!isValidInput(quantity, capacity)) {
        std::cout << "Помилка: некоректні дані (кількість: " << quantity
                  << ", місткість: " << capacity << ")\n";
        return;
    }
    int fullBoxes = 0, remainder = 0;
    packItems(quantity, capacity, fullBoxes, remainder);

    std::cout << "Накладна #" << formatBatchNumber(nextBatchNumber())
              << " | Артикул: " << sku
              << " | Товар: " << quantity << " шт."
              << " | Місткість: " << capacity << " шт./ящ."
              << " | Повних ящиків: " << fullBoxes
              << " | Залишок: " << remainder << " шт.\n";
}

void runTests() {
    assert(isValidInput(100, 12) && isValidInput(1, 1) && isValidInput(100000, 500));
    assert(!isValidInput(0, 10) && !isValidInput(100001, 10) && !isValidInput(-5, 10));
    assert(!isValidInput(10, 0) && !isValidInput(10, 501));

    const int cases[][4] = {{17, 5, 3, 2}, {20, 5, 4, 0}, {4, 5, 0, 4},
                            {1, 1, 1, 0}, {100000, 500, 200, 0}, {10, 0, 0, 0}};
    for (const auto& c : cases) {
        int boxes = -1, rem = -1;
        packItems(c[0], c[1], boxes, rem);
        assert(boxes == c[2] && rem == c[3]);
    }

    const int digits[][2] = {{0, 1}, {1, 1}, {9, 1}, {10, 2}, {99, 2},
                             {100, 3}, {1234, 4}, {12345, 5}, {123456, 6}};
    for (const auto& d : digits) assert(countDigits(d[0]) == d[1]);

    assert(formatBatchNumber(1) == "00001" && formatBatchNumber(42) == "00042");
    assert(formatBatchNumber(999) == "00999" && formatBatchNumber(10000) == "10000");
    assert(formatBatchNumber(123456) == "123456");

    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();
    printInvoice(125, 12, "SKU-104");
    printInvoice(50, 20);
    printInvoice(0, 10, "SKU-000");
    printInvoice(10, 600, "SKU-999");
    printInvoice(100000, 500, "MAX-1");
}
