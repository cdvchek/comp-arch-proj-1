#include "simulator.hpp"

int main(int argc, char* argv[]) {
    Simulator sim = Simulator(argc, argv);
    
    sim.run();
    sim.report();

    return 0;
}