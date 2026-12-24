#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

enum class EctsGrade { A, B, C, D, E, FX, F };
constexpr std::size_t kEctsCount = 7;

struct Date {
    int y = 2025, m = 1, d = 1;
    auto operator<=>(const Date&) const = default;
};
struct Student {
    int id = 0;
    std::string name;
    bool operator==(const Student&) const = default;
};
struct Course {
    int id = 0;
    std::string title;
    int credits = 1;
    bool operator==(const Course&) const = default;
};
struct Enrollment {
    int studentId = 0, courseId = 0;
    bool operator==(const Enrollment&) const = default;
};
struct Grade {
    int studentId = 0, courseId = 0, points = 0;
    Date date;
    bool operator==(const Grade&) const = default;
};
struct Gradebook {
    std::vector<Student> students;
    std::vector<Course> courses;
    std::vector<Enrollment> enrollments;
    std::vector<Grade> grades;
};
struct RatingRow {
    int studentId = 0;
    std::string name;
    double weightedAverage = 0.0;
    EctsGrade letter = EctsGrade::F;
};

bool isValidDate(const Date& date) {
    if (date.m < 1 || date.m > 12 || date.d < 1 || date.d > 31) return false;
    using namespace std::chrono;
    return year_month_day{year{date.y}, month{static_cast<unsigned>(date.m)},
                          day{static_cast<unsigned>(date.d)}}.ok();
}

bool isValidGrade(const Grade& g) {
    return g.studentId > 0 && g.courseId > 0 && g.points >= 0 && g.points <= 100 && isValidDate(g.date);
}

template <typename T>
std::optional<T> findById(const std::vector<T>& items, int id) {
    for (const T& item : items)
        if (item.id == id) return item;
    return std::nullopt;
}

std::optional<Student> findStudent(const Gradebook& gb, int id) { return findById(gb.students, id); }
std::optional<Course> findCourse(const Gradebook& gb, int id) { return findById(gb.courses, id); }

template <typename T>
bool hasPair(const std::vector<T>& items, int studentId, int courseId) {
    return std::any_of(items.begin(), items.end(), [&](const T& x) {
        return x.studentId == studentId && x.courseId == courseId;
    });
}

bool isEnrolled(const Gradebook& gb, int s, int c) { return hasPair(gb.enrollments, s, c); }
bool hasGrade(const Gradebook& gb, int s, int c) { return hasPair(gb.grades, s, c); }

bool addGrade(Gradebook& gb, const Grade& g) {
    if (!isValidGrade(g) || !findStudent(gb, g.studentId) || !findCourse(gb, g.courseId) ||
        !isEnrolled(gb, g.studentId, g.courseId) || hasGrade(gb, g.studentId, g.courseId)) {
        return false;
    }
    gb.grades.push_back(g);
    return true;
}

double weightedAverage(const Gradebook& gb, int studentId) {
    long long sum = 0, credits = 0;
    for (const Grade& g : gb.grades) {
        const auto course = findCourse(gb, g.courseId);
        if (g.studentId != studentId || !course) continue;
        sum += static_cast<long long>(g.points) * course->credits;
        credits += course->credits;
    }
    if (credits == 0) return 0.0;
    return std::round(static_cast<double>(sum) / credits * 100.0) / 100.0;
}

EctsGrade ectsGrade(double p) {
    if (p >= 90) return EctsGrade::A;
    if (p >= 82) return EctsGrade::B;
    if (p >= 74) return EctsGrade::C;
    if (p >= 64) return EctsGrade::D;
    if (p >= 60) return EctsGrade::E;
    if (p >= 35) return EctsGrade::FX;
    return EctsGrade::F;
}

const char* toText(EctsGrade grade) noexcept {
    constexpr const char* names[kEctsCount] = {"A", "B", "C", "D", "E", "FX", "F"};
    const auto i = static_cast<std::size_t>(grade);
    return i < kEctsCount ? names[i] : "?";
}

std::array<int, kEctsCount> gradeDistribution(const Gradebook& gb) {
    std::array<int, kEctsCount> counts{};
    for (const Grade& g : gb.grades) ++counts[static_cast<std::size_t>(ectsGrade(g.points))];
    return counts;
}

