#pragma once

#include <filesystem>
#include <istream>
#include <string>
#include <vector>

namespace touchstone {

using namespace std;

struct MeasurementPoint {
    double frequencyHz = 0.0;
    double real = 0.0;
    double imag = 0.0;
    double logMagDb = 0.0;
};

struct ParseResult {
    vector<MeasurementPoint> points;
    string error;

    bool ok() const
    {
        return error.empty();
    }
};

ParseResult parseFile(const filesystem::path& filePath);
ParseResult parseStream(istream& input);

} // namespace touchstone

