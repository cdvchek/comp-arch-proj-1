#pragma once

#include <vector>
#include <cstdint>

struct Line {
    std::uint64_t tag = 0;
    std::uint64_t age = 0;
    int lruPos = 0;
    bool valid = false;
    bool dirty = false;
};

struct Set {
    std::vector<Line> lines;
    std::uint64_t tick = 0;
};

struct Cache {
    std::vector<Set> sets;

    Cache(std::size_t setsCount, std::size_t assocCount) : sets(setsCount, Set{std::vector<Line>(assocCount), 0}) {}
};