std::vector<RatingRow> buildRating(const Gradebook& gb) {
    std::vector<RatingRow> rows;
    for (const Student& s : gb.students) {
        const double avg = weightedAverage(gb, s.id);
        rows.push_back({s.id, s.name, avg, ectsGrade(avg)});
    }
    std::sort(rows.begin(), rows.end(), [](const RatingRow& a, const RatingRow& b) {
        if (a.weightedAverage != b.weightedAverage) return a.weightedAverage > b.weightedAverage;
        if (a.name != b.name) return a.name < b.name;
        return a.studentId < b.studentId;
    });
    return rows;
}

std::vector<std::string> checkIntegrity(const Gradebook& gb) {
    std::vector<std::string> errors;
    auto id = [](int value) { return std::to_string(value); };

    for (std::size_t i = 0; i < gb.students.size(); ++i) {
        const Student& s = gb.students[i];
        if (s.id <= 0 || s.name.empty()) errors.push_back("некоректний запис студента");
        for (std::size_t j = i + 1; j < gb.students.size(); ++j)
            if (s.id == gb.students[j].id) errors.push_back("повторний id студента " + id(s.id));
    }

    for (std::size_t i = 0; i < gb.courses.size(); ++i) {
        const Course& c = gb.courses[i];
        if (c.id <= 0 || c.title.empty() || c.credits < 1 || c.credits > 10)
            errors.push_back("некоректний запис дисципліни " + id(c.id));
        for (std::size_t j = i + 1; j < gb.courses.size(); ++j)
            if (c.id == gb.courses[j].id) errors.push_back("повторний id дисципліни " + id(c.id));
    }

    for (std::size_t i = 0; i < gb.enrollments.size(); ++i) {
        const Enrollment& e = gb.enrollments[i];
        if (!findStudent(gb, e.studentId))
            errors.push_back("запис посилається на неіснуючого студента " + id(e.studentId));
        if (!findCourse(gb, e.courseId))
            errors.push_back("запис посилається на неіснуючу дисципліну " + id(e.courseId));
        for (std::size_t j = i + 1; j < gb.enrollments.size(); ++j)
            if (e == gb.enrollments[j]) errors.push_back("повторний запис на дисципліну");
    }

    for (std::size_t i = 0; i < gb.grades.size(); ++i) {
        const Grade& g = gb.grades[i];
        if (!isValidGrade(g)) errors.push_back("некоректні бали або дата оцінки");
        if (!findStudent(gb, g.studentId))
            errors.push_back("оцінка посилається на неіснуючого студента " + id(g.studentId));
        if (!findCourse(gb, g.courseId))
            errors.push_back("оцінка посилається на неіснуючу дисципліну " + id(g.courseId));
        if (!isEnrolled(gb, g.studentId, g.courseId)) errors.push_back("оцінка без запису на дисципліну");
        for (std::size_t j = i + 1; j < gb.grades.size(); ++j)
            if (g.studentId == gb.grades[j].studentId && g.courseId == gb.grades[j].courseId)
                errors.push_back("повторна оцінка для пари (студент, дисципліна)");
    }
    return errors;
}

void printReport(const Gradebook& gb) {
    const auto problems = checkIntegrity(gb);
    std::cout << "Проблем цілісності: " << problems.size() << '\n';
    for (const auto& p : problems) std::cout << "  - " << p << '\n';

    std::cout << "\nРозподіл оцінок за шкалою ECTS:\n";
    const auto dist = gradeDistribution(gb);
    for (std::size_t i = 0; i < kEctsCount; ++i)
        std::cout << "  " << toText(static_cast<EctsGrade>(i)) << ": " << dist[i] << '\n';

    std::cout << "\nРейтинг за зваженим середнім балом:\n" << std::fixed << std::setprecision(2);
    int place = 0;
    for (const auto& r : buildRating(gb))
        std::cout << ++place << ". " << r.name << " | середній бал: " << r.weightedAverage
                  << " (" << toText(r.letter) << ")\n";
}

