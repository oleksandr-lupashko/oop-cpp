#include <cassert>
#include <iostream>
#include <string>

enum class TicketType { Standard, Student, Child };
enum class Day { Mon, Tue, Wed, Thu, Fri, Sat, Sun };
enum class TicketStatus { Reserved, Paid, Used, Refunded };

struct Seat {
    int row = 1;
    int number = 1;
    bool operator==(const Seat&) const = default;
};

struct Ticket {
    Seat seat;
    TicketType type = TicketType::Standard;
    Day day = Day::Mon;
    TicketStatus status = TicketStatus::Reserved;
    bool operator==(const Ticket&) const = default;
};

bool isValidSeat(const Seat& s) {
    return s.row >= 1 && s.row <= 15 && s.number >= 1 && s.number <= 20;
}

bool isWeekend(Day day) {
    return day == Day::Sat || day == Day::Sun;
}

long long ticketPriceKop(const Ticket& t) {
    long long price = 0;
    switch (t.type) {
        case TicketType::Standard: price = 15000; break;
        case TicketType::Student: price = 10000; break;
        case TicketType::Child: price = 8000; break;
    }
    if (isWeekend(t.day)) price = price * 120 / 100;
    if (t.seat.row >= 8 && t.seat.row <= 10) price += 3000;
    return price;
}

Ticket makeTicket(const Seat& seat, TicketType type, Day day) {
    return {seat, type, day, TicketStatus::Reserved};
}

bool canMove(TicketStatus from, TicketStatus to) {
    switch (from) {
        case TicketStatus::Reserved: return to == TicketStatus::Paid || to == TicketStatus::Refunded;
        case TicketStatus::Paid: return to == TicketStatus::Used || to == TicketStatus::Refunded;
        case TicketStatus::Used:
        case TicketStatus::Refunded: return false;
    }
    return false;
}

bool moveTo(Ticket& ticket, TicketStatus to) {
    if (!canMove(ticket.status, to)) return false;
    ticket.status = to;
    return true;
}

std::string toText(TicketType type) {
    switch (type) {
        case TicketType::Standard: return "звичайний";
        case TicketType::Student: return "студентський";
        case TicketType::Child: return "дитячий";
    }
    return "невідомо";
}

std::string toText(Day day) {
    switch (day) {
        case Day::Mon: return "Пн";
        case Day::Tue: return "Вт";
        case Day::Wed: return "Ср";
        case Day::Thu: return "Чт";
        case Day::Fri: return "Пт";
        case Day::Sat: return "Сб";
        case Day::Sun: return "Нд";
    }
    return "невідомо";
}

std::string toText(TicketStatus status) {
    switch (status) {
        case TicketStatus::Reserved: return "заброньовано";
        case TicketStatus::Paid: return "оплачено";
        case TicketStatus::Used: return "використано";
        case TicketStatus::Refunded: return "повернено";
    }
    return "невідомо";
}

void printTicket(const Ticket& t) {
    if (!isValidSeat(t.seat)) {
        std::cout << "Помилка: некоректне місце (ряд " << t.seat.row
                  << ", місце " << t.seat.number << ")\n";
        return;
    }
    std::cout << "Ряд " << t.seat.row << ", місце " << t.seat.number
              << " | Тип: " << toText(t.type) << " | День: " << toText(t.day)
              << " | Ціна: " << ticketPriceKop(t) << " коп."
              << " | Стан: " << toText(t.status) << '\n';
}

void tryMove(Ticket& ticket, TicketStatus to) {
    if (moveTo(ticket, to)) {
        printTicket(ticket);
    } else {
        std::cout << "Перехід заборонено: " << toText(ticket.status) << " -> " << toText(to) << '\n';
    }
}

void runTests() {
    using enum TicketType;
    using enum Day;
    using enum TicketStatus;

    for (Seat s : {Seat{5, 10}, Seat{1, 1}, Seat{15, 20}}) assert(isValidSeat(s));
    for (Seat s : {Seat{0, 1}, Seat{16, 1}, Seat{1, 0}, Seat{1, 21}, Seat{-1, 5}}) assert(!isValidSeat(s));

    auto price = [](Seat s, TicketType type, Day day) { return ticketPriceKop(makeTicket(s, type, day)); };
    assert(price({1, 1}, Standard, Mon) == 15000 && price({7, 5}, Standard, Fri) == 15000);
    assert(price({8, 5}, Standard, Mon) == 18000 && price({10, 20}, Standard, Mon) == 18000);
    assert(price({11, 5}, Standard, Mon) == 15000 && price({1, 1}, Standard, Sat) == 18000);
    assert(price({9, 10}, Standard, Sun) == 21000);
    assert(price({2, 2}, Student, Tue) == 10000 && price({9, 1}, Student, Sat) == 15000);
    assert(price({3, 3}, Child, Wed) == 8000 && price({3, 3}, Child, Sun) == 9600);
    assert(price({8, 1}, Child, Sat) == 12600);

    const bool allowed[4][4] = {{false, true, false, true},
                                {false, false, true, true},
                                {false, false, false, false},
                                {false, false, false, false}};
    for (int from = 0; from < 4; ++from)
        for (int to = 0; to < 4; ++to)
            assert(canMove(static_cast<TicketStatus>(from), static_cast<TicketStatus>(to)) == allowed[from][to]);

    Ticket t1 = makeTicket({8, 12}, Student, Sat);
    assert((t1 == Ticket{{8, 12}, Student, Sat, Reserved}));
    assert(!moveTo(t1, Used) && t1.status == Reserved);
    assert(moveTo(t1, Paid) && t1.status == Paid);
    assert(!moveTo(t1, Paid) && t1.status == Paid);
    assert(moveTo(t1, Used) && t1.status == Used);
    assert(!moveTo(t1, Refunded) && t1.status == Used);

    Ticket t2 = makeTicket({2, 4}, Child, Thu);
    assert(moveTo(t2, Refunded) && t2.status == Refunded);
    assert(!moveTo(t2, Paid) && t2.status == Refunded);

    assert(toText(Standard) == "звичайний" && toText(Student) == "студентський" && toText(Child) == "дитячий");
    assert(toText(Mon) == "Пн" && toText(Sat) == "Сб" && toText(Sun) == "Нд");
    assert(toText(Reserved) == "заброньовано" && toText(Paid) == "оплачено");
    assert(toText(Used) == "використано" && toText(Refunded) == "повернено");

    std::cout << "Тести пройдено успішно.\n";
}

int main() {
    runTests();

    const Seat invalid{16, 5};
    if (!isValidSeat(invalid)) {
        std::cout << "Місце некоректне: ряд " << invalid.row << ", місце " << invalid.number << '\n';
    }

    Ticket ticket = makeTicket({9, 12}, TicketType::Student, Day::Sat);
    printTicket(ticket);
    tryMove(ticket, TicketStatus::Paid);
    tryMove(ticket, TicketStatus::Reserved);
    tryMove(ticket, TicketStatus::Used);
    tryMove(ticket, TicketStatus::Refunded);
}
