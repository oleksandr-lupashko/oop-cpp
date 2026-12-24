#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

class MapRecord {
public:
    inline static int alive = 0;
    inline static int constructed = 0;
    inline static int destroyed = 0;

    explicit MapRecord(std::string id) : id_(std::move(id)) {
        if (id_.empty()) throw std::invalid_argument("ID запису карти не може бути порожнім");
        ++alive;
        ++constructed;
    }
    MapRecord(const MapRecord&) = delete;
    MapRecord& operator=(const MapRecord&) = delete;
    ~MapRecord() noexcept {
        --alive;
        ++destroyed;
    }
    const std::string& id() const noexcept { return id_; }

private:
    std::string id_;
};

class MapSubscriber {
public:
    void subscribe(const std::shared_ptr<const MapRecord>& record) noexcept { snapshot_ = record; }

    std::optional<std::string> read() const {
        if (const auto owner = snapshot_.lock()) return owner->id();
        return std::nullopt;
    }

    template <typename Fn>
    std::optional<std::string> readDuringOperation(Fn&& onLocked) const {
        const auto pinned = snapshot_.lock();
        if (!pinned) return std::nullopt;
        onLocked(*pinned);
        return pinned->id();
    }

    bool expired() const noexcept { return snapshot_.expired(); }

private:
    std::weak_ptr<const MapRecord> snapshot_;
};

static_assert(!std::is_copy_constructible_v<MapRecord>);
static_assert(!std::is_copy_assignable_v<MapRecord>);
static_assert(!std::is_copy_constructible_v<std::unique_ptr<MapRecord>>);

struct ChildNode;

struct ParentNode {
    inline static int alive = 0;
    std::shared_ptr<ChildNode> child;
    ParentNode() noexcept { ++alive; }
    ~ParentNode() noexcept { --alive; }
};

struct ChildNode {
    inline static int alive = 0;
    std::weak_ptr<ParentNode> parent;
    ChildNode() noexcept { ++alive; }
    ~ChildNode() noexcept { --alive; }
};

void require(bool condition, const char* message) {
    if (!condition) throw std::logic_error(message);
}

std::string text(const std::optional<std::string>& value) { return value.value_or("expired"); }

std::unique_ptr<MapRecord> makeUniqueRecord(std::string id) {
    return std::make_unique<MapRecord>(std::move(id));
}

std::string readSync(const MapRecord& record) { return record.id(); }

std::shared_ptr<const MapRecord> makeShared(const std::string& id) {
    return std::make_shared<const MapRecord>(id);
}