void runTests() {
    auto near = [](double a, double b) { return std::fabs(a - b) < 1e-9; };
    const Date day{2025, 6, 1};

    assert(isValidDate({2024, 2, 29}));
    for (Date d : {Date{2025, 2, 29}, Date{2025, 4, 31}, Date{2025, 0, 10}}) assert(!isValidDate(d));
    assert((Date{2024, 12, 1} < Date{2025, 1, 2}));

    assert(isValidGrade({1, 10, 0, day}) && isValidGrade({1, 10, 100, day}));
    assert(!isValidGrade({1, 10, -1, day}) && !isValidGrade({1, 10, 101, day}));
    assert(!isValidGrade({1, 10, 80, {2025, 2, 29}}) && !isValidGrade({0, 10, 80, day}));

    Gradebook gb;
    gb.students = {{1, "Богдан"}, {2, "Аліна"}};
    gb.courses = {{10, "ООП", 5}, {20, "БД", 3}};
    gb.enrollments = {{1, 10}, {1, 20}, {2, 10}};

    assert(findStudent(gb, 1) && findStudent(gb, 1)->name == "Богдан" && !findStudent(gb, 99));
    assert(findCourse(gb, 10) && findCourse(gb, 10)->credits == 5 && !findCourse(gb, 99));
    assert(isEnrolled(gb, 1, 10) && !isEnrolled(gb, 2, 20));

    assert(addGrade(gb, {1, 10, 90, day}));
    for (Grade g : {Grade{1, 10, 95, day}, Grade{2, 20, 80, day}, Grade{99, 10, 80, day},
                    Grade{1, 99, 80, day}, Grade{1, 20, 101, day}})
        assert(!addGrade(gb, g));
    assert(addGrade(gb, {1, 20, 80, day}));
    assert(near(weightedAverage(gb, 1), 86.25) && near(weightedAverage(gb, 2), 0.0));

    Gradebook rnd;
    rnd.students = {{1, "Тест"}};
    rnd.courses = {{1, "A", 1}, {2, "B", 2}};
    rnd.enrollments = {{1, 1}, {1, 2}};
    assert(addGrade(rnd, {1, 1, 90, day}) && addGrade(rnd, {1, 2, 80, day}));
    assert(near(weightedAverage(rnd, 1), 83.33));

    using enum EctsGrade;
    assert(ectsGrade(100) == A && ectsGrade(90) == A && ectsGrade(89) == B && ectsGrade(82) == B);
    assert(ectsGrade(81) == C && ectsGrade(74) == C && ectsGrade(73) == D && ectsGrade(64) == D);
    assert(ectsGrade(63) == E && ectsGrade(60) == E && ectsGrade(59) == FX && ectsGrade(35) == FX);
    assert(ectsGrade(34) == F && ectsGrade(0) == F);

    assert(addGrade(gb, {2, 10, 86, day}));
    const auto dist = gradeDistribution(gb);
    assert(dist[0] == 1 && dist[1] == 1 && dist[2] == 1 && dist[6] == 0);

    Gradebook tie;
    tie.students = {{1, "Богдан"}, {2, "Аліна"}};
    tie.courses = {{10, "ООП", 5}};
    tie.enrollments = {{1, 10}, {2, 10}};
    assert(addGrade(tie, {1, 10, 85, day}) && addGrade(tie, {2, 10, 85, day}));
    const auto rating = buildRating(tie);
    assert(rating[0].name == "Аліна" && rating[1].name == "Богдан");

    assert(checkIntegrity(gb).empty());
    Gradebook broken = gb;
    broken.students.push_back({1, "Дублікат"});
    broken.courses.push_back({10, "Дублікат", 11});
    broken.enrollments.push_back({77, 10});
    broken.grades.push_back({2, 20, 70, day});
    broken.grades.push_back({1, 10, 50, day});
    assert(checkIntegrity(broken).size() >= 5);

    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();

    Gradebook gb;
    gb.students = {{1, "Аліна Коваленко"}, {2, "Богдан Мельник"}, {3, "Ірина Савченко"}};
    gb.courses = {{101, "ООП", 5}, {102, "Алгоритми", 4}, {103, "Дискретна математика", 3}};
    gb.enrollments = {{1, 101}, {1, 102}, {1, 103}, {2, 101}, {2, 102}, {3, 101}, {3, 103}};

    for (const Grade& g : {Grade{1, 101, 92, {2025, 5, 20}}, Grade{1, 102, 85, {2025, 5, 25}},
                           Grade{1, 103, 78, {2025, 5, 29}}, Grade{2, 101, 90, {2025, 5, 20}},
                           Grade{2, 102, 80, {2025, 5, 25}}, Grade{3, 101, 61, {2025, 5, 21}},
                           Grade{3, 103, 45, {2025, 5, 30}}})
        addGrade(gb, g);

    printReport(gb);
}
