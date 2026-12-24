#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <numeric>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

constexpr int kRows = 10;
constexpr int kTotalSeats = 200;

struct Session {
    int id = 0;
    std::string movie;
    int hall = 1;
    std::array<int, kRows> rowSales{};
    bool operator==(const Session&) const = default;
};

bool isValid(const Session& s) {
    return s.id > 0 && !s.movie.empty() && s.hall >= 1 && s.hall <= 5 &&
           std::all_of(s.rowSales.begin(), s.rowSales.end(), [](int x) { return x >= 0 && x <= 20; });
}

bool add(std::vector<Session>& sessions, const Session& s) {
    const bool duplicate = std::any_of(sessions.begin(), sessions.end(),
                                       [&](const Session& x) { return x.id == s.id; });
    if (!isValid(s) || duplicate) return false;
    sessions.push_back(s);
    return true;
}

int sold(const Session& s) {
    return std::accumulate(s.rowSales.begin(), s.rowSales.end(), 0);
}

std::size_t cancelEmpty(std::vector<Session>& sessions) {
    return std::erase_if(sessions, [](const Session& s) { return sold(s) < kTotalSeats / 10; });
}

bool lessById(const Session& a, const Session& b) {
    return a.id < b.id;
}

void sortBySales(std::vector<Session>& sessions) {
    std::sort(sessions.begin(), sessions.end(), [](const Session& a, const Session& b) {
        return std::tuple(-sold(a), a.hall, a.id) < std::tuple(-sold(b), b.hall, b.id);
    });
}

std::optional<Session> findById(const std::vector<Session>& sortedById, int id) {
    const auto it = std::lower_bound(sortedById.begin(), sortedById.end(), id,
                                     [](const Session& s, int value) { return s.id < value; });
    if (it != sortedById.end() && it->id == id) return *it;
    return std::nullopt;
}

std::array<int, kRows> salesByRow(const std::vector<Session>& sessions) {
    std::array<int, kRows> totals{};
    for (const auto& s : sessions)
        for (std::size_t r = 0; r < totals.size(); ++r) totals[r] += s.rowSales[r];
    return totals;
}

std::size_t countSoldOut(const std::vector<Session>& sessions) {
    return std::count_if(sessions.begin(), sessions.end(),
                         [](const Session& s) { return sold(s) == kTotalSeats; });
}

void printReport(const std::vector<Session>& sessions) {
    if (sessions.empty()) {
        std::cout << "Сеансів немає.\n";
        return;
    }
    int number = 0;
    for (const auto& s : sessions)
        std::cout << ++number << ". [id=" << s.id << "] " << s.movie << " | зал " << s.hall
                  << " | продано: " << sold(s) << '/' << kTotalSeats << '\n';
    std::cout << "Сумарні продажі по рядах:";
    for (int count : salesByRow(sessions)) std::cout << ' ' << count;
    std::cout << "\nКількість аншлагів: " << countSoldOut(sessions) << '\n';
}

std::array<int, kRows> filled(int value) {
    std::array<int, kRows> rows{};
    rows.fill(value);
    return rows;
}

void runTests() {
    std::vector<Session> v;
    assert(add(v, {1, "А", 1, filled(0)}) && add(v, {2, "Б", 5, filled(20)}));
    for (const Session& bad : {Session{1, "Дублікат", 2}, Session{0, "Нульовий id", 2}, Session{-3, "Мінус id", 2},
                               Session{3, "", 2}, Session{3, "Зал 0", 0}, Session{3, "Зал 6", 6},
                               Session{3, "Мінус місце", 2, {-1}},
                               Session{3, "Понад 20", 2, {0, 0, 0, 0, 0, 0, 0, 0, 0, 21}}})
        assert(!add(v, bad));

    std::vector<Session> none;
    assert(cancelEmpty(none) == 0);
    std::vector<Session> c;
    assert(add(c, {10, "19 місць", 1, {2, 2, 2, 2, 2, 2, 2, 2, 2, 1}}));
    assert(add(c, {11, "20 місць", 1, filled(2)}) && add(c, {12, "0 місць", 2}));
    assert(cancelEmpty(c) == 2 && c.size() == 1 && c[0].id == 11);

    sortBySales(none);
    std::vector<Session> s;
    assert(add(s, {4, "Низький", 1, filled(5)}) && add(s, {7, "Зал 2 id 7", 2, filled(10)}));
    assert(add(s, {3, "Зал 2 id 3", 2, filled(10)}) && add(s, {9, "Зал 1", 1, filled(10)}));
    sortBySales(s);
    assert(s[0].id == 9 && s[1].id == 3 && s[2].id == 7 && s[3].id == 4);

    assert(!findById(none, 1));
    std::sort(s.begin(), s.end(), lessById);
    for (int id : {3, 7, 9}) assert(findById(s, id) && findById(s, id)->id == id);
    for (int id : {1, 5, 99}) assert(!findById(s, id));

    assert(salesByRow(none) == filled(0) && countSoldOut(none) == 0);
    std::vector<Session> r;
    assert(add(r, {1, "Аншлаг", 1, filled(20)}));
    assert(add(r, {2, "Майже", 2, {19, 20, 20, 20, 20, 20, 20, 20, 20, 20}}));
    assert(add(r, {3, "Малий", 3, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}}));
    const auto totals = salesByRow(r);
    assert(totals[0] == 40 && totals[1] == 42 && totals[9] == 50);
    assert(sold(r[0]) == 200 && sold(r[1]) == 199 && sold(r[2]) == 55 && countSoldOut(r) == 1);

    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();

    std::vector<Session> sessions;
    add(sessions, {103, "Дюна", 1, filled(20)});
    add(sessions, {101, "Інтерстеллар", 3, {10, 12, 15, 14, 16, 10, 8, 9, 11, 5}});
    add(sessions, {105, "Оппенгеймер", 2, {10, 12, 15, 14, 16, 10, 8, 9, 11, 5}});
    add(sessions, {102, "Короткий тест", 4, {2, 2, 2, 2, 2, 2, 2, 2, 2, 1}});
    add(sessions, {104, "Матриця", 5, filled(2)});

    const auto cancelled = cancelEmpty(sessions);
    std::cout << "Скасовано сеансів (< 10 %): " << cancelled << '\n';
    sortBySales(sessions);
    std::cout << "\n--- Звіт після сортування ---\n";
    printReport(sessions);

    auto byId = sessions;
    std::sort(byId.begin(), byId.end(), lessById);
    const int searchId = 105;
    if (const auto found = findById(byId, searchId)) {
        std::cout << "\nЗнайдено за id=" << searchId << ": " << found->movie
                  << " (зал " << found->hall << ", продано " << sold(*found) << ")\n";
    } else {
        std::cout << "\nСеанс з id=" << searchId << " не знайдено\n";
    }
}