void testInvalidRecord() {
    bool caught = false;
    try {
        MapRecord bad("");
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    require(caught && MapRecord::alive == 0, "Порожній ID");
}

void testUniqueOwnership() {
    auto work = makeUniqueRecord("K-06");
    const MapRecord* address = work.get();
    require(address && MapRecord::alive == 1 && readSync(*work) == "K-06", "Унікальний власник");
    auto moved = std::move(work);
    require(!work && moved.get() == address && MapRecord::alive == 1, "Move");
    moved.reset();
    require(!moved && MapRecord::alive == 0, "reset");
}

void testNormalOrder() {
    MapSubscriber subscriber;
    require(!subscriber.read(), "До підписки порожньо");
    auto editor = makeShared("K-06");
    require(editor.use_count() == 1 && MapRecord::alive == 1, "1 власник");
    subscriber.subscribe(editor);
    require(editor.use_count() == 1 && subscriber.read() == "K-06" && editor.use_count() == 1,
            "weak_ptr не збільшує лічильник");

    std::optional<std::string> copied;
    {
        auto search = editor;
        require(editor.use_count() == 2 && MapRecord::alive == 1, "2 власники");
        editor.reset();
        require(!editor && search.use_count() == 1 && MapRecord::alive == 1, "1 власник");
        copied = subscriber.read();
        require(copied == "K-06", "Читання після reset");
    }
    require(MapRecord::alive == 0 && !subscriber.read() && subscriber.expired(), "Порожній результат");
    require(copied == "K-06", "Копія рядка переживає ціль");
}

void testReverseOrder() {
    MapSubscriber subscriber;
    auto editor = makeShared("K-06");
    subscriber.subscribe(editor);
    require(editor.use_count() == 1 && MapRecord::alive == 1, "1 власник");
    {
        auto search = editor;
        require(editor.use_count() == 2 && MapRecord::alive == 1, "2 власники");
    }
    require(editor.use_count() == 1 && subscriber.read() == "K-06", "Редактор тримає запис");
    editor.reset();
    require(MapRecord::alive == 0 && !subscriber.read() && subscriber.expired(), "Порожній результат");
}

void testLockDuringOperation() {
    MapSubscriber subscriber;
    auto editor = makeShared("K-06");
    subscriber.subscribe(editor);
    bool ran = false;
    const auto result = subscriber.readDuringOperation([&](const MapRecord& record) {
        ran = true;
        editor.reset();
        require(!editor && MapRecord::alive == 1 && record.id() == "K-06", "lock() тримає об'єкт");
    });
    require(ran && result == "K-06", "Операція завершилась");
    require(MapRecord::alive == 0 && subscriber.expired() && !subscriber.read(), "Об'єкт знищено");
}

void testLiteralExpiredId() {
    MapSubscriber subscriber;
    auto record = makeShared("expired");
    subscriber.subscribe(record);
    require(subscriber.read() == "expired", "ID 'expired' не плутається з nullopt");
    record.reset();
    require(!subscriber.read(), "nullopt після reset");
}

void testCycleBreak() {
    std::weak_ptr<ParentNode> weakParent;
    std::weak_ptr<ChildNode> weakChild;
    {
        auto parent = std::make_shared<ParentNode>();
        auto child = std::make_shared<ChildNode>();
        parent->child = child;
        child->parent = parent;
        weakParent = parent;
        weakChild = child;
        require(ParentNode::alive == 1 && ChildNode::alive == 1 && child->parent.lock() == parent, "Вузли");
        parent.reset();
        require(weakParent.expired() && ParentNode::alive == 0, "Батько знищений");
        require(!child->parent.lock() && ChildNode::alive == 1, "Дочірній без батька");
    }
    require(weakChild.expired() && ParentNode::alive == 0 && ChildNode::alive == 0, "Обидва знищені");
}

void runTests() {
    testInvalidRecord();
    testUniqueOwnership();
    testNormalOrder();
    testReverseOrder();
    testLockDuringOperation();
    testLiteralExpiredId();
    testCycleBreak();
    require(MapRecord::alive == 0 && MapRecord::constructed == MapRecord::destroyed, "Баланс");
    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();

    std::cout << "\n[Звичайний порядок: Редактор -> Пошук об'єктів]\n";
    {
        MapSubscriber subscriber;
        auto editor = makeShared("K-06");
        subscriber.subscribe(editor);
        std::cout << "created: strong " << editor.use_count() << ", alive " << MapRecord::alive << '\n';
        {
            auto search = editor;
            std::cout << "search started: strong " << editor.use_count() << ", alive " << MapRecord::alive << '\n';
            editor.reset();
            std::cout << "after editor reset: " << text(subscriber.read()) << " (strong " << search.use_count()
                      << ", alive " << MapRecord::alive << ")\n";
        }
        std::cout << "after search finished: " << text(subscriber.read()) << " (alive " << MapRecord::alive << ")\n";
    }

    std::cout << "\n[Зворотний порядок: Пошук об'єктів -> Редактор]\n";
    {
        MapSubscriber subscriber;
        auto editor = makeShared("K-06");
        subscriber.subscribe(editor);
        std::cout << "created: strong " << editor.use_count() << ", alive " << MapRecord::alive << '\n';
        {
            auto search = editor;
            std::cout << "search started: strong " << editor.use_count() << ", alive " << MapRecord::alive << '\n';
        }
        std::cout << "after search finished: " << text(subscriber.read()) << " (strong " << editor.use_count()
                  << ", alive " << MapRecord::alive << ")\n";
        editor.reset();
        std::cout << "after editor reset: " << text(subscriber.read()) << " (alive " << MapRecord::alive << ")\n";
    }

    std::cout << "\n[Експеримент: утримання lock() під час синхронної операції]\n";
    {
        MapSubscriber subscriber;
        auto editor = makeShared("K-06");
        subscriber.subscribe(editor);
        const auto result = subscriber.readDuringOperation([&](const MapRecord& record) {
            editor.reset();
            std::cout << "during operation (after editor.reset()): " << record.id()
                      << " (alive " << MapRecord::alive << ")\n";
        });
        std::cout << "after operation finished: " << text(subscriber.read()) << " (returned " << text(result)
                  << ", alive " << MapRecord::alive << ")\n";
    }

    std::cout << "\n[Унікальне володіння]\n";
    {
        auto work = makeUniqueRecord("K-06");
        auto moved = std::move(work);
        std::cout << "after move: source empty = " << std::boolalpha << !work << ", alive " << MapRecord::alive << '\n';
        moved.reset();
        std::cout << "after unique reset: alive " << MapRecord::alive << '\n';
    }
    std::cout << "\nconstructed == destroyed: " << MapRecord::constructed << " == " << MapRecord::destroyed << '\n';
}
