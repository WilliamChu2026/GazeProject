#pragma once

#include <vector>
#include <cstdint>
#include <string>

class Statistics
{
public:
    Statistics(uint32_t rows, uint32_t cols) : rows(rows), cols(cols),
        slotCounts(rows * cols, 0) {}

    void increment(uint32_t i, uint32_t j);
    float fraction(uint32_t i, uint32_t j);
    void showHeatMap(const std::string& windowName);
private:
    uint32_t rows, cols;
    std::vector<uint32_t> slotCounts;
    uint32_t totalCounts = 0;
};