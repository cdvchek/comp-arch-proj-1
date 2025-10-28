# Compiler
CXX = clang++
CXXFLAGS = -std=c++17 -Wall -O2

# Output binary name
TARGET = SIM

# Source files
SRC = main.cpp setup.cpp simulator.cpp
OBJ = $(SRC:.cpp=.o)

# Platform-specific delete command
ifeq ($(OS),Windows_NT)
    RM = del /Q
    EXE = .exe
else
    RM = rm -f
    EXE =
endif

all: $(TARGET)$(EXE)

$(TARGET)$(EXE): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJ) $(TARGET)$(EXE)

.PHONY: all clean
