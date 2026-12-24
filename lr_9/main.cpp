#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

constexpr int kRows = 10;
constexpr int kSeatsPerRow = 20;
constexpr int kTotalSeats = kRows * kSeatsPerRow;
using Rows = std::array<int, kRows>;

class Session {
public:
    Session(int id, std::string movie, int hall, const Rows& rowSales = {})
        : id_(id), movie_(std::move(movie)), hall_(hall), rowSales_(rowSales) {
        if (!invariantHolds()) throw std::invalid_argument("Некоректні дані сеансу");
    }

    int id() const { return id_; }
    const std::string& movie() const { return movie_; }
    int hall() const { return hall_; }
    int sold() const { return std::accumulate(rowSales_.begin(), rowSales_.end(), 0); }

    int rowSold(int row) const {
        if (row < 0 || row >= kRows) throw std::out_of_range("Некоректний номер ряду");
        return rowSales_[row];
    }

    bool sellTickets(int row, int count) {
        if (row < 0 || row >= kRows || count <= 0 || count > kSeatsPerRow - rowSales_[row]) return false;
        rowSales_[row] += count;
        return true;
    }

    bool invariantHolds() const {
        return id_ > 0 && !movie_.empty() && hall_ >= 1 && hall_ <= 5 &&
               std::all_of(rowSales_.begin(), rowSales_.end(),
                           [](int x) { return x >= 0 && x <= kSeatsPerRow; });
    }

    bool operator==(const Session&) const = default;

private:
    int id_;
    std::string movie_;
    int hall_;
    Rows rowSales_;
};

class Schedule {
public:
    bool add(const Session& session) {
        const auto pos = positionOf(session.id());
        if (matches(pos, session.id())) return false;
        sessions_.insert(sessions_.begin() + pos, session);
        return true;
    }

    std::size_t cancelEmpty() {
        return std::erase_if(sessions_, [](const Session& s) { return s.sold() < kTotalSeats / 10; });
    }

    bool sellTickets(int id, int row, int count) {
        const auto pos = positionOf(id);
        return matches(pos, id) && sessions_[pos].sellTickets(row, count);
    }

    std::vector<Session> rankedBySales() const {
        auto copy = sessions_;
        std::sort(copy.begin(), copy.end(), [](const Session& a, const Session& b) {
            return std::tuple(-a.sold(), a.hall(), a.id()) < std::tuple(-b.sold(), b.hall(), b.id());
        });
        return copy;
    }

    std::optional<Session> findById(int id) const {
        const auto pos = positionOf(id);
        if (!matches(pos, id)) return std::nullopt;
        return sessions_[pos];
    }

    Rows salesByRow() const {
        Rows totals{};
        for (const auto& s : sessions_)
            for (int r = 0; r < kRows; ++r) totals[r] += s.rowSold(r);
        return totals;
    }

    std::size_t countSoldOut() const {
        return std::count_if(sessions_.begin(), sessions_.end(),
                             [](const Session& s) { return s.sold() == kTotalSeats; });
    }

    std::size_t size() const { return sessions_.size(); }
    bool empty() const { return sessions_.empty(); }

    bool invariantHolds() const {
        return std::all_of(sessions_.begin(), sessions_.end(),
                           [](const Session& s) { return s.invariantHolds(); }) &&
               std::adjacent_find(sessions_.begin(), sessions_.end(), [](const Session& a, const Session& b) {
                   return a.id() >= b.id();
               }) == sessions_.end();
    }

private:
    std::ptrdiff_t positionOf(int id) const {
        return std::lower_bound(sessions_.begin(), sessions_.end(), id,
                                [](const Session& s, int value) { return s.id() < value; }) -
               sessions_.begin();
    }

    bool matches(std::ptrdiff_t pos, int id) const {
        return pos < std::ssize(sessions_) && sessions_[pos].id() == id;
    }

    std::vector<Session> sessions_;
};

void printReport(const Schedule& schedule) {
    if (schedule.empty()) {
        std::cout << "Сеансів немає.\n";
        return;
    }
    int number = 0;
    for (const auto& s : schedule.rankedBySales())
        std::cout << ++number << ". [id=" << s.id() << "] " << s.movie() << " | зал " << s.hall()
                  << " | продано: " << s.sold() << '/' << kTotalSeats << '\n';
    std::cout << "Сумарні продажі по рядах:";
    for (int count : schedule.salesByRow()) std::cout << ' ' << count;
    std::cout << "\nКількість аншлагів: " << schedule.countSoldOut() << '\n';
}

Rows filled(int value) {
    Rows rows{};
    rows.fill(value);
    return rows;
}

bool canCreate(int id, const std::string& movie, int hall, const Rows& rows = {}) {
    try {
        return Session(id, movie, hall, rows).invariantHolds();
    } catch (const std::invalid_argument&) {
        return false;
    }
}

