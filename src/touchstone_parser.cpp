#include "touchstone_parser.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <fstream>
#include <limits>
#include <regex>
#include <sstream>

namespace touchstone {
namespace {

string trim(const string& value)
{
    const auto begin = find_if_not(value.begin(), value.end(), [](unsigned char ch) {
        return isspace(ch) != 0;
    });
    const auto end = find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) {
        return isspace(ch) != 0;
    }).base();

    if (begin >= end) {
        return {};
    }
    return string(begin, end);
}

void removeUtf8Bom(string& line)
{
    const string bom = "\xEF\xBB\xBF";
    if (line.rfind(bom, 0) == 0) {
        line.erase(0, bom.size());
    }
}

string compactLower(string value)
{
    string result;
    result.reserve(value.size());
    for (unsigned char ch : value) {
        if (isspace(ch) == 0) {
            result.push_back(static_cast<char>(tolower(ch)));
        }
    }
    return result;
}

bool containsOnlyWhitespace(const string& value, size_t begin, size_t end)
{
    return all_of(value.begin() + static_cast<ptrdiff_t>(begin),
                  value.begin() + static_cast<ptrdiff_t>(end),
                  [](unsigned char ch) {
                      return isspace(ch) != 0;
                  });
}

string lineError(size_t lineNumber, const string& message)
{
    ostringstream stream;
    stream << "Строка " << lineNumber << ": " << message;
    return stream.str();
}

struct NumberLine {
    vector<double> values;
    string error;
};

NumberLine parseNumberLine(const string& line, size_t lineNumber)
{
    static const regex numberPattern(
        R"([+-]?(?:(?:\d+\.\d*)|(?:\.\d+)|(?:\d+))(?:[eE][+-]?\d+)?)");

    NumberLine parsed;
    size_t cursor = 0;

    for (auto it = sregex_iterator(line.begin(), line.end(), numberPattern);
         it != sregex_iterator();
         ++it) {
        const smatch& match = *it;
        const auto matchPosition = static_cast<size_t>(match.position());
        const auto matchLength = static_cast<size_t>(match.length());

        if (!containsOnlyWhitespace(line, cursor, matchPosition)) {
            parsed.error = lineError(lineNumber, "найдены лишние символы в строке данных.");
            return parsed;
        }

        try {
            parsed.values.push_back(stod(match.str()));
        } catch (const exception&) {
            parsed.error = lineError(lineNumber, "не удалось прочитать число.");
            return parsed;
        }

        cursor = matchPosition + matchLength;
    }

    if (!containsOnlyWhitespace(line, cursor, line.size())) {
        parsed.error = lineError(lineNumber, "найдены лишние символы в строке данных.");
        return parsed;
    }

    if (parsed.values.size() != 3) {
        parsed.error = lineError(lineNumber,
                                 "строка данных должна содержать ровно три числа: частоту, real и imag.");
    }

    return parsed;
}

} // namespace

ParseResult parseFile(const filesystem::path& filePath)
{
    ifstream file(filePath);
    if (!file.is_open()) {
        ParseResult result;
        result.error = "Не удалось открыть файл: " + filePath.string();
        return result;
    }

    return parseStream(file);
}

ParseResult parseStream(istream& input)
{
    ParseResult result;
    string line;
    size_t lineNumber = 0;
    bool hasOptionsHeader = false;
    bool hasData = false;
    double previousFrequency = -numeric_limits<double>::infinity();

    while (getline(input, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            removeUtf8Bom(line);
        }

        const auto commentPosition = line.find('!');
        if (commentPosition != string::npos) {
            line.erase(commentPosition);
        }

        const string current = trim(line);
        if (current.empty()) {
            continue;
        }

        if (current.front() == '#') {
            if (hasData) {
                result.error = lineError(lineNumber, "заголовок параметров не может идти после данных.");
                return result;
            }
            if (hasOptionsHeader) {
                result.error = lineError(lineNumber, "найден повторный заголовок параметров.");
                return result;
            }

            const string options = compactLower(current.substr(1));
            if (options.rfind("hzsri", 0) != 0) {
                result.error = lineError(lineNumber,
                                         "заголовок должен задавать формат '# Hz S RI R 50'.");
                return result;
            }

            hasOptionsHeader = true;
            continue;
        }

        if (!hasOptionsHeader) {
            result.error = lineError(lineNumber, "ожидается заголовок параметров, начинающийся с '#'.");
            return result;
        }

        NumberLine parsed = parseNumberLine(current, lineNumber);
        if (!parsed.error.empty()) {
            result.error = parsed.error;
            return result;
        }

        const double frequency = parsed.values[0];
        const double real = parsed.values[1];
        const double imag = parsed.values[2];

        if (!isfinite(frequency) || frequency <= 0.0) {
            result.error = lineError(lineNumber, "частота должна быть положительным числом.");
            return result;
        }
        if (frequency <= previousFrequency) {
            result.error = lineError(lineNumber, "частоты должны идти строго по возрастанию.");
            return result;
        }
        if (!isfinite(real) || !isfinite(imag)) {
            result.error = lineError(lineNumber, "real и imag должны быть конечными числами.");
            return result;
        }

        const double magnitude = sqrt(real * real + imag * imag);
        if (magnitude <= 0.0 || !isfinite(magnitude)) {
            result.error = lineError(lineNumber, "LogMag не определен для нулевого модуля S11.");
            return result;
        }

        result.points.push_back({
            frequency,
            real,
            imag,
            20.0 * log10(magnitude),
        });

        previousFrequency = frequency;
        hasData = true;
    }

    if (!hasOptionsHeader) {
        result.error = "В файле не найден заголовок параметров '# Hz S RI R 50'.";
        return result;
    }

    if (result.points.empty()) {
        result.error = "В файле не найдены строки данных измерения.";
    }

    return result;
}

} // namespace touchstone

