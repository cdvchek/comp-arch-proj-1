#pragma once

#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cstdint>

enum class Replacement : int { LRU = 0, FIFO = 1 };
enum class WritePolicy : int { WriteThrough = 0, WriteBack = 1 };

struct Config {
    std::uint64_t cacheSizeBytes;
    int associativity;
    Replacement repl;
    WritePolicy write;
    std::string tracePath;
    static constexpr std::uint64_t BlockSize = 64;
    std::uint64_t numSets;
};

struct TraceOp {
    char op;
    std::uint64_t addr;
};

Config parse_args(int argc, char* argv[]);
bool parse_trace_line(const std::string& line, TraceOp& out);