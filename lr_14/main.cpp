#include <algorithm>
#include <cstddef>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

class TimeSlot {
public:
    static std::optional<TimeSlot> make(int begin, int end) noexcept {
        if (begin < 480 || end > 1200 || begin >= end) return std::nullopt;
        return TimeSlot(begin, end);
    }
    int begin() const noexcept { return begin_; }
    int end() const noexcept { return end_; }
    int duration() const noexcept { return end_ - begin_; }
    bool overlaps(const TimeSlot& o) const noexcept { return begin_ < o.end_ && o.begin_ < end_; }
    int overlapMinutes(const TimeSlot& o) const noexcept {
        return std::max(0, std::min(end_, o.end_) - std::max(begin_, o.begin_));
    }
    bool operator==(const TimeSlot&) const = default;

private:
    TimeSlot(int begin, int end) noexcept : begin_(begin), end_(end) {}
    int begin_;
    int end_;
};

enum class BookingResult { success, invalid_id, duplicate, missing, conflict };

const char* resultText(BookingResult result) noexcept {
    switch (result) {
        case BookingResult::success: return "success";
        case BookingResult::invalid_id: return "invalid_id";
        case BookingResult::duplicate: return "duplicate";
        case BookingResult::missing: return "missing";
        case BookingResult::conflict: return "conflict";
    }
    return "unknown";
}

struct Reservation {
    int id;
    TimeSlot slot;
    std::string rescheduleReason;
    bool operator==(const Reservation&) const = default;
};

class Bookings {
public:
    BookingResult reserve(int id, TimeSlot slot) {
        if (id <= 0) return BookingResult::invalid_id;
        if (indexOf(id)) return BookingResult::duplicate;
        if (conflicts(slot, id)) return BookingResult::conflict;
        rows_.push_back({id, slot, ""});
        return BookingResult::success;
    }

    BookingResult reschedule(int id, TimeSlot slot, std::string reason = "") {
        if (id <= 0) return BookingResult::invalid_id;
        const auto index = indexOf(id);
        if (!index) return BookingResult::missing;
        if (conflicts(slot, id)) return BookingResult::conflict;
        rows_[*index].slot = slot;
        rows_[*index].rescheduleReason = std::move(reason);
        return BookingResult::success;
    }

    std::optional<TimeSlot> find(int id) const noexcept {
        if (const auto index = indexOf(id)) return rows_[*index].slot;
        return std::nullopt;
    }

    std::vector<Reservation> snapshot() const { return rows_; }
    std::size_t size() const noexcept { return rows_.size(); }

private:
    std::optional<std::size_t> indexOf(int id) const noexcept {
        for (std::size_t i = 0; i < rows_.size(); ++i)
            if (rows_[i].id == id) return i;
        return std::nullopt;
    }

    bool conflicts(const TimeSlot& slot, int ownId) const noexcept {
        return std::any_of(rows_.begin(), rows_.end(), [&](const Reservation& r) {
            return r.id != ownId && r.slot.overlaps(slot);
        });
    }

    std::vector<Reservation> rows_;
};

template <typename T> concept HasPublicRowsField = requires(T x) { x.rows_; };

static_assert(!std::is_default_constructible_v<TimeSlot>);
static_assert(!std::is_constructible_v<TimeSlot, int, int>);
static_assert(!HasPublicRowsField<Bookings>);
static_assert(std::is_same_v<decltype(std::declval<const Bookings&>().snapshot()), std::vector<Reservation>>);
static_assert(std::is_same_v<decltype(std::declval<const Bookings&>().find(1)), std::optional<TimeSlot>>);

using enum BookingResult;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

TimeSlot validSlot(int begin, int end) {
    const auto slot = TimeSlot::make(begin, end);
    if (!slot) throw std::logic_error("Очікувався валідний тестовий слот");
    return *slot;
}

void checkInvariant(const Bookings& bookings) {
    const auto rows = bookings.snapshot();
    for (std::size_t i = 0; i < rows.size(); ++i) {
        require(rows[i].id > 0, "ID додатні");
        for (std::size_t j = i + 1; j < rows.size(); ++j)
            require(rows[i].id != rows[j].id && !rows[i].slot.overlaps(rows[j].slot),
                    "ID унікальні, інтервали не перетинаються");
    }
}

