CC  := gcc
CXX := g++
CFLAGS := -g -c
CXXFLAGS := -g -c -std=c++11
LDFLAGS := -lssl -lcrypto
PTHREAD := -lpthread
DEPS := Storage.h
OBJS := Storage.o
TARGETS := CreateFS.out

all: $(TARGETS)

%.o: %.cc $(DEPS)
	$(CXX) -c $(CXXFLAGS) $< -o $@
	
CreateFS.out: CreateFS.o $(OBJS)
	$(CXX) $^ $(LDFLAGS) $(PTHREAD) -o $@
	
clean:
	rm -f *.o *.out