bool rowSoldThrows(const Session& s, int row) {
    try {
        (void)s.rowSold(row);
        return false;
    } catch (const std::out_of_range&) {
        return true;
    }
}

void runTests() {
    assert(canCreate(1, "А", 1, filled(0)) && canCreate(2, "Б", 5, filled(20)));
    assert(!canCreate(0, "Нульовий id", 2) && !canCreate(-3, "Мінус id", 2) && !canCreate(3, "", 2));
    assert(!canCreate(3, "Зал 0", 0) && !canCreate(3, "Зал 6", 6));
    assert(!canCreate(3, "Мінус місце", 2, {-1}));
    assert(!canCreate(3, "Понад 20", 2, {0, 0, 0, 0, 0, 0, 0, 0, 0, 21}));

    Schedule sch;
    assert(sch.invariantHolds() && sch.add({10, "А", 1}) && !sch.add({10, "Дублікат", 2}));
    assert(sch.add({2, "Б", 5, filled(20)}) && sch.size() == 2 && sch.invariantHolds());

    Schedule none;
    assert(none.cancelEmpty() == 0 && none.invariantHolds());
    Schedule c;
    assert(c.add({10, "19 місць", 1, {2, 2, 2, 2, 2, 2, 2, 2, 2, 1}}));
    assert(c.add({11, "20 місць", 1, filled(2)}) && c.add({12, "0 місць", 2}));
    assert(c.cancelEmpty() == 2 && c.invariantHolds() && c.size() == 1 && c.findById(11));

    assert(none.rankedBySales().empty());
    Schedule s;
    assert(s.add({4, "Низький", 1, filled(5)}) && s.add({7, "Зал 2 id 7", 2, filled(10)}));
    assert(s.add({3, "Зал 2 id 3", 2, filled(10)}) && s.add({9, "Зал 1", 1, filled(10)}));
    const auto ranked = s.rankedBySales();
    assert(ranked[0].id() == 9 && ranked[1].id() == 3 && ranked[2].id() == 7 && ranked[3].id() == 4);
    assert(s.invariantHolds());

    assert(!none.findById(1));
    for (int id : {3, 7, 9}) assert(s.findById(id) && s.findById(id)->id() == id);
    for (int id : {1, 5, 99}) assert(!s.findById(id));

    assert(none.salesByRow() == filled(0) && none.countSoldOut() == 0);
    Schedule r;
    assert(r.add({1, "Аншлаг", 1, filled(20)}));
    assert(r.add({2, "Майже", 2, {19, 20, 20, 20, 20, 20, 20, 20, 20, 20}}));
    assert(r.add({3, "Малий", 3, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}}));
    const auto totals = r.salesByRow();
    assert(totals[0] == 40 && totals[1] == 42 && totals[9] == 50 && r.countSoldOut() == 1);

    Session one(1, "Тест", 1, {18, 0, 20});
    assert(rowSoldThrows(one, -1) && rowSoldThrows(one, 10));
    assert(!one.sellTickets(-1, 1) && !one.sellTickets(10, 1));
    assert(!one.sellTickets(0, 0) && !one.sellTickets(0, -2));
    assert(!one.sellTickets(0, 3) && !one.sellTickets(2, 1) && one.invariantHolds());
    assert(one.sellTickets(0, 2) && one.rowSold(0) == 20 && one.sold() == 40 && one.invariantHolds());

    assert(!r.sellTickets(99, 0, 1) && !r.sellTickets(2, 0, 2) && r.invariantHolds());
    assert(r.sellTickets(2, 0, 1) && r.invariantHolds() && r.countSoldOut() == 2);

    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();

    Schedule schedule;
    schedule.add({103, "Дюна", 1, filled(20)});
    schedule.add({101, "Інтерстеллар", 3, {10, 12, 15, 14, 16, 10, 8, 9, 11, 5}});
    schedule.add({105, "Оппенгеймер", 2, {10, 12, 15, 14, 16, 10, 8, 9, 11, 5}});
    schedule.add({102, "Короткий тест", 4, {2, 2, 2, 2, 2, 2, 2, 2, 2, 1}});
    schedule.add({104, "Матриця", 5, filled(2)});

    const auto cancelled = schedule.cancelEmpty();
    std::cout << "Скасовано сеансів (< 10 %): " << cancelled << '\n';
    if (schedule.sellTickets(104, 0, 5)) std::cout << "Продано 5 квитків на id=104 (ряд 0)\n";
    std::cout << "\n--- Звіт (рейтинг за продажами) ---\n";
    printReport(schedule);

    const int searchId = 105;
    if (const auto found = schedule.findById(searchId)) {
        std::cout << "\nЗнайдено за id=" << searchId << ": " << found->movie()
                  << " (зал " << found->hall() << ", продано " << found->sold() << ")\n";
    }
    try {
        Session invalid(0, "Поганий сеанс", 1);
    } catch (const std::invalid_argument& e) {
        std::cout << "Некоректний сеанс відхилено: " << e.what() << '\n';
    }
}
