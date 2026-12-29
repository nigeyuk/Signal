#include "AscGridReader.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>

namespace signal::terrain {
namespace {

using Fields = std::map<std::string, std::string>;
using Error = std::runtime_error;

bool readToken(std::istream& input, std::string& token) {
    token.clear();
    char ch;
    while (input.get(ch)) {
        if (ch == ' ' || (ch >= '\t' && ch <= '\r')) {
            if (!token.empty()) return true;
        } else {
            token.push_back(ch);
        }
    }
    if (input.bad() || !input.eof()) throw Error("ASC input read failure");
    return !token.empty();
}

std::string lowerKey(std::string key) {
    for (char& ch : key) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return key;
}

template<class T>
bool parseNumber(std::string_view token, T& value) {
    if (!token.empty() && token.front() == '+') {
        token.remove_prefix(1);
        if (token.empty() || token.front() == '-') return false;
    }
    const char* end = token.data() + token.size();
    const auto result = std::from_chars(token.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end;
}

const std::string& required(const Fields& fields, const std::string& key) {
    const auto it = fields.find(key);
    if (it == fields.end()) throw Error("missing " + key);
    return it->second;
}

std::size_t dimension(const Fields& fields, const std::string& key) {
    std::size_t n{};
    if (!parseNumber(required(fields, key), n) || n == 0)
        throw Error("invalid or oversized " + key);
    return n;
}

double number(const Fields& fields, const std::string& key) {
    double value{};
    if (!parseNumber(required(fields, key), value) || !std::isfinite(value))
        throw Error("invalid " + key);
    return value;
}

AscGrid readHeader(std::istream& input, std::string& firstSample) {
    Fields fields;
    while (readToken(input, firstSample)) {
        const auto key = lowerKey(firstSample);
        if (key != "ncols" && key != "nrows" && key != "cellsize" &&
            key != "xllcorner" && key != "yllcorner" && key != "xllcenter" &&
            key != "yllcenter" && key != "nodata_value") {
            if (key == "dx" || key == "dy") throw Error("unsupported " + key);
            if (fields.empty()) throw Error("unrecognised ASC header: " + key);
            break;
        }
        std::string value;
        if (!readToken(input, value)) throw Error("missing value for " + key);
        if (!fields.emplace(key, value).second) throw Error("duplicate " + key);
    }

    AscGrid grid;
    grid.columns = dimension(fields, "ncols");
    grid.rows = dimension(fields, "nrows");
    grid.cellSize = number(fields, "cellsize");
    if (grid.cellSize <= 0) throw Error("non-positive cellsize");

    const bool centre = fields.count("xllcenter") || fields.count("yllcenter");
    if (centre && (fields.count("xllcorner") || fields.count("yllcorner")))
        throw Error("mixed xllcenter/yllcenter and xllcorner/yllcorner");
    grid.convention = centre ? OriginConvention::Centre : OriginConvention::Corner;
    grid.origin = {number(fields, centre ? "xllcenter" : "xllcorner"),
                   number(fields, centre ? "yllcenter" : "yllcorner")};
    if (fields.count("nodata_value")) {
        grid.noData = number(fields, "nodata_value");
        grid.usedDefaultNoData = false;
    }
    return grid;
}

std::string location(const AscGrid& grid, std::size_t index) {
    return "row " + std::to_string(index / grid.columns + 1) +
           ", column " + std::to_string(index % grid.columns + 1);
}

} // namespace

Point AscGrid::samplePosition(std::size_t row, std::size_t column) const {
    if (row >= rows || column >= columns) throw std::out_of_range("ASC sample position");
    const double offset = convention == OriginConvention::Corner ? 0.5 : 0.0;
    return {std::fma(static_cast<double>(column) + offset, cellSize, origin.east),
            std::fma(static_cast<double>(rows - 1 - row) + offset, cellSize, origin.north)};
}

Bounds AscGrid::outerBounds() const {
    const double offset = convention == OriginConvention::Centre ? -0.5 : 0.0;
    return {{std::fma(offset, cellSize, origin.east), std::fma(offset, cellSize, origin.north)},
            {std::fma(static_cast<double>(columns) + offset, cellSize, origin.east),
             std::fma(static_cast<double>(rows) + offset, cellSize, origin.north)}};
}

AscGrid readAsc(std::istream& input, std::size_t payloadBudget) {
    std::string token;
    auto grid = readHeader(input, token);
    constexpr auto limit = std::numeric_limits<std::size_t>::max();
    constexpr auto bytesPerCell = sizeof(double) + sizeof(unsigned char);
    if (grid.rows > limit / grid.columns) throw Error("nrows * ncols count overflow");
    const auto count = grid.rows * grid.columns;
    if (count > limit / bytesPerCell) throw Error("nrows * ncols byte-size overflow");
    if (count * bytesPerCell > payloadBudget || count > grid.elevations.max_size() ||
        count > grid.missing.max_size()) throw Error("nrows * ncols exceeds allocation budget or capacity");
    const auto bounds = grid.outerBounds();
    if (!std::isfinite(bounds.lowerLeft.east) || !std::isfinite(bounds.lowerLeft.north) ||
        !std::isfinite(bounds.upperRight.east) || !std::isfinite(bounds.upperRight.north))
        throw Error("origin and cellsize produce non-finite bounds");

    grid.elevations.reserve(count);
    grid.missing.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        if ((i == 0 && token.empty()) || (i != 0 && !readToken(input, token)))
            throw Error("truncated ASC data at " + location(grid, i));
        double value{};
        if (!parseNumber(token, value) || !std::isfinite(value))
            throw Error("invalid sample '" + token + "' at " + location(grid, i));
        grid.elevations.push_back(value);
        const bool missing = value == grid.noData;
        grid.missing.push_back(static_cast<unsigned char>(missing));
        if (missing) {
            ++grid.missingCount;
        } else if (grid.validRange) {
            grid.validRange->minimum = std::min(grid.validRange->minimum, value);
            grid.validRange->maximum = std::max(grid.validRange->maximum, value);
        } else {
            grid.validRange = Range{value, value};
        }
    }
    if (readToken(input, token))
        throw Error("extra value '" + token + "' after " + location(grid, count - 1));
    return grid;
}

AscGrid readAscFile(const std::filesystem::path& path, std::size_t payloadBudget) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw Error("cannot open ASC input: " + path.string());
    auto grid = readAsc(input, payloadBudget);
    auto sidecar = path;
    sidecar.replace_extension(".prj");
    if (sidecar != path && std::filesystem::is_regular_file(sidecar))
        grid.projectionSidecar = sidecar;
    return grid;
}

} // namespace signal::terrain
