#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

struct RenderTask {
    int id;
    inline static int alive = 0;
    inline static int constructed = 0;
    inline static int destroyed = 0;

    explicit RenderTask(int taskId) : id(taskId) {
        if (taskId <= 0) throw std::invalid_argument("ID завдання має бути додатним");
        ++alive;
        ++constructed;
    }
    RenderTask(const RenderTask&) = delete;
    RenderTask& operator=(const RenderTask&) = delete;
    ~RenderTask() noexcept {
        --alive;
        ++destroyed;
    }
};

static_assert(!std::is_copy_constructible_v<RenderTask>);
static_assert(!std::is_copy_assignable_v<RenderTask>);
static_assert(!std::is_copy_constructible_v<std::unique_ptr<RenderTask>>);

std::unique_ptr<RenderTask> buildRenderTask(int id, bool failAfterCreate = false,
                                            bool cancelBeforeStart = false) {
    if (cancelBeforeStart) return nullptr;
    auto owner = std::make_unique<RenderTask>(id);
    if (failAfterCreate) throw std::runtime_error("Пізня відмова фабрики після створення завдання");
    return owner;
}

void require(bool condition, const char* message) {
    if (!condition) throw std::logic_error(message);
}

template <typename Error, typename Fn>
bool fails(Fn&& fn) {
    try {
        fn();
        return false;
    } catch (const Error&) {
        return true;
    }
}

void testRawExample() {
    const int alive = RenderTask::alive, built = RenderTask::constructed, gone = RenderTask::destroyed;
    RenderTask* owned = new RenderTask(1);
    const int value = owned->id;
    require(RenderTask::alive == alive + 1, "new збільшує alive");
    delete owned;
    owned = nullptr;
    require(!owned && value == 1 && RenderTask::alive == alive &&
            RenderTask::constructed == built + 1 && RenderTask::destroyed == gone + 1, "new/delete");
}

void testPositiveBatch() {
    require(RenderTask::alive == 0, "На старті alive == 0");
    {
        std::vector<std::unique_ptr<RenderTask>> batch;
        auto first = buildRenderTask(12);
        const RenderTask* address12 = first.get();
        require(address12 && address12->id == 12, "Створено 12");
        batch.push_back(std::move(first));
        require(!first && batch.front().get() == address12 && RenderTask::alive == 1, "Передача 12");

        auto second = buildRenderTask(16);
        const RenderTask* address16 = second.get();
        batch.push_back(std::move(second));
        require(!second && batch.front().get() == address12 && batch.back().get() == address16 &&
                RenderTask::alive == 2, "Передача 16");

        batch.pop_back();
        require(RenderTask::alive == 1 && batch.front().get() == address12, "Після pop_back");
    }
    require(RenderTask::alive == 0, "Після scope");
}

void testEarlyFailure() {
    const int built = RenderTask::constructed, gone = RenderTask::destroyed;
    require(fails<std::invalid_argument>([] { buildRenderTask(0); }), "ID 0");
    require(RenderTask::alive == 0 && RenderTask::constructed == built && RenderTask::destroyed == gone,
            "Рання відмова нічого не створює");
}

void testLateFailure() {
    const int built = RenderTask::constructed, gone = RenderTask::destroyed;
    require(fails<std::runtime_error>([] { buildRenderTask(16, true); }), "Пізня помилка");
    require(RenderTask::alive == 0 && RenderTask::constructed == built + 1 &&
            RenderTask::destroyed == gone + 1, "Об'єкт знищено");
}

void testCancelBeforeStart() {
    const int built = RenderTask::constructed, gone = RenderTask::destroyed;
    {
        auto existing = buildRenderTask(12);
        const RenderTask* address = existing.get();
        require(address && RenderTask::alive == 1, "ID 12 створено");
        require(!buildRenderTask(16, false, true), "Скасування повертає nullptr");
        require(RenderTask::alive == 1 && existing.get() == address && existing->id == 12 &&
                RenderTask::constructed == built + 1, "ID 12 не змінився");
    }
    require(RenderTask::alive == 0 && RenderTask::destroyed == gone + 1, "ID 12 знищено");
}

void testBoundaries() {
    require(fails<std::invalid_argument>([] { buildRenderTask(-1); }) && RenderTask::alive == 0, "ID -1");
    {
        constexpr int big = std::numeric_limits<int>::max();
        auto low = buildRenderTask(1);
        auto high = buildRenderTask(big);
        require(low->id == 1 && high->id == big && RenderTask::alive == 2, "ID 1 і INT_MAX");
    }
    require(RenderTask::alive == 0, "Межові об'єкти звільнено");
    testEarlyFailure();
    testLateFailure();
    testPositiveBatch();
}

void runTests() {
    testRawExample();
    testPositiveBatch();
    testEarlyFailure();
    testLateFailure();
    testCancelBeforeStart();
    testBoundaries();
    require(RenderTask::alive == 0 && RenderTask::constructed == RenderTask::destroyed, "Баланс");
    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();

    std::cout << "\n--- Позитивна траса (12 і 16) ---\n";
    {
        std::vector<std::unique_ptr<RenderTask>> batch;
        batch.push_back(buildRenderTask(12));
        batch.push_back(buildRenderTask(16));
        std::cout << "created: " << batch[0]->id << ", " << batch[1]->id << '\n';
        std::cout << "active " << RenderTask::alive << '\n';
        batch.pop_back();
        std::cout << "after pop " << RenderTask::alive << '\n';
    }
    std::cout << "after scope " << RenderTask::alive << '\n';

    std::cout << "\n--- Самостійні відмови ---\n";
    try {
        buildRenderTask(0);
    } catch (const std::invalid_argument& e) {
        std::cout << "early fail (ID 0): invalid_argument (" << e.what() << "), alive " << RenderTask::alive << '\n';
    }
    try {
        buildRenderTask(16, true);
    } catch (const std::runtime_error& e) {
        std::cout << "late fail (ID 16): runtime_error (" << e.what() << "), alive " << RenderTask::alive << '\n';
    }

    std::cout << "\n--- Експеримент (скасування до початку) ---\n";
    {
        auto existing = buildRenderTask(12);
        auto cancelled = buildRenderTask(16, false, true);
        std::cout << "cancel before start (ID 16): " << (cancelled ? "created" : "nullptr")
                  << ", alive " << RenderTask::alive << " (ID " << existing->id << " лишився живим)\n";
    }
    std::cout << "after experiment scope " << RenderTask::alive << '\n';
    std::cout << "constructed == destroyed: " << RenderTask::constructed << " == " << RenderTask::destroyed << '\n';
}
