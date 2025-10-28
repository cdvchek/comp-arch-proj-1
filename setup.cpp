#include "setup.hpp"

static void print_usage_and_exit() {
    std::cerr
        << "Usage: "
        << " ./SIM <CACHE_SIZE> <ASSOC> <REPLACEMENT:0|1> <WB:0|1> <TRACE_FILE>\n"
        << "  CACHE_SIZE: bytes (e.g., 32768 for 32KB)\n"
        << "  ASSOC:      ways (e.g., 1,2,4,8,...)\n"
        << "  REPLACEMENT:0=LRU, 1=FIFO\n"
        << "  WB:         0=write-through, 1=write-back\n";
    std::exit(EXIT_FAILURE);
}

static bool is_power_of_two(std::uint64_t x) {
    return x && ((x & (x - 1)) == 0);
}

Config parse_args(int argc, char* argv[]) {
    if (argc != 6) print_usage_and_exit();

    Config cfg{};

    /* Get Cache Size */
    try { cfg.cacheSizeBytes = std::stoull(argv[1]); }
    catch (...) { std::cerr << "Invalid CACHE_SIZE\n"; print_usage_and_exit(); }

    /* Get Associativity */
    try { cfg.associativity = std::stoi(argv[2]); }
    catch (...) { std::cerr << "Invalid ASSOC\n"; print_usage_and_exit(); }

    /* Get Replacement policy */
    int rRaw = -1;
    try { rRaw = std::stoi(argv[3]); }
    catch (...) { std::cerr << "Invalid REPLACEMENT\n"; print_usage_and_exit(); }
    if (rRaw != 0 && rRaw != 1) {
        std::cerr << "REPLACEMENT must be 0 or 1\n";
        print_usage_and_exit();
    }
    cfg.repl = (rRaw == 0) ? Replacement::LRU : Replacement::FIFO;

    /* Get Write Back policy */
    int wRaw = -1;
    try { wRaw = std::stoi(argv[4]); }
    catch (...) { std::cerr << "Invalid WB\n"; print_usage_and_exit(); }
    if (wRaw != 0 && wRaw != 1) {
        std::cerr << "WB must be 0 or 1\n";
        print_usage_and_exit();
    }
    cfg.write = (wRaw == 0) ? WritePolicy::WriteThrough : WritePolicy::WriteBack;

    /* Get Trace Path */
    cfg.tracePath = argv[5];
    if (!std::filesystem::exists(cfg.tracePath)) {
        std::cerr << "Trace file not found: " << cfg.tracePath << "\n";
        std::exit(EXIT_FAILURE);
    }

    if (cfg.associativity <= 0) {
        std::cerr << "ASSOC must be >0\n";
        std::exit(EXIT_FAILURE);
    }

    if (cfg.cacheSizeBytes < cfg.BlockSize || cfg.cacheSizeBytes % cfg.BlockSize != 0) {
        std::cerr << "CACHE_SIZE must be a multiple of block size (64)\n";
        std::exit(EXIT_FAILURE);
    }

    std::uint64_t sets = cfg.cacheSizeBytes / (cfg.BlockSize * cfg.associativity);
    if (sets == 0 || !is_power_of_two(sets)) {
        std::cerr << "Number of sets must be a power of two (got " << sets << ")\n";
        std::exit(EXIT_FAILURE);
    }
    cfg.numSets = sets;

    return cfg;
}

bool parse_trace_line(const std::string& line, TraceOp& out) {
    if (line.empty()) return false;

    /* Prepare line as stream and declare out variables */
    std::istringstream iss(line);
    char op;
    std::string hexAddr;

    /* Extract out variables */
    if (!(iss >> op >> hexAddr)) return false;

    /* Check and export op */
    if (op != 'R' && op != 'W') return false;
    out.op = op;

    /* Check and export hexAddr */
    if (hexAddr.rfind("0x", 0) == 0) hexAddr = hexAddr.substr(2);
    out.addr = std::stoull(hexAddr, nullptr, 16);

    return true;
}