void runTests() {
    require(!TimeSlot::make(479, 500) && !TimeSlot::make(500, 1201) &&
            !TimeSlot::make(600, 600) && !TimeSlot::make(700, 600), "Некоректні слоти");
    require(validSlot(480, 1200).duration() == 720 && TimeSlot::make(480, 481) &&
            TimeSlot::make(1199, 1200), "Межі доби");

    const auto s1 = validSlot(560, 630), s2 = validSlot(700, 770), adj = validSlot(635, 700);
    const auto partial = validSlot(695, 705), cover = validSlot(650, 800), inside = validSlot(710, 750);
    const auto other = validSlot(800, 850);
    require(!adj.overlaps(s2) && adj.overlapMinutes(s2) == 0, "Суміжність");
    require(partial.overlaps(s2) && partial.overlapMinutes(s2) == 5, "Перетин 5 хв");
    require(cover.overlaps(s2) && inside.overlaps(s2), "Вкладення і покриття");
    require(s2.overlaps(s2) && s2.overlapMinutes(s2) == 70, "Тотожний інтервал");

    Bookings b;
    require(b.reserve(-1, s1) == invalid_id && b.reserve(0, s1) == invalid_id, "invalid_id");
    require(b.reserve(1, s1) == success && b.reserve(2, s2) == success, "reserve");
    require(b.reserve(2, other) == duplicate && b.reserve(2, s1) == duplicate, "duplicate");
    require(b.reserve(3, partial) == conflict && b.reserve(3, cover) == conflict &&
            b.reserve(3, s2) == conflict, "conflict");
    checkInvariant(b);

    require(b.reschedule(99, other) == missing && b.reschedule(-1, other) == invalid_id, "missing, invalid");
    const auto before = b.snapshot();
    require(b.reschedule(1, partial, "Ранній запит") == conflict && b.snapshot() == before,
            "Невдалий перенос зберігає стан");
    require(b.reschedule(1, cover, "Покриття") == conflict && b.reschedule(1, s2, "Тотожний") == conflict &&
            b.snapshot() == before, "Конфлікти не змінюють стан");
    require(b.reschedule(1, s1, "Без зміни часу") == success, "Власний інтервал");
    require(b.reschedule(1, validSlot(550, 620), "Зсув -10 хв") == success, "Перетин із власним");
    require(b.reschedule(1, adj, "Зсув за проханням клієнта") == success, "Суміжний інтервал");
    require(b.find(1) == adj && b.find(2) == s2 && !b.find(99), "Фінальні слоти");
    checkInvariant(b);

    auto copy = b.snapshot();
    require(copy.size() == 2 && copy[0].rescheduleReason == "Зсув за проханням клієнта", "Причина в копії");
    copy[0].rescheduleReason = "ПІДРОБЛЕНА ПРИЧИНА";
    copy[0].slot = validSlot(480, 500);
    const auto fresh = b.snapshot();
    require(fresh[0].rescheduleReason == "Зсув за проханням клієнта" && fresh[0].slot == adj,
            "Копія не змінює розклад");
    copy.clear();
    require(b.size() == 2, "clear() копії");

    Bookings prop;
    int nextId = 1;
    for (int begin = 480; begin < 700; begin += 30) {
        for (int end = begin + 30; end <= 760; end += 30) {
            const auto previous = prop.snapshot();
            if (prop.reserve(nextId, validSlot(begin, end)) == success) ++nextId;
            else require(prop.snapshot() == previous, "Невдалий reserve не змінює стан");
            checkInvariant(prop);
        }
    }

    const std::pair<BookingResult, const char*> texts[] = {
        {success, "success"}, {invalid_id, "invalid_id"}, {duplicate, "duplicate"},
        {missing, "missing"}, {conflict, "conflict"}};
    for (const auto& [result, text] : texts) require(std::string(resultText(result)) == text, "resultText");

    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();

    Bookings bookings;
    const auto slot2 = validSlot(700, 770);
    bookings.reserve(1, validSlot(560, 630));
    bookings.reserve(2, slot2);

    std::cout << "\nПочатковий розклад:\n";
    for (const auto& r : bookings.snapshot())
        std::cout << r.id << ": [" << r.slot.begin() << ", " << r.slot.end() << ")\n";

    const auto bad = validSlot(695, 705);
    const auto first = bookings.reschedule(1, bad, "Невдала спроба");
    std::cout << "\nreschedule ID 1 -> [695, 705): " << resultText(first)
              << " (перетин " << bad.overlapMinutes(slot2) << " хв), ID 1 лишився ["
              << bookings.find(1)->begin() << ", " << bookings.find(1)->end() << ")\n";
    const auto second = bookings.reschedule(1, validSlot(635, 700), "Зсув за проханням клієнта");
    std::cout << "reschedule ID 1 -> [635, 700): " << resultText(second) << '\n';

    auto rows = bookings.snapshot();
    std::cout << "\nФінал:\n";
    for (const auto& r : rows)
        std::cout << r.id << ": [" << r.slot.begin() << ", " << r.slot.end() << ") | причина переносу: "
                  << (r.rescheduleReason.empty() ? "—" : r.rescheduleReason) << '\n';

    rows[0].rescheduleReason = "ЗМІНЕНО КЛІЄНТОМ";
    std::cout << "\nПісля зміни причини у копії snapshot -> у розкладі: "
              << bookings.snapshot()[0].rescheduleReason << '\n';
}
