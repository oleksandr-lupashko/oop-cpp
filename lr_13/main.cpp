#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

enum class Debit { accepted, invalid_amount, reserve_required };

const char* debitText(Debit status) noexcept {
    switch (status) {
        case Debit::accepted: return "accepted";
        case Debit::invalid_amount: return "invalid_amount";
        case Debit::reserve_required: return "reserve_required";
    }
    return "unknown";
}

class PumpBase {
public:
    static constexpr int limit = 100;

    explicit PumpBase(int initial) : balance_(initial) {
        if (initial < 0 || initial > limit)
            throw std::invalid_argument("Початковий баланс має бути в межах [0, 100]");
    }
    PumpBase(const PumpBase&) = delete;
    PumpBase& operator=(const PumpBase&) = delete;
    virtual ~PumpBase() = default;

    int balance() const noexcept { return balance_; }

    bool credit(int units) noexcept {
        if (units <= 0 || units > limit - balance_) return false;
        balance_ += units;
        return true;
    }

protected:
    Debit debit_leaving(int units, int reserve) noexcept {
        if (units <= 0) return Debit::invalid_amount;
        if (reserve < 0 || reserve > balance_ || units > balance_ - reserve) return Debit::reserve_required;
        balance_ -= units;
        return Debit::accepted;
    }

private:
    int balance_ = 0;
};

class StandPump final : public PumpBase {
public:
    StandPump(int initial, int reserve) : PumpBase(initial), reserve_(reserve) {
        if (reserve_ < 0 || reserve_ > balance()) throw std::invalid_argument("Некоректний резерв");
    }
    int reserve() const noexcept { return reserve_; }
    Debit debit(int units) noexcept { return debit_leaving(units, reserve_); }

private:
    int reserve_ = 0;
};

class DualReservePump final : public PumpBase {
public:
    DualReservePump(int initial, int safety, int emergency)
        : PumpBase(initial), safetyReserve_(safety), emergencyReserve_(emergency) {
        if (safety < 0 || emergency < 0 || safety > balance() - emergency)
            throw std::invalid_argument("Некоректні два резерви");
    }
    int safetyReserve() const noexcept { return safetyReserve_; }
    int emergencyReserve() const noexcept { return emergencyReserve_; }
    int totalReserve() const noexcept { return safetyReserve_ + emergencyReserve_; }
    Debit debit(int units) noexcept { return debit_leaving(units, totalReserve()); }

private:
    int safetyReserve_ = 0;
    int emergencyReserve_ = 0;
};

class AccessProbe final : public PumpBase {
public:
    using PumpBase::PumpBase;
    Debit probeSameDerived(AccessProbe& other, int units, int reserve) noexcept {
        return other.debit_leaving(units, reserve);
    }
};

template <typename T> concept HasPublicBalanceField = requires(T x) { x.balance_; };
template <typename T> concept HasPublicReserveField = requires(T x) { x.reserve_; };
template <typename T> concept HasPublicDebitLeaving = requires(T x) { x.debit_leaving(1, 0); };
template <typename T> concept HasMutableBalanceReturn = requires(T x) { x.balance() = 1; };

template <typename T>
constexpr bool isClosed = !HasPublicBalanceField<T> && !HasPublicDebitLeaving<T> &&
                          !HasMutableBalanceReturn<T> && !std::is_assignable_v<T&, const T&>;

static_assert(isClosed<PumpBase> && isClosed<StandPump> && isClosed<DualReservePump>);
static_assert(!HasPublicReserveField<StandPump>);
static_assert(std::is_same_v<decltype(std::declval<const PumpBase&>().balance()), int>);
static_assert(std::is_final_v<StandPump> && std::is_final_v<DualReservePump>);

using enum Debit;
constexpr int kIntMax = std::numeric_limits<int>::max();

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template <typename Fn>
bool throwsInvalidArgument(Fn&& fn) {
    try {
        fn();
        return false;
    } catch (const std::invalid_argument&) {
        return true;
    }
}

