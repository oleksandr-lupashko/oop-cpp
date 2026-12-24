#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

constexpr int kDefaultMinutes = 70;

class StationJournal {
public:
    explicit StationJournal(std::ostream& out, std::string label = "journal")
        : out_(out), label_(std::move(label)) {
        out_ << "+ " << label_ << '\n';
    }
    StationJournal(const StationJournal&) = delete;
    StationJournal& operator=(const StationJournal&) = delete;
    ~StationJournal() noexcept {
        try {
            out_ << "- " << label_ << '\n';
        } catch (...) {
        }
    }

private:
    std::ostream& out_;
    std::string label_;
};

class MeasurementPeriod {
public:
    explicit MeasurementPeriod(int minutes) : minutes_(minutes) {
        if (minutes < 15 || minutes > 120) throw std::invalid_argument("bad duration");
    }
    int minutes() const noexcept { return minutes_; }

private:
    int minutes_;
};

class ObservationSession {
public:
    ObservationSession(std::ostream& out, std::string stationId)
        : ObservationSession(out, std::move(stationId), kDefaultMinutes) {}

    ObservationSession(std::ostream& out, std::string stationId, int minutes)
        : journal_(out), period_(minutes), stationId_(std::move(stationId)) {
        if (stationId_.empty()) throw std::invalid_argument("missing station id");
        out << "+ session " << period_.minutes() << '\n';
    }

    ObservationSession(const ObservationSession&) = delete;
    ObservationSession& operator=(const ObservationSession&) = delete;

    int minutes() const noexcept { return period_.minutes(); }
    const std::string& stationId() const noexcept { return stationId_; }

private:
    StationJournal journal_;
    MeasurementPeriod period_;
    std::string stationId_;
};

class VerifiedObservationSession {
public:
    VerifiedObservationSession(std::ostream& out, const std::string& stationId)
        : VerifiedObservationSession(out, stationId, kDefaultMinutes) {}

    VerifiedObservationSession(std::ostream& out, const std::string& stationId, int minutes)
        : journal_(out, "journal " + (stationId.empty() ? std::string("<empty>") : stationId)),
          period_(minutes), stationId_(stationId) {
        if (stationId_.empty()) throw std::invalid_argument("missing station id");
        if (stationId_.find('-') == std::string::npos)
            throw std::invalid_argument("station id must contain '-'");
        out << "+ session " << stationId_ << ' ' << period_.minutes() << '\n';
    }

    VerifiedObservationSession(const VerifiedObservationSession&) = delete;
    VerifiedObservationSession& operator=(const VerifiedObservationSession&) = delete;

    int minutes() const noexcept { return period_.minutes(); }
    const std::string& stationId() const noexcept { return stationId_; }

private:
    StationJournal journal_;
    MeasurementPeriod period_;
    std::string stationId_;
};

static_assert(!std::is_copy_constructible_v<StationJournal>);
static_assert(!std::is_copy_assignable_v<StationJournal>);
static_assert(!std::is_copy_constructible_v<ObservationSession>);
static_assert(!std::is_copy_assignable_v<ObservationSession>);
static_assert(!std::is_copy_constructible_v<VerifiedObservationSession>);
static_assert(!std::is_copy_assignable_v<VerifiedObservationSession>);
static_assert(!std::is_convertible_v<int, MeasurementPeriod>);

template <typename Session>
void runCase(std::ostream& out, const std::string& id, std::optional<int> minutes = std::nullopt) {
    auto report = [&](const Session& session) {
        out << "usable ";
        if constexpr (std::is_same_v<Session, VerifiedObservationSession>) out << session.stationId() << ' ';
        out << session.minutes() << '\n';
    };
    try {
        if (minutes) {
            report(Session(out, id, *minutes));
        } else {
            report(Session(out, id));
        }
    } catch (const std::invalid_argument& e) {
        out << "caught " << e.what() << '\n';
    }
}

template <typename Session>
void expect(const std::string& id, std::optional<int> minutes, const std::string& expected) {
    std::ostringstream log;
    runCase<Session>(log, id, minutes);
    if (log.str() != expected)
        throw std::logic_error("Невідповідність траси:\nОчікувано:\n" + expected + "Фактично:\n" + log.str());
}

void runBaseTests() {
    auto ok = [](const std::string& m) { return "+ journal\n+ session " + m + "\nusable " + m + "\n- journal\n"; };
    auto fail = [](const std::string& why) { return "+ journal\n- journal\ncaught " + why + "\n"; };
    using S = ObservationSession;

    expect<S>("ST-01", std::nullopt, ok("70"));
    expect<S>("ST-02", 95, ok("95"));
    expect<S>("ST-15", 15, ok("15"));
    expect<S>("ST-120", 120, ok("120"));
    expect<S>("ST-BAD", 121, fail("bad duration"));
    expect<S>("ST-BAD", 14, fail("bad duration"));
    expect<S>("", std::nullopt, fail("missing station id"));
    expect<S>("", 95, fail("missing station id"));
    expect<S>("", 121, fail("bad duration"));

    std::cout << "Базові трасові тести пройдено успішно.\n";
}

void runExperimentTests() {
    using S = VerifiedObservationSession;
    expect<S>("OBS-01", std::nullopt,
              "+ journal OBS-01\n+ session OBS-01 70\nusable OBS-01 70\n- journal OBS-01\n");
    expect<S>("OBS01", 95, "+ journal OBS01\n- journal OBS01\ncaught station id must contain '-'\n");
    expect<S>("OBS-02", 121, "+ journal OBS-02\n- journal OBS-02\ncaught bad duration\n");
    expect<S>("", std::nullopt, "+ journal <empty>\n- journal <empty>\ncaught missing station id\n");

    std::cout << "Тести експерименту (R4) пройдено успішно.\n";
}

int main() {
    runBaseTests();
    runExperimentTests();

    std::cout << "\n--- Базова траса ---\n";
    runCase<ObservationSession>(std::cout, "ST-01");
    runCase<ObservationSession>(std::cout, "ST-02", 95);
    runCase<ObservationSession>(std::cout, "ST-03", 121);
    runCase<ObservationSession>(std::cout, "", 95);

    std::cout << "\n--- Експеримент A/B (ID пункту в журналі + вимога дефіса) ---\n";
    runCase<VerifiedObservationSession>(std::cout, "OBS-01");
    runCase<VerifiedObservationSession>(std::cout, "OBS01", 95);
}
