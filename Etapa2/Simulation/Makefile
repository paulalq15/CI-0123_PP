# Linux Makefile

CC  := gcc
CXX := g++
CFLAGS := -g -c
CXXFLAGS := -g -c -std=c++11
LDFLAGS := -lpthread

# Object files
FORK_OBJS := Fork.o
SERVER_OBJS := Server.o
SIM_OBJS := Simulation.o

# Targets
TARGETS := Fork.out Server.out Simulation.out

.PHONY: all clean

all: $(TARGETS)

%.o: %.cc
	$(CXX) $(CXXFLAGS) $< -o $@

Fork.out: $(FORK_OBJS)
	$(CXX) $^ -o $@

Server.out: $(SERVER_OBJS)
	$(CXX) $^ $(LDFLAGS) -o $@

Simulation.out: $(SIM_OBJS)
	$(CXX) $^ $(LDFLAGS) -o $@

clean:
	rm -f *.o *.out