void runBaseTests() {
    require(throwsInvalidArgument([] { PumpBase p(-1); }), "PumpBase(-1)");
    require(throwsInvalidArgument([] { PumpBase p(101); }), "PumpBase(101)");
    require(throwsInvalidArgument([] { StandPump p(34, 35); }), "reserve > initial");
    require(throwsInvalidArgument([] { StandPump p(35, -1); }), "reserve < 0");
    require(PumpBase(0).balance() == 0 && PumpBase(100).balance() == 100, "Межі PumpBase");
    require(StandPump(0, 0).reserve() == 0 && StandPump(100, 100).reserve() == 100, "Межі StandPump");

    StandPump p(90, 35);
    require(p.balance() == 90, "Початковий баланс 90");
    require(p.debit(32) == accepted && p.balance() == 58, "Після 32: 58");
    require(p.debit(24) == reserve_required && p.balance() == 58, "Після відхиленого 24: 58");
    require(p.debit(23) == accepted && p.balance() == 35, "Після 23: 35");
    require(p.debit(1) == reserve_required && p.debit(0) == invalid_amount &&
            p.debit(-5) == invalid_amount && p.debit(kIntMax) == reserve_required &&
            p.balance() == 35, "Межі списання");

    int copy = p.balance();
    copy = -999;
    require(p.balance() == 35 && copy == -999, "Копія балансу не є псевдонімом");

    require(!p.credit(0) && !p.credit(-1) && p.balance() == 35, "Некоректне поповнення");
    require(p.credit(65) && p.balance() == 100, "Поповнення до 100");
    require(!p.credit(1) && !p.credit(kIntMax) && p.balance() == 100, "Стеля 100");

    AccessProbe probe(50), target(50);
    require(probe.probeSameDerived(target, 10, 30) == accepted && target.balance() == 40, "AccessProbe");
    require(probe.probeSameDerived(target, 15, 30) == reserve_required && target.balance() == 40,
            "AccessProbe зберігає резерв");

    require(std::string(debitText(accepted)) == "accepted" &&
            std::string(debitText(invalid_amount)) == "invalid_amount" &&
            std::string(debitText(reserve_required)) == "reserve_required", "debitText");

    std::cout << "Базові тести пройдено успішно.\n";
}

void runExperimentTests() {
    require(throwsInvalidArgument([] { DualReservePump d(34, 20, 15); }), "20 + 15 > 34");
    require(throwsInvalidArgument([] { DualReservePump d(50, -1, 10); }), "safety < 0");
    require(throwsInvalidArgument([] { DualReservePump d(50, 10, -1); }), "emergency < 0");
    require(throwsInvalidArgument([] { DualReservePump d(50, kIntMax, 1); }), "Переповнення суми");

    StandPump single(90, 35);
    DualReservePump dual(90, 20, 15);
    require(dual.totalReserve() == 35, "Сумарний резерв 35");

    auto step = [&](int units, Debit expected, int balance) {
        require(single.debit(units) == expected && dual.debit(units) == expected &&
                single.balance() == balance && dual.balance() == balance, "Крок A/B");
    };
    step(32, accepted, 58);
    require(24 <= dual.balance() - dual.safetyReserve() && 24 <= dual.balance() - dual.emergencyReserve() &&
            dual.balance() - 24 < dual.totalReserve(), "Помилка неатомарної перевірки");
    step(24, reserve_required, 58);
    step(23, accepted, 35);
    require(dual.credit(65) && dual.balance() == 100 && !dual.credit(1), "Стеля 100");

    std::cout << "Тести експерименту (R4: один vs два резерви) пройдено успішно.\n";
}

int main() {
    runBaseTests();
    runExperimentTests();

    std::cout << "\n--- Контрольна траса (StandPump: баланс 90, резерв 35) ---\n";
    StandPump stand(90, 35);
    for (auto [units, label] : {std::pair{32, "after 32"}, {24, "after blocked 24"}, {23, "after 23"}}) {
        const auto result = stand.debit(units);
        std::cout << label << ": " << stand.balance() << " (" << debitText(result) << ")\n";
    }

    std::cout << "\n--- Журнал A/B: DualReservePump (90, резерви 20 + 15) ---\n";
    DualReservePump dual(90, 20, 15);
    std::cout << "after 32: " << dual.balance();
    const auto first = dual.debit(32);
    std::cout << " -> " << dual.balance() << " (" << debitText(first) << ")\n";
    std::cout << "non-atomic check at 58 for 24: safety ok=" << (24 <= dual.balance() - dual.safetyReserve())
              << ", emergency ok=" << (24 <= dual.balance() - dual.emergencyReserve())
              << ", resulting 34 < total 35\n";
    const auto second = dual.debit(24);
    std::cout << "atomic debit 24: " << dual.balance() << " (" << debitText(second) << ")\n";
    const auto third = dual.debit(23);
    std::cout << "after 23: " << dual.balance() << " (" << debitText(third) << ")\n";
}
