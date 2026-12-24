#include <algorithm>
#include <cassert>
#include <iostream>

constexpr int kDefaultBonus = 5;

struct Range {
    const int* first = nullptr;
    const int* last = nullptr;
};

bool isValidSeries(const int* begin, const int* end) {
    if (!begin || !end || begin > end) return false;
    return std::all_of(begin, end, [](int x) { return x >= 0 && x <= 100; });
}

const int* findMin(const int* begin, const int* end) {
    if (!begin || !end || begin >= end) return nullptr;
    return std::min_element(begin, end);
}

const int* findFirstFail(const int* begin, const int* end) {
    if (!begin || !end || begin >= end) return end;
    return std::find_if(begin, end, [](int x) { return x < 60; });
}

Range longestExcellent(const int* begin, const int* end) {
    if (!begin || !end) return {};
    Range best{begin, begin};
    const int* start = nullptr;
    for (const int* p = begin; p < end; ++p) {
        if (*p < 90) {
            start = nullptr;
            continue;
        }
        if (!start) start = p;
        if (p + 1 - start > best.last - best.first) best = {start, p + 1};
    }
    return best;
}

int addBonus(int* begin, int* end, int bonus = kDefaultBonus) {
    if (!begin || !end || begin >= end || bonus <= 0) return 0;
    int changed = 0;
    for (int* p = begin; p != end; ++p) {
        const int updated = std::min(*p + bonus, 100);
        if (updated != *p) {
            *p = updated;
            ++changed;
        }
    }
    return changed;
}

void printReport(const int* begin, const int* end) {
    if (!isValidSeries(begin, end)) {
        std::cout << "Помилка: некоректний ряд оцінок\n";
        return;
    }
    if (begin == end) {
        std::cout << "Ряд порожній\n";
        return;
    }

    const int* min = findMin(begin, end);
    std::cout << "Найнижча оцінка: " << *min << ", індекс " << (min - begin) << '\n';

    const int* fail = findFirstFail(begin, end);
    if (fail != end) {
        std::cout << "Перша незадовільна (< 60): " << *fail << ", індекс " << (fail - begin) << '\n';
    } else {
        std::cout << "Незадовільних оцінок немає\n";
    }

    const Range best = longestExcellent(begin, end);
    const auto length = best.last - best.first;
    if (length > 0) {
        std::cout << "Найдовша серія >= 90: індекси " << (best.first - begin) << "–"
                  << (best.last - begin - 1) << " (" << length << " оцін.)\n";
    } else {
        std::cout << "Серій оцінок >= 90 немає\n";
    }
}

void runTests() {
    const int valid[] = {0, 60, 100, 75};
    const int empty[] = {0};
    assert(isValidSeries(valid, valid + 4) && isValidSeries(empty, empty));
    assert(!isValidSeries(nullptr, valid + 4) && !isValidSeries(valid, nullptr));
    assert(!isValidSeries(valid + 3, valid));
    const int low[] = {50, -1, 80}, high[] = {50, 101, 80};
    assert(!isValidSeries(low, low + 3) && !isValidSeries(high, high + 3));

    const int mins[] = {80, 50, 50, 90};
    assert(findMin(mins, mins + 4) == mins + 1 && findMin(mins, mins + 1) == mins);
    assert(!findMin(empty, empty) && !findMin(nullptr, nullptr));

    const int fails[] = {60, 75, 59, 40, 100};
    assert(findFirstFail(fails, fails + 5) == fails + 2);
    assert(findFirstFail(fails, fails + 2) == fails + 2);
    assert(findFirstFail(empty, empty) == empty && !findFirstFail(nullptr, nullptr));

    const int none[] = {50, 89, 70};
    Range r = longestExcellent(none, none + 3);
    assert(r.first == r.last);
    const int all[] = {90, 95, 100};
    r = longestExcellent(all, all + 3);
    assert(r.first == all && r.last == all + 3);
    const int tie[] = {92, 95, 89, 90, 100};
    r = longestExcellent(tie, tie + 5);
    assert(r.first == tie && r.last == tie + 2);
    const int second[] = {90, 91, 80, 92, 93, 94};
    r = longestExcellent(second, second + 6);
    assert(r.first == second + 3 && r.last == second + 6);
    r = longestExcellent(empty, empty);
    assert(r.first == r.last);
    r = longestExcellent(nullptr, nullptr);
    assert(!r.first && !r.last);

    int data[] = {0, 55, 95, 98, 100};
    assert(addBonus(data, data + 5) == 4);
    const int expected[] = {5, 60, 100, 100, 100};
    assert(std::equal(data, data + 5, expected));
    assert(addBonus(nullptr, nullptr) == 0);

    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();

    int scores[] = {75, 58, 92, 95, 58, 90, 96, 100};
    int* begin = scores;
    int* end = scores + std::size(scores);

    std::cout << "--- До бонусу ---\n";
    printReport(begin, end);
    const int changed = addBonus(begin, end);
    std::cout << "\nДодано бонус +" << kDefaultBonus << ", змінено оцінок: " << changed << '\n';
    std::cout << "\n--- Після бонусу ---\n";
    printReport(begin, end);
}
