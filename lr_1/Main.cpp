#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>

// -------- Прототипи --------
bool isValidScale(char scale);
double toCelsius(double temperature, char scale);
bool isValidTemperatureC(double celsius);
std::string waterState(double celsius);
void printResult(double temperature, char scale);
void runTests();

int main() {
    runTests();

    printResult(25.0, 'C');
    printResult(32.0, 'F');
    printResult(212.0, 'F');
    printResult(273.15, 'K');
    printResult(373.15, 'K');
    printResult(-300.0, 'C');
    printResult(-1.0, 'K');
    printResult(100.0, 'X');

    return 0;
}

// -------- Реалізація --------
bool isValidScale(char scale) {
    return scale == 'C' || scale == 'F' || scale == 'K';
}

double toCelsius(double temperature, char scale) {
    if (scale == 'F') {
        return (temperature - 32.0) * 5.0 / 9.0;
    }
    if (scale == 'K') {
        return temperature - 273.15;
    }
    return temperature;
}

bool isValidTemperatureC(double celsius) {
    constexpr double kAbsoluteZeroC = -273.15;
    constexpr double kEps = 1e-9;
    return std::isfinite(celsius) && celsius >= kAbsoluteZeroC - kEps;
}

std::string waterState(double celsius) {
    if (celsius <= 0.0) {
        return "лід";
    }
    if (celsius >= 100.0) {
        return "пара";
    }
    return "рідина";
}

void printResult(double temperature, char scale) {
    if (!isValidScale(scale)) {
        std::cout << "Помилка: некоректна шкала '" << scale << "'\n";
        return;
    }

    const double celsius = toCelsius(temperature, scale);
    if (!isValidTemperatureC(celsius)) {
        std::cout << "Помилка: температура "
                  << std::fixed << std::setprecision(2)
                  << temperature << " " << scale
                  << " нижча за абсолютний нуль (-273.15 C)\n";
        return;
    }

    const std::string state = waterState(celsius);
    std::cout << std::fixed << std::setprecision(2)
              << temperature << " " << scale
              << " = " << celsius << " C, стан води: " << state << '\n';
}

void runTests() {
    constexpr double kEps = 1e-9;

    // R1: перевірка шкали
    assert(isValidScale('C') == true);
    assert(isValidScale('F') == true);
    assert(isValidScale('K') == true);
    assert(isValidScale('c') == false);
    assert(isValidScale('f') == false);
    assert(isValidScale('k') == false);
    assert(isValidScale('X') == false);

    // R2: перетворення в градуси Цельсія
    assert(std::fabs(toCelsius(0.0, 'C') - 0.0) < kEps);
    assert(std::fabs(toCelsius(25.5, 'C') - 25.5) < kEps);
    assert(std::fabs(toCelsius(32.0, 'F') - 0.0) < kEps);
    assert(std::fabs(toCelsius(212.0, 'F') - 100.0) < kEps);
    assert(std::fabs(toCelsius(-40.0, 'F') - (-40.0)) < kEps);
    assert(std::fabs(toCelsius(-459.67, 'F') - (-273.15)) < kEps);
    assert(std::fabs(toCelsius(273.15, 'K') - 0.0) < kEps);
    assert(std::fabs(toCelsius(373.15, 'K') - 100.0) < kEps);
    assert(std::fabs(toCelsius(0.0, 'K') - (-273.15)) < kEps);

    // R3: перевірка фізичної межі
    assert(isValidTemperatureC(20.0) == true);
    assert(isValidTemperatureC(-273.15) == true);
    assert(isValidTemperatureC(-273.16) == false);
    assert(isValidTemperatureC(-300.0) == false);
    assert(isValidTemperatureC(toCelsius(-459.67, 'F')) == true);
    assert(isValidTemperatureC(toCelsius(-0.01, 'K')) == false);

    // R4: стан води за нормального тиску
    assert(waterState(-273.15) == "лід");
    assert(waterState(-10.0) == "лід");
    assert(waterState(0.0) == "лід");
    assert(waterState(0.01) == "рідина");
    assert(waterState(50.0) == "рідина");
    assert(waterState(99.99) == "рідина");
    assert(waterState(100.0) == "пара");
    assert(waterState(150.0) == "пара");

    std::cout << "Тести пройдено успішно.\n";
}