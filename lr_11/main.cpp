#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

enum class OpResult { accepted, invalid_quantity, insufficient_stock, limit_exceeded, batch_too_large };

class ResourceBin {
public:
    static constexpr int capacity = 100;
    static constexpr int maxBatch = 10;

    ResourceBin(std::string code, int count) : code_(std::move(code)), count_(count) {
        if (code_.empty() || count_ < 0 || count_ > capacity)
            throw std::invalid_argument("Некоректні параметри осередку");
    }

    const std::string& code() const noexcept { return code_; }
    int stock() const noexcept { return count_; }

    OpResult issue(int quantity) noexcept {
        if (quantity <= 0) return OpResult::invalid_quantity;
        if (quantity > count_) return OpResult::insufficient_stock;
        count_ -= quantity;
        return OpResult::accepted;
    }

    OpResult receive(int quantity) noexcept {
        if (quantity <= 0) return OpResult::invalid_quantity;
        if (quantity > capacity - count_) return OpResult::limit_exceeded;
        count_ += quantity;
        return OpResult::accepted;
    }

    OpResult receiveWithBatchLimit(int quantity) noexcept {
        if (quantity > maxBatch) return OpResult::batch_too_large;
        return receive(quantity);
    }

    static const char* resultText(OpResult result) noexcept {
        switch (result) {
            case OpResult::accepted: return "accepted";
            case OpResult::invalid_quantity: return "invalid_quantity";
            case OpResult::insufficient_stock: return "insufficient_stock";
            case OpResult::limit_exceeded: return "limit_exceeded";
            case OpResult::batch_too_large: return "batch_too_large";
        }
        return "unknown";
    }

private:
    std::string code_;
    int count_ = 0;
};

using enum OpResult;
constexpr int kIntMax = std::numeric_limits<int>::max();

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

bool rejected(const std::string& code, int count) {
    try {
        ResourceBin bin(code, count);
        return false;
    } catch (const std::invalid_argument&) {
        return true;
    }
}

ResourceBin makeTempBin(int count) {
    const std::string code = "TMP-01";
    return ResourceBin(code, count);
}

void check(ResourceBin& bin, OpResult (ResourceBin::*op)(int) noexcept, int quantity,
           OpResult result, int stock, const char* message) {
    require((bin.*op)(quantity) == result && bin.stock() == stock, message);
}

void runBaseTests() {
    require(rejected("", 0) && rejected("X", -1) && rejected("X", 101), "Перевірки конструктора");
    require(ResourceBin("Z-0", 0).stock() == 0 && ResourceBin("O-1", 1).stock() == 1 &&
            ResourceBin("F-100", 100).stock() == 100, "Дозволені межі запасу");
    const ResourceBin owned = makeTempBin(15);
    require(owned.code() == "TMP-01" && owned.stock() == 15, "Об'єкт володіє кодом");

    ResourceBin first("R-01", 10), second("R-02", 10);
    require(first.issue(4) == accepted && first.stock() == 6 && second.stock() == 10, "Незалежність");

    ResourceBin a("A", 24), b("B", 9);
    require(a.issue(16) == accepted && a.stock() == 8 && b.stock() == 9, "Траса, крок 1");
    require(a.issue(12) == insufficient_stock && a.stock() == 8 && b.stock() == 9, "Траса, крок 2");

    const ResourceBin& view = a;
    int copy = view.stock();
    copy = 999;
    require(view.code() == "A" && view.stock() == 8 && copy == 999, "const-доступ");

    ResourceBin edge("EDGE", 0);
    const auto issue = &ResourceBin::issue;
    const auto receive = &ResourceBin::receive;
    check(edge, issue, 1, insufficient_stock, 0, "issue(1) при 0");
    check(edge, issue, 0, invalid_quantity, 0, "issue(0)");
    check(edge, issue, -1, invalid_quantity, 0, "issue(-1)");
    check(edge, receive, 0, invalid_quantity, 0, "receive(0)");
    check(edge, receive, -2, invalid_quantity, 0, "receive(-2)");
    check(edge, receive, 1, accepted, 1, "receive(1)");
    check(edge, receive, 99, accepted, 100, "Поповнення до capacity");
    check(edge, receive, 1, limit_exceeded, 100, "Повний осередок");
    check(edge, receive, kIntMax, limit_exceeded, 100, "receive(INT_MAX)");
    check(edge, issue, kIntMax, insufficient_stock, 100, "issue(INT_MAX)");
    check(edge, issue, 100, accepted, 0, "Спорожнення");

    ResourceBin room("BASE", 89);
    check(room, receive, 11, accepted, 100, "Базовий receive(11)");

    const std::pair<OpResult, const char*> texts[] = {
        {accepted, "accepted"}, {invalid_quantity, "invalid_quantity"},
        {insufficient_stock, "insufficient_stock"}, {limit_exceeded, "limit_exceeded"},
        {batch_too_large, "batch_too_large"}};
    for (const auto& [result, text] : texts)
        require(std::string(ResourceBin::resultText(result)) == text, "resultText");

    std::cout << "Базові тести пройдено успішно.\n";
}

void runExperimentTests() {
    ResourceBin bin("EXP", 89);
    const auto limited = &ResourceBin::receiveWithBatchLimit;
    check(bin, limited, 0, invalid_quantity, 89, "Приймання 0");
    check(bin, limited, -3, invalid_quantity, 89, "Приймання -3");
    check(bin, limited, 11, batch_too_large, 89, "Партія 11");
    check(bin, limited, kIntMax, batch_too_large, 89, "INT_MAX");
    check(bin, limited, 10, accepted, 99, "Партія 10");
    check(bin, limited, 2, limit_exceeded, 99, "Партія 2");
    check(bin, limited, 1, accepted, 100, "Партія 1");
    check(bin, limited, 1, limit_exceeded, 100, "Понад місткість");

    std::cout << "Тести зміненої вимоги (R4) пройдено успішно.\n";
}

int main() {
    runBaseTests();
    runExperimentTests();

    std::cout << "\n--- Контрольна траса ---\n";
    ResourceBin a("A", 24), b("B", 9);
    for (int quantity : {16, 12}) {
        const auto result = a.issue(quantity);
        std::cout << a.code() << " видати " << quantity << " -> " << ResourceBin::resultText(result)
                  << ", залишок " << a.stock() << '\n';
    }
    std::cout << "Кінцеві A/B = " << a.stock() << '/' << b.stock() << '\n';

    std::cout << "\n--- Експеримент (макс. партія = " << ResourceBin::maxBatch << ") ---\n";
    ResourceBin base("BASE", 89);
    const auto baseResult = base.receive(11);
    std::cout << "Звичайний receive(11) при 89: " << ResourceBin::resultText(baseResult)
              << ", залишок " << base.stock() << '\n';
    ResourceBin limited("EXP", 89);
    for (int quantity : {11, 10}) {
        const auto result = limited.receiveWithBatchLimit(quantity);
        std::cout << "Обмежений receiveWithBatchLimit(" << quantity << ") при 89: "
                  << ResourceBin::resultText(result) << ", залишок " << limited.stock() << '\n';
    }
}
