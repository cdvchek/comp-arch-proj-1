#pragma once

#include "setup.hpp"
#include "cache.hpp"

class Simulator {
public:
    Simulator(int argc, char* argv[]);

    bool run();
    void report();

private:
    Config cfg;
    Cache cache;

    size_t hits;
    size_t misses;
    size_t memReads;
    size_t memWrites;

    void update_lru_hit(Set& set, int lineIndex);
    void write_through_hit();
    void write_back_hit(Line& line);

    void update_line(Set& set, std::size_t idx, std::uint64_t tag);

    void check_to_do_write_back(Line& line);

    std::size_t update_lru_miss(Set& set, std::uint64_t tag);
    std::size_t update_fifo_miss(Set& set, std::uint64_t tag);

    void access(char op, std::uint64_t addr);
};
