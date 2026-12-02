#include "touchstone_parser.h"

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

namespace {

int fail(const string& message)
{
    cerr << message << '\n';
    return 1;
}

} // namespace

int main()
{
    istringstream valid(
        "#HzSRI R50\n"
        "! Freq S11\n"
        "3.00000000000E+05-4.00000000000E-01 8.00000000000E-01\n"
        "4.00000000000E+05 -2.00000000000E-01 9.00000000000E-01\n");

    const touchstone::ParseResult result = touchstone::parseStream(valid);
    if (!result.ok()) {
        return fail("valid sample was rejected: " + result.error);
    }
    if (result.points.size() != 2) {
        return fail("unexpected point count");
    }

    const double expected = 20.0 * log10(sqrt(0.4 * 0.4 + 0.8 * 0.8));
    if (abs(result.points.front().logMagDb - expected) > 1e-9) {
        return fail("unexpected LogMag value");
    }

    istringstream unordered(
        "# Hz S RI R 50\n"
        "2e3 0.1 0.1\n"
        "1e3 0.1 0.1\n");
    const touchstone::ParseResult badOrder = touchstone::parseStream(unordered);
    if (badOrder.ok()) {
        return fail("unordered frequencies were accepted");
    }

    istringstream badHeader(
        "# Hz S MA R 50\n"
        "1e3 0.1 0.1\n");
    const touchstone::ParseResult badFormat = touchstone::parseStream(badHeader);
    if (badFormat.ok()) {
        return fail("unsupported Touchstone format was accepted");
    }

    istringstream badUnit(
        "# kHz S RI R 50\n"
        "1e3 0.1 0.1\n");
    const touchstone::ParseResult unsupportedUnit = touchstone::parseStream(badUnit);
    if (unsupportedUnit.ok()) {
        return fail("unsupported frequency unit was accepted");
    }

    cout << "parser_smoke: OK\n";
    return 0;
}

