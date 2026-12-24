#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

class Rental {
public:
    Rental(const Rental&) = delete;
    Rental& operator=(const Rental&) = delete;
    virtual ~Rental() = default;

    int hours() const noexcept { return hours_; }

    void extend(int extra) {
        if (extra < 1 || extra > 72 - hours_) throw std::invalid_argument("Некоректне продовження тривалості");
        hours_ += extra;
    }

    virtual std::int64_t charge() const noexcept = 0;
    virtual const char* name() const noexcept = 0;

protected:
    explicit Rental(int hours) : hours_(hours) {
        if (hours < 1 || hours > 72) throw std::invalid_argument("Тривалість має бути в межах [1, 72] год");
    }

private:
    int hours_;
};

class TariffA final : public Rental {
public:
    explicit TariffA(int hours) : Rental(hours) {}
    std::int64_t charge() const noexcept override { return std::int64_t{3000} * hours(); }
    const char* name() const noexcept override { return "A"; }
};

class TariffB final : public Rental {
public:
    explicit TariffB(int hours) : Rental(hours) {}
    std::int64_t charge() const noexcept override {
        return std::int64_t{2000} * hours() - (hours() >= 10 ? 5000 : 0);
    }
    const char* name() const noexcept override { return "B"; }
};

class Invoice {
public:
    void add(std::unique_ptr<Rental> rental) {
        if (!rental) throw std::invalid_argument("Порожній запис оренди заборонено");
        items_.push_back(std::move(rental));
    }

    std::int64_t total() const {
        std::int64_t sum = 0;
        for (const auto& item : items_) {
            const auto price = item->charge();
            if (price < 0 || price > std::numeric_limits<std::int64_t>::max() - sum)
                throw std::overflow_error("Некоректна або переповнена сума рахунку");
            sum += price;
        }
        return sum;
    }

    void print(std::ostream& out) const {
        for (const auto& item : items_)
            out << item->name() << ' ' << item->hours() << ' ' << item->charge() << '\n';
        out << "total " << total() << '\n';
    }

    std::size_t size() const noexcept { return items_.size(); }
    bool empty() const noexcept { return items_.empty(); }

private:
    std::vector<std::unique_ptr<Rental>> items_;
};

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

void runTests() {
    for (int h : {0, 73}) {
        require(throwsInvalidArgument([h] { TariffA a(h); }), "TariffA: межі конструктора");
        require(throwsInvalidArgument([h] { TariffB b(h); }), "TariffB: межі конструктора");
    }
    require(TariffA(1).charge() == 3000 && TariffA(72).charge() == 216000, "TariffA(1), TariffA(72)");
    require(TariffB(1).charge() == 2000 && TariffB(9).charge() == 18000 && TariffB(10).charge() == 15000 &&
            TariffB(11).charge() == 17000 && TariffB(72).charge() == 139000, "Межі формули B");

    TariffB edge(71);
    edge.extend(1);
    require(edge.hours() == 72 && edge.charge() == 139000, "71 + 1");
    for (int extra : {1, 0, -3, std::numeric_limits<int>::max()})
        require(throwsInvalidArgument([&] { edge.extend(extra); }), "Продовження має бути відхилено");
    require(edge.hours() == 72 && edge.charge() == 139000, "Невдале extend не змінює стан");

    const TariffA a2(2);
    const TariffB b11(11);
    const Rental& rA = a2;
    const Rental& rB = b11;
    require(rA.charge() == 6000 && rB.charge() == 17000, "Поліморфний виклик");

    Invoice inv;
    require(inv.empty() && inv.total() == 0, "Порожній рахунок має суму 0");
    require(throwsInvalidArgument([&] { inv.add(nullptr); }) && inv.empty(), "add(nullptr)");

    auto ownedA = std::make_unique<TariffA>(2);
    auto ownedB = std::make_unique<TariffB>(11);
    Rental& refA = *ownedA;
    Rental& refB = *ownedB;
    inv.add(std::move(ownedA));
    inv.add(std::move(ownedB));
    require(inv.size() == 2 && inv.total() == 23000, "A(2) + B(11) == 23000");
    require(throwsInvalidArgument([&] { refA.extend(71); }), "A(2)+71 має бути відхилено");
    require(throwsInvalidArgument([&] { refB.extend(62); }), "B(11)+62 має бути відхилено");
    require(refA.hours() == 2 && refA.charge() == 6000 && refB.hours() == 11 &&
            refB.charge() == 17000 && inv.total() == 23000, "Стан і підсумок не змінюються");

    TariffB exp(9);
    const auto at9 = exp.charge();
    exp.extend(1);
    require(at9 == 18000 && exp.charge() == 15000, "Падіння ціни 9 -> 10 год");

    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();

    Invoice invoice;
    invoice.add(std::make_unique<TariffA>(2));
    invoice.add(std::make_unique<TariffB>(11));
    invoice.print(std::cout);

    TariffB experiment(9);
    const auto price9 = experiment.charge();
    experiment.extend(1);
    const auto price10 = experiment.charge();
    std::cout << "\nЕксперимент (TariffB):\n"
              << "9 год -> " << price9 << " коп.\n"
              << "10 год -> " << price10 << " коп.\n"
              << "Різниця при переході 9 -> 10 год: " << (price10 - price9) << " коп.\n";
}
