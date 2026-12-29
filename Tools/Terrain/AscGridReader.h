#pragma once

#include <cstddef>
#include <filesystem>
#include <iosfwd>
#include <optional>
#include <vector>

namespace signal::terrain {

enum class OriginConvention { Corner, Centre };
struct Point { double east, north; };
struct Bounds { Point lowerLeft, upperRight; };
struct Range { double minimum, maximum; };

struct AscGrid {
    std::size_t columns{}, rows{};
    Point origin{};
    OriginConvention convention{};
    double cellSize{};
    double noData{-9999};
    bool usedDefaultNoData{true};
    std::optional<std::filesystem::path> projectionSidecar;

    // Row zero is north. Missing cells retain the source sentinel.
    std::vector<double> elevations;
    std::vector<unsigned char> missing;
    std::size_t missingCount{};
    std::optional<Range> validRange;

    Point samplePosition(std::size_t row, std::size_t column) const;
    Bounds outerBounds() const;
};

// The budget covers the elevation and mask payloads. Invalid input throws
// std::runtime_error. A failed read never returns a partially populated grid.
AscGrid readAsc(std::istream& input, std::size_t payloadBudget);
AscGrid readAscFile(const std::filesystem::path& path, std::size_t payloadBudget);

} // namespace signal::terrain
