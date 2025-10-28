#include <limits>
#include <algorithm>

#include "simulator.hpp"

Simulator::Simulator(int argc, char* argv[]) :
    cfg(parse_args(argc, argv)),
    cache(cfg.numSets, cfg.associativity),
    hits(0), misses(0), memReads(0), memWrites(0) {}

bool Simulator::run() {
    std::ifstream fin(cfg.tracePath);
    if (!fin) {
        std::cerr << "Failed to open trace file\n";
        return false;
    }

    std::string line;
    while (std::getline(fin, line)) {
        TraceOp op{};
        if (!parse_trace_line(line, op)) continue;
        Simulator::access(op.op, op.addr);
    }

    return true;
}

void Simulator::report() {
    const double total = static_cast<double>(hits + misses);
    const double missRatio = (total > 0.0) ? static_cast<double>(misses) / total : 0.0;

    // std::cout << "Total Accesses: " << (hits + misses) << "\n";
    // std::cout << "Hits: "           << hits          << "\n";
    // std::cout << "Misses: "         << misses        << "\n";
    std::cout << "Miss Ratio: "     << missRatio     << "\n";
    std::cout << "Memory Writes: "  << memWrites     << "\n";
    std::cout << "Memory Reads: "   << memReads      << "\n";
}

void Simulator::update_lru_hit(Set& set, int lineIndex) {
    const int maxPos = cfg.associativity - 1;
    const int oldPos = set.lines[static_cast<std::size_t>(lineIndex)].lruPos;

    set.lines[static_cast<std::size_t>(lineIndex)].lruPos = 0;

    for (std::size_t i = 0; i < set.lines.size(); ++i) {
        if (static_cast<int>(i) == lineIndex) continue;
        if (set.lines[i].lruPos < oldPos) {
            set.lines[i].lruPos = std::min(set.lines[i].lruPos + 1, maxPos);
        }
    }
}

void Simulator::write_through_hit() {
    Simulator::memWrites++;
}

void Simulator::write_back_hit(Line& line) {
    line.dirty = true;
}

void Simulator::update_line(Set& set, std::size_t idx, std::uint64_t tag) {
    Simulator::memReads++;
    Line& line = set.lines[idx];
    line.dirty = false;
    line.valid = true;
    line.tag   = tag;
    line.lruPos = 0;
    line.age = set.tick;
    set.tick++;
}

void Simulator::check_to_do_write_back(Line& line) {
    if (line.dirty && line.valid && (Simulator::cfg.write == WritePolicy::WriteBack)) {
        Simulator::memWrites++;
    }
}

std::size_t Simulator::update_lru_miss(Set& set, std::uint64_t tag) {
    const int maxPos = Simulator::cfg.associativity - 1;

    for (std::size_t i = 0; i < set.lines.size(); ++i) {
        if (!set.lines[i].valid) {
            update_line(set, i, tag);

            for (std::size_t j = 0; j < set.lines.size(); ++j) {
                if (j == i) continue;
                set.lines[j].lruPos = std::min(set.lines[j].lruPos + 1, maxPos);
            }
            return i;
        }
    }

    std::size_t indexOfLRU = set.lines.size();
    for (std::size_t i = 0; i < set.lines.size(); ++i) {
        if (set.lines[i].lruPos == maxPos) {
            indexOfLRU = i;
            break;
        }
    }

    if (indexOfLRU == set.lines.size()) indexOfLRU = 0;

    check_to_do_write_back(set.lines[indexOfLRU]);
    update_line(set, indexOfLRU, tag);

    for (std::size_t i = 0; i < set.lines.size(); ++i) {
        if (i == indexOfLRU) continue;
        set.lines[i].lruPos = std::min(set.lines[i].lruPos + 1, maxPos);
    }
    return indexOfLRU;
}

std::size_t Simulator::update_fifo_miss(Set& set, std::uint64_t tag) {
    for (std::size_t i = 0; i < set.lines.size(); ++i) {
        if (!set.lines[i].valid) {
            update_line(set, i, tag);
            return i;
        }
    }

    std::size_t oldestIndex = 0;
    std::uint64_t oldestAge = std::numeric_limits<std::uint64_t>::max();

    for (std::size_t i = 0; i < set.lines.size(); ++i) {
        if (!set.lines[i].valid) continue; // defensive
        if (set.lines[i].age < oldestAge) {
            oldestAge = set.lines[i].age;
            oldestIndex = i;
        }
    }

    check_to_do_write_back(set.lines[oldestIndex]);
    update_line(set, oldestIndex, tag);
    return oldestIndex;
}

void Simulator::access(char op, std::uint64_t addr) {
    const std::uint64_t tag = addr / Simulator::cfg.BlockSize;
    const std::size_t setIndex = static_cast<std::size_t>(tag % static_cast<std::uint64_t>(Simulator::cfg.numSets));
    Set& set = Simulator::cache.sets[setIndex];

    for (std::size_t way = 0; way < static_cast<std::size_t>(Simulator::cfg.associativity); ++way) {
        Line& line = set.lines[way];
        if (line.valid && line.tag == tag) {
            Simulator::hits++;

            if (Simulator::cfg.repl == Replacement::LRU) {
                update_lru_hit(set, static_cast<int>(way));
            }
            if (op == 'W') {
                if (Simulator::cfg.write == WritePolicy::WriteThrough) {
                    write_through_hit();
                } else {
                    write_back_hit(line);
                }
            }
            return;
        }
    }

    Simulator::misses++;

    std::size_t installedWay = (Simulator::cfg.repl == Replacement::LRU) ? update_lru_miss(set, tag) : update_fifo_miss(set, tag);

    if (op == 'W') {
        if (Simulator::cfg.write == WritePolicy::WriteThrough) {
            ++memWrites;
        } else {
            set.lines[installedWay].dirty = true;
        }
    }
}