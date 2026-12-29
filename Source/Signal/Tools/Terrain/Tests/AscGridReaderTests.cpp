#include "../AscGridReader.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace signal::terrain;
namespace fs = std::filesystem;

namespace {

const std::string corner = "ncols 3\nnrows 2\nxllcorner 100\nyllcorner 200\ncellsize 10\n";
const std::string centre = "NCOLS 3\r\nNROWS 2\r\nXLLCENTER 105\r\nYLLCENTER 205\r\nCELLSIZE 10\r\n";
const std::string values = "11 12 13\n-2 -9999 4.5";
const std::string one = "ncols 1 nrows 1 xllcorner 0 yllcorner 0 cellsize 1 ";
constexpr std::size_t budget = 1024;

void check(bool pass, const std::string& message) {
    if (!pass) throw std::logic_error(message);
}

AscGrid decode(const std::string& source, std::size_t bytes = budget) {
    std::istringstream input(source);
    return readAsc(input, bytes);
}

void rejects(const std::string& source, const std::string& diagnostic, std::size_t bytes = budget) {
    try {
        decode(source, bytes);
    } catch (const std::runtime_error& error) {
        check(std::string(error.what()).find(diagnostic) != std::string::npos,
              "expected '" + diagnostic + "', got '" + error.what() + "'");
        return;
    }
    throw std::logic_error("accepted input expecting " + diagnostic);
}

void fixture(const std::string& header, OriginConvention convention) {
    const auto g = decode(header + "NoData_Value -9999\n" + values);
    check(g.columns == 3 && g.rows == 2 && g.cellSize == 10, "dimensions and pitch");
    check(g.convention == convention, "origin convention");
    const bool atCorner = convention == OriginConvention::Corner;
    check(g.origin.east == (atCorner ? 100 : 105) && g.origin.north == (atCorner ? 200 : 205),
          "original origin");
    check(!g.usedDefaultNoData && g.noData == -9999, "explicit sentinel");
    check(g.elevations == std::vector<double>{11, 12, 13, -2, -9999, 4.5}, "source elevations");
    check(g.missing == std::vector<unsigned char>{0, 0, 0, 0, 1, 0}, "mask order");
    check(g.missingCount == 1 && g.validRange && g.validRange->minimum == -2 &&
          g.validRange->maximum == 13, "valid range and missing count");
    const double east[] = {105, 115, 125};
    const double north[] = {215, 205};
    for (std::size_t row = 0; row < 2; ++row) {
        for (std::size_t column = 0; column < 3; ++column) {
            const auto p = g.samplePosition(row, column);
            check(p.east == east[column] && p.north == north[row], "sample position");
        }
    }
    const auto b = g.outerBounds();
    check(b.lowerLeft.east == 100 && b.lowerLeft.north == 200 &&
          b.upperRight.east == 130 && b.upperRight.north == 220, "outer footprint");
}

void sampleCases() {
    const auto wrapped = decode(corner + "+1.125e1\r\n -9999\t11.25 11.25\n11.25 11.25");
    check(wrapped.usedDefaultNoData && wrapped.noData == -9999 && wrapped.missingCount == 1 &&
          wrapped.missing[1] && wrapped.validRange && wrapped.validRange->minimum == 11.25 &&
          wrapped.validRange->maximum == 11.25, "wrapped flat grid and default sentinel");
    const auto custom = decode(corner + "nodata_value +7 7 7 -9999 7 7 7");
    check(custom.missingCount == 5 && custom.validRange && custom.validRange->minimum == -9999 &&
          custom.validRange->maximum == -9999, "custom sentinel");
    const auto emptyRange = decode(one + "-9999", sizeof(double) + sizeof(unsigned char));
    check(emptyRange.missingCount == 1 && !emptyRange.validRange, "all missing");
}

void invalidCases() {
    rejects("", "ncols");
    rejects("not-a-grid", "not-a-grid");
    rejects("ncols 0", "ncols");
    rejects("ncols -1", "ncols");
    rejects("ncols 1.5", "ncols");
    rejects("ncols 1 nrows 0", "nrows");
    rejects("ncols 1 nrows", "nrows");
    rejects("ncols 1 NCOLS 1", "duplicate ncols");
    rejects("ncols 1 nrows 1", "cellsize");
    rejects("ncols 1 nrows 1 xllcorner 0 cellsize 1", "yllcorner");
    rejects("ncols 1 nrows 1 xllcenter 0 yllcorner 0 cellsize 1", "mixed");
    rejects(one + "xllcenter 0 0", "mixed");
    rejects(one + "NODATA_value 0 nodata_value 1 2", "duplicate nodata_value");
    rejects(one + "nodata_value Inf 0", "invalid nodata_value");
    rejects("ncols 1 nrows 1 xllcorner nan yllcorner 0 cellsize 1", "invalid xllcorner");
    for (const auto* spacing : {"0", "-1", "1,5", "1e999", "NaN"}) {
        rejects(std::string("ncols 1 nrows 1 cellsize ") + spacing, "cellsize");
    }
    rejects("dx 1 dy 1", "unsupported dx");
    rejects("dy 1", "unsupported dy");
    rejects("ncols 2 nrows 1 xllcorner 0 yllcorner 0 cellsize 1e308", "non-finite bounds");
    const auto limit = std::to_string(std::numeric_limits<std::size_t>::max());
    const std::string rest = " xllcorner 0 yllcorner 0 cellsize 1";
    rejects("ncols " + limit + "0 nrows 1" + rest, "ncols");
    rejects("ncols " + limit + " nrows 2" + rest, "count overflow");
    rejects("ncols " + limit + " nrows 1" + rest, "byte-size overflow");
    rejects(one + "0", "allocation budget", sizeof(double));
    rejects(one, "truncated ASC data at row 1, column 1");
    rejects(corner + "11 12 13 -2", "truncated ASC data at row 2, column 2");
    rejects(corner + values + " 77", "extra value '77' after row 2, column 3");
    for (const auto* bad : {"nan", "inf", "-inf", "2.5x", "+-1", "1e400"}) {
        rejects(corner + "0 1 2 " + bad, "row 2, column 1");
    }
}

void fileCases() {
    // Run in the temporary build directory. Claim a fresh directory before writing.
    const fs::path dir = "asc-file-fixture";
    check(fs::create_directory(dir), "test directory already exists");
    const auto source = dir / "grid.txt";
    const auto projection = dir / "grid.prj";
    { std::ofstream(source, std::ios::binary) << corner << values; }
    check(!readAscFile(source, budget).projectionSidecar, "no projection sidecar");
    { std::ofstream(projection) << "synthetic metadata"; }
    const auto g = readAscFile(source, budget);
    check(g.projectionSidecar == projection && g.elevations.back() == 4.5,
          "header detection and projection sidecar");
    fs::remove(projection);
    fs::remove(source);
    fs::remove(dir);
}

} // namespace

int main() {
    try {
        fixture(corner, OriginConvention::Corner);
        fixture(centre, OriginConvention::Centre);
        sampleCases();
        invalidCases();
        fileCases();
        std::cout << "PASS: corner and centre fixtures, sample cases, rejection diagnostics, file reads\n";
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
